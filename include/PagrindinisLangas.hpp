#pragma once
#include "NuomosSistema.hpp"
#include <QWidget>
#include <QLayout>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QTimer>
#include <QLineEdit>
#include <QDateEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QTimeZone>
#include <QDateTime>
#include <QScopedValueRollback>
#include <QMessageBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QDialog>
#include <QShortcut>
#include <QGridLayout>
#include <QButtonGroup>
#include <QUuid>
#include <QApplication>
#include <QSignalBlocker>
#include <functional>

struct RezervacijosJuodrastis
{
    QJsonObject transportas;
    QDate nuo, iki;
    QString raktas, pasirinkimas, numeris;
    double suma = 0;
    bool testi = false;
};

class PagrindinisLangas : public QWidget
{
    enum Puslapis
    {
        Prisijungimas,
        Registracija,
        Pradzia,
        Katalogas,
        Informacija,
        Perziura,
        Mokejimas,
        Patvirtinta,
        Mano,
        Profilis,
        Pagalba,
        Apzvalga,
        Rezervacijos,
        Parkas,
        Klientai,
        Ataskaitos,
        KlientasInfo,
        RezInfo,
        AutoInfo,
        Pranesimai
    };
    struct Filtras
    {
        QString tekstas;
        int tipas = 0, busena = 0, rikiuoti = 0;
        bool laisvi = false, datos = false, juosta = false;
        QDate nuo, iki;
    };
    struct Busena
    {
        RezervacijosJuodrastis d;
        Filtras paieska, parkas, rez, klientai, mano, ataskaita;
        QString pastas;
        QJsonObject klientas, irasas, autoInfo;
        QList<Puslapis> kelias;
        QMap<int, QJsonObject> ankstesni;
        QDate juostosPradzia;
        QMap<int, int> slinktis;
    } b;
    NuomosSistema sistema;
    QStackedWidget *puslapiai;
    QWidget *sonas;
    QVBoxLayout *turinys;
    QLabel *zinute;
    QTimer laikmatis;
    Puslapis dabar = Prisijungimas;
    bool dirba = false;
    QJsonArray autoVisi, laisvi, nuomos, zmones;
    void eiti(Puslapis p, bool vidinis = false);
    void atgal();
    void meniu();
    void forma();
    void klientui();
    void nuomoti();
    void administruoti();
    void laiskai();
    void stabdyti(QJsonObject r);
    void istorija();
    void atsaukti(QJsonObject r);
    void redaguoti(QJsonObject t);
    void valyti();
    void pranesti(QString tekstas);
    bool klaida();
    void resizeEvent(QResizeEvent *) override;

  public:
    explicit PagrindinisLangas(QWidget *parent = nullptr);
    void pradeti() {}
};
