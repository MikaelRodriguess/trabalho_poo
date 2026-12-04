#include "biblioteca/recusa.hpp"

namespace biblioteca {

std::string_view descrever(Recusa motivo) noexcept {
  // Sem default: um valor novo em Recusa sem caso aqui vira aviso (-Wswitch).
  switch (motivo) {
    case Recusa::ficha_vazia:
      return "ficha vazia";
    case Recusa::campos_faltando:
      return "esperados 4 campos: tipo;titulo;ano;complemento";
    case Recusa::tipo_desconhecido:
      return "tipo desconhecido (use livro, revista ou dvd)";
    case Recusa::titulo_vazio:
      return "titulo vazio";
    case Recusa::ano_invalido:
      return "ano nao numerico ou nao positivo";
    case Recusa::complemento_invalido:
      return "autor vazio, ou edicao/duracao nao numerica ou nao positiva";
  }
  return "?";
}

}  // namespace biblioteca
