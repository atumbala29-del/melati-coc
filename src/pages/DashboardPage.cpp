#include "DashboardPage.h"
#include "../widgets/Studio.h"
#include "../widgets/ToggleSwitch.h"
#include "../core/AssetLibrary.h"
#include "../core/CustomFlowStore.h"
#include "../core/BattlePopupStore.h"
#include "../UiLanguage.h"

#include <QButtonGroup>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QMessageBox>
#include <QTimeZone>
#include <QTimer>
#include <QVBoxLayout>
#include <limits>

namespace
{
QFrame *makeCard(const char *name = "Card")
{
    auto *card = new QFrame;
    card->setObjectName(name);
    return card;
}

QLabel *makeCaption(const QString &text)
{
    auto *label = new QLabel(text);
    label->setObjectName("SectionCaption");
    return label;
}

QPushButton *makeModeButton(const QString &text, bool checked = false)
{
    auto *button = new QPushButton(text);
    button->setObjectName("PillButton");
    button->setCheckable(true);
    button->setChecked(checked);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QString formatLicenseRemaining(qint64 totalSeconds)
{
    if (totalSeconds < 0)
        return UiLanguage::translate(QStringLiteral("LIFETIME"));

    const qint64 days = totalSeconds / 86400;
    const qint64 hours = (totalSeconds % 86400) / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    if (days > 0)
    {
        return QStringLiteral("%1d %2:%3:%4")
            .arg(days)
            .arg(hours, 2, 10, QLatin1Char('0'))
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }

    return QStringLiteral("%1:%2:%3")
        .arg(hours, 2, 10, QLatin1Char('0'))
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString formatLicenseLocalTime(const QString &utcValue)
{
    const QString text = utcValue.trimmed();
    if (text.isEmpty())
        return QStringLiteral("-");

    QDateTime parsed = QDateTime::fromString(text, Qt::ISODate);
    if (!parsed.isValid())
    {
        parsed = QDateTime::fromString(text, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        if (parsed.isValid())
            parsed.setTimeSpec(Qt::UTC);
    }

    if (!parsed.isValid())
        return text;

    const QTimeZone jakarta(7 * 60 * 60);
    return parsed.toUTC()
        .toTimeZone(jakarta)
        .toString(QStringLiteral("dd MMM yyyy HH:mm:ss 'WIB'"));
}
}

DashboardPage::DashboardPage(ProfileManager *profileManager, AssetLibrary *assetLibrary, QWidget *parent)
    : QWidget(parent), m_profileManager(profileManager), m_assetLibrary(assetLibrary)
{
    setObjectName("DashboardV2");
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    auto *scrollArea = new QScrollArea;
    scrollArea->setObjectName("DashboardScroll");
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *content = new QWidget;
    content->setObjectName("DashboardV2Content");
    auto *pageLayout = new QVBoxLayout(content);
    pageLayout->setContentsMargins(6, 4, 6, 5);
    pageLayout->setSpacing(3);

    // Status, runtime details and key numbers always remain at the top.
    auto *hero = makeCard("DashboardHero");
    auto *heroLayout = Studio::cardLayout(hero, 5);
    heroLayout->setSpacing(2);
    auto *heroTop = new QHBoxLayout;
    auto *heroNames = new QVBoxLayout;
    heroNames->setSpacing(0);
    heroNames->addWidget(Studio::label(QStringLiteral("Dashboard 2.0"), "DashboardHeading"));
    heroTop->addLayout(heroNames, 1);
    m_runtimeStateBadge = Studio::label(QStringLiteral("SIAP"), "RuntimeStateBadge");
    m_runtimeStateBadge->setProperty("running", false);
    m_runtimeStateBadge->setAlignment(Qt::AlignCenter);
    heroTop->addWidget(m_runtimeStateBadge, 0, Qt::AlignTop);
    heroLayout->addLayout(heroTop);

    auto *contextCard = makeCard("DashboardContext");
    auto *contextRow = new QHBoxLayout(contextCard);
    contextRow->setContentsMargins(5, 1, 5, 1);
    contextRow->setSpacing(3);
    m_profileBadge = Studio::label(QString(), "DashboardContextValue");
    m_targetLabel = Studio::label(QString(), "DashboardContextValue");
    m_resolutionLabel = Studio::label(QString(), "DashboardContextValue");
    for (QLabel *value : {m_profileBadge, m_targetLabel, m_resolutionLabel}) {
        value->setProperty("uiLiteral", true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        value->setMinimumWidth(0);
    }
    contextRow->addWidget(Studio::label(QStringLiteral("PROFIL"), "DashboardContextKey"));
    contextRow->addWidget(m_profileBadge, 0);
    contextRow->addSpacing(5);
    contextRow->addWidget(Studio::label(QStringLiteral("ADB"), "DashboardContextKey"));
    contextRow->addWidget(m_targetLabel, 1);
    contextRow->addSpacing(5);
    contextRow->addWidget(m_resolutionLabel);
    heroLayout->addWidget(contextCard);

    auto *statGrid = new QGridLayout;
    statGrid->setContentsMargins(0, 0, 0, 0);
    statGrid->setHorizontalSpacing(3);
    for (int i = 0; i < 4; ++i) statGrid->setColumnStretch(i, 1);
    const auto addStatistic = [statGrid](int column, const QString &name, const QString &initial,
                                          const char *valueObjectName, QLabel *&value) {
        auto *tile = makeCard("DashboardStatTile");
        auto *tileLayout = new QVBoxLayout(tile);
        tileLayout->setContentsMargins(5, 2, 5, 2);
        tileLayout->setSpacing(0);
        tileLayout->addWidget(Studio::label(name, "DashboardStatCaption"));
        value = Studio::label(initial, valueObjectName);
        value->setProperty("uiLiteral", true);
        value->setMinimumWidth(0);
        tileLayout->addWidget(value);
        statGrid->addWidget(tile, 0, column);
    };
    addStatistic(0, QStringLiteral("DURASI"), QStringLiteral("00:00:00"),
                 "SessionDuration", m_sessionDuration);
    addStatistic(1, QStringLiteral("ATTACK"), QStringLiteral("0"),
                 "SessionAttackCount", m_sessionAttackCount);
    addStatistic(2, QStringLiteral("WALL TOTAL"), QStringLiteral("0"),
                 "SessionWallCount", m_sessionWallCount);
    addStatistic(3, QStringLiteral("RECOVERY"), QStringLiteral("0"),
                 "SessionRecoveryCount", m_sessionRecoveryCount);
    heroLayout->addLayout(statGrid);
    m_sessionTitle = Studio::label(QStringLiteral("SESI"), "DashboardSessionFootnote");
    m_sessionTitle->setProperty("uiLiteral", true);
    // Preserve runtime session-label state without allocating a separate dashboard row.
    m_sessionTitle->setParent(hero);
    m_sessionTitle->hide();
    m_sessionAttackCount->setToolTip(QStringLiteral("Jumlah siklus battle yang mulai dijalankan."));
    m_sessionRecoveryCount->setToolTip(QStringLiteral("Aksi pemulihan popup, foreground, dan restart CoC."));
    m_sessionWallCount->setToolTip(QStringLiteral("Total upgrade Wall untuk profil aktif, berdasarkan klik pembayaran yang dikirim; bukan verifikasi server."));

    auto *actions = new QHBoxLayout;
    actions->setSpacing(3);
    m_btnRuntimeStart = Studio::action(QStringLiteral("MULAI BOT"), Studio::Play, "DashStartButton");
    m_btnRuntimeStop = Studio::action(QStringLiteral("HENTIKAN"), Studio::Stop, "DashStopButton");
    m_btnRuntimeAttack = Studio::action(QStringLiteral("SERANG SEKARANG"), Studio::Target, "DashAttackButton");
    m_btnRuntimeAttack->setToolTip(QStringLiteral("Jalankan satu serangan lalu berhenti."));
    m_btnRuntimeStart->setIcon(Studio::icon(Studio::Play, QColor("#0D1925")));
    m_btnRuntimeStop->setIcon(Studio::icon(Studio::Stop, QColor("#F17E88")));
    for (QPushButton *button : {m_btnRuntimeStart, m_btnRuntimeStop, m_btnRuntimeAttack}) {
        button->setMinimumHeight(22);
        actions->addWidget(button, 1);
    }
    heroLayout->addLayout(actions);
    m_runtimeContextLabel = Studio::label(QString(), "DashboardSubtext");
    m_runtimeContextLabel->setParent(hero);
    m_runtimeContextLabel->hide();
    pageLayout->addWidget(hero);

    m_sessionTimer = new QTimer(this);
    m_sessionTimer->setTimerType(Qt::PreciseTimer);
    m_sessionTimer->setInterval(1000);
    connect(m_sessionTimer, &QTimer::timeout, this, &DashboardPage::refreshSessionSummary);
    m_wallSaveRetryTimer = new QTimer(this);
    m_wallSaveRetryTimer->setInterval(5000);
    connect(m_wallSaveRetryTimer, &QTimer::timeout, this, &DashboardPage::flushPendingWallTotals);

    const auto sectionHeader = [](QVBoxLayout *layout, const QString &number,
                                   const QString &title, const QString &subtitle) {
        auto *line = new QHBoxLayout;
        auto *tag = Studio::label(number, "DashboardSectionNumber");
        tag->setAlignment(Qt::AlignCenter);
        tag->setFixedSize(20, 17);
        line->addWidget(tag, 0, Qt::AlignVCenter);
        auto *heading = Studio::label(title, "DashboardSectionTitle");
        heading->setToolTip(subtitle);
        line->addWidget(heading, 1);
        layout->addLayout(line);
    };
    const auto modeButton = [](const QString &name) {
        auto *button = new QPushButton(name);
        button->setObjectName("DashModeButton");
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(22);
        button->setMinimumWidth(0);
        return button;
    };
    const auto option = [](const QString &name, const QString &hint, ToggleSwitch *&toggle) {
        auto *row = makeCard("DashOptionRow");
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(5, 2, 5, 2);
        layout->setSpacing(4);
        auto *text = Studio::label(name, "DashboardOptionLabel", true);
        text->setToolTip(hint);
        toggle = new ToggleSwitch;
        toggle->setAccessibleName(name);
        toggle->setToolTip(hint);
        layout->addWidget(text, 1);
        layout->addWidget(toggle);
        return row;
    };

    auto *modeCard = makeCard("DashboardSectionCard");
    auto *modeLayout = Studio::cardLayout(modeCard, 5);
    modeLayout->setSpacing(3);
    sectionHeader(modeLayout, QStringLiteral("01"), QStringLiteral("Mode Operasi"),
                  QStringLiteral("Pilih kegiatan utama yang dijalankan bot."));
    m_btnUpgradeFarm = modeButton(QStringLiteral("FARM + AUTO UPGRADE"));
    m_btnFarmOnly = modeButton(QStringLiteral("FARM ONLY"));
    m_btnRank = modeButton(QStringLiteral("RANK BATTLE"));
    m_btnUpgradeFarm->setObjectName("DashboardModeUpgradeFarm");
    m_btnFarmOnly->setObjectName("DashboardModeFarmOnly");
    m_btnRank->setObjectName("DashboardModeRank");
    auto *modeGroup = new QButtonGroup(this);
    auto *modeRow = new QHBoxLayout;
    modeRow->setSpacing(4);
    for (QPushButton *button : {m_btnUpgradeFarm, m_btnFarmOnly, m_btnRank}) {
        modeGroup->addButton(button);
        modeRow->addWidget(button, 1);
    }
    modeLayout->addLayout(modeRow);
    m_modeInfo = Studio::label(QString(), "DashboardInlineNote", true);
    modeLayout->addWidget(m_modeInfo);

    // Rank completion setting exists only when RANK is selected.
    m_rankSettingsCard = makeCard("DashboardRankContinuation");
    auto *rankLayout = new QVBoxLayout(m_rankSettingsCard);
    rankLayout->setContentsMargins(5, 3, 5, 3);
    rankLayout->setSpacing(3);
    rankLayout->addWidget(Studio::label(QStringLiteral("SETELAH RANK SELESAI"), "DashboardStatCaption"));
    m_btnAfterFarm = makeModeButton(QStringLiteral("LANJUT FARM ONLY"), true);
    m_btnAfterUpgrade = makeModeButton(QStringLiteral("LANJUT FARM + UPGRADE"));
    m_btnAfterFarm->setObjectName("DashboardAfterFarm");
    m_btnAfterUpgrade->setObjectName("DashboardAfterUpgrade");
    auto *rankGroup = new QButtonGroup(this);
    rankGroup->addButton(m_btnAfterFarm);
    rankGroup->addButton(m_btnAfterUpgrade);
    auto *afterRow = new QHBoxLayout;
    afterRow->setSpacing(4);
    afterRow->addWidget(m_btnAfterFarm, 1);
    afterRow->addWidget(m_btnAfterUpgrade, 1);
    rankLayout->addLayout(afterRow);
    modeLayout->addWidget(m_rankSettingsCard);
    pageLayout->addWidget(modeCard);

    // The upgrade target settings are irrelevant in FARM ONLY.
    m_upgradeCard = makeCard("DashboardUpgradeTargetsCard");
    auto *upgradeLayout = Studio::cardLayout(m_upgradeCard, 5);
    upgradeLayout->setSpacing(3);
    sectionHeader(upgradeLayout, QStringLiteral("02"), QStringLiteral("Target Auto Upgrade"),
                  QStringLiteral("Pilih jenis upgrade. Wall hanya memakai Upgrade More."));
    m_upgradeContextHint = Studio::label(QString(), "DashboardInlineNote", true);
    upgradeLayout->addWidget(m_upgradeContextHint);
    auto *upgradeGrid = new QGridLayout;
    upgradeGrid->setContentsMargins(0, 0, 0, 0);
    upgradeGrid->setHorizontalSpacing(4);
    upgradeGrid->setVerticalSpacing(3);
    upgradeGrid->setColumnStretch(0, 1);
    upgradeGrid->setColumnStretch(1, 1);
    upgradeGrid->addWidget(option(QStringLiteral("Wall · Upgrade More"),
        QStringLiteral("Add / Remove Wall, pembayaran Gold atau Elixir. Cek Builder dapat dimatikan di Tools > Automation > Workers."), m_wallEnabled), 0, 0);
    upgradeGrid->addWidget(option(QStringLiteral("Building"),
        QStringLiteral("Upgrade Building ketika target yang cocok tersedia."), m_buildingEnabled), 0, 1);
    upgradeGrid->addWidget(option(QStringLiteral("Hero"),
        QStringLiteral("Upgrade Hero berdasarkan target yang dikonfigurasi."), m_heroEnabled), 1, 0);
    upgradeGrid->addWidget(option(QStringLiteral("Troops"),
        QStringLiteral("Upgrade riset Troops menggunakan target dan worker riset."), m_troopsEnabled), 1, 1);
    m_wallEnabled->setObjectName("UpgradeWallToggle");
    m_buildingEnabled->setObjectName("UpgradeBuildingToggle");
    m_heroEnabled->setObjectName("UpgradeHeroToggle");
    m_troopsEnabled->setObjectName("UpgradeTroopsToggle");
    upgradeLayout->addLayout(upgradeGrid);
    pageLayout->addWidget(m_upgradeCard);
    for (ToggleSwitch *toggle : {m_wallEnabled, m_buildingEnabled, m_heroEnabled, m_troopsEnabled}) {
        connect(toggle, &QAbstractButton::toggled, this, &DashboardPage::saveToProfile);
        connect(toggle, &QAbstractButton::toggled, this, [this](bool) { updateRankState(); });
    }

    // Preserve existing features, but reduce clutter in the default view.
    auto *advancedCard = makeCard("DashboardSectionCard");
    auto *advancedLayout = Studio::cardLayout(advancedCard, 5);
    m_advancedButton = new QPushButton(QStringLiteral("PENGATURAN TAMBAHAN   ▾"));
    m_advancedButton->setObjectName("DashDisclosure");
    m_advancedButton->setCheckable(true);
    m_advancedButton->setChecked(false);
    m_advancedButton->setCursor(Qt::PointingHandCursor);
    advancedLayout->addWidget(m_advancedButton);
    m_advancedPanel = new QWidget;
    m_advancedPanel->setObjectName("DashboardAdvancedPanel");
    auto *advancedInner = new QVBoxLayout(m_advancedPanel);
    advancedInner->setContentsMargins(0, 2, 0, 0);
    advancedInner->setSpacing(3);
    auto *spellRow = new QHBoxLayout;
    spellRow->setSpacing(3);
    spellRow->addWidget(Studio::label(QStringLiteral("Spell Drop"), "DashboardOptionLabel"));
    m_btnSpellBaseCenter = makeModeButton(QStringLiteral("TENGAH BASE"), true);
    m_btnSpellCustomPoints = makeModeButton(QStringLiteral("TITIK KUSTOM"));
    auto *spellGroup = new QButtonGroup(this);
    spellGroup->addButton(m_btnSpellBaseCenter);
    spellGroup->addButton(m_btnSpellCustomPoints);
    spellRow->addWidget(m_btnSpellBaseCenter, 1);
    spellRow->addWidget(m_btnSpellCustomPoints, 1);
    advancedInner->addLayout(spellRow);
    m_spellResolutionHint = Studio::label(QString(), "DashboardSectionSubtitle");
    m_spellResolutionHint->hide();
    advancedInner->addWidget(m_spellResolutionHint);
    auto *advancedGrid = new QGridLayout;
    advancedGrid->setContentsMargins(0, 0, 0, 0);
    advancedGrid->setHorizontalSpacing(5);
    advancedGrid->setVerticalSpacing(4);
    advancedGrid->setColumnStretch(0, 1);
    advancedGrid->setColumnStretch(1, 1);
    advancedGrid->addWidget(option(QStringLiteral("Event setelah Home"),
        QStringLiteral("Jalankan event yang diatur di Tools setelah kembali ke Home."), m_eventToggle), 0, 0);
    advancedGrid->addWidget(option(QStringLiteral("Popup Pertempuran"),
        QStringLiteral("Aktifkan pemantauan popup saat battle."), m_battlePopupToggle), 0, 1);
    advancedGrid->addWidget(option(QStringLiteral("Ingat Posisi Window"),
        QStringLiteral("Pertahankan ukuran dan posisi jendela saat dibuka lagi."), m_rememberWindowToggle), 1, 0);
    advancedInner->addLayout(advancedGrid);
    advancedLayout->addWidget(m_advancedPanel);
    m_advancedPanel->hide();
    connect(m_advancedButton, &QPushButton::toggled, this, [this](bool opened) {
        m_advancedPanel->setVisible(opened);
        m_advancedButton->setText(UiLanguage::translate(opened
            ? QStringLiteral("PENGATURAN TAMBAHAN   ▴")
            : QStringLiteral("PENGATURAN TAMBAHAN   ▾")));
    });
    pageLayout->addWidget(advancedCard);

    m_customFlowCard = makeCard("DashboardSectionCard");
    auto *customLayout = Studio::cardLayout(m_customFlowCard, 5);
    customLayout->addWidget(Studio::label(QStringLiteral("Flow Kustom"), "DashboardSectionTitle"));
    m_customFlowGrid = new QGridLayout;
    m_customFlowGrid->setSpacing(4);
    for (int col = 0; col < 3; ++col) m_customFlowGrid->setColumnStretch(col, 1);
    customLayout->addLayout(m_customFlowGrid);
    pageLayout->addWidget(m_customFlowCard);

#ifdef MELATI_DEVELOPER_OFFLINE
    auto *developerCard = makeCard("DashboardFooterStrip");
    auto *developerLayout = new QHBoxLayout(developerCard);
    developerLayout->setContentsMargins(5, 2, 5, 2);
    developerLayout->setSpacing(4);
    developerLayout->addWidget(Studio::label(QStringLiteral("DEVELOPER OFFLINE"), "DashboardFooterTitle"));
    developerLayout->addStretch();
    developerLayout->addWidget(Studio::label(QStringLiteral("LOCAL · NO LICENSE SERVER"),
                                              "DashboardFooterValue"));
    pageLayout->addWidget(developerCard);
#else
    auto *licenseCard = makeCard("LicenseStrip");
    auto *licenseOuter = Studio::cardLayout(licenseCard, 6);
    auto *summary = new QHBoxLayout;
    summary->setSpacing(8);
    summary->addWidget(Studio::label(QStringLiteral("Lisensi"), "CardTitle"));
    m_licenseStatusLabel = Studio::label(QStringLiteral("UNLICENSED"), "LicenseStatusBadge");
    m_licenseStatusLabel->setProperty("active", false);
    summary->addWidget(m_licenseStatusLabel);
    summary->addStretch();
    summary->addWidget(Studio::label(QStringLiteral("SISA DURASI"), "TinyCaption"));
    m_licenseRemainingLabel = Studio::label(QStringLiteral("--:--:--"), "LicenseMetricValueStrong");
    summary->addWidget(m_licenseRemainingLabel);
    auto *detail = Studio::action(QStringLiteral("Detail"), Studio::Down);
    detail->setCheckable(true);
    summary->addWidget(detail);
    licenseOuter->addLayout(summary);
    auto *expiry = new QHBoxLayout;
    expiry->setSpacing(8);
    expiry->addWidget(Studio::label(QStringLiteral("BERAKHIR"), "TinyCaption"));
    m_licenseExpiryLabel = Studio::label(QStringLiteral("-"), "LicenseMetricValue", true);
    expiry->addWidget(m_licenseExpiryLabel, 1);
    licenseOuter->addLayout(expiry);
    auto *licenseDetails = new QWidget;
    auto *grid = new QGridLayout(licenseDetails);
    grid->setContentsMargins(0, 4, 0, 0);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);
    grid->addWidget(Studio::label(QStringLiteral("ID Perangkat"), "TinyCaption"), 0, 0);
    grid->addWidget(Studio::label(QStringLiteral("Verifikasi"), "TinyCaption"), 0, 1);
    m_licenseDeviceLabel = Studio::label(QStringLiteral("-"), "LicenseMetricValue", true);
    m_licenseVerifiedLabel = Studio::label(QStringLiteral("-"), "LicenseMetricValue", true);
    for (QLabel *label : {m_licenseDeviceLabel, m_licenseVerifiedLabel})
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    grid->addWidget(m_licenseDeviceLabel, 1, 0);
    grid->addWidget(m_licenseVerifiedLabel, 1, 1);
    licenseDetails->hide();
    licenseOuter->addWidget(licenseDetails);
    connect(detail, &QPushButton::toggled, licenseDetails, &QWidget::setVisible);
    pageLayout->addWidget(licenseCard);
#endif

    pageLayout->addStretch();
    scrollArea->setWidget(content);
    rootLayout->addWidget(scrollArea);

    for (QPushButton *button : {m_btnUpgradeFarm, m_btnFarmOnly, m_btnRank})
        connect(button, &QPushButton::clicked, this, [this]() {
            updateRankState();
            saveToProfile();
        });
    for (QPushButton *button : {m_btnAfterFarm, m_btnAfterUpgrade})
        connect(button, &QPushButton::clicked, this, [this]() {
            updateRankState();
            saveToProfile();
        });
    connect(m_eventToggle, &QAbstractButton::toggled, this, &DashboardPage::saveToProfile);
    connect(m_battlePopupToggle, &QAbstractButton::toggled, this, &DashboardPage::saveBattlePopupWatcher);
    connect(m_rememberWindowToggle, &QAbstractButton::toggled, this, [this](bool enabled) {
        emit rememberWindowPositionChanged(enabled);
    });
    connect(m_btnSpellBaseCenter, &QPushButton::clicked, this, &DashboardPage::saveSpellDropMode);
    connect(m_btnSpellCustomPoints, &QPushButton::clicked, this, &DashboardPage::saveSpellDropMode);
    connect(m_btnRuntimeStart, &QPushButton::clicked, this, &DashboardPage::startRuntimeRequested);
    connect(m_btnRuntimeAttack, &QPushButton::clicked, this, &DashboardPage::attackNowRequested);
    connect(m_btnRuntimeStop, &QPushButton::clicked, this, &DashboardPage::stopRuntimeRequested);

    setRuntimeRunning(false);
    reloadFromProfile();
    refreshCustomFlows();
}

void DashboardPage::setRememberWindowPositionEnabled(bool enabled)
{
    if (!m_rememberWindowToggle) return;
    m_rememberWindowToggle->blockSignals(true);
    m_rememberWindowToggle->setChecked(enabled);
    m_rememberWindowToggle->blockSignals(false);
}

bool DashboardPage::rememberWindowPositionEnabled() const
{
    return m_rememberWindowToggle && m_rememberWindowToggle->isChecked();
}

void DashboardPage::setRuntimeRunning(
    bool running
)
{
    if (running && !m_runtimeRunning) {
        m_sessionElapsedMs = 0;
        m_sessionAttacks = 0;
        m_sessionRecoveries = 0;
        m_sessionWalls = 0;
        m_sessionProfile = m_profileManager ? m_profileManager->activeProfile() : QString();
        m_sessionClock.start();
        m_sessionTimer->start();
    } else if (!running && m_runtimeRunning) {
        m_sessionElapsedMs = m_sessionClock.isValid() ? m_sessionClock.elapsed() : 0;
        m_sessionTimer->stop();
        // Last-minute metric events can arrive after runningChanged(false).
        // Retry any still-pending durable writes without discarding them.
        flushPendingWallTotals();
    }
    m_runtimeRunning = running;
    for (ToggleSwitch *toggle : {m_wallEnabled, m_buildingEnabled, m_heroEnabled, m_troopsEnabled, m_eventToggle})
        if (toggle) toggle->setEnabled(!running);
    for (QPushButton *button : {m_btnUpgradeFarm, m_btnFarmOnly, m_btnRank,
                                m_btnAfterFarm, m_btnAfterUpgrade,
                                m_btnSpellBaseCenter, m_btnSpellCustomPoints})
        if (button) button->setEnabled(!running);
    updateRankState();
    refreshSessionSummary();
    if (m_runtimeStateBadge)
    {
        m_runtimeStateBadge->setText(UiLanguage::translate(
            running ? QStringLiteral("BERJALAN") : QStringLiteral("SIAP")
        ));
        m_runtimeStateBadge->setProperty("running", running);
        m_runtimeStateBadge->style()->unpolish(m_runtimeStateBadge);
        m_runtimeStateBadge->style()->polish(m_runtimeStateBadge);
    }
    if (m_btnRuntimeStart)
    {
        m_btnRuntimeStart
            ->setEnabled(
                !running
            );
    }

    if (m_btnRuntimeStop)
    {
        m_btnRuntimeStop
            ->setEnabled(
                running
            );
    }

    if (m_btnRuntimeAttack)
    {
        m_btnRuntimeAttack
            ->setEnabled(
                !running
            );
    }

    if (m_customFlowCard)
    {
        const auto buttons = m_customFlowCard->findChildren<QPushButton *>();
        for (QPushButton *button : buttons)
            button->setEnabled(!running);
    }
}

void DashboardPage::setLicenseState(
    bool active,
    bool lifetime,
    qint64 remainingSeconds,
    const QString &expiresAt,
    const QString &status,
    const QString &deviceId,
    const QString &lastVerifiedAt
)
{
    if (!m_licenseStatusLabel || !m_licenseRemainingLabel || !m_licenseExpiryLabel
        || !m_licenseDeviceLabel || !m_licenseVerifiedLabel)
        return;

    const QString normalizedStatus = status.trimmed().isEmpty()
        ? (active ? QStringLiteral("ACTIVE") : QStringLiteral("UNLICENSED"))
        : status.trimmed().toUpper();
    m_licenseStatusLabel->setText(UiLanguage::translate(normalizedStatus));
    m_licenseStatusLabel->setProperty("active", active);
    m_licenseStatusLabel->style()->unpolish(m_licenseStatusLabel);
    m_licenseStatusLabel->style()->polish(m_licenseStatusLabel);

    if (lifetime)
    {
        m_licenseRemainingLabel->setText(UiLanguage::translate(QStringLiteral("LIFETIME")));
        m_licenseExpiryLabel->setText(UiLanguage::translate(QStringLiteral("LIFETIME")));
        m_licenseDeviceLabel->setText(deviceId.isEmpty() ? QStringLiteral("-") : deviceId);
        m_licenseVerifiedLabel->setText(formatLicenseLocalTime(lastVerifiedAt));
        return;
    }

    m_licenseRemainingLabel->setText(formatLicenseRemaining(qMax<qint64>(0, remainingSeconds)));
    m_licenseExpiryLabel->setText(formatLicenseLocalTime(expiresAt));
    m_licenseDeviceLabel->setText(deviceId.isEmpty() ? QStringLiteral("-") : deviceId);
    m_licenseVerifiedLabel->setText(formatLicenseLocalTime(lastVerifiedAt));
}

DashboardData DashboardPage::currentData() const
{
    DashboardData dashboard;

    if (m_btnRank->isChecked())
        dashboard.mode = "RANK";
    else if (m_btnFarmOnly->isChecked())
        dashboard.mode = "FARM ONLY";
    else
        dashboard.mode = "UPGRADE + FARM";

    dashboard.rankCompletedNextMode =
        m_btnAfterUpgrade->isChecked() ? "UPGRADE + FARM" : "FARM ONLY";

    dashboard.spellDropMode =
        m_btnSpellCustomPoints->isChecked()
            ? "CUSTOM_POINTS"
            : "BASE_CENTER";

    dashboard.eventAfterReturnHome = m_eventToggle->isChecked();
    dashboard.upgradeWall = m_wallEnabled->isChecked();
    dashboard.upgradeBuilding = m_buildingEnabled->isChecked();
    dashboard.upgradeHero = m_heroEnabled->isChecked();
    dashboard.upgradeTroops = m_troopsEnabled->isChecked();

    return dashboard;
}

void DashboardPage::setData(const DashboardData &dashboard)
{
    m_loading = true;

    if (dashboard.mode == "RANK")
        m_btnRank->setChecked(true);
    else if (dashboard.mode == "FARM ONLY")
        m_btnFarmOnly->setChecked(true);
    else
        m_btnUpgradeFarm->setChecked(true);

    if (dashboard.rankCompletedNextMode == "UPGRADE + FARM")
        m_btnAfterUpgrade->setChecked(true);
    else
        m_btnAfterFarm->setChecked(true);

    if (dashboard.spellDropMode == "CUSTOM_POINTS")
        m_btnSpellCustomPoints->setChecked(true);
    else
        m_btnSpellBaseCenter->setChecked(true);

    m_eventToggle->setChecked(dashboard.eventAfterReturnHome);
    m_wallEnabled->setChecked(dashboard.upgradeWall);
    m_buildingEnabled->setChecked(dashboard.upgradeBuilding);
    m_heroEnabled->setChecked(dashboard.upgradeHero);
    m_troopsEnabled->setChecked(dashboard.upgradeTroops);

    updateRankState();
    m_loading = false;
    refreshSessionSummary();
}

void DashboardPage::reloadFromProfile()
{
    if (!m_profileManager)
        return;

    setData(
        m_profileManager
            ->loadDashboard()
    );

    setProfileContext(m_profileManager->activeProfile(), m_profileManager->loadConfig());
    if (m_runtimeContextLabel)
        m_runtimeContextLabel->setText(UiLanguage::translate(QStringLiteral("Atur mode dan jalankan bot.")));

    refreshSpellDropMode();
    refreshBattlePopupWatcher();
}

void DashboardPage::setProfileContext(const QString &name, const ConfigData &config)
{
    if (m_profileBadge) m_profileBadge->setText(name);
    if (m_targetLabel) m_targetLabel->setText(QStringLiteral("127.0.0.1:%1").arg(config.port));
    if (m_resolutionLabel) m_resolutionLabel->setText(config.resolution);
    loadWallTotal();
}

void DashboardPage::refreshBattlePopupWatcher()
{
    if (!m_assetLibrary || !m_battlePopupToggle)
        return;

    const QJsonObject root = BattlePopupStore::load(
        m_assetLibrary->globalPath("battle_popup_watchers.json")
    );

    m_battlePopupToggle->blockSignals(true);
    m_battlePopupToggle->setChecked(BattlePopupStore::enabled(root));
    m_battlePopupToggle->blockSignals(false);
}

void DashboardPage::saveBattlePopupWatcher()
{
    if (m_loading || !m_assetLibrary || !m_battlePopupToggle)
        return;

    const QString path = m_assetLibrary->globalPath("battle_popup_watchers.json");
    QJsonObject root = BattlePopupStore::load(path);
    const bool previous = BattlePopupStore::enabled(root);
    const bool enabled = m_battlePopupToggle->isChecked();

    if (previous == enabled)
        return;

    root["enabled"] = enabled;
    QString error;
    if (!BattlePopupStore::save(path, root, &error))
    {
        m_battlePopupToggle->blockSignals(true);
        m_battlePopupToggle->setChecked(previous);
        m_battlePopupToggle->blockSignals(false);
        QMessageBox::critical(
            this,
            "Battle Popup Watcher",
            error.isEmpty() ? "Gagal menyimpan status Battle Popup Watcher." : error
        );
    }
}

void DashboardPage::refreshCustomFlows()
{
    if (!m_customFlowGrid || !m_customFlowCard || !m_assetLibrary)
        return;

    while (QLayoutItem *item = m_customFlowGrid->takeAt(0)) {
        if (QWidget *widget = item->widget()) widget->deleteLater();
        delete item;
    }

    const QJsonObject root = CustomFlowStore::load(m_assetLibrary->globalPath("custom_flows.json"));
    const QJsonArray flows = root.value("flows").toArray();
    int visibleCount = 0;

    for (const QJsonValue &value : flows) {
        const QJsonObject flow = value.toObject();
        if (!flow.value("enabled").toBool(true) || !flow.value("show_dashboard").toBool(false))
            continue;
        const QString id = flow.value("id").toString().trimmed();
        const QString name = flow.value("name").toString(id).trimmed();
        if (id.isEmpty() || name.isEmpty()) continue;

        auto *run = new QPushButton(name.toUpper());
        run->setObjectName("GhostButton");
        run->setCursor(Qt::PointingHandCursor);
        run->setToolTip(UiLanguage::translate(QStringLiteral("Jalankan flow ini saja.")));
        run->setEnabled(!m_runtimeRunning);
        connect(run, &QPushButton::clicked, this, [this, id]() { emit customFlowRequested(id); });
        const int index = visibleCount;
        m_customFlowGrid->addWidget(run, index / 3, index % 3);
        ++visibleCount;
    }

    m_customFlowCard->setVisible(visibleCount > 0);
}

void DashboardPage::updateRankState()
{
    if (!m_btnRank || !m_btnUpgradeFarm || !m_btnAfterUpgrade)
        return;
    const bool rankMode = m_btnRank->isChecked();
    const bool upgradeMode = m_btnUpgradeFarm->isChecked();
    const bool showUpgradeTargets = upgradeMode || (rankMode && m_btnAfterUpgrade->isChecked());

    if (m_rankSettingsCard) m_rankSettingsCard->setVisible(rankMode);
    if (m_upgradeCard) m_upgradeCard->setVisible(showUpgradeTargets);
    if (m_btnAfterFarm) m_btnAfterFarm->setEnabled(rankMode && !m_runtimeRunning);
    if (m_btnAfterUpgrade) m_btnAfterUpgrade->setEnabled(rankMode && !m_runtimeRunning);

    if (m_modeInfo) {
        const QString note = rankMode
            ? QStringLiteral("Mainkan Rank terlebih dahulu; mode lanjutan aktif setelah Rank selesai.")
            : upgradeMode
                ? QStringLiteral("Farming berjalan bersamaan dengan upgrade otomatis yang diaktifkan di bawah.")
                : QStringLiteral("Hanya farming. Semua target upgrade disimpan tetapi tidak dijalankan.");
        m_modeInfo->setText(UiLanguage::translate(note));
    }
    if (m_upgradeContextHint) {
        int selected = 0;
        for (const ToggleSwitch *toggle : {m_wallEnabled, m_buildingEnabled, m_heroEnabled, m_troopsEnabled})
            if (toggle && toggle->isChecked()) ++selected;
        if (selected == 0) {
            m_upgradeContextHint->setText(UiLanguage::translate(
                QStringLiteral("Tidak ada target upgrade aktif. Bot akan tetap farming tanpa upgrade.")));
        } else {
            const QString format = rankMode
                ? QStringLiteral("%1 target aktif. Akan dijalankan setelah Rank beralih ke Farm + Auto Upgrade.")
                : QStringLiteral("%1 target aktif. Upgrade dijalankan saat resource mencukupi.");
            m_upgradeContextHint->setText(UiLanguage::translate(format).arg(selected));
        }
    }
}

void DashboardPage::refreshSpellDropMode()
{
    if (
        !m_profileManager
        ||
        !m_btnSpellBaseCenter
        ||
        !m_btnSpellCustomPoints
    )
    {
        return;
    }

    m_loadingSpellMode = true;

    const DashboardData dashboard =
        m_profileManager
            ->loadDashboard();

    if (
        dashboard.spellDropMode
        ==
        "CUSTOM_POINTS"
    )
    {
        m_btnSpellCustomPoints
            ->setChecked(true);
    }
    else
    {
        m_btnSpellBaseCenter
            ->setChecked(true);
    }

    if (m_spellResolutionHint)
    {
        m_spellResolutionHint
            ->setText(
                UiLanguage::translate(
                    QStringLiteral("Profile %1 · Atur titik di Tools.")
                )
                .arg(
                    m_profileManager
                        ->activeProfile()
                )
            );
    }

    m_loadingSpellMode = false;
}

void DashboardPage::saveSpellDropMode()
{
    if (
        m_loadingSpellMode
        ||
        !m_profileManager
    )
    {
        return;
    }

    saveToProfile();
    // Keep the selected option visible if autosave fails; the user can retry
    // with Save. Reloading here would silently discard that unsaved selection.
}

void DashboardPage::saveToProfile()
{
    if (m_loading || !m_profileManager)
        return;

    m_profileManager->saveDashboard(currentData());
}

void DashboardPage::refreshSessionSummary()
{
    if (!m_sessionDuration) return;
    m_sessionTitle->setText(UiLanguage::translate(!m_runtimeRunning && m_sessionClock.isValid()
        ? QStringLiteral("SESI TERAKHIR") : QStringLiteral("SESI")));
    m_sessionDuration->setToolTip(m_sessionClock.isValid()
        ? UiLanguage::translate(QStringLiteral("Profil sesi: %1")).arg(m_sessionProfile)
        : UiLanguage::translate(QStringLiteral("Belum ada sesi.")));
    const qint64 ms = m_runtimeRunning && m_sessionClock.isValid()
        ? m_sessionClock.elapsed() : m_sessionElapsedMs;
    const qint64 seconds = ms / 1000;
    m_sessionDuration->setText(QStringLiteral("%1:%2:%3")
        .arg(seconds / 3600, 2, 10, QLatin1Char('0'))
        .arg((seconds / 60) % 60, 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0')));
    m_sessionAttackCount->setText(QString::number(m_sessionAttacks));
    m_sessionRecoveryCount->setText(QString::number(m_sessionRecoveries));
    // Display one cumulative per-profile number, not session / profile.
    // Session count is still tracked separately for logging/diagnostics.
    m_sessionWallCount->setText(QString::number(m_totalWalls));
    m_sessionWallCount->setToolTip(QStringLiteral("Total profil: %1 Wall. Sesi saat ini: %2 Wall. Berdasarkan klik pembayaran, bukan verifikasi server.")
        .arg(QString::number(m_totalWalls),QString::number(m_sessionWalls)));
}

void DashboardPage::recordBattleStarted()
{
    if (!m_runtimeRunning) return;
    ++m_sessionAttacks;
    refreshSessionSummary();
}

void DashboardPage::recordRecoveryAction()
{
    if (!m_runtimeRunning) return;
    ++m_sessionRecoveries;
    refreshSessionSummary();
}

void DashboardPage::loadWallTotal()
{
    m_totalWalls=0;
    if (!m_assetLibrary || !m_profileManager) return;
    const QString profile=m_profileManager->activeProfile();
    QFile file(m_assetLibrary->globalPath("wall_upgrade_totals.json"));
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument json=QJsonDocument::fromJson(file.readAll());
        if (json.isObject())
            m_totalWalls=static_cast<quint64>(qMax(0.0,json.object().value(profile).toDouble()));
    }
    // Disk writes can fail temporarily (locked file / denied directory).
    // Never overwrite a live, not-yet-persisted counter with zero.
    m_totalWalls+=m_pendingWallDeltas.value(profile,0);
    refreshSessionSummary();
}

bool DashboardPage::saveWallTotal(const QString &profileName)
{
    m_lastWallSaveError.clear();
    if (!m_assetLibrary || profileName.isEmpty()) {
        m_lastWallSaveError="Path/profil tidak tersedia";
        return false;
    }
    const quint64 delta=m_pendingWallDeltas.value(profileName,0);
    if (delta==0) return true;
    const QString path=m_assetLibrary->globalPath("wall_upgrade_totals.json");
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        m_lastWallSaveError="Folder data/global tidak bisa dibuat";
        return false;
    }
    QLockFile lock(path+".lock");
    lock.setStaleLockTime(30000);
    if (!lock.tryLock(1000)) {
        m_lastWallSaveError="File counter masih dikunci proses lain";
        return false;
    }

    // Merge with other Melati processes under the lock. Refuse to replace
    // an unreadable/corrupted file, so other profile totals aren't erased.
    QJsonObject values;
    QFile source(path);
    if (source.exists()) {
        if (!source.open(QIODevice::ReadOnly)) {
            m_lastWallSaveError="Tidak bisa membaca file: "+source.errorString();
            return false;
        }
        QJsonParseError error;
        const QJsonDocument json=QJsonDocument::fromJson(source.readAll(),&error);
        if (error.error!=QJsonParseError::NoError || !json.isObject()) {
            m_lastWallSaveError="JSON counter rusak/tidak valid";
            return false;
        }
        values=json.object();
    }
    const quint64 current=static_cast<quint64>(qMax(0.0,values.value(profileName).toDouble()));
    if (delta > std::numeric_limits<quint64>::max()-current) {
        m_lastWallSaveError="Jumlah Wall melampaui batas penyimpanan";
        return false;
    }
    const quint64 updated=current+delta;
    values[profileName]=static_cast<double>(updated);
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        m_lastWallSaveError="Tidak bisa menulis file: "+output.errorString();
        return false;
    }
    const QByteArray data=QJsonDocument(values).toJson(QJsonDocument::Indented);
    if (output.write(data)!=data.size()) {
        m_lastWallSaveError="Gagal menulis seluruh JSON counter";
        return false;
    }
    if (!output.commit()) {
        m_lastWallSaveError="Gagal menyimpan JSON counter: "+output.errorString();
        return false;
    }

    m_pendingWallDeltas.remove(profileName);
    if (m_profileManager && profileName==m_profileManager->activeProfile()) {
        m_totalWalls=updated;
        refreshSessionSummary();
    }
    emit wallCounterMessage(QString("[WALL COUNTER] Tersimpan: +%1 Wall | Profil=%2 | Total=%3")
        .arg(delta).arg(profileName).arg(updated));
    return true;
}

void DashboardPage::flushPendingWallTotals()
{
    const QStringList profiles=m_pendingWallDeltas.keys();
    for (const QString &profile : profiles)
        saveWallTotal(profile);
    if (m_pendingWallDeltas.isEmpty() && m_wallSaveRetryTimer)
        m_wallSaveRetryTimer->stop();
}

void DashboardPage::recordWallsUpgraded(const QString &profileName, int count)
{
    if (count<=0) return;
    const QString profile=profileName.trimmed();
    if (profile.isEmpty()) {
        emit wallCounterMessage("[WALL COUNTER] Gagal mencatat: profil runtime kosong.");
        return;
    }
    const quint64 delta=static_cast<quint64>(count);
    m_pendingWallDeltas[profile]+=delta;
    if (m_profileManager && profile==m_profileManager->activeProfile()) {
        // Update immediately, even when runningChanged(false) arrived first
        // or the disk is temporarily unavailable.
        m_totalWalls+=delta;
        if (profile==m_sessionProfile) m_sessionWalls+=delta;
        refreshSessionSummary();
    }
    if (!saveWallTotal(profile)) {
        emit wallCounterMessage(QString("[WALL COUNTER] +%1 Wall diterima, tetapi file total belum tersimpan. "
            "Penyebab: %2. Path: %3. Akan dicoba ulang.")
            .arg(delta).arg(m_lastWallSaveError)
            .arg(m_assetLibrary ? m_assetLibrary->globalPath("wall_upgrade_totals.json") : QString("(none)")));
        if (m_wallSaveRetryTimer && !m_wallSaveRetryTimer->isActive())
            m_wallSaveRetryTimer->start();
    }
}
