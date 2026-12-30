#pragma once
#include "Transportas.hpp"

/** @brief Transporto hierarchijos motociklo saka. */
class Motociklas : public Transportas {
private:
    int kubatura_;
public:
    Motociklas(int id, std::string marke, std::string modelis, double kainaParai, int kubatura);
    std::string tipas() const override;
};
