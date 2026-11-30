#pragma once

#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace infraestrutura {

class LeitorArquivo {
public:
    explicit LeitorArquivo(std::filesystem::path caminho)
        : caminho_(std::move(caminho)) {}

    // Lanca std::runtime_error se o arquivo nao puder ser lido.
    std::string ler() const {
        std::ifstream arquivo(caminho_, std::ios::binary);
        if (!arquivo) {
            throw std::runtime_error("LeitorArquivo: nao foi possivel abrir " +
                                     caminho_.string());
        }
        std::ostringstream buffer;
        buffer << arquivo.rdbuf();
        if (arquivo.bad()) {
            throw std::runtime_error("LeitorArquivo: falha de leitura em " +
                                     caminho_.string());
        }
        return buffer.str();
    }

    const std::filesystem::path& caminho() const noexcept { return caminho_; }

private:
    std::filesystem::path caminho_;
};

}  // namespace infraestrutura
