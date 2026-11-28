#pragma once

#include <cstddef>

// Bloco que deixou de estar alocado em um freeid/freeaddr. Lido do estado
// ANTES da liberação, para a GUI conseguir destacar a região liberada (e a
// coalescência com os vizinhos).
struct DetalhesLiberacao {
  std::size_t id{0};
  std::size_t inicio{0};
  std::size_t tamanho{0};
};
