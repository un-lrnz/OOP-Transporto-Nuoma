#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>

/** @brief Paleidzia pradini grafini programos langa.
 * @param argc Komandines eilutes argumentu skaicius.
 * @param argv Komandines eilutes argumentai.
 * @return Programos baigimo kodas.
 */
int main(int argc, char *argv[])
{
    QApplication programa(argc, argv);
    QWidget langas;
    langas.setWindowTitle("Transporto nuoma");
    langas.resize(800, 500);
    auto *isdestymas = new QVBoxLayout(&langas);
    auto *antraste = new QLabel("Transporto nuomos sistema");
    auto *busena = new QLabel("Pradinis Qt langas. REST API dar neprijungta.");
    auto *uzdaryti = new QPushButton("Uzdaryti");
    isdestymas->addWidget(antraste);
    isdestymas->addWidget(busena);
    isdestymas->addStretch();
    isdestymas->addWidget(uzdaryti);
    langas.setStyleSheet("QWidget { background: #efb900; color: #111111; font-size: 18px; } QPushButton { background: #111111; color: white; padding: 12px; }");
    QObject::connect(uzdaryti, &QPushButton::clicked, &langas, &QWidget::close);
    langas.show();
    return programa.exec();
}
