#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "biblioteca/item_acervo.hpp"
#include "biblioteca/livro.hpp"
#include "biblioteca/renovavel.hpp"

namespace biblioteca {

// Uma coleção é FEITA COM um vector, não É um vector. A herança privada (escrita
// explicitamente) impede que ela seja usada como vector qualquer: quem está de
// fora não pode inserir no meio, apagar ou esvaziar a estante. A entrada
// prevista é o +=, e a coleção é a única dona de cada item.
// Limite conhecido: begin/end não-const dão acesso ao unique_ptr, o que ainda
// permitiria trocar ou anular um item (ver DECISAO.md, pergunta 2).
//
// Template porque o acervo geral (qualquer item) e a estante de livros didáticos
// (só livros) eram a mesma classe escrita para dois tipos. Toda a definição
// mora aqui: quem instancia precisa vê-la.
template <typename T>
class Colecao final : private std::vector<std::unique_ptr<T>> {
  static_assert(std::is_base_of_v<ItemAcervo, T>,
                "Colecao<T>: T precisa derivar de ItemAcervo. A colecao empresta, "
                "devolve e consulta a situacao de cada exemplar; algo que nao e "
                "item do acervo nao tem titulo, prazo nem situacao");
  static_assert(!std::is_const_v<T>,
                "Colecao<T>: T nao pode ser const. Exemplar na estante muda de "
                "situacao (emprestado/disponivel); um item const nunca poderia "
                "ser emprestado");

  using Estante = std::vector<std::unique_ptr<T>>;

 public:
  // Reexpostos: só consultar o tamanho e percorrer.
  using Estante::begin;
  using Estante::empty;
  using Estante::end;
  using Estante::size;

  // Membro: altera a coleção da esquerda e devolve *this, como o += embutido.
  // Recebe o unique_ptr por valor: a posse do item passa para a coleção.
  Colecao& operator+=(std::unique_ptr<T> item) {
    // Uma posição vazia na estante quebraria quem percorre a coleção.
    if (!item) {
      throw std::invalid_argument("nao se cataloga um item inexistente (nullptr)");
    }
    this->push_back(std::move(item));
    return *this;
  }

  [[nodiscard]] std::size_t quantos_emprestados() const {
    std::size_t total = 0;
    for (const std::unique_ptr<T>& item : *this) {
      if (!item->esta_disponivel()) ++total;
    }
    return total;
  }

  // Ausência é resposta, não erro: quem pergunta se o título está na estante
  // pode seguir sem ele (vai procurar em outra estante, ou reservar).
  [[nodiscard]] std::optional<std::reference_wrapper<const T>> buscar(
      std::string_view titulo) const {
    for (const std::unique_ptr<T>& item : *this) {
      if (item->get_titulo() == titulo) return std::cref(*item);
    }
    return std::nullopt;
  }

  // A moldura do resumo é a mesma; o que entra nela depende de T, e a decisão
  // é tomada na compilação: só uma coleção de itens renováveis sabe somar
  // renovações. Para Colecao<ItemAcervo>, renovacoes_restantes() nem existe.
  [[nodiscard]] std::string resumo() const {
    std::string texto = std::to_string(size()) + " item(ns), " +
                        std::to_string(quantos_emprestados()) + " emprestado(s)";
    if constexpr (std::is_base_of_v<Renovavel, T>) {
      int renovacoes = 0;
      for (const std::unique_ptr<T>& item : *this) {
        renovacoes += item->renovacoes_restantes();
      }
      texto += ", " + std::to_string(renovacoes) + " renovacao(oes) ainda disponivel(is)";
    } else {
      texto += ", itens de tipos variados (renovacao nao se aplica a todos)";
    }
    return texto;
  }
};

// O caso comum continua com nome curto.
using Acervo = Colecao<ItemAcervo>;
using EstanteDeLivros = Colecao<Livro>;

}  // namespace biblioteca
