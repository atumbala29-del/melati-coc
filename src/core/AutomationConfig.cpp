#include "AutomationConfig.h"
#include "ScrollStep.h"
#include <QRegularExpression>
#include <QSet>
#include <algorithm>
#include <cmath>

QList<AutomationConfig::NumberSetting> AutomationConfig::numberSettings()
{
    return {
        {"max_restarts","Batas restart berturut-turut",3,0,20,0},
        {"restart_delay","Jeda restart (s)",5,1,120,1},
        {"cold_launch_wait","Tunggu buka game (s)",30,5,180,1},
        {"zoom_steps","Jumlah zoom otomatis",6,1,20,0},
        {"wall_check_attacks","Cek Gold/Elixir tiap N attack",1,1,1000,0},
        {"zoom_center_x","Pusat Zoom X (%)",50,5,95,0},
        {"zoom_center_y","Pusat Zoom Y (%)",50,5,95,0},
        {"zoom_start_radius","Zoom pinch: radius awal (%)",30,5,45,0},
        {"zoom_end_radius","Zoom pinch: radius akhir (%)",8,1,30,0},
        {"zoom_duration_ms","Zoom pinch: durasi (ms)",500,100,3000,0},
        {"zoom_pinch_rotation","Pinch: rotasi mapping (0/1/2/3 x 90 derajat)",0,0,3,0},
        {"zoom_step_delay_ms","Zoom: jeda antar gerakan (ms)",80,0,2000,0},
        {"zoom_settle_ms","Zoom: jeda sesudah selesai (ms)",350,0,5000,0},
        {"next_wait","Jeda Next Enemy (s)",6,0,60,1},
        {"home_wait","Jeda Return Home (s)",5,0,60,1},
        {"rest_min","Istirahat minimum (s)",2,0,120,1},
        {"rest_max","Istirahat maksimum (s)",4,0,120,1},
        {"rank_forward","Forward Rank setelah (s)",120,0,600,0},
        {"legacy_hero","Skill hero bawaan setelah (s)",10,0,180,1},
        // Legacy Massive Wave dulu mengirim hingga 50 input tap beruntun
        // tanpa jeda. Pisahkan jeda setelah select, antar drop, dan antar grup.
        {"legacy_wave_select_ms","Legacy Wave: jeda setelah pilih pasukan (ms)",250,0,1500,0},
        {"legacy_wave_drop_ms","Legacy Wave: jeda antar drop (ms)",160,0,1000,0},
        {"legacy_wave_group_ms","Legacy Wave: jeda antar grup (ms)",300,0,3000,0},
        {"legacy_wave_group_size","Legacy Wave: jumlah drop per grup",4,1,6,0},
        {"battle_popup_interval","Battle Popup: interval scan (s)",2.0,0.5,10.0,1},
        {"wall_add","Batas Add Wall",50,1,200,0},
        {"wall_remove","Batas Remove Wall",3,1,50,0},
        {"wall_cycles","Batas putaran Wall",2,1,2,0},
        {"wall_wait","Jeda aksi Wall (s)",0.5,0.1,10,2},
        {"upgrade_limit","Batas target upgrade per siklus",5,1,30,0}
    };
}

QList<AutomationConfig::NumberSetting> AutomationConfig::priceColorSettings()
{
    return {
        {"price_red_percent","Minimum merah (%)",4,0.5,50,1},
        {"price_white_percent","Minimum putih (%)",1.2,0.5,50,1},
        {"price_red_hue","Toleransi hue merah (0–179)",14,1,30,0},
        {"price_red_saturation","Saturasi minimum merah",75,30,255,0},
        {"price_red_value","Kecerahan minimum merah",85,30,255,0},
        {"price_white_saturation","Saturasi maksimum putih",70,0,150,0},
        {"price_white_value","Kecerahan minimum putih",190,100,255,0}
    };
}

double AutomationConfig::number(const QJsonObject &input,const QString &key)
{
    for(const auto &s:numberSettings()+priceColorSettings()) if(key==QLatin1String(s.key)) {
        double v=input.value(key).toDouble(s.initial);
        if(!std::isfinite(v)) v=s.initial;
        v=std::clamp(v,s.minimum,s.maximum);
        return s.decimals ? v : std::floor(v);
    }
    return 0;
}

QJsonArray AutomationConfig::defaultEventSteps()
{
    QJsonArray result;
    for(int i=1;i<=5;++i) {
        result.append(QJsonObject{{"action","CLICK_ROLE"},{"role",QString("event_step_%1").arg(i)},
            {"value",1},{"optional",true}});
        result.append(QJsonObject{{"action","WAIT"},{"value",0.65}});
    }
    return result;
}
QJsonArray AutomationConfig::defaultUpgradeSteps()
{
    return {QJsonObject{{"action","CHECK_WORKER"}},QJsonObject{{"action","SELECT_TARGET"}},
        QJsonObject{{"action","WAIT"},{"value",0.5}},
        QJsonObject{{"action","CLICK_ASSET"},{"asset_id",""}},
        QJsonObject{{"action","WAIT"},{"value",0.5}},
        QJsonObject{{"action","CONFIRM_UPGRADE"},{"asset_id",""}},
        QJsonObject{{"action","VERIFY_STARTED"},{"asset_id",""},{"value",10}},
        QJsonObject{{"action","ADB_BACK"}},QJsonObject{{"action","WAIT"},{"value",0.5}}};
}
QString AutomationConfig::upgradeMoreCostKey(const QString &role)
{
    if (role == "upgrade_gold" || role == "gold")
        return "upgrade_more_gold_cost_rect";
    if (role == "upgrade_elixir" || role == "elixir")
        return "upgrade_more_elixir_cost_rect";
    return {};
}

bool AutomationConfig::validUpgradeMoreCostRect(const QJsonArray &rect)
{
    if (rect.size() != 4) return false;
    double v[4];
    for (int i=0; i<4; ++i) {
        if (!rect[i].isDouble()) return false;
        v[i] = rect[i].toDouble();
        if (!std::isfinite(v[i])) return false;
    }
    const double eps = 1e-6;
    return v[0] >= 0 && v[1] >= 0 &&
        v[2] >= 0.005 && v[3] >= 0.005 &&
        v[0]+v[2] <= 1.0+eps && v[1]+v[3] <= 1.0+eps;
}

QJsonArray AutomationConfig::upgradeMoreCostRect(const QJsonObject &config, const QString &role)
{
    const QString key = upgradeMoreCostKey(role);
    if (key.isEmpty()) return {};
    const auto rect = config.value(key).toArray();
    return validUpgradeMoreCostRect(rect) ? rect : QJsonArray();
}

QJsonObject AutomationConfig::normalized(const QJsonObject &input)
{
    auto r=input;r["version"]=1;
    // The old Single Wall setting must not remain in migrated profile data.
    r.remove("wall_consecutive");
    for(const auto &s:numberSettings()+priceColorSettings()) r[s.key]=number(input,s.key);
    if(r["rest_max"].toDouble()<r["rest_min"].toDouble())r["rest_max"]=r["rest_min"];
    // Reject invalid custom crops so corrupted configurations revert to AUTO.
    for (const QString &role : {QString("upgrade_gold"), QString("upgrade_elixir")}) {
        const QString key = upgradeMoreCostKey(role);
        const QJsonArray rect = upgradeMoreCostRect(input, role);
        if (rect.isEmpty()) r.remove(key);
        else r[key] = rect;
    }
    // Global gate for Wall, Building, Hero and Troops.
    // Legacy values migrate from the last-saved active profile once.
    r["check_worker_before_upgrade"]=input.value("check_worker_before_upgrade").toBool(true);
    r["auto_zoom"]=input.value("auto_zoom").toBool(true);
    // Legacy ADB_PINCH profiles migrate automatically. Android's input swipe
    // sends independent gestures rather than true multitouch in common MEmu
    // installations, resulting in unwanted camera panning instead of zoom.
    r["zoom_method"]=(input.value("zoom_method").toString()=="MEMU_WHEEL" ? "MEMU_WHEEL" :
        input.value("zoom_method").toString()=="CUSTOM_PINCH" ? "CUSTOM_PINCH" : "MEMU");
    // Avoid a zero-length or reversed pinch gesture.
    if (r.value("zoom_end_radius").toDouble() >= r.value("zoom_start_radius").toDouble())
        r["zoom_end_radius"]=std::max(1.0, r.value("zoom_start_radius").toDouble()-1.0);
    auto priority=input.value("wall_resource").toString("GOLD");
    r["wall_resource"]=(priority=="ELIXIR"?priority:QString("GOLD"));
    if(!input.contains("event_steps"))r["event_steps"]=defaultEventSteps();
    QJsonArray order;for(const auto &v:upgradeOrder(input))order.append(v);r["upgrade_order"]=order;
    return r;
}
QStringList AutomationConfig::upgradeOrder(const QJsonObject &input)
{
    QStringList result;const QStringList valid{"building","hero","troops","wall"};
    for(const auto &v:input.value("upgrade_order").toArray()) {
        const auto key=v.toString();if(valid.contains(key)&&!result.contains(key))result<<key;
    }
    for(const auto &key:valid)if(!result.contains(key))result<<key;
    return result;
}
WorkerCount AutomationConfig::parseWorkerCount(const QString &raw)
{
    WorkerCount r;r.raw=raw.trimmed();
    static const QRegularExpression re(QStringLiteral("^\\s*([0-9]{1,2})\\s*/\\s*([0-9]{1,2})\\s*$"));
    const auto m=re.match(raw);
    if(!m.hasMatch()){r.error="Penghitung tidak terbaca sebagai tersedia/total.";return r;}
    r.available=m.captured(1).toInt();r.total=m.captured(2).toInt();
    if(r.total<=0||r.available>r.total)r.error="Angka pekerja tidak valid.";
    return r;
}
WorkerCount AutomationConfig::agreeWorkerCounts(const QString &first,const QString &second)
{
    auto a=parseWorkerCount(first);const auto b=parseWorkerCount(second);
    if(!a.valid()||!b.valid()||a.available!=b.available||a.total!=b.total) {
        a.available=-1;a.total=-1;a.error="Hasil OCR penghitung tidak konsisten. Upgrade dilewati.";
    }
    return a;
}
QRect AutomationConfig::counterRect(const QJsonObject &counter,const QPoint &anchor,const QSize &frame)
{
    const auto a=counter.value("rect").toArray();if(a.size()!=4||frame.isEmpty())return {};
    for(const auto &v:a)if(!v.isDouble()||!std::isfinite(v.toDouble()))return {};
    const int w=qRound(a[2].toDouble()*frame.width()),h=qRound(a[3].toDouble()*frame.height());
    if(w<4||h<4)return {};
    QRect r(anchor.x()+qRound(a[0].toDouble()*frame.width()),anchor.y()+qRound(a[1].toDouble()*frame.height()),w,h);
    return QRect(QPoint(0,0),frame).contains(r)?r:QRect();
}
bool AutomationConfig::restartAllowed(int used,int maximum){return used>=0&&used<std::clamp(maximum,0,20);}

bool AutomationConfig::validateSteps(const QJsonArray &steps,bool upgrade,QString *error)
{
    auto fail=[&](const QString &e){if(error)*error=e;return false;};
    if(error)error->clear();if(steps.size()>100)return fail("Maksimum 100 langkah.");
    bool checked=false,selected=false,confirmed=false,verified=false;
    for(int i=0;i<steps.size();++i) {
        if(!steps[i].isObject())return fail("Format langkah tidak valid.");
        const auto s=steps[i].toObject();const auto a=s.value("action").toString();QString reason;
        if(ScrollStep::isScroll(a)){if(!ScrollStep::parse(s,nullptr,&reason))return fail(reason);}
        else if(a=="WAIT"||a=="VERIFY_STARTED") {
            double v=s.value("value").toDouble(-1);
            if(!std::isfinite(v)||v<0||v>120||(a=="VERIFY_STARTED"&&v<0.5))return fail("Jeda/timeout tidak valid.");
        } else if(a!="CLICK_ROLE"&&a!="CLICK_ASSET"&&a!="ADB_BACK"&&a!="CHECK_WORKER"&&a!="SELECT_TARGET"&&a!="CONFIRM_UPGRADE")return fail("Aksi tidak dikenal: "+a);
        if(a=="CLICK_ROLE"&&s.value("role").toString().trimmed().isEmpty())return fail("Pilih role.");
        if((a=="CLICK_ASSET"||a=="CONFIRM_UPGRADE"||a=="VERIFY_STARTED")&&s.value("asset_id").toString().trimmed().isEmpty())return fail("Pilih aset untuk "+a);
        if(upgrade&&s.value("optional").toBool())return fail("Langkah upgrade tidak boleh opsional.");
        if(!upgrade&&(a=="CHECK_WORKER"||a=="SELECT_TARGET"||a=="CONFIRM_UPGRADE"||a=="VERIFY_STARTED"))return fail("Aksi hanya untuk flow upgrade.");
        if(confirmed&&!verified&&a!="WAIT"&&a!="VERIFY_STARTED")return fail("Sesudah konfirmasi wajib verifikasi sebelum aksi lain.");
        if(a=="CHECK_WORKER"){if(selected||confirmed)return fail("Cek pekerja harus sebelum memilih target.");checked=true;}
        if(a=="SELECT_TARGET"){if(!checked||selected||confirmed)return fail("Pilih target satu kali setelah CHECK_WORKER.");selected=true;}
        if(a=="CONFIRM_UPGRADE"){if(!selected||confirmed)return fail("Konfirmasi satu kali setelah SELECT_TARGET.");confirmed=true;}
        if(a=="VERIFY_STARTED"){if(!confirmed||verified)return fail("Verifikasi wajib setelah konfirmasi.");verified=true;}
    }
    if(upgrade&&(!checked||!selected||!confirmed||!verified))return fail("Wajib CHECK_WORKER, SELECT_TARGET, CONFIRM_UPGRADE, VERIFY_STARTED secara berurutan.");
    return true;
}

bool AutomationConfig::wallCheckDue(qint64 completedBattles, qint64 lastCheckedBattle,
                                    bool hasChecked, int everyAttacks)
{
    return !hasChecked || (completedBattles-lastCheckedBattle) >= std::max(1,everyAttacks);
}

QString AutomationConfig::chooseUnusedResource(bool goldActive, bool elixirActive,
                                               bool usedGold, bool usedElixir, bool preferElixir)
{
    if (preferElixir && elixirActive && !usedElixir) return "ELIXIR";
    if (goldActive && !usedGold) return "GOLD";
    if (elixirActive && !usedElixir) return "ELIXIR";
    return {};
}

int AutomationConfig::wallSelectionAfterAction(int selected, const QString &action)
{
    if (action == "UPGRADE_MORE") return 1;
    if (action == "ADD_WALL") return std::max(1,selected+1);
    if (action == "REMOVE_WALL") return std::max(1,selected-1);
    return std::max(0,selected);
}
