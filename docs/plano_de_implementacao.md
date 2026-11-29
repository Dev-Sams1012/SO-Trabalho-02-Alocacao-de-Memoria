# Plano de implementação

Simulador de Alocação de Memória - Trabalho 02 de Sistemas Operacionais

- **Linguagem:** C++23
- **Build:** CMake
- **Equipe:** Samuel Augusto de Abreu e Jonathan Duarte Uchoa

Este plano foi feito para dividir o trabalho entre a dupla em commits pequenos,
deixando em paralelo as tarefas que não dependiam uma da outra. Algumas
decisões mudaram durante o desenvolvimento; elas estão listadas no fim do
documento.

## 1. Organização pretendida

```text
SO-Trabalho-02-Alocacao-de-Memoria/
├── CMakeLists.txt
├── README.md
├── core/
│   ├── include/
│   └── src/
├── alocadores/
│   ├── include/
│   └── src/
├── io/
│   ├── include/
│   └── src/
├── simulacao/
│   ├── include/
│   └── src/
├── cli/
│   └── src/
├── app/
│   ├── include/
│   └── src/
├── scripts/
└── docs/
    └── arquitetura.md
```

Cada módulo tem seu próprio `CMakeLists.txt`. Os arquivos são criados conforme
cada parte começa a ser implementada.

| Módulo | Responsabilidade | Não deve fazer |
|---|---|---|
| `core` | Estado da memória, blocos, gerenciamento, estatísticas e desfragmentação. | Interpretar texto, imprimir no terminal ou conhecer a interface gráfica. |
| `alocadores` | First Fit, Best Fit, Worst Fit, Next Fit e a Factory. | Alterar a memória diretamente. |
| `io` | Interpretar comandos e carregar roteiros. | Reimplementar regras de alocação. |
| `simulacao` | Executar comandos, guardar o histórico e controlar os passos. | Desenhar a interface. |
| `cli` | Interface de linha de comando. | Duplicar regras do `core`. |
| `app` | Simulação visual: mapa da memória, controles e destaques. | Implementar algoritmos de alocação ou desfragmentação. |
| `scripts` | Roteiros de exemplo. | |
| `docs` | Documentação de arquitetura. | |

Direção das dependências:

```text
alocadores ──► core
io ──────────► tipos de comandos
simulacao ───► core + io + alocadores
cli ─────────► io + simulacao
app ─────────► io + simulacao
```

O `core` não pode depender das interfaces nem das classes concretas de
`alocadores`. CLI e interface visual usam os mesmos módulos de execução.

## 2. Padrões de projeto

### Strategy

Os quatro algoritmos fazem a mesma coisa (encontrar um buraco) com critérios
diferentes, então cada um vira uma estratégia:

- interface `IEstrategiaAlocacao`;
- classes `FirstFit`, `BestFit`, `WorstFit` e `NextFit`;
- o `GerenciadorMemoria` usa só a interface.

A estratégia apenas escolhe o buraco. Dividir o bloco, gerar o id e atualizar
o estado ficam no `GerenciadorMemoria`. Como a simulação visual precisa mostrar
a busca, o resultado deve trazer o buraco escolhido e os buracos examinados.

O Next Fit não guarda estado próprio: o ponteiro fica em
`EstadoMemoria::ponteiro_next_fit` e só é atualizado pelo gerenciador quando a
alocação dá certo. Assim o estado da memória é suficiente para voltar passos.

### Factory

A `FabricaAlocadores` recebe um `FitAlg` e devolve a estratégia como
`std::unique_ptr<IEstrategiaAlocacao>`. Ela é usada por quem executa o `alloc`,
para que o `core` não conheça as classes concretas.

### Memento

O `EstadoMemoria` serve como fotografia do gerenciador. Antes de cada comando
da simulação, guardamos uma cópia; para voltar, chamamos `restaurar()`. A cópia
precisa ter os blocos, o tamanho total, o próximo id e o ponteiro do Next Fit,
para que os comandos seguintes deem o mesmo resultado.

### Command

O `io` converte os comandos de texto em uma representação tipada, e um
executor compartilhado chama o `GerenciadorMemoria`. CLI e simulação usam o
mesmo executor. Pode ser feito com objetos Command ou com `std::variant`;
vamos escolher o mais simples.

## 3. Combinados antes de dividir o trabalho

1. Os blocos ficam ordenados por endereço e cobrem toda a memória. Buraco tem
   `id = 0`. Buracos vizinhos são unidos depois de uma liberação.
2. Contrato da Strategy: entrada (estado e tamanho) e resultado (buraco
   escolhido e buracos examinados).
3. Só o `GerenciadorMemoria` modifica o estado, cria ids, divide buracos,
   libera blocos e mexe no ponteiro do Next Fit.
4. O `alloc` retorna `std::expected<ResultadoAlocacao, std::string>`, com o
   bloco criado e a busca, para a simulação conseguir destacar.
5. Representação dos comandos e assinatura do executor definidas antes da CLI
   e da simulação.
6. Biblioteca da interface visual escolhida antes de começar a parte gráfica.
7. Nomes em português e `snake_case`, mantendo os nomes do enunciado (`init`,
   `alloc`, `free_id`, `free_addr`, `defrag`, `stats`, `show`, `FitAlg` e
   `Option`).

## 4. Commits e divisão

As tarefas A e B de um mesmo número foram feitas em paralelo.

### Commit 5: `docs: adiciona plano de implementação`

Samuel. Adiciona este arquivo em `docs/`.

### Commit 6: `build: organiza estrutura modular do projeto`

Samuel e Jonathan.

- Estrutura de pastas e `CMakeLists.txt` de cada módulo.
- Bibliotecas `core`, `alocadores`, `io` e `simulacao`; executáveis
  `simulador_cli` e `simulador_gui`.
- Opção `BUILD_GUI` para compilar a CLI sem a biblioteca gráfica.
- Headers com os contratos combinados na seção 3.

### Commit 7A: `feat(core): implementa inicialização e consultas da memória`

Samuel.

- `init()` com um único bloco livre, reiniciando `proximo_id` e
  `ponteiro_next_fit`.
- `stats()` e `show()` no formato do enunciado.

### Commit 7B: `feat(alocadores): implementa Strategy e Factory`

Jonathan.

- `IEstrategiaAlocacao`, os quatro algoritmos e a `FabricaAlocadores`.
- Empate pelo menor endereço.
- Busca circular do Next Fit, a partir do ponteiro e voltando ao início.
- Retorno dos buracos examinados e do escolhido.

### Commit 8A: `feat(core): implementa alocação de blocos`

Samuel.

- Integração do `GerenciadorMemoria` com a Strategy.
- Bloco no início do buraco; a sobra continua livre.
- Ids sequenciais, sem reaproveitar.
- Ponteiro do Next Fit atualizado só em caso de sucesso.
- Em caso de falha, nada muda; mensagem com livre total e maior buraco.

### Commit 8B: `feat(core): implementa liberação e coalescência`

Jonathan. Em arquivo `.cpp` separado do 8A.

- `free_id()` e `free_addr()`, com erro para id inexistente ou endereço que
  não é início de bloco.
- União com os buracos vizinhos (esquerda, direita ou os dois).

### Commit 9A: `feat(core): implementa desfragmentação`

Samuel.

- `defrag` INIT (livre no início) e END (livre no fim).
- OPT: para cada `k`, os `k` primeiros blocos vão para o início e o resto para
  o fim; escolhe o menor custo e, em empate, o maior `k`.
- Mantém ordem e ids; conta blocos movidos e bytes deslocados.
- Ponteiro do Next Fit volta a zero.

### Commit 9B: `feat(io): implementa interpretação de comandos e roteiros`

Jonathan.

- Interpretação de `init`, `alloc`, `freeid`, `freeaddr`, `defrag`, `show` e
  `stats`, validando argumentos.
- Leitura de roteiro, ignorando linhas vazias, comentários, `show` e `stats`.
- Roteiros de exemplo em `scripts/`.

### Commit 10A: `feat(simulacao): implementa histórico e execução passo a passo`

Samuel.

- `HistoricoSimulacao` com cópias do `EstadoMemoria`.
- Avançar, Voltar e Reiniciar; comando que falha conta como passo.
- Informações para a interface: comando atual, passo, total e resultado.

### Commit 10B: `feat(cli): implementa interface de terminal`

Jonathan.

- Laço de leitura de comandos usando o interpretador e o executor.
- Mensagens de sucesso e erro, `show` e `stats`.

### Commit 11A: `feat(app): implementa visualização do mapa de memória`

Samuel.

- Mapa com blocos e buracos em cores diferentes e escala de endereços.
- Id, endereço e tamanho dos blocos; estatísticas.
- Destaque dos buracos examinados e escolhido, blocos liberados, coalescência
  e blocos movidos.
- Ponteiro do Next Fit.

### Commit 11B: `feat(app): implementa controles da simulação`

Jonathan.

- Escolha do arquivo de roteiro.
- Avançar, Voltar, Reproduzir/Pausar e Reiniciar.
- Reprodução automática com intervalo decimal; avançar ou voltar pausa.
- Comando atual, progresso e mensagens de erro.

### Commit 12: `docs: documenta arquitetura e execução`

Samuel e Jonathan.

- README com compilação, uso da CLI, uso da simulação visual e formato dos
  roteiros.
- `docs/arquitetura.md` com módulos, fluxo de execução e padrões.

### Resumo

| Etapa | Samuel | Jonathan |
|---|---|---|
| Fundação | CMake e estrutura do `core` | CMake dos outros módulos e contratos |
| Início | `init`, `stats`, `show` | Strategy, algoritmos e Factory |
| Operações | `alloc` | `free_id`, `free_addr` e coalescência |
| Complementos | Desfragmentação | Interpretador e roteiros |
| Execução | Histórico e passo a passo | Executor e CLI |
| Interface | Mapa, destaques e estatísticas | Controles e reprodução automática |
| Documentação | Arquitetura e padrões | README e roteiros |

## 5. O que mudou durante o desenvolvimento

- **Interface visual no terminal:** em vez de uma GUI com janela, fizemos uma
  TUI com a biblioteca FTXUI, que o enunciado permite. O executável virou
  `simulador_tui` e a opção do CMake virou `BUILD_TUI`.
- **Organização do `core`:** os headers foram separados em
  `include/modelos` e `include/resultados`, e o `GerenciadorMemoria` passou a
  ser uma fachada, com a lógica em `src/operacoes` e `src/formatacao`.
- **Factory injetada:** o `GerenciadorMemoria` recebe a função da fábrica no
  construtor, em vez de chamá-la diretamente.
- **Command:** ficamos com `std::variant` e `std::visit` em vez de uma classe
  por comando. O desfazer é feito pelo Memento.
- **CLI lendo roteiro:** além do modo interativo, a CLI também executa um
  arquivo de roteiro passado como argumento.
