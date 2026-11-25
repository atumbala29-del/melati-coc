#pragma once

#include <QJsonObject>
#include <QPoint>
#include <QSize>
#include <QStringList>
#include <functional>
#include <optional>

// Coordinates are percentages of the captured emulator framebuffer, not the PC window.
struct ScrollStep
{
    double x = 50, y = 67, distance = 40;
    QString direction = "UP";
    int durationMs = 500, count = 1, settleMs = 180;
    QString untilRole;

    static bool isScroll(const QString &action);
    static bool parse(const QJsonObject &step, ScrollStep *result, QString *error = nullptr);
    QJsonObject toJson() const;
    QPointF endPercent() const;
    bool coordinates(const QSize &size, QPoint *from, QPoint *to, QString *error = nullptr) const;
    QString summary() const;

    struct Hooks {
        std::function<bool()> stopped;
        std::function<QSize()> screenSize;
        std::function<bool(const QString &)> hasRole;
        // nullopt means capture failed; never treat that as a missing target.
        std::function<std::optional<bool>(const QString &, const QSize &)> visible;
        std::function<bool(const QStringList &)> command;
        std::function<bool(double)> sleep;
        std::function<void(const QString &)> log;
    };
    static bool run(const QJsonObject &step, const Hooks &hooks, QString *error = nullptr);
};
