#include "Automobilis.hpp"
#include <stdexcept>
#include <utility>

// Automobilis perima bendrus transporto duomenis.
Automobilis::Automobilis(int id, std::string marke, std::string modelis, double kainaParai, int vietuSkaicius)
    : Transportas(id, std::move(marke), std::move(modelis), kainaParai), vietuSkaicius_(vietuSkaicius)
{
    if (vietuSkaicius <= 0) throw std::invalid_argument("neteisingas vietu skaicius");
}
std::string Automobilis::tipas() const
{
    return "automobilis";
}
int Automobilis::vietuSkaicius() const
{
    return vietuSkaicius_;
}
