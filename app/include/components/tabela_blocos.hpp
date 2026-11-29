#pragma once

#include <ftxui/dom/elements.hpp>

#include "destaques.hpp"

// Tabela com todos os blocos do quadro (id, início, fim, tamanho, estado e
// destaque do passo atual), na ordem de endereço.
ftxui::Element desenhar_tabela_blocos(const QuadroMemoria &quadro);
