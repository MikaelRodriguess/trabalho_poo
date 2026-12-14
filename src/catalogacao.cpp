#include "biblioteca/catalogacao.hpp"

#include <charconv>
#include <fstream>
#include <utility>
#include <system_error>

#include "biblioteca/dvd.hpp"
#include "biblioteca/erro.hpp"
#include "biblioteca/livro.hpp"
#include "biblioteca/revista.hpp"

namespace biblioteca {

namespace {

// Separa "a;b;c;d" em campos. Até 5 basta para saber se são exatamente 4.
std::vector<std::string_view> separar(std::string_view ficha) {
  std::vector<std::string_view> campos;
  while (campos.size() < 5) {
    const std::size_t corte = ficha.find(';');
    campos.push_back(ficha.substr(0, corte));
    if (corte == std::string_view::npos) break;
    ficha.remove_prefix(corte + 1);
  }
  return campos;
}

// Número inteiro positivo, sem sobras; from_chars não lança nem aloca.
bool ler_positivo(std::string_view texto, int& valor) {
  const char* fim = texto.data() + texto.size();
  const auto [ponteiro, erro] = std::from_chars(texto.data(), fim, valor);
  return erro == std::errc{} && ponteiro == fim && valor > 0;
}

}  // namespace

std::variant<std::unique_ptr<ItemAcervo>, Recusa> interpretar_ficha(std::string_view ficha) {
  // Tudo é validado ANTES de construir: nada é alocado até se saber que a
  // ficha serve, então uma recusa não deixa nada pela metade.
  if (ficha.empty()) return Recusa::ficha_vazia;

  const std::vector<std::string_view> campos = separar(ficha);
  if (campos.size() != 4) return Recusa::campos_faltando;

  const std::string_view tipo = campos[0];
  const std::string_view titulo = campos[1];
  const std::string_view complemento = campos[3];

  if (tipo != "livro" && tipo != "revista" && tipo != "dvd") return Recusa::tipo_desconhecido;
  if (titulo.empty()) return Recusa::titulo_vazio;

  int ano = 0;
  if (!ler_positivo(campos[2], ano)) return Recusa::ano_invalido;

  if (tipo == "livro") {
    if (complemento.empty()) return Recusa::complemento_invalido;
    return std::make_unique<Livro>(std::string(titulo), ano, std::string(complemento));
  }

  int numero = 0;
  if (!ler_positivo(complemento, numero)) return Recusa::complemento_invalido;
  if (tipo == "revista") return std::make_unique<Revista>(std::string(titulo), ano, numero);
  return std::make_unique<Dvd>(std::string(titulo), ano, numero);
}

std::unique_ptr<ItemAcervo> exigir_ficha(std::string_view ficha) {
  // Reaproveita a validação: valida uma vez só e transforma a recusa em exceção.
  auto resultado = interpretar_ficha(ficha);
  if (const Recusa* motivo = std::get_if<Recusa>(&resultado)) {
    throw FichaInvalida(*motivo);
  }
  return std::get<std::unique_ptr<ItemAcervo>>(std::move(resultado));
}

std::vector<std::string> ler_fichas(const std::filesystem::path& caminho) {
  // Sobrecarga com error_code: a ausência do arquivo vira dado, não exceção da
  // biblioteca padrão, e a exceção que sai daqui é a do projeto.
  std::error_code codigo;
  if (!std::filesystem::exists(caminho, codigo)) {
    if (!codigo) codigo = std::make_error_code(std::errc::no_such_file_or_directory);
    throw CatalogoInacessivel(caminho, codigo);
  }

  std::ifstream arquivo(caminho);
  if (!arquivo) {
    throw CatalogoInacessivel(caminho, std::make_error_code(std::errc::permission_denied));
  }

  std::vector<std::string> fichas;
  std::string linha;
  while (std::getline(arquivo, linha)) {
    fichas.push_back(linha);
  }
  return fichas;
}

bool catalogar_ficha(std::string_view ficha, Acervo& acervo, VisorDoAcervo& visor) {
  auto resultado = interpretar_ficha(ficha);
  if (const Recusa* motivo = std::get_if<Recusa>(&resultado)) {
    visor.ficha_recusada(ficha, *motivo);
    return false;
  }
  auto& item = std::get<std::unique_ptr<ItemAcervo>>(resultado);
  const ItemAcervo& catalogado = *item;  // continua valendo: a posse muda, o objeto não
  acervo += std::move(item);
  visor.item_catalogado(catalogado);
  return true;
}

std::size_t importar_catalogo(const std::filesystem::path& caminho, Acervo& acervo,
                              VisorDoAcervo& visor) {
  const std::vector<std::string> fichas = ler_fichas(caminho);
  std::size_t aceitas = 0;
  for (const std::string& ficha : fichas) {
    if (catalogar_ficha(ficha, acervo, visor)) ++aceitas;
  }
  return aceitas;
}

}  // namespace biblioteca
