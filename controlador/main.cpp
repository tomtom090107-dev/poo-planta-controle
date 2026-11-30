#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

#include "aplicacao/publicador_telemetria.hpp"
#include "aplicacao/validador_aquisicao.hpp"
#include "infraestrutura/leitor_arquivo.hpp"

namespace fs = std::filesystem;

namespace {

struct Opcoes {
    fs::path dados = "dados";
    bool uma_vez = false;
    bool ajuda = false;
};

Opcoes interpretar(int argc, char* argv[]) {
    Opcoes o;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--ajuda" || arg == "-h") {
            o.ajuda = true;
        } else if (arg == "--uma-vez") {
            o.uma_vez = true;
        } else if (arg == "--dados") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--dados exige um diretorio");
            }
            o.dados = argv[++i];
        } else {
            throw std::runtime_error("argumento desconhecido: " + arg);
        }
    }
    return o;
}

void imprimir_ajuda() {
    std::cout << "Uso: controlador --dados DIRETORIO [--uma-vez]\n"
              << "  --uma-vez   processa uma aquisicao e encerra\n"
              << "  --dados     diretorio dos arquivos JSON (padrao: dados)\n";
}

// Retorna 0 em sucesso, != 0 em falha. Nao altera telemetria.json em caso de falha.
int processar_uma(const fs::path& dados) {
    std::string texto;
    try {
        texto = infraestrutura::LeitorArquivo(dados / "planta.json").ler();
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 1;
    }

    aplicacao::ValidadorAquisicao validador;
    const auto resultado = validador.validar_texto(texto);
    if (!resultado.ok()) {
        std::cerr << "ERRO: aquisicao invalida: " << resultado.erro << "\n";
        return 2;
    }

    try {
        aplicacao::PublicadorTelemetria(dados / "telemetria.json")
            .publicar(*resultado.aquisicao);
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 3;
    }

    std::cout << "ciclo=" << resultado.aquisicao->ciclo()
              << " sessao=" << resultado.aquisicao->sessao() << " ok\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    Opcoes opcoes;
    try {
        opcoes = interpretar(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 64;
    }

    if (opcoes.ajuda) {
        imprimir_ajuda();
        return 0;
    }

    if (opcoes.uma_vez) {
        return processar_uma(opcoes.dados);
    }

    for (;;) {
        (void)processar_uma(opcoes.dados);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}
