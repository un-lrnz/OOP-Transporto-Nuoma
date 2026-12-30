#include "PagrindinisLangas.hpp"
#include "NuomosSistema.hpp"
#include <QApplication>
#include <QFile>
#include <QTimer>
#include <QDateTime>
#include <QTimeZone>
#include <exception>

int main(int argc, char* argv[])
{
    QApplication programa(argc,argv);
    QFile stilius(":/style.qss");
    if (stilius.open(QIODevice::ReadOnly)) programa.setStyleSheet(QString::fromUtf8(stilius.readAll()));
    PagrindinisLangas langas;
    // CI patikrina ar langas su visais meniu susikuria.
    if (programa.arguments().contains("--self-test"))
    {
        langas.show();
        programa.processEvents();
        return 0;
    }
    if (programa.arguments().contains("--api-test"))
    {
        NuomosSistema sistema;
        auto t=sistema.transportas(false);
        if (!sistema.klaida().isEmpty()) return 1;
        try
        {
            for (const auto& eil : t)
                if (sistema.transportoObjektas(eil.toObject())->apskaiciuotiKaina(3)<=0) return 2;
        }
        catch (const std::exception&) { return 2; }
        auto data=QDateTime::currentDateTimeUtc().toTimeZone(QTimeZone("Europe/Vilnius")).date();
        if (!data.isValid()) data=QDate::currentDate();
        sistema.transportas(false,data.addDays(1).toString(Qt::ISODate),data.addDays(2).toString(Qt::ISODate));
        return sistema.klaida().isEmpty() ? 0 : 3;
    }
    langas.show();
    QTimer::singleShot(0,&langas,[&langas]{langas.pradeti();});
    return programa.exec();
}
