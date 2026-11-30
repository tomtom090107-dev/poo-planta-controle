#pragma once

#include <algorithm>
#include <string>

#include "aplicacao/politica.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

namespace aplicacao {

// Estrategia B: mantem a temperatura no alvo ajustando o aquecedor e usa
// bomba fixa baixa (evita transbordo). Comportamento distinto da PoliticaNivel.
class PoliticaConservadora : public Politica {
public:
    explicit PoliticaConservadora(double alvo_temperatura = 30.0,
                                  double bomba_fixa = 30.0,
                                  double ganho = 20.0)
        : alvo_temperatura_(alvo_temperatura),
          bomba_fixa_(bomba_fixa),
          ganho_(ganho) {}

    dominio::Atuadores decidir(const dominio::Aquisicao& aq) const override {
        double temperatura = 0.0;
        bool encontrado = false;
        for (const auto& m : aq.leituras()) {
            if (m.tipo() == dominio::TipoMedicao::Temperatura && m.operando()) {
                temperatura = *m.valor();
                encontrado = true;
                break;
            }
        }
        double aquecedor = 0.0;
        if (encontrado) {
            const double erro = alvo_temperatura_ - temperatura;
            aquecedor = std::clamp(50.0 + ganho_ * erro, 0.0, 100.0);
        }
        return dominio::Atuadores(bomba_fixa_, aquecedor);
    }

    std::string nome() const override { return "conservadora"; }

private:
    double alvo_temperatura_;
    double bomba_fixa_;
    double ganho_;
};

}  // namespace aplicacao
