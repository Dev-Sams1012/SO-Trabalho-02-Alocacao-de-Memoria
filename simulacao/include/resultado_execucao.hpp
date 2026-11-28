#pragma once

#include <string>
#include <variant>

#include "resultados/detalhes_liberacao.hpp"
#include "resultados/estatisticas_memoria.hpp"
#include "resultados/resultado_alocacao.hpp"
#include "resultados/resultado_desfragmentacao.hpp"

// Dados específicos de cada tipo de comando bem-sucedido:
//  - monostate:                init, show, ou qualquer falha;
//  - ResultadoAlocacao:        alloc (bloco criado e buracos examinados);
//  - DetalhesLiberacao:        freeid e freeaddr;
//  - ResultadoDesfragmentacao: defrag (blocos movidos);
//  - EstatisticasMemoria:      stats.
using DetalhesExecucao =
    std::variant<std::monostate, ResultadoAlocacao, DetalhesLiberacao,
                 ResultadoDesfragmentacao, EstatisticasMemoria>;

// Resultado de executar UM comando pelo executor compartilhado. A CLI só
// imprime `mensagem`; a simulação guarda o resultado inteiro no histórico.
struct ResultadoExecucao {
  bool sucesso{false};

  // Texto pronto para exibir. Em falhas começa com "Erro: ".
  std::string mensagem{};

  DetalhesExecucao detalhes{};
};
