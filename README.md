# Biblioteca: acervo polimórfico em C++17

Trabalhos práticos das Unidades II e III de Programação Orientada a Objetos (UFPB, 2026.2), no mesmo tema da Unidade I: o acervo de uma biblioteca. Na Unidade I a biblioteca guardava só livros, por meio de ponteiros crus. Agora o acervo guarda itens de tipos diferentes (livros, revistas e DVDs), e todos podem ser emprestados e devolvidos. Cada tipo tem o seu prazo de empréstimo e a sua forma de se descrever na ficha catalográfica.

Nem todo item aceita renovação. O livro pode ter o empréstimo prorrogado até duas vezes por empréstimo. A revista volta em três dias e não renova, porque a próxima edição chega logo. O DVD tem prazo de uma semana. O `Acervo` é o único dono dos itens: eles só entram pelo `+=`, como `std::unique_ptr`, e são destruídos junto com ele, o que os contadores estáticos comprovam ao fim do programa.

Na Unidade III, o acervo virou o template `Colecao<T>`, que também serve para a estante de livros didáticos (`Colecao<Livro>`); os contadores viraram uma base CRTP; e a catalogação a partir de fichas de texto passou a declarar no tipo o que pode dar errado: `optional` na busca, `variant` com o motivo da recusa e exceções quando não há o que devolver.

## Como compilar e rodar

Requisitos: CMake 3.16 ou superior, um compilador C++17 (GCC ou Clang) e `make`.

| Comando | O que faz |
|---|---|
| `make` | configura e compila em `build/` |
| `make roda` | compila e executa a demonstração |
| `make verifica` | compila sob o portão de avisos (`-Werror`), roda e confere que a última linha é `vivos=0` |
| `make limpa` | apaga a pasta `build/` |

## As classes

| Classe | Papel no domínio | Forma de herança |
|---|---|---|
| `ItemAcervo` | Base abstrata de tudo que se empresta. Guarda título, ano e situação. `ficha()` é a moldura não virtual (NVI) que chama as puras `tipo()`, `prazo_emprestimo_dias()` e `detalhe()`. | Raiz da hierarquia. Destrutor virtual, cópia deletada. |
| `Renovavel` | Interface pura: o contrato de quem aceita prorrogar o empréstimo (`renovar()`, `renovacoes_restantes()`). Não tem dados. | Raiz. Só funções puras e destrutor virtual. |
| `Livro` | Item com autor, prazo de 14 dias e até 2 renovações por empréstimo. | `final`, pública e **múltipla**: `public ItemAcervo, public Renovavel`, mais `ContadorDeInstancias<Livro>` |
| `Revista` | Periódico com número de edição, prazo de 3 dias, sem renovação. | `final`, `public ItemAcervo`, mais `ContadorDeInstancias<Revista>` |
| `Dvd` | Mídia com duração em minutos, prazo de 7 dias, sem renovação. | `final`, `public ItemAcervo`, mais `ContadorDeInstancias<Dvd>` |
| `Colecao<T>` | Template (Unidade III): coleção dona dos itens. Reexpõe só `size`, `empty`, `begin` e `end`; a inserção é só por `operator+=`. Tem `buscar()` (`optional`), `quantos_emprestados()` e `resumo()` (com `if constexpr`). `Acervo = Colecao<ItemAcervo>` e `EstanteDeLivros = Colecao<Livro>`. | **privada**: `private std::vector<std::unique_ptr<T>>` |
| `ContadorDeInstancias<T>` | Base CRTP com `vivos` e `criados` estáticos; cada concreta herda com o próprio tipo e tem contadores separados. | Base não virtual, com construtor, cópia e destrutor protegidos |
| `ErroDeBiblioteca`, `FichaInvalida`, `CatalogoInacessivel` | Exceções do projeto: a raiz e duas folhas, uma de conteúdo (a ficha não serve, guarda a `Recusa`) e uma de acesso (o arquivo não pode ser lido, guarda o caminho e o `error_code`). | `public std::runtime_error` → `public ErroDeBiblioteca` |

A catalogação (`catalogacao.hpp`) lê fichas de texto como `livro;Dom Casmurro;1899;Machado de Assis`. `interpretar_ficha()` devolve `std::variant<std::unique_ptr<ItemAcervo>, Recusa>`, em que `Recusa` é um `enum class` com seis motivos; `exigir_ficha()` faz a mesma validação e lança `FichaInvalida`; `ler_fichas()` lê o arquivo e lança `CatalogoInacessivel`. O catálogo de exemplo fica em `dados/catalogo.txt`.

O arquivo `include/biblioteca/contrato.hpp` reúne, em `static_assert`, as propriedades do desenho (base abstrata, interface sem dados, concretas `final`, herança múltipla e privada e, desde a Unidade III, os tipos distintos do template e o contador CRTP de cada concreta). Ele é incluído pelo `main.cpp`, então o projeto não compila se alguma deixar de valer.

## Estrutura

```
include/biblioteca/   cabeçalhos (um por classe ou template) e contrato.hpp
src/                  implementações e main.cpp
dados/catalogo.txt    fichas de catalogação usadas na seção 5 da demonstração
CMakeLists.txt        biblioteca biblioteca_core + executável demo, portão de avisos
Makefile              alvos make, roda, verifica e limpa
DECISAO.md            as decisões de desenho e o registro do uso de IA
```

## Saída de `make roda`

```
./build/demo
=== 1. o acervo polimorfico ===
  [Livro] "Dom Casmurro" (1899) - Machado de Assis, renovacoes restantes: 2 | prazo 14 dias | disponivel
  [Revista] "Revista Piaui" (2024) - edicao n. 218 | prazo 3 dias | disponivel
  [DVD] "Central do Brasil" (1998) - 113 min | prazo 7 dias | disponivel
  -- depois de emprestar todos --
  [Livro] "Dom Casmurro" (1899) - Machado de Assis, renovacoes restantes: 2 | prazo 14 dias | emprestado
  [Revista] "Revista Piaui" (2024) - edicao n. 218 | prazo 3 dias | emprestado
  [DVD] "Central do Brasil" (1998) - 113 min | prazo 7 dias | emprestado

=== 2. os operadores ===
  += encadeado: o acervo agora tem 5 itens
  << no novo livro: [Livro] "Vidas Secas" (1938) - Graciliano Ramos, renovacoes restantes: 2 | prazo 14 dias | disponivel
  += com nullptr rejeitado: nao se cataloga um item inexistente (nullptr)
  renovar sem emprestar: recusado
  renovar 1: ok
  renovar 2: ok
  renovar 3: recusado
  [Livro] "Vidas Secas" (1938) - Graciliano Ramos, renovacoes restantes: 0 | prazo 14 dias | emprestado
  apos devolver: [Livro] "Vidas Secas" (1938) - Graciliano Ramos, renovacoes restantes: 2 | prazo 14 dias | disponivel

=== 3. os contadores ===
  dentro do escopo: livros vivos=3 criados=3 | revistas vivos=1 criados=1 | dvds vivos=1 criados=1 | total vivos=5
  depois do escopo: livros vivos=0 criados=3 | revistas vivos=0 criados=1 | dvds vivos=0 criados=1 | total vivos=0

=== 4. os templates ===
  Acervo (Colecao<ItemAcervo>)   : 3 item(ns), 1 emprestado(s), itens de tipos variados (renovacao nao se aplica a todos)
  EstanteDeLivros (Colecao<Livro>): 3 item(ns), 3 emprestado(s), 5 renovacao(oes) ainda disponivel(is)
  contadores do CRTP, um por tipo: Livro::vivos=3 | Revista::vivos=1 | Dvd::vivos=2

=== 5. os erros ===
  variant: fichas de dados/catalogo.txt
    aceita   : [Livro] "Grande Sertao: Veredas" (1956) - Joao Guimaraes Rosa, renovacoes restantes: 2 | prazo 14 dias | disponivel
    aceita   : [Revista] "Revista Piaui" (2024) - edicao n. 219 | prazo 3 dias | disponivel
    aceita   : [DVD] "Cidade de Deus" (2002) - 130 min | prazo 7 dias | disponivel
    recusada : "livro;O Cortico;;Aluisio Azevedo" -> ano nao numerico ou nao positivo
    recusada : "cd;Tropicalia ou Panis et Circencis;1968;Varios" -> tipo desconhecido (use livro, revista ou dvd)
    recusada : "dvd;Bacurau;2019;noventa" -> autor vazio, ou edicao/duracao nao numerica ou nao positiva
    recusada : "livro;Iracema;1865" -> esperados 4 campos: tipo;titulo;ano;complemento
  optional: busca no acervo importado
    buscar("Cidade de Deus") -> [DVD] "Cidade de Deus" (2002) - 130 min | prazo 7 dias | disponivel
    buscar("O Cortico") -> nullopt (nao esta na estante)
  par de promessas, com a MESMA ficha ruim
    interpretar_ficha -> respondeu: autor vazio, ou edicao/duracao nao numerica ou nao positiva
    exigir_ficha      -> lancou FichaInvalida: ficha recusada: autor vazio, ou edicao/duracao nao numerica ou nao positiva
  excecao de acesso
    ler_fichas -> lancou CatalogoInacessivel: nao foi possivel ler o catalogo '/nao/existe/catalogo.txt': No such file or directory

vivos=0
```
