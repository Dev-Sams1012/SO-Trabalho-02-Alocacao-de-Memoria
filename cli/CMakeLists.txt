add_executable(simulador_cli src/main.cpp)

# A CLI só conversa com a simulacao: o executor, o interpretador (io) e a
# fábrica de estratégias (alocadores) chegam por ela, de forma transitiva.
target_link_libraries(simulador_cli PRIVATE simulacao)