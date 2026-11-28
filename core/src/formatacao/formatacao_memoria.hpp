#pragma once

// Texto do comando show (mapa físico, mapa de ids, blocos ativos e
// estatísticas), no formato do enunciado. Uso INTERNO do core: separa a
// apresentação das regras de alocação.

#include <string>

#include "modelos/estado_memoria.hpp"
#include "resultados/estatisticas_memoria.hpp"

std::string formatar_mapa(const EstadoMemoria &estado,
                          const EstatisticasMemoria &estatisticas);
