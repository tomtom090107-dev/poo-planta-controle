#pragma once

#include <stdexcept>
#include <string>
#include <utility>

namespace dominio {

class EstadoControlador {
public:
    EstadoControlador(std::string sessao, int ultimo_ciclo, int proximo_id)
        : sessao_(std::move(sessao)),
          ultimo_ciclo_(ultimo_ciclo),
          proximo_id_(proximo_id) {
        if (sessao_.empty()) {
            throw std::invalid_argument("EstadoControlador: sessao vazia");
        }
        if (ultimo_ciclo_ < 0) {
            throw std::invalid_argument("EstadoControlador: ultimo_ciclo negativo");
        }
        if (proximo_id_ <= 0) {
            throw std::invalid_argument("EstadoControlador: proximo_id deve ser positivo");
        }
    }

    const std::string& sessao() const noexcept { return sessao_; }
    int ultimo_ciclo() const noexcept { return ultimo_ciclo_; }
    int proximo_id() const noexcept { return proximo_id_; }

private:
    std::string sessao_;
    int ultimo_ciclo_;
    int proximo_id_;
};

}  // namespace dominio
