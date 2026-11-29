#include "intervalo.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <system_error>

std::expected<double, std::string>
interpretar_intervalo(std::string_view texto) {
  // Tira espaços das pontas.
  while (!texto.empty() && texto.front() == ' ')
    texto.remove_prefix(1);
  while (!texto.empty() && texto.back() == ' ')
    texto.remove_suffix(1);

  // O enunciado dá o exemplo "0,5": aceitamos vírgula e ponto.
  std::string normalizado(texto);
  std::ranges::replace(normalizado, ',', '.');

  double valor = 0.0;
  const char *fim = normalizado.data() + normalizado.size();
  const auto [ptr, erro] = std::from_chars(normalizado.data(), fim, valor);

  // ptr != fim pega lixo depois do número ("0,5s"); isfinite recusa "inf" e
  // "nan", que o from_chars aceita.
  if (normalizado.empty() || erro != std::errc{} || ptr != fim ||
      !std::isfinite(valor)) {
    return std::unexpected("intervalo inválido: '" + std::string(texto) +
                           "' (use um número, por exemplo 0,5)");
  }
  if (valor < intervalo_minimo) {
    return std::unexpected("intervalo mínimo: " +
                           formatar_intervalo(intervalo_minimo) + " s");
  }
  if (valor > intervalo_maximo) {
    return std::unexpected("intervalo máximo: " +
                           formatar_intervalo(intervalo_maximo) + " s");
  }
  return valor;
}

std::string formatar_intervalo(double segundos) {
  // {:g} remove zeros à direita (0.5, 2, 0.05); depois troca o ponto.
  std::string texto = std::format("{:g}", segundos);
  std::ranges::replace(texto, '.', ',');
  return texto;
}