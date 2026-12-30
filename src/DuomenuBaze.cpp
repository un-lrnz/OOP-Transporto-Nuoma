#include "DuomenuBaze.hpp"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QTimer>
#include <QUrl>

QJsonDocument DuomenuBaze::uzklausa(const QString &kelias, const QJsonDocument &duomenys)
{
    klaida.clear();
    QNetworkRequest req(QUrl(QString("https://xzutcqltsyetgtlhwmav.supabase.co") + kelias));
    req.setRawHeader("apikey", "sb_publishable_r4CJzs8V3JxyFgRTGpSt0Q_u5BKip6h");
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!tokenas.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + tokenas);
    req.setTransferTimeout(15000);
    QNetworkReply *reply = duomenys.isNull() ? tinklas.get(req) : tinklas.post(req, duomenys.toJson(QJsonDocument::Compact));
    QEventLoop ciklas;
    QObject::connect(reply, &QNetworkReply::finished, &ciklas, &QEventLoop::quit);
    if (!reply->isFinished()) ciklas.exec();
    auto ats = QJsonDocument::fromJson(reply->readAll());
    if (reply->error() != QNetworkReply::NoError)
        klaida = ats.object().value("message").toString(reply->errorString());
    reply->deleteLater();
    return ats;
}

bool DuomenuBaze::prisijungti(const QString &pastas, const QString &slaptazodis)
{
    tokenas.clear();
    auto ats = uzklausa("/auth/v1/token?grant_type=password", QJsonDocument(QJsonObject{{"email", pastas}, {"password", slaptazodis}}));
    tokenas = ats.object().value("access_token").toString().toUtf8();
    return klaida.isEmpty() && !tokenas.isEmpty();
}

void DuomenuBaze::atsijungti()
{
    tokenas.clear();
}
