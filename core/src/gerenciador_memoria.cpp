#include "gerenciador_memoria.hpp"
#include "bloco_memoria.hpp"
#include "estado_memoria.hpp"

#include <algorithm>
#include <expected>
#include <format>
#include <iomanip>
#include <ranges>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

GerenciadorMemoria::GerenciadorMemoria(FabricaEstrategia fabrica)
    : fabrica_(std::move(fabrica)) {}

std::expected<void, std::string> GerenciadorMemoria::init(std::size_t tamanho) {
  if (tamanho == 0) {
    return std::unexpected("O tamanho da memória deve ser maior que zero.");
  }

  EstadoMemoria novo_estado;

  novo_estado.tamanho_total = tamanho;

  BlocoMemoria bloco_inicial{.tamanho = tamanho};

  novo_estado.blocos.emplace_back(bloco_inicial);

  estado_ = std::move(novo_estado);

  return {};
}

EstatisticasMemoria GerenciadorMemoria::stats() const {
  EstatisticasMemoria estatisticas;

  std::size_t memoria_ocupada = std::ranges::fold_left(
      estado_.blocos, 0, [](std::size_t total, const BlocoMemoria &bloco) {
        return total + (bloco.esta_alocado ? bloco.tamanho : 0);
      });

  estatisticas.memoria_ocupada = memoria_ocupada;

  std::size_t memoria_livre = estado_.tamanho_total - memoria_ocupada;

  estatisticas.memoria_livre = memoria_livre;

  if (estado_.tamanho_total > 0) {
    estatisticas.percentual_uso =
        static_cast<double>(memoria_ocupada) / estado_.tamanho_total * 100.0;
  }

  std::size_t quantidade_buracos = std::ranges::count_if(
      estado_.blocos, [](bool esta_alocado) { return !esta_alocado; },
      &BlocoMemoria::esta_alocado);

  estatisticas.quantidade_buracos = quantidade_buracos;

  auto buracos =
      estado_.blocos | std::views::filter([](const BlocoMemoria &bloco) {
        return !bloco.esta_alocado;
      });

  auto maior_buraco =
      std::ranges::max_element(buracos, {}, &BlocoMemoria::tamanho);

  if (maior_buraco != buracos.end()) {
    estatisticas.maior_buraco = maior_buraco->tamanho;
  }

  return estatisticas;
}

// Marca o bloco `i` como livre e une o buraco resultante com os vizinhos
// livres. Mantém o vetor ordenado e a memória coberta sem lacunas.
//
// Depende de um invariante garantido pelas demais operações: nunca existem
// dois buracos adjacentes. Por isso, antes da liberação cada lado do bloco tem
// no máximo UM buraco vizinho, e olhar só os vizinhos imediatos basta.
void liberar_e_unir(EstadoMemoria &estado, std::size_t i) {
  auto &blocos = estado.blocos;

  // transforma o bloco em buraco
  blocos[i].id = 0;
  blocos[i].esta_alocado = false;

  // une com o vizinho da DIREITA, se for buraco.
  if (i + 1 < blocos.size() && !blocos[i + 1].esta_alocado) {
    blocos[i].tamanho += blocos[i + 1].tamanho;
    blocos.erase(blocos.begin() + i + 1);
  }

  // une com o vizinho da ESQUERDA, se for buraco: o da esquerda absorve o
  // bloco `i`
  if (i > 0 && !blocos[i - 1].esta_alocado) {
    blocos[i - 1].tamanho += blocos[i].tamanho;
    blocos.erase(blocos.begin() + i);
  }
}

std::expected<void, std::string> GerenciadorMemoria::free_id(std::size_t id) {
  if (estado_.tamanho_total == 0) {
    return std::unexpected("memória não inicializada (use init)");
  }

  // só blocos alocados têm id válido
  for (std::size_t i = 0; i < estado_.blocos.size(); ++i) {
    const BlocoMemoria &bloco = estado_.blocos[i];
    if (bloco.esta_alocado && bloco.id == id) {
      liberar_e_unir(estado_, i);
      return {};
    }
  }

  return std::unexpected("id " + std::to_string(id) + " inexistente");
}

std::expected<void, std::string>
GerenciadorMemoria::free_addr(std::size_t endereco) {
  if (estado_.tamanho_total == 0) {
    return std::unexpected("memória não inicializada (use init)");
  }

  // o endereço precisa ser exatamente o INÍCIO de um bloco alocado
  for (std::size_t i = 0; i < estado_.blocos.size(); ++i) {
    const BlocoMemoria &bloco = estado_.blocos[i];
    if (bloco.esta_alocado && bloco.inicio == endereco) {
      liberar_e_unir(estado_, i);
      return {};
    }
  }

  return std::unexpected("endereço " + std::to_string(endereco) +
                         " não é o início de um bloco alocado");
}

std::string GerenciadorMemoria::show() const {
  if (estado_.tamanho_total == 0) {
    return "Memória não inicializada.\n";
  }

  std::string mapa_fisico(estado_.tamanho_total, '.');
  std::string mapa_ids(estado_.tamanho_total, '.');

  // Símbolos para representar os IDs na linha do mapa
  constexpr std::string_view simbolos = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

  for (const BlocoMemoria &bloco : estado_.blocos) {
    if (!bloco.esta_alocado) {
      continue;
    }

    char simbolo_id = bloco.id < simbolos.size() ? simbolos[bloco.id] : '?';

    for (std::size_t i = bloco.inicio; i < bloco.inicio + bloco.tamanho; ++i) {
      mapa_fisico[i] = '#';
      mapa_ids[i] = simbolo_id;
    }
  }

  const EstatisticasMemoria estatisticas = stats();

  std::ostringstream saida;

  const std::string separador(estado_.tamanho_total + 2, '-');

  saida << "Mapa de Memória (" << estado_.tamanho_total << " bytes)\n";
  saida << separador << '\n';

  saida << '[' << mapa_fisico << "]\n";
  saida << '[' << mapa_ids << "]\n";

  saida << separador << '\n';

  // Informações dos blocos alocados
  saida << "Blocos ativos: ";

  bool primeiro = true;

  for (const BlocoMemoria &bloco : estado_.blocos) {
    if (!bloco.esta_alocado) {
      continue;
    }

    if (!primeiro) {
      saida << " | ";
    }

    saida << "[id=" << bloco.id << "] " << '@' << bloco.inicio << " +"
          << bloco.tamanho << "B"
          << " (usado=" << bloco.tamanho << "B)";

    primeiro = false;
  }

  if (primeiro) {
    saida << "Nenhum";
  }

  // Estatísticas
  saida << "\n== Estatísticas ==\n";

  saida << "Tamanho total: " << estado_.tamanho_total << " bytes\n";

  saida << "Ocupado: " << estatisticas.memoria_ocupada
        << " bytes | Livre: " << estatisticas.memoria_livre << " bytes\n";

  saida << "Buracos (fragmentação externa): " << estatisticas.quantidade_buracos
        << '\n';

  saida << "Maior buraco livre: " << estatisticas.maior_buraco << " bytes\n";

  saida << "Uso efetivo: " << std::fixed << std::setprecision(2)
        << estatisticas.percentual_uso << "%\n";

  return saida.str();
}

std::expected<ResultadoAlocacao, std::string>
GerenciadorMemoria::alloc(std::size_t tamanho, FitAlg algoritmo) {
  if (estado_.tamanho_total == 0) {
    return std::unexpected("Memória não inicializada. Use init primeiro.");
  }

  if (tamanho == 0) {
    return std::unexpected("O tamanho da alocação deve ser maior que zero.");
  }

  if (!fabrica_) {
    return std::unexpected("Nenhuma fábrica de estratégias foi configurada.");
  }

  auto estrategia = fabrica_(algoritmo);

  if (!estrategia) {
    return std::unexpected("Algoritmo de alocação indisponível.");
  }

  const ResultadoBusca busca = estrategia->buscar(estado_, tamanho);

  if (!busca.escolhido.has_value()) {
    const EstatisticasMemoria estatisticas = stats();

    return std::unexpected(std::format(
        "sem espaço contíguo para {} bytes (livre total: {}, maior buraco: {})",
        tamanho, estatisticas.memoria_livre, estatisticas.maior_buraco));
  }

  const std::size_t indice = *busca.escolhido;

  ResultadoAlocacao resultado;

  // converte índices em endereços antes de dividir o buraco, pois o insert
  // desloca os índices dos blocos seguintes
  for (std::size_t indice_examinado : busca.examinados) {
    resultado.buracos_examinados.emplace_back(
        estado_.blocos[indice_examinado].inicio);
  }

  // cópia pq o insert pode realocar o vetor
  const BlocoMemoria buraco = estado_.blocos[indice];

  resultado.buraco_escolhido = buraco.inicio;

  // divide o buraco e a sobra continua livre
  if (buraco.tamanho > tamanho) {
    BlocoMemoria sobra{.id = 0,
                       .inicio = buraco.inicio + tamanho,
                       .tamanho = buraco.tamanho - tamanho,
                       .esta_alocado = false};

    estado_.blocos.insert(std::next(estado_.blocos.begin(), indice + 1), sobra);
  }

  // bloco alocado ocupa sempre o início do buraco escolhido
  BlocoMemoria &novo_bloco = estado_.blocos[indice];

  novo_bloco.id = estado_.proximo_id++; // sequencial
  novo_bloco.inicio = buraco.inicio;
  novo_bloco.tamanho = tamanho;
  novo_bloco.esta_alocado = true;

  // ponteiro vai para o fim do novo bloco
  estado_.ponteiro_next_fit = novo_bloco.inicio + novo_bloco.tamanho;

  resultado.id = novo_bloco.id;
  resultado.inicio = novo_bloco.inicio;
  resultado.tamanho = novo_bloco.tamanho;

  return resultado;
}

// Posições possíveis dos blocos:
// - colado_inicio: todos juntos no começo (END).
// - colado_fim: todos juntos no final (INIT).
struct PosicoesExtremas {
  std::vector<std::size_t> colado_inicio;
  std::vector<std::size_t> colado_fim;
};

PosicoesExtremas calcular_posicoes(const std::vector<BlocoMemoria> &alocados,
                                   std::size_t memoria_livre) {
  PosicoesExtremas posicoes;
  posicoes.colado_inicio.reserve(alocados.size());
  posicoes.colado_fim.reserve(alocados.size());

  std::size_t acumulado = 0;
  for (const BlocoMemoria &bloco : alocados) {
    posicoes.colado_inicio.emplace_back(acumulado);
    posicoes.colado_fim.emplace_back(memoria_livre + acumulado);
    acumulado += bloco.tamanho;
  }

  return posicoes;
}

// Calcula quantos bytes seriam deslocados em cada divisão do OPT.
std::vector<std::size_t>
custos_por_divisao(const std::vector<BlocoMemoria> &alocados,
                   const PosicoesExtremas &posicoes) {
  const std::size_t m = alocados.size();

  // Custo dos blocos colados no início.
  std::vector<std::size_t> custo_prefixo(m + 1, 0);
  for (std::size_t i = 0; i < m; ++i) {
    const bool move = posicoes.colado_inicio[i] != alocados[i].inicio;
    custo_prefixo[i + 1] = custo_prefixo[i] + (move ? alocados[i].tamanho : 0);
  }

  // Custo dos blocos colados no fim.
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

// Escolhe o menor custo; em empate, usa o maior k.
std::size_t escolher_divisao(const std::vector<std::size_t> &custos) {
  std::size_t melhor = custos.size() - 1;
  for (std::size_t k = custos.size() - 1; k-- > 0;) {
    if (custos[k] < custos[melhor]) {
      melhor = k;
    }
  }
  return melhor;
}

// END: blocos no início. INIT: blocos no fim.
// OPT: melhor divisão entre início e fim.
std::expected<ResultadoDesfragmentacao, std::string>
GerenciadorMemoria::defrag(Option opcao) {
  if (estado_.tamanho_total == 0) {
    return std::unexpected("Memória não inicializada. Use init primeiro.");
  }

  // Guarda os blocos alocados em ordem.
  std::vector<BlocoMemoria> alocados;
  for (const BlocoMemoria &bloco : estado_.blocos) {
    if (bloco.esta_alocado) {
      alocados.emplace_back(bloco);
    }
  }

  const std::size_t m = alocados.size();
  const std::size_t memoria_livre = stats().memoria_livre;
  const PosicoesExtremas posicoes = calcular_posicoes(alocados, memoria_livre);

  std::size_t k;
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

  ResultadoDesfragmentacao resultado;

  // Monta a memória reorganizada.
  std::vector<BlocoMemoria> novos_blocos;
  novos_blocos.reserve(m + 1);

  for (std::size_t i = 0; i < m; ++i) {
    if (i == k && memoria_livre > 0) {
      novos_blocos.emplace_back(BlocoMemoria{.id = 0,
                                          .inicio = posicoes.colado_inicio[i],
                                          .tamanho = memoria_livre,
                                          .esta_alocado = false});
    }

    BlocoMemoria bloco = alocados[i];
    const std::size_t destino =
        i < k ? posicoes.colado_inicio[i] : posicoes.colado_fim[i];

    if (destino != bloco.inicio) {
      ++resultado.blocos_movidos;
      resultado.memoria_deslocada += bloco.tamanho;
      resultado.ids_movidos.emplace_back(bloco.id);
      bloco.inicio = destino;
    }

    novos_blocos.emplace_back(bloco);
  }

  // No END, o buraco fica no fim.
  if (k == m && memoria_livre > 0) {
    novos_blocos.emplace_back(
        BlocoMemoria{.id = 0,
                     .inicio = estado_.tamanho_total - memoria_livre,
                     .tamanho = memoria_livre,
                     .esta_alocado = false});
  }

  estado_.blocos = std::move(novos_blocos);

  // O ponteiro do Next Fit volta para o início.
  estado_.ponteiro_next_fit = 0;

  return resultado;
}
