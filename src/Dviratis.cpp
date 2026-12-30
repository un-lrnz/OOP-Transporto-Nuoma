#include "Dviratis.hpp"
#include <utility>
Dviratis::Dviratis(int id, std::string marke, std::string modelis, double kainaParai)
    : Transportas(id, std::move(marke), std::move(modelis), kainaParai) {}
std::string Dviratis::tipas() const { return "dviratis"; }
