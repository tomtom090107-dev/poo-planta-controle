#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

#include "dominio/atuadores.hpp"

using dominio::Atuadores;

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
    Atuadores a(75.0, 20.0);
    espera(a.bomba() == 75.0, "bomba 75");
    espera(a.aquecedor() == 20.0, "aquecedor 20");
}

void testa_fronteiras() {
    Atuadores zero(0.0, 0.0);
    espera(zero.bomba() == 0.0 && zero.aquecedor() == 0.0, "fronteira inferior");
    Atuadores cem(100.0, 100.0);
    espera(cem.bomba() == 100.0 && cem.aquecedor() == 100.0, "fronteira superior");
    Atuadores misto(0.0, 100.0);
    espera(misto.bomba() == 0.0 && misto.aquecedor() == 100.0, "extremos mistos");
}

void testa_falhas_de_construcao() {
    espera_excecao([] { Atuadores(-1.0, 0.0); }, "bomba -1");
    espera_excecao([] { Atuadores(101.0, 0.0); }, "bomba 101");
    espera_excecao([] { Atuadores(0.0, -1.0); }, "aquecedor -1");
    espera_excecao([] { Atuadores(0.0, 101.0); }, "aquecedor 101");
    espera_excecao([] {
        Atuadores(std::numeric_limits<double>::quiet_NaN(), 0.0);
    }, "bomba NaN");
    espera_excecao([] {
        Atuadores(0.0, std::numeric_limits<double>::infinity());
    }, "aquecedor infinito");
}

void testa_igualdade() {
    Atuadores a(50.0, 50.0);
    Atuadores b(50.0, 50.0);
    Atuadores c(50.0, 51.0);
    espera(a == b, "iguais");
    espera(a != c, "diferentes");
}

}  // namespace

int main() {
    testa_caso_comum();
    testa_fronteiras();
    testa_falhas_de_construcao();
    testa_igualdade();
    if (falhas == 0) {
        std::cout << "OK: Atuadores, fronteiras e igualdade\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
