# Se o FTXUI já estiver instalado no sistema (ex.: pacote "ftxui" do Arch ou
# vcpkg), usa a versão instalada; senão, baixa o código-fonte na configuração.
find_package(ftxui 6 QUIET)

if(NOT ftxui_FOUND)
  include(FetchContent)

  set(FTXUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(FTXUI_BUILD_DOCS OFF CACHE BOOL "" FORCE)
  set(FTXUI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  set(FTXUI_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
    ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
    GIT_TAG v6.1.9
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(ftxui)
endif()

add_library(visualizacao STATIC
  src/controlador_simulacao.cpp
  src/destaques.cpp
  src/intervalo.cpp
  src/components/mapa_memoria.cpp
  src/paleta.cpp
  src/components/painel_estatisticas.cpp
  src/components/tabela_blocos.cpp
  src/components/tela_principal.cpp
)

target_include_directories(visualizacao PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(visualizacao
  PUBLIC simulacao ftxui::dom
  PRIVATE ftxui::screen
)

add_executable(simulador_tui src/main.cpp src/components/controles_tui.cpp)

target_link_libraries(simulador_tui PRIVATE visualizacao io ftxui::component)
