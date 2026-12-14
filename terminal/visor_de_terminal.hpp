#pragma once

#include <iosfwd>
#include <string_view>

#include "biblioteca/visor_do_acervo.hpp"

// O visor do front-end de terminal: cumpre o mesmo contrato que a janela Qt,
// à sua maneira, imprimindo uma linha por ficha.
class VisorDeTerminal final : public biblioteca::VisorDoAcervo {
 public:
  explicit VisorDeTerminal(std::ostream& saida) : saida_(saida) {}

  void item_catalogado(const biblioteca::ItemAcervo& item) override;
  void ficha_recusada(std::string_view ficha, biblioteca::Recusa motivo) override;

 private:
  std::ostream& saida_;
};
