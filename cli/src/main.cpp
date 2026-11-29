#include <cctype>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "executor_comandos.hpp"
#include "fabrica_alocadores.hpp"
#include "gerenciador_memoria.hpp"
#include "interpretador.hpp"

namespace {

// "exit", "quit" e "sair" só existem na CLI: não fazem parte da sintaxe dos
// roteiros, então não passam pelo interpretador.
bool eh_comando_de_saida(std::string_view linha) {
  std::string comando(aparar(linha));
  for (char &c : comando) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return comando == "exit" || comando == "quit" || comando == "sair";
}

// Interpreta e executa UMA linha. A CLI não tem regra de memória própria: o
// texto vem pronto do executor (ResultadoExecucao::mensagem).
void processar_linha(std::string_view linha, GerenciadorMemoria &gerenciador) {
  const auto comando = interpretar_linha(linha);
  if (!comando) {
    // As mensagens do interpretador vêm sem prefixo; quem exibe acrescenta.
    std::cout << "Erro: " << comando.error() << '\n';
    return;
  }

  const ResultadoExecucao resultado = executar_comando(gerenciador, *comando);
  std::cout << resultado.mensagem << '\n';
}

// Lê comandos de `entrada`, um por linha, até o fim dos dados ou um comando de
// saída. O mesmo laço serve para o terminal e para arquivos de roteiro.
//  - interativo: mostra o prompt "> " (em stderr, para que redirecionar a
//    saída padrão capture só os resultados);
//  - arquivo:    repete cada comando na saída ("> init 64"), para que o
//    resultado impresso mostre o que foi executado.
void executar_fluxo(std::istream &entrada, GerenciadorMemoria &gerenciador,
                    bool interativo) {
  std::string linha;
  bool primeira_linha = true;

  while (true) {
    if (interativo) std::cerr << "> " << std::flush;
    if (!std::getline(entrada, linha)) break;

    // Editores do Windows podem gravar o arquivo com BOM (3 bytes invisíveis).
    if (primeira_linha && linha.starts_with("\xEF\xBB\xBF")) linha.erase(0, 3);
    primeira_linha = false;

    if (linha_ignoravel(linha)) continue;
    if (eh_comando_de_saida(linha)) break;

    if (!interativo) std::cout << "> " << aparar(linha) << '\n';
    processar_linha(linha, gerenciador);
  }

  if (interativo) std::cerr << '\n';
}

} // namespace

int main(int argc, char **argv) {
#ifdef _WIN32
  // Sem isso, o console do Windows mostra os acentos da saída quebrados.
  SetConsoleOutputCP(CP_UTF8);
#endif

  if (argc > 2) {
    std::cerr << "uso: simulador_cli [roteiro.cmd]\n";
    return 1;
  }

  // Quem monta o programa injeta a fábrica: o core não conhece os algoritmos.
  GerenciadorMemoria gerenciador(FabricaAlocadores::criar);

  if (argc == 2) {
    std::ifstream arquivo(argv[1]);
    if (!arquivo) {
      std::cerr << "Erro: não foi possível abrir o roteiro '" << argv[1]
                << "'\n";
      return 1;
    }
    executar_fluxo(arquivo, gerenciador, false);
    return 0;
  }

  std::cerr << "Simulador de Alocação de Memória\n"
               "Comandos: init, alloc, freeid, freeaddr, defrag, show, stats."
               " Para sair: exit.\n";
  executar_fluxo(std::cin, gerenciador, true);
  return 0;
}