# Decisões de desenho

## 1. Por que a base é abstrata?

Porque não existe "item genérico" na estante. Prazo de empréstimo e detalhe da ficha só têm resposta no livro (14 dias, autor), na revista (3 dias, edição) ou no DVD (7 dias, duração). Com um corpo padrão, um tipo novo que esquecesse de sobrescrever sairia emprestando com o prazo errado sem ninguém perceber.

## 2. Por que cada herança é da forma que é?

- **Pública:** livro, revista e DVD *são* itens; onde a biblioteca espera um item, qualquer um deles serve.
- **Múltipla:** o livro é um item e *cumpre* o contrato de renovação; a revista não, porque precisa voltar logo. Como `Renovavel` não tem dados, herdar das duas não duplica estado.
- **Privada:** o acervo é *feito com* um vector, não *é* um. Expus só `size`, `empty`, `begin` e `end`. Deixei de fora `push_back`, `insert`, `erase`, `clear` e `operator[]`, para que ninguém de fora insira no meio, remova itens ou esvazie a estante: só se entra pelo `+=`, que recusa `nullptr`. Limite: o `begin`/`end` não-const ainda permitem trocar um `unique_ptr`; por isso o `main` só percorre o acervo por referência const.

## 3. Quem é dono de quê?

O `Acervo` é o único dono dos itens, e isso está no tipo: `vector<unique_ptr<ItemAcervo>>`. O `+=` recebe o `unique_ptr` por valor, então a posse passa para o acervo. Quando ele sai de escopo, cada item é destruído pelo destrutor virtual da base, e os contadores fecham em zero. A referência `Livro& vidas_secas` no `main` só observa: não destrói nada.

## 4. Por que cada operador é membro ou livre?

- **`operator<<` é livre:** o lado esquerdo é o `ostream`, que não é classe minha.
- **`operator+=` é membro:** o lado esquerdo é o próprio acervo, que é quem muda. Ele devolve `*this`, como o `+=` embutido.

# Unidade III

## 5. Por que a sua classe virou um template?

Porque o acervo geral e a estante de livros didáticos eram a mesma coleção escrita para dois tipos. A estante só guarda livros, e por isso consegue somar as renovações que ainda restam. Sem o template, eu teria copiado o `Acervo` inteiro numa `EstanteDeLivros`: a herança privada com os `using`, o `+=` que recusa `nullptr`, a busca e a contagem de emprestados. Uma estante de periódicos seria a terceira cópia. O contador de instâncias tinha o mesmo problema: a mesma meia dúzia de linhas copiada em `Livro`, `Revista` e `Dvd`. Agora ele é uma base CRTP só.

## 6. Qual a razão de domínio de cada restrição?

- **`is_base_of_v<ItemAcervo, T>`:** a coleção consulta título e situação de cada exemplar. Uma `Colecao<std::string>` seria uma estante de coisas que não se emprestam nem têm prazo, e `buscar` e `quantos_emprestados` não teriam o que consultar.
- **`!is_const_v<T>`:** exemplar na estante muda de situação, porque sai emprestado e volta. Numa `Colecao<const Livro>`, quem percorre a estante não conseguiria emprestar nada, e a contagem de emprestados ficaria congelada para sempre.

## 7. Por que cada operação de erro tem a forma que tem?

- **`optional` em `buscar(titulo)`:** quem pergunta se um título está na estante pode seguir sem ele, procurando em outra estante ou fazendo uma reserva. Não há motivo a explicar: o título está lá ou não está.
- **`variant` em `interpretar_ficha`:** quem importa o catálogo precisa saber *por que* a ficha foi recusada, porque ano errado e tipo desconhecido pedem correções diferentes. Além disso, uma ficha ruim não pode parar a importação das outras linhas.
- **Exceção em `exigir_ficha` e `ler_fichas`:** `exigir_ficha` promete devolver um item, e com uma ficha ruim não há item para devolver nem caminho a escolher. `ler_fichas` promete as linhas do catálogo, e sem o arquivo quem chama só pode desistir e avisar. Por isso `FichaInvalida` guarda o motivo e `CatalogoInacessivel` guarda o caminho e o `error_code`. A mesma ficha ruim, `dvd;Bacurau;2019;noventa`, é resposta numa função e exceção na outra: a forma do erro segue a promessa da assinatura.

## 8. Por que a base do CRTP não é virtual, e por que o construtor é protegido?

Porque `ContadorDeInstancias<T>` não é uma base polimórfica. Ninguém guarda um livro como `ContadorDeInstancias<Livro>*` nem o destrói por ele: quem destrói é o `unique_ptr<ItemAcervo>`, pelo destrutor virtual de `ItemAcervo`. Sem nenhuma virtual, ela não acrescenta ponteiro de vtable e a chamada se resolve na compilação. O `contrato.hpp` afirma isso com `!is_polymorphic_v`. O construtor é protegido porque um contador sozinho não é nada no domínio: ele só nasce como parte de um livro, revista ou DVD. Se fosse público, alguém poderia criar um `ContadorDeInstancias<Livro>` avulso e somar um livro que não existe em `Livro::vivos`.

## O que o compilador disse

As três quebras foram feitas de propósito, compiladas com `cmake --build build` e desfeitas em seguida. O código do repositório é o correto.

### Quebra 1: instanciar `Colecao` com um T proibido

Acrescentei `biblioteca::Colecao<std::string> estante_de_textos;` no começo do `main`. Disparou o primeiro `static_assert`, o de `is_base_of_v<ItemAcervo, T>`, com a minha mensagem:

```
In file included from /home/mikael-rodrigues/Projetos/trabalho_poo/src/main.cpp:11:
/home/mikael-rodrigues/Projetos/trabalho_poo/include/biblioteca/colecao.hpp: In instantiation of ‘class biblioteca::Colecao<std::__cxx11::basic_string<char> >’:
/home/mikael-rodrigues/Projetos/trabalho_poo/src/main.cpp:65:36:   required from here
   65 |   biblioteca::Colecao<std::string> estante_de_textos;  // QUEBRA 1
      |                                    ^~~~~~~~~~~~~~~~~
/home/mikael-rodrigues/Projetos/trabalho_poo/include/biblioteca/colecao.hpp:32:22: error: static assertion failed: Colecao<T>: T precisa derivar de ItemAcervo. A colecao empresta, devolve e consulta a situacao de cada exemplar; algo que nao e item do acervo nao tem titulo, prazo nem situacao
   32 |   static_assert(std::is_base_of_v<ItemAcervo, T>,
      |                 ~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~
In file included from /usr/include/c++/16/string:58,
                 from /usr/include/c++/16/bits/locale_classes.h:43,
                 from /usr/include/c++/16/bits/ios_base.h:43,
                 from /usr/include/c++/16/ios:46,
                 from /usr/include/c++/16/bits/ostream.h:43,
                 from /usr/include/c++/16/ostream:42,
                 from /usr/include/c++/16/iostream:43,
                 from /home/mikael-rodrigues/Projetos/trabalho_poo/src/main.cpp:1:
  • ‘biblioteca::ItemAcervo’ is not a base of ‘std::__cxx11::basic_string<char>’
    /usr/include/c++/16/bits/basic_string.h:93:11:
       93 |     class basic_string
          |           ^~~~~~~~~~~~
```

### Quebra 2: trocar o `if constexpr` de `resumo()` por `if` comum

Para `T = Livro`, os dois ramos compilam, porque `Livro` tem `renovacoes_restantes()`. Para `T = ItemAcervo` (o `Acervo`), o ramo das renovações deixa de valer, porque a base não tem essa função:

```
In file included from /home/mikael-rodrigues/Projetos/trabalho_poo/src/main.cpp:11:
/home/mikael-rodrigues/Projetos/trabalho_poo/include/biblioteca/colecao.hpp: In instantiation of ‘std::string biblioteca::Colecao<T>::resumo() const [with T = biblioteca::ItemAcervo; std::string = std::__cxx11::basic_string<char>]’:
/home/mikael-rodrigues/Projetos/trabalho_poo/src/main.cpp:137:71:   required from here
  137 |     std::cout << "  Acervo (Colecao<ItemAcervo>)   : " << geral.resumo() << "\n";
      |                                                           ~~~~~~~~~~~~^~
/home/mikael-rodrigues/Projetos/trabalho_poo/include/biblioteca/colecao.hpp:88:29: error: ‘class biblioteca::ItemAcervo’ has no member named ‘renovacoes_restantes’
   88 |         renovacoes += item->renovacoes_restantes();
      |                       ~~~~~~^~~~~~~~~~~~~~~~~~~~
```

### Quebra 3: acrescentar `ano_no_futuro` a `Recusa` sem tratar no `switch`

Com o portão, o aviso `-Wswitch` vira erro (`[-Werror=switch]`):

```
/home/mikael-rodrigues/Projetos/trabalho_poo/src/recusa.cpp: In function ‘std::string_view biblioteca::descrever(Recusa)’:
/home/mikael-rodrigues/Projetos/trabalho_poo/src/recusa.cpp:7:10: error: enumeration value ‘ano_no_futuro’ not handled in switch [-Werror=switch]
    7 |   switch (motivo) {
      |          ^
cc1plus: all warnings being treated as errors
```

## Uso de assistente de IA

**Assistente:** Claude Code (Claude Opus 5.5).

**Para quê:** eu defini o tema, as classes e o papel de cada uma no desenho. A partir disso, o assistente me ajudou a escrever o código (classes, `contrato.hpp`, `main.cpp`, CMake e Makefile), o README que eu revisei e um rascunho das respostas. Os commits foram feitos por etapa, rodando `make verifica` a cada uma.

**O que ele errou:**
- Escreveu que o `contrato.hpp` tinha 19 `static_assert`; são 17.
- Afirmou que o `main` percorria o acervo só por referência const, mas um dos laços usava o acervo não-const. Corrigido depois de conferir o texto contra o código.

**Unidade III:**
- **Para quê:** a partir do enunciado do exercício e do roteiro das Aulas 18 a 20, o assistente auxiliou propondo onde cada requisito cabia no tema. Ele escreveu `Colecao<T>`, `ContadorDeInstancias<T>`, a hierarquia de erros e a catalogação por fichas.
- **O que ele errou:** na primeira captura das quebras, filtrou a saída do compilador com `grep` e cortou as mensagens pela metade, o que não atende ao pedido de "mensagem inteira". Refez as quebras e copiou a saída completa.
