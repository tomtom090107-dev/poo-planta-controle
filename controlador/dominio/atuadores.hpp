#pragma once

#include <cmath>
#include <stdexcept>

namespace dominio {

class Atuadores {
public:
    Atuadores(double bomba, double aquecedor)
        : bomba_(bomba), aquecedor_(aquecedor) {
        if (!std::isfinite(bomba_) || bomba_ < 0.0 || bomba_ > 100.0) {
            throw std::invalid_argument("Atuadores: bomba fora de [0,100]");
        }
        if (!std::isfinite(aquecedor_) || aquecedor_ < 0.0 || aquecedor_ > 100.0) {
            throw std::invalid_argument("Atuadores: aquecedor fora de [0,100]");
        }
    }

    double bomba() const noexcept { return bomba_; }
    double aquecedor() const noexcept { return aquecedor_; }

    bool operator==(const Atuadores& outro) const noexcept {
        return bomba_ == outro.bomba_ && aquecedor_ == outro.aquecedor_;
    }
    bool operator!=(const Atuadores& outro) const noexcept { return !(*this == outro); }

private:
    double bomba_;
    double aquecedor_;
};

}  // namespace dominio
