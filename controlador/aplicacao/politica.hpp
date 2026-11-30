#pragma once

#include <string>

#include "dominio/atuadores.hpp"
#include "dominio/aquisicao.hpp"

namespace aplicacao {

class Politica {
public:
    virtual ~Politica() = default;
    virtual dominio::Atuadores decidir(const dominio::Aquisicao& aq) const = 0;
    virtual std::string nome() const = 0;
};

}  // namespace aplicacao
