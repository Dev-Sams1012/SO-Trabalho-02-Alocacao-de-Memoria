#pragma once

// Cálculo das métricas do comando stats. Uso INTERNO do core: é função livre
// (e não só método do GerenciadorMemoria) porque a desfragmentação e a
// formatação do mapa também precisam dela a partir de um EstadoMemoria.

#include "modelos/estado_memoria.hpp"
#include "resultados/estatisticas_memoria.hpp"

EstatisticasMemoria calcular_estatisticas(const EstadoMemoria &estado);
