#include <chrono>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include "aplicacao/avaliador_alarmes.hpp"
#include "aplicacao/gerenciador_comando.hpp"
#include "aplicacao/politica.hpp"
#include "aplicacao/politica_conservadora.hpp"
#include "aplicacao/politica_nivel.hpp"
#include "aplicacao/publicador_telemetria.hpp"
#include "aplicacao/repositorio_estado.hpp"
#include "aplicacao/validador_aquisicao.hpp"
#include "infraestrutura/leitor_arquivo.hpp"

namespace fs = std::filesystem;

namespace {

struct Opcoes {
    fs::path dados = "dados";
    bool uma_vez = false;
    bool ajuda = false;
    std::string politica = "nivel";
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
            if (i + 1 >= argc) throw std::runtime_error("--dados exige um diretorio");
            o.dados = argv[++i];
        } else if (arg == "--politica") {
            if (i + 1 >= argc) throw std::runtime_error("--politica exige um nome");
            o.politica = argv[++i];
            if (o.politica != "nivel" && o.politica != "conservadora") {
                throw std::runtime_error("--politica deve ser 'nivel' ou 'conservadora'");
            }
        } else {
            throw std::runtime_error("argumento desconhecido: " + arg);
        }
    }
    return o;
}

void imprimir_ajuda() {
    std::cout << "Uso: controlador --dados DIRETORIO [--uma-vez] [--politica nivel|conservadora]\n"
              << "  --uma-vez   processa uma aquisicao e encerra\n"
              << "  --dados     diretorio dos arquivos JSON (padrao: dados)\n"
              << "  --politica  estrategia de controle (padrao: nivel)\n";
}

std::unique_ptr<aplicacao::Politica> criar_politica(const std::string& nome) {
    if (nome == "conservadora") return std::make_unique<aplicacao::PoliticaConservadora>();
    return std::make_unique<aplicacao::PoliticaNivel>();
}

// Retorna 0 em sucesso, != 0 em falha. Nao altera telemetria.json em caso de falha.
int processar_uma(const fs::path& dados, aplicacao::Politica& politica) {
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

    const auto& aq = *resultado.aquisicao;

    try {
        aplicacao::AvaliadorAlarmes avaliador;
        const auto alarmes = avaliador.avaliar(aq);
        aplicacao::PublicadorTelemetria(dados / "telemetria.json").publicar(aq, alarmes);
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 3;
    }

    try {
        aplicacao::RepositorioEstado repo(dados / "controlador_estado.json");
        aplicacao::GerenciadorComando gerenciador(politica, repo,
                                                  dados / "comando_planta.json");
        const bool emitiu = gerenciador.processar(aq);
        std::cout << "ciclo=" << aq.ciclo()
                  << " sessao=" << aq.sessao()
                  << (emitiu ? " comando_emitido" : " sem_novo_comando")
                  << " politica=" << politica.nome() << "\n";
    } catch (const std::exception& e) {
        std::cerr << "ERRO: " << e.what() << "\n";
        return 4;
    }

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

    auto politica = criar_politica(opcoes.politica);

    if (opcoes.uma_vez) {
        return processar_uma(opcoes.dados, *politica);
    }

    for (;;) {
        (void)processar_uma(opcoes.dados, *politica);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}
