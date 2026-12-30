// Sis testas vietoj tikros duomenu bazes naudoja vietinius atsakymus.
#include "PagrindinisLangas.hpp"
#include <QFile>
#include <QPlainTextEdit>
static QJsonArray laiskai;
#include <QThread>
#include <cstdio>
static QJsonArray parkas, irasai;
static int mokejimai = 0;
bool DuomenuBaze::prisijungti(const QString &p, const QString &)
{
    naudotojoId = p;
    tokenas = "test";
    return true;
}
bool DuomenuBaze::registruotis(const QString &, const QString &, const QString &)
{
    return true;
}
void DuomenuBaze::atsijungti()
{
    tokenas.clear();
    naudotojoId.clear();
}
QJsonDocument DuomenuBaze::uzklausa(const QString &p, const QJsonDocument &)
{
    if (p.contains("administratoriai"))
        return QJsonDocument(naudotojoId == "a@test.lt" ? QJsonArray{1} : QJsonArray{});
    return QJsonDocument(QJsonArray{QJsonObject{{"vardas", "Jonas"}}});
}
QJsonArray DuomenuBaze::sarasas(const QString &p)
{
    if (p.contains("pagalba?")) return laiskai;
    return p.contains("rezervacijos?") ? irasai : parkas;
}
QJsonDocument DuomenuBaze::rpc(const QString &p, const QJsonObject &d)
{
    if (p.startsWith("laisvas"))
        return QJsonDocument(parkas);
    if (p == "klientu_sarasas")
        return QJsonDocument(
            QJsonArray{QJsonObject{{"id", "1"}, {"vardas", "Jonas"}, {"email", "j@test.lt"}}});
    if (p == "siusti_pagalba")
    {
        QJsonObject z{{"id",1},{"klientas","1"},{"zinute",d["p_tekstas"]}};
        laiskai.append(z);
        return QJsonDocument(z);
    }
    if (p == "stabdyti_nuoma")
    {
        auto r = irasai.first().toObject();
        r["sustabdyta"] = d["p_stabdyti"];
        irasai[0] = r;
        return QJsonDocument(r);
    }
    if (p == "atsaukti_rezervacija")
    {
        auto r = irasai.first().toObject();
        r["busena"] = "atsaukta";
        irasai[0] = r;
        return QJsonDocument(r);
    }
    if (p == "rezervuoti_demo")
    {
        ++mokejimai;
        if (d.size() != 5 || d["p_uzklausos_id"].toString().isEmpty() || d["p_suma"].toDouble() != 35)
            qFatal("Mokejimo klaida");
    }
    if (p == "nuomos_ataskaita")
        return QJsonDocument(QJsonObject{
            {"visos", 1},
            {"neatsauktos", 1},
            {"suma", 35},
            {"uzimtumas",
             QJsonArray{QJsonObject{{"id", 1}, {"transportas", "Toyota Corolla"}, {"dienos", 1}}}}});
    return QJsonDocument(QJsonObject{{"id", 1}, {"busena", "aktyvi"}});
}
int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QFile f(":/style.qss");
    f.open(QIODevice::ReadOnly);
    app.setStyleSheet(QString::fromUtf8(f.readAll()));
    for (int i = 1; i <= 4; i++)
        parkas.append(QJsonObject{{"id", i},
                                  {"marke", "Toyota"},
                                  {"modelis", "Corolla"},
                                  {"tipas", "automobilis"},
                                  {"vietos", 5},
                                  {"aktyvus", true},
                                  {"kaina_parai", 35}});
    auto d = QDate::currentDate().addDays(2);
    irasai.append(QJsonObject{{"id", 1},
                              {"transportas", parkas.first()},
                              {"transporto_id", 1},
                              {"kliento_id", "1"},
                              {"pradzia", d.toString(Qt::ISODate)},
                              {"pabaiga", d.addDays(1).toString(Qt::ISODate)},
                              {"suma", 35},
                              {"busena", "aktyvi"}});
    PagrindinisLangas w;
    w.resize(argc > 1 ? 1100 : 1280, argc > 1 ? 700 : 800);
    w.show();
    auto laukti = [&] {
        for (int i = 0; i < 12; i++)
        {
            app.processEvents();
            QThread::msleep(17);
        }
    };
    auto vaizdas = [&](QString s) {
        laukti();
        auto a = w.findChild<QStackedWidget *>()->currentWidget();
        if (static_cast<QScrollArea *>(a)->horizontalScrollBar()->maximum() > 0)
            qWarning() << "Plotis" << s << static_cast<QScrollArea *>(a)->horizontalScrollBar()->maximum();
        if (qEnvironmentVariableIsSet("NUOMA_SCREEN"))
            w.grab().save(qEnvironmentVariable("NUOMA_SCREEN") + s + ".png");
    };
    auto spausti = [&](QString s, bool palaukti=true) {
        fprintf(stderr, "Tikrinama: %s\n", qPrintable(s)); fflush(stderr);
        if(palaukti) laukti();
        for (auto p : w.findChildren<QPushButton *>())
            if (p->isVisible() && (p->text() == s || p->accessibleName() == s))
            {
                p->click();
                return;
            }
        qFatal("Nerastas mygtukas %s", qPrintable(s));
    };
    auto ivesti = [&](QString s, QString x) {
        for (auto p : w.findChildren<QLineEdit *>())
            if (p->isVisible() && p->placeholderText() == s)
            {
                p->setText(x);
                return;
            }
        qFatal("Nerastas laukas");
    };
    auto jungtis = [&](QString s) {
        ivesti("vardas@pastas.lt", s);
        ivesti("Įveskite slaptažodį", "testas123");
        spausti("Prisijungti");
    };
    vaizdas("auth");
    spausti("Sukurti paskyrą");
    vaizdas("reg");
    spausti("Jau turiu paskyrą");
    spausti("Peržiūrėti transportą neprisijungus");
    vaizdas("katalogas");
    spausti("Toyota Corolla");
    vaizdas("auto");
    spausti("Prisijungti ir tęsti");
    jungtis("j@test.lt");
    vaizdas("perziura");
    spausti("Pereiti prie apmokėjimo");
    vaizdas("moketi");
    spausti("Patvirtinti testinį mokėjimą");
    if (mokejimai)
        return 2;
    ivesti("4242 4242 4242 4242", "4242424242424242");
    ivesti("12/30", "12/30");
    ivesti("123", "123");
    spausti("Patvirtinti testinį mokėjimą");
    if (mokejimai != 1)
        return 3;
    vaizdas("patvirtinta");
    spausti("Grįžti į pradžią");
    vaizdas("namai");
    spausti("Mano rezervacijos");
    vaizdas("mano");
    spausti("Profilis");
    vaizdas("profilis");
    spausti("Pagalba");
    vaizdas("pagalba");
    auto laukas = w.findChild<QPlainTextEdit*>();
    if (!laukas) return 6;
    laukas->setPlainText("Klausimas apie rezervaciją");
    spausti("Siųsti");
    if (laiskai.size()!=1 || !laukas->toPlainText().isEmpty()) return 7;
    spausti("Atsijungti");
    if (argc > 2)
        return 0;
    auto pasirinkti = [&] {
        laukti();
        for (auto t : w.findChildren<QTableWidget *>())
            if (t->isVisible() && t->rowCount())
            {
                t->cellClicked(0, 0);
                return;
            }
        qFatal("Nera eiluciu");
    };
    auto dialogas = [&](QString s) {
        laukti();
        QTimer::singleShot(80, &app, [s] {
            auto d = QApplication::activeModalWidget();
            if (!d)
                qFatal("Nera dialogo");
            for (auto p : d->findChildren<QPushButton *>())
                if (p->text() == s)
                {
                    p->click();
                    return;
                }
            qFatal("Nera pasirinkimo");
        });
    };
    jungtis("a@test.lt");
    vaizdas("admin");
    spausti("Pranešimai");
    vaizdas("pranesimai");
    auto matoma = [&](QString s){
        laukti();
        for (auto v : w.findChildren<QLabel*>())
            if (v->isVisible() && v->text()==s) return true;
        return false;
    };
    if (!matoma("Klausimas apie rezervaciją")) return 8;
    spausti("Rezervacijos");
    vaizdas("rez");
    pasirinkti();
    vaizdas("detales");
    dialogas("Sustabdyti");
    spausti("Sustabdyti rezervaciją",false);
    spausti("Atsijungti");
    jungtis("j@test.lt");
    spausti("Mano rezervacijos");
    spausti("Sustabdytos");
    if (!matoma("Sustabdyta")) return 9;
    spausti("Atsijungti");
    jungtis("a@test.lt");
    spausti("Rezervacijos");
    pasirinkti();
    dialogas("Atnaujinti");
    spausti("Atnaujinti rezervaciją",false);
    if (irasai.first().toObject()["sustabdyta"].toBool()) return 10;
    spausti("Jonas    ·    j@test.lt");
    vaizdas("istorija");
    pasirinkti();
    spausti("Toyota Corolla");
    vaizdas("red");
    spausti("‹  Grįžti");
    dialogas("Palikti rezervaciją");
    spausti("Atšaukti rezervaciją",false);
    if (irasai.first().toObject()["busena"] != "aktyvi")
        return 4;
    spausti("Rezervacijos");
    spausti("Laiko juosta");
    vaizdas("laikas");
    spausti("Transportas");
    vaizdas("parkas");
    dialogas("Atšaukti");
    spausti("Pridėti transportą",false);
    spausti("Klientai");
    vaizdas("klientai");
    ivesti("Paieška", "Jonas");
    spausti("Ieškoti");
    pasirinkti();
    pasirinkti();
    dialogas("Atšaukti rezervaciją");
    spausti("Atšaukti rezervaciją",false);
    if (irasai.first().toObject()["busena"] != "atsaukta")
        return 5;
    spausti("Ataskaitos");
    vaizdas("ataskaitos");
    spausti("Atsijungti");
    auto antra = irasai.first().toObject();
    antra["busena"]="aktyvi";
    irasai[0]=antra;
    jungtis("j@test.lt");
    spausti("Mano rezervacijos");
    dialogas("Atšaukti rezervaciją");
    spausti("Atšaukti rezervaciją",false);
    if (irasai.first().toObject()["busena"]!="atsaukta") return 11;
    spausti("Atsijungti");
    return 0;
}
