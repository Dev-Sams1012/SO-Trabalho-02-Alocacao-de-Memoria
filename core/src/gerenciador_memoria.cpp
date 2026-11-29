#include "gerenciador_memoria.hpp"

#include <format>
#include <utility>

#include "formatacao/formatacao_memoria.hpp"
#include "modelos/bloco_memoria.hpp"
#include "modelos/estado_memoria.hpp"
#include "operacoes/calculo_estatisticas.hpp"
#include "operacoes/desfragmentacao.hpp"
#include "operacoes/operacoes_blocos.hpp"

// O GerenciadorMemoria é a fachada do core: valida as entradas, orquestra as
// operações e é o único que altera o EstadoMemoria. Os algoritmos ficam em
// arquivos próprios:
//   - operacoes_blocos:     divisão de buraco e coalescência;
//   - desfragmentacao:      cálculo do novo layout do defrag;
//   - calculo_estatisticas: métricas do stats;
//   - formatacao_memoria:   texto do show.

GerenciadorMemoria::GerenciadorMemoria(FabricaEstrategia fabrica)
    : fabrica_(std::move(fabrica)) {}

std::expected<void, std::string> GerenciadorMemoria::init(std::size_t tamanho) {
  if (tamanho == 0) {
    return std::unexpected("O tamanho da memória deve ser maior que zero.");
  }

  // estado novo: reinicia também o contador de ids e o ponteiro do Next Fit
  EstadoMemoria novo_estado;
  novo_estado.tamanho_total = tamanho;
  novo_estado.blocos.push_back(BlocoMemoria{.tamanho = tamanho});

  estado_ = std::move(novo_estado);

  return {};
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

  const auto estrategia = fabrica_(algoritmo);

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

  // converte índices em endereços antes de dividir o buraco, pois a divisão
  // desloca os índices dos blocos seguintes
  for (std::size_t indice_examinado : busca.examinados) {
    resultado.buracos_examinados.push_back(
        estado_.blocos[indice_examinado].inicio);
  }

  resultado.buraco_escolhido = estado_.blocos[indice].inicio;

  // o bloco ocupa o início do buraco e a sobra continua livre
  dividir_buraco(estado_, indice, tamanho);

  BlocoMemoria &novo_bloco = estado_.blocos[indice];
  novo_bloco.id = estado_.proximo_id++; // sequencial, nunca reaproveitado
  novo_bloco.esta_alocado = true;

  // ponteiro vai para o fim do novo bloco
  estado_.ponteiro_next_fit = novo_bloco.inicio + novo_bloco.tamanho;

  resultado.id = novo_bloco.id;
  resultado.inicio = novo_bloco.inicio;
  resultado.tamanho = novo_bloco.tamanho;

  return resultado;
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

std::expected<ResultadoDesfragmentacao, std::string>
GerenciadorMemoria::defrag(Option opcao) {
  if (estado_.tamanho_total == 0) {
    return std::unexpected("Memória não inicializada. Use init primeiro.");
  }

  auto opcao_valida = [](Option opcao) {
    switch (opcao) {
    case Option::INIT:
    case Option::END:
    case Option::OPT:
      return true;
    }
    return false;
  };

  if (!opcao_valida(opcao)) {
    return std::unexpected("Opção de desfragmentação desconhecida.");
  }

  PlanoDesfragmentacao plano = planejar_desfragmentacao(estado_, opcao);

  estado_.blocos = std::move(plano.novos_blocos);

  // regra do enunciado: após o defrag o ponteiro do Next Fit volta a 0
  estado_.ponteiro_next_fit = 0;

  return std::move(plano.resultado);
}

EstatisticasMemoria GerenciadorMemoria::stats() const {
  return calcular_estatisticas(estado_);
}

std::string GerenciadorMemoria::show() const {
  return formatar_mapa(estado_, stats());
}

const EstadoMemoria &GerenciadorMemoria::estado() const { return estado_; }

void GerenciadorMemoria::restaurar(const EstadoMemoria &estado) {
  estado_ = estado;
}
