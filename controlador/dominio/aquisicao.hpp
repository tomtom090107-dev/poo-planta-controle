#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

namespace dominio {

class Aquisicao {
public:
    Aquisicao(int versao, std::string sessao, int ciclo, std::string timestamp,
              std::vector<Medicao> leituras, Atuadores atuadores,
              int ultimo_comando, std::optional<std::string> erro_comando,
              std::optional<std::string> motivo_seguro)
        : versao_(versao), sessao_(std::move(sessao)), ciclo_(ciclo),
          timestamp_(std::move(timestamp)), leituras_(std::move(leituras)),
          atuadores_(atuadores), ultimo_comando_(ultimo_comando),
          erro_comando_(std::move(erro_comando)),
          motivo_seguro_(std::move(motivo_seguro)) {
        if (versao_ != 1) {
            throw std::invalid_argument("Aquisicao: versao deve ser 1");
        }
        if (sessao_.empty()) {
            throw std::invalid_argument("Aquisicao: sessao vazia");
        }
        if (ciclo_ <= 0) {
            throw std::invalid_argument("Aquisicao: ciclo deve ser positivo");
        }
        if (timestamp_.empty()) {
            throw std::invalid_argument("Aquisicao: timestamp vazio");
        }
        if (leituras_.empty()) {
            throw std::invalid_argument("Aquisicao: sem leituras");
        }
        if (ultimo_comando_ < 0) {
            throw std::invalid_argument("Aquisicao: ultimo_comando negativo");
        }
    }

    int versao() const noexcept { return versao_; }
    const std::string& sessao() const noexcept { return sessao_; }
    int ciclo() const noexcept { return ciclo_; }
    const std::string& timestamp() const noexcept { return timestamp_; }
    const std::vector<Medicao>& leituras() const noexcept { return leituras_; }
    const Atuadores& atuadores() const noexcept { return atuadores_; }
    int ultimo_comando() const noexcept { return ultimo_comando_; }
    const std::optional<std::string>& erro_comando() const noexcept { return erro_comando_; }
    const std::optional<std::string>& motivo_seguro() const noexcept { return motivo_seguro_; }

private:
    int versao_;
    std::string sessao_;
    int ciclo_;
    std::string timestamp_;
    std::vector<Medicao> leituras_;
    Atuadores atuadores_;
    int ultimo_comando_;
    std::optional<std::string> erro_comando_;
    std::optional<std::string> motivo_seguro_;
};

}  // namespace dominio
