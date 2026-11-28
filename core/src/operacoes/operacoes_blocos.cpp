#include "operacoes_blocos.hpp"

#include <iterator>

#include "modelos/bloco_memoria.hpp"

void dividir_buraco(EstadoMemoria &estado, std::size_t indice,
                    std::size_t tamanho) {
  auto &blocos = estado.blocos;

  // cópia pq o insert pode realocar o vetor
  const BlocoMemoria buraco = blocos[indice];

  if (buraco.tamanho > tamanho) {
    const BlocoMemoria sobra{.id = 0,
                             .inicio = buraco.inicio + tamanho,
                             .tamanho = buraco.tamanho - tamanho,
                             .esta_alocado = false};

    blocos.insert(std::next(blocos.begin(), indice + 1), sobra);
  }

  blocos[indice].tamanho = tamanho;
}

// Depende de um invariante garantido pelas demais operações: nunca existem
// dois buracos adjacentes. Por isso, antes da liberação cada lado do bloco tem
// no máximo UM buraco vizinho, e olhar só os vizinhos imediatos basta.
void liberar_e_unir(EstadoMemoria &estado, std::size_t indice) {
  auto &blocos = estado.blocos;

  // transforma o bloco em buraco
  blocos[indice].id = 0;
  blocos[indice].esta_alocado = false;

  // une com o vizinho da DIREITA, se for buraco
  if (indice + 1 < blocos.size() && !blocos[indice + 1].esta_alocado) {
    blocos[indice].tamanho += blocos[indice + 1].tamanho;
    blocos.erase(std::next(blocos.begin(), indice + 1));
  }

  // une com o vizinho da ESQUERDA, se for buraco: o da esquerda absorve o
  // bloco `indice`
  if (indice > 0 && !blocos[indice - 1].esta_alocado) {
    blocos[indice - 1].tamanho += blocos[indice].tamanho;
    blocos.erase(std::next(blocos.begin(), indice));
  }
}
