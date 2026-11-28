#pragma once

// Algoritmo de desfragmentação (comando defrag). Uso INTERNO do core.
//
// É uma função pura: recebe o estado atual e devolve o novo vetor de blocos
// com as métricas, sem modificar nada. Quem aplica o plano (e zera o
// ponteiro do Next Fit) é o GerenciadorMemoria.

#include <vector>

#include "modelos/bloco_memoria.hpp"
#include "modelos/estado_memoria.hpp"
#include "modelos/option.hpp"
#include "resultados/resultado_desfragmentacao.hpp"

struct PlanoDesfragmentacao {
  std::vector<BlocoMemoria> novos_blocos;
  ResultadoDesfragmentacao resultado;
};

PlanoDesfragmentacao planejar_desfragmentacao(const EstadoMemoria &estado,
                                              Option opcao);
