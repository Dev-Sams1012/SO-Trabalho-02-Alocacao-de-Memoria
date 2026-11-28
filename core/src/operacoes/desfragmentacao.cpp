#include "desfragmentacao.hpp"

#include <cstddef>

#include "calculo_estatisticas.hpp"

namespace {

// Posições possíveis dos blocos:
// - colado_inicio: todos juntos no começo (END)
// - colado_fim: todos juntos no final (INIT)
struct PosicoesExtremas {
  std::vector<std::size_t> colado_inicio;
  std::vector<std::size_t> colado_fim;
};

std::vector<BlocoMemoria> blocos_alocados(const EstadoMemoria &estado) {
  // o vetor de blocos já está em ordem crescente de endereço
  std::vector<BlocoMemoria> alocados;
  for (const BlocoMemoria &bloco : estado.blocos) {
    if (bloco.esta_alocado) {
      alocados.push_back(bloco);
    }
  }
  return alocados;
}

PosicoesExtremas calcular_posicoes(const std::vector<BlocoMemoria> &alocados,
                                   std::size_t memoria_livre) {
  PosicoesExtremas posicoes;
  posicoes.colado_inicio.reserve(alocados.size());
  posicoes.colado_fim.reserve(alocados.size());

  std::size_t acumulado = 0;
  for (const BlocoMemoria &bloco : alocados) {
    posicoes.colado_inicio.push_back(acumulado);
    posicoes.colado_fim.push_back(memoria_livre + acumulado);
    acumulado += bloco.tamanho;
  }

  return posicoes;
}

// calcula quantos bytes seriam deslocados em cada divisão do OPT
std::vector<std::size_t>
custos_por_divisao(const std::vector<BlocoMemoria> &alocados,
                   const PosicoesExtremas &posicoes) {
  const std::size_t m = alocados.size();

  // custo_prefixo[k]: custo dos k primeiros blocos colados no início
  std::vector<std::size_t> custo_prefixo(m + 1, 0);
  for (std::size_t i = 0; i < m; ++i) {
    const bool move = posicoes.colado_inicio[i] != alocados[i].inicio;
    custo_prefixo[i + 1] = custo_prefixo[i] + (move ? alocados[i].tamanho : 0);
  }

  // custo_sufixo[k]: custo dos blocos k..m-1 colados no fim
  std::vector<std::size_t> custo_sufixo(m + 1, 0);
  for (std::size_t i = m; i-- > 0;) {
    const bool move = posicoes.colado_fim[i] != alocados[i].inicio;
    custo_sufixo[i] = custo_sufixo[i + 1] + (move ? alocados[i].tamanho : 0);
  }

  std::vector<std::size_t> custos(m + 1);
  for (std::size_t k = 0; k <= m; ++k) {
    custos[k] = custo_prefixo[k] + custo_sufixo[k];
  }

  return custos;
}

// escolhe o menor custo; em empate, usa o maior k
std::size_t escolher_divisao(const std::vector<std::size_t> &custos) {
  std::size_t melhor = custos.size() - 1;
  for (std::size_t k = custos.size() - 1; k-- > 0;) {
    if (custos[k] < custos[melhor]) {
      melhor = k;
    }
  }
  return melhor;
}

BlocoMemoria criar_buraco(std::size_t inicio, std::size_t tamanho) {
  return BlocoMemoria{
      .id = 0, .inicio = inicio, .tamanho = tamanho, .esta_alocado = false};
}

} // namespace

// END: blocos no início. INIT: blocos no fim
// OPT: melhor divisão entre início e fim
PlanoDesfragmentacao planejar_desfragmentacao(const EstadoMemoria &estado,
                                              Option opcao) {
  const std::vector<BlocoMemoria> alocados = blocos_alocados(estado);
  const std::size_t m = alocados.size();
  const std::size_t memoria_livre = calcular_estatisticas(estado).memoria_livre;
  const PosicoesExtremas posicoes = calcular_posicoes(alocados, memoria_livre);

  std::size_t k = 0;
  switch (opcao) {
  case Option::INIT:
    k = 0;
    break;
  case Option::END:
    k = m;
    break;
  case Option::OPT:
    k = escolher_divisao(custos_por_divisao(alocados, posicoes));
    break;
  }

  PlanoDesfragmentacao plano;
  plano.novos_blocos.reserve(m + 1);

  // monta o novo vetor: k blocos, o buraco único (se houver) e o restante
  for (std::size_t i = 0; i < m; ++i) {
    if (i == k && memoria_livre > 0) {
      plano.novos_blocos.push_back(
          criar_buraco(posicoes.colado_inicio[i], memoria_livre));
    }

    BlocoMemoria bloco = alocados[i];
    const std::size_t destino =
        i < k ? posicoes.colado_inicio[i] : posicoes.colado_fim[i];

    // um bloco conta como movido se o endereço inicial mudou
    if (destino != bloco.inicio) {
      ++plano.resultado.blocos_movidos;
      plano.resultado.memoria_deslocada += bloco.tamanho;
      plano.resultado.ids_movidos.push_back(bloco.id);
      bloco.inicio = destino;
    }

    plano.novos_blocos.push_back(bloco);
  }

  // o buraco fica no fim
  if (k == m && memoria_livre > 0) {
    plano.novos_blocos.push_back(
        criar_buraco(estado.tamanho_total - memoria_livre, memoria_livre));
  }

  return plano;
}
