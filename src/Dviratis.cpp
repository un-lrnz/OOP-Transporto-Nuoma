#include "Dviratis.hpp"
#include <utility>
#include <cmath>

// Dviraciui naudojami bendri transporto duomenys.
Dviratis::Dviratis(int id, std::string marke, std::string modelis, double kainaParai, bool elektrinis)
    : Transportas(id, std::move(marke), std::move(modelis), kainaParai), elektrinis_(elektrinis)
{}
std::string Dviratis::tipas() const
{
    return "dviratis";
}

// Nuo triju dienu taikoma 20 procentu nuolaida.
double Dviratis::apskaiciuotiKaina(int dienos) const
{
    long long centai = std::llround(Transportas::apskaiciuotiKaina(dienos) * 100);
    if (dienos >= 3) centai = (centai * 8 + 5) / 10;
    return centai / 100.0;
}
