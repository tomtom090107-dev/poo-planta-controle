#include <iostream>
#include <string>

#include "aplicacao/validador_aquisicao.hpp"

using aplicacao::ValidadorAquisicao;

namespace {

int falhas = 0;

void espera(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        std::cerr << "FALHOU: " << mensagem << "\n";
        ++falhas;
    }
}

const char* kValido = R"({
  "versao": 1,
  "sessao": "s1",
  "ciclo": 12,
  "timestamp": "2026-10-21T18:00:00Z",
  "leituras": [
    {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%", "status": "operando"},
    {"tag": "TT-01", "tipo": "temperatura", "valor": 26.2, "unidade": "C", "status": "operando"}
  ],
  "atuadores": {"bomba": 0.0, "aquecedor": 0.0},
  "ultimo_comando": 0,
  "erro_comando": null,
  "motivo_seguro": null
})";

void testa_valido() {
    ValidadorAquisicao v;
    auto r = v.validar_texto(kValido);
    espera(r.ok(), std::string("valido deveria passar: ") + r.erro);
    espera(r.aquisicao->sessao() == "s1", "sessao preservada");
    espera(r.aquisicao->ciclo() == 12, "ciclo 12");
    espera(r.aquisicao->leituras().size() == 2, "duas leituras");
}

void testa_forms_invalidos() {
    ValidadorAquisicao v;
    for (const std::string texto : {"{", "null", "[]", "{}"}) {
        auto r = v.validar_texto(texto);
        espera(!r.ok(), std::string("deveria rejeitar: ") + texto);
        espera(!r.erro.empty(), std::string("erro vazio para: ") + texto);
    }
}

void testa_tipos_errados() {
    ValidadorAquisicao v;
    // versao booleana
    espera(!v.validar_texto(R"({"versao":true,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0},"ultimo_comando":0})").ok(),
           "versao booleana");
    // versao string
    espera(!v.validar_texto(R"({"versao":"1","sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0},"ultimo_comando":0})").ok(),
           "versao string");
    // bomba booleana
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":true,"aquecedor":0},"ultimo_comando":0})").ok(),
           "bomba booleana");
    // unidade errada
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"C","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0},"ultimo_comando":0})").ok(),
           "unidade errada em nivel");
}

void testa_atuador_extra() {
    ValidadorAquisicao v;
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0,"valvula":10},"ultimo_comando":0})").ok(),
           "atuador extra deveria falhar");
}

void testa_fora_de_faixa() {
    ValidadorAquisicao v;
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":150,"aquecedor":0},"ultimo_comando":0})").ok(),
           "bomba 150");
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21T18:00:00Z","leituras":[{"tag":"L","tipo":"nivel","valor":-1,"unidade":"%","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0},"ultimo_comando":0})").ok(),
           "nivel -1");
}

void testa_timestamp_invalido() {
    ValidadorAquisicao v;
    espera(!v.validar_texto(R"({"versao":1,"sessao":"s","ciclo":1,"timestamp":"2026-10-21 18:00:00","leituras":[{"tag":"L","tipo":"nivel","valor":50,"unidade":"%","status":"operando"}],"atuadores":{"bomba":0,"aquecedor":0},"ultimo_comando":0})").ok(),
           "timestamp sem T e Z");
}

}  // namespace

int main() {
    testa_valido();
    testa_forms_invalidos();
    testa_tipos_errados();
    testa_atuador_extra();
    testa_fora_de_faixa();
    testa_timestamp_invalido();
    if (falhas == 0) {
        std::cout << "OK: ValidadorAquisicao, forma, tipos, faixas e timestamp\n";
        return 0;
    }
    std::cerr << falhas << " falha(s)\n";
    return 1;
}
