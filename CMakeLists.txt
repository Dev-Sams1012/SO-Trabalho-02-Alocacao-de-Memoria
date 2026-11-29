cmake_minimum_required(VERSION 3.20)

project(alocacao_memoria CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_subdirectory(core)
add_subdirectory(alocadores)
add_subdirectory(io)
add_subdirectory(simulacao)
add_subdirectory(cli)

# A TUI depende do FTXUI; desligue para compilar só as bibliotecas/CLI.
option(BUILD_TUI "Compila a interface de terminal (FTXUI)" ON)

if(BUILD_TUI)
  add_subdirectory(app)
endif()
