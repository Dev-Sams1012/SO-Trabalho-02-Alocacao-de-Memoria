#pragma once

#include <cstddef>
#include <vector>

#include <ftxui/dom/elements.hpp>

#include "destaques.hpp"

// Divide `largura` colunas entre blocos de tamanhos dados, proporcionalmente.
// Se houver colunas para todos, cada bloco recebe pelo menos 1 (nenhum some
// do mapa); senão, blocos muito pequenos podem ficar com 0. A soma das
// larguras é sempre `largura`.
std::vector<int> distribuir_larguras(const std::vector<std::size_t> &tamanhos,
                                     int largura);

// Barra horizontal com a memória inteira em `largura` colunas:
//  - linha de marcadores (ordem de exame da busca e ponteiro Next Fit);
//  - barra de 3 linhas com id/endereço/tamanho de cada bloco;
//  - régua e escala de endereços nas divisas dos blocos.
ftxui::Element desenhar_mapa(const QuadroMemoria &quadro, int largura);

// Amostras de cor de cada tipo de bloco/destaque.
ftxui::Element desenhar_legenda(bool exibir_ponteiro_next_fit);
