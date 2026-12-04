#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "biblioteca/catalogacao.hpp"
#include "biblioteca/colecao.hpp"
#include "biblioteca/contrato.hpp"
#include "biblioteca/dvd.hpp"
#include "biblioteca/erro.hpp"
#include "biblioteca/item_acervo.hpp"
#include "biblioteca/livro.hpp"
#include "biblioteca/revista.hpp"

using biblioteca::Acervo;
using biblioteca::Dvd;
using biblioteca::EstanteDeLivros;
using biblioteca::ItemAcervo;
using biblioteca::Livro;
using biblioteca::Revista;

namespace {

// Cada concreta tem o seu contador (CRTP): o total é a soma dos três.
int vivos_total() { return Livro::vivos + Revista::vivos + Dvd::vivos; }

void imprimir_contadores(const char* momento) {
  std::cout << "  " << momento << ": livros vivos=" << Livro::vivos
            << " criados=" << Livro::criados << " | revistas vivos=" << Revista::vivos
            << " criados=" << Revista::criados << " | dvds vivos=" << Dvd::vivos
            << " criados=" << Dvd::criados << " | total vivos=" << vivos_total() << "\n";
}

// Uma linha por ficha: o variant obriga a olhar as duas possibilidades.
void mostrar_interpretacao(std::string_view ficha, Acervo& destino) {
  auto resultado = biblioteca::interpretar_ficha(ficha);
  if (auto* item = std::get_if<std::unique_ptr<ItemAcervo>>(&resultado)) {
    std::cout << "    aceita   : " << **item << "\n";
    destino += std::move(*item);
  } else {
    std::cout << "    recusada : \"" << ficha << "\" -> "
              << biblioteca::descrever(std::get<biblioteca::Recusa>(resultado)) << "\n";
  }
}

void mostrar_busca(const Acervo& acervo, std::string_view titulo) {
  const auto achado = acervo.buscar(titulo);
  std::cout << "    buscar(\"" << titulo << "\") -> ";
  if (achado) {
    std::cout << achado->get() << "\n";
  } else {
    std::cout << "nullopt (nao esta na estante)\n";
  }
}

const char* sim_nao(bool valor) { return valor ? "ok" : "recusado"; }

}  // namespace

int main() {
  {  // escopo do acervo: ao fechar a chave, o acervo destrói todos os itens
    Acervo acervo;

    std::cout << "=== 1. o acervo polimorfico ===\n";
    acervo += std::make_unique<Livro>("Dom Casmurro", 1899, "Machado de Assis");
    acervo += std::make_unique<Revista>("Revista Piaui", 2024, 218);
    acervo += std::make_unique<Dvd>("Central do Brasil", 1998, 113);

    // Percorrido por referência const ao acervo e por ponteiro da base:
    // ficha() chama as virtuais de cada tipo, sem perguntar o tipo de ninguém.
    const Acervo& consulta = acervo;
    for (const std::unique_ptr<ItemAcervo>& item : consulta) {
      std::cout << "  " << item->ficha() << "\n";
    }
    // Ainda pela referência const: o unique_ptr fica protegido, mas o item
    // apontado continua mutável, e é ele que se empresta.
    for (const auto& item : consulta) {
      item->emprestar();
    }
    std::cout << "  -- depois de emprestar todos --\n";
    for (const auto& item : consulta) {
      std::cout << "  " << *item << "\n";
    }

    std::cout << "\n=== 2. os operadores ===\n";
    auto novo = std::make_unique<Livro>("Vidas Secas", 1938, "Graciliano Ramos");
    Livro& vidas_secas = *novo;  // observador: a posse vai para o acervo logo abaixo
    (acervo += std::move(novo)) += std::make_unique<Livro>("A Hora da Estrela", 1977,
                                                            "Clarice Lispector");
    std::cout << "  += encadeado: o acervo agora tem " << acervo.size() << " itens\n";
    std::cout << "  << no novo livro: " << vidas_secas << "\n";

    try {
      acervo += nullptr;
    } catch (const std::invalid_argument& erro) {
      std::cout << "  += com nullptr rejeitado: " << erro.what() << "\n";
    }

    std::cout << "  renovar sem emprestar: " << sim_nao(vidas_secas.renovar()) << "\n";
    vidas_secas.emprestar();
    std::cout << "  renovar 1: " << sim_nao(vidas_secas.renovar()) << "\n";
    std::cout << "  renovar 2: " << sim_nao(vidas_secas.renovar()) << "\n";
    std::cout << "  renovar 3: " << sim_nao(vidas_secas.renovar()) << "\n";
    std::cout << "  " << vidas_secas << "\n";
    vidas_secas.devolver();
    std::cout << "  apos devolver: " << vidas_secas << "\n";

    std::cout << "\n=== 3. os contadores ===\n";
    imprimir_contadores("dentro do escopo");
  }
  imprimir_contadores("depois do escopo");

  std::cout << "\n=== 4. os templates ===\n";
  {
    // O mesmo template, dois tipos sem parentesco: o acervo geral aceita
    // qualquer item; a estante didática, só livros.
    Acervo geral;
    geral += std::make_unique<Revista>("Revista Piaui", 2024, 219);
    geral += std::make_unique<Dvd>("Central do Brasil", 1998, 113);
    geral += std::make_unique<Dvd>("Cidade de Deus", 2002, 130);

    EstanteDeLivros didaticos;
    didaticos += std::make_unique<Livro>("O Cortico", 1890, "Aluisio Azevedo");
    didaticos += std::make_unique<Livro>("Iracema", 1865, "Jose de Alencar");
    didaticos += std::make_unique<Livro>("Memorias de um Sargento de Milicias", 1854,
                                         "Manuel Antonio de Almeida");

    // Pela estante tipada, o livro é Livro: renovar() está disponível sem cast.
    for (const auto& livro : didaticos) livro->emprestar();
    (*didaticos.begin())->renovar();
    (*geral.begin())->emprestar();

    std::cout << "  Acervo (Colecao<ItemAcervo>)   : " << geral.resumo() << "\n";
    std::cout << "  EstanteDeLivros (Colecao<Livro>): " << didaticos.resumo() << "\n";
    std::cout << "  contadores do CRTP, um por tipo: Livro::vivos=" << Livro::vivos
              << " | Revista::vivos=" << Revista::vivos << " | Dvd::vivos=" << Dvd::vivos << "\n";
  }

  std::cout << "\n=== 5. os erros ===\n";
  {
    Acervo importado;
    std::cout << "  variant: fichas de dados/catalogo.txt\n";
    for (const std::string& ficha : biblioteca::ler_fichas(CATALOGO_EXEMPLO)) {
      mostrar_interpretacao(ficha, importado);
    }

    std::cout << "  optional: busca no acervo importado\n";
    mostrar_busca(importado, "Cidade de Deus");
    mostrar_busca(importado, "O Cortico");

    std::cout << "  par de promessas, com a MESMA ficha ruim\n";
    const std::string_view ruim = "dvd;Bacurau;2019;noventa";
    const auto resposta = biblioteca::interpretar_ficha(ruim);
    std::cout << "    interpretar_ficha -> respondeu: "
              << biblioteca::descrever(std::get<biblioteca::Recusa>(resposta)) << "\n";
    try {
      const auto item = biblioteca::exigir_ficha(ruim);
      std::cout << "    exigir_ficha -> devolveu: " << *item << "\n";
    } catch (const biblioteca::FichaInvalida& erro) {
      std::cout << "    exigir_ficha      -> lancou FichaInvalida: " << erro.what() << "\n";
    }

    std::cout << "  excecao de acesso\n";
    try {
      const auto fichas = biblioteca::ler_fichas("/nao/existe/catalogo.txt");
      std::cout << "    leu " << fichas.size() << " fichas\n";
    } catch (const biblioteca::CatalogoInacessivel& erro) {
      std::cout << "    ler_fichas -> lancou CatalogoInacessivel: " << erro.what() << "\n";
    }
  }

  std::cout << "\n";
  std::cout << "vivos=" << vivos_total() << "\n";
  return 0;
}
