#include "simulacao.hpp"

#include <utility>

#include "executor_comandos.hpp"
#include "fabrica_alocadores.hpp"

Simulacao::Simulacao(std::vector<PassoRoteiro> passos)
    : passos_(std::move(passos)),
      gerenciador_(std::move(&FabricaAlocadores::criar)) {}

bool Simulacao::avancar() {
  if (!pode_avancar())
    return false;

  const PassoRoteiro &passo = passos_[historico_.tamanho()];

  // snapshot ANTES de executar: é o que voltar() vai restaurar
  EstadoMemoria anterior = gerenciador_.estado();

  // executa numa cópia e só atualiza o gerenciador depois de registrar o
  // passo, assim uma exceção no meio nunca deixa memória e histórico
  // dessincronizados; um passo com erro nunca muda a memória
  GerenciadorMemoria proximo = gerenciador_;
  ResultadoExecucao resultado = executar_comando(proximo, passo.comando);
  const bool sucesso = resultado.sucesso;

  historico_.registrar(std::move(anterior), std::move(resultado));
  if (sucesso)
    gerenciador_ = std::move(proximo);
  return true;
}

bool Simulacao::voltar() {
  const RegistroPasso *registro = historico_.ultimo();
  if (!registro)
    return false;

  // restaura antes de remover o registro: se a restauração falhar, o passo
  // continua no histórico e pode ser desfeito de novo
  gerenciador_.restaurar(registro->estado_anterior);
  historico_.desfazer();
  return true;
}

void Simulacao::reiniciar() {
  if (const EstadoMemoria *inicial = historico_.estado_inicial())
    gerenciador_.restaurar(*inicial);

  historico_.limpar();
}

bool Simulacao::pode_avancar() const {
  return historico_.tamanho() < passos_.size();
}

bool Simulacao::pode_voltar() const { return !historico_.vazio(); }

bool Simulacao::concluida() const { return !pode_avancar(); }

std::size_t Simulacao::passo_atual() const { return historico_.tamanho(); }

std::size_t Simulacao::total_passos() const { return passos_.size(); }

const PassoRoteiro *Simulacao::comando_atual() const {
  const std::size_t executados = historico_.tamanho();
  return executados == 0 ? nullptr : &passos_[executados - 1];
}

const PassoRoteiro *Simulacao::proximo_comando() const {
  return pode_avancar() ? &passos_[historico_.tamanho()] : nullptr;
}

const ResultadoExecucao *Simulacao::resultado_atual() const {
  const RegistroPasso *ultimo = historico_.ultimo();
  return ultimo ? &ultimo->resultado : nullptr;
}

const EstadoMemoria *Simulacao::estado_anterior() const {
  const RegistroPasso *ultimo = historico_.ultimo();
  return ultimo ? &ultimo->estado_anterior : nullptr;
}

const EstadoMemoria &Simulacao::estado() const { return gerenciador_.estado(); }

EstatisticasMemoria Simulacao::estatisticas() const {
  return gerenciador_.stats();
}

bool Simulacao::memoria_inicializada() const {
  return gerenciador_.estado().tamanho_total > 0;
}

const std::vector<PassoRoteiro> &Simulacao::passos() const { return passos_; }
