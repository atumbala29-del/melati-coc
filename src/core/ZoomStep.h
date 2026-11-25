#pragma once
#include <QJsonObject>
#include <QSize>
#include <QString>
#include <QStringList>
#include <functional>

namespace ZoomStep {
struct Hooks {
    std::function<bool()> stopped;
    std::function<QSize()> screenSize;
    std::function<bool(const QStringList &)> adbCommand;
    std::function<bool(double)> sleep;
    std::function<void(const QString &)> log;
};
// Windows host input: MEmu officially supports Ctrl + mouse wheel for multi-touch.
// This mode targets a verified MEmu instance and a percentage point on its
// game viewport. It can temporarily focus MEmu and move the OS cursor.
struct HostHooks {
    std::function<bool()> stopped;
    std::function<bool(double)> sleep;
    std::function<void(const QString &)> log;
};
QString findMemucExecutable(const QString &adbPath = {});
bool ctrlWheelZoom(const QString &memuc, int vmIndex, const QSize &display,
                   const QJsonObject &config, int count, const HostHooks &hooks,
                   QString *error = nullptr);
bool validateCenter(const QJsonObject &config, const QSize &display,
                    QString *error = nullptr);
}
