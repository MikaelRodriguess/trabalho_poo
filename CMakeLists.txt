cmake_minimum_required(VERSION 3.16)
project(biblioteca LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Liga/desliga o front-end Qt. Desligada, o Qt nem é procurado: o núcleo e o
# terminal constroem numa máquina sem Qt instalado.
option(BIBLIOTECA_GUI "Constroi o front-end Qt (executavel janela)" ON)

# O portão de avisos da Unidade I. Qualquer aviso vira erro.
set(PORTAO_DE_AVISOS
    -Wall -Wextra -Wpedantic -Wshadow -Wold-style-cast -Wcast-align
    -Wconversion -Wsign-conversion -Wnon-virtual-dtor -Wdouble-promotion
    -Wformat=2 -Werror)

# Caminho absoluto do catálogo de exemplo: os dois front-ends acham o arquivo
# qualquer que seja a pasta de onde são executados.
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

# Front-end 2: a janela Qt. Tudo o que é do Qt mora dentro deste bloco.
if(BIBLIOTECA_GUI)
  find_package(Qt6 REQUIRED COMPONENTS Widgets)

  add_executable(janela
      gui/main.cpp
      gui/janela_do_acervo.hpp
      gui/janela_do_acervo.cpp)
  # O moc escreve o que a macro Q_OBJECT promete; sem ele, a ligação falha.
  set_target_properties(janela PROPERTIES AUTOMOC ON)
  target_include_directories(janela PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui)
  # Qt6::Widgets é alvo importado: os cabeçalhos do Qt entram como de sistema,
  # e o portão vale só para o nosso código.
  target_link_libraries(janela PRIVATE biblioteca_core Qt6::Widgets)
  target_compile_options(janela PRIVATE ${PORTAO_DE_AVISOS})
  target_compile_definitions(janela PRIVATE CATALOGO_EXEMPLO="${CATALOGO_EXEMPLO}")
endif()
