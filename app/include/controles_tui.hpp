#pragma once

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>

#include "controlador_simulacao.hpp"

// Monta o componente raiz da TUI: a tela da simulação (Samuel) com os
// controles no rodapé: botões, atalhos de teclado e campos de texto para o
// intervalo e o caminho do roteiro. Toda regra fica no ControladorSimulacao.
ftxui::Component criar_tela_com_controles(ControladorSimulacao &controlador,
                                          ftxui::ScreenInteractive &tela);