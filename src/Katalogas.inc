namespace
{
QJsonObject rasti(const QJsonArray &a, QString kodas)
{
    for (auto v : a)
        if (id(v.toObject()) == kodas)
            return v.toObject();
    return {};
}
QString savybes(QJsonObject t)
{
    if (t.contains("vietos") && !t["vietos"].isNull())
    {
        QString s = "Vietų skaičius – " + QString::number(t["vietos"].toInt());
        if (t["baterija_kwh"].toInt())
            s += "  ·  " + QString::number(t["baterija_kwh"].toInt()) + " kWh";
        return s;
    }
    if (t["kubatura"].toInt())
        return QString::number(t["kubatura"].toInt()) + " cm³";
    return t["elektrinis"].toBool() ? "Elektrinis" : "Mechaninis";
}
void piesinys(QBoxLayout *l, QString tipas, int plotis)
{
    auto w = new QLabel;
    w->setAlignment(Qt::AlignCenter);
    w->setPixmap(QIcon(":/" + tipas + ".svg").pixmap(plotis, plotis * 9 / 20));
    l->addWidget(w);
}
void datos(QBoxLayout *l, QDate &nuo, QDate &iki, Veiksmas fn = {}, bool ateitis = true)
{
    auto a = new QDateEdit(nuo), z = new QDateEdit(iki);
    for (auto w : {a, z})
    {
        w->setCalendarPopup(true);
        w->setDisplayFormat("yyyy-MM-dd");
        w->setMinimumWidth(146);
    }
    if (ateitis)
        a->setMinimumDate(siandien());
    z->setMinimumDate(a->date().addDays(1));
    tekstas(l, "Nuo");
    l->addWidget(a);
    tekstas(l, "Iki");
    l->addWidget(z);
    a->setAccessibleName("Pradžia");
    z->setAccessibleName("Pabaiga");
    QObject::connect(a, &QDateEdit::dateChanged, a, [=, &nuo, &iki](QDate d) {
        QSignalBlocker blokas(z);
        nuo = d;
        z->setMinimumDate(d.addDays(1));
        iki = z->date();
        if (fn)
            fn();
    });
    QObject::connect(z, &QDateEdit::dateChanged, z, [=, &iki](QDate d) {
        iki = d;
        if (fn)
            fn();
    });
}
void marsrutas(QBoxLayout *l, QDate a, QDate z)
{
    auto h = eile(l);
    tekstas(h, "●  " + iso(a));
    auto linija = [&](bool pilna) {
        auto w = new QFrame;
        w->setFixedHeight(3);
        w->setStyleSheet(pilna ? "background:#0B5A66" : "background:#C4D4D2");
        h->addWidget(w, 1);
    };
    linija(a <= siandien());
    tekstas(h, QString::number(a.daysTo(z)) + " d.", "etikete");
    linija(z <= siandien());
    tekstas(h, iso(z) + "  ○");
}
double suma(QJsonObject t, int d)
{
    try
    {
        return NuomosSistema::transportoObjektas(t)->apskaiciuotiKaina(d);
    }
    catch (const std::exception &)
    {
        return 0;
    }
}
void jungiklis(QBoxLayout *l, QString s, bool &reiksme, Veiksmas fn)
{
    auto w = new QCheckBox(s);
    w->setChecked(reiksme);
    l->addWidget(w);
    QObject::connect(w, &QCheckBox::clicked, w, [&reiksme, fn](bool x) {
        reiksme = x;
        fn();
    });
}
void ieskoti(QBoxLayout *l, QString &tekstas, Veiksmas fn)
{
    auto w = laukas(l, "Paieška", tekstas);
    QObject::connect(w, &QLineEdit::textChanged, w, [&tekstas](QString s) { tekstas = s; });
    QObject::connect(w, &QLineEdit::returnPressed, w, fn);
    mygtukas(l, "Ieškoti", fn);
}
} // namespace
// Is visu transporto priemoniu atrenku atitinkancias paieska ir datas.
void PagrindinisLangas::klientui()
{
    bool namai = dabar == Pradzia;
    auto &f = b.paieska;
    auto &d = b.d;
    tekstas(turinys,
            namai ? "Sveiki, " + QString::fromStdString(sistema.naudotojas()->vardas()) + "!" : "Transportas",
            "titulas");
    auto v = kortele(turinys);
    auto atn = [this] { eiti(dabar); };
    if (!namai)
    {
        auto h = eile(v);
        ieskoti(h, f.tekstas, atn);
        sarasas(h, QStringList{"Visi tipai"} + rusys, f.tipas, atn);
        sarasas(h, {"Pagal pavadinimą", "Pigiausi", "Brangiausi"}, f.rikiuoti, atn);
    }
    auto laik = eile(v);
    datos(laik, d.nuo, d.iki, atn);
    if (namai)
        mygtukas(laik, "Rasti laisvą transportą", [this] {
            b.paieska = {};
            b.paieska.laisvi = true;
            eiti(Katalogas);
        });
    else
    {
        jungiklis(laik, "Tik laisvi", f.laisvi, atn);
        mygtukas(
            laik, "Valyti filtrus",
            [this] {
                b.paieska = {};
                b.d.nuo = siandien();
                b.d.iki = b.d.nuo.addDays(1);
                eiti(Katalogas);
            },
            "nuoroda");
    }
    if (namai)
    {
        nuomos = sistema.rezervacijos(false);
        if (klaida())
            return;
        QJsonObject kita;
        for (auto x : nuomos)
        {
            auto r = x.toObject();
            if (statusas(r) == "Sustabdyta")
                mygtukas(turinys, "Sustabdyta  ·  " + vardas(r["transportas"].toObject()) + "  ·  Nr. " + id(r),
                         [this]{ b.mano.busena = 5; eiti(Mano, true); }, "geltonas");
            if (statusas(r) == "Vykdoma")
                mygtukas(turinys,
                         "Dabar nuomojatės  ·  " + vardas(r["transportas"].toObject()) + "  iki " +
                             r["pabaiga"].toString(),
                         [this] {
                             b.mano.busena = 1;
                             eiti(Mano, true);
                         });
            if (statusas(r) == "Būsima" &&
                (kita.isEmpty() || r["pradzia"].toString() < kita["pradzia"].toString()))
                kita = r;
        }
        if (!kita.isEmpty())
            mygtukas(
                turinys,
                "Artimiausia kelionė  ·  " + vardas(kita["transportas"].toObject()) + "  nuo " +
                    kita["pradzia"].toString(),
                [this] {
                    b.mano.busena = 2;
                    eiti(Mano, true);
                },
                "nuoroda");
    }
    laisvi = sistema.transportas(false, iso(d.nuo), iso(d.iki));
    if (klaida())
        return;
    autoVisi = (namai || f.laisvi) ? laisvi : sistema.transportas(false);
    if (klaida())
        return;
    QList<QJsonObject> atrinkti;
    for (auto x : autoVisi)
    {
        auto t = x.toObject();
        if (!namai && ((f.tipas && tipai.value(f.tipas - 1) != t["tipas"].toString()) ||
                       !vardas(t).contains(f.tekstas.trimmed(), Qt::CaseInsensitive)))
            continue;
        atrinkti << t;
    }
    int n = d.nuo.daysTo(d.iki);
    std::sort(atrinkti.begin(), atrinkti.end(), [&](QJsonObject a, QJsonObject z) {
        if (namai || !f.rikiuoti)
            return vardas(a) < vardas(z);
        return f.rikiuoti == 1 ? suma(a, n) < suma(z, n) : suma(a, n) > suma(z, n);
    });
    tekstas(turinys,
            atrinkti.isEmpty() ? "Nieko neradome. Pakeiskite datas arba filtrus."
            : namai            ? "Laisvas transportas"
                               : QString("Rezultatų – %1").arg(atrinkti.size()),
            "h");
    auto grid = new QGridLayout;
    grid->setSpacing(16);
    turinys->addLayout(grid);
    int i = 0, st = width() >= 1240 ? 3 : 2;
    for (auto t : atrinkti)
    {
        auto w = new QPushButton;
        w->setObjectName("transportas");
        w->setCursor(Qt::PointingHandCursor);
        w->setAccessibleName(vardas(t));
        w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        auto l = new QVBoxLayout(w);
        l->setContentsMargins(14, 14, 14, 14);
        l->setSpacing(7);
        auto tp = t["tipas"].toString();
        piesinys(l, tp, 238);
        tekstas(l, vardas(t), "h");
        tekstas(l, rusys.value(tipai.indexOf(tp)) + "  ·  " + savybes(t), "smulkus");
        tekstas(l,
                eur(sistema.skaicius(t["kaina_parai"])) + " / para    ·    " + eur(suma(t, n)) + " iš viso");
        bool yra = !rasti(laisvi, id(t)).isEmpty();
        tekstas(l, yra ? "✓  Laisva   ›" : "×  Užimta pasirinktomis dienomis", yra ? "etikete" : "klaida");
        for (auto label : w->findChildren<QLabel *>())
            label->setAttribute(Qt::WA_TransparentForMouseEvents);
        connect(w, &QPushButton::clicked, this, [this, t] {
            b.d.transportas = t;
            eiti(Informacija, true);
        });
        grid->addWidget(w, i / st, i % st);
        ++i;
        if (namai && i == st)
            break;
    }
    for (int j = 0; j < st; j++)
        grid->setColumnStretch(j, 1);
}

// Visuose zingsniuose naudoju ta pati pasirinkta transporta ir datas.
void PagrindinisLangas::nuomoti()
{
    auto &d = b.d;
    auto t = d.transportas;
    int n = d.nuo.daysTo(d.iki);
    auto h = eile(turinys);
    QStringList z = {"Laikotarpis", "Peržiūra", "Apmokėjimas", "Patvirtinta"};
    for (int i = 0; i < 4; i++)
        tekstas(h, (i < dabar - Informacija ? QString("✓") : QString::number(i + 1)) + "  " + z[i],
                i == dabar - Informacija ? "etikete" : "smulkus");
    if (dabar == Patvirtinta)
    {
        auto v = kortele(turinys);
        tekstas(v, "✓  Rezervacija patvirtinta", "titulas");
        tekstas(v, "Nr. " + d.numeris + "  ·  " + vardas(t), "h");
        marsrutas(v, d.nuo, d.iki);
        tekstas(v, "Testinis mokėjimas atliktas   " + eur(d.suma), "h");
        mygtukas(v, "Mano rezervacijos", [this] {
            b.mano = {};
            eiti(Mano);
        });
        mygtukas(v, "Grįžti į pradžią", [this] { eiti(Pradzia); }, "nuoroda");
        return;
    }
    if (dabar == Informacija)
        d.suma = suma(t, n);
    laisvi = sistema.transportas(false, iso(d.nuo), iso(d.iki));
    if (klaida())
        return;
    auto aktualus = rasti(laisvi, id(t));
    bool galima = !aktualus.isEmpty() && qRound64(suma(aktualus, n) * 100) == qRound64(d.suma * 100) &&
                  d.suma > 0 && d.suma <= 99999999.99;
    auto dalys = eile(turinys);
    auto v = kortele(dalys), k = kortele(dalys);
    tekstas(v, vardas(t), "titulas");
    auto tp = t["tipas"].toString();
    if (dabar != Mokejimas)
        piesinys(v, tp, 298);
    tekstas(v, rusys.value(tipai.indexOf(tp)) + "  ·  " + savybes(t), "smulkus");
    if (dabar == Informacija)
        datos(eile(v), d.nuo, d.iki, [this] { eiti(Informacija); });
    else
    {
        auto u = sistema.naudotojas();
        tekstas(v, QString::fromStdString(u->vardas() + " · " + u->pastas()));
    }
    tekstas(k, "Nuomos suvestinė", "h");
    marsrutas(k, d.nuo, d.iki);
    tekstas(k, "Grąžinimo diena neįskaičiuojama.", "smulkus");
    tekstas(k, eur(sistema.skaicius(t["kaina_parai"])) + " × " + QString::number(n) + " d.");
    if (tp == "motociklas")
        tekstas(k, "Šalmo mokestis   +" + eur(5. * n));
    if (tp == "dviratis" && n >= 3)
        tekstas(k, "Ilgesnės nuomos nuolaida   −20 %");
    tekstas(k, "Iš viso   " + eur(d.suma), "titulas");
    tekstas(k,
            galima               ? "✓  Laisva"
            : aktualus.isEmpty() ? "Transportas užimtas arba nebesiūlomas. Pakeiskite datas."
                                 : "Pasikeitė kaina arba viršyta galima suma. Pasirinkite iš naujo.",
            galima ? "etikete" : "klaida");
    v->addStretch();
    k->addStretch();
    if (dabar == Mokejimas && galima)
    {
        tekstas(v, "Demonstracinis mokėjimas", "h");
        tekstas(v, "Naudokite tik šiuos bandomuosius duomenis. Pinigai nebus nuskaičiuoti.", "smulkus");
        auto nr = laukas(v, "4242 4242 4242 4242");
        auto e = eile(v);
        auto gal = laukas(e, "12/30"), cvc = laukas(e, "123");
        nr->setMaxLength(19);
        gal->setMaxLength(5);
        cvc->setMaxLength(3);
        auto klaidaM = tekstas(v, "", "klaida");
        auto mok = mygtukas(k, "Patvirtinti testinį mokėjimą", [] {}, "geltonas");
        connect(mok, &QPushButton::clicked, this, [=] {
            if (dirba || dabar != Mokejimas)
                return;
            if (nr->text().remove(' ') != "4242424242424242" || gal->text() != "12/30" ||
                cvc->text() != "123")
            {
                klaidaM->setText("Įveskite 4242 4242 4242 4242, 12/30 ir 123.");
                return;
            }
            nr->clear();
            gal->clear();
            cvc->clear();
            mok->setEnabled(false);
            mok->setText("Tikrinama…");
            mok->repaint();
            auto &j = b.d;
            // Ta pati uzklausa po rysio klaidos turi ta pati identifikatoriu.
            QString kodas = id(t) + "/" + iso(j.nuo) + "/" + iso(j.iki) + "/" + eur(j.suma);
            if (j.pasirinkimas != kodas || j.raktas.isEmpty())
            {
                j.raktas = QUuid::createUuid().toString(QUuid::WithoutBraces);
                j.pasirinkimas = kodas;
            }
            dirba = true;
            auto a = sistema.transportas(false, iso(j.nuo), iso(j.iki));
            auto naujas = rasti(a, id(t));
            QJsonObject r;
            if (sistema.klaida().isEmpty() && !naujas.isEmpty() &&
                qRound64(suma(naujas, n) * 100) == qRound64(j.suma * 100))
                r = sistema.rezervuoti(id(t).toLongLong(), iso(j.nuo), iso(j.iki), j.suma, j.raktas);
            dirba = false;
            if (!sistema.naudotojas())
            {
                valyti();
                eiti(Prisijungimas);
                return;
            }
            if (!sistema.klaida().isEmpty() || id(r).isEmpty() || r["busena"].toString() != "aktyvi")
            {
                klaidaM->setText("Patvirtinimo negavome. Patikrinkite savo rezervacijas, kainą ir užimtumą.");
                mok->setText("Bandyti dar kartą");
                mok->setEnabled(true);
                return;
            }
            j.numeris = id(r);
            j.raktas.clear();
            b.kelias.clear();
            eiti(Patvirtinta);
        });
    }
    else if (galima)
        mygtukas(k,
                 dabar == Perziura      ? "Pereiti prie apmokėjimo"
                 : sistema.naudotojas() ? "Tęsti rezervaciją"
                                        : "Prisijungti ir tęsti",
                 [this] {
                     if (!sistema.naudotojas())
                     {
                         b.d.testi = true;
                         eiti(Prisijungimas, true);
                     }
                     else
                         eiti(dabar == Informacija ? Perziura : Mokejimas, true);
                 });
    if (dabar == Perziura)
        mygtukas(k, "Keisti laikotarpį", [this] { atgal(); }, "nuoroda");
    mygtukas(
        k, "Keisti transportą",
        [this] {
            b.kelias.clear();
            eiti(Katalogas);
        },
        "nuoroda");
}
