#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "biblioteca/item_acervo.hpp"
#include "biblioteca/recusa.hpp"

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

}  // namespace biblioteca
