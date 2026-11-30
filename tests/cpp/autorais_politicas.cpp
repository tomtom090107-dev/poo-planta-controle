#include <cmath>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "aplicacao/politica.hpp"
#include "aplicacao/politica_conservadora.hpp"
#include "aplicacao/politica_nivel.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

using aplicacao::PoliticaConservadora;
using aplicacao::PoliticaNivel;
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

void espera_prox(double obtido, double esperado, const std::string& mensagem) {
    if (std::fabs(obtido - esperado) > 1e-9) {
        std::cerr << "FALHOU: " << mensagem << " (obtido=" << obtido
                  << " esperado=" << esperado << ")\n";
        ++falhas;
    }
}

Aquisicao montar(double nivel, double temperatura) {
    std::vector<Medicao> leituras;
    leituras.push_back(Medicao("LT-01", TipoMedicao::Nivel, nivel, "%",
                               StatusMedicao::Operando));
    leituras.push_back(Medicao("TT-01", TipoMedicao::Temperatura, temperatura, "C",
                               StatusMedicao::Operando));
    return Aquisicao(1, "s", 1, "2026-10-21T18:00:00Z", std::move(leituras),
                     Atuadores(0.0, 0.0), 0, std::nullopt, std::nullopt);
}

void testa_nivel_no_alvo() {
    PoliticaNivel p;
    const auto a = p.decidir(montar(50.0, 25.0));
    espera_prox(a.bomba(), 50.0, "nivel 50 -> bomba 50");
    espera_prox(a.aquecedor(), 0.0, "nivel -> aquecedor 0");
    espera(p.nome() == "nivel", "nome nivel");
}

void testa_nivel_baixo_satura_em_100() {
    PoliticaNivel p;
    const auto a = p.decidir(montar(30.0, 25.0));
    espera_prox(a.bomba(), 100.0, "nivel 30 -> bomba satura em 100");
}

void testa_nivel_alto_satura_em_0() {
    PoliticaNivel p;
    const auto a = p.decidir(montar(70.0, 25.0));
    espera_prox(a.bomba(), 0.0, "nivel 70 -> bomba satura em 0");
}

void testa_nivel_desvio_pequeno() {
    PoliticaNivel p;
    espera_prox(p.decidir(montar(49.0, 25.0)).bomba(), 54.0, "nivel 49 -> 54");
    espera_prox(p.decidir(montar(51.0, 25.0)).bomba(), 46.0, "nivel 51 -> 46");
}

void testa_conservadora_no_alvo() {
    PoliticaConservadora p;
    const auto a = p.decidir(montar(50.0, 30.0));
    espera_prox(a.bomba(), 30.0, "conservadora -> bomba fixa 30");
    espera_prox(a.aquecedor(), 50.0, "temp 30 -> aquecedor 50");
    espera(p.nome() == "conservadora", "nome conservadora");
}

void testa_conservadora_temp_baixa_satura() {
    PoliticaConservadora p;
    const auto a = p.decidir(montar(50.0, 20.0));
    espera_prox(a.aquecedor(), 100.0, "temp 20 -> aquecedor 100");
    espera_prox(a.bomba(), 30.0, "bomba fixa mantida");
}

void testa_conservadora_temp_alta_satura() {
    PoliticaConservadora p;
    const auto a = p.decidir(montar(50.0, 40.0));
    espera_prox(a.aquecedor(), 0.0, "temp 40 -> aquecedor 0");
}

void testa_decisoes_diferentes_mesma_entrada() {
    const auto aq = montar(30.0, 20.0);
    PoliticaNivel pn;
    PoliticaConservadora pc;
    const auto an = pn.decidir(aq);
    const auto ac = pc.decidir(aq);
    espera(an != ac, "politicas devem decidir diferente para a mesma aquisicao");
    espera_prox(an.bomba(), 100.0, "nivel: bomba alta");
    espera_prox(an.aquecedor(), 0.0, "nivel: sem aquecimento");
    espera_prox(ac.bomba(), 30.0, "conservadora: bomba fixa");
    espera_prox(ac.aquecedor(), 100.0, "conservadora: aquecimento maximo");
}

void testa_determinismo() {
    const auto aq = montar(42.0, 27.0);
    PoliticaNivel p;
    const auto a1 = p.decidir(aq);
    const auto a2 = p.decidir(aq);
    espera(a1 == a2, "mesma entrada -> mesma decisao");
}

void testa_leitura_falha_ignora() {
    std::vector<Medicao> leituras;
    leituras.push_back(Medicao("LT-01", TipoMedicao::Nivel, std::nullopt, "%",
                               StatusMedicao::Falha));
    leituras.push_back(Medicao("TT-01", TipoMedicao::Temperatura, 25.0, "C",
                               StatusMedicao::Operando));
    Aquisicao aq(1, "s", 1, "2026-10-21T18:00:00Z", std::move(leituras),
                 Atuadores(0.0, 0.0), 0, std::nullopt, std::nullopt);
    PoliticaNivel pn;
    const auto an = pn.decidir(aq);
    espera_prox(an.bomba(), 0.0, "nivel em falha -> bomba 0");
    PoliticaConservadora pc;
    const auto ac = pc.decidir(aq);
    espera_prox(ac.aquecedor(), 100.0, "conservadora usa temp 25 -> aq satura em 100");
}

}  // namespace

int main() {
    testa_nivel_no_alvo();
    testa_nivel_baixo_satura_em_100();
    testa_nivel_alto_satura_em_0();
    testa_nivel_desvio_pequeno();
    testa_conservadora_no_alvo();
    testa_conservadora_temp_baixa_satura();
    testa_conservadora_temp_alta_satura();
    testa_decisoes_diferentes_mesma_entrada();
    testa_determinismo();
    testa_leitura_falha_ignora();
    if (falhas == 0) {
        std::cout << "OK: Politicas nivel e conservadora, diferentes e deterministicas\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
