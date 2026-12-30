#pragma once
#include "DuomenuBaze.hpp"
#include "Naudotojas.hpp"
#include "Transportas.hpp"
#include <memory>

/** @brief Sistemos veiksmai, kuriuos iskviecia grafinis meniu. */
class NuomosSistema
{
private:
    DuomenuBaze db;
    std::unique_ptr<Naudotojas> sesija;
public:
    QString klaida() const { return db.klaida; }
    const Naudotojas* naudotojas() const { return db.prisijunges() ? sesija.get() : nullptr; }
    bool admin() const { return naudotojas() && naudotojas()->vaidmuo() == "administratorius"; }
    bool prisijungti(const QString& pastas, const QString& slaptazodis);
    bool registruotis(const QString& vardas, const QString& pastas, const QString& slaptazodis);
    void atsijungti();
    QJsonArray transportas(bool visi, const QString& pradzia = {}, const QString& pabaiga = {});
    QJsonArray rezervacijos(bool visos);
    QJsonArray klientai();
    bool siustiPagalba(const QString& tekstas);
    QJsonArray pranesimai();
    bool sustabdyti(qint64 nr, bool stabdyti);
    QJsonObject rezervuoti(qint64 id, const QString& pradzia, const QString& pabaiga, double suma, const QString& uzklausa);
    bool atsaukti(qint64 id);
    bool saugotiTransporta(const QJsonObject& duomenys);
    QJsonObject ataskaita(const QString& pradzia, const QString& pabaiga);
    static std::unique_ptr<Transportas> transportoObjektas(const QJsonObject& t);
    static QString busena(const QJsonObject& r, const QString& siandien);
    static double skaicius(const QJsonValue& v);
};
