# Simulador de Alocação de Memória

Trabalho 02 de Sistemas Operacionais: um simulador de gerência de memória que
aloca e libera blocos usando **First Fit**, **Best Fit**, **Worst Fit** e
**Next Fit**, mostra o mapa da memória e calcula estatísticas de fragmentação
externa. O projeto tem duas interfaces:

- **CLI** (`simulador_cli`): linha de comando, interativa ou lendo um roteiro;
- **TUI** (`simulador_tui`): simulação visual passo a passo no terminal, feita
  com [FTXUI](https://github.com/ArthurSonzogni/FTXUI).

**Equipe:**
- Jonathan Duarte Uchoa
- Samuel Augusto de Abreu

## Funcionalidades

- Comandos `init`, `alloc`, `freeid`, `freeaddr`, `show`, `stats` e `defrag`,
  conforme o enunciado.
- Coalescência automática de buracos adjacentes ao liberar um bloco.
- Desfragmentação nos modos `init`, `end` e `opt` (menor quantidade de bytes
  movidos; em empate, o maior *k*).
- Mensagens de erro sem alterar a memória (falta de espaço contíguo, id
  inexistente, endereço que não é início de bloco etc.).
- Na TUI:
  - mapa com escala de endereços, cor por bloco e buracos destacados;
  - o que mudou no passo: buracos examinados e escolhido no `alloc`, blocos
    liberados, coalescência e blocos movidos pelo `defrag`;
  - marca do ponteiro do Next Fit (quando o roteiro usa `next`);
  - comando atual, passo *N de M*, estatísticas e mensagens de erro;
  - controles Avançar, Voltar, Reproduzir/Pausar (intervalo decimal em
    segundos) e Reiniciar.

## Dependências

- Compilador com suporte a **C++23** (usa `std::expected` e `std::format`):
  GCC 13+, Clang 17+ ou MSVC 19.37+.
- **CMake 3.20+**.
- **FTXUI 6** (só para a TUI). Se não estiver instalado, o CMake baixa o
  código-fonte automaticamente na configuração (precisa de `git` e internet na
  primeira vez). Para compilar sem a TUI, use `-DBUILD_TUI=OFF`.

## Compilação

> **Nota:** na primeira compilação, o CMake usa `FetchContent` para baixar o
> código-fonte das dependências ainda não disponíveis. É necessário ter conexão
> com a internet; o processo pode levar alguns minutos.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Os executáveis ficam em:

| Executável | Caminho |
|---|---|
| CLI | `build/cli/simulador_cli` |
| TUI | `build/app/simulador_tui` |

Só a CLI (sem baixar o FTXUI):

```bash
cmake -S . -B build -DBUILD_TUI=OFF
cmake --build build
```

## Executando a CLI

**Modo interativo** — digite um comando por linha; `exit`, `quit` ou `sair`
encerram:

```text
$ ./build/cli/simulador_cli
> init 64
memória inicializada com 64 bytes
> alloc 10 first
bloco 1 alocado em 0 (10 bytes, first fit)
> show
...
```

**Com um roteiro** — cada comando é repetido na saída antes do resultado:

```bash
./build/cli/simulador_cli scripts/exemplo-enunciado.cmd
```

Também é possível redirecionar a entrada (`simulador_cli < roteiro.cmd`); o
prompt `> ` vai para `stderr`, então a saída padrão fica só com os resultados.

## Executando a TUI

```bash
./build/app/simulador_tui scripts/exemplo-nextfit.cmd
```

O roteiro pode ser passado como argumento ou escolhido na própria tela. Depois
de carregado, a simulação começa no passo 0 (nenhum comando executado).

| Controle | O que faz |
|---|---|
| Avançar | Executa o próximo comando do roteiro. |
| Voltar | Desfaz o último passo, restaurando ids e ponteiro do Next Fit. |
| Reproduzir / Pausar | Avança sozinho a cada *x* segundos (aceita decimais, ex.: `0,5`). Para no fim do roteiro. |
| Reiniciar | Volta ao estado anterior ao primeiro comando. |

Avançar ou voltar manualmente durante a reprodução automática a pausa. Os
atalhos de teclado aparecem no rodapé da tela (`→` avançar, `←` voltar, `r`
reiniciar, `q` sair).

> Use um terminal com suporte a cores e Unicode, com pelo menos 80 colunas.

## Formato dos roteiros

Um roteiro é um arquivo de texto (extensão `.cmd` por convenção) com **um
comando por linha**, na mesma sintaxe da CLI:

| Comando | Exemplo | Descrição |
|---|---|---|
| `init <tamanho>` | `init 64` | Cria a memória com um único buraco. Reinicia ids e ponteiro do Next Fit. |
| `alloc <tamanho> <first\|best\|worst\|next>` | `alloc 10 best` | Aloca um bloco com o algoritmo indicado. |
| `freeid <id>` | `freeid 2` | Libera o bloco pelo id. |
| `freeaddr <endereço>` | `freeaddr 18` | Libera o bloco que começa no endereço. |
| `defrag <init\|end\|opt>` | `defrag opt` | Compacta a memória. |
| `show` / `stats` | `show` | Mapa e estatísticas (só na CLI). |

Regras:

- linhas em branco e linhas que começam com `#` são ignoradas;
- nomes de comandos, algoritmos e opções não diferenciam maiúsculas de
  minúsculas;
- na TUI, `show` e `stats` são ignorados (a tela já mostra os dois); os demais
  comandos viram passos, na ordem do arquivo;
- se alguma linha tiver erro de sintaxe, a TUI não carrega o roteiro e informa
  `arquivo:linha: motivo`. Erros de memória (ex.: falta de espaço) não impedem
  o carregamento: o passo é executado e mostra a mensagem de erro.

Exemplo (`scripts/exemplo-nextfit.cmd`):

```text
# exemplo do Next Fit
init 32
alloc 8 next
alloc 8 next
alloc 8 next
freeid 1
alloc 4 next
alloc 6 next
```

### Roteiros incluídos

| Arquivo | O que demonstra |
|---|---|
| `scripts/exemplo-enunciado.cmd` | Sessão de exemplo do enunciado, terminando com `show`. |
| `scripts/exemplo-nextfit.cmd` | Next Fit comparado ao First Fit (exemplo do enunciado). |
| `scripts/first-fit.cmd` | Mesmo cenário para comparar os quatro algoritmos trocando a última linha. |
| `scripts/coalescencia.cmd` | União de buracos adjacentes ao liberar blocos. |
| `scripts/defrag.cmd` | `defrag init`, `end` e `opt` com o exemplo do enunciado. |
| `scripts/falha-alocacao.cmd` | Falhas de alocação e liberação, sem consumir ids. |

Cada roteiro traz nos comentários o resultado esperado.

## Organização do código

```text
core/        regras da memória (GerenciadorMemoria, modelos, defrag, stats)
alocadores/  First, Best, Worst e Next Fit (Strategy) e a fábrica
io/          interpretação de comandos e leitura de roteiros
simulacao/   executor compartilhado, histórico (Memento) e passo a passo
cli/         simulador de linha de comando
app/         simulação visual no terminal (FTXUI)
scripts/     roteiros de exemplo
docs/        documentação
```

A arquitetura, o fluxo de execução e as decisões de projeto estão em
[`docs/arquitetura.md`](docs/arquitetura.md).
