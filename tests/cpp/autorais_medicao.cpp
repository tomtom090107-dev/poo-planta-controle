#include <cmath>
#include <iostream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>

#include "dominio/medicao.hpp"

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

template <typename Fn>
void espera_excecao(Fn fn, const std::string& mensagem) {
    try {
        fn();
        std::cerr << "FALHOU (sem excecao): " << mensagem << "\n";
        ++falhas;
    } catch (const std::invalid_argument&) {
        // esperado
    }
}

void testa_caso_comum() {
    Medicao m("LT-01", TipoMedicao::Nivel, 50.0, "%", StatusMedicao::Operando);
    espera(m.tag() == "LT-01", "tag preservada");
    espera(m.tipo() == TipoMedicao::Nivel, "tipo nivel");
    espera(m.valor().has_value() && *m.valor() == 50.0, "valor 50");
    espera(m.unidade() == "%", "unidade %");
    espera(m.operando(), "operando");
}

void testa_fronteiras() {
    Medicao zero("LT-01", TipoMedicao::Nivel, 0.0, "%", StatusMedicao::Operando);
    espera(*zero.valor() == 0.0, "fronteira inferior 0");
    Medicao cem("TT-01", TipoMedicao::Temperatura, 100.0, "C", StatusMedicao::Operando);
    espera(*cem.valor() == 100.0, "fronteira superior 100");
}

void testa_falhas_de_construcao() {
    espera_excecao([] {
        Medicao("", TipoMedicao::Nivel, 50.0, "%", StatusMedicao::Operando);
    }, "tag vazia");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel, -1.0, "%", StatusMedicao::Operando);
    }, "valor -1");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel, 101.0, "%", StatusMedicao::Operando);
    }, "valor 101");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel,
                std::numeric_limits<double>::quiet_NaN(), "%", StatusMedicao::Operando);
    }, "valor NaN");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel,
                std::numeric_limits<double>::infinity(), "%", StatusMedicao::Operando);
    }, "valor infinito");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel, 50.0, "C", StatusMedicao::Operando);
    }, "unidade incompativel nivel/C");
    espera_excecao([] {
        Medicao("TT-01", TipoMedicao::Temperatura, 50.0, "%", StatusMedicao::Operando);
    }, "unidade incompativel temperatura/%");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel, std::nullopt, "%", StatusMedicao::Operando);
    }, "operando sem valor");
    espera_excecao([] {
        Medicao("LT-01", TipoMedicao::Nivel, 50.0, "%", StatusMedicao::Falha);
    }, "falha com valor");
}

void testa_estado_falha() {
    Medicao m("LT-01", TipoMedicao::Nivel, std::nullopt, "%", StatusMedicao::Falha);
    espera(!m.operando(), "nao operando");
    espera(!m.valor().has_value(), "sem valor");
    espera(m.unidade() == "%", "unidade preservada em falha");
}

void testa_preservacao_de_estado_apos_recusa() {
    Medicao m("LT-01", TipoMedicao::Nivel, 100.0, "%", StatusMedicao::Operando);
    espera_excecao([&m] {
        // tentativa de construir invalida nao altera o objeto existente
        Medicao("LT-01", TipoMedicao::Nivel, -1.0, "%", StatusMedicao::Operando);
    }, "recusa nao deve tocar em m");
    espera(*m.valor() == 100.0, "valor original preservado");
    espera(m.operando(), "estado original preservado");
}

}  // namespace

int main() {
    testa_caso_comum();
    testa_fronteiras();
    testa_falhas_de_construcao();
    testa_estado_falha();
    testa_preservacao_de_estado_apos_recusa();
    if (falhas == 0) {
        std::cout << "OK: Medicao, fronteiras e preservacao de estado\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
