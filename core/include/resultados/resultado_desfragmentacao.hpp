#pragma once

#include <cstddef>
#include <vector>

// Resultado da desfragmentação.
struct ResultadoDesfragmentacao {
  std::size_t blocos_movidos{0};
  std::size_t memoria_deslocada{0};

  // IDs dos blocos que mudaram de posição.
  std::vector<std::size_t> ids_movidos;
};
