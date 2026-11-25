#include "ScrollStep.h"
#include <algorithm>
#include <cmath>

namespace {
bool fail(QString *error, const QString &message) { if (error) *error = message; return false; }
bool number(const QJsonObject &o, const char *key, double fallback, double low,
            double high, bool integer, double *out, QString *error)
{
    const auto value = o.value(key);
    bool ok = true;
    const double n = value.isUndefined() ? fallback : value.isDouble() ? value.toDouble()
        : value.isString() ? value.toString().toDouble(&ok) : (ok = false, 0.0);
    if (!ok || !std::isfinite(n) || n < low || n > high || (integer && std::floor(n) != n))
        return fail(error, QString("SCROLL: %1 harus %2–%3%4.").arg(key).arg(low).arg(high).arg(integer ? " (integer)" : ""));
    *out = n; return true;
}
}

bool ScrollStep::isScroll(const QString &action)
{
    const auto a = action.trimmed().toUpper();
    return a == "SCROLL" || a == "SWIPE_UP" || a == "SWIPE_DOWN";
}

bool ScrollStep::parse(const QJsonObject &step, ScrollStep *result, QString *error)
{
    const QString action = step.value("action").toString().trimmed().toUpper();
    if (!isScroll(action)) return fail(error, "Action bukan SCROLL.");
    ScrollStep s;
    if (action != "SCROLL") {
        // Preserve legacy profiles exactly; no write-time migration is needed.
        s.direction = action == "SWIPE_DOWN" ? "DOWN" : "UP";
        s.y = action == "SWIPE_DOWN" ? 27 : 67;
        const auto value = step.value("value");
        bool ok = true;
        double oldCount = value.isDouble() ? value.toDouble() : value.isString()
            ? value.toString().toDouble(&ok) : 1.0;
        if (!ok || !std::isfinite(oldCount)) oldCount = 1;
        s.count = int(std::clamp(oldCount, 1.0, 50.0));
    } else {
        s.direction = step.value("direction").toString("UP").trimmed().toUpper();
        if (!QStringList{"UP", "DOWN", "LEFT", "RIGHT"}.contains(s.direction))
            return fail(error, "Arah SCROLL tidak valid.");
        double duration, count, settle;
        if (!number(step, "x_percent", 50, 0, 100, false, &s.x, error)
            || !number(step, "y_percent", 67, 0, 100, false, &s.y, error)
            || !number(step, "distance_percent", 40, .1, 100, false, &s.distance, error)
            || !number(step, "duration_ms", 500, 100, 5000, true, &duration, error)
            || !number(step, "count", 1, 1, 50, true, &count, error)
            || !number(step, "settle_ms", 180, 0, 10000, true, &settle, error)) return false;
        s.durationMs = int(duration); s.count = int(count); s.settleMs = int(settle);
        if (step.contains("until_role") && !step.value("until_role").isString())
            return fail(error, "Role SCROLL tidak valid.");
        s.untilRole = step.value("until_role").toString().trimmed().toLower();
    }
    const auto end = s.endPercent();
    if (end.x() < 0 || end.x() > 100 || end.y() < 0 || end.y() > 100)
        return fail(error, "Ujung scroll keluar layar. Kurangi jarak atau ubah posisi awal.");
    if (result) *result = s;
    return true;
}

QPointF ScrollStep::endPercent() const
{
    return {x + (direction == "LEFT" ? -distance : direction == "RIGHT" ? distance : 0),
            y + (direction == "UP" ? -distance : direction == "DOWN" ? distance : 0)};
}

bool ScrollStep::coordinates(const QSize &size, QPoint *from, QPoint *to, QString *error) const
{
    if (size.width() < 2 || size.height() < 2) return fail(error, "Ukuran layar tidak tersedia.");
    auto point = [&](QPointF p) { return QPoint(std::clamp(qRound(size.width() * p.x() / 100), 0, size.width()-1),
        std::clamp(qRound(size.height() * p.y() / 100), 0, size.height()-1)); };
    *from = point({x, y}); *to = point(endPercent());
    return *from != *to || fail(error, "Jarak scroll terlalu pendek pada resolusi ini.");
}

QJsonObject ScrollStep::toJson() const
{
    return {{"action", "SCROLL"}, {"x_percent", x}, {"y_percent", y},
        {"direction", direction}, {"distance_percent", distance}, {"duration_ms", durationMs},
        {"count", count}, {"settle_ms", settleMs}, {"until_role", untilRole}};
}

QString ScrollStep::summary() const
{
    return QString("%1 · (%2%, %3%) · %4% · %5 ms · %6×%7")
        .arg(direction).arg(x,0,'g',4).arg(y,0,'g',4).arg(distance,0,'g',4)
        .arg(durationMs).arg(count).arg(untilRole.isEmpty() ? QString() : " · " + untilRole);
}

bool ScrollStep::run(const QJsonObject &step, const Hooks &h, QString *error)
{
    ScrollStep s;
    if (!parse(step, &s, error)) return false;
    if (h.stopped()) return false;
    if (!s.untilRole.isEmpty() && !h.hasRole(s.untilRole))
        return fail(error, "Role SCROLL belum memiliki aset: " + s.untilRole);
    const QSize size = h.screenSize();
    QPoint from, to;
    if (!s.coordinates(size, &from, &to, error)) return false;
    const auto checkTarget = [&]() -> std::optional<bool> {
        if (h.stopped()) return std::nullopt;
        return h.visible(s.untilRole, size);
    };
    for (int i = 0; i <= s.count; ++i) {
        if (h.stopped()) return false;
        // Detect before the first gesture AND after the final allowed gesture.
        if (!s.untilRole.isEmpty()) {
            const auto found = checkTarget();
            if (!found) return fail(error, "Capture SCROLL gagal atau resolusi berubah.");
            if (*found) { h.log(QString("[SCROLL] %1 ditemukan setelah %2 scroll.").arg(s.untilRole).arg(i)); return true; }
        }
        if (i == s.count) break;
        if (h.stopped()) return false;
        h.log(QString("[SCROLL %1/%2] (%3,%4) → (%5,%6), %7 ms")
            .arg(i+1).arg(s.count).arg(from.x()).arg(from.y()).arg(to.x()).arg(to.y()).arg(s.durationMs));
        if (!h.command({"shell", "input", "swipe", QString::number(from.x()), QString::number(from.y()),
            QString::number(to.x()), QString::number(to.y()), QString::number(s.durationMs)}))
            return fail(error, "Perintah ADB SCROLL gagal.");
        // New steps settle after the final swipe, too; legacy SWIPE timing is unchanged.
        if ((step.value("action").toString().toUpper() == "SCROLL" || i+1 < s.count)
            && !h.sleep(s.settleMs / 1000.0)) return false;
    }
    if (!s.untilRole.isEmpty()) return fail(error, QString("%1 tidak ditemukan setelah %2 scroll. Flow dihentikan.").arg(s.untilRole).arg(s.count));
    return !h.stopped();
}
