#include "components/controles_tui.hpp"

#include <memory>
#include <string>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/terminal.hpp>

#include "intervalo.hpp"
#include "components/tela_principal.hpp"

using namespace ftxui;

namespace {

// O que o teclado está fazendo agora: comandos normais ou digitando num campo.
enum class Modo { Normal, DigitandoIntervalo, DigitandoCaminho };

struct EstadoTela {
  Modo modo{Modo::Normal};
  std::string digitado{};
  // Texto do botão Reproduzir/Pausar; o botão lê esta string a cada desenho.
  std::string rotulo_reproduzir{"Reproduzir"};
};

// Apaga o último CARACTERE (e não o último byte): em UTF-8 um acento ocupa
// mais de um byte, e apagar só um deixaria texto inválido.
void apagar_ultimo_caractere(std::string &texto) {
  while (!texto.empty()) {
    const auto byte = static_cast<unsigned char>(texto.back());
    texto.pop_back();
    if ((byte & 0xC0) != 0x80)
      break; // não era byte de continuação: terminou o caractere
  }
}

// "Copiar como caminho" do Windows entrega o caminho entre aspas, e quem cola
// costuma deixar espaços nas pontas.
std::string normalizar_caminho(std::string texto) {
  while (!texto.empty() && texto.front() == ' ')
    texto.erase(0, 1);
  while (!texto.empty() && texto.back() == ' ')
    texto.pop_back();
  if (texto.size() >= 2 && texto.front() == '"' && texto.back() == '"')
    texto = texto.substr(1, texto.size() - 2);
  return texto;
}

ButtonOption opcao_botao() {
  ButtonOption opcao;
  opcao.transform = [](const EntryState &estado) {
    Element botao = text("[ " + estado.label + " ]");
    return estado.focused ? botao | bold | inverted : botao;
  };
  return opcao;
}

Element desenhar_mensagem(const ControladorSimulacao &controlador) {
  if (controlador.mensagem().empty())
    return text("");

  Element texto = text(controlador.mensagem());
  return controlador.mensagem_e_erro()
             ? texto | color(Color::Red3) | bold
             : texto | color(Color::Yellow3);
}

Element desenhar_linha_de_entrada(const EstadoTela &estado) {
  const bool intervalo = estado.modo == Modo::DigitandoIntervalo;
  return hbox({
      text(intervalo ? " Intervalo em segundos (ex.: 0,5): "
                     : " Caminho do roteiro: ") |
          bold,
      text(estado.digitado),
      text("▌") | blink,
      filler(),
      text("Enter confirma · Esc cancela ") | dim,
  });
}

Element desenhar_atalhos() {
  return text(" ←/h voltar · →/l avançar · espaço reproduzir/pausar · r "
              "reiniciar · i intervalo · o abrir roteiro · q sair") |
         dim;
}

} // namespace

Component criar_tela_com_controles(ControladorSimulacao &controlador,
                                   ScreenInteractive &tela) {
  auto estado = std::make_shared<EstadoTela>();
  const auto agora = [] { return ControladorSimulacao::Relogio::now(); };

  const ButtonOption opcao = opcao_botao();

  auto botao_voltar =
      Button("◀ Voltar", [&controlador] { controlador.voltar_manual(); }, opcao);
  auto botao_avancar = Button(
      "Avançar ▶", [&controlador] { controlador.avancar_manual(); }, opcao);
  auto botao_reproduzir = Button(
      &estado->rotulo_reproduzir,
      [&controlador, agora] { controlador.alternar_reproducao(agora()); },
      opcao);
  auto botao_reiniciar =
      Button("Reiniciar", [&controlador] { controlador.reiniciar(); }, opcao);
  auto botao_intervalo = Button(
      "Intervalo…",
      [estado] {
        estado->modo = Modo::DigitandoIntervalo;
        estado->digitado.clear();
      },
      opcao);
  auto botao_abrir = Button(
      "Abrir roteiro…",
      [estado] {
        estado->modo = Modo::DigitandoCaminho;
        estado->digitado.clear();
      },
      opcao);

  // Tab / Enter também acionam os botões; o mouse funciona por clique.
  auto botoes = Container::Horizontal({botao_voltar, botao_avancar,
                                       botao_reproduzir, botao_reiniciar,
                                       botao_intervalo, botao_abrir});

  auto raiz = Renderer(botoes, [=, &controlador] {
    estado->rotulo_reproduzir =
        controlador.reproduzindo() ? "Pausar" : "Reproduzir";
    controlador.configuracao().largura_terminal = Terminal::Size().dimx;

    Element situacao =
        controlador.reproduzindo()
            ? text(" REPRODUZINDO ") | bold | bgcolor(Color::Green3) |
                  color(Color::Black)
            : text(" PAUSADO ") | bold | inverted;

    Element linha_situacao = hbox({
        situacao,
        text("  intervalo: " + formatar_intervalo(controlador.intervalo()) +
             " s") |
            dim,
        filler(),
        desenhar_mensagem(controlador),
        text(" "),
    });

    Element linha_botoes = hbox({
        botao_voltar->Render(),
        text(" "),
        botao_avancar->Render(),
        text(" "),
        botao_reproduzir->Render(),
        text(" "),
        botao_reiniciar->Render(),
        text(" "),
        botao_intervalo->Render(),
        text(" "),
        botao_abrir->Render(),
    });

    Element ultima_linha = estado->modo == Modo::Normal
                               ? desenhar_atalhos()
                               : desenhar_linha_de_entrada(*estado);

    Element rodape = vbox({
        separatorLight(),
        linha_situacao,
        linha_botoes,
        ultima_linha,
    });

    return desenhar_tela(controlador.simulacao(), controlador.configuracao(),
                         rodape);
  });

  return CatchEvent(raiz, [=, &controlador, &tela](const Event &evento) {
    // O "relógio" (thread em main.cpp) envia este evento; aqui, na thread da
    // tela, o controlador decide se já é hora de avançar.
    if (evento == Event::Custom) {
      controlador.tick(agora());
      return true;
    }

    // Digitando num campo: o teclado é só texto, os atalhos ficam desligados.
    if (estado->modo != Modo::Normal) {
      if (evento.is_mouse())
        return false; // cliques continuam chegando aos botões

      if (evento == Event::Escape) {
        estado->modo = Modo::Normal;
      } else if (evento == Event::Return) {
        if (estado->modo == Modo::DigitandoIntervalo)
          controlador.definir_intervalo(estado->digitado);
        else
          controlador.carregar(normalizar_caminho(estado->digitado));
        estado->modo = Modo::Normal;
      } else if (evento == Event::Backspace) {
        apagar_ultimo_caractere(estado->digitado);
      } else if (evento.is_character()) {
        estado->digitado += evento.character();
      }
      return true;
    }

    if (evento == Event::ArrowRight || evento == Event::Character('l')) {
      controlador.avancar_manual();
      return true;
    }
    if (evento == Event::ArrowLeft || evento == Event::Character('h')) {
      controlador.voltar_manual();
      return true;
    }
    if (evento == Event::Character(' ') || evento == Event::Character('p')) {
      controlador.alternar_reproducao(agora());
      return true;
    }
    if (evento == Event::Character('r')) {
      controlador.reiniciar();
      return true;
    }
    if (evento == Event::Character('i')) {
      estado->modo = Modo::DigitandoIntervalo;
      estado->digitado.clear();
      return true;
    }
    if (evento == Event::Character('o')) {
      estado->modo = Modo::DigitandoCaminho;
      estado->digitado.clear();
      return true;
    }
    if (evento == Event::Character('q') || evento == Event::Escape) {
      tela.Exit();
      return true;
    }
    return false;
  });
}