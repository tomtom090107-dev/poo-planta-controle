#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace infraestrutura {

class EscritorArquivo {
public:
    explicit EscritorArquivo(std::filesystem::path caminho)
        : caminho_(std::move(caminho)) {}

    // Grava em arquivo temporario no mesmo diretorio e substitui o destino
    // por rename, garantindo publicacao atomica do documento completo.
    void escrever(const std::string& conteudo) const {
        std::error_code ec;
        std::filesystem::create_directories(caminho_.parent_path(), ec);
        if (ec) {
            throw std::runtime_error("EscritorArquivo: falha ao criar diretorio " +
                                     caminho_.parent_path().string() + ": " + ec.message());
        }

        auto temporario = caminho_;
        temporario += ".tmp";
        {
            std::ofstream saida(temporario, std::ios::binary | std::ios::trunc);
            if (!saida) {
                throw std::runtime_error("EscritorArquivo: nao foi possivel abrir " +
                                         temporario.string());
            }
            saida.write(conteudo.data(),
                        static_cast<std::streamsize>(conteudo.size()));
            saida.flush();
            if (!saida) {
                std::filesystem::remove(temporario, ec);
                throw std::runtime_error("EscritorArquivo: falha ao gravar " +
                                         temporario.string());
            }
        }

        std::filesystem::rename(temporario, caminho_, ec);
        if (ec) {
            std::filesystem::remove(temporario, ec);
            throw std::runtime_error("EscritorArquivo: falha ao substituir " +
                                     caminho_.string() + ": " + ec.message());
        }
    }

    const std::filesystem::path& caminho() const noexcept { return caminho_; }

private:
    std::filesystem::path caminho_;
};

}  // namespace infraestrutura
