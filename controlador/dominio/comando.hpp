#pragma once

#include <stdexcept>
#include <string>
#include <utility>

#include "dominio/atuadores.hpp"

namespace dominio {

class Comando {
public:
    Comando(int versao, std::string sessao, int id, Atuadores atuadores)
        : versao_(versao), sessao_(std::move(sessao)), id_(id),
          atuadores_(atuadores) {
        if (versao_ != 1) {
            throw std::invalid_argument("Comando: versao deve ser 1");
        }
        if (sessao_.empty()) {
            throw std::invalid_argument("Comando: sessao vazia");
        }
        if (id_ <= 0) {
            throw std::invalid_argument("Comando: id deve ser positivo");
        }
    }

    int versao() const noexcept { return versao_; }
    const std::string& sessao() const noexcept { return sessao_; }
    int id() const noexcept { return id_; }
    const Atuadores& atuadores() const noexcept { return atuadores_; }

private:
    int versao_;
    std::string sessao_;
    int id_;
    Atuadores atuadores_;
};

}  // namespace dominio
