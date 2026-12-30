#pragma once
#include "Automobilis.hpp"

/** @brief Prie automobilio duomenu pridedama baterijos talpa. */
class Elektromobilis : public Automobilis
{
private:
    int baterijaKwh_;
public:
    Elektromobilis(int id, std::string marke, std::string modelis, double kainaParai, int vietos, int baterijaKwh);
    std::string tipas() const override;
    int baterijaKwh() const;
};
