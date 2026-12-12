#include "MainWindow.h"

#include "Theme.h"
#include "themes/TealGold.h"
#include "themes/Command.h"
#include <QScrollArea>
#include "UiLanguage.h"
#include "widgets/Studio.h"
#include <QMenu>
#include <QStatusBar>
#include <QShortcut>
#include "core/ProfileManager.h"
#include "core/AssetLibrary.h"
#include "core/RuntimeEngine.h"
#ifdef MELATI_LICENSE_ENFORCEMENT
#include "license/LicenseDialog.h"
#include "license/LicenseManager.h"
#endif
#include "pages/ConfigPage.h"
#include "pages/DashboardPage.h"
#include "pages/LineupPage.h"
#include "pages/ToolsPage.h"

#include <QButtonGroup>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QIcon>
#include <QLabel>
#include <QList>
#include <QLineEdit>
#include <QMessageBox>
#include <QApplication>
#include <QClipboard>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QPair>
#include <QPainter>
#include <QPixmap>
#include <QDateTime>
#include <QCloseEvent>
#include <QEvent>
#include <QDebug>
#include <QFile>
#include <QFileDialog>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QMoveEvent>
#include <QResizeEvent>
#include <QSaveFile>
#include <QScreen>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>
#include <QTextStream>
#include <QSettings>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include <memory>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {
// Keep empty states outside the document so copy, export and search only see real entries.
QLabel *installLogEmptyState(QPlainTextEdit *log)
{
    auto *layout = new QVBoxLayout(log->viewport());
    layout->setContentsMargins(4,4,4,4);
    auto *panel = new QWidget;
    panel->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *body = new QVBoxLayout(panel);
    body->setContentsMargins(0,0,0,0);
    body->setSpacing(7);
    body->addWidget(TealGold::glyph("log",27),0,Qt::AlignHCenter);
    auto *message = TealGold::label("Belum ada log dalam sesi ini.","LogEmptyMessage");
    message->setAlignment(Qt::AlignCenter);
    body->addWidget(message);
    layout->addWidget(panel,0,Qt::AlignCenter);
    QObject::connect(log,&QPlainTextEdit::textChanged,panel,[log,panel]() {
        const bool hasText = !log->document()->isEmpty();
        if (panel->isHidden()!=hasText) panel->setHidden(hasText);
    });
    return message;
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
#ifdef MELATI_DEVELOPER_OFFLINE
    setWindowTitle("Melati v1.0.0 - Developer Offline");
#elif defined(MELATI_HARDENED_RELEASE) && defined(MELATI_LICENSE_ENFORCEMENT)
    setWindowTitle("Melati v1.0.0");
#elif defined(MELATI_HARDENED_RELEASE)
    setWindowTitle("Melati - Rank Battle Guard v33.3 | Hardened v34.6");
#else
    setWindowTitle("Melati - Rank Battle Guard v33.3");
#endif

    const QString appDir = QCoreApplication::applicationDirPath();
    UiLanguage::initialize(appDir);
    UiLanguage::install(qApp);
    QString appIconPath = QDir(appDir).filePath("logo.ico");
    if (!QFileInfo::exists(appIconPath))
        appIconPath = QStringLiteral("D:/Melati COC/logo.ico");
    if (!QIcon(appIconPath).isNull())
        setWindowIcon(QIcon(appIconPath));
    // Approved reference geometry; compact mode remains accessible by scrolling.
    resize(1024, 740);
    setMinimumSize(740, 520);
    if (auto *screen = QGuiApplication::primaryScreen()) {
        const QSize area=screen->availableGeometry().size();
        resize(qMax(minimumWidth(),qMin(width(),area.width())),
               qMax(minimumHeight(),qMin(height(),area.height()-36)));
    }
    qApp->setPalette(Theme::palette());
    setStyleSheet(Theme::styleFor(true));

#ifdef MELATI_LICENSE_ENFORCEMENT
    licenseManager = new LicenseManager(this);
    LicenseDialog licenseDialog(licenseManager, this);
    if (licenseDialog.exec() != QDialog::Accepted)
    {
        // MainWindow belum membangun Dashboard pada titik ini. Jika aktivasi
        // dibatalkan, cegah window kosong sempat muncul ketika main() memanggil show().
        setAttribute(Qt::WA_DontShowOnScreen, true);
        QTimer::singleShot(0, qApp, []()
        {
            QCoreApplication::quit();
        });
        return;
    }
#endif

    profileManager = new ProfileManager(this);
    assetLibrary = new AssetLibrary(this);

    m_windowStateSaveTimer = new QTimer(this);
    m_windowStateSaveTimer->setSingleShot(true);
    m_windowStateSaveTimer->setInterval(350);
    connect(m_windowStateSaveTimer, &QTimer::timeout, this, &MainWindow::saveWindowState);
    loadWindowState();

    auto *runtimeEngine =
        new RuntimeEngine(
            profileManager,
            assetLibrary,
            this
        );
    m_primaryRuntime = runtimeEngine;
    m_secondaryRuntime = new RuntimeEngine(profileManager, assetLibrary, this);

#ifdef MELATI_LICENSE_ENFORCEMENT
    connect(
        licenseManager,
        &LicenseManager::licenseInvalidated,
        this,
        [this, runtimeEngine](const QString &reason)
        {
            stopAllInstances();

            if (m_licenseRecoveryOpen)
                return;

            m_licenseRecoveryOpen = true;
            const QString activationReason = reason.isEmpty()
                ? QStringLiteral("Lisensi tidak lagi valid. Masukkan License Key baru.")
                : reason;

            // Jangan tutup EXE saat license habis. Dashboard langsung terkunci oleh
            // dialog modal sampai user memasukkan license valid yang baru.
            QTimer::singleShot(0, this, [this, activationReason]()
            {
                LicenseDialog recoveryDialog(licenseManager, this, activationReason, false);
                const int result = recoveryDialog.exec();

                if (result == QDialog::Accepted && licenseManager->currentState().active)
                {
                    licenseManager->startHeartbeat();
                    m_licenseRecoveryOpen = false;
                    return;
                }

                m_licenseRecoveryOpen = false;
                close();
                QCoreApplication::quit();
            });
        }
    );
    licenseManager->startHeartbeat();
#endif

    auto *central = new QWidget(this);
    central->setObjectName("TealGoldRoot");
    setCentralWidget(central);

    auto *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto *body = new QWidget(central);
    body->setObjectName("AppBody");
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    auto *contentFrame = new QFrame;
    contentFrame->setObjectName("ContentArea");
    auto *contentLayout = new QVBoxLayout(contentFrame);
    contentLayout->setContentsMargins(0, 0, 0, 0);

    pages = new QStackedWidget(contentFrame);

    dashboardPage = new DashboardPage(profileManager, assetLibrary, pages);
#ifdef MELATI_LICENSE_ENFORCEMENT
    const auto updateDashboardLicense = [this](const LicenseState &state)
    {
        if (!dashboardPage)
            return;
        dashboardPage->setLicenseState(
            state.active,
            state.lifetime,
            state.remainingSeconds,
            state.expiresAt,
            state.status,
            state.deviceId,
            state.lastVerifiedAt
        );
    };
    updateDashboardLicense(licenseManager->currentState());
    connect(
        licenseManager,
        &LicenseManager::stateChanged,
        this,
        updateDashboardLicense
    );
#endif
    dashboardPage->setRememberWindowPositionEnabled(m_rememberWindowPosition);
    connect(
        dashboardPage,
        &DashboardPage::rememberWindowPositionChanged,
        this,
        [this](bool enabled)
        {
            m_rememberWindowPosition = enabled;
            if (m_windowStateSaveTimer) m_windowStateSaveTimer->stop();
            saveWindowState();
        }
    );
    configPage = new ConfigPage(profileManager, pages);

    lineupPage = new LineupPage(
        profileManager,
        assetLibrary,
        pages
    );

    toolsPage = new ToolsPage(
        profileManager,
        assetLibrary,
        pages
    );

    pages->addWidget(dashboardPage);
    pages->addWidget(configPage);
    pages->addWidget(lineupPage);
    pages->addWidget(toolsPage);

    auto *logsPlaceholder = new QWidget;
    logsPlaceholder->setObjectName("LogPage");
    auto *logsLayout = new QVBoxLayout(logsPlaceholder);
    auto *logHeader = TealGold::pageHeader(logsLayout,"Log Runtime","Cari, filter, atau ekspor log bot.");
    logHeader->addWidget(TealGold::badge("timer","5 menit terakhir"),0,Qt::AlignTop);
    auto *toolbarFrame = TealGold::card();
    auto *toolbar = static_cast<QVBoxLayout *>(toolbarFrame->layout());
    toolbar->setSpacing(9);

    auto *logSearch = new QLineEdit;
    logSearch->setObjectName("LogSearch");
    logSearch->setPlaceholderText(QStringLiteral("Cari dalam log..."));
    logSearch->setClearButtonEnabled(true);
    auto *severityFilter = new Studio::ComboBox;
    severityFilter->setFixedWidth(130);
    severityFilter->addItem(QStringLiteral("Semua level"), QStringLiteral("ALL"));
    severityFilter->addItem(QStringLiteral("Info"), QStringLiteral("INFO"));
    severityFilter->addItem(QStringLiteral("Peringatan"), QStringLiteral("WARNING"));
    severityFilter->addItem(QStringLiteral("Error"), QStringLiteral("ERROR"));
    severityFilter->setProperty("uiTranslateItems", true);
    auto *pauseLog = new QPushButton(QStringLiteral("JEDA LOG"));
    pauseLog->setObjectName("PauseLog");
    pauseLog->setIcon(TealGold::icon("timer"));
    pauseLog->setCheckable(true);
    auto *copyLog = Studio::iconAction(Studio::Copy,QStringLiteral("SALIN"));
    auto *exportLog = Studio::action(QStringLiteral("EKSPOR"),Studio::Save,"PrimaryButton");
    auto *clearLog = Studio::iconAction(Studio::Trash,QStringLiteral("BERSIHKAN LOG"),true);

    auto *filterRow = new QHBoxLayout;
    filterRow->setSpacing(5);
    filterRow->addWidget(logSearch, 1);
    filterRow->addWidget(severityFilter);

    auto *logActions = TealGold::section(toolbar,"log","Instance 01");
    logActions->addWidget(pauseLog);
    logActions->addWidget(copyLog);
    logActions->addWidget(exportLog);
    logActions->addWidget(clearLog);
    toolbar->addLayout(filterRow);
    logsLayout->addWidget(toolbarFrame);

    auto *runtimeLog = new QPlainTextEdit;
    runtimeLog->setObjectName("RuntimeLog");
    runtimeLog->setReadOnly(true);
    runtimeLog->setMaximumBlockCount(4000);
    auto *emptyLog = installLogEmptyState(runtimeLog);
    auto updateEmptyLog = [emptyLog,pauseLog,logSearch,severityFilter]() {
        const bool filtered = !logSearch->text().trimmed().isEmpty() || severityFilter->currentData()!="ALL";
        emptyLog->setText(UiLanguage::translate(pauseLog->isChecked() ? "Tampilan log dijeda."
            : filtered ? "Tidak ada log yang cocok dengan filter." : "Belum ada log dalam sesi ini."));
    };
    connect(logSearch,&QLineEdit::textChanged,emptyLog,updateEmptyLog);
    connect(severityFilter,qOverload<int>(&QComboBox::currentIndexChanged),emptyLog,updateEmptyLog);
    connect(pauseLog,&QPushButton::toggled,emptyLog,updateEmptyLog);

    // Log tampilan tetap dibatasi lima menit agar penggunaan memori stabil.
    using RuntimeLogEntry = QPair<QDateTime, QString>;
    auto logEntries = std::make_shared<QList<RuntimeLogEntry>>();
    auto logPaused = std::make_shared<bool>(false);

    const auto severityOf = [](const QString &text)
    {
        if (text.contains(QStringLiteral("ERROR"), Qt::CaseInsensitive)
            || text.contains(QStringLiteral("GAGAL"), Qt::CaseInsensitive)
            || text.contains(QStringLiteral("DIBATALKAN"), Qt::CaseInsensitive))
            return QStringLiteral("ERROR");
        if (text.contains(QStringLiteral("WARNING"), Qt::CaseInsensitive)
            || text.contains(QStringLiteral("PERINGATAN"), Qt::CaseInsensitive)
            || text.contains(QStringLiteral("TIMEOUT"), Qt::CaseInsensitive))
            return QStringLiteral("WARNING");
        return QStringLiteral("INFO");
    };

    const auto logMatches = [logSearch, severityFilter, severityOf](const QString &text)
    {
        const QString query = logSearch->text().trimmed();
        const QString wanted = severityFilter->currentData().toString();
        return (query.isEmpty() || text.contains(query, Qt::CaseInsensitive))
            && (wanted == QStringLiteral("ALL") || severityOf(text) == wanted);
    };

    const auto rebuildRuntimeLog = [runtimeLog, logEntries, logPaused, logMatches]()
    {
        if (*logPaused)
            return;
        runtimeLog->clear();
        for (const RuntimeLogEntry &entry : *logEntries)
        {
            if (logMatches(entry.second))
                runtimeLog->appendPlainText(entry.second);
        }
    };

    const auto pruneRuntimeLog = [logEntries, rebuildRuntimeLog]()
    {
        const QDateTime cutoff = QDateTime::currentDateTime().addSecs(-300);
        bool changed = false;
        while (!logEntries->isEmpty() && logEntries->first().first < cutoff)
        {
            logEntries->removeFirst();
            changed = true;
        }
        if (changed)
            rebuildRuntimeLog();
    };

    const auto appendRuntimeLog = [runtimeLog, logEntries, logPaused, logMatches](const QString &message)
    {
        const QDateTime now = QDateTime::currentDateTime();
        const QString formatted = QStringLiteral("[%1] %2").arg(now.toString(QStringLiteral("HH:mm:ss")), message);
        logEntries->append(qMakePair(now, formatted));
        if (!*logPaused && logMatches(formatted))
            runtimeLog->appendPlainText(formatted);
    };

    const auto clearRuntimeLog = [runtimeLog, logEntries]()
    {
        logEntries->clear();
        runtimeLog->clear();
    };

    connect(logSearch, &QLineEdit::textChanged, this, [rebuildRuntimeLog]() { rebuildRuntimeLog(); });
    connect(severityFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [rebuildRuntimeLog](int) { rebuildRuntimeLog(); });
    connect(pauseLog, &QPushButton::toggled, this, [pauseLog, logPaused, rebuildRuntimeLog](bool paused)
    {
        *logPaused = paused;
        pauseLog->setText(UiLanguage::translate(
            paused ? QStringLiteral("LANJUTKAN") : QStringLiteral("JEDA LOG")
        ));
        if (!paused)
            rebuildRuntimeLog();
    });
    connect(copyLog, &QPushButton::clicked, this, [runtimeLog]()
    {
        QApplication::clipboard()->setText(runtimeLog->toPlainText());
    });
    connect(clearLog, &QPushButton::clicked, this, clearRuntimeLog);
    connect(exportLog, &QPushButton::clicked, this, [this, runtimeLog]()
    {
        const QString suggested = QStringLiteral("Melati_Log_%1.txt")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));
        const QString path = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("Ekspor Log Melati"),
            QDir(QCoreApplication::applicationDirPath()).filePath(suggested),
            QStringLiteral("Text File (*.txt)")
        );
        if (path.isEmpty())
            return;
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QMessageBox::warning(this, QStringLiteral("Ekspor Log"), QStringLiteral("File log tidak dapat disimpan."));
            return;
        }
        QTextStream stream(&file);
        stream << runtimeLog->toPlainText();
    });

    auto *logPruneTimer = new QTimer(this);
    logPruneTimer->setInterval(2000);
    connect(logPruneTimer, &QTimer::timeout, this, pruneRuntimeLog);
    logPruneTimer->start();

    logsLayout->addWidget(runtimeLog, 1);

    pages->addWidget(
        logsPlaceholder
    );
    pages->addWidget(createInstancesPage());

    connect(
        toolsPage,
        &ToolsPage::assetLibraryReloaded,
        this,
        [this]()
        {
            if (!lineupPage)
                return;

            lineupPage->reloadAssetChoices();
            lineupPage->reloadFromProfile();
        }
    );

    connect(
        toolsPage,
        &ToolsPage::customFlowsChanged,
        dashboardPage,
        &DashboardPage::refreshCustomFlows
    );

    // v20: setiap run baru dimulai dari log kosong.
    // Hubungkan clear lebih dulu supaya pesan START/MANUAL ATTACK menjadi
    // entry pertama dari sesi baru.
    connect(
        dashboardPage,
        &DashboardPage::startRuntimeRequested,
        this,
        clearRuntimeLog
    );

    connect(
        dashboardPage,
        &DashboardPage::attackNowRequested,
        this,
        clearRuntimeLog
    );

    connect(
        dashboardPage,
        &DashboardPage::customFlowRequested,
        this,
        clearRuntimeLog
    );

    connect(
        toolsPage,
        &ToolsPage::runCustomFlowRequested,
        this,
        clearRuntimeLog
    );

    // v24: runtime menerima snapshot dari widget WINDOW INI. Jangan membaca
    // active_profile global lagi saat START, karena beberapa Melati.exe boleh
    // berjalan bersamaan dengan profile/ADB port berbeda.
    connect(
        dashboardPage,
        &DashboardPage::startRuntimeRequested,
        this,
        [this, runtimeEngine]()
        {
            if (!primaryLaunchAllowed()) return;
            runtimeEngine->setLaunchProfileData(
                configPage->currentData(),
                dashboardPage->currentData(),
                lineupPage->currentData(),
                m_primaryLaunchProfile
            );
            runtimeEngine->startNavigation();
        }
    );

    connect(
        dashboardPage,
        &DashboardPage::attackNowRequested,
        this,
        [this, runtimeEngine]()
        {
            if (!primaryLaunchAllowed()) return;
            runtimeEngine->setLaunchProfileData(
                configPage->currentData(),
                dashboardPage->currentData(),
                lineupPage->currentData(),
                m_primaryLaunchProfile
            );
            runtimeEngine->startSingleAttack();
        }
    );

    const auto launchCustomFlow =
        [this, runtimeEngine](const QString &flowId)
        {
            if (!primaryLaunchAllowed()) return;
            runtimeEngine->setLaunchProfileData(
                configPage->currentData(),
                dashboardPage->currentData(),
                lineupPage->currentData(),
                m_primaryLaunchProfile
            );
            runtimeEngine->startCustomFlow(flowId);
        };

    connect(
        dashboardPage,
        &DashboardPage::customFlowRequested,
        this,
        launchCustomFlow
    );

    connect(
        toolsPage,
        &ToolsPage::runCustomFlowRequested,
        this,
        launchCustomFlow
    );

    connect(
        dashboardPage,
        &DashboardPage::stopRuntimeRequested,
        runtimeEngine,
        &RuntimeEngine::stop
    );

    connect(
        runtimeEngine,
        &RuntimeEngine::runningChanged,
        dashboardPage,
        &DashboardPage::setRuntimeRunning
    );

    connect(runtimeEngine, &RuntimeEngine::battleStarted,
        dashboardPage, &DashboardPage::recordBattleStarted);
    connect(runtimeEngine, &RuntimeEngine::recoveryAction,
        dashboardPage, &DashboardPage::recordRecoveryAction);
    connect(runtimeEngine, &RuntimeEngine::wallsUpgraded,
        dashboardPage, &DashboardPage::recordWallsUpgraded, Qt::QueuedConnection);
    connect(dashboardPage, &DashboardPage::wallCounterMessage,
        this, appendRuntimeLog);
    connect(runtimeEngine, &RuntimeEngine::runningChanged, this, [this](bool) { refreshInstanceControls(); });
    connect(m_secondaryRuntime, &RuntimeEngine::runningChanged, this, [this](bool) { refreshInstanceControls(); });
    connect(m_secondaryRuntime, &RuntimeEngine::wallsUpgraded, dashboardPage,
            &DashboardPage::recordWallsUpgraded, Qt::QueuedConnection);

    connect(
        runtimeEngine,
        &RuntimeEngine::logMessage,
        this,
        appendRuntimeLog
    );

    connect(
        runtimeEngine,
        &RuntimeEngine::navigationFinished,
        this,
        [appendRuntimeLog](
            bool success,
            const QString &message
        )
        {
            appendRuntimeLog(
                QString(
                    "%1 %2"
                )
                .arg(
                    success
                        ? "✅"
                        : "🛑",
                    message
                )
            );
        }
    );

    contentLayout->addWidget(pages);

    m_navigationBar = createNavigationBar();
    m_commandBar = createCommandBar();

    connect(
        runtimeEngine,
        &RuntimeEngine::statusChanged,
        this,
        [this](
            const QString &status
        )
        {
            const QString normalized =
                status
                    .trimmed()
                    .toUpper();

            QString displayStatus = normalized;
            if (normalized == QStringLiteral("STOPPED")
                || normalized == QStringLiteral("STOPPING")
                || normalized == QStringLiteral("STARTING")
                || normalized == QStringLiteral("RUNNING")
                || normalized == QStringLiteral("CUSTOM FLOW")
                || normalized == QStringLiteral("MANUAL ATTACK"))
                displayStatus = UiLanguage::translate(normalized);

            if (m_runtimeCard) {
                const bool active = normalized!="STOPPED" && normalized!="STOPPING";
                m_runtimeCard->setProperty("active",active);
                m_runtimeCard->style()->unpolish(m_runtimeCard);
                m_runtimeCard->style()->polish(m_runtimeCard);
                m_runtimeLight->style()->unpolish(m_runtimeLight);
                m_runtimeLight->style()->polish(m_runtimeLight);
            }
            const auto statusLabels = findChildren<QLabel *>();
            for (QLabel *runtimeStatusLabel : statusLabels)
            {
                if (!runtimeStatusLabel->property("runtimeStatus").toBool())
                    continue;

                runtimeStatusLabel->setText(displayStatus);
                runtimeStatusLabel->setObjectName(
                    normalized == QStringLiteral("STOPPED")
                        || normalized == QStringLiteral("STOPPING")
                        ? "StatusStopped"
                        : "StatusReady"
                );
                runtimeStatusLabel->style()->unpolish(runtimeStatusLabel);
                runtimeStatusLabel->style()->polish(runtimeStatusLabel);
            }
        }
    );

    // All layouts use the very same buttons, profile editor and page stack.
    // Changing themes does not reload a profile or create a second runtime.
    auto *top = new QFrame;
    m_orbitBar = top;
    top->setObjectName("OrbitNavigation");
    auto *topLayout = new QHBoxLayout(top);
    topLayout->setContentsMargins(15,0,15,0);
    topLayout->setSpacing(10);
    auto *symbol = new QLabel;
    symbol->setProperty("uiLiteral",true);
    symbol->setPixmap(Orbit::mark(2.0));
    topLayout->addWidget(symbol);
    m_orbitName = TealGold::label("MELATI","OrbitWordmark");
    topLayout->addWidget(m_orbitName);
    topLayout->addStretch(1);
    auto *topStatus = Studio::label(QStringLiteral("BERHENTI"),"StatusStopped");
    topStatus->setProperty("runtimeStatus",true);
    topStatus->setAlignment(Qt::AlignCenter);
    topStatus->setFixedWidth(114);
    topStatus->setWordWrap(true);
    topLayout->addWidget(topStatus,0,Qt::AlignVCenter);
    rootLayout->addWidget(top);
    auto *sidebarScroll = new QScrollArea;
    m_sidebarScroll = sidebarScroll;
    sidebarScroll->setObjectName("TgSidebarScroll");
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sidebarScroll->setFrameShape(QFrame::NoFrame);
    sidebarScroll->setFixedWidth(190);
    auto *sidebar = new QFrame;
    sidebar->setObjectName("TgSidebar");
    auto *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(9,12,9,8);
    side->setSpacing(9);
    auto *branding = new QWidget;
    auto *brands = new QVBoxLayout(branding);
    brands->setContentsMargins(0,0,0,0);
    m_classicBrand = new QWidget;
    auto *brand = new QHBoxLayout(m_classicBrand);
    brand->setContentsMargins(0,0,0,0);
    auto *mark = new QLabel;
    mark->setPixmap(QPixmap(":/themes/teal_gold/branding/mark.png").scaled(34,39,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    brand->addWidget(mark);
    auto *brandText = new QVBoxLayout;
    brandText->setSpacing(1);
    auto *brandTitle=new QHBoxLayout;
    brandTitle->setSpacing(3);
    brandTitle->addWidget(TealGold::label("MELATI","TgBrand"),1);
    brandTitle->addWidget(TealGold::label("v1.0.0","TgVersion"));
    brandText->addLayout(brandTitle);
    brandText->addWidget(TealGold::label("CoC Automation Center","TgCaption"));
    brand->addLayout(brandText,1);
    m_commandBrand = new Command::Brand;
    brands->addWidget(m_classicBrand);
    brands->addWidget(m_commandBrand);
    side->addWidget(branding);
    auto *runtimeCard = TealGold::card();
    m_runtimeCard = runtimeCard;
    runtimeCard->setProperty("runtime",true);
    m_runtimeLight = new QLabel(runtimeCard);
    m_runtimeLight->setObjectName("CommandLight");
    m_runtimeLight->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *runtimeLayout = static_cast<QVBoxLayout *>(runtimeCard->layout());
    auto *runtimeCaption = TealGold::label(QStringLiteral("STATUS RUNTIME"),"TgCaption");
    runtimeCaption->setAlignment(Qt::AlignCenter);
    runtimeLayout->addWidget(runtimeCaption);
    auto *status = Studio::label(QStringLiteral("BERHENTI"),"StatusStopped");
    status->setProperty("runtimeStatus",true);
    status->setAlignment(Qt::AlignCenter);
    status->setWordWrap(true);
    runtimeLayout->addWidget(status);
    auto *runtimeBox = new QWidget;
    auto *runtimeInset = new QVBoxLayout(runtimeBox);
    runtimeInset->setContentsMargins(0,0,0,0);
    runtimeInset->addWidget(runtimeCard);
    side->addWidget(runtimeBox);
    side->addWidget(m_navigationBar);
    side->addStretch(1);
    auto *castle = new QLabel;
    m_sidebarArt = castle;
    castle->setProperty("uiLiteral",true);
    castle->setPixmap(QPixmap(":/themes/teal_gold/backgrounds/castle.png").scaledToHeight(46,Qt::SmoothTransformation));
    castle->setAlignment(Qt::AlignCenter);
    side->addWidget(castle);
    side->addWidget(m_commandBar);
    sidebarScroll->setWidget(sidebar);
    bodyLayout->addWidget(sidebarScroll);
    bodyLayout->addWidget(contentFrame,1);
    rootLayout->addWidget(body,1);
    statusBar()->setFixedHeight(22);
    statusBar()->addWidget(Studio::label(QStringLiteral("AKTIF"), "TinyCaption"));
    m_activeProfileName = new QLineEdit;
    m_activeProfileName->setObjectName("ActiveProfileName");
    m_activeProfileName->setProperty("uiLiteral", true);
    m_activeProfileName->setReadOnly(true);
    m_activeProfileName->setMinimumWidth(0);
    m_activeProfileName->setFixedHeight(18);
    statusBar()->addWidget(m_activeProfileName, 1);
    m_profileSaveState = Studio::label(QString(), "ProfileSaveState");
    m_profileSaveState->setProperty("uiLiteral", true);
    statusBar()->addWidget(m_profileSaveState);
    connect(profileManager, &ProfileManager::activeProfileChanged, this, [this]() {
        updateProfileState();
    });
    connect(profileManager, &ProfileManager::profileSaveFinished, this,
        [this](const QString &name, const QString &section, bool success) {
            if (name != profileManager->activeProfile()) return;
            if (success) {
                if (section == "all") m_failedProfileSections.clear();
                else m_failedProfileSections.remove(section);
                m_profileHasSaved = true;
            } else m_failedProfileSections.insert(section);
            updateProfileState();
        });
    updateProfileState();
#ifdef MELATI_DEVELOPER_OFFLINE
    auto *editionLabel = Studio::label(QStringLiteral("Developer Offline | v1.0.0"), "HintText");
    editionLabel->setProperty("uiLiteral", true);
    statusBar()->addPermanentWidget(editionLabel);
#else
    statusBar()->addPermanentWidget(Studio::label(QStringLiteral("v1.0.0"),"HintText"));
#endif

    // Navigation shortcuts never dispatch runtime actions.
    for (int i = 0; i < 6; ++i) {
        auto *shortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(i+1)), this);
        connect(shortcut, &QShortcut::activated, this, [this, i]() { setCurrentPage(i); });
    }

    connect(
        runtimeEngine,
        &RuntimeEngine::runningChanged,
        this,
        [this](bool running)
        {
            Q_UNUSED(running);
            refreshInstanceControls();
        }
    );

    UiLanguage::apply(this);
    applySkin(UiLanguage::isOrbit(), false);

    // Restore after constructing the final layout, but before main() calls show().
    // Startup move/resize events must not overwrite the persisted coordinates.
    restoreRememberedWindowGeometry();
    QTimer::singleShot(0, this, [this]() {
        refreshInstanceProfiles();
        refreshInstanceControls();
        m_windowGeometryReady = true;
        captureWindowGeometry();
    });
}

QString MainWindow::windowStatePath() const
{
    if (!assetLibrary) return QString();
    return assetLibrary->globalPath("window_state.json");
}

void MainWindow::loadWindowState()
{
    const QString path = windowStatePath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return;
    m_rememberWindowPosition = doc.object().value("remember").toBool(false);
}

void MainWindow::captureWindowGeometry()
{
    if (!m_windowGeometryReady || !m_rememberWindowPosition ||
        !isVisible() || isMinimized() || m_closing)
        return;
    m_lastWindowGeometry = saveGeometry();
    const QRect normal = normalGeometry();
    m_lastNormalWindowRect = normal.isValid() ? normal : geometry();
}

void MainWindow::saveWindowState()
{
    // Do not persist startup defaults or an unshown license-rejected window.
    if (!m_windowGeometryReady || !isVisible()) return;
    const QString path = windowStatePath();
    if (path.isEmpty()) return;

    captureWindowGeometry();
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        qWarning() << "Window state: cannot create directory" << path;
        return;
    }
    QLockFile lock(path + ".lock");
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(1000)) {
        qWarning() << "Window state: cannot acquire lock" << path;
        return;
    }

    QJsonObject root;
    QFile existing(path);
    if (existing.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(existing.readAll());
        if (doc.isObject()) root = doc.object();
    }

    // Native Qt geometry retains window-frame position, normal size, screen
    // information and maximized state. Keep explicit coordinates as fallback.
    root["version"] = 6;
    root["remember"] = m_rememberWindowPosition;
    if (m_rememberWindowPosition && !m_lastWindowGeometry.isEmpty()) {
        root["geometry"] = QString::fromLatin1(m_lastWindowGeometry.toBase64());
        const QRect g = m_lastNormalWindowRect;
        if (g.isValid()) {
            root["x"] = g.x();
            root["y"] = g.y();
            root["width"] = g.width();
            root["height"] = g.height();
        }
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Window state: cannot open" << path << file.errorString();
        return;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        qWarning() << "Window state: incomplete write" << path << file.errorString();
        file.cancelWriting();
        return;
    }
    if (!file.commit())
        qWarning() << "Window state: commit failed" << path << file.errorString();
}

void MainWindow::restoreRememberedWindowGeometry()
{
    if (!m_rememberWindowPosition) return;
    const QString path = windowStatePath();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return;

    const QJsonObject root = doc.object();
    const QByteArray native = QByteArray::fromBase64(root.value("geometry").toString().toLatin1());
    if (root.value("version").toInt(1) >= 6 && !native.isEmpty() && restoreGeometry(native)) {
        // Do not reopen minimized. Keep the original maximized state if any.
        if (isMinimized()) setWindowState(windowState() & ~Qt::WindowMinimized);
        m_lastWindowGeometry = saveGeometry();
        m_lastNormalWindowRect = normalGeometry();
        return;
    }
    QRect requested;

    const bool hasExplicitRect =
        root.contains("x") &&
        root.contains("y") &&
        root.contains("width") &&
        root.contains("height");

    if (hasExplicitRect) {
        requested = QRect(
            root.value("x").toInt(),
            root.value("y").toInt(),
            root.value("width").toInt(),
            root.value("height").toInt()
        );
    } else {
        // Older builds sometimes stored only native geometry.
        if (!native.isEmpty() && restoreGeometry(native)) {
            if (isMinimized()) setWindowState(windowState() & ~Qt::WindowMinimized);
            m_lastWindowGeometry = saveGeometry();
            m_lastNormalWindowRect = normalGeometry();
        }
        return;
    }

    if (requested.width() <= 0 || requested.height() <= 0) return;

    QScreen *targetScreen = QGuiApplication::screenAt(requested.center());
    if (!targetScreen) {
        int bestArea = 0;
        for (QScreen *screen : QGuiApplication::screens()) {
            if (!screen) continue;
            const QRect overlap = screen->availableGeometry().intersected(requested);
            const int area = overlap.width() * overlap.height();
            if (area > bestArea) {
                bestArea = area;
                targetScreen = screen;
            }
        }
    }
    if (!targetScreen) targetScreen = QGuiApplication::primaryScreen();
    if (!targetScreen) {
        setGeometry(requested);
        return;
    }

    const QRect area = targetScreen->availableGeometry();
    // At high display scaling, the logical screen can be smaller than the
    // minimum window. Keep valid clamp bounds and anchor the window on screen.
    const int restoredWidth = qBound(minimumWidth(), requested.width(), qMax(minimumWidth(),area.width()));
    const int restoredHeight = qBound(minimumHeight(), requested.height(), qMax(minimumHeight(),area.height()));
    const int maxX = area.right() - restoredWidth + 1;
    const int maxY = area.bottom() - restoredHeight + 1;
    const int restoredX = qBound(area.left(), requested.x(), qMax(area.left(), maxX));
    const int restoredY = qBound(area.top(), requested.y(), qMax(area.top(), maxY));

    setGeometry(restoredX, restoredY, restoredWidth, restoredHeight);
}

void MainWindow::scheduleWindowStateSave()
{
    if (!m_windowGeometryReady || !m_rememberWindowPosition ||
        !isVisible() || isMinimized() || m_closing) return;
    // Cache the last visible geometry immediately, but debounce disk writes.
    captureWindowGeometry();
    if (m_windowStateSaveTimer) m_windowStateSaveTimer->start();
}

void MainWindow::moveEvent(QMoveEvent *event)
{
    QMainWindow::moveEvent(event);
    scheduleWindowStateSave();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    sizeNavigation();
    scheduleWindowStateSave();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange)
        scheduleWindowStateSave();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Save at the FIRST close request, before asynchronous runtime shutdown.
    // A second close after the workers stop must not overwrite the snapshot.
    if (!m_closing) {
        if (m_windowStateSaveTimer) m_windowStateSaveTimer->stop();
        saveWindowState();
    }
    stopAllInstances();
    if ((m_primaryRuntime && m_primaryRuntime->isRunning()) || (m_secondaryRuntime && m_secondaryRuntime->isRunning())) {
        m_closing = true;
        event->ignore();
        return;
    }
    if (m_windowStateSaveTimer) m_windowStateSaveTimer->stop();
    QMainWindow::closeEvent(event);
}

QWidget *MainWindow::createNavigationBar()
{
    auto *bar=new QFrame;
    bar->setObjectName("DesktopNavigation");
    auto *layout=new QVBoxLayout(bar);
    layout->setContentsMargins(0,0,0,0);layout->setSpacing(3);
    m_navCaption = TealGold::label("NAVIGASI","CommandNavCaption");
    layout->addWidget(m_navCaption);
    m_navigationGroup=new QButtonGroup(this);
    m_navigationGroup->setExclusive(true);
    const QStringList names={"Dashboard","Pengaturan","Lineup","Tools","Log","Instances"};
    const QStringList icons={"dashboard","settings","lineup","tools","log","instances"};
    for(int i=0;i<names.size();++i) {
        auto *button=new Command::Navigation;
        button->setObjectName("DesktopNavButton");
        button->setText(names[i]);button->setToolTip(names[i]);button->setAccessibleName(names[i]);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setIcon(TealGold::icon(icons[i],QColor("#EDF5F7")));button->setIconSize(QSize(17,17));
        button->setFixedHeight(34);
        button->setCheckable(true);button->setChecked(i==0);
        button->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        button->setCursor(Qt::PointingHandCursor);
        m_navigationGroup->addButton(button,i);
        connect(button,&QToolButton::clicked,this,[this,i](){setCurrentPage(i);});
        layout->addWidget(button);
    }
    return bar;
}

QWidget *MainWindow::createCommandBar()
{
    auto *topBar = new QFrame;
    topBar->setObjectName("DesktopCommandBar");
    auto *layout = new QGridLayout(topBar);
    layout->setContentsMargins(9,8,9,8);
    layout->setSpacing(6);
    m_profileControls = new QWidget;
    auto *profileLayout = new QGridLayout(m_profileControls);
    profileLayout->setContentsMargins(0,0,0,0);
    profileLayout->setSpacing(3);
    m_profileCaption = Studio::label(QStringLiteral("PROFIL"), "ModernTopFieldCaption");
    profileCombo = new Studio::ComboBox;
    profileCombo->setObjectName("ProfileCombo");
    profileCombo->setMinimumWidth(0);
    profileCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    profileCombo->setMinimumContentsLength(8);
    profileCombo->setToolTip(QStringLiteral("Pilih profil, lalu Muat."));
    auto *load = TealGold::button(QStringLiteral("MUAT"),"neutral","load");
    auto *save = TealGold::button(QStringLiteral("SIMPAN"),"gold","save");
    auto *newButton = TealGold::button(QStringLiteral("BARU"),"neutral","add");
    auto *deleteButton = TealGold::button(QStringLiteral("HAPUS"),"danger","delete");
    for (auto *button : {load,save,newButton,deleteButton}) {
        button->setMinimumHeight(25);
        button->setMaximumHeight(27);
        button->setMinimumWidth(0);
        button->setIconSize(QSize(13,13));
    }
    connect(load,&QPushButton::clicked,this,&MainWindow::loadSelectedProfile);
    connect(save,&QPushButton::clicked,this,&MainWindow::saveSelectedProfile);
    connect(newButton,&QPushButton::clicked,this,&MainWindow::createNewProfile);
    connect(deleteButton,&QPushButton::clicked,this,&MainWindow::deleteSelectedProfile);
    m_profileSelectionHint = Studio::label(QString(),"ProfilePendingBadge",true);
    m_profileSelectionHint->setProperty("uiLiteral",true);
    save->setObjectName("SaveActiveProfileButton");
    load->setObjectName("LoadSelectedProfileButton");
    save->setToolTip(QStringLiteral("Simpan profil aktif."));
    connect(profileCombo, qOverload<int>(&QComboBox::currentIndexChanged), this,
        [this]() { updateProfileState(); });

    m_languageCombo = new Studio::ComboBox;
    m_languageCombo->setObjectName("LanguageCombo");
    m_languageCombo->addItem(QStringLiteral("Indonesia"), QStringLiteral("id"));
    m_languageCombo->addItem(QStringLiteral("English"), QStringLiteral("en"));
    m_languageCombo->setMinimumWidth(0);
    m_languageCombo->setAccessibleName(QStringLiteral("BAHASA"));
    m_languageCombo->setCurrentIndex(UiLanguage::isEnglish() ? 1 : 0);
    auto *languageLabel = TealGold::label(QStringLiteral("BAHASA"),"TgCaption");
    auto *autosave = TealGold::label(QStringLiteral("Simpan otomatis aktif"),"AutoSaveCaption");
    m_autoSaveCaption = autosave;
    m_themeCombo = new Studio::ComboBox;
    m_themeCombo->setObjectName("ThemeCombo");
    m_themeCombo->setAccessibleName("Tema");
    m_themeCombo->setToolTip("Tema");
    m_themeCombo->setProperty("uiLiteral",true);
    m_themeCombo->addItem(TealGold::icon("position",QColor("#BFA7FF")),"Orbit","orbit");
    m_themeCombo->addItem(TealGold::icon("position",QColor("#E5B94F")),"Teal Gold","teal_gold");
    m_themeCombo->addItem(TealGold::icon("position",QColor("#00F9D3")),"Command","command");
    m_themeCombo->setCurrentIndex(m_themeCombo->findData(UiLanguage::isCommand() ? "command"
        : UiLanguage::isOrbit() ? "orbit" : "teal_gold"));

    const auto arrange = [this,layout,profileLayout,languageLabel,autosave,
                          load,save,newButton,deleteButton](bool orbit) {
        // Remove only the layout items. Widgets retain focus policies, values and actions.
        for (auto *grid : {layout,profileLayout}) {
            while (grid->count()) delete grid->takeAt(0);
            for (int i=0; i<grid->columnCount(); ++i) grid->setColumnStretch(i,0);
        }
        save->setIcon(TealGold::icon("save",orbit ? QColor("#C7B9FF") : QColor("#F8DB83")));
        for (auto *button : {load,save,newButton,deleteButton})
            button->setFixedHeight(orbit ? 29 : 27);
        layout->setContentsMargins(orbit ? QMargins(16,8,16,8) : QMargins(9,8,9,8));
        profileLayout->setSpacing(orbit ? 6 : 3);
        languageLabel->setVisible(!orbit);
        m_profileCaption->setVisible(!orbit || m_profileSelectionHint->isHidden());
        m_languageCombo->setMinimumWidth(orbit ? 112 : 0);
        m_themeCombo->setMinimumWidth(orbit ? 117 : 0);
        if (orbit) {
            // A pending selection replaces the caption instead of squeezing the actions.
            profileLayout->addWidget(m_profileCaption,0,0);
            profileLayout->addWidget(m_profileSelectionHint,0,0);
            profileLayout->addWidget(profileCombo,0,1);
            profileLayout->addWidget(load,0,2);
            profileLayout->addWidget(save,0,3);
            profileLayout->addWidget(newButton,0,4);
            profileLayout->addWidget(deleteButton,0,5);
            profileLayout->setColumnStretch(1,1);
            layout->addWidget(m_profileControls,0,0);
            layout->addWidget(autosave,0,1,Qt::AlignCenter);
            layout->setColumnStretch(1,1);
            layout->addWidget(m_languageCombo,0,2);
            layout->addWidget(m_themeCombo,0,3);
            autosave->setVisible(width()>=940);
            profileCombo->setMinimumWidth(112);
            m_profileControls->setMaximumWidth(588);
        } else {
            profileCombo->setMinimumWidth(0);
            m_profileControls->setMaximumWidth(QWIDGETSIZE_MAX);
            autosave->show();
            profileLayout->addWidget(m_profileCaption,0,0,1,2);
            profileLayout->addWidget(profileCombo,1,0,1,2);
            profileLayout->addWidget(load,2,0);
            profileLayout->addWidget(save,2,1);
            profileLayout->addWidget(newButton,3,0);
            profileLayout->addWidget(deleteButton,3,1);
            profileLayout->addWidget(m_profileSelectionHint,4,0,1,2);
            profileLayout->setColumnStretch(0,1);
            profileLayout->setColumnStretch(1,1);
            const bool command = m_themeCombo->currentData()=="command";
            layout->addWidget(m_themeCombo,command ? 3 : 0,0);
            layout->addWidget(languageLabel,1,0);
            layout->addWidget(m_languageCombo,2,0);
            layout->addWidget(m_profileControls,command ? 0 : 3,0);
            layout->addWidget(autosave,4,0);
        }
    };
    arrange(UiLanguage::isOrbit());
    connect(m_themeCombo,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,arrange](int index) {
        if (index<0) return;
        const bool orbit = m_themeCombo->currentData()=="orbit";
        setUpdatesEnabled(false);
        arrange(orbit);
        applySkin(orbit);
        setUpdatesEnabled(true);
        m_themeCombo->setFocus(Qt::OtherFocusReason);
    });
    connect(m_languageCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int index) {
        UiLanguage::setCurrent(index == 1 ? UiLanguage::Language::English : UiLanguage::Language::Indonesian);
        UiLanguage::apply(this);
        setCurrentPage(pages ? pages->currentIndex() : 0);
        dashboardPage->setData(dashboardPage->currentData());
        updateProfileState();
        if (UiLanguage::isCommand()) update();
    });
    refreshProfileCombo(profileManager ? profileManager->activeProfile() : QString());
    return topBar;
}

void MainWindow::setCurrentPage(int pageIndex)
{
    if (!pages || pageIndex < 0 || pageIndex >= pages->count())
        return;

    pages->setCurrentIndex(pageIndex);
    if (pageIndex == 5) { refreshInstanceProfiles(); refreshInstanceControls(); refreshSystemPerformance(); }
    if (m_navigationGroup && m_navigationGroup->button(pageIndex))
        m_navigationGroup->button(pageIndex)->setChecked(true);


}

void MainWindow::sizeNavigation()
{
    if (!m_orbitBar || !m_commandBar || !m_navigationBar) return;
    const bool orbit = UiLanguage::isOrbit();
    const bool compact = orbit && width()<900;
    const bool shortWindow = orbit && height()<650;
    const bool command = UiLanguage::isCommand();
    const bool showHint = !command && (!orbit || width()>=940);
    const int scale = command ? qBound(70,5*qMin(width()*20/1448,height()*20/1051),100) : 0;
    const int state = int(orbit) + 2*int(compact) + 4*int(shortWindow) + 8*int(showHint) + scale*16;
    if (state==m_navigationState) return;
    m_navigationState=state;
    const auto px = [scale](int n){return n*scale/100;};
    m_classicBrand->setVisible(!command);
    m_commandBrand->setVisible(command);
    m_commandBrand->setFixedHeight(px(132));
    m_navCaption->setVisible(command);
    m_navCaption->setFixedHeight(px(50));
    m_sidebarScroll->setFixedWidth(command ? qMax(180,px(224)) : 190);
    m_runtimeLight->setVisible(command);
    m_runtimeLight->setGeometry(px(14),scale>=85 ? 23 : 18,14,14);
    m_runtimeCard->setMinimumHeight(command ? px(63) : 0);
    auto *side = static_cast<QVBoxLayout *>(m_sidebarScroll->widget()->layout());
    side->setContentsMargins(command ? QMargins(1,1,1,4) : QMargins(9,12,9,8));
    side->setSpacing(command ? px(10) : 9);
    m_runtimeCard->parentWidget()->layout()->setContentsMargins(command ? QMargins(px(11),px(4),px(9),0) : QMargins());
    m_runtimeCard->layout()->setContentsMargins(command ? QMargins(px(30),6,px(13),6) : QMargins(11,11,11,11));
    m_runtimeCard->layout()->setSpacing(command ? 1 : 6);
    const bool large = command && scale>=85;
    if (m_commandBar->property("large").toBool()!=large) {
        m_commandBar->setProperty("large",large);
        for (auto *field : m_commandBar->findChildren<QWidget *>()) {
            field->style()->unpolish(field);
            field->style()->polish(field);
            field->updateGeometry();
        }
    }
    m_sidebarArt->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
    m_sidebarArt->setScaledContents(command);
    m_sidebarArt->setPixmap(command
        ? QPixmap(":/themes/command/rail.png").scaled(m_sidebarScroll->width()-4,px(scale<85 ? 60 : 103),Qt::IgnoreAspectRatio,Qt::SmoothTransformation)
        : QPixmap(":/themes/teal_gold/backgrounds/castle.png").scaledToHeight(46,Qt::SmoothTransformation));
    statusBar()->setFixedHeight(command ? px(52) : 22);
    if (command) dashboardPage->fitCommand(scale);
    for (auto *b : m_profileControls->findChildren<QPushButton *>()) {
        b->setFixedHeight(command ? px(39) : orbit ? 29 : 27);
        b->setIconSize(command ? QSize(px(18),px(18)) : QSize(13,13));
    }
    for (auto *combo : {profileCombo,m_languageCombo,m_themeCombo})
        combo->setMinimumHeight(command ? px(38) : 0);
    m_orbitName->setVisible(!compact);
    m_autoSaveCaption->setVisible(showHint);
    m_commandBar->layout()->setSpacing(command ? px(9) : 6);
    if (command) {
        m_profileControls->layout()->setSpacing(px(7));
        m_commandBar->layout()->setContentsMargins(11,8,9,8);
    }
    if (orbit) m_commandBar->layout()->setContentsMargins(shortWindow ? QMargins(10,5,10,5) : QMargins(16,8,16,8));
    for (auto *banner : findChildren<Orbit::Banner *>()) banner->applyTheme(shortWindow,command ? scale : 100);
    for (auto *button : m_navigationGroup->buttons()) {
        auto *tab = static_cast<QToolButton *>(button);
        tab->setToolButtonStyle(compact ? Qt::ToolButtonTextOnly : Qt::ToolButtonTextBesideIcon);
        tab->setSizePolicy(orbit ? QSizePolicy::Preferred : QSizePolicy::Expanding,QSizePolicy::Fixed);
        tab->setFixedHeight(command ? px(51) : orbit ? (shortWindow ? 41 : 51) : 34);
    }
}

void MainWindow::applySkin(bool orbit, bool persist)
{
    const auto selected = m_themeCombo->currentData()=="command" ? UiLanguage::Skin::Command
        : orbit ? UiLanguage::Skin::Orbit : UiLanguage::Skin::TealGold;
    if (persist && !UiLanguage::setSkin(selected))
        statusBar()->showMessage(UiLanguage::translate(
            "Tema hanya berlaku untuk sesi ini. Pengaturan tidak dapat disimpan."),6000);

    auto *heading = static_cast<QHBoxLayout *>(m_orbitBar->layout());
    auto *side = static_cast<QVBoxLayout *>(m_sidebarScroll->widget()->layout());
    auto *root = static_cast<QVBoxLayout *>(centralWidget()->layout());
    auto *nav = static_cast<QBoxLayout *>(m_navigationBar->layout());
    nav->setDirection(orbit ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    nav->setSpacing(UiLanguage::isCommand() ? 1 : orbit ? 2 : 3);
    for (int i=0;i<m_languageCombo->count();++i)
        m_languageCombo->setItemIcon(i,UiLanguage::isCommand() ? TealGold::icon("language",QColor("#EDF5F7")) : QIcon{});
    const QString configTitle=UiLanguage::translate(UiLanguage::isCommand() ? "Konfigurasi" : "Pengaturan");
    auto *configTab=m_navigationGroup->button(1);
    configTab->setText(configTitle);
    configTab->setToolTip(configTitle);
    configTab->setAccessibleName(configTitle);
    if (auto *title=configPage->findChild<QLabel *>("DashboardHeading"))
        title->setText(configTitle);
    m_profileCaption->setText(UiLanguage::translate(UiLanguage::isCommand() ? "PROFIL & DATA" : "PROFIL"));
    if (orbit) {
        heading->insertWidget(2,m_navigationBar,4);
        root->addWidget(m_commandBar);
    } else if (m_navigationBar->parentWidget()!=m_sidebarScroll->widget()) {
        side->insertWidget(2,m_navigationBar);
        side->addWidget(m_commandBar);
    }
    m_navigationBar->show();
    m_commandBar->show();
    m_sidebarScroll->setVisible(!orbit);
    m_orbitBar->setVisible(orbit);
    dashboardPage->applyAppearance(orbit);
    m_navigationState=-1;
    sizeNavigation();
    QString style=Theme::styleFor(true);
    style.replace("#0B1521","#0B1D24",Qt::CaseInsensitive);
    style.replace("#101E2D","#0D232A",Qt::CaseInsensitive);
    style.replace("#112232","#122B33",Qt::CaseInsensitive);
    style.replace("#152638","#132E36",Qt::CaseInsensitive);
    style.replace("#30465B","#31565E",Qt::CaseInsensitive);
    style.replace("#253A4D","#21434A",Qt::CaseInsensitive);
    style.replace("#D9B765","#E5B94F",Qt::CaseInsensitive);
    setStyleSheet(Orbit::style(style+TealGold::stylesheet()));
    setCurrentPage(pages ? pages->currentIndex() : 0);
}

void MainWindow::refreshProfileCombo(const QString &selected)
{
    if (!profileCombo || !profileManager)
        return;

    QString target = selected.trimmed();
    if (target.isEmpty())
        target = profileManager->activeProfile();

    const QStringList names = profileManager->profileNames();

    const auto updateCombo = [&names, &target](QComboBox *combo)
    {
        if (!combo)
            return;

        const QSignalBlocker blocker(combo);
        combo->clear();
        combo->addItems(names);

        int index = combo->findText(target);
        if (index < 0)
            index = combo->findText("Default");
        if (index < 0 && combo->count() > 0)
            index = 0;
        if (index >= 0)
            combo->setCurrentIndex(index);
    };

    updateCombo(profileCombo);
    refreshInstanceProfiles();
    updateProfileState();
}

void MainWindow::loadSelectedProfile()
{
    if (!profileCombo || !profileManager)
        return;

    if (!canReplaceProfileData()) return;

    const QString name = profileCombo->currentText().trimmed();
    if (!profileManager->setActiveProfile(name))
    {
        QMessageBox::warning(this, "Profile", "Profile tidak ditemukan.");
        refreshProfileCombo();
        return;
    }

    configPage->reloadFromProfile();
    dashboardPage->reloadFromProfile();
    lineupPage->reloadFromProfile();
    m_failedProfileSections.clear();
    m_profileHasSaved = false;
    refreshProfileCombo(name);
}

void MainWindow::saveSelectedProfile()
{
    if (!profileCombo || !profileManager)
        return;

    const QString name = profileManager->activeProfile();
    if (name.isEmpty())
        return;

    if (!profileManager->saveProfile(
            name,
            configPage->currentData(),
            dashboardPage->currentData(),
            lineupPage->currentData()
        ))
    {
        QMessageBox::warning(this, "Profile", "Gagal menyimpan profile.");
        return;
    }

    updateProfileState();
}

void MainWindow::createNewProfile()
{
    if (!profileManager)
        return;

    bool ok = false;
    const QString name = QInputDialog::getText(
        this,
        "Profile Baru",
        "Nama profile baru:",
        QLineEdit::Normal,
        QString(),
        &ok
    ).trimmed();

    if (!ok || name.isEmpty())
        return;

    if (profileManager->profileNames().contains(name, Qt::CaseInsensitive))
    {
        QMessageBox::warning(this, "Profile", "Nama profile sudah ada.");
        return;
    }

    if (!profileManager->saveProfile(
            name,
            configPage->currentData(),
            dashboardPage->currentData(),
            lineupPage->currentData()
        ))
    {
        QMessageBox::warning(this, "Profile", "Gagal membuat profile baru.");
        return;
    }

    refreshProfileCombo(name);
}

void MainWindow::deleteSelectedProfile()
{
    if (!profileCombo || !profileManager)
        return;

    const QString name = profileCombo->currentText().trimmed();

    if (name.compare("Default", Qt::CaseInsensitive) == 0)
    {
        QMessageBox::information(this, "Profile", "Profile Default tidak bisa dihapus.");
        return;
    }

    const auto answer = QMessageBox::question(
        this,
        "Hapus Profile",
        QString("Hapus profile '%1'?").arg(name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );

    if (answer != QMessageBox::Yes)
        return;

    const QString workingProfile = profileManager->activeProfile();
    if (!profileManager->deleteProfile(name))
    {
        QMessageBox::warning(this, "Profile", "Gagal menghapus profile.");
        return;
    }

    if (name == workingProfile) {
        configPage->reloadFromProfile();
        dashboardPage->reloadFromProfile();
        lineupPage->reloadFromProfile();
        m_failedProfileSections.clear();
        m_profileHasSaved = false;
    }
    refreshProfileCombo(profileManager->activeProfile());
}

void MainWindow::updateProfileState()
{
    if (!profileManager || !profileCombo) return;
    const QString active = profileManager->activeProfile();
    if (dashboardPage && configPage)
        dashboardPage->setProfileContext(active, configPage->currentData());
    const bool pending = profileCombo->currentText() != active;
    profileCombo->setProperty("pending", pending);
    profileCombo->setToolTip(UiLanguage::translate(QStringLiteral("Profil aktif: %1. Pilih profil lain lalu Muat.")).arg(active));
    profileCombo->style()->unpolish(profileCombo);
    profileCombo->style()->polish(profileCombo);
    if (m_profileSelectionHint) {
        m_profileSelectionHint->setText(UiLanguage::translate(QStringLiteral("Belum dimuat")));
        m_profileSelectionHint->setVisible(pending);
        m_profileCaption->setVisible(!UiLanguage::isOrbit() || !pending);
    }
    if (m_activeProfileName) {
        if (m_activeProfileName->text() != active) {
            m_activeProfileName->setText(active);
            m_activeProfileName->setCursorPosition(0);
        }
        m_activeProfileName->setToolTip(active);
    }
    if (m_profileSaveState) {
        const bool failed = !m_failedProfileSections.isEmpty();
        m_profileSaveState->setText(UiLanguage::translate(failed ? QStringLiteral("Gagal simpan")
            : m_profileHasSaved ? QStringLiteral("Tersimpan") : QStringLiteral("Dimuat")));
        m_profileSaveState->setProperty("failed", failed);
        m_profileSaveState->setToolTip(UiLanguage::translate(failed
            ? QStringLiteral("Perubahan belum tersimpan. Tekan Simpan untuk mencoba lagi.")
            : QStringLiteral("Perubahan disimpan otomatis ke profil aktif.")));
        m_profileSaveState->style()->unpolish(m_profileSaveState);
        m_profileSaveState->style()->polish(m_profileSaveState);
    }
}

bool MainWindow::canReplaceProfileData()
{
    if (m_failedProfileSections.isEmpty()) return true;
    const auto answer = QMessageBox::warning(this,
        UiLanguage::translate(QStringLiteral("Perubahan belum tersimpan")),
        UiLanguage::translate(QStringLiteral("Simpan perubahan profil aktif sebelum memuat profil?")),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Cancel) return false;
    if (answer == QMessageBox::Discard) return true;
    return profileManager->saveProfile(profileManager->activeProfile(),
        configPage->currentData(), dashboardPage->currentData(), lineupPage->currentData());
}

QWidget *MainWindow::createInstancesPage()
{
    auto *page = new QWidget;
    page->setObjectName("InstancesPage");
    auto *root = new QVBoxLayout(page);
    TealGold::pageHeader(root,"Instances","Gunakan profil dan port ADB yang berbeda untuk setiap emulator.");
    auto *body = new QWidget;
    auto *layout = new QVBoxLayout(body);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(9);
    root->addWidget(TealGold::scroll(body),1);

    auto *cards = new QHBoxLayout;
    cards->setSpacing(9);
    const auto makeCard = [&](const QString &title,InstanceView &view,QPushButton *&start,
                              QPushButton *&stop,bool secondary) {
        auto *card = TealGold::card();
        auto *column = static_cast<QVBoxLayout *>(card->layout());
        column->setSpacing(8);
        auto *heading = TealGold::section(column,"device",title);
        view.status = TealGold::label({},"InstanceStatus");
        view.status->setWordWrap(true);
        view.status->setProperty("uiLiteral",true);
        view.status->setProperty("active",false);
        view.status->setAlignment(Qt::AlignCenter);
        heading->addWidget(view.status,0,Qt::AlignRight);

        if (secondary) {
            m_secondaryProfile = new Studio::ComboBox;
            m_secondaryProfile->setObjectName("SecondaryProfile");
            m_secondaryProfile->setAccessibleName("Profil Instance 02");
            m_secondaryProfile->setProperty("uiLiteral",true);
            column->addWidget(m_secondaryProfile);
        } else {
            view.profile = TealGold::label({},"PrimaryProfile");
            view.profile->setProperty("uiLiteral",true);
            view.profile->setMinimumHeight(30);
            column->addWidget(view.profile);
        }

        auto *device = new QHBoxLayout;
        device->addWidget(TealGold::glyph("position",15));
        view.port = TealGold::label({},"TgReadout");
        device->addWidget(view.port);
        device->addStretch();
        device->addWidget(TealGold::glyph("timer",15));
        view.session = TealGold::label("00:00:00","TgReadout");
        device->addWidget(view.session);
        column->addLayout(device);

        auto *stats = new QHBoxLayout;
        const auto metric = [stats](const QString &caption) {
            auto *group = new QVBoxLayout;
            group->setSpacing(2);
            auto *name = TealGold::label(caption,"TinyCaption");
            name->setAlignment(Qt::AlignCenter);
            auto *value = TealGold::label("0","TgCount");
            value->setAlignment(Qt::AlignCenter);
            group->addWidget(name);
            group->addWidget(value);
            stats->addLayout(group,1);
            return value;
        };
        view.attacks = metric("Attack");
        view.walls = metric("Wall");
        view.recoveries = metric("Recovery");
        column->addLayout(stats);
        auto *actions = new QHBoxLayout;
        start = TealGold::button("MULAI","teal","play");
        stop = TealGold::button("HENTIKAN","danger","stop");
        for (auto *button : {start,stop}) {
            button->setMinimumHeight(31);
            actions->addWidget(button,1);
        }
        column->addLayout(actions);
        cards->addWidget(card,1);
    };
    makeCard("Instance 01",m_primaryView,m_startPrimary,m_stopPrimary,false);
    makeCard("Instance 02",m_secondaryView,m_startSecondary,m_stopSecondary,true);
    layout->addLayout(cards);

    auto *actions = new QHBoxLayout;
    m_startAll = TealGold::button("MULAI SEMUA","gold","play");
    m_stopAll = TealGold::button("HENTIKAN SEMUA","danger","stop");
    actions->addWidget(m_startAll,1);
    actions->addWidget(m_stopAll,1);
    layout->addLayout(actions);
    auto *logHead = TealGold::section(layout,"log","Log Instance 02");
    m_systemPerformance = Studio::label("CPU --  ·  RAM --","HintText",true);
    m_systemPerformance->setAlignment(Qt::AlignVCenter|Qt::AlignRight);
    logHead->addWidget(m_systemPerformance,1);
    m_secondaryLog = new QPlainTextEdit;
    m_secondaryLog->setObjectName("SecondaryLog");
    m_secondaryLog->setReadOnly(true);
    m_secondaryLog->setMaximumBlockCount(1500);
    m_secondaryLog->setMinimumHeight(105);
    installLogEmptyState(m_secondaryLog);
    layout->addWidget(m_secondaryLog,1);
    m_dualStartTimer = new QTimer(this); m_dualStartTimer->setSingleShot(true);
    connect(m_dualStartTimer,&QTimer::timeout,this,[this](){ if (!m_closing && m_primaryRuntime->isRunning() && m_primaryStatus != "STOPPING") startSecondary(); refreshInstanceControls(); });
    connect(m_startPrimary,&QPushButton::clicked,this,[this](){ emit dashboardPage->startRuntimeRequested(); });
    connect(m_stopPrimary,&QPushButton::clicked,m_primaryRuntime,&RuntimeEngine::stop);
    connect(m_startSecondary,&QPushButton::clicked,this,&MainWindow::startSecondary);
    connect(m_stopSecondary,&QPushButton::clicked,m_secondaryRuntime,&RuntimeEngine::stop);
    connect(m_startAll,&QPushButton::clicked,this,&MainWindow::startAllInstances);
    connect(m_stopAll,&QPushButton::clicked,this,&MainWindow::stopAllInstances);
    connect(m_secondaryProfile,&QComboBox::currentTextChanged,this,[this](const QString &name){
        QSettings().setValue("dual/secondaryProfile",name); refreshInstanceControls();
    });
    connect(m_primaryRuntime,&RuntimeEngine::statusChanged,this,[this](const QString &status){m_primaryStatus=status;refreshInstanceControls();});
    connect(m_primaryRuntime,&RuntimeEngine::runningChanged,this,[this](bool running){
        if(running){m_primaryAttacks=m_primaryWalls=m_primaryRecoveries=0;m_primaryElapsed=0;m_primaryClock.start();}
        else if(m_primaryClock.isValid()){m_primaryElapsed=m_primaryClock.elapsed();m_primaryClock.invalidate();}
        refreshInstanceControls();
    });
    connect(m_secondaryRuntime,&RuntimeEngine::runningChanged,this,[this](bool running){
        if(running){m_secondaryElapsed=0;m_secondaryClock.start();}
        else if(m_secondaryClock.isValid()){m_secondaryElapsed=m_secondaryClock.elapsed();m_secondaryClock.invalidate();}
        refreshInstanceControls();
    });
    connect(m_primaryRuntime,&RuntimeEngine::battleStarted,this,[this](){++m_primaryAttacks;refreshInstanceControls();});
    connect(m_primaryRuntime,&RuntimeEngine::recoveryAction,this,[this](){++m_primaryRecoveries;refreshInstanceControls();});
    connect(m_primaryRuntime,&RuntimeEngine::wallsUpgraded,this,[this](const QString &,int count){if(count>0)m_primaryWalls+=count;refreshInstanceControls();});
    connect(m_secondaryRuntime,&RuntimeEngine::statusChanged,this,[this](const QString &status){m_secondaryStatus=status;refreshInstanceControls();});
    connect(m_secondaryRuntime,&RuntimeEngine::logMessage,this,[this](const QString &message){
        m_secondaryLog->appendPlainText(QDateTime::currentDateTime().toString("[HH:mm:ss] ")+message);
    });
    connect(m_secondaryRuntime,&RuntimeEngine::navigationFinished,this,[this](bool ok,const QString &message){
        m_secondaryLog->appendPlainText((ok?QString("[DONE] "):QString("[STOP] "))+message);
    });
    connect(m_secondaryRuntime,&RuntimeEngine::battleStarted,this,[this](){++m_secondaryAttacks;refreshInstanceControls();});
    connect(m_secondaryRuntime,&RuntimeEngine::recoveryAction,this,[this](){++m_secondaryRecoveries;refreshInstanceControls();});
    connect(m_secondaryRuntime,&RuntimeEngine::wallsUpgraded,this,[this](const QString &,int count){if(count>0)m_secondaryWalls+=count;refreshInstanceControls();});
    // Refresh current ports when Settings is edited without reloading a profile.
    auto *refresh = new QTimer(page); refresh->setInterval(750);
    connect(refresh,&QTimer::timeout,this,[this](){if(pages->currentIndex()==5){refreshInstanceControls();refreshSystemPerformance();}}); refresh->start();
    return page;
}

void MainWindow::refreshInstanceProfiles()
{
    if(!m_secondaryProfile || !profileManager || (m_secondaryRuntime && m_secondaryRuntime->isRunning()) || (m_dualStartTimer && m_dualStartTimer->isActive())) return;
    const QStringList names=profileManager->profileNames();
    QString selected=m_secondaryProfile->currentText();
    if(selected.isEmpty())selected=QSettings().value("dual/secondaryProfile").toString();
    const QSignalBlocker blocker(m_secondaryProfile);
    m_secondaryProfile->clear(); m_secondaryProfile->addItems(names);
    if(names.contains(selected))m_secondaryProfile->setCurrentText(selected);
    else for(const auto &name:names)if(name!=profileManager->activeProfile()){m_secondaryProfile->setCurrentText(name);break;}
}

void MainWindow::refreshInstanceControls()
{
    if(!m_secondaryProfile || !m_primaryRuntime || !m_secondaryRuntime || !configPage) return;
    const bool a=m_primaryRuntime->isRunning(),b=m_secondaryRuntime->isRunning();
    const bool pending=m_dualStartTimer && m_dualStartTimer->isActive();
    const bool busy=a||b||pending;
    const QString primary=a?m_primaryLaunchProfile:profileManager->activeProfile();
    const QString secondary=b?m_secondaryLaunchProfile:m_secondaryProfile->currentText();
    const int portA=a?m_primaryPort:configPage->currentData().port;
    const int portB=b?m_secondaryPort:profileManager->loadConfig(secondary).port;
    TealGold::setShortText(m_primaryView.profile,primary,190);
    m_secondaryProfile->setToolTip(secondary);
    const auto update = [](InstanceView &view,bool running,const QString &state,int port,
                           int attacks,int walls,int recoveries,qint64 elapsed) {
        const auto seconds = elapsed/1000;
        const auto duration = QString("%1:%2:%3").arg(seconds/3600,2,10,QLatin1Char('0'))
            .arg((seconds/60)%60,2,10,QLatin1Char('0')).arg(seconds%60,2,10,QLatin1Char('0'));
        if (view.status->property("active").toBool()!=running)
            TealGold::statusActive(view.status,running);
        view.status->setText(UiLanguage::translate(state));
        view.port->setText(QString("ADB %1").arg(port));
        view.session->setText(duration);
        view.attacks->setText(QString::number(attacks));
        view.walls->setText(QString::number(walls));
        view.recoveries->setText(QString::number(recoveries));
    };
    update(m_primaryView,a,a?m_primaryStatus:"STOPPED",portA,m_primaryAttacks,m_primaryWalls,
           m_primaryRecoveries,m_primaryClock.isValid()?m_primaryClock.elapsed():m_primaryElapsed);
    update(m_secondaryView,b,b?m_secondaryStatus:(pending?"QUEUED":"STOPPED"),portB,
           m_secondaryAttacks,m_secondaryWalls,m_secondaryRecoveries,
           m_secondaryClock.isValid()?m_secondaryClock.elapsed():m_secondaryElapsed);
    m_startPrimary->setEnabled(!a&&!pending&&!m_closing); m_stopPrimary->setEnabled(a);
    m_startSecondary->setEnabled(!b&&!pending&&!m_closing&&!secondary.isEmpty()); m_stopSecondary->setEnabled(b);
    m_startAll->setEnabled(!busy&&!m_closing); m_stopAll->setEnabled(busy);
    m_secondaryProfile->setEnabled(!b&&!pending&&!m_closing);
    if(m_profileControls)m_profileControls->setEnabled(!busy);
    if(m_languageCombo)m_languageCombo->setEnabled(!busy);
    if(m_themeCombo)m_themeCombo->setEnabled(!busy);
    configPage->setEnabled(!busy); lineupPage->setEnabled(!busy);
    if(m_toolsLocked!=busy){m_toolsLocked=busy;toolsPage->setRuntimeRunning(busy);toolsPage->setEnabled(!busy);}
    if(m_closing&&!busy)QTimer::singleShot(0,this,[this](){close();});
}

bool MainWindow::primaryLaunchAllowed()
{
    if(m_closing || m_primaryRuntime->isRunning()) return false;
    const auto cfg=configPage->currentData();
    const QString name=profileManager->activeProfile();
    if(m_secondaryRuntime->isRunning() && (cfg.port==m_secondaryPort || name==m_secondaryLaunchProfile)) {
        QMessageBox::warning(this,"Instances","Instance 1 dan 2 harus menggunakan profil dan port ADB berbeda."); return false;
    }
    m_primaryLaunchProfile=name; m_primaryPort=cfg.port; return true;
}

bool MainWindow::secondaryLaunchAllowed(bool notify)
{
    if(m_closing || m_secondaryRuntime->isRunning())return false;
    const QString name=m_secondaryProfile->currentText();
    const QString primary=m_primaryRuntime->isRunning()?m_primaryLaunchProfile:profileManager->activeProfile();
    const int port=m_primaryRuntime->isRunning()?m_primaryPort:configPage->currentData().port;
    const bool valid=profileManager->profileNames().contains(name) && !name.isEmpty() && name!=primary && profileManager->loadConfig(name).port!=port;
    if(!valid && notify)QMessageBox::warning(this,"Instances","Pilih profil tersimpan lain dengan port ADB berbeda dari Instance 1. Atur port melalui Settings profil tersebut sebelum START.");
    return valid;
}

void MainWindow::startSecondary()
{
    if(!secondaryLaunchAllowed())return;
    m_secondaryLaunchProfile=m_secondaryProfile->currentText();
    const auto config=profileManager->loadConfig(m_secondaryLaunchProfile);
    m_secondaryPort=config.port;
    m_secondaryAttacks=m_secondaryWalls=m_secondaryRecoveries=0; m_secondaryLog->clear();
    m_secondaryRuntime->setLaunchProfileData(config,profileManager->loadDashboard(m_secondaryLaunchProfile),profileManager->loadLineup(m_secondaryLaunchProfile),m_secondaryLaunchProfile);
    m_secondaryRuntime->startNavigation(); refreshInstanceControls();
}

void MainWindow::startAllInstances()
{
    if(m_primaryRuntime->isRunning()||m_secondaryRuntime->isRunning()||m_dualStartTimer->isActive()||!secondaryLaunchAllowed())return;
    emit dashboardPage->startRuntimeRequested();
    if(m_primaryRuntime->isRunning())m_dualStartTimer->start(1500);
    refreshInstanceControls();
}

void MainWindow::stopAllInstances()
{
    if(m_dualStartTimer)m_dualStartTimer->stop();
    if(m_primaryRuntime)m_primaryRuntime->stop();
    if(m_secondaryRuntime)m_secondaryRuntime->stop();
    if(!m_closing)refreshInstanceControls();
}

void MainWindow::refreshSystemPerformance()
{
    if(!m_systemPerformance) return;
#ifdef Q_OS_WIN
    FILETIME idle{},kernel{},user{};
    MEMORYSTATUSEX memory{}; memory.dwLength=sizeof(memory);
    QString cpu="--", ram="--";
    if(GetSystemTimes(&idle,&kernel,&user)){
        auto ticks=[](const FILETIME &v)->quint64{return (quint64(v.dwHighDateTime)<<32)|quint64(v.dwLowDateTime);};
        const quint64 nowIdle=ticks(idle),nowTotal=ticks(kernel)+ticks(user);
        if(m_lastSystemTotal && nowTotal>m_lastSystemTotal && nowIdle>=m_lastSystemIdle){
            const double total=double(nowTotal-m_lastSystemTotal), inactive=double(nowIdle-m_lastSystemIdle);
            cpu=QString::number(qBound(0.0,100.0*(total-inactive)/total,100.0),'f',0)+"%";
        }
        m_lastSystemIdle=nowIdle;m_lastSystemTotal=nowTotal;
    }
    if(GlobalMemoryStatusEx(&memory)) ram=QString::number(static_cast<int>(memory.dwMemoryLoad))+"%";
    m_systemPerformance->setText(QString("PC   CPU %1    ·    RAM %2").arg(cpu,ram));
#else
    m_systemPerformance->setText(UiLanguage::translate("Monitor CPU dan RAM tersedia di Windows."));
#endif
}
