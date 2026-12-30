#pragma once
#include "Transportas.hpp"

/** @brief Dviraciui naudojami bendri transporto duomenys. */
class Dviratis : public Transportas
{
private:
    bool elektrinis_;
public:
    Dviratis(int id, std::string marke, std::string modelis, double kainaParai, bool elektrinis = false);
    std::string tipas() const override;
    using Transportas::apskaiciuotiKaina;
    double apskaiciuotiKaina(int dienos) const override;
    bool elektrinis() const { return elektrinis_; }
};
