#include "calculo_estatisticas.hpp"

#include <algorithm>
#include <ranges>

#include "modelos/bloco_memoria.hpp"

EstatisticasMemoria calcular_estatisticas(const EstadoMemoria &estado) {
  EstatisticasMemoria estatisticas;

  const std::size_t memoria_ocupada = std::ranges::fold_left(
      estado.blocos, std::size_t{0},
      [](std::size_t total, const BlocoMemoria &bloco) {
        return total + (bloco.esta_alocado ? bloco.tamanho : 0);
      });

  estatisticas.memoria_ocupada = memoria_ocupada;
  estatisticas.memoria_livre = estado.tamanho_total - memoria_ocupada;

  // Uso efetivo = ocupado / tamanho total
  if (estado.tamanho_total > 0) {
    estatisticas.percentual_uso =
        static_cast<double>(memoria_ocupada) / estado.tamanho_total * 100.0;
  }

  auto buracos =
      estado.blocos | std::views::filter([](const BlocoMemoria &bloco) {
        return !bloco.esta_alocado;
      });

  // Buracos = número de blocos livres (fragmentação externa)
  estatisticas.quantidade_buracos =
      static_cast<std::size_t>(std::ranges::distance(buracos));

  const auto maior_buraco =
      std::ranges::max_element(buracos, {}, &BlocoMemoria::tamanho);

  if (maior_buraco != buracos.end()) {
    estatisticas.maior_buraco = maior_buraco->tamanho;
  }

  return estatisticas;
}
