#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "aplicacao/publicador_telemetria.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"
#include "json.hpp"

namespace fs = std::filesystem;
using aplicacao::PublicadorTelemetria;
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

std::vector<Medicao> leituras() {
    return {
        Medicao("LT-01", TipoMedicao::Nivel, 48.5, "%", StatusMedicao::Operando),
        Medicao("TT-01", TipoMedicao::Temperatura, std::nullopt, "C", StatusMedicao::Falha),
    };
}

void testa_publicacao() {
    auto dir = fs::temp_directory_path() / "poo_teste_pub";
    fs::remove_all(dir);
    auto arquivo = dir / "telemetria.json";

    Aquisicao aq(1, "s", 7, "2026-10-21T18:00:00Z", leituras(), Atuadores(10.0, 20.0),
                3, std::string("erro-x"), std::string("comando_invalido"));
    PublicadorTelemetria pub(arquivo);
    pub.publicar(aq);

    std::ifstream in(arquivo);
    std::stringstream buf;
    buf << in.rdbuf();
    auto j = nlohmann::json::parse(buf.str());

    espera(j["versao"] == 1, "versao 1");
    espera(j["sessao"] == "s", "sessao s");
    espera(j["ciclo"] == 7, "ciclo 7");
    espera(j["timestamp"] == "2026-10-21T18:00:00Z", "timestamp preservado");
    espera(j["leituras"].size() == 2, "duas leituras");
    espera(j["leituras"][0]["tag"] == "LT-01", "tag LT-01");
    espera(j["leituras"][0]["valor"] == 48.5, "valor nivel");
    espera(j["leituras"][1]["status"] == "falha", "status falha");
    espera(j["leituras"][1]["valor"].is_null(), "valor nulo em falha");
    espera(j["atuadores"]["bomba"] == 10.0, "bomba");
    espera(j["atuadores"]["aquecedor"] == 20.0, "aquecedor");
    espera(j["ultimo_comando"] == 3, "ultimo_comando 3");
    espera(j["erro_comando"] == "erro-x", "erro_comando");
    espera(j["motivo_seguro"] == "comando_invalido", "motivo_seguro");
    espera(j["alarmes"].is_array() && j["alarmes"].empty(), "alarmes vazio");

    fs::remove_all(dir);
}

void testa_nulos_quando_ausente() {
    auto dir = fs::temp_directory_path() / "poo_teste_pub2";
    fs::remove_all(dir);
    auto arquivo = dir / "telemetria.json";

    Aquisicao aq(1, "s", 1, "2026-10-21T18:00:00Z",
                 {Medicao("LT-01", TipoMedicao::Nivel, 50.0, "%",
                          StatusMedicao::Operando)},
                 Atuadores(0.0, 0.0), 0, std::nullopt, std::nullopt);
    PublicadorTelemetria pub(arquivo);
    pub.publicar(aq);

    std::ifstream in(arquivo);
    std::stringstream buf;
    buf << in.rdbuf();
    auto j = nlohmann::json::parse(buf.str());
    espera(j["erro_comando"].is_null(), "erro_comando nulo");
    espera(j["motivo_seguro"].is_null(), "motivo_seguro nulo");

    fs::remove_all(dir);
}

}  // namespace

int main() {
    testa_publicacao();
    testa_nulos_quando_ausente();
    if (falhas == 0) {
        std::cout << "OK: PublicadorTelemetria, campos e nulos\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
