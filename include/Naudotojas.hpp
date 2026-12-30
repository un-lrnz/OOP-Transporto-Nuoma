#pragma once
#include <string>
#include <utility>

/** @brief Bendri prisijungusio naudotojo duomenys. */
class Naudotojas
{
private:
    std::string id_, vardas_, pastas_;
public:
    Naudotojas(std::string id, std::string vardas, std::string pastas)
        : id_(std::move(id)), vardas_(std::move(vardas)), pastas_(std::move(pastas)) {}
    virtual ~Naudotojas() = default;
    const std::string& id() const { return id_; }
    const std::string& vardas() const { return vardas_; }
    const std::string& pastas() const { return pastas_; }
    virtual std::string vaidmuo() const = 0;
};

class Klientas : public Naudotojas
{
public:
    using Naudotojas::Naudotojas;
    std::string vaidmuo() const override { return "klientas"; }
};

class Administratorius : public Naudotojas
{
public:
    using Naudotojas::Naudotojas;
    std::string vaidmuo() const override { return "administratorius"; }
};
