#include "biblioteca/erro.hpp"

#include <utility>

namespace biblioteca {

FichaInvalida::FichaInvalida(Recusa motivo)
    : ErroDeBiblioteca("ficha recusada: " + std::string(descrever(motivo))), motivo_(motivo) {}

CatalogoInacessivel::CatalogoInacessivel(std::filesystem::path caminho, std::error_code codigo)
    : ErroDeBiblioteca("nao foi possivel ler o catalogo '" + caminho.string() +
                       "': " + codigo.message()),
      caminho_(std::move(caminho)),
      codigo_(codigo) {}

}  // namespace biblioteca
