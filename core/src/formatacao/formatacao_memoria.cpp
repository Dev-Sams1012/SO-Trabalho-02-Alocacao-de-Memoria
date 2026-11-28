#include "formatacao_memoria.hpp"

#include <cstddef>
#include <iomanip>
#include <sstream>
#include <string_view>

#include "modelos/bloco_memoria.hpp"

namespace {

// Símbolos para representar os ids na linha do mapa. Ids acima de 35 viram '?'.
constexpr std::string_view simbolos = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

char simbolo_do_id(std::size_t id) {
  return id < simbolos.size() ? simbolos[id] : '?';
}

void escrever_blocos_ativos(std::ostringstream &saida,
                            const EstadoMemoria &estado) {
  saida << "Blocos ativos: ";

  bool primeiro = true;

  for (const BlocoMemoria &bloco : estado.blocos) {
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
}

void escrever_estatisticas(std::ostringstream &saida,
                           const EstadoMemoria &estado,
                           const EstatisticasMemoria &estatisticas) {
  saida << "\n== Estatísticas ==\n";

  saida << "Tamanho total: " << estado.tamanho_total << " bytes\n";

  saida << "Ocupado: " << estatisticas.memoria_ocupada
        << " bytes | Livre: " << estatisticas.memoria_livre << " bytes\n";

  saida << "Buracos (fragmentação externa): " << estatisticas.quantidade_buracos
        << '\n';

  saida << "Maior buraco livre: " << estatisticas.maior_buraco << " bytes\n";

  saida << "Uso efetivo: " << std::fixed << std::setprecision(2)
        << estatisticas.percentual_uso << "%\n";
}

} // namespace

std::string formatar_mapa(const EstadoMemoria &estado,
                          const EstatisticasMemoria &estatisticas) {
  if (estado.tamanho_total == 0) {
    return "Memória não inicializada.\n";
  }

  // linha 1: uso físico (#/.); linha 2: id de cada byte
  std::string mapa_fisico(estado.tamanho_total, '.');
  std::string mapa_ids(estado.tamanho_total, '.');

  for (const BlocoMemoria &bloco : estado.blocos) {
    if (!bloco.esta_alocado) {
      continue;
    }

    const char simbolo = simbolo_do_id(bloco.id);

    for (std::size_t i = bloco.inicio; i < bloco.inicio + bloco.tamanho; ++i) {
      mapa_fisico[i] = '#';
      mapa_ids[i] = simbolo;
    }
  }

  std::ostringstream saida;

  const std::string separador(estado.tamanho_total + 2, '-');

  saida << "Mapa de Memória (" << estado.tamanho_total << " bytes)\n";
  saida << separador << '\n';
  saida << '[' << mapa_fisico << "]\n";
  saida << '[' << mapa_ids << "]\n";
  saida << separador << '\n';

  escrever_blocos_ativos(saida, estado);
  escrever_estatisticas(saida, estado, estatisticas);

  return saida.str();
}
