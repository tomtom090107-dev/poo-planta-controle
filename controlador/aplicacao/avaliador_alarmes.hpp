#pragma once

#include <string>
#include <vector>

#include "dominio/alarme.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/medicao.hpp"

namespace aplicacao {

// Funcao pura: avalia a aquisicao ja validada e devolve a lista de alarmes
// ativos. Nao guarda estado, nao decide atuacao.
class AvaliadorAlarmes {
public:
    static constexpr double kLimiteNivelBaixo = 20.0;
    static constexpr double kLimiteNivelAlto = 85.0;
    static constexpr double kLimiteTemperaturaAlta = 40.0;

    std::vector<dominio::Alarme> avaliar(const dominio::Aquisicao& aq) const {
        std::vector<dominio::Alarme> alarmes;

        for (const auto& m : aq.leituras()) {
            if (!m.operando()) continue;
            if (m.tipo() == dominio::TipoMedicao::Nivel) {
                const double v = *m.valor();
                if (v < kLimiteNivelBaixo) {
                    alarmes.emplace_back("NIVEL_BAIXO",
                        "Nivel abaixo da faixa definida", "aviso");
                }
                if (v > kLimiteNivelAlto) {
                    alarmes.emplace_back("NIVEL_ALTO",
                        "Nivel acima da faixa definida", "critico");
                }
            } else if (m.tipo() == dominio::TipoMedicao::Temperatura) {
                const double v = *m.valor();
                if (v > kLimiteTemperaturaAlta) {
                    alarmes.emplace_back("TEMPERATURA_ALTA",
                        "Temperatura acima da faixa definida", "critico");
                }
            }
        }

        if (aq.erro_comando().has_value()) {
            alarmes.emplace_back("COMANDO_INVALIDO",
                "Planta reportou erro no ultimo comando", "aviso");
        }
        if (aq.motivo_seguro().has_value() &&
            *aq.motivo_seguro() == "comando_expirado") {
            alarmes.emplace_back("ATUACAO_EXPIRADA",
                "Atuacao expirou por falta de comando novo", "aviso");
        }

        return alarmes;
    }
};

}  // namespace aplicacao
