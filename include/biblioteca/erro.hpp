#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#include "biblioteca/recusa.hpp"

namespace biblioteca {

// Raiz dos erros do projeto. Deriva de runtime_error, que já guarda a mensagem
// e implementa what(): herdar de std::exception obrigaria a refazer isso.
class ErroDeBiblioteca : public std::runtime_error {
 public:
  explicit ErroDeBiblioteca(const std::string& mensagem) : std::runtime_error(mensagem) {}
};

// Erro de CONTEÚDO: a ficha chegou, mas não descreve um item catalogável.
// A mensagem fica na base; ao lado vai só o motivo, um enum: quem trata decide
// pelo motivo, sem reanalisar texto, e copiar a exceção não aloca.
class FichaInvalida final : public ErroDeBiblioteca {
 public:
  explicit FichaInvalida(Recusa motivo);

  [[nodiscard]] Recusa motivo() const noexcept { return motivo_; }

 private:
  Recusa motivo_;
};

// Erro de ACESSO: não deu para chegar ao catálogo (arquivo ausente, sem
// permissão). Ao lado da mensagem, o caminho e o código do sistema.
class CatalogoInacessivel final : public ErroDeBiblioteca {
 public:
  CatalogoInacessivel(std::filesystem::path caminho, std::error_code codigo);

  [[nodiscard]] const std::filesystem::path& caminho() const noexcept { return caminho_; }
  [[nodiscard]] std::error_code codigo() const noexcept { return codigo_; }

 private:
  std::filesystem::path caminho_;
  std::error_code codigo_;
};

}  // namespace biblioteca
