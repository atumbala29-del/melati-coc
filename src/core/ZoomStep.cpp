#include "ZoomStep.h"
#include "AutomationConfig.h"
#include <QPoint>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>
#include <QProcessEnvironment>
#include <QProcess>
#include <QRegularExpression>
#include <QThread>
#include <QRect>
#include <QVector>
#include <cmath>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include <QtGlobal>
#include <algorithm>
#include <mutex>

namespace ZoomStep {
QString findMemucExecutable(const QString &adbPath)
{
    QStringList paths;
    if (!adbPath.isEmpty()) {
        const QFileInfo adb(adbPath);
        paths << QDir(adb.absolutePath()).filePath("memuc.exe");
    }
    paths << QStandardPaths::findExecutable("memuc.exe");
    const auto env=QProcessEnvironment::systemEnvironment();
    paths << QDir(env.value("ProgramFiles",R"(C:\Program Files)")).filePath("Microvirt/MEmu/memuc.exe")
          << QDir(env.value("ProgramFiles(x86)",R"(C:\Program Files (x86))")).filePath("Microvirt/MEmu/memuc.exe");
    for(const auto &path:paths) if(!path.isEmpty() && QFileInfo(path).isFile()) return QFileInfo(path).absoluteFilePath();
    return {};
}

bool validateCenter(const QJsonObject &cfg, const QSize &display, QString *error)
{
    const double x=cfg.value("zoom_center_x").toDouble(50.0);
    const double y=cfg.value("zoom_center_y").toDouble(50.0);
    if(display.width()<100 || display.height()<100 || !std::isfinite(x) || !std::isfinite(y) ||
       x<5 || x>95 || y<5 || y>95) {
        if(error) *error=QStringLiteral("Resolusi atau pusat zoom tidak valid.");
        return false;
    }
    return true;
}

#ifdef Q_OS_WIN
namespace {
// memuc listvms returns instance index, name, top-level HWND, status, PID.
// A numeric HWND is accepted only after it passes IsWindow and window-name checks.
HWND resolveMEmuHwnd(const QString &memuc, int vmIndex)
{
    for (const auto &args : {QStringList{"listvms","--running"},QStringList{"listvms"}}) {
        QProcess proc;
        proc.start(memuc,args);
        if (!proc.waitForStarted(2500)) continue;
        if (!proc.waitForFinished(4500)) { proc.kill();proc.waitForFinished(1000);continue; }
        if (proc.exitStatus()!=QProcess::NormalExit || proc.exitCode()!=0) continue;
        const QStringList lines=QString::fromLocal8Bit(proc.readAllStandardOutput()).split('\n');
        for (const QString &line : lines) {
            const QStringList cells=line.trimmed().split(',');
            if(cells.size()<3) continue;
            bool idOk=false;
            const int rowIndex=cells.at(0).trimmed().toInt(&idOk);
            if(!idOk || rowIndex!=vmIndex) continue;
            QString field=cells.at(2).trimmed();
            field.remove('"');
            bool handleOk=false;
            const auto number=field.toULongLong(&handleOk,0);
            if(!handleOk || number==0) continue;
            HWND candidate=reinterpret_cast<HWND>(static_cast<quintptr>(number));
            if(!IsWindow(candidate)||!IsWindowVisible(candidate)||IsIconic(candidate)) continue;
            HWND root=GetAncestor(candidate,GA_ROOT);
            if(root!=candidate) continue;
            wchar_t title[512]={}; GetWindowTextW(candidate,title,512);
            const QString windowTitle=QString::fromWCharArray(title);
            if(!windowTitle.contains("MEmu",Qt::CaseInsensitive)) continue;
            return candidate;
        }
    }
    return nullptr;
}

struct ViewportCandidate { RECT rect{}; double error=1e9; long long area=0; bool child=false; };
struct ViewportSearch { RECT root{};double desiredRatio; ViewportCandidate best;};

BOOL CALLBACK findViewport(HWND child, LPARAM context)
{
    auto &s=*reinterpret_cast<ViewportSearch *>(context);
    if(!IsWindowVisible(child))return TRUE;
    RECT rect{};
    if(!GetClientRect(child,&rect))return TRUE;
    POINT a{rect.left,rect.top},b{rect.right,rect.bottom};
    if(!ClientToScreen(child,&a)||!ClientToScreen(child,&b))return TRUE;
    RECT screenRect{a.x,a.y,b.x,b.y};
    const int w=screenRect.right-screenRect.left, h=screenRect.bottom-screenRect.top;
    if(w<300||h<180)return TRUE;
    if(screenRect.left<s.root.left-4 || screenRect.top<s.root.top-4 ||
       screenRect.right>s.root.right+4 || screenRect.bottom>s.root.bottom+4)return TRUE;
    const double err=std::abs(double(w)/h-s.desiredRatio)/s.desiredRatio;
    if(err>0.12)return TRUE;
    const auto area=static_cast<long long>(w)*h;
    const auto parentArea=static_cast<long long>(s.root.right-s.root.left)*(s.root.bottom-s.root.top);
    if(area<parentArea/2) return TRUE;
    if(area> s.best.area || (area==s.best.area && err<s.best.error))
        s.best={screenRect,err,area,true};
    return TRUE;
}

bool findGameViewport(HWND main, const QSize &display, RECT &viewport,QString *error)
{
    RECT client{};
    if(!GetClientRect(main,&client))return false;
    POINT a{client.left,client.top},b{client.right,client.bottom};
    if(!ClientToScreen(main,&a)||!ClientToScreen(main,&b))return false;
    ViewportSearch search{{a.x,a.y,b.x,b.y},double(display.width())/display.height(),{}};
    EnumChildWindows(main,findViewport,reinterpret_cast<LPARAM>(&search));
    if(search.best.child) {viewport=search.best.rect;return true;}
    // Some MEmu versions render Android inside the top-level client instead
    // of a child window. Infer only a landscape region with moderate aspect
    // agreement. An unknown chrome offset cannot be guaranteed pixel-perfect.
    const int w=b.x-a.x,h=b.y-a.y;
    if(w<300 || h<180 || std::abs(double(w)/h-search.desiredRatio)/search.desiredRatio>0.12) {
        if(error) *error=QStringLiteral("Viewport game MEmu tidak dapat dipetakan. Pilih MEmu Native.");
        return false;
    }
    const int expectedH=int(std::lround(w/search.desiredRatio));
    const int expectedW=int(std::lround(h*search.desiredRatio));
    if(expectedH<=h) {
        const int margin=(h-expectedH)/2;
        viewport={a.x,a.y+margin,b.x,a.y+margin+expectedH};
    } else {
        const int margin=(w-expectedW)/2;
        viewport={a.x+margin,a.y,a.x+margin+expectedW,b.y};
    }
    return true;
}

bool ctrlWheelEvent(QString *error)
{
    INPUT events[3]{};
    events[0].type=INPUT_KEYBOARD;
    events[0].ki.wVk=VK_CONTROL;
    events[1].type=INPUT_MOUSE;
    events[1].mi.dwFlags=MOUSEEVENTF_WHEEL;
    events[1].mi.mouseData=static_cast<DWORD>(-WHEEL_DELTA);
    events[2].type=INPUT_KEYBOARD;
    events[2].ki.wVk=VK_CONTROL;
    events[2].ki.dwFlags=KEYEVENTF_KEYUP;
    const UINT sent=SendInput(3,events,sizeof(INPUT));
    if(sent!=3) {
        // Best-effort modifier release, including if SendInput was partially sent.
        INPUT release{}; release.type=INPUT_KEYBOARD;
        release.ki.wVk=VK_CONTROL; release.ki.dwFlags=KEYEVENTF_KEYUP;
        SendInput(1,&release,sizeof(INPUT));
        if(error)*error=QStringLiteral("Windows SendInput gagal mengirim Ctrl+Wheel (kode %1).").arg(GetLastError());
        return false;
    }
    return true;
}
}
#endif

bool ctrlWheelZoom(const QString &memuc, int vmIndex, const QSize &display,
                   const QJsonObject &config, int count,const HostHooks &hooks,QString *error)
{
    if(!validateCenter(config,display,error))return false;
    if(!hooks.stopped||!hooks.sleep||!hooks.log) {
        if(error)*error=QStringLiteral("Callback host zoom tidak lengkap.");
        return false;
    }
    if(hooks.stopped())return false;
#ifdef Q_OS_WIN
    // Serialize physical host input across all runtime threads.
    static std::mutex hostInputMutex;
    std::unique_lock<std::mutex> hostLock(hostInputMutex, std::defer_lock);
    while (!hostLock.try_lock()) {
        if (hooks.stopped() || !hooks.sleep(0.05)) return false;
    }
    if (hooks.stopped()) return false;
    if(vmIndex<0||memuc.isEmpty()) {
        if(error)*error=QStringLiteral("Instance MEmu atau memuc.exe tidak ditemukan.");
        return false;
    }
    HWND main=resolveMEmuHwnd(memuc,vmIndex);
    if(!main) {
        if(error)*error=QStringLiteral("Jendela MEmu instance %1 tidak ditemukan dari memuc listvms.").arg(vmIndex);
        return false;
    }
    RECT view{};
    if(!findGameViewport(main,display,view,error))return false;
    const double x=AutomationConfig::number(config,"zoom_center_x")/100.0;
    const double y=AutomationConfig::number(config,"zoom_center_y")/100.0;
    const POINT target{view.left+int(std::lround((view.right-view.left)*x)),
                       view.top+int(std::lround((view.bottom-view.top)*y))};
    if(target.x<=view.left||target.x>=view.right||target.y<=view.top||target.y>=view.bottom){
        if(error)*error=QStringLiteral("Pusat zoom di luar viewport MEmu.");
        return false;
    }
    if(GetAsyncKeyState(VK_LBUTTON)<0||GetAsyncKeyState(VK_RBUTTON)<0||
       GetAsyncKeyState(VK_MBUTTON)<0||GetAsyncKeyState(VK_CONTROL)<0||
       GetAsyncKeyState(VK_MENU)<0) {
        if(error)*error=QStringLiteral("Mouse/Ctrl/Alt sedang digunakan. Zoom custom dilewati.");
        return false;
    }
    POINT original{};if(!GetCursorPos(&original))return false;
    const HWND previous=GetForegroundWindow();
    if(previous!=main && !SetForegroundWindow(main)) {
        if(error)*error=QStringLiteral("MEmu gagal dijadikan jendela aktif. Custom zoom dibatalkan.");
        return false;
    }
    if(GetAncestor(GetForegroundWindow(),GA_ROOT)!=main) {
        if(error)*error=QStringLiteral("MEmu bukan window aktif. Input tidak dikirim.");
        return false;
    }
    if(!SetCursorPos(target.x,target.y)) {
        if(error)*error=QStringLiteral("Tidak dapat memposisikan kursor ke viewport MEmu.");
        if(previous && IsWindow(previous) && previous!=main)SetForegroundWindow(previous);
        return false;
    }
    bool succeeded=true;
    hooks.log(QString("[ZOOM CURSOR] Instance %1 | X=%2%% Y=%3%% | layar (%4,%5)")
             .arg(vmIndex).arg(x*100,0,'f',0).arg(y*100,0,'f',0).arg(target.x).arg(target.y));
    const int steps=std::clamp(count,1,20);
    for(int i=0;i<steps;++i){
        if(hooks.stopped()||GetAncestor(GetForegroundWindow(),GA_ROOT)!=main){
            if(error)*error=QStringLiteral("Zoom custom dihentikan: fokus MEmu berubah atau bot STOP.");
            succeeded=false;break;
        }
        if(!ctrlWheelEvent(error)){succeeded=false;break;}
        if(i+1<steps&&!hooks.sleep(AutomationConfig::number(config,"zoom_step_delay_ms")/1000.0)){
            succeeded=false;break;
        }
    }
    SetCursorPos(original.x,original.y);
    if(previous && IsWindow(previous) && previous!=main && GetAncestor(GetForegroundWindow(),GA_ROOT)==main)
        SetForegroundWindow(previous);
    if(!succeeded)return false;
    if(!hooks.sleep(AutomationConfig::number(config,"zoom_settle_ms")/1000.0))return false;
    hooks.log(QString("[ZOOM CURSOR] Ctrl+Wheel dikirim %1x. Periksa hasil zoom pada CoC.").arg(steps));
    return true;
#else
    Q_UNUSED(memuc);Q_UNUSED(vmIndex);Q_UNUSED(count);
    if(error)*error=QStringLiteral("Ctrl+Wheel custom hanya tersedia pada Windows.");
    return false;
#endif
}
}
