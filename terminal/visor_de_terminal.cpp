#include "visor_de_terminal.hpp"

#include <ostream>

void VisorDeTerminal::item_catalogado(const biblioteca::ItemAcervo& item) {
  saida_ << "    aceita   : " << item << "\n";
}

void VisorDeTerminal::ficha_recusada(std::string_view ficha, biblioteca::Recusa motivo) {
  // descrever() é do núcleo: a janela usa a mesma tradução de motivo em texto.
  saida_ << "    recusada : \"" << ficha << "\" -> " << biblioteca::descrever(motivo) << "\n";
}
