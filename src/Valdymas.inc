#include <QProgressBar>
#include <QDialogButtonBox>
namespace
{
QString autoId(QJsonObject r)
{
    return r["transporto_id"].toVariant().toString();
}
QString klientasId(QJsonObject r)
{
    return r["kliento_id"].toString();
}
using Atverti = std::function<void(QJsonObject)>;
// Objekta saugau prie eilutes, kad po rikiavimo atsidarytu teisingas irasas.
QTableWidget *lentele(QBoxLayout *l, QStringList antrastes, Atverti fn)
{
    auto t = new QTableWidget(0, antrastes.size());
    l->addWidget(t);
    t->setHorizontalHeaderLabels(antrastes);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(43);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setMinimumSectionSize(85);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setShowGrid(false);
    t->setMinimumHeight(300);
    t->setCursor(Qt::PointingHandCursor);
    auto rodyti = [=](int i, int j) {
        auto w = t->item(i, j);
        if (w && w->data(Qt::UserRole).isValid())
            fn(w->data(Qt::UserRole).toJsonObject());
    };
    QObject::connect(t, &QTableWidget::cellClicked, t, rodyti);
    auto enter = new QShortcut(QKeySequence(Qt::Key_Return), t);
    enter->setContext(Qt::WidgetShortcut);
    QObject::connect(enter, &QShortcut::activated, t, [=] { rodyti(t->currentRow(), t->currentColumn()); });
    return t;
}
void irasyti(QTableWidget *t, QJsonObject o, QStringList laukai)
{
    int i = t->rowCount();
    t->insertRow(i);
    int j = 0;
    for (auto s : laukai)
    {
        auto w = new QTableWidgetItem(s);
        w->setToolTip(s);
        w->setData(Qt::UserRole, o);
        t->setItem(i, j++, w);
    }
}
void baigti(QTableWidget *t)
{
    if (!t->rowCount())
    {
        t->hide();
        tekstas(static_cast<QBoxLayout *>(t->parentWidget()->layout()), "Įrašų nerasta.");
        return;
    }
    t->horizontalHeader()->setSortIndicator(-1, Qt::AscendingOrder);
    t->setSortingEnabled(true);
    t->setFixedHeight(46 + 43 * qMin(10, t->rowCount()));
}
void juosta(QBoxLayout *l, QString s, double n, double viso, QString verte)
{
    auto h = eile(l);
    tekstas(h, s)->setMinimumWidth(118);
    auto w = new QProgressBar;
    w->setTextVisible(false);
    w->setFixedHeight(10);
    w->setStyleSheet("QProgressBar{background:#DEE1DC;border:none;border-radius:4px}QProgressBar::chunk{"
                     "background:#0B5A66;border-radius:4px}");
    w->setValue(viso > 0 ? qRound(n * 100 / viso) : 0);
    h->addWidget(w, 1);
    tekstas(h, verte)->setMinimumWidth(85);
}
} // namespace
// Administratorius naudoja tuos pacius irasus kaip ir klientas, bet mato visas rezervacijas.
void PagrindinisLangas::administruoti()
{
    auto l = turinys;
    auto atn = [this] { eiti(dabar); };
    QStringList skyriai = {"Apžvalga",
                           "Rezervacijos",
                           "Transportas",
                           "Klientai",
                           "Ataskaitos",
                           "Kliento profilis",
                           "Rezervacijos informacija",
                           "Transporto informacija"};
    tekstas(l, skyriai.at(dabar - Apzvalga), "titulas");
    if (dabar == Ataskaitos)
    {
        auto &f = b.ataskaita;
        auto h = eile(l);
        datos(h, f.nuo, f.iki, {}, false);
        mygtukas(h, "Rodyti", atn);
        h->addStretch();
        auto a = sistema.ataskaita(iso(f.nuo), iso(f.iki));
        if (klaida())
            return;
        auto row = eile(l);
        for (QString k : QStringList{"visos", "neatsauktos", "atsauktos", "suma"})
        {
            auto v = kortele(row);
            tekstas(v, k == "visos"         ? "Visos"
                       : k == "neatsauktos" ? "Neatšauktos"
                       : k == "atsauktos"   ? "Atšauktos"
                                            : "Nuomos suma");
            tekstas(v, k == "suma" ? eur(sistema.skaicius(a[k])) : QString::number(a[k].toInt()), "h");
        }
        auto v = kortele(l);
        tekstas(v, "Užimtumas dienomis", "h");
        for (auto x : a["uzimtumas"].toArray())
        {
            auto t = x.toObject();
            int n = t["dienos"].toInt();
            juosta(v, t["transportas"].toString(), n, f.nuo.daysTo(f.iki), QString::number(n));
        }
        if (a["uzimtumas"].toArray().isEmpty())
            tekstas(v, "Šiuo laikotarpiu nuomų nėra.");
        return;
    }
    nuomos = sistema.rezervacijos(true);
    if (klaida())
        return;
    autoVisi = sistema.transportas(true);
    if (klaida())
        return;
    zmones = sistema.klientai();
    if (klaida())
        return;
    auto klientas = [this](QJsonObject k) {
        b.klientas = k;
        eiti(KlientasInfo, true);
    };
    auto masina = [this](QJsonObject t) {
        b.autoInfo = t;
        eiti(AutoInfo, true);
    };
    auto atverti = [this](QJsonObject r) {
        b.irasas = r;
        eiti(RezInfo, true);
    };
    QStringList bukles = {"Visos būsenos", "Laisvas", "Išnuomotas", "Išjungtas"};
    QMap<QString, int> uzimta;
    int kiek[6] = {};
    QMap<QString, double> sumos;
    for (auto x : nuomos)
    {
        auto r = x.toObject();
        int i = busenos.indexOf(statusas(r));
        if (i < 1)
            continue;
        kiek[i]++;
        if (i == 1 || (i == 5 && nuo(r) <= siandien()))
            uzimta[autoId(r)] = 1;
        if (i != 4)
            sumos[iso(nuo(r)).left(7)] += sistema.skaicius(r["suma"]);
    }
    auto bukle = [&](QJsonObject t) { return !t["aktyvus"].toBool() ? 3 : uzimta.value(id(t)) ? 2 : 1; };
    if (dabar == Apzvalga)
    {
        int laisva = 0, naudojama = 0;
        for (auto x : autoVisi)
        {
            int i = bukle(x.toObject());
            laisva += i == 1;
            naudojama += i == 2;
        }
        auto h = eile(l);
        auto rodiklis = [&](QString s, int n, Puslapis p, int i = 0) {
            auto w = mygtukas(
                h, s + "\n" + QString::number(n),
                [=] {
                    if (p == Parkas)
                    {
                        b.parkas = {};
                        b.parkas.busena = i;
                    }
                    if (p == Klientai)
                        b.klientai = {};
                    if (p == Rezervacijos)
                    {
                        b.rez = {};
                        b.rez.nuo = siandien();
                        b.rez.iki = siandien().addDays(14);
                        b.rez.busena = i;
                    }
                    eiti(p, true);
                },
                "nuoroda");
            w->setMinimumHeight(72);
        };
        rodiklis("Klientai", zmones.size(), Klientai);
        rodiklis("Transportas", autoVisi.size(), Parkas);
        rodiklis("Laisvi", laisva, Parkas, 1);
        rodiklis("Išnuomoti", naudojama, Parkas, 2);
        h = eile(l);
        for (int i = 1; i <= 5; i++)
            rodiklis(QStringList{"", "Vykdomos", "Būsimos", "Baigtos", "Atšauktos", "Sustabdytos"}[i], kiek[i], Rezervacijos,
                     i);
        auto v = kortele(l);
        tekstas(v, "Nuomos suma pagal pradžios mėnesį", "h");
        while (sumos.size() > 5)
            sumos.remove(sumos.firstKey());
        double maxSuma = 0;
        for (double n : sumos)
            maxSuma = qMax(n, maxSuma);
        for (auto i = sumos.begin(); i != sumos.end(); ++i)
            juosta(v, i.key(), i.value(), maxSuma, eur(i.value()));
        if (sumos.isEmpty())
            tekstas(v, "Neatšauktų rezervacijų nėra.");
        tekstas(l, "Naujausios rezervacijos", "h");
    }
    if (dabar == RezInfo)
    {
        auto r = rasti(nuomos, id(b.irasas));
        if (r.isEmpty())
        {
            tekstas(l, "Rezervacija nerasta.");
            return;
        }
        auto k = rasti(zmones, klientasId(r)), t = rasti(autoVisi, autoId(r));
        auto v = kortele(l);
        tekstas(v, "Nr. " + id(r) + "   ·   " + statusas(r), "h");
        marsrutas(v, nuo(r), iki(r));
        tekstas(v, eur(sistema.skaicius(r["suma"])) + "    ·    " + imoka(r));
        if (!k.isEmpty())
            mygtukas(
                v, k["vardas"].toString() + "    ·    " + k["email"].toString(), [=] { klientas(k); },
                "nuoroda");
        else
            tekstas(v, "Kliento profilis nepasiekiamas.");
        if (!t.isEmpty())
            mygtukas(v, vardas(t), [=] { masina(t); }, "nuoroda");
        else
            tekstas(v, vardas(r["transportas"].toObject()));
        auto s = statusas(r);
        if (s == "Būsima" || s == "Vykdoma" || s == "Sustabdyta")
            mygtukas(eile(v), s == "Sustabdyta" ? "Atnaujinti rezervaciją" : "Sustabdyti rezervaciją",
                     [=]{ stabdyti(r); }, "nuoroda");
        if (nuo(r) > siandien() && s != "Atšaukta")
            mygtukas(eile(v), "Atšaukti rezervaciją", [=] { atsaukti(r); });
        return;
    }
    if (dabar == Parkas)
    {
        auto &f = b.parkas;
        auto h = eile(l);
        ieskoti(h, f.tekstas, atn);
        mygtukas(h, "Pridėti transportą", [this] { redaguoti({}); });
        h = eile(l);
        sarasas(h, QStringList{"Visos kategorijos"} + rusys, f.tipas, atn);
        sarasas(h, bukles, f.busena, atn);
        h->addStretch();
        tekstas(l, "Pasirinkite eilutę, kad peržiūrėtumėte arba redaguotumėte transportą.");
        auto t = lentele(l, {"Transportas", "Kategorija", "Kaina / para", "Šiandien"}, masina);
        for (auto x : autoVisi)
        {
            auto o = x.toObject();
            int i = tipai.indexOf(o["tipas"].toString()), j = bukle(o);
            if ((f.tipas && i + 1 != f.tipas) || (f.busena && f.busena != j) ||
                !vardas(o).contains(f.tekstas.trimmed(), Qt::CaseInsensitive))
                continue;
            irasyti(t, o, {vardas(o), rusys.value(i), eur(sistema.skaicius(o["kaina_parai"])), bukles[j]});
        }
        baigti(t);
        return;
    }
    if (dabar == Klientai)
    {
        auto &f = b.klientai;
        auto h = eile(l);
        ieskoti(h, f.tekstas, atn);
        sarasas(h, {"Visi klientai", "Su rezervacijomis", "Be rezervacijų", "Nuomojasi dabar"}, f.busena,
                atn);
        tekstas(l, "Pasirinkite klientą, kad atidarytumėte jo nuomos istoriją.");
        auto t = lentele(l, {"Vardas", "El. paštas", "Rezervacijos", "Dabar nuomojasi"}, klientas);
        for (auto x : zmones)
        {
            auto k = x.toObject();
            QString s = k["vardas"].toString(), p = k["email"].toString();
            if (!(s + " " + p).contains(f.tekstas.trimmed(), Qt::CaseInsensitive))
                continue;
            int n = 0;
            QStringList autoDabar;
            for (auto y : nuomos)
            {
                auto r = y.toObject();
                if (klientasId(r) != id(k))
                    continue;
                n++;
                if (statusas(r) == "Vykdoma")
                    autoDabar << vardas(r["transportas"].toObject());
            }
            if ((f.busena == 1 && !n) || (f.busena == 2 && n) || (f.busena == 3 && autoDabar.isEmpty()))
                continue;
            irasyti(t, k, {s, p, QString::number(n), autoDabar.isEmpty() ? "–" : autoDabar.join(", ")});
        }
        baigti(t);
        return;
    }
    if (dabar == AutoInfo)
    {
        auto o = rasti(autoVisi, id(b.autoInfo));
        if (o.isEmpty())
        {
            tekstas(l, "Transportas nerastas.");
            return;
        }
        auto v = kortele(l);
        tekstas(v, vardas(o) + "   ·   " + bukles[bukle(o)], "h");
        tekstas(v, savybes(o) + "    ·    " + eur(sistema.skaicius(o["kaina_parai"])) + " / para");
        mygtukas(eile(v), "Redaguoti", [=] { redaguoti(o); });
    }
    if (dabar == KlientasInfo)
    {
        auto k = b.klientas;
        auto v = kortele(l);
        tekstas(v, k["vardas"].toString() + "    ·    " + k["email"].toString(), "h");
        double suma = 0;
        int n = 0;
        for (auto x : nuomos)
        {
            auto r = x.toObject();
            if (klientasId(r) != id(k))
                continue;
            n++;
            auto s = statusas(r);
            if (s != "Atšaukta")
                suma += sistema.skaicius(r["suma"]);
            if (s == "Vykdoma" || s == "Būsima" || s == "Sustabdyta")
                tekstas(v,
                        s + "   ·   " + vardas(r["transportas"].toObject()) + "   " + iso(nuo(r)) + " – " +
                            iso(iki(r)),
                        "etikete");
        }
        tekstas(v, QString("Rezervacijų – %1   ·   Nuomos suma be atšauktų – ").arg(n) + eur(suma));
        tekstas(l, "Visa istorija", "h");
    }
    auto &f = b.rez;
    if (dabar == Rezervacijos)
    {
        auto h = eile(l);
        ieskoti(h, f.tekstas, atn);
        sarasas(h, busenos, f.busena, atn);
        mygtukas(
            h, f.juosta ? "Lentelė" : "Laiko juosta",
            [this] {
                b.rez.juosta = !b.rez.juosta;
                eiti(dabar);
            },
            "nuoroda");
        h = eile(l);
        if (f.juosta)
        {
            auto slinkti = [this](int n) {
                b.juostosPradzia = b.juostosPradzia.addDays(n);
                eiti(dabar);
            };
            mygtukas(h, "‹ 14 d.", [=] { slinkti(-14); }, "nuoroda");
            tekstas(h, iso(b.juostosPradzia) + " – " + iso(b.juostosPradzia.addDays(13)));
            mygtukas(h, "14 d. ›", [=] { slinkti(14); }, "nuoroda");
            tekstas(l, "Žalia – vykdoma, geltona – būsima, pilka – baigta, oranžinė – sustabdyta. Atšauktos vietos neužima.");
        }
        else
        {
            jungiklis(h, "Laikotarpis", f.datos, atn);
            if (f.datos)
                datos(h, f.nuo, f.iki, atn, false);
        }
        h->addStretch();
        tekstas(l, "Ieškokite pagal klientą, transportą arba numerį. Pasirinkite rezervaciją informacijai "
                   "peržiūrėti.");
    }
    bool grafikas = dabar == Rezervacijos && f.juosta;
    QStringList stulpeliai = {"Transportas"};
    for (int i = 0; i < 14; i++)
        stulpeliai << b.juostosPradzia.addDays(i).toString("dd");
    auto t = lentele(l,
                     grafikas ? stulpeliai
                              : QStringList{"Nr.", "Klientas", "Transportas", "Nuo", "Iki", "Suma", "Būsena"},
                     atverti);
    QMap<QString, int> eilutes;
    if (grafikas)
    {
        t->horizontalHeader()->setMinimumSectionSize(30);
        t->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
        t->setColumnWidth(0, 174);
        for (auto x : autoVisi)
        {
            auto o = x.toObject();
            int i = t->rowCount();
            eilutes[id(o)] = i;
            t->insertRow(i);
            t->setItem(i, 0, new QTableWidgetItem(vardas(o)));
        }
        t->setFixedHeight(60 + 43 * qBound(1, t->rowCount(), 10));
    }
    for (auto x : nuomos)
    {
        auto r = x.toObject();
        auto k = rasti(zmones, klientasId(r));
        QString s = statusas(r), a = vardas(r["transportas"].toObject()), p = k["vardas"].toString();
        if (dabar == KlientasInfo && klientasId(r) != id(b.klientas))
            continue;
        if (dabar == AutoInfo && autoId(r) != id(b.autoInfo))
            continue;
        if (dabar == Rezervacijos)
        {
            if (f.busena && busenos[f.busena] != s)
                continue;
            if (!(p + " " + k["email"].toString() + " " + a + " #" + id(r))
                     .contains(f.tekstas.trimmed(), Qt::CaseInsensitive))
                continue;
            if (!grafikas && f.datos && (iki(r) <= f.nuo || nuo(r) >= f.iki))
                continue;
        }
        if (grafikas)
        {
            // Grazinimo diena jau laisva, todel jos neitraukiu i juosta.
            int i = eilutes.value(autoId(r), -1), pr = qMax(0, int(b.juostosPradzia.daysTo(nuo(r)))),
                gal = qMin(14, int(b.juostosPradzia.daysTo(iki(r))));
            if (i < 0 || pr >= gal || s == "Atšaukta")
                continue;
            auto w = new QTableWidgetItem("#" + id(r));
            w->setToolTip(p + " · " + s + " · " + iso(nuo(r)) + " – " + iso(iki(r)));
            w->setData(Qt::UserRole, r);
            w->setBackground(QColor(s == "Sustabdyta" ? "#FFAF80" : s == "Būsima" ? "#F5C400" : s == "Vykdoma" ? "#A4DFCD" : "#DEE1DC"));
            t->setItem(i, pr + 1, w);
            if (gal - pr > 1)
                t->setSpan(i, pr + 1, 1, gal - pr);
        }
        else
        {
            irasyti(t, r, {id(r), p, a, iso(nuo(r)), iso(iki(r)), eur(sistema.skaicius(r["suma"])), s});
            if (dabar == Apzvalga && t->rowCount() == 5)
                break;
        }
    }
    if (!grafikas)
        baigti(t);
}
// Naujam transportui id nera. Isjungus lieka ankstesniu nuomu istorija.
void PagrindinisLangas::redaguoti(QJsonObject t)
{
    bool naujas = t.isEmpty();
    if (!sistema.admin())
        return;
    QDialog langas(this);
    langas.setWindowTitle(naujas ? "Pridėti transportą" : "Redaguoti transportą");
    langas.setWindowFlag(Qt::FramelessWindowHint);
    langas.setGeometry(QRect(mapToGlobal(QPoint(width() - 410, 0)), QSize(410, height())));
    QFormLayout forma(&langas);
    forma.setContentsMargins(22, 24, 22, 20);
    forma.setSpacing(12);
    auto title = new QLabel(langas.windowTitle());
    title->setObjectName("h");
    forma.addRow(title);
    QComboBox *tp = new QComboBox;
    for (int i = 0; i < 4; i++)
        tp->addItem(rusys[i], tipai[i]);
    QLineEdit marke(t["marke"].toString()), modelis(t["modelis"].toString());
    marke.setMaxLength(120);
    modelis.setMaxLength(120);
    QDoubleSpinBox para;
    para.setRange(0.01, 99999999.99);
    para.setDecimals(2);
    para.setValue(naujas ? 10 : sistema.skaicius(t["kaina_parai"]));
    QSpinBox vietos, kubatura, baterija;
    vietos.setRange(1, 100);
    vietos.setValue(t["vietos"].toInt(5));
    kubatura.setRange(1, 10000);
    kubatura.setValue(t["kubatura"].toInt(500));
    baterija.setRange(1, 1000);
    baterija.setValue(t["baterija_kwh"].toInt(60));
    QCheckBox elektrinis, aktyvus;
    elektrinis.setChecked(t["elektrinis"].toBool());
    aktyvus.setChecked(naujas || t["aktyvus"].toBool());
    if (!naujas)
    {
        tp->setCurrentIndex(tp->findData(t["tipas"].toString()));
        tp->setEnabled(false);
    }
    forma.addRow("Tipas", tp);
    forma.addRow("Markė", &marke);
    forma.addRow("Modelis", &modelis);
    forma.addRow("Kaina už parą (€)", &para);
    forma.addRow("Vietos", &vietos);
    forma.addRow("Kubatūra (cm³)", &kubatura);
    forma.addRow("Baterija (kWh)", &baterija);
    forma.addRow("Elektrinis dviratis", &elektrinis);
    forma.addRow("Aktyvus", &aktyvus);
    auto keistiLaukus = [&] {
        QString s = tp->currentData().toString();
        vietos.setEnabled(s == "automobilis" || s == "elektromobilis");
        kubatura.setEnabled(s == "motociklas");
        baterija.setEnabled(s == "elektromobilis");
        elektrinis.setEnabled(s == "dviratis");
        forma.setRowVisible(&vietos, vietos.isEnabled());
        forma.setRowVisible(&baterija, baterija.isEnabled());
        forma.setRowVisible(&kubatura, kubatura.isEnabled());
        forma.setRowVisible(&elektrinis, elektrinis.isEnabled());
    };
    connect(tp, &QComboBox::currentIndexChanged, &langas, keistiLaukus);
    keistiLaukus();
    QDialogButtonBox mygtukai(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    mygtukai.button(QDialogButtonBox::Save)->setText("Išsaugoti");
    mygtukai.button(QDialogButtonBox::Cancel)->setText("Atšaukti");
    forma.addRow(&mygtukai);
    connect(&mygtukai, &QDialogButtonBox::rejected, &langas, &QDialog::reject);
    connect(&mygtukai, &QDialogButtonBox::accepted, &langas, [&] {
        if (marke.text().trimmed().isEmpty() || modelis.text().trimmed().isEmpty())
        {
            QMessageBox::warning(&langas, "Klaida", "Įveskite markę ir modelį");
            return;
        }
        QString s = tp->currentData().toString();
        QJsonValue n(QJsonValue::Null);
        QJsonObject duomenys{
            {"p_id", naujas ? n : QJsonValue(id(t))},
            {"p_tipas", s},
            {"p_marke", marke.text()},
            {"p_modelis", modelis.text()},
            {"p_kaina", para.value()},
            {"p_aktyvus", aktyvus.isChecked()},
            {"p_vietos", vietos.isEnabled() ? QJsonValue(vietos.value()) : n},
            {"p_kubatura", kubatura.isEnabled() ? QJsonValue(kubatura.value()) : n},
            {"p_baterija", baterija.isEnabled() ? QJsonValue(baterija.value()) : n},
            {"p_elektrinis", elektrinis.isEnabled() ? QJsonValue(elektrinis.isChecked()) : n}};
        if (!sistema.saugotiTransporta(duomenys))
        {
            QMessageBox::warning(&langas, "Klaida", sistema.klaida());
            return;
        }
        langas.accept();
    });
    if (langas.exec() == QDialog::Accepted)
    {
        eiti(dabar);
    }
    else if (!sistema.naudotojas())
    {
        valyti();
        eiti(Prisijungimas);
    }
}
