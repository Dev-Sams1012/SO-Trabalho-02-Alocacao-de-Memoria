#pragma once

#include <chrono>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>

#include "simulacao.hpp"
#include "components/tela_principal.hpp"

// Regras dos controles da simulação visual, SEM nenhuma dependência do FTXUI:
// reprodução automática, intervalo, pausa por ação manual e carga de roteiro.
// A tela só traduz teclas e botões em chamadas a esta classe; nenhuma regra de
// memória é executada aqui (tudo passa pela Simulacao).
class ControladorSimulacao {
public:
  using Relogio = std::chrono::steady_clock;

  // Começa sem roteiro (simulação vazia); use carregar().
  ControladorSimulacao();

  // Lê um roteiro e troca a simulação. Se falhar, nada muda e a mensagem de
  // erro também fica em mensagem().
  std::expected<void, std::string> carregar(const std::filesystem::path &caminho);

  // Ações manuais: pausam a reprodução automática.
  void avancar_manual();
  void voltar_manual();
  void reiniciar();

  // Reprodução automática.
  void alternar_reproducao(Relogio::time_point agora);
  // Chamado periodicamente pela tela; avança no máximo UM passo por chamada.
  void tick(Relogio::time_point agora);
  std::expected<void, std::string> definir_intervalo(std::string_view texto);

  bool reproduzindo() const { return reproduzindo_; }
  double intervalo() const { return intervalo_; }

  // Último aviso ou erro para mostrar ao usuário ("" se não há nenhum).
  const std::string &mensagem() const { return mensagem_; }
  bool mensagem_e_erro() const { return mensagem_e_erro_; }

  const Simulacao &simulacao() const { return simulacao_; }
  ConfiguracaoTela &configuracao() { return configuracao_; }

private:
  void limpar_mensagem();

  Simulacao simulacao_;
  ConfiguracaoTela configuracao_;
  bool reproduzindo_{false};
  double intervalo_{1.0};
  Relogio::time_point ultimo_avanco_{};
  std::string mensagem_{};
  bool mensagem_e_erro_{false};
};