#include <filesystem>
#include <iostream>

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/screen/terminal.hpp>

#include "destaques.hpp"
#include "roteiro.hpp"
#include "simulacao.hpp"
#include "tela_principal.hpp"

using namespace ftxui;

namespace {

// Controles mínimos só para navegar pela visualização. Os controles completos
// (reprodução automática, intervalo, carregar outro roteiro) são do
// Commit 11B e substituem este rodapé/tratador.
Element desenhar_atalhos() {
  const auto atalho = [](const char *tecla, const char *acao) {
    return hbox({text(tecla) | bold | inverted, text(acao), text("  ")});
  };

  return hbox({
      atalho(" → ", " avançar"),
      atalho(" ← ", " voltar"),
      atalho(" r ", " reiniciar"),
      atalho(" q ", " sair"),
  });
}

} // namespace

int main(int argc, char *argv[]) {
  if (argc != 2) {
    std::cerr << "uso: " << argv[0] << " <roteiro.cmd>\n";
    return 1;
  }

  const std::filesystem::path caminho{argv[1]};
  auto passos = carregar_roteiro(caminho);
  if (!passos) {
    std::cerr << passos.error() << '\n';
    return 1;
  }

  ConfiguracaoTela configuracao{
      .nome_roteiro = caminho.filename().string(),
      .exibir_ponteiro_next_fit = roteiro_usa_next_fit(*passos),
  };

  Simulacao simulacao{std::move(*passos)};
  auto tela = ScreenInteractive::Fullscreen();

  auto renderizador = Renderer([&] {
    configuracao.largura_terminal = Terminal::Size().dimx;
    return desenhar_tela(simulacao, configuracao, desenhar_atalhos());
  });

  auto componente = CatchEvent(renderizador, [&](const Event &evento) {
    if (evento == Event::ArrowRight || evento == Event::Character('l')) {
      simulacao.avancar();
      return true;
    }
    if (evento == Event::ArrowLeft || evento == Event::Character('h')) {
      simulacao.voltar();
      return true;
    }
    if (evento == Event::Character('r')) {
      simulacao.reiniciar();
      return true;
    }
    if (evento == Event::Character('q') || evento == Event::Escape) {
      tela.Exit();
      return true;
    }
    return false;
  });

  tela.Loop(componente);
  return 0;
}
