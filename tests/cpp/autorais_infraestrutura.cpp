#include <filesystem>
#include <iostream>
#include <string>

#include "infraestrutura/escritor_arquivo.hpp"
#include "infraestrutura/leitor_arquivo.hpp"

namespace fs = std::filesystem;
using infraestrutura::EscritorArquivo;
using infraestrutura::LeitorArquivo;

namespace {

int falhas = 0;

void espera(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        std::cerr << "FALHOU: " << mensagem << "\n";
        ++falhas;
    }
}

template <typename Fn>
void espera_excecao(Fn fn, const std::string& mensagem) {
    try {
        fn();
        std::cerr << "FALHOU (sem excecao): " << mensagem << "\n";
        ++falhas;
    } catch (const std::runtime_error&) {
        // esperado
    }
}

void testa_roundtrip() {
    auto dir = fs::temp_directory_path() / "poo_teste_infra";
    fs::remove_all(dir);
    auto arquivo = dir / "dados.json";
    EscritorArquivo escritor(arquivo);
    escritor.escrever("{\"a\":1}\n");
    espera(fs::exists(arquivo), "arquivo criado");
    LeitorArquivo leitor(arquivo);
    espera(leitor.ler() == "{\"a\":1}\n", "conteudo preservado");
    espera(!fs::exists(dir / "dados.json.tmp"), "temporario removido apos rename");
    fs::remove_all(dir);
}

void testa_substituicao() {
    auto dir = fs::temp_directory_path() / "poo_teste_infra2";
    fs::remove_all(dir);
    auto arquivo = dir / "sub.json";
    EscritorArquivo escritor(arquivo);
    escritor.escrever("v1");
    escritor.escrever("v2");
    LeitorArquivo leitor(arquivo);
    espera(leitor.ler() == "v2", "conteudo substituido");
    fs::remove_all(dir);
}

void testa_leitura_ausente() {
    auto arquivo = fs::temp_directory_path() / "poo_teste_inexistente_xyz.json";
    fs::remove(arquivo);
    espera_excecao([&] { LeitorArquivo(arquivo).ler(); }, "leitura ausente");
}

}  // namespace

int main() {
    testa_roundtrip();
    testa_substituicao();
    testa_leitura_ausente();
    if (falhas == 0) {
        std::cout << "OK: leitura, escrita atomica e substituicao\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
