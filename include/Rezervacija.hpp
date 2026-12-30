#pragma once

/** @brief Rezervacijos busenos. */
enum class RezervacijosBusena { Aktyvi, Atsaukta };

/** @brief Rezervacijos domeno objektas; patvarus saugojimas bus debesijoje. */
class Rezervacija {
private:
    int transportoId_;
    int dienos_;
    RezervacijosBusena busena_;
public:
    Rezervacija(int transportoId, int dienos);
    bool atsaukti();
    RezervacijosBusena busena() const;
    int transportoId() const;
    int dienos() const;
};
