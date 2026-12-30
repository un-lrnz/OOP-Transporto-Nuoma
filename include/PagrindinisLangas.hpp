#pragma once
#include "NuomosSistema.hpp"
#include <QWidget>
#include <QDate>
#include <QJsonArray>

class QTabWidget;
class QLineEdit;
class QLabel;
class QPushButton;
class QComboBox;
class QCheckBox;
class QDateEdit;
class QTableWidget;

/** @brief Kliento ir administratoriaus grafinis meniu. */
class PagrindinisLangas : public QWidget
{
private:
    NuomosSistema sistema;
    QTabWidget *meniu;
    QLineEdit *vardas, *pastas, *slaptazodis, *paieska;
    QLabel *sesija, *kaina, *ataskaitosSuma;
    QPushButton *login, *reg, *logout, *rezervuotiMygtukas;
    QComboBox *tipas;
    QCheckBox *tikLaisvi;
    QDateEdit *pradzia, *pabaiga, *ataskaitosNuo, *ataskaitosIki;
    QTableWidget *katalogas, *mano, *parkas, *visos, *klientai, *uzimtumas;
    QJsonArray katalogoEilutes, parkoEilutes, manoEilutes, visuEilutes;
    QString paskutineUzklausa, paskutinisPasirinkimas;
    void rodytiSesija();
    void atnaujintiKataloga();
    void filtruotiKataloga(const QJsonArray& ats);
    void atnaujintiKaina();
    void rezervuoti();
    void rezervacijuSarasas(bool admin, const QString& klientas = {});
    void atsaukti(bool admin);
    void atnaujintiParka();
    void tvarkytiTransporta(bool naujas);
    void atnaujintiKlientus();
    void ataskaita();
    bool patikrintiKlaida();
    QJsonObject pasirinktas(QTableWidget* lentele, const QJsonArray& duomenys) const;
public:
    explicit PagrindinisLangas(QWidget* parent = nullptr);
    void pradeti() { atnaujintiKataloga(); }
};
