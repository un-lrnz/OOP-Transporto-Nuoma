#pragma once
#include <QNetworkAccessManager>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

/** @brief Bendravimas su Supabase per REST API. */
class DuomenuBaze
{
private:
    QNetworkAccessManager tinklas;
    QByteArray tokenas;
public:
    /** @brief Siuncia API uzklausa.
     * @param kelias API adresas.
     * @param duomenys POST duomenys, arba tuscias dokumentas GET uzklausai.
     * @return Serverio JSON atsakymas.
     */
    QJsonDocument uzklausa(const QString &kelias, const QJsonDocument &duomenys = {});
    /** @brief Prisijungia prie paskyros.
     * @param pastas El. pastas.
     * @param slaptazodis Paskyros slaptazodis.
     * @return Ar prisijungimas pavyko.
     */
    bool prisijungti(const QString &pastas, const QString &slaptazodis);
    /** @brief Isvalo prisijungimo sesija. */
    void atsijungti();
    QString klaida;
};
