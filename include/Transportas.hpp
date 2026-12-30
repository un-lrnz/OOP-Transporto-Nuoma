#pragma once
#include "INuomojamas.hpp"
#include <string>

/** @brief Cia saugomi bendri visu transporto priemoniu duomenys. */
class Transportas : public INuomojamas
{
private:
    int id_;
    std::string marke_;
    std::string modelis_;
    double kainaParai_;
public:
    Transportas(int id, std::string marke, std::string modelis, double kainaParai);
    virtual ~Transportas() = default;
    int id() const;
    const std::string& marke() const;
    const std::string& modelis() const;
    double kainaParai() const;
    virtual std::string tipas() const = 0;
    double apskaiciuotiKaina(int dienos) const override;
    /**
     * @brief Apskaiciuoja nuomos kaina su nuolaida.
     * @param dienos Nuomos dienu skaicius.
     * @param nuolaidosProcentai Nuolaida nuo 0 iki 100.
     * @return Galutine nuomos suma.
     */
    double apskaiciuotiKaina(int dienos, double nuolaidosProcentai) const;
};
