#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include "controlador_simulacao.hpp"
#include "components/controles_tui.hpp"

int main(int argc, char *argv[]) {
  if (argc > 2) {
    std::cerr << "uso: " << argv[0] << " [roteiro.cmd]\n";
    return 1;
  }

  ControladorSimulacao controlador;

  // O roteiro pode vir como argumento ou ser aberto depois, pela tela (tecla o).
  if (argc == 2) {
    if (const auto resultado = controlador.carregar(argv[1]); !resultado) {
      std::cerr << resultado.error() << '\n';
      return 1;
    }
  }

  auto tela = ftxui::ScreenInteractive::Fullscreen();

  // Relógio da reprodução automática: esta thread só ENVIA um evento a cada
  // 50 ms. Quem decide se avança (e muda o estado) é sempre a thread da tela,
  // então não existe acesso concorrente à simulação.
  std::atomic<bool> encerrar{false};
  std::thread relogio([&] {
    while (!encerrar) {
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      tela.PostEvent(ftxui::Event::Custom);
    }
  });

  tela.Loop(criar_tela_com_controles(controlador, tela));

  encerrar = true;
  relogio.join();
  return 0;
}