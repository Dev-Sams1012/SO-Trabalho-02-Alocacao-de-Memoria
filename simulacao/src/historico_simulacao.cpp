#include "historico_simulacao.hpp"

#include <utility>

void HistoricoSimulacao::registrar(EstadoMemoria estado_anterior,
                                   ResultadoExecucao resultado) {
  registros_.push_back(
      RegistroPasso{std::move(estado_anterior), std::move(resultado)});
}

std::optional<RegistroPasso> HistoricoSimulacao::desfazer() {
  if (registros_.empty())
    return std::nullopt;

  RegistroPasso registro = std::move(registros_.back());
  registros_.pop_back();
  return registro;
}

const RegistroPasso *HistoricoSimulacao::ultimo() const {
  return registros_.empty() ? nullptr : &registros_.back();
}

const EstadoMemoria *HistoricoSimulacao::estado_inicial() const {
  return registros_.empty() ? nullptr : &registros_.front().estado_anterior;
}

std::size_t HistoricoSimulacao::tamanho() const { return registros_.size(); }

bool HistoricoSimulacao::vazio() const { return registros_.empty(); }

void HistoricoSimulacao::limpar() { registros_.clear(); }
