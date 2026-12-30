#include "Motociklas.hpp"
#include <stdexcept>
#include <utility>

// Motociklas turi papildoma variklio kubaturos lauka.
Motociklas::Motociklas(int id, std::string marke, std::string modelis, double kainaParai, int kubatura)
    : Transportas(id, std::move(marke), std::move(modelis), kainaParai), kubatura_(kubatura)
{
    if (kubatura_ <= 0) throw std::invalid_argument("neteisinga kubatura");
}
std::string Motociklas::tipas() const
{
    return "motociklas";
}

// Prie paros kainos pridedamas salmo mokestis.
double Motociklas::apskaiciuotiKaina(int dienos) const
{
    return Transportas::apskaiciuotiKaina(dienos) + 5.0 * dienos;
}
