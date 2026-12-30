#include "Elektromobilis.hpp"
#include <stdexcept>
#include <utility>

// Prie automobilio duomenu pridedama baterijos talpa.
Elektromobilis::Elektromobilis(int id, std::string marke, std::string modelis, double kainaParai, int vietos, int baterijaKwh)
    : Automobilis(id, std::move(marke), std::move(modelis), kainaParai, vietos), baterijaKwh_(baterijaKwh)
{
    if (baterijaKwh <= 0) throw std::invalid_argument("neteisinga baterijos talpa");
}
std::string Elektromobilis::tipas() const
{
    return "elektromobilis";
}
int Elektromobilis::baterijaKwh() const
{
    return baterijaKwh_;
}
