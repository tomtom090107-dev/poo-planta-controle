#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "aplicacao/gerenciador_comando.hpp"
#include "aplicacao/politica_nivel.hpp"
#include "aplicacao/repositorio_estado.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"
#include "json.hpp"

namespace fs = std::filesystem;
using aplicacao::GerenciadorComando;
using aplicacao::PoliticaNivel;
using aplicacao::RepositorioEstado;
using dominio::Aquisicao;
using dominio::Atuadores;
using dominio::Medicao;
using dominio::StatusMedicao;
using dominio::TipoMedicao;

namespace {

int falhas = 0;

void espera(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        std::cerr << "FALHOU: " << mensagem << "\n";
        ++falhas;
    }
}

Aquisicao montar(const std::string& sessao, int ciclo, double nivel,
                 int ultimo_comando = 0) {
    std::vector<Medicao> leituras;
    leituras.push_back(Medicao("LT-01", TipoMedicao::Nivel, nivel, "%",
                               StatusMedicao::Operando));
    leituras.push_back(Medicao("TT-01", TipoMedicao::Temperatura, 25.0, "C",
                               StatusMedicao::Operando));
    return Aquisicao(1, sessao, ciclo, "2026-10-21T18:00:00Z",
                     std::move(leituras), Atuadores(0.0, 0.0), ultimo_comando,
                     std::nullopt, std::nullopt);
}

nlohmann::json ler_comando(const fs::path& caminho) {
    std::ifstream in(caminho);
    std::stringstream buf;
    buf << in.rdbuf();
    return nlohmann::json::parse(buf.str());
}

void testa_emissao_inicial() {
    auto dir = fs::temp_directory_path() / "poo_ger_ini";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    const bool emitiu = g.processar(montar("s1", 1, 50.0));
    espera(emitiu, "deveria emitir no primeiro ciclo");
    auto c = ler_comando(dir / "comando.json");
    espera(c["sessao"] == "s1", "sessao s1");
    espera(c["id"] == 1, "id inicial 1");
    espera(c["atuadores"]["bomba"] == 50.0, "bomba 50 (nivel no alvo)");
    fs::remove_all(dir);
}

void testa_mesmo_ciclo_nao_reemite() {
    auto dir = fs::temp_directory_path() / "poo_ger_rep";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    espera(g.processar(montar("s1", 1, 50.0)), "primeiro ciclo emite");
    auto c1 = ler_comando(dir / "comando.json");

    espera(!g.processar(montar("s1", 1, 50.0)), "mesmo ciclo nao reemite");
    auto c2 = ler_comando(dir / "comando.json");
    espera(c1 == c2, "arquivo de comando nao muda");
    fs::remove_all(dir);
}

void testa_ciclo_avanca_emite_novo_id() {
    auto dir = fs::temp_directory_path() / "poo_ger_avanca";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    g.processar(montar("s1", 1, 50.0));
    auto c1 = ler_comando(dir / "comando.json");
    espera(g.processar(montar("s1", 2, 50.0)), "ciclo 2 emite");
    auto c2 = ler_comando(dir / "comando.json");
    espera(c2["id"].get<int>() == c1["id"].get<int>() + 1, "id incrementa");
    fs::remove_all(dir);
}

void testa_reinicio_de_sessao_reinicia_id() {
    auto dir = fs::temp_directory_path() / "poo_ger_reinicio";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    g.processar(montar("s1", 1, 50.0));
    g.processar(montar("s1", 2, 50.0));
    g.processar(montar("s1", 3, 50.0));
    auto c_old = ler_comando(dir / "comando.json");
    espera(c_old["id"].get<int>() == 3, "id 3 na sessao antiga");

    // nova sessao, ciclo 1; estado anterior nao deve "vazar"
    espera(g.processar(montar("s2", 1, 50.0)), "nova sessao emite");
    auto c_new = ler_comando(dir / "comando.json");
    espera(c_new["sessao"] == "s2", "sessao nova");
    espera(c_new["id"].get<int>() == 1, "id reiniciado para 1 na nova sessao");
    fs::remove_all(dir);
}

void testa_id_cobre_ultimo_comando() {
    // Planta ja tem ultimo_comando=5; proximo id deve ser > 5.
    auto dir = fs::temp_directory_path() / "poo_ger_ult";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    espera(g.processar(montar("s1", 1, 50.0, 5)), "primeiro emite");
    auto c = ler_comando(dir / "comando.json");
    espera(c["id"].get<int>() == 6, "id deve cobrir ultimo_comando + 1");
    fs::remove_all(dir);
}

void testa_ciclo_fora_de_ordem_ignora() {
    auto dir = fs::temp_directory_path() / "poo_ger_ordem";
    fs::remove_all(dir);
    PoliticaNivel p;
    RepositorioEstado repo(dir / "estado.json");
    GerenciadorComando g(p, repo, dir / "comando.json");

    g.processar(montar("s1", 5, 50.0));
    auto antes = ler_comando(dir / "comando.json");
    espera(!g.processar(montar("s1", 4, 50.0)), "ciclo 4 nao emite");
    auto depois = ler_comando(dir / "comando.json");
    espera(antes == depois, "arquivo nao muda com ciclo fora de ordem");
    fs::remove_all(dir);
}

void testa_persistencia_entre_instancias() {
    auto dir = fs::temp_directory_path() / "poo_ger_persist";
    fs::remove_all(dir);
    PoliticaNivel p;

    {
        RepositorioEstado repo(dir / "estado.json");
        GerenciadorComando g(p, repo, dir / "comando.json");
        g.processar(montar("s1", 1, 50.0));
    }
    // nova instancia, mesmo diretorio -> mesmo ciclo nao reemite
    {
        RepositorioEstado repo(dir / "estado.json");
        GerenciadorComando g(p, repo, dir / "comando.json");
        espera(!g.processar(montar("s1", 1, 50.0)),
               "mesmo ciclo apos reinicio do controlador nao reemite");
        espera(g.processar(montar("s1", 2, 50.0)), "ciclo novo emite apos reinicio");
    }
    fs::remove_all(dir);
}

}  // namespace

int main() {
    testa_emissao_inicial();
    testa_mesmo_ciclo_nao_reemite();
    testa_ciclo_avanca_emite_novo_id();
    testa_reinicio_de_sessao_reinicia_id();
    testa_id_cobre_ultimo_comando();
    testa_ciclo_fora_de_ordem_ignora();
    testa_persistencia_entre_instancias();
    if (falhas == 0) {
        std::cout << "OK: GerenciadorComando, repeticao, sessao e persistencia\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
