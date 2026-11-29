# Arquitetura

Este documento descreve como o simulador está organizado: os módulos, as
estruturas de dados, o fluxo de um comando e as decisões de projeto. Para
compilar e executar, veja o [README](../README.md).

## Visão geral

O projeto é escrito em C++23 e organizado em módulos. Cada seta aponta de
quem usa para o módulo usado diretamente no código. O diagrama mostra as
dependências internas do projeto.

```mermaid
graph TD
    cli[CLI] --> io
    cli --> simulacao
    cli --> alocadores
    cli --> core
    app[TUI] --> io
    app --> simulacao
    app --> core
    simulacao --> io
    simulacao --> alocadores
    simulacao --> core
    io --> core
    alocadores --> core
```

A CLI usa `io` para interpretar cada linha e chama o executor compartilhado de
`simulacao`. A TUI usa `io` para carregar o roteiro e `Simulacao` para executar
os passos. O `core` aplica as regras de memória e depende da interface de
estratégias definida no próprio módulo.

| Módulo | Responsabilidade | Não faz |
|---|---|---|
| `core` | Estado da memória e todas as regras: `init`, `alloc`, `free_id`, `free_addr`, `defrag`, `stats`, `show`. | Não conhece os algoritmos concretos, a interface nem o formato texto dos comandos. |
| `alocadores` | `FirstFit`, `BestFit`, `WorstFit`, `NextFit` e a `FabricaAlocadores`. | Não altera a memória: só escolhe o buraco. |
| `io` | Converte texto em comandos tipados (`interpretar_linha`) e lê roteiros (`carregar_roteiro`). | Não executa comandos; só valida sintaxe. |
| `simulacao` | Executor compartilhado (CLI e TUI), histórico de estados e controle passo a passo. | Não desenha nada. |
| `cli` | Laço de leitura de comandos (terminal ou arquivo) e impressão das mensagens. | Não tem regras de memória. |
| `app` | TUI: mapa, destaques do passo, estatísticas e controles. | Não altera a memória diretamente; só chama a `Simulacao`. |

## Estruturas de dados

A memória é representada por um **vetor de blocos ordenado por endereço**, sem
lacunas e sem sobreposição: cada bloco começa onde o anterior termina. Blocos
alocados e buracos ficam no mesmo vetor.

```cpp
struct BlocoMemoria {
  std::size_t id{0};        // 0 = buraco; ids reais começam em 1
  std::size_t inicio{0};    // endereço do primeiro byte
  std::size_t tamanho{0};   // bytes
  bool esta_alocado{false}; // invariante: esta_alocado == (id != 0)
};

struct EstadoMemoria {
  std::vector<BlocoMemoria> blocos;
  std::size_t tamanho_total{0};
  std::size_t proximo_id{1};        // ids nunca são reaproveitados
  std::size_t ponteiro_next_fit{0}; // fim do último bloco alocado
};
```

Escolhemos uma lista de blocos em vez de um vetor de bytes porque as operações
trabalham com trechos inteiros (dividir, unir, mover), as estatísticas saem
direto do vetor e os mapas de `show` são gerados a partir dele. Como o enunciado
não tem alinhamento nem fragmentação interna, o tamanho do bloco é exatamente o
tamanho pedido.

O `EstadoMemoria` reúne **tudo** o que define a simulação, inclusive o contador
de ids e o ponteiro do Next Fit. Isso é o que permite voltar um passo e
restaurar o estado exato (ver Memento).

Os resultados das operações também são structs simples, para que a TUI saiba o
que destacar sem refazer a lógica:

| Struct | Conteúdo |
|---|---|
| `ResultadoAlocacao` | id, início e tamanho do bloco; buraco escolhido; buracos examinados, na ordem da busca. |
| `DetalhesLiberacao` | id, início e tamanho do bloco liberado. |
| `ResultadoDesfragmentacao` | blocos movidos, bytes deslocados e ids movidos. |
| `EstatisticasMemoria` | ocupado, livre, quantidade de buracos, maior buraco e uso efetivo. |

## O core

O `GerenciadorMemoria` é a **fachada** do core e a única classe que altera o
`EstadoMemoria`. Ele valida as entradas e delega os algoritmos para funções em
`core/src/`, que não são expostas fora do módulo:

| Arquivo | Função |
|---|---|
| `operacoes/operacoes_blocos` | `dividir_buraco` (o bloco ocupa o início, a sobra continua livre) e `liberar_e_unir` (coalescência com vizinhos livres). |
| `operacoes/desfragmentacao` | `planejar_desfragmentacao`: função pura que calcula o novo layout e as métricas. |
| `operacoes/calculo_estatisticas` | Métricas do `stats`. |
| `formatacao/formatacao_memoria` | Texto do `show`, no formato do enunciado. |

Os erros de domínio são devolvidos com `std::expected<T, std::string>` em vez de
exceções. Toda operação que falha retorna **antes** de modificar o estado, então
um comando com erro nunca altera a memória nem consome id.

### Desfragmentação

- **INIT:** blocos colados no fim, na ordem original; buraco no início.
- **END:** blocos colados no início; buraco no fim.
- **OPT:** para cada *k* de 0 a *n*, os *k* primeiros blocos vão para o início e
  os demais para o fim. Calcula-se o custo (soma dos tamanhos dos blocos cujo
  endereço mudou) e escolhe-se o menor; em empate, o maior *k*.

Depois de qualquer `defrag`, o ponteiro do Next Fit volta para 0.

## Fluxo de execução

### Um comando

```text
texto ──► io::interpretar_linha ──► Comando (std::variant)
                                          │
                                          ▼
                            simulacao::executar_comando
                                          │ std::visit
                                          ▼
                         GerenciadorMemoria::alloc/free/defrag...
                                          │
                                          ▼
                      ResultadoExecucao { sucesso, mensagem, detalhes }
```

1. O `io` transforma a linha em um `Comando`, que é um `std::variant` de structs
   (`ComandoInit`, `ComandoAlloc`, ...). Só a sintaxe é validada aqui.
2. `executar_comando` usa `std::visit` para chamar o método certo do
   `GerenciadorMemoria`.
3. O resultado vira um `ResultadoExecucao`, com a mensagem pronta para exibir e
   os detalhes da operação.

### `alloc`

1. O `GerenciadorMemoria` pede à fábrica a estratégia do `FitAlg` do comando.
2. A estratégia lê o estado e devolve o índice do buraco escolhido e os índices
   examinados (`ResultadoBusca`). Ela não altera nada.
3. Se nenhum buraco serve, o gerenciador devolve o erro
   `sem espaço contíguo para N bytes (livre total: X, maior buraco: Y)`.
4. Senão, converte os índices em endereços (a divisão desloca os índices),
   divide o buraco, gera o id e move o ponteiro do Next Fit para o fim do novo
   bloco.

### CLI

A CLI lê linhas do terminal ou de um arquivo, ignora linhas vazias e
comentários, e para cada linha chama `interpretar_linha` e `executar_comando`,
imprimindo `ResultadoExecucao::mensagem`. Não há regra de memória na CLI.

### Simulação passo a passo (TUI)

1. `carregar_roteiro` lê o arquivo e gera uma lista de `PassoRoteiro` (comando,
   texto original e número da linha). `show` e `stats` são descartados. Um erro
   de sintaxe em qualquer linha impede o carregamento.
2. A `Simulacao` recebe os passos. Em `avancar()`, guarda uma cópia do estado
   atual no `HistoricoSimulacao`, executa o próximo comando pelo executor e
   registra o resultado.
3. `voltar()` desempilha o último registro e restaura a cópia com
   `GerenciadorMemoria::restaurar`. `reiniciar()` volta ao estado anterior ao
   primeiro passo.
4. A cada quadro, a TUI consulta a `Simulacao` (estado atual, estado anterior e
   resultado do passo). `montar_visao_passo` compara esses dados e marca cada
   bloco como examinado, escolhido, novo, liberado, coalescido ou movido; os
   componentes FTXUI só desenham essa visão.
5. Os controles (Avançar, Voltar, Reproduzir/Pausar, Reiniciar) chamam apenas os
   métodos da `Simulacao`. A reprodução automática usa um temporizador com o
   intervalo escolhido e pausa ao fim do roteiro ou em qualquer ação manual.

## Padrões de projeto

### Strategy — algoritmos de alocação

Os quatro algoritmos têm o mesmo objetivo (achar um buraco) com critérios
diferentes. A interface fica no core, junto de quem a usa:

```cpp
class IEstrategiaAlocacao {
public:
  virtual ResultadoBusca buscar(const EstadoMemoria &estado,
                                std::size_t tamanho) const = 0;
};
```

`FirstFit`, `BestFit`, `WorstFit` e `NextFit` ficam no módulo `alocadores`.
Cada um só **decide** qual buraco usar; dividir o buraco, gerar o id e mover o
ponteiro continuam no `GerenciadorMemoria`. Assim as regras comuns (empate pelo
menor endereço, bloco no início do buraco) não se repetem, e as estratégias
podem devolver os buracos examinados para a TUI sem efeitos colaterais.

### Factory — criação das estratégias

`FabricaAlocadores::criar(FitAlg)` transforma o algoritmo lido do comando na
estratégia concreta. O `GerenciadorMemoria` não chama a fábrica diretamente:
recebe no construtor uma função do tipo
`std::function<std::unique_ptr<IEstrategiaAlocacao>(FitAlg)>`, e quem monta o
programa injeta `FabricaAlocadores::criar`. Com isso o core não depende do
módulo `alocadores` (inversão de dependência), e acrescentar um algoritmo novo
mexe só na fábrica.

### Memento — voltar passos

O `EstadoMemoria` funciona como o memento: é uma cópia completa e restaurável
do estado do gerenciador. O `HistoricoSimulacao` é a pilha desses mementos,
cada um junto do resultado do passo (`RegistroPasso`).

Optamos por guardar o estado inteiro, e não desfazer cada operação ao contrário,
porque:

- desfazer um `defrag` ou uma coalescência exigiria guardar quase o mesmo tanto
  de informação;
- o estado inclui `proximo_id` e `ponteiro_next_fit`, então voltar restaura
  exatamente os ids e o ponteiro, como pede o enunciado;
- as memórias simuladas são pequenas, então o custo de copiar o vetor é
  irrelevante.

### Command — decisão

O plano de implementação considerava o padrão Command (um objeto por comando com
`executar()`/`desfazer()`). Decidimos **não** usar a forma clássica com
herança. No lugar dela:

- os comandos são **dados tipados** (`std::variant` de structs), produzidos
  pelo `io`;
- a execução fica em um único lugar, `executar_comando`, com `std::visit`;
- o desfazer é resolvido pelo Memento, não por cada comando.

Motivos: o executor é o mesmo para CLI e TUI, então as duas não podem divergir;
o `std::visit` faz o compilador acusar um comando novo que não foi tratado; e
não precisamos de uma hierarquia de classes só para despachar sete comandos. A
ideia central do Command, que é representar a requisição como um objeto que
pode ser guardado e executado depois, continua presente nos `PassoRoteiro` da
simulação.

## Outras decisões

- **Identificadores em português**, seguindo a linguagem do enunciado
  (`GerenciadorMemoria`, `BlocoMemoria`, `buraco`). Os nomes dos comandos e do
  enunciado (`init`, `alloc`, `free_id`, `FitAlg`, `Option`) foram mantidos.
- **TUI em vez de GUI gráfica:** o enunciado permite terminal interativo. O
  FTXUI é uma biblioteca C++ sem dependências externas, compila junto com o
  projeto pelo CMake e roda em Linux, macOS e Windows.
- **Headers internos em `src/`:** só o que outros módulos usam fica em
  `include/`; as funções auxiliares do core não são visíveis fora dele.
- **Visualização separada do desenho:** `destaques` calcula o que mudou sem
  depender do FTXUI; `mapa_memoria`, `tabela_blocos` e `painel_estatisticas`
  apenas desenham.
