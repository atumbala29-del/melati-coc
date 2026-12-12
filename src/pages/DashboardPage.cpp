#include "DashboardPage.h"
#include "../themes/Command.h"
#include "../widgets/Studio.h"
#include "../themes/TealGold.h"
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
    auto *button = new Command::Button(text);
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
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    auto *content = new QWidget;
    content->setObjectName("DashboardV2Content");
    auto *surface = new QVBoxLayout(content);
    m_standardView = new QWidget;
    auto *pageLayout = new QVBoxLayout(m_standardView);
    pageLayout->setContentsMargins(0,0,0,0);
    pageLayout->setSpacing(10);

    const auto heading = [](QVBoxLayout *layout,const QString &text,const QString &icon) {
        TealGold::section(layout,icon,text);
    };
    auto *header = TealGold::pageHeader(surface,"Dashboard","Kontrol, atur, dan jalankan bot.");
    header->addWidget(TealGold::badge("profile",{},&m_profileBadge),0,Qt::AlignTop);
    surface->addWidget(m_standardView);
    auto *overview = new TealGold::CardGrid(scrollArea->viewport());
    overview->setSpacing(9);
    auto *game=TealGold::card();
    game->setProperty("overview","game");
    auto *gameLayout=static_cast<QVBoxLayout *>(game->layout());
    auto *gameRow=new QHBoxLayout;
    auto *townhall=new QLabel;
    townhall->setPixmap(QPixmap(":/themes/teal_gold/dashboard/townhall.png").scaled(54,58,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    gameRow->addWidget(townhall);
    auto *gameText=new QVBoxLayout;
    gameText->addWidget(Studio::label("Clash of Clans","DashboardSectionTitle",true));
    gameText->addWidget(Studio::label("Automation Control Center","DashboardSubtext",true));
    gameRow->addLayout(gameText,1);
    gameLayout->addStretch();gameLayout->addLayout(gameRow);gameLayout->addStretch();
    game->setMinimumHeight(104);
    overview->addWidget(game,23);
    auto *edition=TealGold::card();
    edition->setProperty("overview","edition");
    auto *editionLayout=static_cast<QVBoxLayout *>(edition->layout());
#ifdef MELATI_DEVELOPER_OFFLINE
    heading(editionLayout,QStringLiteral("Edisi"),"license");
    editionLayout->addWidget(Studio::label("Developer Offline","DashboardSectionTitle",true));
    editionLayout->addWidget(Studio::label(QStringLiteral("Lokal · Tanpa server lisensi"),"DashboardSubtext",true));
#else
    heading(editionLayout,QStringLiteral("Lisensi"),"license");
    m_licenseStatusLabel = Studio::label(QStringLiteral("UNLICENSED"),"LicenseStatusBadge");
    m_licenseStatusLabel->setProperty("active",false);
    editionLayout->addWidget(m_licenseStatusLabel);
    m_licenseRemainingLabel=Studio::label(QStringLiteral("--:--:--"),"LicenseMetricValueStrong",true);
    editionLayout->addWidget(m_licenseRemainingLabel);
    auto *detail=Studio::action(QStringLiteral("Detail"),Studio::Down);
    detail->setCheckable(true);
    editionLayout->addWidget(detail);
#endif
    editionLayout->addStretch();
    overview->addWidget(edition,27);
    auto *contextCard=makeCard("DashboardContext");
    auto *contextLayout=Studio::cardLayout(contextCard,9);
    heading(contextLayout,QStringLiteral("Perangkat"),"device");
    m_targetLabel=Studio::label(QString(),"DashboardContextValue",true);
    m_resolutionLabel=Studio::label(QString(),"DashboardContextValue",true);
    for(QLabel *value : {m_targetLabel,m_resolutionLabel}){
        value->setProperty("uiLiteral",true);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
    }
    contextLayout->addWidget(Studio::label("ADB","DashboardContextKey"));
    contextLayout->addWidget(m_targetLabel);
    contextLayout->addWidget(Studio::label(QStringLiteral("Resolusi"),"DashboardContextKey"));
    contextLayout->addWidget(m_resolutionLabel);
    contextLayout->addStretch();
    overview->addWidget(contextCard,23);
    auto *session=TealGold::card();
    session->setProperty("overview","session");
    auto *sessionLayout=static_cast<QVBoxLayout *>(session->layout());
    heading(sessionLayout,QStringLiteral("Sesi"),"stats");
    auto *stats=new QGridLayout;
    stats->setHorizontalSpacing(4);stats->setVerticalSpacing(3);
    stats->setColumnStretch(1,1);
    const auto stat=[stats](int row,const QString &name,const QString &initial,const char *object,QLabel *&value,const QString &icon){
        auto *glyph=new QLabel;glyph->setPixmap(TealGold::icon(icon).pixmap(14,14));
        stats->addWidget(glyph,row,0);
        stats->addWidget(Studio::label(name,"DashboardStatCaption"),row,1);
        value=Studio::label(initial,object);value->setProperty("uiLiteral",true);
        value->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
        stats->addWidget(value,row,2);
    };
    stat(0,"DURASI","00:00:00","SessionDuration",m_sessionDuration,"timer");
    stat(1,"ATTACK","0","SessionAttackCount",m_sessionAttackCount,"attack");
    stat(2,"WALL TOTAL","0","SessionWallCount",m_sessionWallCount,"wall");
    stat(3,"RECOVERY","0","SessionRecoveryCount",m_sessionRecoveryCount,"recovery");
    sessionLayout->addLayout(stats);sessionLayout->addStretch();
    overview->addWidget(session,24);
    pageLayout->addLayout(overview);
    m_sessionTitle=Studio::label("SESI","DashboardSessionFootnote");
    m_sessionTitle->setProperty("uiLiteral",true);
    m_sessionTitle->setParent(session);m_sessionTitle->hide();
    m_sessionAttackCount->setToolTip(QStringLiteral("Jumlah siklus battle yang mulai dijalankan."));
    m_sessionRecoveryCount->setToolTip(QStringLiteral("Aksi pemulihan popup, foreground, dan restart CoC."));
    m_sessionWallCount->setToolTip(QStringLiteral("Total upgrade Wall untuk profil aktif, berdasarkan klik pembayaran yang dikirim; bukan verifikasi server."));
    auto *hero=makeCard("DashboardHero");
    m_controlCard = hero;
    auto *heroLayout=Studio::cardLayout(hero,11);
    auto *heroTop=new QHBoxLayout;
    auto *playGlyph=new QLabel;
    playGlyph->setPixmap(TealGold::icon("play").pixmap(18,18));
    heroTop->addWidget(playGlyph);
    heroTop->addWidget(Studio::label(QStringLiteral("Kontrol Bot"),"DashboardSectionTitle"),1);
    m_runtimeContextLabel=Studio::label(QString(),"DashboardSubtext",true);
    m_runtimeContextLabel->setProperty("uiLiteral",true);
    m_runtimeContextLabel->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    heroTop->addWidget(m_runtimeContextLabel,2);
    m_runtimeStateBadge=Studio::label("SIAP","RuntimeStateBadge");
    m_runtimeStateBadge->setProperty("running",false);
    m_runtimeStateBadge->setAlignment(Qt::AlignCenter);
    heroTop->addWidget(m_runtimeStateBadge);
    heroLayout->addLayout(heroTop);
    auto *actions=new QHBoxLayout;actions->setSpacing(9);
    m_btnRuntimeStart=TealGold::button<Command::Button>("MULAI BOT","gold","play");
    m_btnRuntimeStop=TealGold::button<Command::Button>("HENTIKAN","danger","stop");
    m_btnRuntimeAttack=TealGold::button<Command::Button>("SERANG SEKARANG","teal","attack");
    m_btnRuntimeStart->setObjectName("DashStartButton");
    m_btnRuntimeStop->setObjectName("DashStopButton");
    m_btnRuntimeAttack->setObjectName("DashAttackButton");
    m_btnRuntimeAttack->setToolTip(QStringLiteral("Jalankan satu serangan lalu berhenti."));
    for(auto *button : {m_btnRuntimeStart,m_btnRuntimeStop,m_btnRuntimeAttack}) {
        button->setMinimumWidth(0);actions->addWidget(button,1);
    }
    heroLayout->addLayout(actions);
    hero->setMinimumHeight(96);
    pageLayout->addWidget(hero);

    m_sessionTimer = new QTimer(this);
    m_sessionTimer->setTimerType(Qt::PreciseTimer);
    m_sessionTimer->setInterval(1000);
    connect(m_sessionTimer, &QTimer::timeout, this, &DashboardPage::refreshSessionSummary);
    m_wallSaveRetryTimer = new QTimer(this);
    m_wallSaveRetryTimer->setInterval(5000);
    connect(m_wallSaveRetryTimer, &QTimer::timeout, this, &DashboardPage::flushPendingWallTotals);

    const auto modeButton = [](const QString &name) {
        auto *button = new Command::Button(name);
        button->setObjectName("DashModeButton");
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(30);
        button->setMinimumWidth(0);
        return button;
    };
    const auto option = [](const QString &name, const QString &hint, ToggleSwitch *&toggle,const QString &icon) {
        auto *row = makeCard("DashOptionRow");
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(3,5,3,5);
        layout->setSpacing(4);
        auto *glyph=new QLabel;
        glyph->setPixmap(TealGold::icon(icon).pixmap(15,15));
        glyph->setFixedSize(15,15);
        layout->addWidget(glyph);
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
    m_modeCard = modeCard;
    auto *modeLayout = Studio::cardLayout(modeCard,11);
    modeLayout->setSpacing(9);
    heading(modeLayout,QStringLiteral("Mode Serangan"),"attack");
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
    m_modeInfo->setParent(modeCard);
    m_modeInfo->hide();

    // Rank completion setting exists only when RANK is selected.
    m_rankSettingsCard = makeCard("DashboardRankContinuation");
    auto *rankLayout = new QHBoxLayout(m_rankSettingsCard);
    rankLayout->setContentsMargins(5, 3, 5, 3);
    rankLayout->setSpacing(3);
    auto *afterLabel=Studio::label(QStringLiteral("Setelah Rank"),"DashboardOptionLabel");
    afterLabel->setMinimumWidth(100);
    rankLayout->addWidget(afterLabel,1);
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
    rankLayout->addLayout(afterRow,4);


    // The upgrade target settings are irrelevant in FARM ONLY.
    m_upgradeCard = makeCard("DashboardUpgradeTargetsCard");
    auto *upgradeLayout = Studio::cardLayout(m_upgradeCard,11);
    upgradeLayout->setSpacing(3);
    heading(upgradeLayout,QStringLiteral("Target Auto Upgrade"),"multiwall");
    upgradeLayout->addWidget(Studio::label(QStringLiteral("Pilih jenis upgrade. Wall hanya memakai Upgrade More."),"DashboardSectionSubtitle",true));
    m_upgradeContextHint = Studio::label(QString(), "DashboardInlineNote", true);
    upgradeLayout->addWidget(m_upgradeContextHint);
    auto *upgradeGrid = new QGridLayout;
    upgradeGrid->setContentsMargins(0, 0, 0, 0);
    upgradeGrid->setHorizontalSpacing(4);
    upgradeGrid->setVerticalSpacing(3);
    upgradeGrid->setColumnStretch(0, 1);
    upgradeGrid->setColumnStretch(1, 1);
    upgradeGrid->addWidget(option(QStringLiteral("Wall · Upgrade More"),
        QStringLiteral("Upgrade More memakai Gold atau Elixir. Cek Builder dapat dimatikan di Tools > Otomasi > Pekerja."), m_wallEnabled,"wall"), 0, 0);
    upgradeGrid->addWidget(option(QStringLiteral("Building"),
        QStringLiteral("Upgrade Building ketika target yang cocok tersedia."), m_buildingEnabled,"building"), 0, 1);
    upgradeGrid->addWidget(option(QStringLiteral("Hero"),
        QStringLiteral("Upgrade Hero berdasarkan target yang dikonfigurasi."), m_heroEnabled,"hero"), 1, 0);
    upgradeGrid->addWidget(option(QStringLiteral("Troops"),
        QStringLiteral("Upgrade riset Troops menggunakan target dan worker riset."), m_troopsEnabled,"troops"), 1, 1);
    m_wallEnabled->setObjectName("UpgradeWallToggle");
    m_buildingEnabled->setObjectName("UpgradeBuildingToggle");
    m_heroEnabled->setObjectName("UpgradeHeroToggle");
    m_troopsEnabled->setObjectName("UpgradeTroopsToggle");
    upgradeLayout->addLayout(upgradeGrid);
    auto *lowerCards=new TealGold::CardGrid(scrollArea->viewport());
    lowerCards->setSpacing(10);
    lowerCards->addWidget(m_upgradeCard,1);
    for (ToggleSwitch *toggle : {m_wallEnabled, m_buildingEnabled, m_heroEnabled, m_troopsEnabled}) {
        connect(toggle, &QAbstractButton::toggled, this, &DashboardPage::saveToProfile);
        connect(toggle, &QAbstractButton::toggled, this, [this](bool) { updateRankState(); });
    }

    // Preserve existing features, but reduce clutter in the default view.
    auto *advancedCard = makeCard("DashboardSectionCard");
    m_advancedCard = advancedCard;
    auto *advancedLayout = Studio::cardLayout(advancedCard,11);
    m_advancedButton = new Command::Button(QStringLiteral("PENGATURAN TAMBAHAN   ▾"));
    m_advancedButton->setObjectName("DashDisclosure");
    m_advancedButton->setCheckable(true);
    m_advancedButton->setChecked(true);
    m_advancedButton->setText(QStringLiteral("PENGATURAN TAMBAHAN   ▴"));
    m_advancedButton->setIcon(TealGold::icon("settings"));
    m_advancedButton->setCursor(Qt::PointingHandCursor);
    advancedLayout->addWidget(m_advancedButton);
    m_advancedPanel = new QWidget;
    m_advancedPanel->setObjectName("DashboardAdvancedPanel");
    auto *advancedInner = new QVBoxLayout(m_advancedPanel);
    advancedInner->setContentsMargins(0, 2, 0, 0);
    advancedInner->setSpacing(3);
    auto *spellRow = new QHBoxLayout;
    spellRow->setSpacing(3);
    auto *spellLabel=Studio::label(QStringLiteral("Spell Drop"),"DashboardOptionLabel");
    spellLabel->setMinimumWidth(100);
    spellRow->addWidget(spellLabel,1);
    m_btnSpellBaseCenter = makeModeButton(QStringLiteral("TENGAH BASE"), true);
    m_btnSpellCustomPoints = makeModeButton(QStringLiteral("TITIK KUSTOM"));
    auto *spellGroup = new QButtonGroup(this);
    spellGroup->addButton(m_btnSpellBaseCenter);
    spellGroup->addButton(m_btnSpellCustomPoints);
    spellRow->addWidget(m_btnSpellBaseCenter,2);
    spellRow->addWidget(m_btnSpellCustomPoints,2);
    modeLayout->addLayout(spellRow);
    modeLayout->addWidget(m_rankSettingsCard);
    modeCard->setMinimumHeight(176);
    pageLayout->addWidget(modeCard);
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
        QStringLiteral("Jalankan event yang diatur di Tools setelah kembali ke Home."), m_eventToggle,"event"), 0, 0);
    advancedGrid->addWidget(option(QStringLiteral("Popup Pertempuran"),
        QStringLiteral("Aktifkan pemantauan popup saat battle."), m_battlePopupToggle,"popup"), 0, 1);
    advancedGrid->addWidget(option(QStringLiteral("Ingat Posisi Window"),
        QStringLiteral("Pertahankan ukuran dan posisi jendela saat dibuka lagi."), m_rememberWindowToggle,"position"), 1, 0);
    advancedInner->addLayout(advancedGrid);
    advancedLayout->addWidget(m_advancedPanel);
    m_advancedPanel->show();
    connect(m_advancedButton, &QPushButton::toggled, this, [this](bool opened) {
        m_advancedPanel->setVisible(opened);
        m_advancedButton->setText(UiLanguage::translate(opened
            ? QStringLiteral("PENGATURAN TAMBAHAN   ▴")
            : QStringLiteral("PENGATURAN TAMBAHAN   ▾")));
    });
    m_upgradeCard->setMinimumHeight(140);
    advancedCard->setMinimumHeight(140);
    lowerCards->addWidget(advancedCard,1);
    pageLayout->addLayout(lowerCards);

    m_customFlowCard = makeCard("DashboardSectionCard");
    auto *customLayout = Studio::cardLayout(m_customFlowCard, 5);
    customLayout->addWidget(Studio::label(QStringLiteral("Flow Kustom"), "DashboardSectionTitle"));
    m_customFlowGrid = new QGridLayout;
    m_customFlowGrid->setSpacing(4);
    for (int col = 0; col < 3; ++col) m_customFlowGrid->setColumnStretch(col, 1);
    customLayout->addLayout(m_customFlowGrid);

#ifdef MELATI_DEVELOPER_OFFLINE
    auto *developerCard = makeCard("DashboardFooterStrip");
    auto *developerLayout = new QHBoxLayout(developerCard);
    developerLayout->setContentsMargins(11,8,11,8);
    developerLayout->setSpacing(4);
    auto *footerGlyph=new QLabel;
    footerGlyph->setPixmap(TealGold::icon("info").pixmap(15,15));
    developerLayout->addWidget(footerGlyph);
    developerLayout->addWidget(Studio::label(QStringLiteral("DEVELOPER OFFLINE"), "DashboardFooterTitle"));
    developerLayout->addStretch();
    developerLayout->addWidget(Studio::label(QStringLiteral("LOCAL · NO LICENSE SERVER"),
                                              "DashboardFooterValue"));
    pageLayout->addWidget(developerCard);
#else
    auto *licenseCard = makeCard("LicenseStrip");
    auto *licenseOuter = Studio::cardLayout(licenseCard, 6);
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
    licenseOuter->addWidget(licenseDetails);
    licenseCard->hide();
    connect(detail,&QPushButton::toggled,licenseCard,&QWidget::setVisible);
    pageLayout->addWidget(licenseCard);
#endif

    setupCommandView(surface);
    surface->addWidget(m_customFlowCard);
    surface->addStretch();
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
    applyAppearance(UiLanguage::isOrbit());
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
    if (UiLanguage::isCommand()) m_licenseStatusLabel->parentWidget()->update();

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

    refreshSpellDropMode();
    refreshBattlePopupWatcher();
}

void DashboardPage::applyAppearance(bool orbit)
{
    const bool command = UiLanguage::isCommand();
    showCommandView(command);
    m_profileBadge->parentWidget()->setVisible(!command);
    m_standardView->layout()->setSpacing(orbit ? 8 : 10);
    // The horizontal navigation and dock leave less height for the dashboard.
    for (auto *panel : {m_controlCard,m_modeCard,m_upgradeCard,m_advancedCard})
        panel->layout()->setContentsMargins(orbit ? QMargins(12,8,12,8) : QMargins(11,11,11,11));
    if (auto *body = findChild<QWidget *>("DashboardV2Content")) {
        body->layout()->setSpacing(command ? 0 : orbit ? 8 : 10);
        body->layout()->setContentsMargins(command ? QMargins(16,0,14,2) : orbit ? QMargins(13,10,12,8) : QMargins(13,12,12,10));
    }
    m_modeCard->layout()->setSpacing(orbit ? 5 : 9);
    m_modeCard->setMinimumHeight(orbit ? 146 : 176);
    m_controlCard->setMinimumHeight(orbit ? 82 : 96);
    m_upgradeCard->setMinimumHeight(orbit ? 119 : 140);
    m_advancedCard->setMinimumHeight(orbit ? 119 : 140);
#ifdef MELATI_DEVELOPER_OFFLINE
    // The same local-edition information remains in the overview and status bar.
    if (auto *footer = findChild<QWidget *>("DashboardFooterStrip")) footer->setVisible(!orbit);
#endif
}

void DashboardPage::setProfileContext(const QString &name, const ConfigData &config)
{
    if (m_profileBadge) TealGold::setShortText(m_profileBadge,name,155);
    if (m_targetLabel) m_targetLabel->setText(QStringLiteral("127.0.0.1:%1").arg(config.port));
    if (m_resolutionLabel) m_resolutionLabel->setText(config.resolution);
    if (m_runtimeContextLabel) {
        const auto shortName = m_runtimeContextLabel->fontMetrics().elidedText(name,Qt::ElideRight,125);
        m_runtimeContextLabel->setToolTip(name);
        m_runtimeContextLabel->setText(QStringLiteral("%1  ·  ADB 127.0.0.1:%2  ·  %3").arg(shortName).arg(config.port).arg(config.resolution));
    }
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

    if (m_rankSettingsCard) m_rankSettingsCard->setVisible(true);
    if (m_upgradeCard) { m_upgradeCard->setVisible(true); m_upgradeCard->setEnabled(showUpgradeTargets); }
    if (m_commandUpgrade) m_commandUpgrade->setEnabled(showUpgradeTargets);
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
