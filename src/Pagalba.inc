#include <QPlainTextEdit>

void PagrindinisLangas::laiskai()
{
    if (dabar == Pagalba)
    {
        tekstas(turinys, "Pagalba", "titulas");
        auto v = kortele(turinys);
        tekstas(v, "Kas nutiko?", "h");
        tekstas(v, "Aprašykite problemą. Jei ji susijusi su rezervacija, nurodykite jos numerį.");
        tekstas(v, "Nerašykite slaptažodžių ar kortelės duomenų.", "smulkus");
        auto laukas = new QPlainTextEdit;
        laukas->setAccessibleName("Problemos aprašymas");
        laukas->setPlaceholderText("Čia įrašykite žinutę administratoriui…");
        laukas->setMinimumHeight(160);
        laukas->setStyleSheet("background:white;border:1px solid #C9D3D0;border-radius:8px;padding:12px");
        v->addWidget(laukas);
        auto h = eile(v);
        auto kiek = tekstas(h, "0 / 2000");
        h->addStretch();
        auto siusti = new QPushButton("Siųsti");
        h->addWidget(siusti);
        siusti->setEnabled(false);
        connect(laukas, &QPlainTextEdit::textChanged, laukas, [=] {
            auto s = laukas->toPlainText();
            kiek->setText(QString("%1 / 2000").arg(s.size()));
            siusti->setEnabled(!s.trimmed().isEmpty() && s.size() <= 2000);
        });
        connect(siusti, &QPushButton::clicked, this, [=] {
            if (dirba) return;
            dirba = true;
            siusti->setEnabled(false);
            laukas->setReadOnly(true);
            bool ok = sistema.siustiPagalba(laukas->toPlainText());
            dirba = false;
            laukas->setReadOnly(false);
            if (ok) laukas->clear();
            else siusti->setEnabled(true);
            pranesti(ok ? "Žinutė išsiųsta administratoriui." : "Nepavyko išsiųsti. Patikrinkite ryšį ir sesiją.");
        });
        return;
    }
    // Prie kiekvienos zinutes surandu siunteja pagal jo id.
    auto h = eile(turinys);
    tekstas(h, "Pranešimai", "titulas");
    h->addStretch();
    mygtukas(h, "Atnaujinti", [this]{ eiti(Pranesimai); });
    auto laiskai = sistema.pranesimai();
    if (klaida()) return;
    if (laiskai.isEmpty())
    {
        tekstas(turinys, "Pagalbos užklausų dar nėra.");
        return;
    }
    auto klientai = sistema.klientai();
    if (klaida()) return;
    for (auto x : laiskai)
    {
        auto z = x.toObject();
        auto k = rasti(klientai, z["klientas"].toString());
        auto v = kortele(turinys);
        tekstas(v, k["vardas"].toString("Klientas") + "   ·   " + k["email"].toString(), "h");
        auto laikas = QDateTime::fromString(z["laikas"].toString(), Qt::ISODate).toLocalTime();
        tekstas(v, "Nr. " + id(z) + "   ·   " + laikas.toString("yyyy-MM-dd HH:mm"), "smulkus");
        auto zinute = tekstas(v, z["zinute"].toString());
        zinute->setTextInteractionFlags(Qt::TextSelectableByMouse);
        zinute->setMinimumWidth(0);
    }
}

// Sustabdymas nepanaikina rezervacijos ir nekeicia kainos.
void PagrindinisLangas::stabdyti(QJsonObject r)
{
    if (dirba || !sistema.admin()) return;
    bool stabdyti = statusas(r) != "Sustabdyta";
    QDialog langas(this);
    langas.setWindowTitle("Rezervacija Nr. " + id(r));
    auto v = new QVBoxLayout(&langas);
    tekstas(v, vardas(r["transportas"].toObject()), "h");
    tekstas(v, stabdyti ? "Klientas matys sustabdymą. Datos liks užimtos, kaina nesikeis."
                        : "Rezervacija vėl galios pagal pradines datas.");
    auto h = eile(v);
    mygtukas(h, "Grįžti", [&]{ langas.reject(); }, "nuoroda")->setDefault(true);
    mygtukas(h, stabdyti ? "Sustabdyti" : "Atnaujinti", [&]{ langas.accept(); });
    if (langas.exec() != QDialog::Accepted) return;
    dirba = true;
    bool ok = sistema.sustabdyti(id(r).toLongLong(), stabdyti);
    dirba = false;
    eiti(RezInfo);
    pranesti(!ok ? "Būsena nepakeista. Patikrinkite rezervaciją." :
             stabdyti ? "Rezervacija sustabdyta." : "Rezervacija atnaujinta.");
}
