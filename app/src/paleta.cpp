#include "paleta.hpp"

using ftxui::Color;

namespace {

const Color texto_escuro = Color::Grey11;
const Color texto_claro = Color::Grey93;

} // namespace

CoresBloco cores_do_bloco(const BlocoVisual &visual, std::size_t posicao) {
  switch (visual.destaque) {
  case Destaque::examinado:
    return {Color::Gold1, texto_escuro};
  case Destaque::escolhido:
    return {Color::Green3, texto_escuro};
  case Destaque::novo:
    return {Color::SpringGreen2, texto_escuro};
  case Destaque::liberado:
    return {Color::Red3, texto_claro};
  case Destaque::coalescido:
    return {Color::MediumPurple2, texto_escuro};
  case Destaque::movido:
    return {Color::DarkTurquoise, texto_escuro};
  case Destaque::nenhum:
    break;
  }

  if (!visual.bloco.esta_alocado)
    return {Color::Grey23, Color::Grey62};

  return posicao % 2 == 0 ? CoresBloco{Color::DodgerBlue3, texto_claro}
                          : CoresBloco{Color::SteelBlue, texto_claro};
}

Color cor_do_destaque(Destaque destaque) {
  if (destaque == Destaque::nenhum)
    return Color::Default;

  return cores_do_bloco(BlocoVisual{.bloco = {}, .destaque = destaque}, 0)
      .fundo;
}

std::string_view nome_do_destaque(Destaque destaque) {
  switch (destaque) {
  case Destaque::examinado:
    return "examinado";
  case Destaque::escolhido:
    return "escolhido";
  case Destaque::novo:
    return "novo";
  case Destaque::liberado:
    return "liberado";
  case Destaque::coalescido:
    return "coalescido";
  case Destaque::movido:
    return "movido";
  case Destaque::nenhum:
    break;
  }
  return "";
}
