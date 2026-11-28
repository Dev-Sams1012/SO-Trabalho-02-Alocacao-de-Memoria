#include "destaques.hpp"

#include <algorithm>
#include <format>
#include <string_view>
#include <variant>

#include "comando.hpp"
#include "modelos/estado_memoria.hpp"
#include "modelos/fit_alg.hpp"
#include "resultado_execucao.hpp"

namespace {

std::string_view nome_algoritmo(FitAlg algoritmo) {
  switch (algoritmo) {
  case FitAlg::FIRST:
    return "First Fit";
  case FitAlg::BEST:
    return "Best Fit";
  case FitAlg::WORST:
    return "Worst Fit";
  case FitAlg::NEXT:
    return "Next Fit";
  }
  return "?";
}

std::string descrever(const BlocoMemoria &bloco) {
  return std::format("@{} (+{})", bloco.inicio, bloco.tamanho);
}

QuadroMemoria criar_quadro(const EstadoMemoria &estado, std::string titulo,
                           bool exibir_ponteiro) {
  QuadroMemoria quadro;
  quadro.titulo = std::move(titulo);
  quadro.tamanho_total = estado.tamanho_total;

  quadro.blocos.reserve(estado.blocos.size());
  for (const BlocoMemoria &bloco : estado.blocos)
    quadro.blocos.push_back(BlocoVisual{.bloco = bloco});

  if (exibir_ponteiro)
    quadro.ponteiro_next_fit = estado.ponteiro_next_fit;

  return quadro;
}

BlocoVisual *buscar_por_inicio(QuadroMemoria &quadro, std::size_t inicio) {
  for (BlocoVisual &visual : quadro.blocos)
    if (visual.bloco.inicio == inicio)
      return &visual;
  return nullptr;
}

BlocoVisual *buscar_por_id(QuadroMemoria &quadro, std::size_t id) {
  for (BlocoVisual &visual : quadro.blocos)
    if (visual.bloco.esta_alocado && visual.bloco.id == id)
      return &visual;
  return nullptr;
}

// Bloco que contém o endereço (o buraco onde um bloco liberado foi parar).
BlocoVisual *buscar_contendo(QuadroMemoria &quadro, std::size_t endereco) {
  for (BlocoVisual &visual : quadro.blocos) {
    const BlocoMemoria &bloco = visual.bloco;
    if (endereco >= bloco.inicio && endereco < bloco.inicio + bloco.tamanho)
      return &visual;
  }
  return nullptr;
}

// Contexto comum aos tratadores de cada tipo de resultado.
struct Montador {
  const Simulacao &simulacao;
  bool exibir_ponteiro;
  VisaoPasso &visao;

  const EstadoMemoria &anterior() const { return *simulacao.estado_anterior(); }

  void operator()(std::monostate) const {}

  void operator()(const ResultadoAlocacao &alocacao) const {
    const PassoRoteiro *passo = simulacao.comando_atual();
    const auto *comando =
        passo ? std::get_if<ComandoAlloc>(&passo->comando) : nullptr;
    const std::string_view algoritmo =
        comando ? nome_algoritmo(comando->algoritmo) : "busca";

    QuadroMemoria antes =
        criar_quadro(anterior(), std::format("Antes · busca {}", algoritmo),
                     exibir_ponteiro);

    std::string lista;
    for (std::size_t i = 0; i < alocacao.buracos_examinados.size(); ++i) {
      const std::size_t inicio = alocacao.buracos_examinados[i];
      BlocoVisual *buraco = buscar_por_inicio(antes, inicio);
      if (!buraco)
        continue;

      buraco->ordem_exame = i + 1;
      buraco->destaque = inicio == alocacao.buraco_escolhido
                             ? Destaque::escolhido
                             : Destaque::examinado;

      if (!lista.empty())
        lista += ", ";
      lista += descrever(buraco->bloco);
    }

    visao.observacoes.push_back(std::format("{} buraco(s) examinado(s): {}",
                                            alocacao.buracos_examinados.size(),
                                            lista));

    if (comando && comando->algoritmo == FitAlg::NEXT)
      visao.observacoes.push_back(std::format(
          "Next Fit partiu do ponteiro em @{} e agora aponta para @{}",
          anterior().ponteiro_next_fit, simulacao.estado().ponteiro_next_fit));

    if (BlocoVisual *novo = buscar_por_id(visao.depois, alocacao.id)) {
      novo->destaque = Destaque::novo;

      std::string texto =
          std::format("bloco {} criado em @{} (+{})", alocacao.id,
                      alocacao.inicio, alocacao.tamanho);

      // a sobra do buraco escolhido continua livre logo depois do bloco
      if (BlocoVisual *sobra = buscar_por_inicio(
              visao.depois, alocacao.inicio + alocacao.tamanho);
          sobra && !sobra->bloco.esta_alocado)
        texto += std::format("; sobra livre {}", descrever(sobra->bloco));

      visao.observacoes.push_back(std::move(texto));
    }

    visao.depois.titulo = std::format("Depois · bloco {} alocado", alocacao.id);
    visao.antes = std::move(antes);
  }

  void operator()(const DetalhesLiberacao &liberacao) const {
    QuadroMemoria antes =
        criar_quadro(anterior(), "Antes · bloco a liberar", exibir_ponteiro);

    if (BlocoVisual *bloco = buscar_por_id(antes, liberacao.id))
      bloco->destaque = Destaque::liberado;

    visao.observacoes.push_back(std::format("bloco {} liberado: @{} (+{})",
                                            liberacao.id, liberacao.inicio,
                                            liberacao.tamanho));

    BlocoVisual *buraco = buscar_contendo(visao.depois, liberacao.inicio);
    if (buraco && buraco->bloco.tamanho > liberacao.tamanho) {
      buraco->destaque = Destaque::coalescido;

      // quantos trechos do estado anterior foram unidos nesse buraco
      const BlocoMemoria &unido = buraco->bloco;
      const auto trechos =
          std::ranges::count_if(anterior().blocos, [&](const BlocoMemoria &b) {
            return b.inicio >= unido.inicio &&
                   b.inicio < unido.inicio + unido.tamanho;
          });

      visao.observacoes.push_back(std::format(
          "coalescência: {} trechos unidos em {}", trechos, descrever(unido)));
      visao.depois.titulo = "Depois · buracos vizinhos unidos";
    } else {
      if (buraco)
        buraco->destaque = Destaque::liberado;
      visao.observacoes.push_back(
          "sem buracos vizinhos: não houve coalescência");
      visao.depois.titulo = "Depois · bloco virou buraco";
    }

    visao.antes = std::move(antes);
  }

  void operator()(const ResultadoDesfragmentacao &desfragmentacao) const {
    QuadroMemoria antes =
        criar_quadro(anterior(), "Antes · desfragmentação", exibir_ponteiro);

    for (const std::size_t id : desfragmentacao.ids_movidos) {
      BlocoVisual *origem = buscar_por_id(antes, id);
      BlocoVisual *destino = buscar_por_id(visao.depois, id);

      if (origem)
        origem->destaque = Destaque::movido;

      if (destino) {
        destino->destaque = Destaque::movido;
        if (origem) {
          destino->inicio_anterior = origem->bloco.inicio;
          visao.observacoes.push_back(std::format("bloco {}: @{} → @{}", id,
                                                  origem->bloco.inicio,
                                                  destino->bloco.inicio));
        }
      }
    }

    if (desfragmentacao.ids_movidos.empty())
      visao.observacoes.push_back("nenhum bloco precisou ser movido");

    visao.observacoes.push_back(std::format(
        "{} bloco(s) movido(s), {} bytes deslocados",
        desfragmentacao.blocos_movidos, desfragmentacao.memoria_deslocada));

    if (exibir_ponteiro)
      visao.observacoes.push_back("ponteiro Next Fit reiniciado em @0");

    visao.depois.titulo = "Depois · memória compactada";
    visao.antes = std::move(antes);
  }

  // stats nunca vira passo do roteiro; não há nada a destacar
  void operator()(const EstatisticasMemoria &) const {}
};

} // namespace

bool roteiro_usa_next_fit(const std::vector<PassoRoteiro> &passos) {
  return std::ranges::any_of(passos, [](const PassoRoteiro &passo) {
    const auto *alloc = std::get_if<ComandoAlloc>(&passo.comando);
    return alloc && alloc->algoritmo == FitAlg::NEXT;
  });
}

VisaoPasso montar_visao_passo(const Simulacao &simulacao,
                              bool exibir_ponteiro_next_fit) {
  VisaoPasso visao;
  visao.depois = criar_quadro(simulacao.estado(), "Estado atual",
                              exibir_ponteiro_next_fit);

  const ResultadoExecucao *resultado = simulacao.resultado_atual();
  const EstadoMemoria *anterior = simulacao.estado_anterior();

  if (!resultado || !anterior)
    return visao;

  if (!resultado->sucesso) {
    visao.observacoes.push_back(
        "a memória não foi alterada (nem IDs, nem ponteiro Next Fit)");
    return visao;
  }

  std::visit(Montador{simulacao, exibir_ponteiro_next_fit, visao},
             resultado->detalhes);
  return visao;
}
