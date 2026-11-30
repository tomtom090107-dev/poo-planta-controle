#pragma once

#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <utility>

#include "json.hpp"

#include "aplicacao/politica.hpp"
#include "aplicacao/repositorio_estado.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/comando.hpp"
#include "dominio/estado_controlador.hpp"
#include "infraestrutura/escritor_arquivo.hpp"

namespace aplicacao {

// Orquestra Strategy (Politica) + Command (Comando) + Repository (RepositorioEstado).
// Regras:
//   - no maximo um comando por aquisicao;
//   - mesmo sessao/ciclo nao renova comando;
//   - nova sessao ou estado ausente reiniciam a numeracao de id;
//   - id sempre > ultimo_comando da aquisicao (planta rejeita <=).
class GerenciadorComando {
public:
    GerenciadorComando(const Politica& politica, RepositorioEstado& repo,
                       std::filesystem::path caminho_comando)
        : politica_(politica),
          repo_(repo),
          caminho_comando_(std::move(caminho_comando)) {}

    // Retorna true se emitiu novo comando; false se pulou por repeticao/ordem.
    bool processar(const dominio::Aquisicao& aq) {
        const auto estado = repo_.carregar();

        const bool mesma_sessao = estado.has_value() && estado->sessao() == aq.sessao();
        if (mesma_sessao) {
            if (aq.ciclo() == estado->ultimo_ciclo()) {
                return false;  // ciclo ja processado; nao renova
            }
            if (aq.ciclo() < estado->ultimo_ciclo()) {
                return false;  // ciclo fora de ordem; ignora
            }
        }

        const auto atuadores = politica_.decidir(aq);
        const int base_id = mesma_sessao ? estado->proximo_id() : 1;
        const int id = std::max(base_id, aq.ultimo_comando() + 1);

        const dominio::Comando comando(1, aq.sessao(), id, atuadores);
        publicar_comando(comando);
        repo_.salvar(dominio::EstadoControlador(aq.sessao(), aq.ciclo(), id + 1));
        return true;
    }

    const std::filesystem::path& caminho_comando() const noexcept {
        return caminho_comando_;
    }

private:
    void publicar_comando(const dominio::Comando& c) const {
        nlohmann::json j;
        j["versao"] = c.versao();
        j["sessao"] = c.sessao();
        j["id"] = c.id();
        j["atuadores"] = {
            {"bomba", c.atuadores().bomba()},
            {"aquecedor", c.atuadores().aquecedor()},
        };
        infraestrutura::EscritorArquivo(caminho_comando_).escrever(j.dump(2) + "\n");
    }

    const Politica& politica_;
    RepositorioEstado& repo_;
    std::filesystem::path caminho_comando_;
};

}  // namespace aplicacao
