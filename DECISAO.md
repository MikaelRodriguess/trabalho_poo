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

# Unidade III — o segundo front-end

## 9. O que mudou de lugar no seu código para que a GUI fosse possível?

A catalogação. No `main` do terminal havia a `mostrar_interpretacao()`, que interpretava a ficha, punha o item no acervo e imprimia "aceita" ou "recusada", tudo junto. Só a impressão era do terminal: decidir se a ficha serve e pôr o item no acervo é regra da biblioteca, e a janela precisaria repetir isso. Essa parte foi para o núcleo como `catalogar_ficha()` e `importar_catalogo()`, que avisam quem estiver na frente pela interface `VisorDoAcervo`. A impressão ficou no `VisorDeTerminal`, e o `main.cpp` saiu de `src/` para `terminal/`. A tradução de motivo em texto, `descrever(Recusa)`, já morava no núcleo desde a entrega anterior (`src/recusa.cpp`), então a janela só a chamou; não precisei de um segundo `switch`. No CMake, o caminho do catálogo de exemplo virou uma variável, para valer nos dois executáveis.

## 10. Como se liga e desliga a GUI, e o que acontece com o `find_package` quando ela está desligada?

A opção é `BIBLIOTECA_GUI`, ligada por padrão. Com a GUI ligada: `make` (ou `cmake -S . -B build && cmake --build build`), que produz `build/demo` e `build/janela`. Com a GUI desligada: `make GUI=OFF` (ou `cmake -S . -B build -DBIBLIOTECA_GUI=OFF && cmake --build build`), que produz só `build/demo`. O `find_package(Qt6 ...)`, o `AUTOMOC` e o alvo `janela` estão todos dentro do `if(BIBLIOTECA_GUI)`. Desligada, o CMake nem chega a essas linhas: o Qt não é procurado, e o projeto constrói numa máquina sem Qt. Para conferir, depois de configurar com `OFF`, `grep Qt6_DIR build/CMakeCache.txt` não acha nada, porque essa variável só é criada quando o `find_package` roda. Ao trocar de `ON` para `OFF` na mesma pasta, convém um `make limpa` antes; senão o executável `janela` da construção anterior continua em `build/`.

## 11. O Qt cria widgets com `new` e você não escreve `delete`. Isso contradiz o que você aprendeu sobre posse?

Não, porque são duas disciplinas de posse, cada uma do seu lado. Do lado do núcleo, a `JanelaDoAcervo` guarda o `Acervo` por valor, e o acervo é dono dos itens por `unique_ptr`, como no terminal. Do lado do Qt, cada widget nasce com `this` como pai (`new QLineEdit(this)`), e isso entrega a posse à janela pela árvore de objetos. Os ponteiros `campo_ficha_`, `lista_`, `status_` etc. só observam. Os `QHBoxLayout` nascem sem pai, mas o `addLayout` os entrega ao `QVBoxLayout`, que é da janela. A janela em si fica na pilha do `main` da GUI e não tem pai; ao sair de escopo, leva os filhos junto. A fronteira entre as duas posses é o `mostrar_acervo()`: ele percorre o acervo por `const unique_ptr&` e entrega à `QListWidget` só uma cópia do texto de `ficha()`, convertida por `para_qt()`. Nenhum item passa para o Qt, e a lista é refeita a partir do acervo a cada mudança. Do mesmo jeito, o `item_catalogado()` recebe o item por `const&` e não guarda nada.

## 12. O Qt proíbe duas bases `QObject` em vez de resolvê-las com herança virtual. Por quê?

Porque um `QObject` não é uma capacidade que se acumula, é uma identidade: tem nome, um pai, uma lista de filhos e as suas conexões. A `Duplicada` da quebra 3 teria dois de cada. Os widgets criados com ela como pai entrariam na lista de filhos de qual dos dois? Um `connect` com ela de receptor seria desfeito na destruição de qual deles? Para o `parent()` de um filho, ela seria quem? "Esta janela" deixaria de ser uma pergunta com resposta. A herança virtual juntaria os dois `QObject` num só, mas não resolveria o problema de domínio: `QWidget` e `QLabel` continuariam, cada um, achando que manda sozinho naquela identidade (e o `QLabel` já é um `QWidget`, então haveria duas janelas num objeto só). Por isso o Qt proíbe em vez de remendar. A herança múltipla que ele aceita é a que eu uso: um `QObject` só, e as outras bases sem estado, como `VisorDoAcervo`, que o `contrato.hpp` obriga a não ter dados, do mesmo jeito que `Renovavel` no `Livro`.

## O que o compilador disse

As três quebras foram feitas de propósito, compiladas com `make` e desfeitas em seguida. O código do repositório é o correto.

### Quebra 1: desligar o AUTOMOC

Comentei `set_target_properties(janela PROPERTIES AUTOMOC ON)` no `CMakeLists.txt`. Os dois `.cpp` da janela compilaram. O erro veio na **ligação**, depois de `Linking CXX executable janela`, e quem reclama é o `ld`: a macro `Q_OBJECT` declara funções virtuais que só o moc escreve, e sem elas a vtable de `JanelaDoAcervo` nunca é gerada.

```
[ 85%] Building CXX object CMakeFiles/janela.dir/gui/janela_do_acervo.cpp.o
[ 92%] Building CXX object CMakeFiles/janela.dir/gui/main.cpp.o
[100%] Linking CXX executable janela
/usr/bin/ld.bfd: CMakeFiles/janela.dir/gui/main.cpp.o: na função "JanelaDoAcervo::~JanelaDoAcervo()":
main.cpp:(.text._ZN14JanelaDoAcervoD2Ev[_ZN14JanelaDoAcervoD5Ev]+0xd): referência não definida para "vtable for JanelaDoAcervo"
/usr/bin/ld.bfd: main.cpp:(.text._ZN14JanelaDoAcervoD2Ev[_ZN14JanelaDoAcervoD5Ev]+0x19): referência não definida para "vtable for JanelaDoAcervo"
/usr/bin/ld.bfd: main.cpp:(.text._ZN14JanelaDoAcervoD2Ev[_ZN14JanelaDoAcervoD5Ev]+0x26): referência não definida para "vtable for JanelaDoAcervo"
/usr/bin/ld.bfd: CMakeFiles/janela.dir/gui/janela_do_acervo.cpp.o: na função "JanelaDoAcervo::JanelaDoAcervo(QWidget*)":
janela_do_acervo.cpp:(.text+0xce): referência não definida para "vtable for JanelaDoAcervo"
/usr/bin/ld.bfd: janela_do_acervo.cpp:(.text+0xdd): referência não definida para "vtable for JanelaDoAcervo"
/usr/bin/ld.bfd: CMakeFiles/janela.dir/gui/janela_do_acervo.cpp.o:janela_do_acervo.cpp:(.text+0xed): mais referências não definidas para "vtable for JanelaDoAcervo" seguir
collect2: error: ld returned 1 exit status
```

### Quebra 2: `VisorDoAcervo` antes de `QWidget`

Troquei a declaração para `class JanelaDoAcervo final : public biblioteca::VisorDoAcervo, public QWidget`. O erro vem da compilação do código que o moc gerou: ele toma a primeira base como a do Qt e procura nela o `staticMetaObject`, que a minha interface de domínio não tem. A primeira mensagem:

```
/home/mikael-rodrigues/Projetos/trabalho_poo/build/janela_autogen/DMHXEJ42XS/moc_janela_do_acervo.cpp:54:61: error: ‘staticMetaObject’ is not a member of ‘biblioteca::VisorDoAcervo’
   54 |     QMetaObject::SuperData::link<biblioteca::VisorDoAcervo::staticMetaObject>(),
      |                                                             ^~~~~~~~~~~~~~~~
```

Na sequência vieram mais quatro erros, entre eles `‘qt_metacast’ is not a member of ‘biblioteca::VisorDoAcervo’` e `‘qt_metacall’ is not a member of ‘biblioteca::VisorDoAcervo’`.

### Quebra 3: uma classe com duas bases do Qt

Acrescentei ao fim de `gui/janela_do_acervo.hpp` a classe `Duplicada : public QWidget, public QLabel`, com `Q_OBJECT`. São duas mensagens, de dois programas diferentes.

O **moc** é o primeiro a falar, antes de qualquer compilação. É um aviso, e diz que o Qt não aceita o desenho:

```
AutoMoc: /home/mikael-rodrigues/Projetos/trabalho_poo/gui/janela_do_acervo.hpp:51:1: warning: Class Duplicada inherits from two QObject subclasses QWidget and QLabel. This is not supported!
```

O **compilador** vem depois. Com o portão ligado, o primeiro erro foi o aviso `inaccessible-base` promovido a erro pelo `-Werror`, já que `QLabel` também deriva de `QWidget`:

```
/home/mikael-rodrigues/Projetos/trabalho_poo/gui/janela_do_acervo.hpp:49:7: error: direct base ‘QWidget’ inaccessible in ‘Duplicada’ due to ambiguity [-Werror=inaccessible-base]
   49 | class Duplicada : public QWidget, public QLabel {
      |       ^~~~~~~~~
cc1plus: all warnings being treated as errors
```

Esse erro para o build antes de compilar o código do moc. Rodei de novo com `make -k`, para o build seguir depois do primeiro erro, e aí apareceu o diamante:

```
/home/mikael-rodrigues/Projetos/trabalho_poo/build/janela_autogen/DMHXEJ42XS/moc_janela_do_acervo.cpp: In static member function ‘static void Duplicada::qt_static_metacall(QObject*, QMetaObject::Call, int, void**)’:
/home/mikael-rodrigues/Projetos/trabalho_poo/build/janela_autogen/DMHXEJ42XS/moc_janela_do_acervo.cpp:125:43: error: ‘QObject’ is an ambiguous base of ‘Duplicada’
  125 |     auto *_t = static_cast<Duplicada *>(_o);
      |                                           ^
```

As duas dizem coisas diferentes. O moc recusa o desenho: um objeto do Qt só pode ter um `QObject`. O compilador mostra a consequência: `Duplicada` tem dois subobjetos `QObject`, um vindo de `QWidget` e outro de `QLabel`, e a conversão para `QObject*` não sabe qual dos dois escolher.

## Uso de assistente de IA

**Assistente:** Claude Code (Claude Opus 5.5).

**Para quê:** eu defini o tema, as classes e o papel de cada uma no desenho. A partir disso, o assistente me ajudou a escrever o código (classes, `contrato.hpp`, `main.cpp`, CMake e Makefile), o README que eu revisei e um rascunho das respostas. Os commits foram feitos por etapa, rodando `make verifica` a cada uma.

**O que ele errou:**
- Escreveu que o `contrato.hpp` tinha 19 `static_assert`; são 17.
- Afirmou que o `main` percorria o acervo só por referência const, mas um dos laços usava o acervo não-const. Corrigido depois de conferir o texto contra o código.

**Unidade III — templates e erros:**
- **Para quê:** a partir do enunciado do exercício e do roteiro das Aulas 18 a 20, o assistente auxiliou propondo onde cada requisito cabia no tema. Ele ajudou a escrever `Colecao<T>`, `ContadorDeInstancias<T>`, a hierarquia de erros e a catalogação por fichas.
- **O que ele errou:** na primeira captura das quebras, filtrou a saída do compilador com `grep` e cortou as mensagens pela metade, o que não atende ao pedido de "mensagem inteira". Refez as quebras e copiou a saída completa.

**Unidade III — o segundo front-end:**
- **Para quê:** separar o terminal do núcleo (mover a catalogação para `catalogar_ficha`/`importar_catalogo` e criar a `VisorDoAcervo`), montar o bloco `if(BIBLIOTECA_GUI)` no CMake e escrever a `JanelaDoAcervo`.

- **O que ele errou:** no README, escreveu que o núcleo não tinha "iostream de saída", mas o `item_acervo.hpp` declara o `operator<<` para `ostream`. Percebi ao conferir com `grep` e corrigi antes do commit.
