#include "UpgradeRunner.h"

UpgradeRunner::Result UpgradeRunner::run(const QJsonObject &target,const Hooks &h,QString *error)
{
    if(error)error->clear();const auto steps=target.value("steps").toArray();
    if(!AutomationConfig::validateSteps(steps,true,error))return Result::Failed;
    const auto id=target.value("asset_id").toString();
    if(id.isEmpty()||!h.assetExists(id)){if(error)*error="Aset target hilang/nonaktif.";return Result::Failed;}
    QString verification;
    for(const auto &v:steps){const auto s=v.toObject();const auto asset=s.value("asset_id").toString();
        if(!asset.isEmpty()&&!h.assetExists(asset)){if(error)*error="Aset flow hilang/nonaktif: "+asset;return Result::Failed;}
        if(s.value("action")=="VERIFY_STARTED")verification=asset;
    }
    bool confirmed=false;
    for(const auto &v:steps) {
        if(h.stopped())return Result::Stopped;
        const auto s=v.toObject();const auto a=s.value("action").toString();
        if(h.log)h.log("[UPGRADE] "+a);
        bool ok=true;
        if(a=="CHECK_WORKER") {
            if (!h.checkWorkerEnabled) {
                if (h.log) h.log("[WORKER] Pemeriksaan dilewati (nonaktif di profil).");
            } else {
                if (!h.worker) { if (error) *error="Pemeriksaan Worker belum tersedia."; return Result::Failed; }
                const auto c=h.worker();
                if(!c.ready()){if(error)*error=c.valid()?"Pekerja tersedia 0. Upgrade dilewati.":c.error;return Result::Unavailable;}
            }
        } else if(a=="SELECT_TARGET")ok=h.click(id);
        else if(a=="CONFIRM_UPGRADE") {
            // A persistent pre-existing marker cannot prove this upgrade started.
            const auto before=h.visible(verification,0);
            if(!before.has_value()){if(error)*error="Layar sebelum konfirmasi tidak dapat diverifikasi.";return Result::Failed;}
            if(*before){if(error)*error="Indikator selesai sudah terlihat sebelum konfirmasi. Periksa aset verifikasi.";return Result::Failed;}
            confirmed=true; // An ADB failure after transmission has an unknown outcome: never repeat.
            ok=h.click(s.value("asset_id").toString());
        } else if(a=="VERIFY_STARTED")ok=h.visible(s.value("asset_id").toString(),s.value("value").toDouble()).value_or(false);
        else ok=h.navigation(s);
        if(!ok){if(error)*error="Langkah gagal: "+a;return h.stopped()?Result::Stopped:(confirmed?Result::Uncertain:Result::Failed);}
    }
    return Result::Completed;
}
