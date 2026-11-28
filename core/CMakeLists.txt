add_library(core STATIC
  src/gerenciador_memoria.cpp
  src/formatacao/formatacao_memoria.cpp
  src/operacoes/calculo_estatisticas.cpp
  src/operacoes/desfragmentacao.cpp
  src/operacoes/operacoes_blocos.cpp
)

target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
