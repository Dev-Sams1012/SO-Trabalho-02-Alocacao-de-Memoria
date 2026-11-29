#include "components/tabela_blocos.hpp"

#include <format>
#include <string>
#include <vector>

#include <ftxui/dom/table.hpp>

#include "paleta.hpp"

using namespace ftxui;

namespace {

std::string texto_do_destaque(const BlocoVisual &visual) {
  std::string texto{nome_do_destaque(visual.destaque)};

  if (visual.destaque == Destaque::movido && visual.inicio_anterior)
    texto += std::format(" (de @{})", *visual.inicio_anterior);

  return texto;
}

} // namespace

Element desenhar_tabela_blocos(const QuadroMemoria &quadro) {
  if (quadro.blocos.empty())
    return text("nenhum bloco") | dim;

  std::vector<std::vector<std::string>> linhas{
      {"ID", "Início", "Fim", "Tamanho", "Estado", "Passo atual"}};

  for (const BlocoVisual &visual : quadro.blocos) {
    const BlocoMemoria &bloco = visual.bloco;
    linhas.push_back({
        bloco.esta_alocado ? std::to_string(bloco.id) : "—",
        std::to_string(bloco.inicio),
        std::to_string(bloco.inicio + bloco.tamanho - 1),
        std::format("{} B", bloco.tamanho),
        bloco.esta_alocado ? "alocado" : "livre",
        texto_do_destaque(visual),
    });
  }

  Table tabela(std::move(linhas));

  // espaço entre colunas em vez de separadores: as linhas verticais da
  // tabela se fundiriam com a borda da janela
  tabela.SelectAll().DecorateCells([](Element celula) {
    return hbox({text(" "), std::move(celula), text(" ")});
  });
  tabela.SelectRow(0).Decorate(bold);
  tabela.SelectRow(0).BorderBottom(LIGHT);
  tabela.SelectColumns(0, 3).DecorateCells(align_right);

  for (std::size_t i = 0; i < quadro.blocos.size(); ++i) {
    const BlocoVisual &visual = quadro.blocos[i];
    const int linha = static_cast<int>(i) + 1;

    if (!visual.bloco.esta_alocado)
      tabela.SelectRow(linha).Decorate(dim);

    if (visual.destaque != Destaque::nenhum)
      tabela.SelectRow(linha).Decorate(color(cor_do_destaque(visual.destaque)) |
                                       bold);
  }

  return tabela.Render();
}
