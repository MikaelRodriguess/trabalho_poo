#pragma once

#include <string_view>

#include <QStringList>
#include <QWidget>

#include "biblioteca/colecao.hpp"
#include "biblioteca/visor_do_acervo.hpp"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// A janela é um QWidget E cumpre o mesmo contrato de domínio que o terminal
// cumpre (VisorDoAcervo). QWidget tem de vir PRIMEIRO: o código que o moc gera
// presume que a primeira base é a do Qt.
class JanelaDoAcervo final : public QWidget, public biblioteca::VisorDoAcervo {
  Q_OBJECT

 public:
  explicit JanelaDoAcervo(QWidget* pai = nullptr);

  void item_catalogado(const biblioteca::ItemAcervo& item) override;
  void ficha_recusada(std::string_view ficha, biblioteca::Recusa motivo) override;

 private:
  void catalogar();
  void importar();
  void mostrar_acervo();

  // A janela é dona do acervo (por valor), e o acervo é dono dos itens
  // (unique_ptr). Os widgets abaixo são da árvore de objetos do Qt: a janela
  // é a mãe deles e os destrói; estes ponteiros só os observam.
  biblioteca::Acervo acervo_;
  QStringList recusas_;

  QLineEdit* campo_ficha_;
  QPushButton* botao_catalogar_;
  QLineEdit* campo_catalogo_;
  QPushButton* botao_importar_;
  QListWidget* lista_;
  QLabel* status_;
};
