#pragma once
#include "Transportas.hpp"

/** @brief Automobilio klase paveldi transporta. */
class Automobilis : public Transportas {
private:
    int vietuSkaicius_;
public:
    Automobilis(int id, std::string marke, std::string modelis, double kainaParai, int vietuSkaicius);
    std::string tipas() const override;
    int vietuSkaicius() const;
};
