#include "PagrindinisLangas.hpp"

namespace
{
using Veiksmas = std::function<void()>;
QDate siandien()
{
    auto d = QDateTime::currentDateTimeUtc().toTimeZone(QTimeZone("Europe/Vilnius")).date();
    return d.isValid() ? d : QDate::currentDate();
}
QString iso(QDate d)
{
    return d.toString(Qt::ISODate);
}
QString eur(double k)
{
    return QString::number(k, 'f', 2).replace('.', ',') + " €";
}
QString id(QJsonObject t)
{
    return t["id"].toVariant().toString();
}
QString vardas(QJsonObject t)
{
    return t["marke"].toString() + " " + t["modelis"].toString();
}
QStringList tipai = {"automobilis", "elektromobilis", "motociklas", "dviratis"};
QStringList rusys = {"Automobilis", "Elektromobilis", "Motociklas", "Dviratis"};
QStringList busenos = {"Visos", "Vykdoma", "Būsima", "Baigta", "Atšaukta", "Sustabdyta"};
QString statusas(QJsonObject r)
{
    auto s = NuomosSistema::busena(r, iso(siandien()));
    if ((s == "Vykdoma" || s == "Busima") && r["sustabdyta"].toBool()) return "Sustabdyta";
    return s == "Busima" ? "Būsima" : s == "Atsaukta" ? "Atšaukta" : s;
}
QLabel *tekstas(QBoxLayout *l, QString s, QString stilius = "")
{
    auto w = new QLabel(s);
    w->setTextFormat(Qt::PlainText);
    w->setObjectName(stilius);
    w->setWordWrap(true);
    l->addWidget(w);
    return w;
}
QPushButton *mygtukas(QBoxLayout *l, QString s, Veiksmas fn, QString stilius = "")
{
    auto w = new QPushButton(s);
    w->setObjectName(stilius);
    w->setCursor(Qt::PointingHandCursor);
    QObject::connect(w, &QPushButton::clicked, w, [fn] { fn(); });
    l->addWidget(w);
    return w;
}
QHBoxLayout *eile(QBoxLayout *l)
{
    auto h = new QHBoxLayout;
    h->setSpacing(12);
    l->addLayout(h);
    return h;
}
QVBoxLayout *kortele(QBoxLayout *l, QString stilius = "kortele")
{
    auto w = new QFrame;
    w->setObjectName(stilius);
    auto v = new QVBoxLayout(w);
    v->setContentsMargins(20, 20, 20, 20);
    v->setSpacing(12);
    l->addWidget(w, 1);
    return v;
}
QLineEdit *laukas(QBoxLayout *l, QString s, QString reiksme = {})
{
    auto w = new QLineEdit(reiksme);
    w->setPlaceholderText(s);
    w->setAccessibleName(s);
    w->setClearButtonEnabled(true);
    l->addWidget(w);
    return w;
}
QComboBox *sarasas(QBoxLayout *l, QStringList s, int &i, Veiksmas fn)
{
    auto w = new QComboBox;
    w->addItems(s);
    w->setCurrentIndex(i);
    l->addWidget(w);
    QObject::connect(w, &QComboBox::activated, w, [&i, fn](int n) {
        i = n;
        fn();
    });
    return w;
}
} // namespace
PagrindinisLangas::PagrindinisLangas(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("Transporto nuoma");
    resize(1280, 800);
    setMinimumSize(820, 560);
    QLocale::setDefault(QLocale(QLocale::Lithuanian, QLocale::Lithuania));
    auto h = new QHBoxLayout(this);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    sonas = new QWidget;
    h->addWidget(sonas);
    puslapiai = new QStackedWidget;
    h->addWidget(puslapiai, 1);
    zinute = new QLabel(this);
    zinute->setObjectName("zinute");
    zinute->setTextFormat(Qt::PlainText);
    zinute->hide();
    laikmatis.setSingleShot(true);
    connect(&laikmatis, &QTimer::timeout, zinute, &QLabel::hide);
    valyti();
    eiti(Prisijungimas);
}
void PagrindinisLangas::valyti()
{
    b = Busena{};
    b.juostosPradzia = siandien();
    autoVisi = {};
    laisvi = {};
    nuomos = {};
    zmones = {};
    b.d.nuo = b.rez.nuo = siandien();
    b.d.iki = siandien().addDays(1);
    b.rez.iki = siandien().addDays(7);
    b.ataskaita.nuo = siandien().addMonths(-1);
    b.ataskaita.iki = siandien().addMonths(1);
}
void PagrindinisLangas::pranesti(QString s)
{
    zinute->setText(s);
    zinute->adjustSize();
    zinute->move(qMax(0, (width() - zinute->width()) / 2), 16);
    zinute->show();
    zinute->raise();
    laikmatis.start(3500);
}
bool PagrindinisLangas::klaida()
{
    if (sistema.klaida().isEmpty())
        return false;
    tekstas(turinys, "Nepavyko gauti duomenų. Patikrinkite interneto ryšį ir bandykite dar kartą.", "klaida");
    mygtukas(turinys, "Bandyti dar kartą", [this] { eiti(dabar); });
    return true;
}
void PagrindinisLangas::resizeEvent(QResizeEvent *ev)
{
    QWidget::resizeEvent(ev);
    if (sonas->width() != (width() < 1150 ? 88 : 224))
        meniu();
}
void PagrindinisLangas::meniu()
{
    auto h = static_cast<QHBoxLayout *>(layout());
    h->removeWidget(sonas);
    sonas->hide();
    sonas->deleteLater();
    sonas = new QFrame;
    sonas->setObjectName("sonas");
    h->insertWidget(0, sonas);
    bool siauras = width() < 1150;
    sonas->setFixedWidth(siauras ? 88 : 224);
    if (dabar <= Registracija)
    {
        sonas->hide();
        return;
    }
    auto l = new QVBoxLayout(sonas);
    l->setContentsMargins(10, 26, 10, 20);
    l->setSpacing(8);
    tekstas(l, siauras ? "●─○" : "●──○  Nuoma", "logo")->setAlignment(Qt::AlignCenter);
    l->addSpacing(24);
    auto punktas = [&](Puslapis p, QString s, QString ikona, bool iseiti = false) {
        bool aktyvus =
            p == dabar ||
            ((dabar >= KlientasInfo || dabar == Informacija || dabar == Perziura || dabar == Mokejimas) &&
             !b.kelias.isEmpty() && b.kelias.lastIndexOf(p) >= 0 && p != Apzvalga);
        auto w = mygtukas(
            l, siauras ? "" : s,
            [=] {
                if (dirba)
                    return;
                if (iseiti)
                {
                    sistema.atsijungti();
                    valyti();
                }
                b.kelias.clear();
                b.d.testi = false;
                eiti(p);
            },
            aktyvus ? "aktyvus" : "meniu");
        w->setIcon(QIcon(":/icons/" + ikona + ".svg"));
        w->setIconSize(QSize(21, 21));
        w->setAccessibleName(s);
        w->setToolTip(s);
        if (siauras)
            w->setStyleSheet("text-align:center;padding:10px;");
    };
    if (sistema.admin())
    {
        punktas(Apzvalga, "Apžvalga", "layout-dashboard");
        punktas(Rezervacijos, "Rezervacijos", "calendar-days");
        punktas(Parkas, "Transportas", "car-front");
        punktas(Klientai, "Klientai", "users-round");
        punktas(Ataskaitos, "Ataskaitos", "chart-column-big");
        punktas(Pranesimai, "Pranešimai", "laiskas");
    }
    else
    {
        if (sistema.naudotojas())
            punktas(Pradzia, "Pradžia", "house");
        punktas(Katalogas, "Transportas", "car-front");
        if (sistema.naudotojas())
        {
            punktas(Mano, "Mano rezervacijos", "calendar-days");
            punktas(Profilis, "Profilis", "user-round");
            punktas(Pagalba, "Pagalba", "laiskas");
        }
    }
    l->addStretch();
    if (sistema.naudotojas())
        punktas(Prisijungimas, "Atsijungti", "log-out", true);
    else
        punktas(Prisijungimas, "Prisijungti", "log-in");
}
void PagrindinisLangas::atgal()
{
    if (dirba || b.kelias.isEmpty())
        return;
    auto p = b.kelias.takeLast();
    auto o = b.ankstesni.take(b.kelias.size());
    if (p == RezInfo)
        b.irasas = o;
    if (p == KlientasInfo)
        b.klientas = o;
    if (p == AutoInfo)
        b.autoInfo = o;
    eiti(p);
}
// Visi puslapiai atidaromi cia. Pries rodant tikrinama sesija ir role.
void PagrindinisLangas::eiti(Puslapis p, bool vidinis)
{
    if (dirba)
        return;
    if ((p >= Apzvalga) != sistema.admin())
        return;
    if (!sistema.naudotojas() && p > Registracija && p != Katalogas && p != Informacija)
        return;
    QScopedValueRollback<bool> saugiklis(dirba, true);
    auto senas = static_cast<QScrollArea *>(puslapiai->currentWidget());
    if (senas)
        b.slinktis[dabar] = senas->verticalScrollBar()->value();
    // Griztant is kliento istorijos reikia atkurti ir ankstesnes rezervacijos numeri.
    if (vidinis)
    {
        b.ankstesni[b.kelias.size()] = dabar == RezInfo        ? b.irasas
                                       : dabar == KlientasInfo ? b.klientas
                                                               : b.autoInfo;
        b.kelias.append(dabar);
    }
    if (senas)
        senas->setEnabled(false);
    dabar = p;
    meniu();
    zinute->hide();
    auto langas = new QScrollArea;
    langas->setWidgetResizable(true);
    langas->setFrameShape(QFrame::NoFrame);
    auto w = new QWidget;
    turinys = new QVBoxLayout(w);
    turinys->setSpacing(16);
    turinys->setContentsMargins(28, 24, 28, 24);
    if (!b.kelias.isEmpty())
        mygtukas(eile(turinys), "‹  Grįžti", [this] { atgal(); }, "nuoroda")->setMaximumWidth(110);
    if (p > Registracija)
    {
        pranesti("Kraunama…");
        zinute->repaint();
    }
    if (p <= Registracija)
        forma();
    else if (p == Pradzia || p == Katalogas)
        klientui();
    else if (p <= Patvirtinta)
        nuomoti();
    else if (p == Pagalba || p == Pranesimai)
        laiskai();
    else if (p == Mano || p == Profilis)
        istorija();
    else
        administruoti();
    if (p > Registracija)
        turinys->addStretch(1);
    zinute->hide();
    langas->setWidget(w);
    puslapiai->addWidget(langas);
    puslapiai->setCurrentWidget(langas);
    if (senas)
    {
        puslapiai->removeWidget(senas);
        senas->deleteLater();
    }
    auto efektas = new QGraphicsOpacityEffect(w);
    w->setGraphicsEffect(efektas);
    auto a = new QPropertyAnimation(efektas, "opacity", w);
    a->setDuration(150);
    a->setStartValue(.55);
    a->setEndValue(1.);
    connect(a, &QPropertyAnimation::finished, w, [w] { w->setGraphicsEffect(nullptr); });
    a->start(QAbstractAnimation::DeleteWhenStopped);
    QTimer::singleShot(0, langas,
                       [this, langas, p] { langas->verticalScrollBar()->setValue(b.slinktis.value(p)); });
    if (!sistema.naudotojas() && p > Registracija && p != Katalogas && p != Informacija)
        QTimer::singleShot(0, this, [this] {
            valyti();
            eiti(Prisijungimas);
            pranesti("Sesija baigėsi. Prisijunkite iš naujo.");
        });
}
#include "Katalogas.inc"
#include "Prisijungimas.inc"
#include "Istorija.inc"
#include "Valdymas.inc"
#include "Pagalba.inc"
