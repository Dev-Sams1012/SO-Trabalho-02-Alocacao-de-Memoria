#pragma once

#include <optional>

#include <ftxui/dom/elements.hpp>

#include "modelos/estado_memoria.hpp"
#include "resultados/estatisticas_memoria.hpp"

// Estatísticas da memória (ocupada, livre, buracos, maior buraco, uso) e
// os contadores do estado (próximo id e, se for o caso, ponteiro Next Fit).
// `anteriores` são as estatísticas antes do passo atual, para mostrar a
// variação de cada valor.
ftxui::Element
desenhar_estatisticas(const EstatisticasMemoria &estatisticas,
                      const EstadoMemoria &estado,
                      const std::optional<EstatisticasMemoria> &anteriores,
                      bool exibir_ponteiro_next_fit);
