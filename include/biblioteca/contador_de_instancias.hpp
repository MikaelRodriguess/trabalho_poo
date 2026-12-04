#pragma once

namespace biblioteca {

// CRTP: Livro herda de ContadorDeInstancias<Livro>, Revista de
// ContadorDeInstancias<Revista>. Cada instanciação é um tipo diferente, então
// cada classe tem os seus próprios vivos/criados. Herdar todas de um mesmo
// ContadorDeInstancias<ItemAcervo> compilaria e juntaria tudo num contador só.
template <typename T>
class ContadorDeInstancias {
 public:
  inline static int vivos = 0;
  inline static int criados = 0;

  [[nodiscard]] static bool fechou() noexcept { return vivos == 0; }

 protected:
  // Protegido e NÃO virtual: ninguém guarda nem destrói um item por um
  // ContadorDeInstancias*, então ele não precisa de vtable e não aumenta o objeto.
  ContadorDeInstancias() noexcept {
    ++vivos;
    ++criados;
  }

  // Copiar também é nascer.
  ContadorDeInstancias(const ContadorDeInstancias&) noexcept {
    ++vivos;
    ++criados;
  }

  // Atribuir não cria nem destrói ninguém.
  ContadorDeInstancias& operator=(const ContadorDeInstancias&) noexcept { return *this; }

  ~ContadorDeInstancias() { --vivos; }
};

}  // namespace biblioteca
