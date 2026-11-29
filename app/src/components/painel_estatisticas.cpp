#include "components/painel_estatisticas.hpp"

#include <cstddef>
#include <format>
#include <string>

using namespace ftxui;

namespace {

// "+8" / "-8" em verde/vermelho, ou nada se o valor não mudou.
Element variacao(std::size_t atual, std::optional<std::size_t> anterior) {
  if (!anterior || *anterior == atual)
    return text("");

  const bool subiu = atual > *anterior;
  const std::size_t diferenca = subiu ? atual - *anterior : *anterior - atual;
  return text(std::format(" {}{}", subiu ? '+' : '-', diferenca)) |
         color(subiu ? Color::Green3 : Color::Red3) | dim;
}

Element linha(std::string rotulo, std::string valor, Element delta) {
  return hbox({text(std::move(rotulo)) | dim, filler(),
               text(std::move(valor)) | bold, delta});
}

Color cor_do_uso(double percentual) {
  if (percentual >= 85.0)
    return Color::Red3;
  if (percentual >= 60.0)
    return Color::Gold1;
  return Color::Green3;
}

} // namespace

Element
desenhar_estatisticas(const EstatisticasMemoria &estatisticas,
                      const EstadoMemoria &estado,
                      const std::optional<EstatisticasMemoria> &anteriores,
                      bool exibir_ponteiro_next_fit) {
  if (estado.tamanho_total == 0)
    return text("sem dados") | dim;

  const auto antes = [&](std::size_t EstatisticasMemoria::*campo)
      -> std::optional<std::size_t> {
    if (!anteriores)
      return std::nullopt;
    return (*anteriores).*campo;
  };

  const double uso = estatisticas.percentual_uso;

  Elements linhas{
      linha("Tamanho total", std::format("{} B", estado.tamanho_total),
            text("")),
      linha("Ocupada", std::format("{} B", estatisticas.memoria_ocupada),
            variacao(estatisticas.memoria_ocupada,
                     antes(&EstatisticasMemoria::memoria_ocupada))),
      linha("Livre", std::format("{} B", estatisticas.memoria_livre),
            variacao(estatisticas.memoria_livre,
                     antes(&EstatisticasMemoria::memoria_livre))),
      linha("Buracos", std::to_string(estatisticas.quantidade_buracos),
            variacao(estatisticas.quantidade_buracos,
                     antes(&EstatisticasMemoria::quantidade_buracos))),
      linha("Maior buraco", std::format("{} B", estatisticas.maior_buraco),
            variacao(estatisticas.maior_buraco,
                     antes(&EstatisticasMemoria::maior_buraco))),
      hbox({text("Uso ") | dim,
            gauge(static_cast<float>(uso / 100.0)) | color(cor_do_uso(uso)) |
                flex,
            text(std::format(" {:.2f}%", uso)) | bold}),
      separatorLight(),
      linha("Próximo ID", std::to_string(estado.proximo_id), text("")),
  };

  if (exibir_ponteiro_next_fit)
    linhas.push_back(
        hbox({text("Ponteiro ") | dim, text("▼") | color(Color::Orange1),
              text(" Next Fit") | dim, filler(),
              text(std::format("@{}", estado.ponteiro_next_fit)) | bold |
                  color(Color::Orange1)}));

  return vbox(std::move(linhas));
}
