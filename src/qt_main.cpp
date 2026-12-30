#include "DuomenuBaze.hpp"
#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QListWidget>
#include <QJsonArray>
#include <QMessageBox>

/** @brief Paleidzia transporto nuomos programa.
 * @param argc Argumentu skaicius.
 * @param argv Programos argumentai.
 * @return Programos baigimo kodas.
 */
int main(int argc, char *argv[])
{
    QApplication programa(argc, argv);
    DuomenuBaze db;
    QWidget langas;
    langas.setWindowTitle("Transporto nuoma");
    langas.resize(850, 600);
    auto *v = new QVBoxLayout(&langas);
    auto *pastas = new QLineEdit;
    pastas->setPlaceholderText("El. pastas");
    auto *slaptazodis = new QLineEdit;
    slaptazodis->setPlaceholderText("Slaptazodis");
    slaptazodis->setEchoMode(QLineEdit::Password);
    auto *login = new QPushButton("Prisijungti");
    auto *reg = new QPushButton("Registruotis");
    auto *logout = new QPushButton("Atsijungti");
    auto *busena = new QLabel("Svecias");
    auto *filtras = new QComboBox;
    filtras->addItems({"Visi", "automobilis", "elektromobilis", "motociklas", "dviratis"});
    auto *sarasas = new QListWidget;
    auto *atnaujinti = new QPushButton("Atnaujinti transporta");
    v->addWidget(new QLabel("TRANSPORTO NUOMA"));
    v->addWidget(pastas);
    v->addWidget(slaptazodis);
    v->addWidget(login);
    v->addWidget(reg);
    v->addWidget(logout);
    v->addWidget(busena);
    v->addWidget(filtras);
    v->addWidget(sarasas);
    v->addWidget(atnaujinti);
    langas.setStyleSheet("QWidget { background: #efb900; color: #111; font-size: 16px; } QPushButton { background: #111; color: white; padding: 8px; } QLineEdit, QListWidget, QComboBox { background: white; }");
    // Transporto sarasas gaunamas tiesiai is duomenu bazes.
    auto rodyti = [&]() {
        sarasas->clear();
        QString kelias = "/rest/v1/transportas?select=id,tipas,marke,modelis,kaina_parai&aktyvus=eq.true";
        if (filtras->currentIndex() != 0) kelias += "&tipas=eq." + filtras->currentText();
        auto ats = db.uzklausa(kelias);
        if (!db.klaida.isEmpty()) { QMessageBox::warning(&langas, "Klaida", db.klaida); return; }
        for (const auto &eil : ats.array())
        {
            auto t = eil.toObject();
            sarasas->addItem(t["marke"].toString() + " " + t["modelis"].toString() + " | " + QString::number(t["kaina_parai"].toDouble(), 'f', 2) + " EUR / para");
        }
    };
    QObject::connect(atnaujinti, &QPushButton::clicked, &langas, rodyti);
    QObject::connect(filtras, &QComboBox::currentIndexChanged, &langas, rodyti);
    QObject::connect(login, &QPushButton::clicked, &langas, [&]() {
        if (db.prisijungti(pastas->text(), slaptazodis->text()))
        {
            auto teises = db.uzklausa("/rest/v1/administratoriai?select=naudotojo_id");
            busena->setText(!teises.array().isEmpty() ? "Administratorius" : "Klientas");
        }
        else { busena->setText("Svecias"); QMessageBox::warning(&langas, "Prisijungimas", db.klaida.isEmpty() ? "Prisijungti nepavyko" : db.klaida); }
        slaptazodis->clear();
    });
    QObject::connect(reg, &QPushButton::clicked, &langas, [&]() {
        db.atsijungti();
        busena->setText("Svecias");
        db.uzklausa("/auth/v1/signup", QJsonDocument(QJsonObject{{"email", pastas->text()}, {"password", slaptazodis->text()}}));
        QMessageBox::information(&langas, "Registracija", db.klaida.isEmpty() ? "Registracijos uzklausa priimta. Jei reikia, patvirtinkite el. pasta." : db.klaida);
        slaptazodis->clear();
    });
    QObject::connect(logout, &QPushButton::clicked, &langas, [&]() { db.atsijungti(); busena->setText("Svecias"); slaptazodis->clear(); });
    langas.show();
    return programa.exec();
}
