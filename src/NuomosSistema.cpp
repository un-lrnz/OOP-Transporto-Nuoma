#include "NuomosSistema.hpp"
#include "Automobilis.hpp"
#include "Elektromobilis.hpp"
#include "Motociklas.hpp"
#include "Dviratis.hpp"
#include "Rezervacija.hpp"
#include <stdexcept>

double NuomosSistema::skaicius(const QJsonValue& v)
{
    if (v.isString()) return v.toString().toDouble();
    return v.toDouble();
}

bool NuomosSistema::prisijungti(const QString& pastas, const QString& slaptazodis)
{
    if (!db.prisijungti(pastas,slaptazodis)) return false;
    auto teises = db.uzklausa("/rest/v1/administratoriai?select=naudotojo_id").array();
    if (!db.klaida.isEmpty()) { auto k = db.klaida; db.atsijungti(); db.klaida = k; return false; }
    auto profiliai = db.uzklausa("/rest/v1/profiliai?select=vardas&id=eq." + db.naudotojoId).array();
    if (!db.klaida.isEmpty() || profiliai.isEmpty())
    {
        auto k = db.klaida.isEmpty() ? QString("Nerastas naudotojo profilis") : db.klaida;
        db.atsijungti(); db.klaida = k; return false;
    }
    auto id = db.naudotojoId.toStdString();
    auto vardas = profiliai.first().toObject()["vardas"].toString().toStdString();
    auto email = pastas.trimmed().toLower().toStdString();
    if (teises.isEmpty()) sesija = std::make_unique<Klientas>(id,vardas,email);
    else sesija = std::make_unique<Administratorius>(id,vardas,email);
    return true;
}

bool NuomosSistema::registruotis(const QString& vardas, const QString& pastas, const QString& slaptazodis)
{
    if (vardas.trimmed().isEmpty() || vardas.trimmed().size()>120 || !pastas.contains('@') || slaptazodis.size()<8)
    {
        db.klaida = "Iveskite varda, el. pasta ir bent 8 simboliu slaptazodi";
        return false;
    }
    return db.registruotis(vardas,pastas,slaptazodis);
}

void NuomosSistema::atsijungti() { db.atsijungti(); sesija.reset(); }

QJsonArray NuomosSistema::transportas(bool visi, const QString& pradzia, const QString& pabaiga)
{
    if (!pradzia.isEmpty())
    {
        QJsonArray visiLaisvi;
        for (int pos=0;;)
        {
            auto ats=db.rpc("laisvas_transportas?order=id&limit=200&offset="+QString::number(pos),
                {{"p_pradzia",pradzia},{"p_pabaiga",pabaiga}});
            if (!db.klaida.isEmpty()) return {};
            if (!ats.isArray()) { db.klaida="Negautas laisvo transporto sarasas"; return {}; }
            auto dalis=ats.array();
            for (const auto& eil : dalis) visiLaisvi.append(eil);
            if (dalis.size()<200) break;
            pos+=int(dalis.size());
        }
        return visiLaisvi;
    }
    return db.sarasas(QString("/rest/v1/transportas?select=*&order=id") + (visi ? "" : "&aktyvus=eq.true"));
}

QJsonArray NuomosSistema::rezervacijos(bool visos)
{
    QString kelias = "/rest/v1/rezervacijos?select=*,transportas(marke,modelis),mokejimai(busena)&order=id.desc";
    if (!visos) kelias += "&kliento_id=eq." + db.naudotojoId;
    return db.sarasas(kelias);
}
QJsonArray NuomosSistema::klientai() { return db.rpc("klientu_sarasas").array(); }
QJsonObject NuomosSistema::rezervuoti(qint64 id,const QString& pradzia,const QString& pabaiga,double suma,const QString& uzklausa)
{
    return db.rpc("rezervuoti_demo",{{"p_transporto_id",QString::number(id)},{"p_pradzia",pradzia},
        {"p_pabaiga",pabaiga},{"p_suma",suma},{"p_uzklausos_id",uzklausa}}).object();
}
bool NuomosSistema::atsaukti(qint64 id)
{
    return !db.rpc("atsaukti_rezervacija",{{"p_id",QString::number(id)}}).object().isEmpty() && db.klaida.isEmpty();
}
bool NuomosSistema::saugotiTransporta(const QJsonObject& duomenys)
{
    return !db.rpc("saugoti_transporta",duomenys).object().isEmpty() && db.klaida.isEmpty();
}
QJsonObject NuomosSistema::ataskaita(const QString& pradzia,const QString& pabaiga)
{
    return db.rpc("nuomos_ataskaita",{{"p_pradzia",pradzia},{"p_pabaiga",pabaiga}}).object();
}

std::unique_ptr<Transportas> NuomosSistema::transportoObjektas(const QJsonObject& t)
{
    int id = int(skaicius(t["id"])); auto m = t["marke"].toString().toStdString();
    auto modelis = t["modelis"].toString().toStdString(); double k = skaicius(t["kaina_parai"]);
    auto tipas = t["tipas"].toString();
    if (tipas=="automobilis") return std::make_unique<Automobilis>(id,m,modelis,k,t["vietos"].toInt());
    if (tipas=="elektromobilis") return std::make_unique<Elektromobilis>(id,m,modelis,k,t["vietos"].toInt(),t["baterija_kwh"].toInt());
    if (tipas=="motociklas") return std::make_unique<Motociklas>(id,m,modelis,k,t["kubatura"].toInt());
    if (tipas=="dviratis") return std::make_unique<Dviratis>(id,m,modelis,k,t["elektrinis"].toBool());
    throw std::invalid_argument("Nezinomas transporto tipas");
}

QString NuomosSistema::busena(const QJsonObject& r, const QString& siandien)
{
    return QString::fromStdString(Rezervacija::busenaPagalData(r["pradzia"].toString().toStdString(),
        r["pabaiga"].toString().toStdString(),siandien.toStdString(),r["busena"].toString()=="atsaukta"));
}

// Zinute visada siunciama prisijungusio kliento vardu.
bool NuomosSistema::siustiPagalba(const QString& tekstas)
{
    if (!naudotojas() || admin() || tekstas.trimmed().isEmpty() || tekstas.size()>2000)
        return false;
    auto ats = db.rpc("siusti_pagalba", {{"p_tekstas", tekstas.trimmed()}}).object();
    return db.klaida.isEmpty() && ats.contains("id");
}

QJsonArray NuomosSistema::pranesimai()
{
    if (!admin()) return {};
    return db.sarasas("/rest/v1/pagalba?select=*&order=id.desc");
}

bool NuomosSistema::sustabdyti(qint64 nr, bool stabdyti)
{
    if (!admin()) return false;
    auto ats = db.rpc("stabdyti_nuoma", {{"p_id",QString::number(nr)},{"p_stabdyti",stabdyti}}).object();
    return db.klaida.isEmpty() && ats["sustabdyta"].isBool() && ats["sustabdyta"].toBool()==stabdyti;
}
