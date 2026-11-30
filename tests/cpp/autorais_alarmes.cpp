#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "aplicacao/avaliador_alarmes.hpp"
#include "dominio/alarme.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

using aplicacao::AvaliadorAlarmes;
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

Aquisicao montar(double nivel, double temperatura,
                 std::optional<std::string> erro = std::nullopt,
                 std::optional<std::string> motivo = std::nullopt) {
    std::vector<Medicao> leituras;
    leituras.push_back(Medicao("LT-01", TipoMedicao::Nivel, nivel, "%",
                               StatusMedicao::Operando));
    leituras.push_back(Medicao("TT-01", TipoMedicao::Temperatura, temperatura, "C",
                               StatusMedicao::Operando));
    return Aquisicao(1, "s", 1, "2026-10-21T18:00:00Z", std::move(leituras),
                     Atuadores(0.0, 0.0), 0, std::move(erro), std::move(motivo));
}

bool contem(const std::vector<dominio::Alarme>& v, const std::string& codigo) {
    for (const auto& a : v) if (a.codigo() == codigo) return true;
    return false;
}

void testa_sem_alarme() {
    AvaliadorAlarmes av;
    auto r = av.avaliar(montar(50.0, 25.0));
    espera(r.empty(), "aquisicao normal nao gera alarme");
}

void testa_fronteira_nivel_baixo() {
    AvaliadorAlarmes av;
    espera(!contem(av.avaliar(montar(20.0, 25.0)), "NIVEL_BAIXO"),
           "20.0 nao dispara NIVEL_BAIXO");
    espera(contem(av.avaliar(montar(19.999, 25.0)), "NIVEL_BAIXO"),
           "19.999 dispara NIVEL_BAIXO");
}

void testa_fronteira_nivel_alto() {
    AvaliadorAlarmes av;
    espera(!contem(av.avaliar(montar(85.0, 25.0)), "NIVEL_ALTO"),
           "85.0 nao dispara NIVEL_ALTO");
    espera(contem(av.avaliar(montar(85.001, 25.0)), "NIVEL_ALTO"),
           "85.001 dispara NIVEL_ALTO");
}

void testa_fronteira_temperatura() {
    AvaliadorAlarmes av;
    espera(!contem(av.avaliar(montar(50.0, 40.0)), "TEMPERATURA_ALTA"),
           "40.0 nao dispara TEMPERATURA_ALTA");
    espera(contem(av.avaliar(montar(50.0, 40.001)), "TEMPERATURA_ALTA"),
           "40.001 dispara TEMPERATURA_ALTA");
}

void testa_erro_comando() {
    AvaliadorAlarmes av;
    auto r = av.avaliar(montar(50.0, 25.0, std::string("erro")));
    espera(contem(r, "COMANDO_INVALIDO"), "erro_comando dispara COMANDO_INVALIDO");
}

void testa_atuacao_expirada() {
    AvaliadorAlarmes av;
    espera(contem(av.avaliar(montar(50.0, 25.0, std::nullopt,
                                     std::string("comando_expirado"))),
                  "ATUACAO_EXPIRADA"),
           "comando_expirado dispara ATUACAO_EXPIRADA");
    espera(!contem(av.avaliar(montar(50.0, 25.0, std::nullopt,
                                      std::string("sem_arquivo"))),
                   "ATUACAO_EXPIRADA"),
           "outro motivo nao dispara ATUACAO_EXPIRADA");
}

void testa_multiplos() {
    AvaliadorAlarmes av;
    auto r = av.avaliar(montar(10.0, 45.0, std::string("x"),
                               std::string("comando_expirado")));
    espera(r.size() == 4, "quatro alarmes simultaneos");
    espera(contem(r, "NIVEL_BAIXO"), "NIVEL_BAIXO presente");
    espera(contem(r, "TEMPERATURA_ALTA"), "TEMPERATURA_ALTA presente");
    espera(contem(r, "COMANDO_INVALIDO"), "COMANDO_INVALIDO presente");
    espera(contem(r, "ATUACAO_EXPIRADA"), "ATUACAO_EXPIRADA presente");
}

void testa_leitura_falha_nao_dispara() {
    std::vector<Medicao> leituras;
    leituras.push_back(Medicao("LT-01", TipoMedicao::Nivel, std::nullopt, "%",
                               StatusMedicao::Falha));
    leituras.push_back(Medicao("TT-01", TipoMedicao::Temperatura, std::nullopt, "C",
                               StatusMedicao::Falha));
    Aquisicao aq(1, "s", 1, "2026-10-21T18:00:00Z", std::move(leituras),
                 Atuadores(0.0, 0.0), 0, std::nullopt, std::nullopt);
    AvaliadorAlarmes av;
    auto r = av.avaliar(aq);
    espera(!contem(r, "NIVEL_BAIXO") && !contem(r, "NIVEL_ALTO") &&
           !contem(r, "TEMPERATURA_ALTA"),
           "leitura em falha nao dispara alarme de grandeza");
}

}  // namespace

int main() {
    testa_sem_alarme();
    testa_fronteira_nivel_baixo();
    testa_fronteira_nivel_alto();
    testa_fronteira_temperatura();
    testa_erro_comando();
    testa_atuacao_expirada();
    testa_multiplos();
    testa_leitura_falha_nao_dispara();
    if (falhas == 0) {
        std::cout << "OK: AvaliadorAlarmes, fronteiras e multiplos\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
