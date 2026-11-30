#include <iostream>
#include <stdexcept>
#include <string>

#include "dominio/atuadores.hpp"
#include "dominio/comando.hpp"

using dominio::Atuadores;
using dominio::Comando;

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
    Comando c(1, "sessao-x", 5, Atuadores(75.0, 20.0));
    espera(c.versao() == 1, "versao 1");
    espera(c.sessao() == "sessao-x", "sessao");
    espera(c.id() == 5, "id 5");
    espera(c.atuadores() == Atuadores(75.0, 20.0), "atuadores");
}

void testa_fronteiras() {
    Comando c(1, "s", 1, Atuadores(0.0, 100.0));
    espera(c.id() == 1, "id minimo 1");
    espera(c.atuadores().bomba() == 0.0, "bomba 0");
    espera(c.atuadores().aquecedor() == 100.0, "aquecedor 100");
}

void testa_falhas() {
    espera_excecao([] { Comando(2, "s", 1, Atuadores(0.0, 0.0)); }, "versao 2");
    espera_excecao([] { Comando(1, "", 1, Atuadores(0.0, 0.0)); }, "sessao vazia");
    espera_excecao([] { Comando(1, "s", 0, Atuadores(0.0, 0.0)); }, "id 0");
    espera_excecao([] { Comando(1, "s", -1, Atuadores(0.0, 0.0)); }, "id negativo");
}

}  // namespace

int main() {
    testa_caso_comum();
    testa_fronteiras();
    testa_falhas();
    if (falhas == 0) {
        std::cout << "OK: Comando, invariantes e fronteiras\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
