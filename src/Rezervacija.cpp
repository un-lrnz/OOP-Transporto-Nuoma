#include "Rezervacija.hpp"
#include <stdexcept>
Rezervacija::Rezervacija(int transportoId, int dienos)
    : transportoId_(transportoId), dienos_(dienos), busena_(RezervacijosBusena::Aktyvi)
{
    if (transportoId <= 0 || dienos <= 0) throw std::invalid_argument("neteisinga rezervacija");
}
bool Rezervacija::atsaukti()
{
    // Tikrinama ar rezervacija dar neatsaukta.
    if (busena_ == RezervacijosBusena::Atsaukta) return false;
    busena_ = RezervacijosBusena::Atsaukta;
    return true;
}
RezervacijosBusena Rezervacija::busena() const
{
    return busena_;
}
int Rezervacija::transportoId() const
{
    return transportoId_;
}
int Rezervacija::dienos() const
{
    return dienos_;
}

std::string Rezervacija::busenaPagalData(const std::string& pradzia, const std::string& pabaiga,
    const std::string& siandien, bool atsaukta)
{
    // Datos yra YYYY-MM-DD, todel galima jas palyginti kaip teksta.
    if (atsaukta) return "Atsaukta";
    if (siandien < pradzia) return "Busima";
    if (siandien < pabaiga) return "Vykdoma";
    return "Baigta";
}
