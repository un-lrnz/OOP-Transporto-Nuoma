// Registracijai papildomai reikia tik vardo. Role gaunama prisijungus.
void PagrindinisLangas::forma()
{
    auto h = eile(turinys);
    h->setSpacing(32);
    auto kaire = kortele(h, "hero");
    auto v = kortele(h);
    kaire->setContentsMargins(32, 32, 32, 32);
    v->setContentsMargins(36, 28, 36, 28);
    tekstas(kaire, "●────○  Nuoma", "logo");
    kaire->addStretch();
    tekstas(kaire, "Jūsų kelionė prasideda čia.", "titulas");
    piesinys(kaire, "automobilis", 320);
    kaire->addStretch();
    bool naujas = dabar == Registracija;
    v->addStretch();
    tekstas(v, naujas ? "Sukurti paskyrą" : "Prisijungti", "titulas");
    auto klaidos = tekstas(v, "", "klaida");
    klaidos->hide();
    QLineEdit *vardas = nullptr;
    if (naujas)
    {
        tekstas(v, "Vardas");
        vardas = laukas(v, "Jūsų vardas");
        vardas->setMaxLength(120);
    }
    tekstas(v, "El. paštas");
    auto pastas = laukas(v, "vardas@pastas.lt", b.pastas);
    tekstas(v, "Slaptažodis");
    auto sl = laukas(v, naujas ? "Bent 8 simboliai" : "Įveskite slaptažodį");
    sl->setEchoMode(QLineEdit::Password);
    auto siusti = mygtukas(v, naujas ? "Registruotis" : "Prisijungti", [=] {
        if (dirba)
            return;
        b.pastas = pastas->text().trimmed();
        klaidos->show();
        if (naujas && vardas->text().trimmed().isEmpty())
        {
            klaidos->setText("Įveskite vardą.");
            return;
        }
        if (!b.pastas.contains('@') || sl->text().isEmpty() || (naujas && sl->text().size() < 8))
        {
            klaidos->setText(naujas ? "Patikrinkite el. paštą ir įveskite bent 8 simbolių slaptažodį."
                                    : "Įveskite el. paštą ir slaptažodį.");
            return;
        }
        dirba = true;
        pranesti("Jungiamasi…");
        bool gerai = naujas ? sistema.registruotis(vardas->text(), b.pastas, sl->text())
                            : sistema.prisijungti(b.pastas, sl->text());
        sl->clear();
        dirba = false;
        zinute->hide();
        if (!gerai)
        {
            klaidos->setText(
                naujas
                    ? "Registracija nepavyko. Patikrinkite duomenis arba bandykite vėliau."
                    : "Prisijungti nepavyko. Patikrinkite el. paštą, slaptažodį ir ar paskyra patvirtinta.");
            return;
        }
        if (naujas)
        {
            eiti(Prisijungimas);
            pranesti("Patikrinkite el. paštą ir patvirtinkite registraciją.");
            return;
        }
        b.kelias.clear();
        if (sistema.admin())
        {
            valyti();
            eiti(Apzvalga);
        }
        else if (b.d.testi)
        {
            b.d.testi = false;
            b.kelias = {Katalogas, Informacija};
            eiti(Perziura);
        }
        else
            eiti(Pradzia);
    });
    connect(sl, &QLineEdit::returnPressed, siusti, &QPushButton::click);
    mygtukas(
        v, naujas ? "Jau turiu paskyrą" : "Sukurti paskyrą",
        [=] {
            b.pastas = pastas->text();
            eiti(naujas ? Prisijungimas : Registracija);
        },
        "nuoroda");
    mygtukas(
        v, "Peržiūrėti transportą neprisijungus",
        [this] {
            b.kelias.clear();
            b.d.testi = false;
            eiti(Katalogas);
        },
        "nuoroda");
    v->addStretch();
    (vardas ? vardas : pastas)->setFocus();
}
