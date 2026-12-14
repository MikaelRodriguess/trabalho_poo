#pragma once

#include <string_view>

#include "biblioteca/item_acervo.hpp"
#include "biblioteca/recusa.hpp"

namespace biblioteca {

// Contrato de quem acompanha a catalogação: é avisado de cada item que entrou
// no acervo e de cada ficha recusada, com o motivo. O núcleo decide o que
// aconteceu; quem cumpre este contrato decide como mostrar. O terminal
// imprime, a janela põe numa lista. O núcleo não sabe qual dos dois está na
// frente dele.
class VisorDoAcervo {
 public:
  virtual ~VisorDoAcervo() = default;

  virtual void item_catalogado(const ItemAcervo& item) = 0;
  virtual void ficha_recusada(std::string_view ficha, Recusa motivo) = 0;
};

}  // namespace biblioteca
