add_library(simulacao STATIC
  src/executor_comandos.cpp
  src/historico_simulacao.cpp
  src/simulacao.cpp
)

target_include_directories(simulacao PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# simulacao executa comandos do io no core, com as estratégias de alocadores.
target_link_libraries(simulacao PUBLIC core io alocadores)
