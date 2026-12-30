#include "Transportas.hpp"
#include <stdexcept>
#include <cmath>
#include <utility>

// Cia saugomi bendri visu transporto priemoniu duomenys.
Transportas::Transportas(int id, std::string marke, std::string modelis, double kainaParai)
    : id_(id), marke_(std::move(marke)), modelis_(std::move(modelis)), kainaParai_(kainaParai)
{
    if (id <= 0 || marke_.empty() || modelis_.empty() || !std::isfinite(kainaParai) || kainaParai <= 0 || kainaParai > 99999999.99)
        throw std::invalid_argument("neteisingi transporto duomenys");
}
int Transportas::id() const
{
    return id_;
}
const std::string& Transportas::marke() const
{
    return marke_;
}
const std::string& Transportas::modelis() const
{
    return modelis_;
}
double Transportas::kainaParai() const
{
    return kainaParai_;
}
double Transportas::apskaiciuotiKaina(int dienos) const
{
    if (dienos <= 0) throw std::invalid_argument("dienos turi buti teigiamos");
    // Paros kaina padauginama is nuomos dienu.
    double suma = std::llround(kainaParai_ * 100) * static_cast<long long>(dienos) / 100.0;
    return suma;
}
double Transportas::apskaiciuotiKaina(int dienos, double nuolaidosProcentai) const
{
    if (!std::isfinite(nuolaidosProcentai) || nuolaidosProcentai < 0 || nuolaidosProcentai > 100)
        throw std::invalid_argument("neteisinga nuolaida");
    return std::round(apskaiciuotiKaina(dienos) * (100.0 - nuolaidosProcentai)) / 100.0;
}
