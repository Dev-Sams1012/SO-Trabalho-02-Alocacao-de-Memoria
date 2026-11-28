#pragma once

#include "comando.hpp"
#include "gerenciador_memoria.hpp"
#include "resultado_execucao.hpp"

// Executor compartilhado entre a CLI e a simulação visual: recebe um comando
// tipado (já interpretado pelo io) e o aplica ao GerenciadorMemoria.
//
// Não lança exceções por erro de domínio: falhas do gerenciador viram
// ResultadoExecucao com sucesso = false, e nesse caso o estado da memória
// não é alterado (garantia do próprio GerenciadorMemoria).
ResultadoExecucao executar_comando(GerenciadorMemoria &gerenciador,
                                   const Comando &comando);