#include <QApplication>

#include "janela_do_acervo.hpp"

int main(int argc, char* argv[]) {
  QApplication aplicacao(argc, argv);

  JanelaDoAcervo janela;
  janela.resize(820, 520);
  janela.show();

  return QApplication::exec();
}
