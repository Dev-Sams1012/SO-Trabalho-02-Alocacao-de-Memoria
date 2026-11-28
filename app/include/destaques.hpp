#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "modelos/bloco_memoria.hpp"
#include "roteiro.hpp"
#include "simulacao.hpp"

// Traduz o último passo da simulação no que a tela deve destacar. Não depende
// do FTXUI: só compara o estado anterior, o estado atual e o resultado do
// comando, que a Simulacao já expõe.

enum class Destaque {
  nenhum,
  examinado,  // buraco olhado pela busca do alloc
  escolhido,  // buraco onde o bloco foi colocado
  novo,       // bloco criado pelo alloc
  liberado,   // bloco liberado (freeid/freeaddr) sem coalescência
  coalescido, // buraco resultante da união com vizinhos livres
  movido,     // bloco que mudou de endereço no defrag
};

struct BlocoVisual {
  BlocoMemoria bloco;
  Destaque destaque{Destaque::nenhum};

  // Posição (a partir de 1) na ordem de exame da busca do alloc.
  std::optional<std::size_t> ordem_exame{};

  // Endereço antes do defrag, para blocos movidos.
  std::optional<std::size_t> inicio_anterior{};
};

// Uma "fotografia" da memória pronta para desenhar.
struct QuadroMemoria {
  std::string titulo{};
  std::vector<BlocoVisual> blocos{};
  std::size_t tamanho_total{0};

  // Presente só quando o roteiro usa Next Fit.
  std::optional<std::size_t> ponteiro_next_fit{};
};

// O que a tela mostra para o passo atual. `antes` existe quando comparar faz
// sentido (alloc, liberação e defrag bem-sucedidos); `depois` é sempre o
// estado atual da memória.
struct VisaoPasso {
  std::optional<QuadroMemoria> antes{};
  QuadroMemoria depois{};

  // Frases curtas explicando o que mudou (buracos examinados, coalescência,
  // blocos movidos...).
  std::vector<std::string> observacoes{};
};

// true se algum alloc do roteiro usa Next Fit (só então o ponteiro aparece).
bool roteiro_usa_next_fit(const std::vector<PassoRoteiro> &passos);

VisaoPasso montar_visao_passo(const Simulacao &simulacao,
                              bool exibir_ponteiro_next_fit);
