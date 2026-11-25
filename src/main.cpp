#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <opencv2/core.hpp>

int main(int argc, char *argv[])
{
    // Two independent runtime workers should not each create an OpenCV thread pool.
    // Set this once before any workers start; do not change it during processing.
    cv::setNumThreads(1);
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
