#pragma once
#include "Transportas.hpp"

/** @brief Dviraciui naudojami bendri transporto duomenys. */
class Dviratis : public Transportas
{
public:
    Dviratis(int id, std::string marke, std::string modelis, double kainaParai);
    std::string tipas() const override;
};
