#pragma once

// Operações de baixo nível sobre o vetor de blocos. Uso INTERNO do core (por
// isso o header fica em src/ e não em include/): só o GerenciadorMemoria
// deve chamá-las, pois ele é a única classe que modifica o EstadoMemoria.

#include <cstddef>

#include "modelos/estado_memoria.hpp"

// Reduz o buraco `indice` para exatamente `tamanho` bytes. Se sobrar espaço,
// a sobra vira um novo buraco logo depois dele. Não marca o bloco como
// alocado: isso (e a geração do id) fica com quem chama.
//
// Pré-condição: estado.blocos[indice] é um buraco com tamanho >= `tamanho`.
// Atenção: pode inserir no vetor, invalidando referências e deslocando os
// índices dos blocos seguintes.
void dividir_buraco(EstadoMemoria &estado, std::size_t indice,
                    std::size_t tamanho);

// Marca o bloco `indice` como livre e une o buraco resultante com os vizinhos
// livres (coalescência). Mantém o vetor ordenado e sem lacunas.
void liberar_e_unir(EstadoMemoria &estado, std::size_t indice);
