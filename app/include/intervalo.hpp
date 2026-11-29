#pragma once

#include <expected>
#include <string>
#include <string_view>

// Limites do intervalo da reprodução automática, em segundos. O mínimo evita
// passos mais rápidos que a taxa de atualização da tela.
inline constexpr double intervalo_minimo = 0.05;
inline constexpr double intervalo_maximo = 60.0;

// Lê o intervalo digitado pelo usuário. Aceita vírgula ou ponto como separador
// decimal ("0,5" e "0.5"). Rejeita texto que não é número, valores fora de
// [intervalo_minimo, intervalo_maximo], "inf" e "nan".
std::expected<double, std::string> interpretar_intervalo(std::string_view texto);

// Texto para exibir, com vírgula decimal: 0.5 -> "0,5", 2 -> "2".
std::string formatar_intervalo(double segundos);