#pragma once

#include <string>

#include <ftxui/dom/elements.hpp>

#include "simulacao.hpp"

struct ConfiguracaoTela {
  std::string nome_roteiro{};

  // Mostra o ponteiro do Next Fit (normalmente: o roteiro usa Next Fit).
  bool exibir_ponteiro_next_fit{false};

  // Colunas disponíveis no terminal (Terminal::Size().dimx); o mapa usa
  // essa largura menos as bordas.
  int largura_terminal{80};
};

// Monta a tela inteira para o estado atual da simulação: cabeçalho com o
// passo e o comando, mapa de memória (antes/depois), tabela de blocos,
// estatísticas e o que mudou no passo.
//
// `controles` é desenhado no rodapé; quem cuida dos controles da simulação
// fornece esse elemento (atalhos, botões, velocidade...).
ftxui::Element desenhar_tela(const Simulacao &simulacao,
                             const ConfiguracaoTela &configuracao,
                             ftxui::Element controles);
