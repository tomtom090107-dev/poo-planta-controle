#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "json.hpp"

#include "dominio/estado_controlador.hpp"
#include "infraestrutura/escritor_arquivo.hpp"
#include "infraestrutura/leitor_arquivo.hpp"

namespace aplicacao {

// Repository: isola a persistencia do estado do controlador entre execucoes.
// Arquivo ausente ou invalido devolve nullopt (estado inicial); o chamador
// decide como reinicializar. Escrita sempre atomica.
class RepositorioEstado {
public:
    explicit RepositorioEstado(std::filesystem::path caminho)
        : caminho_(std::move(caminho)) {}

    std::optional<dominio::EstadoControlador> carregar() const {
        std::string texto;
        try {
            texto = infraestrutura::LeitorArquivo(caminho_).ler();
        } catch (const std::exception&) {
            return std::nullopt;
        }
        try {
            const auto j = nlohmann::json::parse(texto);
            if (!j.is_object()) return std::nullopt;
            if (!j.contains("versao") || !j["versao"].is_number_integer() ||
                j["versao"].get<int>() != 1) {
                return std::nullopt;
            }
            if (!j.contains("sessao") || !j["sessao"].is_string()) return std::nullopt;
            if (!j.contains("ultimo_ciclo") || !j["ultimo_ciclo"].is_number_integer()) {
                return std::nullopt;
            }
            if (!j.contains("proximo_id") || !j["proximo_id"].is_number_integer()) {
                return std::nullopt;
            }
            return dominio::EstadoControlador(j["sessao"].get<std::string>(),
                                              j["ultimo_ciclo"].get<int>(),
                                              j["proximo_id"].get<int>());
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }

    void salvar(const dominio::EstadoControlador& estado) const {
        nlohmann::json j;
        j["versao"] = 1;
        j["sessao"] = estado.sessao();
        j["ultimo_ciclo"] = estado.ultimo_ciclo();
        j["proximo_id"] = estado.proximo_id();
        infraestrutura::EscritorArquivo(caminho_).escrever(j.dump(2) + "\n");
    }

    const std::filesystem::path& caminho() const noexcept { return caminho_; }

private:
    std::filesystem::path caminho_;
};

}  // namespace aplicacao
