#pragma once
#include "Transportas.hpp"

/** @brief Automobilis perima bendrus transporto duomenis. */
class Automobilis : public Transportas
{
private:
    int vietuSkaicius_;
public:
    Automobilis(int id, std::string marke, std::string modelis, double kainaParai, int vietuSkaicius);
    std::string tipas() const override;
    int vietuSkaicius() const;
};
