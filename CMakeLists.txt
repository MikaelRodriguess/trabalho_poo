cmake_minimum_required(VERSION 3.16)
project(biblioteca LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# O portão de avisos da Unidade I. Qualquer aviso vira erro.
set(PORTAO_DE_AVISOS
    -Wall -Wextra -Wpedantic -Wshadow -Wold-style-cast -Wcast-align
    -Wconversion -Wsign-conversion -Wnon-virtual-dtor -Wdouble-promotion
    -Wformat=2 -Werror)

# Caminho absoluto do catálogo de exemplo: a demonstração acha o arquivo
# qualquer que seja a pasta de onde ela é executada.
set(CATALOGO_EXEMPLO "${CMAKE_CURRENT_SOURCE_DIR}/dados/catalogo.txt")

# O núcleo: as classes do domínio. Não conhece o terminal nem o Qt.
add_library(biblioteca_core
    src/item_acervo.cpp
    src/livro.cpp
    src/revista.cpp
    src/dvd.cpp
    src/recusa.cpp
    src/erro.cpp
    src/catalogacao.cpp)
target_include_directories(biblioteca_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(biblioteca_core PRIVATE ${PORTAO_DE_AVISOS})

# Front-end 1: o terminal (a demonstração das seções 1 a 5).
add_executable(demo
    terminal/main.cpp
    terminal/visor_de_terminal.cpp)
target_include_directories(demo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/terminal)
target_link_libraries(demo PRIVATE biblioteca_core)
target_compile_options(demo PRIVATE ${PORTAO_DE_AVISOS})
target_compile_definitions(demo PRIVATE CATALOGO_EXEMPLO="${CATALOGO_EXEMPLO}")
