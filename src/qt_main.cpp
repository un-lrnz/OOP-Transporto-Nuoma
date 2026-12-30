#include "PagrindinisLangas.hpp"
#include "NuomosSistema.hpp"
#include <QApplication>
#include <QFile>
#include <QTimer>

int main(int argc, char* argv[])
{
    QApplication programa(argc,argv);
    QFile stilius(":/style.qss");
    if (stilius.open(QIODevice::ReadOnly)) programa.setStyleSheet(QString::fromUtf8(stilius.readAll()));
    PagrindinisLangas langas;
    // CI patikrina ar langas su visais meniu susikuria.
    if (programa.arguments().contains("--self-test")) return 0;
    if (programa.arguments().contains("--api-test"))
    {
        NuomosSistema sistema;
        auto t=sistema.transportas(false);
        return sistema.klaida().isEmpty() && !t.isEmpty() ? 0 : 1;
    }
    langas.show();
    QTimer::singleShot(0,&langas,[&langas]{langas.pradeti();});
    return programa.exec();
}
