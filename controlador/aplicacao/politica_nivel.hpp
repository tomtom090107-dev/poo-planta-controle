#pragma once

#include <algorithm>
#include <string>

#include "aplicacao/politica.hpp"
#include "dominio/aquisicao.hpp"
#include "dominio/atuadores.hpp"
#include "dominio/medicao.hpp"

namespace aplicacao {

// Estrategia A: mantem o nivel no alvo ajustando a bomba proporcionalmente.
// Aquecedor fica em zero (esta politica nao controla temperatura).
class PoliticaNivel : public Politica {
public:
    explicit PoliticaNivel(double alvo_nivel = 50.0, double ganho = 4.0)
        : alvo_nivel_(alvo_nivel), ganho_(ganho) {}

    dominio::Atuadores decidir(const dominio::Aquisicao& aq) const override {
        double nivel = 0.0;
        bool encontrado = false;
        for (const auto& m : aq.leituras()) {
            if (m.tipo() == dominio::TipoMedicao::Nivel && m.operando()) {
                nivel = *m.valor();
                encontrado = true;
                break;
            }
        }
        double bomba = 0.0;
        if (encontrado) {
            const double erro = alvo_nivel_ - nivel;
            bomba = std::clamp(50.0 + ganho_ * erro, 0.0, 100.0);
        }
        return dominio::Atuadores(bomba, 0.0);
    }

    std::string nome() const override { return "nivel"; }

private:
    double alvo_nivel_;
    double ganho_;
};

}  // namespace aplicacao
