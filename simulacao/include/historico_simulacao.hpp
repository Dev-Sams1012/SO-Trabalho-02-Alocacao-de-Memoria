#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "modelos/estado_memoria.hpp"
#include "resultado_execucao.hpp"

// Um passo já executado: a fotografia da memória ANTES do comando (Memento)
// e o resultado que o comando produziu.
struct RegistroPasso {
  EstadoMemoria estado_anterior;
  ResultadoExecucao resultado;
};

// Pilha de passos executados (padrão Memento). Cada snapshot é o
// EstadoMemoria completo, para que refazer um passo depois de voltar
// produza exatamente o mesmo resultado.
class HistoricoSimulacao {
public:
  void registrar(EstadoMemoria estado_anterior, ResultadoExecucao resultado);

  // Remove e devolve o passo mais recente; nullopt se o histórico está vazio.
  std::optional<RegistroPasso> desfazer();

  // Passo mais recente, sem removê-lo; nullptr se o histórico está vazio.
  const RegistroPasso *ultimo() const;

  // Estado antes do PRIMEIRO passo; nullptr se o histórico está vazio.
  const EstadoMemoria *estado_inicial() const;

  std::size_t tamanho() const;
  bool vazio() const;
  void limpar();

private:
  std::vector<RegistroPasso> registros_;
};
