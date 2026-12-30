#pragma once
#include <QNetworkAccessManager>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>

/** @brief Bendravimas su Supabase per REST API. */
class DuomenuBaze
{
private:
    QNetworkAccessManager tinklas;
    QByteArray tokenas, atnaujinimoTokenas;
    qint64 galiojaIki = 0;
    QJsonDocument siusti(const QString& kelias, const QJsonDocument& duomenys, bool suSesija);
    bool issaugotiSesija(const QJsonObject& atsakymas);
    bool atnaujintiSesija();
public:
    QString klaida;
    QString naudotojoId;
    bool prisijungti(const QString& pastas, const QString& slaptazodis);
    bool registruotis(const QString& vardas, const QString& pastas, const QString& slaptazodis);
    void atsijungti();
    bool prisijunges() const { return !tokenas.isEmpty(); }
    QJsonDocument uzklausa(const QString& kelias, const QJsonDocument& duomenys = {});
    QJsonArray sarasas(const QString& kelias);
    QJsonDocument rpc(const QString& funkcija, const QJsonObject& parametrai = {});
};
