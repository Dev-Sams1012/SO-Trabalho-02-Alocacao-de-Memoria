#pragma once

#include <cstddef>
#include <string_view>

#include <ftxui/screen/color.hpp>

#include "destaques.hpp"

// Cores e rótulos usados por todos os componentes visuais, para o mapa, a
// tabela e a legenda falarem a mesma língua.

struct CoresBloco {
  ftxui::Color fundo;
  ftxui::Color texto;
};

// `posicao` é o índice do bloco no mapa: blocos alocados vizinhos alternam
// dois tons de azul para a divisa entre eles ficar visível.
CoresBloco cores_do_bloco(const BlocoVisual &visual, std::size_t posicao);

// Cor de destaque (para texto); para Destaque::nenhum devolve a cor padrão.
ftxui::Color cor_do_destaque(Destaque destaque);

std::string_view nome_do_destaque(Destaque destaque);
