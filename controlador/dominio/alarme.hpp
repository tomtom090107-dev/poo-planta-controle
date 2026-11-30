#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace dominio {

class Alarme {
public:
    Alarme(std::string codigo, std::string mensagem, std::string severidade)
        : codigo_(std::move(codigo)),
          mensagem_(std::move(mensagem)),
          severidade_(std::move(severidade)) {
        if (codigo_.empty()) {
            throw std::invalid_argument("Alarme: codigo vazio");
        }
        if (mensagem_.empty()) {
            throw std::invalid_argument("Alarme: mensagem vazia");
        }
        if (severidade_ != "aviso" && severidade_ != "critico") {
            throw std::invalid_argument("Alarme: severidade deve ser aviso ou critico");
        }
    }

    const std::string& codigo() const noexcept { return codigo_; }
    const std::string& mensagem() const noexcept { return mensagem_; }
    const std::string& severidade() const noexcept { return severidade_; }

    bool operator==(const Alarme& outro) const noexcept {
        return codigo_ == outro.codigo_ && mensagem_ == outro.mensagem_ &&
               severidade_ == outro.severidade_;
    }

private:
    std::string codigo_;
    std::string mensagem_;
    std::string severidade_;
};

}  // namespace dominio
