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
