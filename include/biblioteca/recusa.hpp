#pragma once

#include <string_view>

namespace biblioteca {

// Por que uma ficha de catalogação foi recusada. É um enum class, e não uma
// string, para que o switch de descrever() faça o compilador avisar quando um
// motivo novo aparecer sem tratamento.
enum class Recusa {
  ficha_vazia,          // linha em branco
  campos_faltando,      // não tem exatamente tipo;titulo;ano;complemento
  tipo_desconhecido,    // nem livro, nem revista, nem dvd
  titulo_vazio,         // item sem título não se acha na estante
  ano_invalido,         // ano não numérico ou não positivo
  complemento_invalido  // autor vazio, edição ou duração não numérica/não positiva
};

// Texto legível do motivo: literais, sem alocar.
[[nodiscard]] std::string_view descrever(Recusa motivo) noexcept;

}  // namespace biblioteca
