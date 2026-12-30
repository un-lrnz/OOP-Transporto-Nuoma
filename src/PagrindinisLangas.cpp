#include "PagrindinisLangas.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QDateEdit>
#include <QDateTime>
#include <QTimeZone>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QUuid>
#include <cmath>
#include <exception>

namespace
{
QDate siandien()
{
    auto data = QDateTime::currentDateTimeUtc().toTimeZone(QTimeZone("Europe/Vilnius")).date();
    return data.isValid() ? data : QDate::currentDate();
}
QString iso(const QDate& data) { return data.toString(Qt::ISODate); }
QString pinigai(double suma) { return QString::number(suma,'f',2) + " EUR"; }
QString idTekstas(const QJsonValue& id)
{
    return id.isString() ? id.toString() : QString::number(id.toInteger());
}
QTableWidget* lentele(const QStringList& stulpeliai)
{
    auto* t = new QTableWidget(0,stulpeliai.size());
    t->setHorizontalHeaderLabels(stulpeliai);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->hide();
    t->setAlternatingRowColors(true);
    return t;
}
void eilute(QTableWidget* t,const QStringList& tekstai)
{
    int nr = t->rowCount(); t->insertRow(nr);
    for (int i=0;i<tekstai.size();++i) t->setItem(nr,i,new QTableWidgetItem(tekstai[i]));
}
QDateEdit* datosLaukas(const QDate& data)
{
    auto* d = new QDateEdit(data);
    d->setDisplayFormat("yyyy-MM-dd"); d->setCalendarPopup(true);
    return d;
}
QComboBox* tipuSarasas(bool visi)
{
    auto* t = new QComboBox;
    if (visi) t->addItem("Visi","");
    t->addItem("Automobilis","automobilis"); t->addItem("Elektromobilis","elektromobilis");
    t->addItem("Motociklas","motociklas"); t->addItem("Dviratis","dviratis");
    return t;
}
QString transportoVardas(const QJsonObject& t)
{
    return t["marke"].toString() + " " + t["modelis"].toString();
}
QString ypatybes(const QJsonObject& t)
{
    auto tipas = t["tipas"].toString();
    if (tipas=="elektromobilis") return QString("%1 vietos, %2 kWh").arg(t["vietos"].toInt()).arg(t["baterija_kwh"].toInt());
    if (tipas=="automobilis") return QString("%1 vietos").arg(t["vietos"].toInt());
    if (tipas=="motociklas") return QString("%1 cm3").arg(t["kubatura"].toInt());
    return t["elektrinis"].toBool() ? "Elektrinis" : "Paprastas";
}
}

PagrindinisLangas::PagrindinisLangas(QWidget* parent) : QWidget(parent)
{
    setWindowTitle("Transporto nuomos sistema");
    resize(1120,720);
    auto* pagrindas = new QVBoxLayout(this);
    auto* antraste = new QLabel("TRANSPORTO NUOMA");
    antraste->setObjectName("antraste");
    pagrindas->addWidget(antraste);

    // Prisijungimo eilute rodoma virs meniu.
    auto* auth = new QHBoxLayout;
    vardas = new QLineEdit; vardas->setPlaceholderText("Vardas (registracijai)"); vardas->setMaxLength(120);
    pastas = new QLineEdit; pastas->setPlaceholderText("El. pastas");
    slaptazodis = new QLineEdit; slaptazodis->setPlaceholderText("Slaptazodis");
    slaptazodis->setEchoMode(QLineEdit::Password);
    login = new QPushButton("Prisijungti"); reg = new QPushButton("Registruotis");
    logout = new QPushButton("Atsijungti"); sesija = new QLabel;
    auth->addWidget(vardas); auth->addWidget(pastas); auth->addWidget(slaptazodis);
    auth->addWidget(login); auth->addWidget(reg); auth->addWidget(sesija); auth->addWidget(logout);
    pagrindas->addLayout(auth);
    meniu = new QTabWidget; pagrindas->addWidget(meniu,1);

    // Klientas gali narsyti ir neprisijunges.
    auto* katalogoLangas = new QWidget;
    auto* kl = new QVBoxLayout(katalogoLangas);
    auto* filtrai = new QHBoxLayout;
    tipas = tipuSarasas(true); paieska = new QLineEdit; paieska->setPlaceholderText("Marke arba modelis");
    tikLaisvi = new QCheckBox("Tik laisvi pagal datas");
    auto* atnaujinti = new QPushButton("Atnaujinti");
    filtrai->addWidget(tipas); filtrai->addWidget(paieska,1); filtrai->addWidget(tikLaisvi); filtrai->addWidget(atnaujinti);
    kl->addLayout(filtrai);
    auto* datos = new QHBoxLayout;
    pradzia = datosLaukas(siandien()); pabaiga = datosLaukas(siandien().addDays(1));
    pradzia->setMinimumDate(siandien()); pabaiga->setMinimumDate(siandien().addDays(1));
    datos->addWidget(new QLabel("Nuoma nuo")); datos->addWidget(pradzia);
    datos->addWidget(new QLabel("Iki (neiskaitant)")); datos->addWidget(pabaiga); datos->addStretch();
    kl->addLayout(datos);
    katalogas = lentele({"ID","Transportas","Tipas","Savybes","Kaina / para"});
    kl->addWidget(katalogas,1);
    auto* apacia = new QHBoxLayout;
    kaina = new QLabel("Pasirinkite transporto priemone");
    rezervuotiMygtukas = new QPushButton("Rezervuoti ir apmoketi");
    apacia->addWidget(kaina,1); apacia->addWidget(rezervuotiMygtukas); kl->addLayout(apacia);
    meniu->addTab(katalogoLangas,"Transportas");

    auto* manoLangas = new QWidget; auto* ml = new QVBoxLayout(manoLangas);
    mano = lentele({"ID","Transportas","Pradzia","Pabaiga","Suma","Busena","Mokejimas"});
    ml->addWidget(mano); auto* manoMygtukai = new QHBoxLayout;
    auto* manoAtn = new QPushButton("Atnaujinti"); auto* manoAts = new QPushButton("Atsaukti pasirinkta");
    manoMygtukai->addStretch(); manoMygtukai->addWidget(manoAtn); manoMygtukai->addWidget(manoAts);
    ml->addLayout(manoMygtukai); meniu->addTab(manoLangas,"Mano rezervacijos");

    // Administratoriaus meniu yra atskirtas nuo kliento.
    auto* parkoLangas = new QWidget; auto* pl = new QVBoxLayout(parkoLangas);
    parkas = lentele({"ID","Transportas","Tipas","Savybes","Kaina / para","Aktyvus"});
    pl->addWidget(parkas); auto* pm = new QHBoxLayout;
    auto* parkAtn = new QPushButton("Atnaujinti"); auto* prideti = new QPushButton("Prideti");
    auto* redaguoti = new QPushButton("Redaguoti / aktyvumas");
    pm->addStretch(); pm->addWidget(parkAtn); pm->addWidget(prideti); pm->addWidget(redaguoti);
    pl->addLayout(pm); meniu->addTab(parkoLangas,"Transporto valdymas");

    auto* visuLangas = new QWidget; auto* vl = new QVBoxLayout(visuLangas);
    visos = lentele({"ID","Transportas","Kliento ID","Pradzia","Pabaiga","Suma","Busena","Mokejimas"});
    vl->addWidget(visos); auto* vm = new QHBoxLayout;
    auto* visosAtn = new QPushButton("Visos rezervacijos"); auto* visosAts = new QPushButton("Atsaukti pasirinkta");
    vm->addStretch(); vm->addWidget(visosAtn); vm->addWidget(visosAts); vl->addLayout(vm);
    meniu->addTab(visuLangas,"Rezervaciju valdymas");

    auto* klientuLangas = new QWidget; auto* cl = new QVBoxLayout(klientuLangas);
    klientai = lentele({"Kliento ID","Vardas","El. pastas"});
    cl->addWidget(klientai); auto* cm = new QHBoxLayout;
    auto* klAtn = new QPushButton("Atnaujinti"); auto* istorija = new QPushButton("Kliento rezervaciju istorija");
    cm->addStretch(); cm->addWidget(klAtn); cm->addWidget(istorija); cl->addLayout(cm);
    meniu->addTab(klientuLangas,"Klientai");

    auto* atLangas = new QWidget; auto* al = new QVBoxLayout(atLangas); auto* am = new QHBoxLayout;
    ataskaitosNuo = datosLaukas(siandien().addMonths(-1)); ataskaitosIki = datosLaukas(siandien().addMonths(1));
    auto* generuoti = new QPushButton("Generuoti ataskaita");
    am->addWidget(new QLabel("Nuo")); am->addWidget(ataskaitosNuo);
    am->addWidget(new QLabel("Iki (neiskaitant)")); am->addWidget(ataskaitosIki); am->addWidget(generuoti);
    al->addLayout(am); ataskaitosSuma = new QLabel("Pasirinkite ataskaitos laikotarpi");
    al->addWidget(ataskaitosSuma); uzimtumas = lentele({"ID","Transportas","Rezervuota dienu"});
    al->addWidget(uzimtumas); meniu->addTab(atLangas,"Ataskaitos");

    connect(login,&QPushButton::clicked,this,[this] {
        auto sl = slaptazodis->text(); slaptazodis->clear();
        if (!sistema.prisijungti(pastas->text(),sl)) { patikrintiKlaida(); return; }
        rodytiSesija(); atnaujintiKataloga();
        if (sistema.admin()) { meniu->setCurrentIndex(2); atnaujintiParka(); }
    });
    connect(reg,&QPushButton::clicked,this,[this] {
        auto sl = slaptazodis->text(); slaptazodis->clear();
        if (!sistema.registruotis(vardas->text(),pastas->text(),sl)) { patikrintiKlaida(); return; }
        QMessageBox::information(this,"Registracija","Registracijos uzklausa priimta. Jei reikia, patvirtinkite el. pasta ir prisijunkite.");
    });
    connect(logout,&QPushButton::clicked,this,[this] {
        sistema.atsijungti(); rodytiSesija(); atnaujintiKataloga();
    });
    connect(atnaujinti,&QPushButton::clicked,this,&PagrindinisLangas::atnaujintiKataloga);
    connect(tipas,&QComboBox::currentIndexChanged,this,&PagrindinisLangas::atnaujintiKataloga);
    connect(paieska,&QLineEdit::returnPressed,this,&PagrindinisLangas::atnaujintiKataloga);
    connect(tikLaisvi,&QCheckBox::toggled,this,&PagrindinisLangas::atnaujintiKataloga);
    connect(pradzia,&QDateEdit::dateChanged,this,[this](const QDate& d) {
        pabaiga->setMinimumDate(d.addDays(1));
        if (tikLaisvi->isChecked()) atnaujintiKataloga(); else atnaujintiKaina();
    });
    connect(pabaiga,&QDateEdit::dateChanged,this,[this] {
        if (tikLaisvi->isChecked()) atnaujintiKataloga(); else atnaujintiKaina();
    });
    connect(katalogas,&QTableWidget::itemSelectionChanged,this,&PagrindinisLangas::atnaujintiKaina);
    connect(rezervuotiMygtukas,&QPushButton::clicked,this,&PagrindinisLangas::rezervuoti);
    connect(manoAtn,&QPushButton::clicked,this,[this]{rezervacijuSarasas(false);});
    connect(manoAts,&QPushButton::clicked,this,[this]{atsaukti(false);});
    connect(parkAtn,&QPushButton::clicked,this,&PagrindinisLangas::atnaujintiParka);
    connect(prideti,&QPushButton::clicked,this,[this]{tvarkytiTransporta(true);});
    connect(redaguoti,&QPushButton::clicked,this,[this]{tvarkytiTransporta(false);});
    connect(visosAtn,&QPushButton::clicked,this,[this]{rezervacijuSarasas(true);});
    connect(visosAts,&QPushButton::clicked,this,[this]{atsaukti(true);});
    connect(klAtn,&QPushButton::clicked,this,&PagrindinisLangas::atnaujintiKlientus);
    connect(istorija,&QPushButton::clicked,this,[this]{
        int eile = klientai->currentRow();
        if (eile<0) { QMessageBox::information(this,"Klientai","Pasirinkite klienta"); return; }
        auto id = klientai->item(eile,0)->text();
        meniu->setCurrentIndex(3); rezervacijuSarasas(true,id);
    });
    connect(generuoti,&QPushButton::clicked,this,&PagrindinisLangas::ataskaita);
    connect(meniu,&QTabWidget::currentChanged,this,[this](int i) {
        if (i==1 && sistema.naudotojas()) rezervacijuSarasas(false);
        if (i==2 && sistema.admin()) atnaujintiParka();
        if (i==3 && sistema.admin()) rezervacijuSarasas(true);
        if (i==4 && sistema.admin()) atnaujintiKlientus();
    });
    rodytiSesija();
}

void PagrindinisLangas::rodytiSesija()
{
    bool prisijunges = sistema.naudotojas()!=nullptr;
    bool admin = sistema.admin();
    vardas->setVisible(!prisijunges); pastas->setVisible(!prisijunges); slaptazodis->setVisible(!prisijunges);
    login->setVisible(!prisijunges); reg->setVisible(!prisijunges); logout->setVisible(prisijunges);
    sesija->setText(prisijunges ? QString::fromStdString(sistema.naudotojas()->vardas()) +
        (admin ? " | Administratorius" : " | Klientas") : "Svecias");
    meniu->setCurrentIndex(0);
    meniu->setTabVisible(1,prisijunges && !admin);
    for (int i=2;i<=5;++i) meniu->setTabVisible(i,admin);
    rezervuotiMygtukas->setVisible(!admin);
    mano->setRowCount(0); visos->setRowCount(0); parkas->setRowCount(0); klientai->setRowCount(0);
    uzimtumas->setRowCount(0); ataskaitosSuma->setText("Pasirinkite ataskaitos laikotarpi");
    manoEilutes = {}; visuEilutes = {}; parkoEilutes = {};
    paskutineUzklausa.clear(); paskutinisPasirinkimas.clear();
}

bool PagrindinisLangas::patikrintiKlaida()
{
    if (sistema.klaida().isEmpty()) return false;
    QMessageBox::warning(this,"Klaida",sistema.klaida());
    if (!sistema.naudotojas()) rodytiSesija();
    return true;
}

QJsonObject PagrindinisLangas::pasirinktas(QTableWidget* t,const QJsonArray& duomenys) const
{
    int i=t->currentRow();
    return i>=0 && i<duomenys.size() ? duomenys[i].toObject() : QJsonObject{};
}

void PagrindinisLangas::atnaujintiKataloga()
{
    auto ats = sistema.transportas(false,tikLaisvi->isChecked()?iso(pradzia->date()):QString{},
        tikLaisvi->isChecked()?iso(pabaiga->date()):QString{});
    if (patikrintiKlaida()) { katalogoEilutes = {}; katalogas->setRowCount(0); atnaujintiKaina(); return; }
    filtruotiKataloga(ats);
}
void PagrindinisLangas::filtruotiKataloga(const QJsonArray& ats)
{
    katalogas->clearSelection(); katalogas->setRowCount(0); katalogoEilutes = {};
    for (const auto& eil : ats)
    {
        auto t=eil.toObject();
        if (!tipas->currentData().toString().isEmpty() && tipas->currentData().toString()!=t["tipas"].toString()) continue;
        if (!transportoVardas(t).contains(paieska->text().trimmed(),Qt::CaseInsensitive)) continue;
        katalogoEilutes.append(t);
        eilute(katalogas,{idTekstas(t["id"]),transportoVardas(t),t["tipas"].toString(),ypatybes(t),pinigai(sistema.skaicius(t["kaina_parai"]))});
    }
    atnaujintiKaina();
}

void PagrindinisLangas::atnaujintiKaina()
{
    auto t = pasirinktas(katalogas,katalogoEilutes);
    rezervuotiMygtukas->setEnabled(false);
    if (t.isEmpty()) { kaina->setText("Pasirinkite transporto priemone"); return; }
    auto dienos = pradzia->date().daysTo(pabaiga->date());
    if (dienos<=0 || pradzia->date()<siandien()) { kaina->setText("Neteisingos datos"); return; }
    try
    {
        // Cia iskvieciamas konkretaus transporto virtualus kainos metodas.
        auto objektas = sistema.transportoObjektas(t);
        double suma = objektas->apskaiciuotiKaina(int(dienos));
        kaina->setText(QString("%1 d. | Bendra kaina: %2").arg(dienos).arg(pinigai(suma)));
        rezervuotiMygtukas->setEnabled(!sistema.admin() && suma<=99999999.99);
    }
    catch (const std::exception&) { kaina->setText("Neteisingi transporto duomenys"); }
}

void PagrindinisLangas::rezervuoti()
{
    if (!sistema.naudotojas() || sistema.admin())
    { QMessageBox::information(this,"Rezervacija","Pirmiausia prisijunkite kaip klientas"); return; }
    auto t = pasirinktas(katalogas,katalogoEilutes);
    if (t.isEmpty() || pradzia->date()<siandien() || pabaiga->date()<=pradzia->date()) return;
    double suma;
    try { suma = sistema.transportoObjektas(t)->apskaiciuotiKaina(int(pradzia->date().daysTo(pabaiga->date()))); }
    catch (const std::exception&) { return; }
    if (suma>99999999.99) return;

    // Mokejimas yra tik demonstracinis. Korteles laukai nesiunciami i serveri.
    QDialog mok(this); mok.setWindowTitle("Testinis apmokejimas");
    QFormLayout forma(&mok);
    auto* info = new QLabel("Tik demonstracija. Tikros korteles duomenu neveskite.\nTesto kodas: 4242 4242 4242 4242 | 12/30 | 123");
    forma.addRow(info);
    forma.addRow("Transportas",new QLabel(transportoVardas(t)));
    forma.addRow("Laikotarpis",new QLabel(iso(pradzia->date())+" - "+iso(pabaiga->date())));
    forma.addRow("Moketi (testas)",new QLabel(pinigai(suma)));
    QLineEdit kortele, galiojimas, cvc;
    kortele.setPlaceholderText("4242 4242 4242 4242"); kortele.setMaxLength(19);
    galiojimas.setPlaceholderText("12/30"); galiojimas.setMaxLength(5);
    cvc.setPlaceholderText("123"); cvc.setMaxLength(3);
    forma.addRow("Testine kortele",&kortele); forma.addRow("Galiojimas",&galiojimas); forma.addRow("CVC",&cvc);
    QDialogButtonBox mygtukai(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    mygtukai.button(QDialogButtonBox::Ok)->setText("Patvirtinti testa"); forma.addRow(&mygtukai);
    connect(&mygtukai,&QDialogButtonBox::rejected,&mok,&QDialog::reject);
    connect(&mygtukai,&QDialogButtonBox::accepted,&mok,[&]{
        if (kortele.text().remove(' ')!="4242424242424242" || galiojimas.text()!="12/30" || cvc.text()!="123")
        { QMessageBox::warning(&mok,"Testas","Naudokite tik nurodytus testinius duomenis."); return; }
        mok.accept();
    });
    if (mok.exec()!=QDialog::Accepted) return;
    QString pasirinkimas=idTekstas(t["id"])+"|"+iso(pradzia->date())+"|"+iso(pabaiga->date())+"|"+QString::number(suma,'f',2);
    if (pasirinkimas!=paskutinisPasirinkimas || paskutineUzklausa.isEmpty())
    {
        paskutinisPasirinkimas=pasirinkimas;
        paskutineUzklausa=QUuid::createUuid().toString(QUuid::WithoutBraces);
    }
    auto r=sistema.rezervuoti(idTekstas(t["id"]).toLongLong(),iso(pradzia->date()),iso(pabaiga->date()),suma,paskutineUzklausa);
    if (patikrintiKlaida()) return;
    if (r.isEmpty()) { QMessageBox::warning(this,"Rezervacija","Nepavyko patvirtinti. Patikrinkite savo rezervacijas."); return; }
    paskutineUzklausa.clear();
    QMessageBox::information(this,"Rezervacija","Rezervacija Nr. "+idTekstas(r["id"])+" patvirtinta. Testinis mokejimas atliktas.");
    meniu->setCurrentIndex(1);
}

void PagrindinisLangas::rezervacijuSarasas(bool admin,const QString& klientas)
{
    if (!sistema.naudotojas() || (admin && !sistema.admin())) return;
    auto ats=sistema.rezervacijos(admin);
    if (patikrintiKlaida()) return;
    auto* t=admin?visos:mano; auto& eilutes=admin?visuEilutes:manoEilutes;
    t->setRowCount(0); eilutes={};
    for (const auto& eil : ats)
    {
        auto r=eil.toObject();
        if (!klientas.isEmpty() && r["kliento_id"].toString()!=klientas) continue;
        eilutes.append(r);
        auto m=r["mokejimai"]; auto mok=m.isArray() && !m.toArray().isEmpty() ? m.toArray().first().toObject() : m.toObject();
        QStringList laukai={idTekstas(r["id"]),transportoVardas(r["transportas"].toObject())};
        if (admin) laukai<<r["kliento_id"].toString();
        laukai<<r["pradzia"].toString()<<r["pabaiga"].toString()<<pinigai(sistema.skaicius(r["suma"]))
              <<sistema.busena(r,iso(siandien()))<<mok["busena"].toString("Nera");
        eilute(t,laukai);
    }
}

void PagrindinisLangas::atsaukti(bool admin)
{
    auto r=pasirinktas(admin?visos:mano,admin?visuEilutes:manoEilutes);
    if (r.isEmpty()) { QMessageBox::information(this,"Rezervacijos","Pasirinkite rezervacija"); return; }
    if (sistema.busena(r,iso(siandien()))!="Busima")
    { QMessageBox::information(this,"Rezervacija","Atsaukti galima tik busima rezervacija"); return; }
    if (QMessageBox::question(this,"Atsaukimas","Atsaukti pasirinkta rezervacija?")!=QMessageBox::Yes) return;
    if (!sistema.atsaukti(idTekstas(r["id"]).toLongLong())) { patikrintiKlaida(); return; }
    rezervacijuSarasas(admin);
}

void PagrindinisLangas::atnaujintiParka()
{
    if (!sistema.admin()) return;
    auto ats=sistema.transportas(true);
    if (patikrintiKlaida()) return;
    parkoEilutes=ats; parkas->setRowCount(0);
    for (const auto& eil : ats)
    {
        auto t=eil.toObject();
        eilute(parkas,{idTekstas(t["id"]),transportoVardas(t),t["tipas"].toString(),ypatybes(t),
            pinigai(sistema.skaicius(t["kaina_parai"])),t["aktyvus"].toBool()?"Taip":"Ne"});
    }
}

void PagrindinisLangas::tvarkytiTransporta(bool naujas)
{
    if (!sistema.admin()) return;
    auto t=naujas?QJsonObject{}:pasirinktas(parkas,parkoEilutes);
    if (!naujas && t.isEmpty()) { QMessageBox::information(this,"Transportas","Pasirinkite transporta"); return; }
    QDialog langas(this); langas.setWindowTitle(naujas?"Prideti transporta":"Redaguoti transporta");
    QFormLayout forma(&langas);
    QComboBox* tp=tipuSarasas(false);
    QLineEdit marke(t["marke"].toString()), modelis(t["modelis"].toString());
    marke.setMaxLength(120); modelis.setMaxLength(120);
    QDoubleSpinBox para; para.setRange(0.01,99999999.99); para.setDecimals(2);
    para.setValue(naujas?10:sistema.skaicius(t["kaina_parai"]));
    QSpinBox vietos,kubatura,baterija;
    vietos.setRange(1,100); vietos.setValue(t["vietos"].toInt(5));
    kubatura.setRange(1,10000); kubatura.setValue(t["kubatura"].toInt(500));
    baterija.setRange(1,1000); baterija.setValue(t["baterija_kwh"].toInt(60));
    QCheckBox elektrinis,aktyvus; elektrinis.setChecked(t["elektrinis"].toBool());
    aktyvus.setChecked(naujas || t["aktyvus"].toBool());
    if (!naujas) { tp->setCurrentIndex(tp->findData(t["tipas"].toString())); tp->setEnabled(false); }
    forma.addRow("Tipas",tp); forma.addRow("Marke",&marke); forma.addRow("Modelis",&modelis);
    forma.addRow("Kaina uz para (EUR)",&para); forma.addRow("Vietos",&vietos);
    forma.addRow("Kubatura (cm3)",&kubatura); forma.addRow("Baterija (kWh)",&baterija);
    forma.addRow("Elektrinis dviratis",&elektrinis); forma.addRow("Aktyvus",&aktyvus);
    auto keistiLaukus=[&] {
        QString s=tp->currentData().toString();
        vietos.setEnabled(s=="automobilis"||s=="elektromobilis"); kubatura.setEnabled(s=="motociklas");
        baterija.setEnabled(s=="elektromobilis"); elektrinis.setEnabled(s=="dviratis");
    };
    connect(tp,&QComboBox::currentIndexChanged,&langas,keistiLaukus); keistiLaukus();
    QDialogButtonBox mygtukai(QDialogButtonBox::Save|QDialogButtonBox::Cancel);
    forma.addRow(&mygtukai); connect(&mygtukai,&QDialogButtonBox::rejected,&langas,&QDialog::reject);
    connect(&mygtukai,&QDialogButtonBox::accepted,&langas,[&]{
        if (marke.text().trimmed().isEmpty() || modelis.text().trimmed().isEmpty())
        { QMessageBox::warning(&langas,"Klaida","Iveskite marke ir modeli"); return; }
        QString s=tp->currentData().toString(); QJsonValue n(QJsonValue::Null);
        QJsonObject duomenys{{"p_id",naujas?n:QJsonValue(idTekstas(t["id"]))},{"p_tipas",s},
            {"p_marke",marke.text()},{"p_modelis",modelis.text()},{"p_kaina",para.value()},{"p_aktyvus",aktyvus.isChecked()},
            {"p_vietos",vietos.isEnabled()?QJsonValue(vietos.value()):n},
            {"p_kubatura",kubatura.isEnabled()?QJsonValue(kubatura.value()):n},
            {"p_baterija",baterija.isEnabled()?QJsonValue(baterija.value()):n},
            {"p_elektrinis",elektrinis.isEnabled()?QJsonValue(elektrinis.isChecked()):n}};
        if (!sistema.saugotiTransporta(duomenys))
        { QMessageBox::warning(&langas,"Klaida",sistema.klaida()); return; }
        langas.accept();
    });
    if (langas.exec()==QDialog::Accepted) { atnaujintiParka(); atnaujintiKataloga(); }
    else if (!sistema.naudotojas()) rodytiSesija();
}

void PagrindinisLangas::atnaujintiKlientus()
{
    if (!sistema.admin()) return;
    auto ats=sistema.klientai();
    if (patikrintiKlaida()) return;
    klientai->setRowCount(0);
    for (const auto& eil : ats)
    {
        auto k=eil.toObject(); eilute(klientai,{k["id"].toString(),k["vardas"].toString(),k["email"].toString()});
    }
}

void PagrindinisLangas::ataskaita()
{
    if (!sistema.admin()) return;
    if (ataskaitosIki->date()<=ataskaitosNuo->date())
    { QMessageBox::warning(this,"Ataskaita","Pabaigos data turi buti velesne"); return; }
    auto a=sistema.ataskaita(iso(ataskaitosNuo->date()),iso(ataskaitosIki->date()));
    if (patikrintiKlaida()) return;
    ataskaitosSuma->setText(QString("Visos: %1 | Neatsauktos: %2 | Atsauktos: %3 | Nuomos suma: %4")
        .arg(a["visos"].toInt()).arg(a["neatsauktos"].toInt()).arg(a["atsauktos"].toInt()).arg(pinigai(sistema.skaicius(a["suma"]))));
    uzimtumas->setRowCount(0);
    for (const auto& eil : a["uzimtumas"].toArray())
    {
        auto t=eil.toObject(); eilute(uzimtumas,{idTekstas(t["id"]),t["transportas"].toString(),idTekstas(t["dienos"])});
    }
}
