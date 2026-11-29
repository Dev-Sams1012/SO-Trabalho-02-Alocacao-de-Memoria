#include "controlador_simulacao.hpp"

#include <utility>

#include "destaques.hpp"
#include "intervalo.hpp"
#include "roteiro.hpp"

ControladorSimulacao::ControladorSimulacao()
    : simulacao_(std::vector<PassoRoteiro>{}) {}

std::expected<void, std::string>
ControladorSimulacao::carregar(const std::filesystem::path &caminho) {
  auto passos = carregar_roteiro(caminho);
  if (!passos) {
    // Roteiro inválido: a simulação atual continua como estava.
    mensagem_ = passos.error();
    mensagem_e_erro_ = true;
    return std::unexpected(passos.error());
  }

  configuracao_.nome_roteiro = caminho.filename().string();
  configuracao_.exibir_ponteiro_next_fit = roteiro_usa_next_fit(*passos);

  simulacao_ = Simulacao(std::move(*passos));
  reproduzindo_ = false;
  limpar_mensagem();
  return {};
}

void ControladorSimulacao::avancar_manual() {
  reproduzindo_ = false;
  limpar_mensagem();
  simulacao_.avancar();
}

void ControladorSimulacao::voltar_manual() {
  reproduzindo_ = false;
  limpar_mensagem();
  simulacao_.voltar();
}

void ControladorSimulacao::reiniciar() {
  reproduzindo_ = false;
  limpar_mensagem();
  simulacao_.reiniciar();
}

void ControladorSimulacao::alternar_reproducao(Relogio::time_point agora) {
  if (reproduzindo_) {
    reproduzindo_ = false;
    return;
  }

  // Sem passos pendentes não há o que reproduzir.
  if (simulacao_.concluida()) {
    mensagem_ = simulacao_.total_passos() == 0
                    ? "Nenhum comando para reproduzir: abra um roteiro (o)"
                    : "Roteiro concluído: reinicie (r) para reproduzir de novo";
    mensagem_e_erro_ = false;
    return;
  }

  reproduzindo_ = true;
  ultimo_avanco_ = agora; // o primeiro passo sai depois de um intervalo
  limpar_mensagem();
}

void ControladorSimulacao::tick(Relogio::time_point agora) {
  if (!reproduzindo_)
    return;
  if (agora - ultimo_avanco_ < std::chrono::duration<double>(intervalo_))
    return;

  simulacao_.avancar();
  // Marca o instante atual (e não "anterior + intervalo"): se a tela atrasar,
  // não disparamos vários passos seguidos para compensar.
  ultimo_avanco_ = agora;

  // A reprodução para sozinha no fim do roteiro.
  if (simulacao_.concluida()) {
    reproduzindo_ = false;
    mensagem_ = "Fim do roteiro";
    mensagem_e_erro_ = false;
  }
}

std::expected<void, std::string>
ControladorSimulacao::definir_intervalo(std::string_view texto) {
  const auto valor = interpretar_intervalo(texto);
  if (!valor) {
    mensagem_ = "Erro: " + valor.error();
    mensagem_e_erro_ = true;
    return std::unexpected(valor.error());
  }

  intervalo_ = *valor;
  limpar_mensagem();
  return {};
}

void ControladorSimulacao::limpar_mensagem() {
  mensagem_.clear();
  mensagem_e_erro_ = false;
}