#pragma once

#include <cctype>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "json.hpp"

#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

namespace aplicacao {

struct ResultadoValidacao {
    std::optional<dominio::Aquisicao> aquisicao;
    std::string erro;

    bool ok() const noexcept { return aquisicao.has_value(); }
};

class ValidadorAquisicao {
public:
    ResultadoValidacao validar_texto(const std::string& texto) const {
        nlohmann::json j;
        try {
            j = nlohmann::json::parse(texto);
        } catch (const nlohmann::json::parse_error& e) {
            return {std::nullopt, std::string("JSON invalido: ") + e.what()};
        }
        return validar(j);
    }

    ResultadoValidacao validar(const nlohmann::json& j) const {
        if (!j.is_object()) {
            return {std::nullopt, "JSON raiz nao e objeto"};
        }
        if (!j.contains("versao") || !j["versao"].is_number_integer()) {
            return {std::nullopt, "versao ausente ou nao inteira"};
        }
        if (j["versao"].get<int>() != 1) {
            return {std::nullopt, "versao diferente de 1"};
        }
        if (!j.contains("sessao") || !j["sessao"].is_string() ||
            j["sessao"].get<std::string>().empty()) {
            return {std::nullopt, "sessao ausente, nao-string ou vazia"};
        }
        if (!j.contains("ciclo") || !j["ciclo"].is_number_integer() ||
            j["ciclo"].get<int>() <= 0) {
            return {std::nullopt, "ciclo ausente, nao-inteiro ou nao positivo"};
        }
        if (!j.contains("timestamp") || !j["timestamp"].is_string() ||
            !timestamp_valido(j["timestamp"].get<std::string>())) {
            return {std::nullopt, "timestamp ausente ou em formato invalido"};
        }
        if (!j.contains("leituras") || !j["leituras"].is_array() ||
            j["leituras"].empty()) {
            return {std::nullopt, "leituras ausente, nao-array ou vazio"};
        }
        std::vector<dominio::Medicao> leituras;
        try {
            for (const auto& item : j["leituras"]) {
                leituras.push_back(medicao_de_json(item));
            }
        } catch (const std::exception& e) {
            return {std::nullopt, std::string("leitura invalida: ") + e.what()};
        }

        if (!j.contains("atuadores") || !j["atuadores"].is_object()) {
            return {std::nullopt, "atuadores ausente ou nao-objeto"};
        }
        const auto& at = j["atuadores"];
        if (at.size() != 2 || !at.contains("bomba") || !at.contains("aquecedor")) {
            return {std::nullopt, "atuadores deve conter exatamente bomba e aquecedor"};
        }
        if (!numero_finito(at["bomba"]) || !numero_finito(at["aquecedor"])) {
            return {std::nullopt, "atuadores devem ser numeros finitos"};
        }
        dominio::Atuadores atuadores(0.0, 0.0);
        try {
            atuadores = dominio::Atuadores(at["bomba"].get<double>(),
                                           at["aquecedor"].get<double>());
        } catch (const std::exception& e) {
            return {std::nullopt, std::string("atuadores invalidos: ") + e.what()};
        }

        if (!j.contains("ultimo_comando") || !j["ultimo_comando"].is_number_integer()) {
            return {std::nullopt, "ultimo_comando ausente ou nao inteiro"};
        }

        std::optional<std::string> erro_comando;
        if (j.contains("erro_comando") && !j["erro_comando"].is_null()) {
            if (!j["erro_comando"].is_string()) {
                return {std::nullopt, "erro_comando nao-string"};
            }
            erro_comando = j["erro_comando"].get<std::string>();
        }
        std::optional<std::string> motivo_seguro;
        if (j.contains("motivo_seguro") && !j["motivo_seguro"].is_null()) {
            if (!j["motivo_seguro"].is_string()) {
                return {std::nullopt, "motivo_seguro nao-string"};
            }
            motivo_seguro = j["motivo_seguro"].get<std::string>();
        }

        try {
            dominio::Aquisicao aq(
                j["versao"].get<int>(), j["sessao"].get<std::string>(),
                j["ciclo"].get<int>(), j["timestamp"].get<std::string>(),
                std::move(leituras), atuadores, j["ultimo_comando"].get<int>(),
                std::move(erro_comando), std::move(motivo_seguro));
            return {std::move(aq), ""};
        } catch (const std::exception& e) {
            return {std::nullopt, std::string("aquisicao invalida: ") + e.what()};
        }
    }

private:
    static bool numero_finito(const nlohmann::json& j) {
        if (!j.is_number()) return false;
        return std::isfinite(j.get<double>());
    }

    static bool timestamp_valido(const std::string& s) {
        if (s.size() != 20) return false;
        for (std::size_t i = 0; i < s.size(); ++i) {
            if (i == 4 || i == 7) {
                if (s[i] != '-') return false;
            } else if (i == 10) {
                if (s[i] != 'T') return false;
            } else if (i == 13 || i == 16) {
                if (s[i] != ':') return false;
            } else if (i == 19) {
                if (s[i] != 'Z') return false;
            } else if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
                return false;
            }
        }
        return true;
    }

    static std::string string_obrigatoria(const nlohmann::json& item, const char* chave) {
        if (!item.contains(chave) || !item[chave].is_string()) {
            throw std::runtime_error(std::string("campo ") + chave +
                                     " ausente ou nao-string");
        }
        return item[chave].get<std::string>();
    }

    static dominio::Medicao medicao_de_json(const nlohmann::json& item) {
        if (!item.is_object()) {
            throw std::runtime_error("leitura nao e objeto");
        }
        const std::string tag = string_obrigatoria(item, "tag");
        const std::string tipo_s = string_obrigatoria(item, "tipo");
        const std::string unidade = string_obrigatoria(item, "unidade");
        const std::string status_s = string_obrigatoria(item, "status");

        dominio::TipoMedicao tipo;
        if (tipo_s == "nivel") {
            tipo = dominio::TipoMedicao::Nivel;
        } else if (tipo_s == "temperatura") {
            tipo = dominio::TipoMedicao::Temperatura;
        } else {
            throw std::runtime_error("tipo desconhecido: " + tipo_s);
        }
        dominio::StatusMedicao status;
        if (status_s == "operando") {
            status = dominio::StatusMedicao::Operando;
        } else if (status_s == "falha") {
            status = dominio::StatusMedicao::Falha;
        } else {
            throw std::runtime_error("status desconhecido: " + status_s);
        }

        std::optional<double> valor;
        if (status == dominio::StatusMedicao::Operando) {
            if (!item.contains("valor") || !item["valor"].is_number()) {
                throw std::runtime_error("valor ausente ou nao numerico em operando");
            }
            const double v = item["valor"].get<double>();
            if (!std::isfinite(v)) {
                throw std::runtime_error("valor nao finito");
            }
            valor = v;
        } else {
            if (item.contains("valor") && !item["valor"].is_null()) {
                throw std::runtime_error("valor presente em leitura de falha");
            }
        }
        return dominio::Medicao(tag, tipo, valor, unidade, status);
    }
};

}  // namespace aplicacao
