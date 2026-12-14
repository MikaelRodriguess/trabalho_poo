#include "janela_do_acervo.hpp"

#include <filesystem>
#include <memory>
#include <string>

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>

#include "biblioteca/catalogacao.hpp"
#include "biblioteca/erro.hpp"

namespace {

// A fronteira entre o núcleo e o Qt: o núcleo fala std::string, a janela fala
// QString, e a conversão acontece aqui e em nenhum lugar antes.
QString para_qt(std::string_view texto) {
  return QString::fromUtf8(texto.data(), static_cast<qsizetype>(texto.size()));
}

}  // namespace

JanelaDoAcervo::JanelaDoAcervo(QWidget* pai)
    : QWidget(pai),
      // Cada widget nasce com a janela como mãe: a posse passa para a árvore
      // de objetos do Qt, e é por isso que não há delete correspondente.
      campo_ficha_(new QLineEdit(this)),
      botao_catalogar_(new QPushButton(QStringLiteral("Catalogar"), this)),
      campo_catalogo_(new QLineEdit(QStringLiteral(CATALOGO_EXEMPLO), this)),
      botao_importar_(new QPushButton(QStringLiteral("Importar catalogo"), this)),
      lista_(new QListWidget(this)),
      status_(new QLabel(this)) {
  setWindowTitle(QStringLiteral("Acervo da biblioteca"));
  campo_ficha_->setPlaceholderText(
      QStringLiteral("tipo;titulo;ano;complemento   ex.: livro;Dom Casmurro;1899;Machado de Assis"));
  status_->setWordWrap(true);

  // Layouts aninhados: as linhas de entrada são horizontais, a janela é uma
  // coluna. Nada tem posição fixa; tudo acompanha o redimensionamento.
  auto* linha_ficha = new QHBoxLayout;
  linha_ficha->addWidget(campo_ficha_);
  linha_ficha->addWidget(botao_catalogar_);

  auto* linha_catalogo = new QHBoxLayout;
  linha_catalogo->addWidget(campo_catalogo_);
  linha_catalogo->addWidget(botao_importar_);

  auto* coluna = new QVBoxLayout(this);
  coluna->addWidget(new QLabel(QStringLiteral("Ficha de catalogacao:"), this));
  coluna->addLayout(linha_ficha);
  coluna->addWidget(new QLabel(QStringLiteral("Arquivo de catalogo:"), this));
  coluna->addLayout(linha_catalogo);
  coluna->addWidget(lista_);
  coluna->addWidget(status_);

  // O botão não sabe que a janela existe: ele emite clicked, e o connect liga
  // o sinal ao método da janela.
  connect(botao_catalogar_, &QPushButton::clicked, this, &JanelaDoAcervo::catalogar);
  connect(campo_ficha_, &QLineEdit::returnPressed, this, &JanelaDoAcervo::catalogar);
  connect(botao_importar_, &QPushButton::clicked, this, &JanelaDoAcervo::importar);

  mostrar_acervo();
}

void JanelaDoAcervo::item_catalogado(const biblioteca::ItemAcervo& item) {
  mostrar_acervo();
  status_->setText(QStringLiteral("Catalogado: ") + para_qt(item.get_titulo()));
}

void JanelaDoAcervo::ficha_recusada(std::string_view ficha, biblioteca::Recusa motivo) {
  // descrever() é a MESMA função que o terminal usa: a tradução de motivo em
  // texto é do núcleo, não de um dos front-ends.
  recusas_.append(QStringLiteral("Recusada \"%1\": %2")
                      .arg(para_qt(ficha), para_qt(biblioteca::descrever(motivo))));
  status_->setText(recusas_.join(QLatin1Char('\n')));
}

void JanelaDoAcervo::catalogar() {
  recusas_.clear();
  const std::string ficha = campo_ficha_->text().toStdString();
  if (biblioteca::catalogar_ficha(ficha, acervo_, *this)) {
    campo_ficha_->clear();
  }
}

void JanelaDoAcervo::importar() {
  recusas_.clear();
  const std::filesystem::path caminho = campo_catalogo_->text().toStdString();
  try {
    const std::size_t aceitas = biblioteca::importar_catalogo(caminho, acervo_, *this);
    QString resumo = QStringLiteral("Catalogo importado: %1 ficha(s) aceita(s), %2 recusada(s).")
                         .arg(aceitas)
                         .arg(recusas_.size());
    if (!recusas_.isEmpty()) resumo += QLatin1Char('\n') + recusas_.join(QLatin1Char('\n'));
    status_->setText(resumo);
  } catch (const biblioteca::CatalogoInacessivel& erro) {
    // A folha guarda o caminho e o código do sistema ao lado da mensagem:
    // o diálogo mostra os dois, sem reanalisar o texto de what().
    QMessageBox::critical(
        this, QStringLiteral("Catalogo inacessivel"),
        QStringLiteral("%1\n\nArquivo: %2\nCodigo do sistema: %3 (%4)")
            .arg(para_qt(erro.what()), para_qt(erro.caminho().string()),
                 QString::number(erro.codigo().value()), para_qt(erro.codigo().message())));
  }
}

void JanelaDoAcervo::mostrar_acervo() {
  // A lista é um reflexo da coleção, refeito a partir dela: o Qt guarda só o
  // texto de cada item, nunca o item nem a posse dele.
  lista_->clear();
  for (const std::unique_ptr<biblioteca::ItemAcervo>& item : acervo_) {
    lista_->addItem(para_qt(item->ficha()));
  }
  setWindowTitle(QStringLiteral("Acervo da biblioteca - ") + para_qt(acervo_.resumo()));
}
