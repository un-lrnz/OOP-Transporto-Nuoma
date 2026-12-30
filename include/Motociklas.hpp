#pragma once
#include "Transportas.hpp"

/** @brief Motociklas turi papildoma variklio kubaturos lauka. */
class Motociklas : public Transportas
{
private:
    int kubatura_;
public:
    Motociklas(int id, std::string marke, std::string modelis, double kainaParai, int kubatura);
    std::string tipas() const override;
    using Transportas::apskaiciuotiKaina;
    double apskaiciuotiKaina(int dienos) const override;
    int kubatura() const { return kubatura_; }
};
