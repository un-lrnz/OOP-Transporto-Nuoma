#include "Automobilis.hpp"
#include "Dviratis.hpp"
#include "Elektromobilis.hpp"
#include "Motociklas.hpp"
#include "Rezervacija.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <stdexcept>
#include <type_traits>
int main()
{
    static_assert(std::is_abstract<Transportas>::value, "Transportas turi buti abstrakti klase");
    static_assert(std::is_abstract<INuomojamas>::value, "INuomojamas turi buti sajasa");
    // Tikrinama ar teisingai apskaiciuojama nuomos kaina.
    Automobilis a(1, "Toyota", "Corolla", 40, 5);
    assert(a.apskaiciuotiKaina(3) == 120);
    assert(a.apskaiciuotiKaina(3, 10.0) == 108);
    Transportas* t = &a;
    assert(t->tipas() == "automobilis");
    Elektromobilis e(2, "Tesla", "3", 60, 5, 75);
    t = &e;
    assert(t->tipas() == "elektromobilis");
    Motociklas m(3, "Honda", "CB", 25, 500);
    assert(m.tipas() == "motociklas");
    t = &m;
    assert(t->apskaiciuotiKaina(3) == 90);
    Dviratis d(4, "Cube", "Aim", 10);
    assert(d.apskaiciuotiKaina(2) == 20);
    t = &d;
    assert(t->apskaiciuotiKaina(3) == 24);
    Dviratis apvalinimas(5, "A", "B", 1.01, true);
    assert(std::abs(apvalinimas.apskaiciuotiKaina(3) - 2.42) < 0.00001);
    Rezervacija r(1, 3);
    assert(r.busena() == RezervacijosBusena::Aktyvi);
    assert(r.atsaukti());
    assert(!r.atsaukti());
    assert(r.busena() == RezervacijosBusena::Atsaukta);
    assert(Rezervacija::busenaPagalData("2027-01-03","2027-01-05","2027-01-02",false) == "Busima");
    assert(Rezervacija::busenaPagalData("2027-01-03","2027-01-05","2027-01-03",false) == "Vykdoma");
    assert(Rezervacija::busenaPagalData("2027-01-03","2027-01-05","2027-01-05",false) == "Baigta");
    assert(Rezervacija::busenaPagalData("2027-01-03","2027-01-05","2027-01-02",true) == "Atsaukta");
    bool klaida = false;
    try { a.apskaiciuotiKaina(0); } catch (const std::invalid_argument&) { klaida = true; }
    assert(klaida);
    return 0;
}
