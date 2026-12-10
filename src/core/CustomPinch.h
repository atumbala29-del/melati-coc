#pragma once
// Experimental, opt-in Linux MT Protocol B. No parallel input swipe, host mouse,
// root changes, external helper or guessed /dev/input/event index.
#include "AutomationConfig.h"
#include "ZoomStep.h"
#include <QByteArray>
#include <QFileInfo>
#include <QJsonArray>
#include <QPointF>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace CustomPinch {
struct Axis { int min = 0, max = 0; bool valid = false; };
struct Device {
    QString path;
    // Qt defines slots as a macro; do not use it as a C++ identifier.
    Axis x, y, touchSlots, tracking, pressure, major;
    bool direct = false, button = false;
};
inline Axis axis(const QString &block, const QString &name)
{
    const QRegularExpression re(QStringLiteral("\\b%1\\s*:\\s*value\\s+-?\\d+,\\s*min\\s+(-?\\d+),\\s*max\\s+(-?\\d+)").arg(name));
    const auto m = re.match(block);
    if (!m.hasMatch()) return {};
    bool a=false,b=false;
    const int lo=m.captured(1).toInt(&a), hi=m.captured(2).toInt(&b);
    return {lo,hi,a && b && hi>lo};
}
inline QVector<Device> devices(const QString &output)
{
    QVector<Device> result;
    const QRegularExpression re(QStringLiteral("(?:^|\\n)\\s*add device\\s+\\d+:\\s*(/dev/input/event\\d+)\\s*(?=\\r?\\n|$)"));
    auto it=re.globalMatch(output);
    QList<QRegularExpressionMatch> matches;
    while(it.hasNext()) matches.append(it.next());
    for(qsizetype i=0;i<matches.size();++i) {
        const auto &m=matches.at(i);
        const auto end=i+1<matches.size()?matches.at(i+1).capturedStart():output.size();
        const QString block=output.mid(m.capturedEnd(),end-m.capturedEnd());
        Device d;
        d.path=m.captured(1); d.direct=block.contains("INPUT_PROP_DIRECT");
        d.button=block.contains("BTN_TOUCH");
        d.x=axis(block,"ABS_MT_POSITION_X"); d.y=axis(block,"ABS_MT_POSITION_Y");
        d.touchSlots=axis(block,"ABS_MT_SLOT"); d.tracking=axis(block,"ABS_MT_TRACKING_ID");
        d.pressure=axis(block,"ABS_MT_PRESSURE"); d.major=axis(block,"ABS_MT_TOUCH_MAJOR");
        if(d.direct && d.x.valid && d.y.valid && d.touchSlots.valid && d.touchSlots.min==0 &&
           d.touchSlots.max>=1 && d.tracking.valid && d.tracking.min<=1 && d.tracking.max>=2)
            result.append(d);
    }
    return result;
}
inline bool points(const QJsonObject &cfg, const QSize &size, QVector<QPointF> *out=nullptr, QString *error=nullptr)
{
    const auto fail=[&](const QString &s){if(error)*error=s;return false;};
    const auto a=cfg.value("zoom_pinch_points").toArray();
    if(a.size()!=8 || size.width()<100 || size.height()<100)
        return fail("Pilih empat titik pinch dari screenshot terlebih dahulu.");
    QVector<QPointF> p;
    for(int i=0;i<8;i+=2) {
        if(!a[i].isDouble() || !a[i+1].isDouble())return fail("Koordinat pinch tidak valid.");
        const double x=a[i].toDouble(),y=a[i+1].toDouble();
        if(!std::isfinite(x)||!std::isfinite(y)||x<.02||x>.98||y<.02||y>.98)
            return fail("Titik pinch harus berada di dalam area 2-98% layar.");
        p.append(QPointF(x,y));
    }
    const auto pixel=[&](QPointF q){return QPointF(q.x()*size.width(),q.y()*size.height());};
    const auto length=[](QPointF q){return std::hypot(q.x(),q.y());};
    const QPointF a0=pixel(p[0]),a1=pixel(p[1]),b0=pixel(p[2]),b1=pixel(p[3]);
    const QPointF before=b0-a0,after=b1-a1,delta=after-before;
    const double start=length(before),finish=length(after);
    if(start<40 || finish<12 || finish>start*.85 || length(a1-a0)<8 || length(b1-b0)<8 ||
       QPointF::dotProduct(after,delta)>0)
        return fail("Kedua jari harus bergerak mendekat, tidak berpotongan dan tidak bertemu.");
    if(out)*out=p;
    return true;
}
inline QPointF rotate(QPointF p,int quarterTurns)
{
    switch(quarterTurns){case 1:return {p.y(),1-p.x()};case 2:return {1-p.x(),1-p.y()};case 3:return {1-p.y(),p.x()};default:return p;}
}
inline int raw(double n,Axis a){return int(std::lround(a.min+n*(double(a.max)-a.min)));}
inline QString releaseCommands(const Device &d, bool bestEffort)
{
    QStringList lines;
    const auto add=[&](int type,int code,int value){lines<<QString("sendevent %1 %2 %3 %4%5").arg(d.path).arg(type).arg(code).arg(value).arg(bestEffort?" || :":"");};
    for(int slot=0;slot<2;++slot){add(3,47,slot);add(3,57,-1);}
    if(d.button)add(1,330,0);
    add(0,0,0);
    return lines.join("; ");
}
inline QString script(const Device &d,const QVector<QPointF> &p,int rotation,int duration)
{
    QStringList lines;
    // Release both slots even if a remote write fails or the shell is signalled.
    lines<<"set -e"<<QString("release() { %1; }").arg(releaseCommands(d,true))
         <<"trap 'release' 0"<<"trap 'exit 1' 1 2 15";
    const auto add=[&](int type,int code,int value){lines<<QString("sendevent %1 %2 %3 %4").arg(d.path).arg(type).arg(code).arg(value);};
    const int moves=std::clamp(duration/70,4,12);
    const QString pause=QString("sleep %1").arg(double(duration)/moves/1000.0,0,'f',3);
    if(d.button)add(1,330,1);
    for(int frame=0;frame<=moves;++frame) {
        if(frame>0)lines<<pause;
        const double fraction=double(frame)/moves;
        for(int slot=0;slot<2;++slot) {
            const QPointF from=p[slot*2],to=p[slot*2+1];
            const auto pos=rotate(from+(to-from)*fraction,rotation);
            add(3,47,slot);
            if(frame==0) {
                add(3,57,slot+1);
                if(d.pressure.valid)add(3,58,std::max(1,d.pressure.min+(d.pressure.max-d.pressure.min)/2));
                if(d.major.valid)add(3,48,std::max(1,d.major.min+(d.major.max-d.major.min)/2));
            }
            add(3,53,raw(pos.x(),d.x));add(3,54,raw(pos.y(),d.y));
        }
        // Both contacts share ONE SYN_REPORT: a real two-finger frame.
        add(0,0,0);
    }
    lines<<releaseCommands(d,false)<<"trap - 0 1 2 15"<<"echo MELATI_PINCH_OK";
    return lines.join("; ");
}
inline bool shell(const QString &adb,const QString &serial,const QString &command,int timeout,
                  QString *output,QString *error)
{
    if(output)output->clear();
    if(error)error->clear();
    QProcess p;
    p.start(adb,{"-s",serial,"shell",command});
    if(!p.waitForStarted(3000)) {if(error)*error=p.errorString();return false;}
    if(!p.waitForFinished(timeout)) {p.kill();p.waitForFinished(1000);if(error)*error="ADB pinch timeout.";return false;}
    const QString out=QString::fromLocal8Bit(p.readAllStandardOutput());
    const QString err=QString::fromLocal8Bit(p.readAllStandardError()).trimmed();
    if(output)*output=out;
    if(p.exitStatus()!=QProcess::NormalExit||p.exitCode()!=0) {
        if(error)*error=err.isEmpty()?out.trimmed():err;
        return false;
    }
    return true;
}
inline bool run(const QString &adb,const QString &serial,const QSize &display,const QJsonObject &cfg,
                int count,const ZoomStep::HostHooks &hooks,QString *error=nullptr)
{
    const auto fail=[&](const QString &s){if(error)*error=s;return false;};
    QVector<QPointF> p;
    if(!points(cfg,display,&p,error))return false;
    if(!hooks.stopped||!hooks.sleep||!hooks.log||hooks.stopped())return false;
    if(!QFileInfo::exists(adb)||!QRegularExpression(QStringLiteral("^127\\.0\\.0\\.1:[0-9]+$")).match(serial).hasMatch())
        return fail("ADB atau alamat instance tidak valid.");
    QString output,detail;
    if(!shell(adb,serial,"getevent -lp",5000,&output,&detail))return fail("getevent gagal: "+detail);
    const auto candidates=devices(output);
    if(candidates.size()!=1)return fail(QString("Perlu tepat satu touchscreen direct Protocol B dengan >=2 slot; ditemukan %1. Gunakan MEmu Native jika tidak kompatibel.").arg(candidates.size()));
    const Device d=candidates.first();
    if(hooks.stopped())return false;
    const QString probe=QString("command -v sendevent >/dev/null && test -w %1 && sleep 0.01 && echo MELATI_PINCH_READY").arg(d.path);
    if(!shell(adb,serial,probe,3000,&output,&detail)||!output.contains("MELATI_PINCH_READY"))
        return fail("Input device tidak writable oleh ADB atau sendevent/sleep tidak tersedia. Tidak ada root/permission yang diubah.");
    const int rotation=int(AutomationConfig::number(cfg,"zoom_pinch_rotation"));
    const int duration=int(AutomationConfig::number(cfg,"zoom_duration_ms"));
    const int total=std::clamp(count,1,20);
    const QString gesture=script(d,p,rotation,duration);
    hooks.log(QString("[CUSTOM PINCH] %1 %2 | rotation=%3 | duration~%4ms | repeat=%5").arg(serial,d.path).arg(rotation*90).arg(duration).arg(total));
    for(int i=0;i<total;++i) {
        if(hooks.stopped())return false;
        if(!shell(adb,serial,gesture,duration+8000,&output,&detail)||!output.contains("MELATI_PINCH_OK")) {
            // Best effort release after a transport or remote error; never retry the pinch blindly.
            shell(adb,serial,releaseCommands(d,true),3000,nullptr,nullptr);
            return fail("Pinch tidak selesai. "+detail+" "+output.left(300));
        }
        if(i+1<total&&!hooks.sleep(AutomationConfig::number(cfg,"zoom_step_delay_ms")/1000.0))return false;
    }
    if(hooks.stopped())return false;
    if(!hooks.sleep(AutomationConfig::number(cfg,"zoom_settle_ms")/1000.0))return false;
    hooks.log("[CUSTOM PINCH] Event dua jari terkirim; hasil zoom perlu diperiksa di CoC.");
    return true;
}
}
