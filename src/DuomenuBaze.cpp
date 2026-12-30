#include "DuomenuBaze.hpp"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>
#include <QTimer>
#include <QDateTime>
#include <QUrl>

QJsonDocument DuomenuBaze::siusti(const QString& kelias, const QJsonDocument& duomenys, bool suSesija)
{
    klaida.clear();
    QNetworkRequest req(QUrl(QString("https://xzutcqltsyetgtlhwmav.supabase.co") + kelias));
    // Publishable raktas skirtas viesai kliento programai. Slapto rakto cia nera.
    req.setRawHeader("apikey", "sb_publishable_r4CJzs8V3JxyFgRTGpSt0Q_u5BKip6h");
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    if (suSesija && !tokenas.isEmpty())
        req.setRawHeader("Authorization", "Bearer " + tokenas);
    auto* reply = duomenys.isNull() ? tinklas.get(req) : tinklas.post(req, duomenys.toJson(QJsonDocument::Compact));
    QEventLoop ciklas;
    QTimer laikmatis;
    laikmatis.setSingleShot(true);
    QObject::connect(&laikmatis, &QTimer::timeout, reply, &QNetworkReply::abort);
    QObject::connect(reply, &QNetworkReply::finished, &ciklas, &QEventLoop::quit);
    laikmatis.start(20000);
    // Kol laukiama atsakymo, kito mygtuko spausti negalima.
    if (!reply->isFinished()) ciklas.exec(QEventLoop::ExcludeUserInputEvents);
    QByteArray tekstas = reply->readAll();
    QJsonParseError jsonKlaida;
    auto ats = QJsonDocument::fromJson(tekstas, &jsonKlaida);
    int statusas = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || statusas < 200 || statusas >= 300)
    {
        auto obj = ats.object();
        klaida = obj.value("message").toString(obj.value("msg").toString(
            obj.value("error_description").toString(reply->errorString())));
        if (klaida.isEmpty()) klaida = "Serverio uzklausa nepavyko";
    }
    else if (!tekstas.isEmpty() && jsonKlaida.error != QJsonParseError::NoError)
        klaida = "Neteisingas serverio atsakymas";
    reply->deleteLater();
    return ats;
}

bool DuomenuBaze::issaugotiSesija(const QJsonObject& ats)
{
    auto t = ats.value("access_token").toString().toUtf8();
    auto refresh = ats.value("refresh_token").toString().toUtf8();
    auto id = ats.value("user").toObject().value("id").toString();
    if (t.isEmpty() || refresh.isEmpty() || id.isEmpty()) return false;
    tokenas = t;
    atnaujinimoTokenas = refresh;
    naudotojoId = id;
    galiojaIki = QDateTime::currentSecsSinceEpoch() + ats.value("expires_in").toInt(3600);
    return true;
}

bool DuomenuBaze::atnaujintiSesija()
{
    auto ats = siusti("/auth/v1/token?grant_type=refresh_token",
        QJsonDocument(QJsonObject{{"refresh_token",QString::fromUtf8(atnaujinimoTokenas)}}), false);
    if (klaida.isEmpty() && issaugotiSesija(ats.object())) return true;
    tokenas.clear(); atnaujinimoTokenas.clear(); naudotojoId.clear();
    klaida = "Sesija baigesi. Prisijunkite is naujo.";
    return false;
}

QJsonDocument DuomenuBaze::uzklausa(const QString& kelias, const QJsonDocument& duomenys)
{
    if (prisijunges() && QDateTime::currentSecsSinceEpoch() >= galiojaIki - 60 && !atnaujintiSesija())
        return {};
    return siusti(kelias, duomenys, true);
}

bool DuomenuBaze::prisijungti(const QString& pastas, const QString& slaptazodis)
{
    auto ats = siusti("/auth/v1/token?grant_type=password",
        QJsonDocument(QJsonObject{{"email",pastas.trimmed().toLower()},{"password",slaptazodis}}), false);
    if (!klaida.isEmpty()) return false;
    if (issaugotiSesija(ats.object())) return true;
    klaida = "Nepavyko gauti prisijungimo sesijos";
    return false;
}

bool DuomenuBaze::registruotis(const QString& vardas, const QString& pastas, const QString& slaptazodis)
{
    siusti("/auth/v1/signup", QJsonDocument(QJsonObject{{"email",pastas.trimmed().toLower()},
        {"password",slaptazodis},{"data",QJsonObject{{"vardas",vardas.trimmed()}}}}), false);
    return klaida.isEmpty();
}

void DuomenuBaze::atsijungti()
{
    if (prisijunges()) siusti("/auth/v1/logout?scope=local", QJsonDocument(QJsonObject{}), true);
    // Sesija isvaloma net jei tuo metu nera interneto.
    tokenas.clear(); atnaujinimoTokenas.clear(); naudotojoId.clear(); galiojaIki = 0;
}

QJsonArray DuomenuBaze::sarasas(const QString& kelias)
{
    QJsonArray visi;
    // Duomenu baze gali riboti vieno atsakymo eiluciu skaiciu.
    for (int pos = 0; ; )
    {
        auto ats = uzklausa(kelias + (kelias.contains('?') ? "&" : "?") +
            "limit=200&offset=" + QString::number(pos));
        if (!klaida.isEmpty()) return {};
        if (!ats.isArray()) { klaida = "Negautas duomenu sarasas"; return {}; }
        const auto dalis = ats.array();
        for (const auto& eil : dalis) visi.append(eil);
        if (dalis.size() < 200) break;
        pos += int(dalis.size());
    }
    return visi;
}

QJsonDocument DuomenuBaze::rpc(const QString& funkcija, const QJsonObject& parametrai)
{
    return uzklausa("/rest/v1/rpc/" + funkcija, QJsonDocument(parametrai));
}
