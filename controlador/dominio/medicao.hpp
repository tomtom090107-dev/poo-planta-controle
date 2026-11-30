#pragma once

#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace dominio {

enum class TipoMedicao { Nivel, Temperatura };
enum class StatusMedicao { Operando, Falha };

class Medicao {
public:
    Medicao(std::string tag, TipoMedicao tipo, std::optional<double> valor,
            std::string unidade, StatusMedicao status)
        : tag_(std::move(tag)), tipo_(tipo), valor_(valor),
          unidade_(std::move(unidade)), status_(status) {
        if (tag_.empty()) {
            throw std::invalid_argument("Medicao: tag vazia");
        }
        const char* unidade_esperada = (tipo_ == TipoMedicao::Nivel) ? "%" : "C";
        if (unidade_ != unidade_esperada) {
            throw std::invalid_argument("Medicao: unidade incompativel com tipo");
        }
        if (status_ == StatusMedicao::Operando) {
            if (!valor_.has_value()) {
                throw std::invalid_argument("Medicao: operando exige valor");
            }
            if (!std::isfinite(*valor_)) {
                throw std::invalid_argument("Medicao: valor nao finito");
            }
            if (*valor_ < 0.0 || *valor_ > 100.0) {
                throw std::invalid_argument("Medicao: valor fora de [0,100]");
            }
        } else {
            if (valor_.has_value()) {
                throw std::invalid_argument("Medicao: falha exige valor ausente");
            }
        }
    }

    const std::string& tag() const noexcept { return tag_; }
    TipoMedicao tipo() const noexcept { return tipo_; }
    const std::optional<double>& valor() const noexcept { return valor_; }
    const std::string& unidade() const noexcept { return unidade_; }
    StatusMedicao status() const noexcept { return status_; }
    bool operando() const noexcept { return status_ == StatusMedicao::Operando; }

private:
    std::string tag_;
    TipoMedicao tipo_;
    std::optional<double> valor_;
    std::string unidade_;
    StatusMedicao status_;
};

}  // namespace dominio
