#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

#include "aplicacao/repositorio_estado.hpp"
#include "dominio/estado_controlador.hpp"

namespace fs = std::filesystem;
using aplicacao::RepositorioEstado;
using dominio::EstadoControlador;

namespace {

int falhas = 0;

void espera(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        std::cerr << "FALHOU: " << mensagem << "\n";
        ++falhas;
    }
}

void testa_caso_comum() {
    auto dir = fs::temp_directory_path() / "poo_teste_repo_estado";
    fs::remove_all(dir);
    auto arquivo = dir / "controlador_estado.json";
    RepositorioEstado repo(arquivo);

    repo.salvar(EstadoControlador("s1", 7, 3));

    auto carregado = repo.carregar();
    espera(carregado.has_value(), "estado deveria carregar");
    espera(carregado->sessao() == "s1", "sessao preservada");
    espera(carregado->ultimo_ciclo() == 7, "ultimo_ciclo 7");
    espera(carregado->proximo_id() == 3, "proximo_id 3");

    fs::remove_all(dir);
}

void testa_arquivo_ausente() {
    auto dir = fs::temp_directory_path() / "poo_teste_repo_estado_ausente";
    fs::remove_all(dir);
    RepositorioEstado repo(dir / "controlador_estado.json");
    auto carregado = repo.carregar();
    espera(!carregado.has_value(), "arquivo ausente -> nullopt");
}

void testa_arquivo_invalido() {
    auto dir = fs::temp_directory_path() / "poo_teste_repo_estado_invalido";
    fs::remove_all(dir);
    fs::create_directories(dir);
    auto arquivo = dir / "controlador_estado.json";
    {
        std::ofstream out(arquivo);
        out << "{ nao e json";
    }
    RepositorioEstado repo(arquivo);
    espera(!repo.carregar().has_value(), "json invalido -> nullopt");

    {
        std::ofstream out(arquivo);
        out << R"({"versao":2,"sessao":"s","ultimo_ciclo":0,"proximo_id":1})";
    }
    espera(!repo.carregar().has_value(), "versao errada -> nullopt");

    fs::remove_all(dir);
}

void testa_substituicao() {
    auto dir = fs::temp_directory_path() / "poo_teste_repo_estado_sub";
    fs::remove_all(dir);
    auto arquivo = dir / "controlador_estado.json";
    RepositorioEstado repo(arquivo);
    repo.salvar(EstadoControlador("s1", 3, 2));
    repo.salvar(EstadoControlador("s2", 10, 5));
    auto carregado = repo.carregar();
    espera(carregado->sessao() == "s2", "sessao substituida");
    espera(carregado->ultimo_ciclo() == 10, "ultimo_ciclo substituido");
    espera(carregado->proximo_id() == 5, "proximo_id substituido");
    fs::remove_all(dir);
}

}  // namespace

int main() {
    testa_caso_comum();
    testa_arquivo_ausente();
    testa_arquivo_invalido();
    testa_substituicao();
    if (falhas == 0) {
        std::cout << "OK: RepositorioEstado, round-trip e recuperacao\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
