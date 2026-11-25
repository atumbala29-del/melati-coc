#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    application.setStyle(QStringLiteral("Fusion"));

    QCoreApplication::setOrganizationName(QStringLiteral("Melati"));
#ifdef MELATI_DEVELOPER_OFFLINE
    QCoreApplication::setApplicationName(QStringLiteral("MelatiDeveloper"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Melati Developer Offline"));
#else
    QCoreApplication::setApplicationName(QStringLiteral("Melati"));
#endif
    QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));

    MainWindow window;
    window.show();

    return application.exec();
}
