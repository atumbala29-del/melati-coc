#include "WallFlowStore.h"
#include "ScrollStep.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QLockFile>
#include <QSaveFile>
#include <cmath>

QJsonArray WallFlowStore::defaults()
{
    ScrollStep scroll;
    scroll.y = 74; scroll.distance = 37; scroll.count = 10;
    scroll.settleMs = 1200; scroll.untilRole = "wall_item";
    return {QJsonObject{{"action","CHECK_WORKER"}},QJsonObject{{"action","CLICK_ROLE"},{"role","builder"},{"value",1},{"skippable",false}},
        QJsonObject{{"action","WAIT"},{"value",.2}}, scroll.toJson(),
        QJsonObject{{"action","CLICK_ROLE"},{"role","wall_item"},{"value",1},{"skippable",false}},
        QJsonObject{{"action","WAIT"},{"value",.35}},
        QJsonObject{{"action","CLICK_ROLE"},{"role","close_popup"},{"value",1},{"skippable",true}},
        QJsonObject{{"action","WAIT"},{"value",.35}}};
}

QJsonObject WallFlowStore::upgraded(const QJsonObject &input)
{
    auto root=input;
    if (root.value("version").toInt(1)>=3) return root;
    auto steps=root.value("steps").toArray();
    if (!steps.isEmpty()) {
        bool checked=false;
        for (const auto &v:steps) if (v.toObject().value("action")=="CHECK_WORKER") checked=true;
        if (!checked) steps.prepend(QJsonObject{{"action","CHECK_WORKER"}});
        int selection=-1;
        for (int i=0;i<steps.size();++i) {
            auto s=steps[i].toObject();
            if (s.value("action")=="CLICK_ROLE" && s.value("role")=="wall_item") {
                selection=i;s["skippable"]=false;steps[i]=s;
            }
        }
        if (selection<0) {
            selection=steps.size();
            steps.append(QJsonObject{{"action","CLICK_ROLE"},{"role","wall_item"},{"value",1},{"skippable",false}});
        }
        bool closesAfter=false;
        for (int i=selection+1;i<steps.size();++i) {
            const auto s=steps[i].toObject();
            if (s.value("action")=="CLICK_ROLE" && s.value("role")=="close_popup") closesAfter=true;
        }
        if (!closesAfter) {
            steps.insert(selection+1,QJsonObject{{"action","WAIT"},{"value",.35}});
            steps.insert(selection+2,QJsonObject{{"action","CLICK_ROLE"},{"role","close_popup"},{"value",1},{"skippable",true}});
            steps.insert(selection+3,QJsonObject{{"action","WAIT"},{"value",.35}});
        }
    }
    root["steps"]=steps;root["version"]=3;
    return root;
}

bool WallFlowStore::validate(const QJsonArray &steps, QString *error)
{
    if (error) error->clear();
    bool checked=false, selected=false;
    if (steps.size() > 100) { if (error) *error = "Maksimum 100 langkah Wall."; return false; }
    for (int i=0; i<steps.size(); ++i) {
        const auto step = steps[i].toObject();
        const auto action = step.value("action").toString().trimmed().toUpper();
        QString reason;
        if (ScrollStep::isScroll(action)) ScrollStep::parse(step, nullptr, &reason);
        else if (action == "CHECK_WORKER") checked=true;
        else if (action == "CLICK_ROLE") {
            if (step.value("role").toString().trimmed().isEmpty()) reason = "Pilih role.";
            const double v = step.value("value").toDouble(-1);
            if (!std::isfinite(v) || v < 1 || v > 50 || std::floor(v) != v) reason = "Jumlah klik harus 1–50.";
            if (step.value("role")=="wall_item") {
                if (!checked || selected || v!=1 || step.value("skippable").toBool())
                    reason="Wall wajib dipilih satu kali setelah CHECK_WORKER, tanpa opsi lewati.";
                selected=true;
            }
        } else if (action == "WAIT") {
            const double v = step.value("value").toDouble(-1);
            if (!std::isfinite(v) || v < 0 || v > 60) reason = "Jeda harus 0–60 detik.";
        } else reason = "Aksi Wall tidak valid: " + action;
        if (!reason.isEmpty()) { if (error) *error = QString("Step %1: %2").arg(i+1).arg(reason); return false; }
    }
    if(!steps.isEmpty()) {
        if(!checked){if(error)*error="Flow Wall wajib memiliki CHECK_WORKER.";return false;}
        if(!selected){if(error)*error="Flow Wall wajib memiliki CLICK_ROLE wall_item.";return false;}
    }
    return true;
}

bool WallFlowStore::run(const QJsonArray &steps,const Hooks &hooks,QString *error)
{
    if (!validate(steps,error) || steps.isEmpty() || !hooks.execute || !hooks.stopped) return false;
    for (int i=0;i<steps.size();++i) {
        if (hooks.stopped()) return false;
        const auto s=steps[i].toObject();
        const auto role=s.value("role").toString();
        if (hooks.log) hooks.log(QString("[WALL FLOW %1/%2] %3 %4").arg(i+1).arg(steps.size()).arg(s.value("action").toString(),role));
        const auto result=hooks.execute(s);
        if (hooks.stopped()) return false;
        if (result==StepResult::Success) continue;
        // Only an absent optional visual may be skipped. Capture/ADB failure stops.
        if (result==StepResult::Missing && s.value("action")=="CLICK_ROLE" && s.value("skippable").toBool()) {
            if (hooks.log) hooks.log(QString("[WALL FLOW] %1 tidak terlihat; langkah opsional dilewati.").arg(role));
            continue;
        }
        if (error) *error=QString("Step %1 gagal: %2 %3. Upgrade dihentikan.").arg(i+1).arg(s.value("action").toString(),role);
        return false;
    }
    return true;
}

QJsonObject WallFlowStore::load(const QString &path, QString *error)
{
    if (error) error->clear();
    if (!QFileInfo::exists(path)) return {{"version",3},{"steps",defaults()}};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) { if (error) *error = file.errorString(); return {}; }
    QJsonParseError parseError;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()
        || !doc.object().value("steps").isArray()) {
        if (error) *error = "File Flow Wall tidak valid. Periksa atau reset melalui Tools.";
        return {};
    }
    auto root = upgraded(doc.object());
    if (!validate(root.value("steps").toArray(), error)) return {};
    // An explicitly empty array disables wall preparation; never reinstate defaults silently.
    return root;
}

bool WallFlowStore::save(const QString &path, const QJsonObject &root, QString *error)
{
    if (!root.value("steps").isArray() || !validate(root.value("steps").toArray(), error)) return false;
    if (path.isEmpty()) { if (error) *error = "Path Flow Wall kosong."; return false; }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QLockFile lock(path + ".lock"); lock.setStaleLockTime(30000);
    if (!lock.tryLock(1000)) { if (error) *error = "Flow Wall sedang ditulis aplikasi lain."; return false; }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { if (error) *error = file.errorString(); return false; }
    auto current=root;current["version"]=3;
    const auto bytes = QJsonDocument(current).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size() || !file.commit()) { if (error) *error = file.errorString(); return false; }
    return true;
}
