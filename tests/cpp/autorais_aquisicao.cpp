#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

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

std::vector<Medicao> leituras_padrao() {
    return {
        Medicao("LT-01", TipoMedicao::Nivel, 48.5, "%", StatusMedicao::Operando),
        Medicao("TT-01", TipoMedicao::Temperatura, 26.2, "C", StatusMedicao::Operando),
    };
}

void testa_caso_comum() {
    Aquisicao a(1, "sessao-x", 12, "2026-10-21T18:00:00Z",
                leituras_padrao(), Atuadores(0.0, 0.0), 0,
                std::nullopt, std::nullopt);
    espera(a.versao() == 1, "versao 1");
    espera(a.sessao() == "sessao-x", "sessao preservada");
    espera(a.ciclo() == 12, "ciclo 12");
    espera(a.timestamp() == "2026-10-21T18:00:00Z", "timestamp preservado");
    espera(a.leituras().size() == 2, "duas leituras");
    espera(a.leituras()[0].tag() == "LT-01", "primeira leitura LT-01");
    espera(a.leituras()[1].tag() == "TT-01", "segunda leitura TT-01");
    espera(a.atuadores() == Atuadores(0.0, 0.0), "atuadores zerados");
    espera(a.ultimo_comando() == 0, "ultimo_comando 0");
    espera(!a.erro_comando().has_value(), "sem erro");
    espera(!a.motivo_seguro().has_value(), "sem motivo");
}

void testa_fronteiras() {
    Aquisicao a(1, "s", 1, "t", leituras_padrao(), Atuadores(100.0, 100.0), 0,
                std::nullopt, std::string("comando_expirado"));
    espera(a.ciclo() == 1, "ciclo minimo 1");
    espera(a.ultimo_comando() == 0, "ultimo_comando minimo 0");
    espera(a.motivo_seguro().has_value() && *a.motivo_seguro() == "comando_expirado",
           "motivo seguro preservado");
}

void testa_falhas_de_construcao() {
    espera_excecao([] {
        Aquisicao(2, "s", 1, "t", leituras_padrao(), Atuadores(0.0, 0.0), 0,
                  std::nullopt, std::nullopt);
    }, "versao 2");
    espera_excecao([] {
        Aquisicao(1, "", 1, "t", leituras_padrao(), Atuadores(0.0, 0.0), 0,
                  std::nullopt, std::nullopt);
    }, "sessao vazia");
    espera_excecao([] {
        Aquisicao(1, "s", 0, "t", leituras_padrao(), Atuadores(0.0, 0.0), 0,
                  std::nullopt, std::nullopt);
    }, "ciclo 0");
    espera_excecao([] {
        Aquisicao(1, "s", 1, "", leituras_padrao(), Atuadores(0.0, 0.0), 0,
                  std::nullopt, std::nullopt);
    }, "timestamp vazio");
    espera_excecao([] {
        Aquisicao(1, "s", 1, "t", {}, Atuadores(0.0, 0.0), 0,
                  std::nullopt, std::nullopt);
    }, "sem leituras");
    espera_excecao([] {
        Aquisicao(1, "s", 1, "t", leituras_padrao(), Atuadores(0.0, 0.0), -1,
                  std::nullopt, std::nullopt);
    }, "ultimo_comando negativo");
}

void testa_com_erro_e_motivo() {
    Aquisicao a(1, "s", 3, "t", leituras_padrao(), Atuadores(0.0, 0.0), 5,
                std::string("comando invalido"), std::string("comando_invalido"));
    espera(a.erro_comando().has_value(), "erro presente");
    espera(*a.erro_comando() == "comando invalido", "mensagem do erro");
    espera(a.motivo_seguro().has_value(), "motivo presente");
    espera(a.ultimo_comando() == 5, "ultimo_comando 5");
}

}  // namespace

int main() {
    testa_caso_comum();
    testa_fronteiras();
    testa_falhas_de_construcao();
    testa_com_erro_e_motivo();
    if (falhas == 0) {
        std::cout << "OK: Aquisicao, invariantes e erros opcionais\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
