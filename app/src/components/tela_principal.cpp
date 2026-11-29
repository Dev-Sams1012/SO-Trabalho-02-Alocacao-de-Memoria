#include "components/tela_principal.hpp"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>

#include "destaques.hpp"
#include "gerenciador_memoria.hpp"
#include "components/mapa_memoria.hpp"
#include "components/painel_estatisticas.hpp"
#include "resultado_execucao.hpp"
#include "roteiro.hpp"
#include "components/tabela_blocos.hpp"

using namespace ftxui;

namespace {

// Painel de estatísticas: até 46 colunas, encolhendo em terminais estreitos.
int largura_painel_lateral(int largura_terminal) {
  return std::clamp(largura_terminal * 2 / 5, 30, 46);
}

// Estatísticas de um estado qualquer (o anterior ao passo), calculadas pelo
// próprio core para não duplicar a regra aqui.
std::optional<EstatisticasMemoria>
estatisticas_anteriores(const Simulacao &simulacao) {
  const EstadoMemoria *anterior = simulacao.estado_anterior();
  if (!anterior || anterior->tamanho_total == 0)
    return std::nullopt;

  GerenciadorMemoria leitor{nullptr};
  leitor.restaurar(*anterior);
  return leitor.stats();
}

Element desenhar_cabecalho(const Simulacao &simulacao,
                           const ConfiguracaoTela &configuracao) {
  const std::size_t passo = simulacao.passo_atual();
  const std::size_t total = simulacao.total_passos();
  const float progresso =
      total == 0 ? 0.0f : static_cast<float>(passo) / static_cast<float>(total);

  const PassoRoteiro *proximo = simulacao.proximo_comando();
  Element texto_proximo =
      proximo ? hbox({text("próximo: ") | dim, text(proximo->texto)})
              : text("fim do roteiro") | dim;

  Element titulo = hbox({
      text(" Simulador de Alocação de Memória ") | bold | inverted,
      text(" "),
      text(configuracao.nome_roteiro) | dim | flex_shrink,
      text(" "),
      filler(),
      texto_proximo,
      text("  "),
      text(std::format("Passo {}/{} ", passo, total)) | bold,
  });

  return vbox({titulo, gauge(progresso) | color(Color::DodgerBlue3)});
}

Element desenhar_comando(const Simulacao &simulacao) {
  const PassoRoteiro *atual = simulacao.comando_atual();
  const ResultadoExecucao *resultado = simulacao.resultado_atual();

  if (!atual || !resultado)
    return text("Nenhum comando executado ainda — avance para começar") | dim;

  Element linha_atual =
      hbox({text("Comando: ") | dim, text(atual->texto) | bold,
            text(std::format("  (linha {})", atual->linha)) | dim});

  Element linha_resultado =
      resultado->sucesso
          ? hbox({text("✔ ") | color(Color::Green3),
                  paragraph(resultado->mensagem) | color(Color::Green3)})
          : hbox({text("✘ ") | color(Color::Red3),
                  paragraph(resultado->mensagem) | color(Color::Red3) | bold});

  return vbox({linha_atual, linha_resultado});
}

Element desenhar_observacoes(const VisaoPasso &visao) {
  if (visao.observacoes.empty())
    return text("");

  Elements linhas;
  for (const std::string &observacao : visao.observacoes)
    linhas.push_back(hbox({text("• ") | dim, paragraph(observacao)}));
  return vbox(std::move(linhas));
}

// Comando executado e resultado à esquerda; o que mudou na memória à direita.
Element desenhar_passo(const Simulacao &simulacao, const VisaoPasso &visao) {
  return hbox({
             desenhar_comando(simulacao) | flex,
             separatorLight(),
             desenhar_observacoes(visao) | flex,
         }) |
         border;
}

Element desenhar_mapas(const VisaoPasso &visao, int largura,
                       bool exibir_ponteiro_next_fit) {
  Elements partes;

  if (visao.antes) {
    partes.push_back(desenhar_mapa(*visao.antes, largura));
    partes.push_back(separatorLight());
  }

  partes.push_back(desenhar_mapa(visao.depois, largura));
  partes.push_back(separatorLight());
  partes.push_back(desenhar_legenda(exibir_ponteiro_next_fit));

  return window(text(" Mapa de memória "), vbox(std::move(partes)));
}

} // namespace

Element desenhar_tela(const Simulacao &simulacao,
                      const ConfiguracaoTela &configuracao, Element controles) {
  const VisaoPasso visao =
      montar_visao_passo(simulacao, configuracao.exibir_ponteiro_next_fit);

  // a window gasta uma coluna de borda de cada lado
  const int largura_mapa = std::max(10, configuracao.largura_terminal - 2);

  Element tabela =
      window(text(" Blocos "),
             desenhar_tabela_blocos(visao.depois) | vscroll_indicator | frame) |
      flex;

  Element lateral =
      window(text(" Estatísticas "),
             desenhar_estatisticas(simulacao.estatisticas(), simulacao.estado(),
                                   estatisticas_anteriores(simulacao),
                                   configuracao.exibir_ponteiro_next_fit)) |
      size(WIDTH, EQUAL, largura_painel_lateral(configuracao.largura_terminal));

  return vbox({
      desenhar_cabecalho(simulacao, configuracao),
      desenhar_passo(simulacao, visao),
      desenhar_mapas(visao, largura_mapa,
                     configuracao.exibir_ponteiro_next_fit),
      hbox({tabela, lateral}) | flex,
      std::move(controles),
  });
}
