#pragma once

#include <filesystem>
#include <string>

#include "json.hpp"

#include "dominio/aquisicao.hpp"
#include "infraestrutura/escritor_arquivo.hpp"

namespace aplicacao {

class PublicadorTelemetria {
public:
    explicit PublicadorTelemetria(std::filesystem::path caminho)
        : escritor_(std::move(caminho)) {}

    // Grava telemetria.json preservando os campos da aquisicao e
    // acrescentando a lista de alarmes (vazia nesta etapa).
    void publicar(const dominio::Aquisicao& aq) const {
        nlohmann::json j;
        j["versao"] = aq.versao();
        j["sessao"] = aq.sessao();
        j["ciclo"] = aq.ciclo();
        j["timestamp"] = aq.timestamp();

        j["leituras"] = nlohmann::json::array();
        for (const auto& m : aq.leituras()) {
            nlohmann::json item;
            item["tag"] = m.tag();
            item["tipo"] = (m.tipo() == dominio::TipoMedicao::Nivel)
                                ? "nivel" : "temperatura";
            if (m.valor().has_value()) {
                item["valor"] = *m.valor();
            } else {
                item["valor"] = nullptr;
            }
            item["unidade"] = m.unidade();
            item["status"] = m.operando() ? "operando" : "falha";
            j["leituras"].push_back(std::move(item));
        }

        j["atuadores"] = {
            {"bomba", aq.atuadores().bomba()},
            {"aquecedor", aq.atuadores().aquecedor()},
        };
        j["ultimo_comando"] = aq.ultimo_comando();
        if (aq.erro_comando().has_value()) {
            j["erro_comando"] = *aq.erro_comando();
        } else {
            j["erro_comando"] = nullptr;
        }
        if (aq.motivo_seguro().has_value()) {
            j["motivo_seguro"] = *aq.motivo_seguro();
        } else {
            j["motivo_seguro"] = nullptr;
        }
        j["alarmes"] = nlohmann::json::array();

        escritor_.escrever(j.dump(2) + "\n");
    }

    const std::filesystem::path& caminho() const noexcept { return escritor_.caminho(); }

private:
    infraestrutura::EscritorArquivo escritor_;
};

}  // namespace aplicacao
