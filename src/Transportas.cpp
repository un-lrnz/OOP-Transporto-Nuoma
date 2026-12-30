#include "Transportas.hpp"
#include <stdexcept>
#include <utility>
Transportas::Transportas(int id, std::string marke, std::string modelis, double kainaParai)
    : id_(id), marke_(std::move(marke)), modelis_(std::move(modelis)), kainaParai_(kainaParai) {
    if (id <= 0 || marke_.empty() || modelis_.empty() || kainaParai < 0)
        throw std::invalid_argument("neteisingi transporto duomenys");
}
int Transportas::id() const { return id_; }
const std::string& Transportas::marke() const { return marke_; }
const std::string& Transportas::modelis() const { return modelis_; }
double Transportas::kainaParai() const { return kainaParai_; }
double Transportas::apskaiciuotiKaina(int dienos) const {
    if (dienos <= 0) throw std::invalid_argument("dienos turi buti teigiamos");
    return kainaParai_ * dienos;
}
double Transportas::apskaiciuotiKaina(int dienos, double nuolaidosProcentai) const {
    if (nuolaidosProcentai < 0 || nuolaidosProcentai > 100)
        throw std::invalid_argument("neteisinga nuolaida");
    return apskaiciuotiKaina(dienos) * (1.0 - nuolaidosProcentai / 100.0);
}
