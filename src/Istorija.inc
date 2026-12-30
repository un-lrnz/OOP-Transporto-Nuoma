namespace
{
QDate nuo(QJsonObject r)
{
    return QDate::fromString(r["pradzia"].toString(), Qt::ISODate);
}
QDate iki(QJsonObject r)
{
    return QDate::fromString(r["pabaiga"].toString(), Qt::ISODate);
}
QString imoka(QJsonObject r)
{
    auto m = r["mokejimai"];
    if (m.isArray() && !m.toArray().isEmpty())
        m = m.toArray().first();
    QString s = m.toObject()["busena"].toString();
    return s == "testinis"    ? "Testinis mokėjimas atliktas"
           : s == "atsauktas" ? "Testinis mokėjimas atšauktas"
                              : "Mokėjimo įrašo nėra";
}
} // namespace
// Atsaukima siunciu tik patvirtinus pasirinkima dialoge.
void PagrindinisLangas::atsaukti(QJsonObject r)
{
    if (dirba || nuo(r) <= siandien() || statusas(r) == "Atšaukta")
        return;
    QDialog langas(this);
    langas.setWindowTitle("Rezervacijos atšaukimas");
    langas.resize(490, 230);
    auto l = new QVBoxLayout(&langas);
    l->setContentsMargins(20, 20, 20, 20);
    tekstas(l, "Atšaukti rezervaciją Nr. " + id(r) + "?", "h");
    tekstas(l, vardas(r["transportas"].toObject()));
    marsrutas(l, nuo(r), iki(r));
    tekstas(l, "Atšaukus rezervaciją šis laikotarpis taps laisvas.");
    auto h = eile(l);
    mygtukas(h, "Palikti rezervaciją", [&] { langas.reject(); }, "nuoroda")->setDefault(true);
    mygtukas(h, "Atšaukti rezervaciją", [&] { langas.accept(); });
    if (langas.exec() != QDialog::Accepted)
        return;
    dirba = true;
    pranesti("Atšaukiama…");
    bool ok = sistema.atsaukti(id(r).toLongLong());
    dirba = false;
    if (ok)
        b.irasas["busena"] = "atsaukta";
    eiti(dabar);
    pranesti(ok ? "Rezervacija atšaukta." : "Atšaukti nepavyko. Patikrinkite rezervacijos būseną.");
}
void PagrindinisLangas::istorija()
{
    tekstas(turinys, dabar == Mano ? "Mano rezervacijos" : "Profilis", "titulas");
    nuomos = sistema.rezervacijos(false);
    if (klaida())
        return;
    if (dabar == Profilis)
    {
        auto u = sistema.naudotojas();
        auto v = kortele(turinys);
        tekstas(v, QString::fromStdString(u->vardas()), "h");
        tekstas(v, QString::fromStdString(u->pastas()));
        double k = 0;
        for (auto x : nuomos)
            if (statusas(x.toObject()) != "Atšaukta")
                k += sistema.skaicius(x.toObject()["suma"]);
        tekstas(v, QString("Rezervacijų – %1   ·   Nuomos suma be atšauktų rezervacijų – %2")
                       .arg(nuomos.size())
                       .arg(eur(k)));
        mygtukas(v, "Rezervacijų istorija", [this] {
            b.mano = {};
            eiti(Mano, true);
        });
        mygtukas(
            v, "Atsijungti",
            [this] {
                sistema.atsijungti();
                valyti();
                eiti(Prisijungimas);
            },
            "nuoroda");
        return;
    }
    auto h = eile(turinys);
    QStringList filtrai = {"Visos", "Vykdomos", "Būsimos", "Baigtos", "Atšauktos", "Sustabdytos"};
    for (int i = 0; i < filtrai.size(); i++)
        mygtukas(
            h, filtrai[i],
            [=] {
                b.mano.busena = i;
                eiti(Mano);
            },
            i == b.mano.busena ? "" : "nuoroda");
    int kiek = 0;
    for (auto x : nuomos)
    {
        auto r = x.toObject();
        auto s = statusas(r);
        if (b.mano.busena && s != busenos[b.mano.busena])
            continue;
        ++kiek;
        auto v = kortele(turinys);
        auto virsus = eile(v);
        tekstas(virsus, vardas(r["transportas"].toObject()) + "   ·   Nr. " + id(r), "h");
        virsus->addStretch();
        tekstas(virsus, s, "etikete");
        marsrutas(v, nuo(r), iki(r));
        if (s == "Sustabdyta") tekstas(v, "Administratorius sustabdė rezervaciją. Dėl priežasties kreipkitės per „Pagalba“.");
        if (s == "Vykdoma") tekstas(v, "Nuoma jau prasidėjo. Dėl nutraukimo kreipkitės per „Pagalba“.", "smulkus");
        auto apacia = eile(v);
        tekstas(apacia, eur(sistema.skaicius(r["suma"])) + "   ·   " + imoka(r));
        if (nuo(r) > siandien() && s != "Atšaukta")
            mygtukas(apacia, "Atšaukti rezervaciją", [=] { atsaukti(r); }, "nuoroda");
        if (s == "Baigta")
            mygtukas(apacia, "Kartoti rezervaciją", [=] {
                auto t = rasti(sistema.transportas(false), r["transporto_id"].toVariant().toString());
                if (t.isEmpty())
                {
                    pranesti("Transportas šiuo metu nepasiekiamas.");
                    return;
                }
                b.d.transportas = t;
                b.d.nuo = siandien();
                b.d.iki = b.d.nuo.addDays(nuo(r).daysTo(iki(r)));
                eiti(Informacija, true);
            });
    }
    if (!kiek)
    {
        tekstas(turinys, "Šioje grupėje rezervacijų nėra.");
        mygtukas(turinys, "Rasti transportą", [this] { eiti(Katalogas, true); });
    }
}
