#include "executor_comandos.hpp"

#include <format>
#include <optional>
#include <string_view>
#include <variant>

#include "modelos/bloco_memoria.hpp"
#include "modelos/fit_alg.hpp"
#include "modelos/option.hpp"

namespace {

std::string_view nome_algoritmo(FitAlg algoritmo) {
  switch (algoritmo) {
  case FitAlg::FIRST:
    return "first fit";
  case FitAlg::BEST:
    return "best fit";
  case FitAlg::WORST:
    return "worst fit";
  case FitAlg::NEXT:
    return "next fit";
  }
  return "algoritmo desconhecido";
}

std::string_view nome_opcao(Option opcao) {
  switch (opcao) {
  case Option::INIT:
    return "init";
  case Option::END:
    return "end";
  case Option::OPT:
    return "opt";
  }
  return "opção desconhecida";
}

ResultadoExecucao falha(const std::string &erro) {
  return ResultadoExecucao{.sucesso = false, .mensagem = "Erro: " + erro};
}

// Procura o bloco alocado que satisfaz `criterio`, para registrar o que vai
// ser liberado antes que a coalescência apague essa informação.
template <typename Criterio>
std::optional<DetalhesLiberacao> localizar_bloco(const EstadoMemoria &estado,
                                                 Criterio criterio) {
  for (const BlocoMemoria &bloco : estado.blocos) {
    if (bloco.esta_alocado && criterio(bloco)) {
      return DetalhesLiberacao{bloco.id, bloco.inicio, bloco.tamanho};
    }
  }
  return std::nullopt;
}

ResultadoExecucao liberado(const std::optional<DetalhesLiberacao> &bloco) {
  if (!bloco) {
    return ResultadoExecucao{
        .sucesso = false,
        .mensagem = "Erro interno: bloco liberado não foi localizado"};
  }

  // se o gerenciador aceitou a liberação, o bloco existia
  const DetalhesLiberacao detalhes = *bloco;

  return ResultadoExecucao{
      .sucesso = true,
      .mensagem = std::format("bloco {} liberado (endereço {}, {} bytes)",
                              detalhes.id, detalhes.inicio, detalhes.tamanho),
      .detalhes = detalhes};
}

// Cada sobrecarga trata um tipo de Comando. Usado com std::visit: se um tipo
// novo for adicionado ao variant, a compilação falha até ele ser tratado.
struct Visitante {
  GerenciadorMemoria &gerenciador;

  ResultadoExecucao operator()(const ComandoInit &comando) const {
    const auto resultado = gerenciador.init(comando.tamanho);
    if (!resultado)
      return falha(resultado.error());

    return ResultadoExecucao{
        .sucesso = true,
        .mensagem =
            std::format("memória inicializada com {} bytes", comando.tamanho)};
  }

  ResultadoExecucao operator()(const ComandoAlloc &comando) const {
    const auto resultado =
        gerenciador.alloc(comando.tamanho, comando.algoritmo);
    if (!resultado)
      return falha(resultado.error());

    return ResultadoExecucao{
        .sucesso = true,
        .mensagem =
            std::format("bloco {} alocado em {} ({} bytes, {})", resultado->id,
                        resultado->inicio, resultado->tamanho,
                        nome_algoritmo(comando.algoritmo)),
        .detalhes = *resultado};
  }

  ResultadoExecucao operator()(const ComandoFreeId &comando) const {
    const auto bloco =
        localizar_bloco(gerenciador.estado(), [&](const BlocoMemoria &b) {
          return b.id == comando.id;
        });

    const auto resultado = gerenciador.free_id(comando.id);

    if (!resultado)
      return falha(resultado.error());

    return liberado(bloco);
  }

  ResultadoExecucao operator()(const ComandoFreeAddr &comando) const {
    const auto bloco =
        localizar_bloco(gerenciador.estado(), [&](const BlocoMemoria &b) {
          return b.inicio == comando.endereco;
        });

    const auto resultado = gerenciador.free_addr(comando.endereco);

    if (!resultado)
      return falha(resultado.error());

    return liberado(bloco);
  }

  ResultadoExecucao operator()(const ComandoDefrag &comando) const {
    const auto resultado = gerenciador.defrag(comando.opcao);

    if (!resultado)
      return falha(resultado.error());

    return ResultadoExecucao{
        .sucesso = true,
        .mensagem =
            std::format("desfragmentação {} concluída: {} blocos movidos, "
                        "{} bytes deslocados",
                        nome_opcao(comando.opcao), resultado->blocos_movidos,
                        resultado->memoria_deslocada),
        .detalhes = *resultado};
  }

  ResultadoExecucao operator()(const ComandoShow &) const {
    return ResultadoExecucao{.sucesso = true, .mensagem = gerenciador.show()};
  }

  ResultadoExecucao operator()(const ComandoStats &) const {
    const auto estatisticas = gerenciador.stats();

    return ResultadoExecucao{
        .sucesso = true,
        .mensagem = std::format(
            "== Estatísticas ==\n"
            "Tamanho total: {} bytes\n"
            "Ocupado: {} bytes | Livre: {} bytes\n"
            "Buracos (fragmentação externa): {}\n"
            "Maior buraco livre: {} bytes\n"
            "Uso efetivo: {:.2f}%",
            gerenciador.estado().tamanho_total, estatisticas.memoria_ocupada,
            estatisticas.memoria_livre, estatisticas.quantidade_buracos,
            estatisticas.maior_buraco, estatisticas.percentual_uso),
        .detalhes = estatisticas};
  }
};

} // namespace

ResultadoExecucao executar_comando(GerenciadorMemoria &gerenciador,
                                   const Comando &comando) {
  return std::visit(Visitante{gerenciador}, comando);
}
