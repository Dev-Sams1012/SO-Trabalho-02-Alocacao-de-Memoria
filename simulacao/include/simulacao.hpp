#pragma once

#include <cstddef>
#include <vector>

#include "gerenciador_memoria.hpp"
#include "historico_simulacao.hpp"
#include "modelos/estado_memoria.hpp"
#include "resultado_execucao.hpp"
#include "resultados/estatisticas_memoria.hpp"
#include "roteiro.hpp"

// Controla a execução passo a passo de um roteiro. A GUI só chama
// avancar/voltar/reiniciar e consulta o estado; nenhuma regra de memória
// é executada fora do GerenciadorMemoria.
//
// Numeração: passo_atual() é a quantidade de comandos já executados, de 0
// (nada executado) até total_passos() (roteiro concluído). O "comando atual"
// é o último executado, ou seja, o que produziu o estado exibido na tela.
class Simulacao {
public:
  // Usa a FabricaAlocadores para criar as estratégias.
  explicit Simulacao(std::vector<PassoRoteiro> passos);

  // Executa o próximo comando. Um comando que falha conta como passo
  // executado, mas não altera a memória. Devolve false se o roteiro já
  // terminou (nada é feito).
  bool avancar();

  // Desfaz o último passo, restaurando o estado exato anterior a ele.
  // Devolve false se nenhum passo foi executado.
  bool voltar();

  // Volta ao início do roteiro: memória vazia e histórico limpo.
  void reiniciar();

  bool pode_avancar() const;
  bool pode_voltar() const;
  bool concluida() const;

  std::size_t passo_atual() const;
  std::size_t total_passos() const;

  // Último comando executado; nullptr antes do primeiro passo.
  const PassoRoteiro *comando_atual() const;

  // Comando que será executado no próximo avancar(); nullptr no fim.
  const PassoRoteiro *proximo_comando() const;

  // Resultado do comando atual; nullptr antes do primeiro passo.
  const ResultadoExecucao *resultado_atual() const;

  // Estado da memória antes do comando atual (para a GUI comparar o antes e
  // o depois e animar as mudanças); nullptr antes do primeiro passo.
  const EstadoMemoria *estado_anterior() const;

  const EstadoMemoria &estado() const;
  EstatisticasMemoria estatisticas() const;

  // true se a memória já foi inicializada por um init (antes disso, não há
  // mapa para desenhar).
  bool memoria_inicializada() const;

  const std::vector<PassoRoteiro> &passos() const;

private:
  std::vector<PassoRoteiro> passos_;
  GerenciadorMemoria gerenciador_;
  HistoricoSimulacao historico_;
};
