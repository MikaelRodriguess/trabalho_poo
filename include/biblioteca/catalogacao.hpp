#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "biblioteca/colecao.hpp"
#include "biblioteca/item_acervo.hpp"
#include "biblioteca/recusa.hpp"
#include "biblioteca/visor_do_acervo.hpp"

namespace biblioteca {

// Catalogação a partir de fichas de texto, uma por linha:
//   livro;Dom Casmurro;1899;Machado de Assis
//   revista;Revista Piaui;2024;218
//   dvd;Central do Brasil;1998;113

// O par de promessas, sobre a MESMA validação:
// promete RESPONDER se a ficha serve; a recusa, com o motivo, é resposta normal.
[[nodiscard]] std::variant<std::unique_ptr<ItemAcervo>, Recusa> interpretar_ficha(
    std::string_view ficha);

// promete DEVOLVER um item; se a ficha não serve, não há o que devolver: lança
// FichaInvalida.
[[nodiscard]] std::unique_ptr<ItemAcervo> exigir_ficha(std::string_view ficha);

// Lê as fichas de um arquivo de catálogo. Promete devolver as linhas: se o
// arquivo não pode ser lido, lança CatalogoInacessivel.
[[nodiscard]] std::vector<std::string> ler_fichas(const std::filesystem::path& caminho);

// Catalogar é o mesmo em qualquer front-end: interpretar a ficha, pôr o item
// no acervo se ela serve, e avisar o visor do que aconteceu. Devolve se a
// ficha foi aceita.
bool catalogar_ficha(std::string_view ficha, Acervo& acervo, VisorDoAcervo& visor);

// Lê o arquivo inteiro ANTES de catalogar qualquer ficha: se o catálogo é
// inacessível, lança CatalogoInacessivel e o acervo fica como estava.
// Devolve quantas fichas foram aceitas.
std::size_t importar_catalogo(const std::filesystem::path& caminho, Acervo& acervo,
                              VisorDoAcervo& visor);

}  // namespace biblioteca
