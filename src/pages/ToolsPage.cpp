#include "ToolsPage.h"
#include "../themes/TealGold.h"
#include "WallFlowPage.h"
#include "AutomationPage.h"
#include "../widgets/ScrollStepDialog.h"
#include "../core/ScrollStep.h"
#include "../widgets/Studio.h"

#include "../core/AutomationConfig.h"
#include "../core/AssetLibrary.h"
#include "../core/ProfileManager.h"
#include "../core/VisionEngine.h"
#include "../core/OcrEngine.h"
#include "../core/BattleEngine.h"
#include "../core/CustomFlowStore.h"
#include "../core/BattlePopupStore.h"
#include "../core/RecoveryButtonStore.h"
#include "../UiLanguage.h"

#include <algorithm>
#include <memory>

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QComboBox>
#include <QDir>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPair>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QStringList>
#include <QToolButton>
#include <QTreeWidget>
#include <QHeaderView>
#include <QSplitter>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QUuid>

namespace
{
QString assetCategoryKey(const QString &category)
{
    const QString clean = category.trimmed().toLower();

    if (clean == "troop") return "troops";
    if (clean == "hero") return "heroes";
    if (clean == "spell") return "spells";
    if (clean == "button") return "buttons";
    if (clean == "collector") return "collectors";

    return clean.isEmpty()
        ? QStringLiteral("other")
        : clean;
}

int assetCategoryOrder(const QString &category)
{
    const QString key = assetCategoryKey(category);

    if (key == "troops") return 0;
    if (key == "heroes") return 1;
    if (key == "spells") return 2;
    if (key == "buttons") return 3;
    if (key == "ui") return 4;
    if (key == "collectors") return 5;

    return 6;
}

QString assetCategoryTitle(const QString &category)
{
    const QString key = assetCategoryKey(category);

    if (key == "troops") return QStringLiteral("TROOPS");
    if (key == "heroes") return QStringLiteral("HEROES");
    if (key == "spells") return QStringLiteral("SPELLS");
    if (key == "buttons") return QStringLiteral("BUTTONS");
    if (key == "ui") return QStringLiteral("UI");
    if (key == "collectors") return QStringLiteral("COLLECTORS");
    if (key == "other") return QStringLiteral("OTHER");

    return key.toUpper();
}

class ScrollSafeComboBox : public Studio::ComboBox
{
public:
    using Studio::ComboBox::ComboBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        if (view() && view()->isVisible()) {
            QComboBox::wheelEvent(event);
            return;
        }
        event->ignore();
    }
};

QFrame *card(
    const char *name = "Card"
)
{
    auto *frame = new QFrame;
    frame->setObjectName(name);
    return frame;
}

QPushButton *button(
    const QString &text,
    const char *name = "SmallButton"
)
{
    auto *result = new QPushButton(text);
    result->setObjectName(name);
    result->setCursor(Qt::PointingHandCursor);
    result->setFocusPolicy(Qt::StrongFocus);
    return result;
}

QLabel *label(
    const QString &text,
    const char *name
)
{
    auto *result = new QLabel(text);
    result->setObjectName(name);
    result->setMinimumWidth(0);
    const QString role=QString::fromLatin1(name);
    result->setWordWrap(role=="HintText" || role=="LineupAsset" || role=="RoleTitle" || role=="GeometryStatus");
    return result;
}

void clearVBox(
    QVBoxLayout *layout
)
{
    if (!layout)
        return;

    while (
        QLayoutItem *item =
            layout->takeAt(0)
    )
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();

        delete item;
    }
}

void clearGrid(
    QGridLayout *layout
)
{
    if (!layout)
        return;

    while (
        QLayoutItem *item =
            layout->takeAt(0)
    )
    {
        if (QWidget *widget = item->widget())
            widget->deleteLater();

        delete item;
    }
}

QScrollArea *scrollFor(
    QWidget *content
)
{
    auto *scroll = TealGold::scroll(content);
    return scroll;
}

QString rectStatus(
    const QJsonObject &geometry,
    const QString &key
)
{
    const QJsonArray value =
        geometry.value(key).toArray();

    if (value.size() != 4)
        return "DEFAULT/FALLBACK";

    return QString(
        "%1,%2  %3x%4"
    )
    .arg(value.at(0).toInt())
    .arg(value.at(1).toInt())
    .arg(value.at(2).toInt())
    .arg(value.at(3).toInt());
}

QString flowTitle(
    const QJsonObject &step,
    int index,
    AssetLibrary *assets
)
{
    const QString action =
        step.value("action")
            .toString("STEP")
            .trimmed()
            .toUpper();

    if (action == "LEGACY_MASSIVE_WAVE")
        return "LEGACY MASSIVE WAVE  •  Troops + Heroes";
    if (action == "LEGACY_BATTLE_LOOP")
        return "LEGACY BATTLE LOOP  •  Spells + Hero Skill + Timer";
    if (action == "RETURN_HOME")
        return "RETURN HOME";

    const QString role =
        step.value("role")
            .toString()
            .trimmed();

    const QString assetId =
        step.value("asset_id")
            .toString()
            .trimmed();

    QString detail;

    if (!role.isEmpty())
    {
        for (
            const auto &asset :
                assets
                    ? assets->assets()
                    : QList<VisualAsset>()
        )
        {
            if (asset.role == role)
            {
                detail = asset.name;
                break;
            }
        }

        if (detail.isEmpty())
        {
            static const QHash<QString, QString> names = {
                {"attack", "Attack Button"},
                {"multiplayer", "Multiplayer Button"},
                {"rank_multiplayer", "Rank Multiplayer Button"},
                {"rank_completed", "Completed Button"},
                {"start_search", "Start Search Button"},
                {"confirm_attack", "Confirm Attack Button"},
                {"next", "Next Enemy Button"},
                {"return_home", "Return Home Button"},
                {"builder", "Builder Button"},
                {"wall_item", "Wall Item / Wall Text"},
                {"upgrade_gold", "Upgrade with Gold (active)"},
                {"upgrade_elixir", "Upgrade with Elixir (active)"},
                {"upgrade_more", "Upgrade More Button"},
                {"add_wall", "Add Wall Button"},
                {"remove_wall", "Remove Wall Button"},
                {"upgrade_confirm", "Upgrade Confirm Button"},
                {"upgrade_note", "Upgrade Note / Warning"},
                {"end_battle", "End Battle Button"},
                {"surrender", "Surrender Button"},
                {"forward", "Forward Button"},
                {"end_confirm", "End Battle Confirm Button"},
                {"try_again", "Try Again Button"},
                {"reload_game", "Reload Game Button"},
                {"reload_search", "Search Reload / Disconnect Marker"},
                {"close_popup", "Close Popup Button"},
                {"exit_game_cancel", "Exit Game Cancel Button"},
                {"ok_popup", "OK Popup Button"},
                {"warning_red", "Invalid Deploy / Red Warning"}
            };

            detail =
                names.value(
                    role,
                    role
                );
        }
    }
    else if (
        !assetId.isEmpty()
        &&
        assets
    )
    {
        const VisualAsset *asset =
            assets->findById(
                assetId
            );

        detail =
            asset
                ? asset->name
                : assetId;
    }

    if (
        !detail.isEmpty()
        &&
        action != "WAIT"
        &&
        action != "ADB_BACK"
    )
    {
        return QString(
            "%1  •  %2"
        ).arg(
            action,
            detail
        );
    }

    Q_UNUSED(index);
    return action;
}

QString flowSubtext(
    const QJsonObject &step
)
{
    const QString action =
        step.value("action")
            .toString()
            .trimmed()
            .toUpper();

    if (ScrollStep::isScroll(action)) {
        ScrollStep scroll; QString error;
        return ScrollStep::parse(step, &scroll, &error) ? scroll.summary() : error;
    }

    const QJsonValue value =
        step.value("value");

    QString prefix =
        (
            action == "WAIT"
            ||
            action == "WAIT_ROLE"
            ||
            action == "WAIT_ASSET"
        )
            ? "wait"
            : "count";

    QString valueText = "1";

    if (value.isDouble())
    {
        const double number =
            value.toDouble();

        valueText =
            qFuzzyCompare(
                number,
                qRound(number)
            )
                ? QString::number(
                    qRound(number)
                )
                : QString::number(
                    number,
                    'f',
                    1
                );
    }
    else if (value.isString())
    {
        valueText =
            value.toString();
    }

    if (
        prefix == "wait"
        &&
        !valueText.endsWith("s")
    )
    {
        valueText += "s";
    }

    const QString customLabel =
        step.value("label")
            .toString()
            .trimmed();

    QString result =
        QString(
            "%1=%2"
        )
        .arg(
            prefix,
            valueText
        );

    if (!customLabel.isEmpty())
    {
        result +=
            QString(
                "  •  %1"
            )
            .arg(customLabel);
    }

    return result;
}

QWidget *field(
    const QString &title,
    QWidget *editor
)
{
    auto *wrap = new QWidget;

    auto *layout =
        new QVBoxLayout(wrap);

    layout->setContentsMargins(
        0, 0, 0, 0
    );

    layout->setSpacing(3);

    auto *caption =
        label(
            title,
            "FieldCaption"
        );

    layout->addWidget(caption);
    layout->addWidget(editor);

    return wrap;
}

QString normalizedRoleId(QString value)
{
    value = value
        .trimmed()
        .toLower();

    value.replace(
        QRegularExpression("[^a-z0-9]+"),
        "_"
    );

    while (value.startsWith('_'))
        value.remove(0, 1);

    while (value.endsWith('_'))
        value.chop(1);

    return value;
}
}

ToolsPage::ToolsPage(
    ProfileManager *profileManager,
    AssetLibrary *assetLibrary,
    QWidget *parent
)
    : QWidget(parent),
      m_profileManager(profileManager),
      m_assetLibrary(assetLibrary)
{
    m_visionEngine =
        new VisionEngine(
            m_profileManager,
            m_assetLibrary,
            this
        );

    m_ocrEngine =
        new OcrEngine(
            m_profileManager,
            m_assetLibrary,
            m_visionEngine,
            this
        );

    buildUi();
    refreshAll();
}

QList<ToolsPage::RoleDef>
ToolsPage::systemRoles()
{
    return {
        {"attack", "Attack Button", "buttons", true, false},
        {"multiplayer", "Multiplayer Button", "buttons", true, false},
        {"rank_multiplayer", "Rank Multiplayer Button", "buttons", false, false},
        {"rank_completed", "Completed Button", "buttons", false, false},
        {"start_search", "Start Search Button", "buttons", true, false},
        {"confirm_attack", "Confirm Attack Button", "buttons", false, false},
        {"next", "Next Enemy Button", "buttons", true, false},
        {"return_home", "Return Home Button", "buttons", true, false},
        {"builder", "Builder Button", "buttons", true, false},
        {"wall_item", "Wall Item / Wall Text", "ui", true, false},
        {"upgrade_gold", "Upgrade with Gold (active)", "buttons", true, false},
        {"upgrade_elixir", "Upgrade with Elixir (active)", "buttons", true, false},
        {"upgrade_more", "Upgrade More Button", "buttons", false, false},
        {"add_wall", "Add Wall Button", "buttons", false, false},
        {"remove_wall", "Remove Wall Button", "buttons", false, false},
        {"upgrade_confirm", "Upgrade Confirm Button", "buttons", true, false},
        {"upgrade_note", "Upgrade Note / Warning", "ui", false, false},
        {"end_battle", "End Battle Button", "buttons", false, true},
        {"surrender", "Surrender Button", "buttons", false, true},
        {"forward", "Forward Button", "buttons", false, false},
        {"end_confirm", "End Battle Confirm Button", "buttons", true, false},
        {"try_again", "Try Again Button", "buttons", false, false},
        {"reload_game", "Reload Game Button", "buttons", false, false},
        {"reload_search", "Search Reload / Disconnect Marker", "ui", false, false},
        {"close_popup", "Close Popup Button", "buttons", false, false},
        {"exit_game_cancel", "Exit Game Cancel Button", "buttons", false, false},
        {"ok_popup", "OK Popup Button", "buttons", false, false},
        {"warning_red", "Invalid Deploy / Red Warning", "ui", false, false}
    };
}

QList<ToolsPage::RoleDef>
ToolsPage::eventRoles()
{
    return {
        {"event_step_1", "Event Step 1", "buttons", false, false},
        {"event_step_2", "Event Step 2", "buttons", false, false},
        {"event_step_3", "Event Step 3", "buttons", false, false},
        {"event_step_4", "Event Step 4", "buttons", false, false},
        {"event_step_5", "Event Step 5", "buttons", false, false}
    };
}

void ToolsPage::buildUi()
{
    setObjectName("ToolsPage");
    auto *root = new QVBoxLayout(this);
    auto *header = TealGold::pageHeader(root,"Tools","Kelola aset, flow, dan diagnostik.");
    auto *section = new Studio::ComboBox;
    section->setObjectName("ToolsSectionPicker");
    section->setAccessibleName("Bagian");
    section->setProperty("uiTranslateItems",true);
    section->setMinimumWidth(176);
    section->setMaximumWidth(225);
    section->setMaxVisibleItems(12);
    section->setIconSize(QSize(17,17));
    const QStringList names = {"Aset Visual","Peran Sistem","Event","Recovery","Resolusi","Flow Biasa",
                               "Flow Rank","Flow Battle","Flow Kustom","Diagnostik","Flow Wall","Otomasi"};
    const QStringList icons = {"lineup","target","event","recovery","device","position",
                               "stats","attack","settings","info","wall","tools"};
    for (int index : {0,1,11,5,6,7,8,10,2,3,4,9})
        section->addItem(TealGold::icon(icons[index]),names[index],index);
    header->addWidget(section);
    header->addWidget(TealGold::badge("tools","GLOBAL · Semua Profil"),0,Qt::AlignVCenter);

    m_stack=new QStackedWidget;m_stack->setObjectName("ToolsContent");
    m_assetsPage=buildAssetsPage();m_rolesPage=buildRolesPage();
    m_eventPage=buildEventPage();m_recoveryPage=buildRecoveryPage();
    m_resolutionPage=buildResolutionPage();m_findFlowPage=buildFindFlowPage(false);
    m_rankFlowPage=buildFindFlowPage(true);m_battleFlowPage=buildBattleFlowPage();
    m_customFlowsPage=buildCustomFlowsPage();m_diagnosticsPage=buildDiagnosticsPage();
    for(auto *page:{m_assetsPage,m_rolesPage,m_eventPage,m_recoveryPage,m_resolutionPage,m_findFlowPage,m_rankFlowPage,m_battleFlowPage,m_customFlowsPage,m_diagnosticsPage})m_stack->addWidget(page);
    QStringList wallRoles;
    for (const auto &def : systemRoles()) wallRoles << def.role;
    m_wallFlowPage = new WallFlowPage(dataPath("wall_flow.json"), wallRoles,
        [this](QString *error) { return m_visionEngine->captureScreenshot(error); });
    m_stack->addWidget(m_wallFlowPage);
    m_automationPage=new AutomationPage(m_profileManager,m_assetLibrary,m_visionEngine,m_ocrEngine);
    m_stack->addWidget(m_automationPage);
    root->addWidget(m_stack,1);
    connect(section,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,section](int){m_stack->setCurrentIndex(section->currentData().toInt());});
}

QWidget *ToolsPage::buildAssetsPage()
{
    auto *page=new QWidget;auto *layout=new QVBoxLayout(page);
    layout->setContentsMargins(0,0,0,0);layout->setSpacing(9);
    auto *searchPanel = TealGold::card();
    auto *panel = static_cast<QVBoxLayout *>(searchPanel->layout());
    auto *heading = TealGold::section(panel,"lineup","Pustaka Aset Visual");
    m_assetCount = Studio::label({},"CountBadge");
    heading->addWidget(m_assetCount);
    auto *toolbar = new QHBoxLayout;
    toolbar->setSpacing(7);
    m_assetSearch=new QLineEdit;m_assetSearch->setObjectName("AssetSearch");
    m_assetSearch->setPlaceholderText(QStringLiteral("Cari aset, role, atau kategori..."));m_assetSearch->setClearButtonEnabled(true);
    m_assetFilter=new Studio::ComboBox;m_assetFilter->setObjectName("AssetCategoryFilter");
    m_assetFilter->setProperty("uiTranslateItems",true);m_assetFilter->setFixedWidth(140);
    m_assetFilter->addItem(QStringLiteral("Semua kategori"),QString());
    for(const auto &category:{"troops","heroes","spells","buttons","ui","collectors","other"})m_assetFilter->addItem(assetCategoryTitle(category),QString::fromLatin1(category));
    auto *add=Studio::action(QStringLiteral("Tambah aset"),Studio::Plus,"PrimaryButton");add->setCheckable(true);
    add->setProperty("opensAssetForm",true);
    auto *scan=Studio::iconAction(Studio::Target,QStringLiteral("SCAN LINEUP AKTIF"));
    toolbar->addWidget(m_assetSearch,1);toolbar->addWidget(m_assetFilter);toolbar->addWidget(add);toolbar->addWidget(scan);
    panel->addLayout(toolbar);
    layout->addWidget(searchPanel);
    connect(scan,&QPushButton::clicked,this,&ToolsPage::scanActiveLineup);

    // The creation form must keep its natural height even with the shorter
    // viewport under the horizontal navigation. Leave search and Add visible.
    auto *assetBody = new QWidget;
    auto *browserLayout = new QVBoxLayout(assetBody);
    browserLayout->setContentsMargins(0,0,0,0);
    browserLayout->setSpacing(9);
    auto *assetScroll = TealGold::scroll(assetBody);
    assetScroll->setObjectName("AssetBodyScroll");
    layout->addWidget(assetScroll,1);
    auto *formCard=card("AssetCreateDrawer");auto *formLayout=Studio::cardLayout(formCard,8);
    TealGold::section(formLayout,"add","Tambah aset");
    auto *form=new QGridLayout;form->setSpacing(7);form->setColumnStretch(0,1);form->setColumnStretch(1,1);
    m_assetName=new QLineEdit;m_assetName->setPlaceholderText(QStringLiteral("Barbarian / Attack / Builder..."));
    m_assetCategory=new Studio::ComboBox;m_assetCategory->addItems({"troops","heroes","spells","collectors","buttons","ui"});
    m_assetRole=new Studio::ComboBox;m_assetRole->setEditable(true);m_assetRole->setInsertPolicy(QComboBox::NoInsert);
    m_assetConfidence=new QLineEdit("0.80");
    form->addWidget(field("NAMA",m_assetName),0,0);form->addWidget(field("KATEGORI",m_assetCategory),0,1);
    form->addWidget(field("PERAN SISTEM (OPSIONAL)",m_assetRole),1,0);form->addWidget(field("TINGKAT KEYAKINAN",m_assetConfidence),1,1);
    formLayout->addLayout(form);
    auto *capture=Studio::action(QStringLiteral("CAPTURE && TAMBAH ASET"),Studio::Capture,"PrimaryButton");
    formLayout->addWidget(capture);browserLayout->addWidget(formCard);formCard->hide();
    connect(add,&QPushButton::toggled,formCard,[formCard,assetScroll](bool open) {
        formCard->setVisible(open);
        assetScroll->verticalScrollBar()->setValue(0);
    });
    connect(capture,&QPushButton::clicked,this,&ToolsPage::captureAndAddAsset);

    auto *splitter=new QSplitter(Qt::Horizontal);splitter->setObjectName("AssetBrowser");splitter->setChildrenCollapsible(false);splitter->setHandleWidth(6);
    m_assetTree=new QTreeWidget;m_assetTree->setObjectName("AssetTree");m_assetTree->setColumnCount(2);
    m_assetTree->setHeaderLabels({QStringLiteral("Aset"),QStringLiteral("Gambar")});
    m_assetTree->setAlternatingRowColors(true);m_assetTree->setUniformRowHeights(true);
    m_assetTree->setIconSize(QSize(23,23));m_assetTree->setIndentation(14);
    m_assetTree->setSelectionMode(QAbstractItemView::SingleSelection);m_assetTree->setTextElideMode(Qt::ElideRight);
    m_assetTree->header()->setStretchLastSection(false);
    m_assetTree->header()->setSectionResizeMode(0,QHeaderView::Stretch);
    m_assetTree->header()->setSectionResizeMode(1,QHeaderView::Fixed);m_assetTree->setColumnWidth(1,64);
    m_assetTree->setMinimumWidth(209);splitter->addWidget(m_assetTree);
    auto *inspector=card("AssetInspector");inspector->setMinimumWidth(266);inspector->setMaximumWidth(342);
    auto *inspectorLayout=new QVBoxLayout(inspector);inspectorLayout->setContentsMargins(0,0,0,0);
    auto *detailHost=new QWidget;m_assetRows=new QVBoxLayout(detailHost);m_assetRows->setContentsMargins(0,0,0,0);
    auto *detailScroll=scrollFor(detailHost);detailScroll->setObjectName("AssetDetailsScroll");inspectorLayout->addWidget(detailScroll);
    splitter->addWidget(inspector);splitter->setStretchFactor(0,1);splitter->setStretchFactor(1,0);splitter->setSizes({480,304});
    splitter->setMinimumHeight(152);
    browserLayout->addWidget(splitter,1);

    connect(m_assetTree,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item,QTreeWidgetItem *) {
        showAssetDetails(item?item->data(0,Qt::UserRole).toString():QString());
    });
    connect(m_assetTree,&QTreeWidget::itemCollapsed,this,[this](QTreeWidgetItem *item){if(item->parent()==nullptr)m_collapsedAssetCategories.insert(item->data(0,Qt::UserRole+1).toString());});
    connect(m_assetTree,&QTreeWidget::itemExpanded,this,[this](QTreeWidgetItem *item){if(item->parent()==nullptr)m_collapsedAssetCategories.remove(item->data(0,Qt::UserRole+1).toString());});
    connect(m_assetSearch,&QLineEdit::textChanged,this,[this](){refreshAssets();});
    connect(m_assetFilter,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](){refreshAssets();});
    return page;
}

QWidget *ToolsPage::buildRolesPage()
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    auto *roleCard =
        card("ToolsRaisedCard");

    auto *roleLayout =
        new QVBoxLayout(roleCard);

    roleLayout->setContentsMargins(
        10, 8, 10, 8
    );

    roleLayout->setSpacing(7);

    TealGold::section(roleLayout,"target","Peran Visual Sistem");

    roleLayout->addWidget(
        label(
            "Simpan gambar tombol penting bot.",
            "HintText"
        )
    );

    auto *gridHost =
        new QWidget;

    m_roleGrid =
        new QGridLayout(gridHost);

    m_roleGrid->setContentsMargins(
        0, 3, 0, 0
    );

    m_roleGrid->setHorizontalSpacing(6);
    m_roleGrid->setVerticalSpacing(5);

    m_roleGrid->setColumnStretch(0, 1);
    m_roleGrid->setColumnStretch(1, 1);

    roleLayout->addWidget(gridHost);

    layout->addWidget(roleCard);
    layout->addStretch();

    pageLayout->addWidget(
        scrollFor(content)
    );

    return page;
}

QWidget *ToolsPage::buildEventPage()
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    auto *eventCard =
        card("ToolsRaisedCard");

    auto *eventLayout =
        new QVBoxLayout(eventCard);

    eventLayout->setContentsMargins(
        10, 8, 10, 8
    );

    eventLayout->setSpacing(7);

    TealGold::section(eventLayout,"event","Event Setelah Kembali Home");

    eventLayout->addWidget(
        label(
            "Siapkan hingga lima tombol event.",
            "HintText"
        )
    );

    eventLayout->addWidget(
        label(
            "Ganti gambar atau tambah variasi.",
            "HintText"
        )
    );

    auto *gridHost =
        new QWidget;

    m_eventGrid =
        new QGridLayout(gridHost);

    m_eventGrid->setContentsMargins(
        0, 3, 0, 0
    );

    m_eventGrid->setHorizontalSpacing(6);
    m_eventGrid->setVerticalSpacing(5);

    m_eventGrid->setColumnStretch(0, 1);

    eventLayout->addWidget(gridHost);

    layout->addWidget(eventCard);

    auto *battleCard =
        card("ToolsRaisedCard");

    auto *battleLayout =
        new QVBoxLayout(battleCard);

    battleLayout->setContentsMargins(
        10, 8, 10, 8
    );

    battleLayout->setSpacing(7);

    TealGold::section(battleLayout,"popup","Pemantau Popup Battle");

    battleLayout->addWidget(
        label(
            "Deteksi dan tutup popup saat battle.",
            "HintText"
        )
    );

    auto *watcherControls =
        new QHBoxLayout;

    watcherControls->setSpacing(6);

    watcherControls->addWidget(
        label(
            "Status watcher diatur dari Dashboard.",
            "TinyCaption"
        )
    );

    watcherControls->addStretch();

    auto *addPopup =
        button(
            "+ TAMBAH POPUP",
            "GoldSoftButton"
        );

    watcherControls->addWidget(
        addPopup
    );

    battleLayout->addLayout(
        watcherControls
    );

    auto *watcherRowsHost =
        new QWidget;

    m_battlePopupRows =
        new QVBoxLayout(
            watcherRowsHost
        );

    m_battlePopupRows->setContentsMargins(
        0, 2, 0, 0
    );

    m_battlePopupRows->setSpacing(
        6
    );

    battleLayout->addWidget(
        watcherRowsHost
    );

    layout->addWidget(
        battleCard
    );

    connect(
        addPopup,
        &QPushButton::clicked,
        this,
        &ToolsPage::createBattlePopup
    );

    layout->addStretch();

    pageLayout->addWidget(
        scrollFor(content)
    );

    return page;
}

QWidget *ToolsPage::buildRecoveryPage()
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    layout->setSpacing(6);

    auto *recoveryCard =
        card("ToolsRaisedCard");

    auto *recoveryLayout =
        new QVBoxLayout(recoveryCard);

    recoveryLayout->setContentsMargins(
        10, 8, 10, 8
    );

    recoveryLayout->setSpacing(7);

    TealGold::section(recoveryLayout,"recovery","Tombol Penyelamat");

    recoveryLayout->addWidget(
        label(
            "Urutan pertama yang terdeteksi akan diklik.",
            "HintText"
        )
    );

    auto *form =
        new QGridLayout;

    form->setContentsMargins(
        0, 3, 0, 0
    );

    form->setHorizontalSpacing(6);
    form->setColumnStretch(0, 1);
    form->setColumnStretch(1, 1);

    m_recoveryRole =
        new ScrollSafeComboBox;

    m_recoveryRole->setEditable(true);
    m_recoveryRole->setInsertPolicy(
        QComboBox::NoInsert
    );

    m_recoveryName =
        new QLineEdit;

    m_recoveryName->setPlaceholderText(
        "Contoh: Return Home"
    );

    form->addWidget(
        field(
            "ROLE TOMBOL",
            m_recoveryRole
        ),
        0, 0
    );

    form->addWidget(
        field(
            "NAMA TAMPILAN",
            m_recoveryName
        ),
        0, 1
    );

    recoveryLayout->addLayout(form);

    auto *actions =
        new QHBoxLayout;

    actions->setSpacing(6);

    auto *add =
        button(
            "+ TAMBAH TOMBOL",
            "PrimaryButton"
        );

    auto *reset =
        button(
            "RESET DEFAULT",
            "GhostButton"
        );

    actions->addWidget(add);
    actions->addWidget(reset);
    actions->addStretch();
    actions->addWidget(
        label(
            "Berlaku pada START BOT berikutnya.",
            "TinyCaption"
        )
    );

    recoveryLayout->addLayout(actions);

    auto *rowsHost =
        new QWidget;

    m_recoveryRows =
        new QVBoxLayout(rowsHost);

    m_recoveryRows->setContentsMargins(
        0, 2, 0, 0
    );

    m_recoveryRows->setSpacing(6);

    recoveryLayout->addWidget(rowsHost);
    layout->addWidget(recoveryCard);
    layout->addStretch();

    pageLayout->addWidget(
        scrollFor(content)
    );

    connect(
        add,
        &QPushButton::clicked,
        this,
        &ToolsPage::addRecoveryButton
    );

    connect(
        reset,
        &QPushButton::clicked,
        this,
        &ToolsPage::resetRecoveryButtons
    );

    return page;
}

QWidget *ToolsPage::buildResolutionPage()
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    layout->setSpacing(6);

    // Global Resolution Preset
    auto *presetCard =
        card("ToolsRaisedCard");

    auto *presetLayout =
        new QVBoxLayout(presetCard);

    presetLayout->setContentsMargins(
        10, 8, 10, 8
    );

    presetLayout->setSpacing(6);

    TealGold::section(presetLayout,"device","Preset Resolusi Global");

    presetLayout->addWidget(
        label(
            "Simpan area OCR dan titik deploy per resolusi.",
            "HintText"
        )
    );

    auto *selector =
        new QHBoxLayout;

    selector->addWidget(
        label(
            "RESOLUSI EMULATOR",
            "FieldCaption"
        )
    );

    m_geometryResolution =
        new Studio::ComboBox;

    m_geometryResolution->addItems({
        "1920x1080",
        "1600x900",
        "1366x768",
        "1280x720"
    });

    m_geometryResolution->setFixedWidth(
        150
    );

    selector->addWidget(
        m_geometryResolution
    );

    m_geometryPresetStatus =
        label(
            "",
            "HintText"
        );

    selector->addWidget(
        m_geometryPresetStatus,
        1
    );

    presetLayout->addLayout(selector);

    layout->addWidget(presetCard);

    // OCR Coordinate Areas
    auto *ocrCard =
        card();

    auto *ocrLayout =
        new QVBoxLayout(ocrCard);

    ocrLayout->setContentsMargins(
        10, 8, 10, 8
    );

    ocrLayout->setSpacing(6);

    TealGold::section(ocrLayout,"position","Area Koordinat OCR");

    ocrLayout->addWidget(
        label(
            "Atur area angka Gold dan Elixir.",
            "HintText"
        )
    );

    m_geometryOcrStatus =
        label(
            "",
            "GeometryStatus"
        );

    m_geometryOcrStatus->setWordWrap(
        true
    );

    ocrLayout->addWidget(
        m_geometryOcrStatus
    );

    auto *ocrButtons =
        new QGridLayout;

    ocrButtons->setHorizontalSpacing(6);
    ocrButtons->setVerticalSpacing(5);

    const QList<QPair<QString, QString>> ocrRegions = {
        {"home_gold_area", "HOME GOLD OCR"},
        {"home_elixir_area", "HOME ELIXIR OCR"},
        {"loot_gold_area", "ENEMY GOLD LOOT OCR"},
        {"loot_elixir_area", "ENEMY ELIXIR LOOT OCR"}
    };

    for (
        int i = 0;
        i < ocrRegions.size();
        ++i
    )
    {
        auto *b =
            button(
                ocrRegions.at(i).second,
                "GhostButton"
            );

        const auto rc =
            std::div(
                i,
                2
            );

        ocrButtons->addWidget(
            b,
            rc.quot,
            rc.rem
        );

        connect(
            b,
            &QPushButton::clicked,
            this,
            [
                this,
                key = ocrRegions.at(i).first,
                text = ocrRegions.at(i).second
            ]()
            {
                setupGeometryRegion(
                    key,
                    text
                );
            }
        );
    }

    ocrLayout->addLayout(
        ocrButtons
    );

    layout->addWidget(ocrCard);

    // Deployment geometry
    auto *deployCard =
        card("ToolsRaisedCard");

    auto *deployLayout =
        new QVBoxLayout(deployCard);

    deployLayout->setContentsMargins(
        10, 8, 10, 8
    );

    deployLayout->setSpacing(6);

    TealGold::section(deployLayout,"attack","Geometri Deployment per Sisi");

    deployLayout->addWidget(
        label(
            "Atur pusat base serta titik troop dan spell.",
            "HintText"
        )
    );

    auto *deployHost =
        new QWidget;

    m_deployGrid =
        new QGridLayout(deployHost);

    m_deployGrid->setContentsMargins(
        0, 3, 0, 0
    );

    m_deployGrid->setHorizontalSpacing(6);
    m_deployGrid->setVerticalSpacing(5);

    m_deployGrid->setColumnStretch(0, 1);

    deployLayout->addWidget(deployHost);

    auto *reset =
        button(
            "RESET DEPLOY RESOLUSI INI",
            "DangerButton"
        );

    deployLayout->addWidget(reset);

    connect(
        reset,
        &QPushButton::clicked,
        this,
        &ToolsPage::resetDeployGeometry
    );

    layout->addWidget(deployCard);
    layout->addStretch();

    pageLayout->addWidget(
        scrollFor(content)
    );

    connect(
        m_geometryResolution,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &)
        {
            refreshResolution();
        }
    );

    return page;
}

QWidget *ToolsPage::buildFindFlowPage(
    bool rank
)
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    auto *flowCard =
        card("ToolsRaisedCard");

    auto *flowLayout =
        new QVBoxLayout(flowCard);

    flowLayout->setContentsMargins(
        10, 8, 10, 8
    );

    flowLayout->setSpacing(6);

    TealGold::section(flowLayout,"target",rank
                ? "Flow Rank | Home ke Rank Search"
                : "Flow Biasa | Home ke Search");

    flowLayout->addWidget(
        label(
            rank
                ? "Atur langkah pencarian Rank."
                : "Atur langkah sebelum mencari lawan.",
            "HintText"
        )
    );

    auto *form =
        new QGridLayout;

    form->setHorizontalSpacing(6);
    form->setVerticalSpacing(6);

    QComboBox *action =
        new Studio::ComboBox;

    action->addItems({
        "CLICK_ROLE",
        "CLICK_ASSET",
        "WAIT",
        "WAIT_ROLE",
        "WAIT_ASSET",
        "ADB_BACK",
        "ZOOM_OUT",
        "SCROLL",
        "SWIPE_UP",
        "SWIPE_DOWN"
    });

    QComboBox *role =
        new Studio::ComboBox;

    QComboBox *asset =
        new Studio::ComboBox;

    QLineEdit *value = new QLineEdit("1");
    connect(action, &QComboBox::currentTextChanged, this, [=](const QString &a) {
        const bool scroll = ScrollStep::isScroll(a);
        value->setEnabled(!scroll); role->setEnabled(!scroll); asset->setEnabled(!scroll);
    });

    form->addWidget(
        field(
            "AKSI",
            action
        ),
        0, 0
    );

    form->addWidget(
        field(
            "PERAN SISTEM",
            role
        ),
        0, 1
    );

    form->addWidget(
        field(
            "ASET KUSTOM",
            asset
        ),
        1, 0
    );

    form->addWidget(
        field(
            "NILAI / DETIK",
            value
        ),
        1, 1
    );

    for (int i = 0; i < 2; ++i)
        form->setColumnStretch(i, 1);

    auto *editor=card("Card");
    auto *editorLayout=Studio::cardLayout(editor,12);
    editorLayout->addLayout(form);

    auto *stepLabel =
        new QLineEdit;

    stepLabel->setPlaceholderText(
        "Contoh: Isi CC / Confirm CC / Buka Clan Castle"
    );

    editorLayout->addWidget(
        field(
            "LABEL LANGKAH (OPSIONAL)",
            stepLabel
        )
    );

    auto *actions =
        new QHBoxLayout;

    auto *add =
        button(
            "TAMBAH LANGKAH",
            "PrimaryButton"
        );

    auto *clear =
        button(
            "BERSIHKAN",
            "DangerButton"
        );

    auto *reset =
        button(
            "RESET DEFAULT",
            "GhostButton"
        );

    actions->addWidget(add);
    actions->addStretch();
    actions->addWidget(clear);
    actions->addWidget(reset);

    editorLayout->addLayout(actions);
    auto *openEditor=Studio::action(QStringLiteral("Tambah langkah"),Studio::Plus);
    openEditor->setObjectName("FlowEditorToggle");
    openEditor->setCheckable(true);
    flowLayout->addWidget(openEditor,0,Qt::AlignLeft);
    flowLayout->addWidget(editor);
    editor->hide();
    connect(openEditor,&QPushButton::toggled,editor,&QWidget::setVisible);

    auto *rowsHost =
        new QWidget;

    auto *rows =
        new QVBoxLayout(rowsHost);

    rows->setContentsMargins(
        0, 0, 0, 0
    );

    rows->setSpacing(8);

    auto *rowsScroll =
        scrollFor(rowsHost);

    rowsScroll->setMinimumHeight(
        190
    );

    flowLayout->addWidget(
        rowsScroll,
        1
    );

    layout->addWidget(
        flowCard,
        1
    );

    pageLayout->addWidget(
        scrollFor(content),
        1
    );

    if (rank)
    {
        m_rankAction = action;
        m_rankRole = role;
        m_rankAsset = asset;
        m_rankValue = value;
        m_rankLabel = stepLabel;
        m_rankFlowRows = rows;
    }
    else
    {
        m_findAction = action;
        m_findRole = role;
        m_findAsset = asset;
        m_findValue = value;
        m_findLabel = stepLabel;
        m_findFlowRows = rows;
    }

    connect(
        add,
        &QPushButton::clicked,
        this,
        [this, rank]()
        {
            addFindFlowStep(
                rank
            );
        }
    );

    connect(
        clear,
        &QPushButton::clicked,
        this,
        [this, rank]()
        {
            clearFindFlow(
                rank
            );
        }
    );

    connect(
        reset,
        &QPushButton::clicked,
        this,
        [this, rank]()
        {
            resetFindFlow(
                rank
            );
        }
    );

    return page;
}

QWidget *ToolsPage::buildBattleFlowPage()
{
    auto *page = new QWidget;
    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 4, 0, 4);

    auto *flowCard = card("ToolsRaisedCard");
    auto *flowLayout = new QVBoxLayout(flowCard);
    flowLayout->setContentsMargins(10, 8, 10, 8);
    flowLayout->setSpacing(6);

    TealGold::section(flowLayout,"attack","Flow Battle");
    flowLayout->addWidget(label(
        "Atur urutan aksi saat battle.",
        "HintText"));

    auto *form = new QGridLayout;
    form->setHorizontalSpacing(6);
    form->setVerticalSpacing(6);

    m_battleAction = new ScrollSafeComboBox;
    m_battleAction->addItems({
        "WAIT", "ZOOM_OUT", "SCROLL", "SWIPE_UP", "SWIPE_DOWN", "DEPLOY", "HERO_SKILL", "CLICK_ASSET", "REFRESH_LINEUP",
        "DEPLOY_ALL_TROOPS", "DEPLOY_ALL_HEROES", "DEPLOY_ALL_SPELLS", "SURRENDER",
        "RETURN_HOME", "LEGACY_MASSIVE_WAVE", "LEGACY_BATTLE_LOOP"
    });
    m_battleAction->setCurrentText("DEPLOY");

    m_battleAsset = new ScrollSafeComboBox;
    m_battleValue = new QLineEdit("1");
    m_battleTarget = new ScrollSafeComboBox;
    m_battleTarget->addItems({"SIDE", "CENTER", "BASE_CENTER", "PATH_CENTER"});
    connect(m_battleAction, &QComboBox::currentTextChanged, this, [this](const QString &action) {
        const bool scroll = ScrollStep::isScroll(action);
        m_battleValue->setEnabled(!scroll);
        m_battleAsset->setEnabled(!scroll);
        m_battleTarget->setEnabled(!scroll);
    });

    form->addWidget(field("AKSI", m_battleAction), 0, 0);
    form->addWidget(field("ASET", m_battleAsset), 0, 1);
    form->addWidget(field("NILAI / JUMLAH", m_battleValue), 1, 0);
    form->addWidget(field("MODE TARGET", m_battleTarget), 1, 1);
    for (int i = 0; i < 2; ++i) form->setColumnStretch(i, 1);
    auto *editor=card("Card");
    auto *editorLayout=Studio::cardLayout(editor,12);
    editorLayout->addLayout(form);

    auto *actions = new QHBoxLayout;
    m_battleSaveStepButton = button("TAMBAH LANGKAH", "PrimaryButton");
    auto *reset = button("RESET DEFAULT", "DangerButton");
    actions->addWidget(m_battleSaveStepButton);
    actions->addStretch();
    actions->addWidget(reset);
    editorLayout->addLayout(actions);
    m_battleEditorToggle=Studio::action(QStringLiteral("Editor langkah"),Studio::Plus);
    m_battleEditorToggle->setObjectName("FlowEditorToggle");
    m_battleEditorToggle->setCheckable(true);
    flowLayout->addWidget(m_battleEditorToggle,0,Qt::AlignLeft);
    flowLayout->addWidget(editor);
    editor->hide();
    connect(m_battleEditorToggle,&QPushButton::toggled,editor,&QWidget::setVisible);

    auto *host = new QWidget;
    m_battleFlowRows = new QVBoxLayout(host);
    m_battleFlowRows->setContentsMargins(0, 0, 0, 0);
    m_battleFlowRows->setSpacing(8);
    auto *scroll = scrollFor(host);
    scroll->setMinimumHeight(205);
    flowLayout->addWidget(scroll, 1);

    layout->addWidget(flowCard, 1);
    pageLayout->addWidget(scrollFor(content), 1);

    connect(m_battleSaveStepButton, &QPushButton::clicked, this, &ToolsPage::addBattleFlowStep);
    connect(reset, &QPushButton::clicked, this, &ToolsPage::resetBattleFlow);
    return page;
}

QWidget *ToolsPage::buildCustomFlowsPage()
{
    auto *page = new QWidget;
    auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);

    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 4, 0, 4);
    layout->setSpacing(6);

    auto *metaCard = card("ToolsRaisedCard");
    auto *metaLayout = new QVBoxLayout(metaCard);
    metaLayout->setContentsMargins(10, 8, 10, 8);
    metaLayout->setSpacing(6);
    TealGold::section(metaLayout,"settings","Flow Kustom");
    metaLayout->addWidget(label(
        "Buat dan rangkai flow sendiri.",
        "HintText"));

    auto *selectRow = new QHBoxLayout;
    m_customFlowSelect = new ScrollSafeComboBox;
    auto *newFlow = button("+ FLOW BARU", "PrimaryButton");
    auto *duplicateFlow = button("DUPLIKAT");
    auto *deleteFlow = button("HAPUS", "DangerButton");
    auto *runFlow = button("JALANKAN TES");
    selectRow->addWidget(m_customFlowSelect, 1);
    selectRow->addWidget(newFlow);
    selectRow->addWidget(duplicateFlow);
    selectRow->addWidget(deleteFlow);
    selectRow->addWidget(runFlow);
    metaLayout->addLayout(selectRow);

    auto *metaGrid = new QGridLayout;
    metaGrid->setHorizontalSpacing(6);
    m_customFlowName = new QLineEdit;
    m_customDashboardMode = new ScrollSafeComboBox;
    m_customDashboardMode->addItem("TAMPILKAN TOMBOL", true);
    m_customDashboardMode->addItem("SEMBUNYIKAN", false);
    m_customDashboardMode->setProperty("uiTranslateItems", true);
    m_customTriggerType = new ScrollSafeComboBox;
    m_customTriggerType->addItem("HANYA MANUAL", QStringLiteral("MANUAL_ONLY"));
    m_customTriggerType->addItem("SETELAH FLOW", QStringLiteral("AFTER_FLOW"));
    m_customTriggerType->setProperty("uiTranslateItems", true);
    m_customAfterFlow = new ScrollSafeComboBox;
    m_customAfterComplete = new ScrollSafeComboBox;
    m_customAfterComplete->addItem("HENTIKAN FLOW", QStringLiteral("STOP"));
    m_customAfterComplete->addItem("JALANKAN FLOW", QStringLiteral("RUN_FLOW"));
    m_customAfterComplete->setProperty("uiTranslateItems", true);
    m_customNextFlow = new ScrollSafeComboBox;

    metaGrid->addWidget(field("NAMA FLOW", m_customFlowName), 0, 0);
    metaGrid->addWidget(field("DASHBOARD", m_customDashboardMode), 0, 1);
    metaGrid->addWidget(field("EKSEKUSI", m_customTriggerType), 0, 2);
    metaGrid->addWidget(field("JALANKAN SETELAH", m_customAfterFlow), 1, 0);
    metaGrid->addWidget(field("SETELAH SELESAI", m_customAfterComplete), 1, 1);
    metaGrid->addWidget(field("FLOW BERIKUTNYA", m_customNextFlow), 1, 2);
    for (int i = 0; i < 3; ++i) metaGrid->setColumnStretch(i, 1);
    auto *metaEditor=new QWidget;
    auto *metaEditorLayout=Studio::cardLayout(metaEditor,0);
    metaEditorLayout->addLayout(metaGrid);

    auto *saveMeta = button("SIMPAN PENGATURAN FLOW", "PrimaryButton");
    metaEditorLayout->addWidget(saveMeta,0,Qt::AlignLeft);
    auto *metaToggle=Studio::action(QStringLiteral("Pengaturan"),Studio::Settings);
    metaToggle->setCheckable(true);
    metaLayout->addWidget(metaToggle,0,Qt::AlignLeft);
    metaLayout->addWidget(metaEditor); metaEditor->hide();
    connect(metaToggle,&QPushButton::toggled,metaEditor,&QWidget::setVisible);
    layout->addWidget(metaCard);

    auto *stepCard = card("ToolsRaisedCard");
    auto *stepLayout = new QVBoxLayout(stepCard);
    stepLayout->setContentsMargins(10, 8, 10, 8);
    stepLayout->setSpacing(6);
    TealGold::section(stepLayout,"lineup","Langkah Flow");
    stepLayout->addWidget(label(
        "REQUIRED berhenti saat gagal. SKIPPABLE lanjut.",
        "HintText"));

    auto *stepGrid = new QGridLayout;
    stepGrid->setHorizontalSpacing(6);
    stepGrid->setVerticalSpacing(6);
    m_customAction = new ScrollSafeComboBox;
    m_customAction->addItems({"CLICK_ROLE", "CLICK_ASSET", "WAIT", "WAIT_ROLE", "WAIT_ASSET", "ADB_BACK", "ZOOM_OUT", "SCROLL", "SWIPE_UP", "SWIPE_DOWN", "RUN_FLOW"});
    m_customRole = new ScrollSafeComboBox;
    m_customAsset = new ScrollSafeComboBox;
    m_customValue = new QLineEdit("1");
    m_customStepPolicy = new ScrollSafeComboBox;
    m_customStepPolicy->addItem("WAJIB", false);
    m_customStepPolicy->addItem("BOLEH DILEWATI", true);
    m_customStepPolicy->setProperty("uiTranslateItems", true);
    m_customStepPolicy->setToolTip("REQUIRED: berhenti jika gagal. SKIPPABLE: lanjut.");
    m_customRunFlowTarget = new ScrollSafeComboBox;
    stepGrid->addWidget(field("AKSI", m_customAction), 0, 0);
    stepGrid->addWidget(field("PERAN SISTEM", m_customRole), 0, 1);
    stepGrid->addWidget(field("ASET KUSTOM", m_customAsset), 1, 0);
    stepGrid->addWidget(field("NILAI / DETIK / JUMLAH", m_customValue), 1, 1);
    stepGrid->addWidget(field("SAAT GAGAL", m_customStepPolicy), 2, 0);
    stepGrid->addWidget(field("TARGET FLOW", m_customRunFlowTarget), 2, 1);
    for (int i = 0; i < 2; ++i) stepGrid->setColumnStretch(i, 1);
    auto *stepEditor=card("Card");
    auto *stepEditorLayout=Studio::cardLayout(stepEditor,12);
    stepEditorLayout->addLayout(stepGrid);

    auto *stepActions = new QHBoxLayout;
    m_customStepButton = button("TAMBAH LANGKAH", "PrimaryButton");
    auto *cancelEdit = button("BATAL EDIT");
    stepActions->addWidget(m_customStepButton);
    stepActions->addWidget(cancelEdit);
    stepActions->addStretch();
    stepEditorLayout->addLayout(stepActions);
    m_customEditorToggle=Studio::action(QStringLiteral("Editor langkah"),Studio::Plus);
    m_customEditorToggle->setObjectName("FlowEditorToggle");
    m_customEditorToggle->setCheckable(true);
    stepLayout->addWidget(m_customEditorToggle,0,Qt::AlignLeft);
    stepLayout->addWidget(stepEditor); stepEditor->hide();
    connect(m_customEditorToggle,&QPushButton::toggled,stepEditor,&QWidget::setVisible);

    auto *rowsHost = new QWidget;
    m_customFlowRows = new QVBoxLayout(rowsHost);
    m_customFlowRows->setContentsMargins(0, 0, 0, 0);
    m_customFlowRows->setSpacing(8);
    auto *rowsScroll = scrollFor(rowsHost);
    rowsScroll->setMinimumHeight(205);
    stepLayout->addWidget(rowsScroll, 1);
    layout->addWidget(stepCard, 1);
    pageLayout->addWidget(scrollFor(content), 1);

    connect(newFlow, &QPushButton::clicked, this, &ToolsPage::createCustomFlow);
    connect(duplicateFlow, &QPushButton::clicked, this, &ToolsPage::duplicateCustomFlow);
    connect(deleteFlow, &QPushButton::clicked, this, &ToolsPage::deleteCustomFlow);
    connect(saveMeta, &QPushButton::clicked, this, &ToolsPage::saveCustomFlowMeta);
    connect(m_customStepButton, &QPushButton::clicked, this, &ToolsPage::addOrUpdateCustomFlowStep);
    connect(cancelEdit, &QPushButton::clicked, this, [this]() {
        m_customEditingStep = -1;
        if (m_customStepButton) m_customStepButton->setText(UiLanguage::translate(QStringLiteral("TAMBAH LANGKAH")));
    });
    connect(runFlow, &QPushButton::clicked, this, [this]() {
        const QString id = selectedCustomFlowId();
        if (!id.isEmpty()) emit runCustomFlowRequested(id);
    });
    connect(m_customFlowSelect, &QComboBox::currentIndexChanged, this, [this](int) {
        m_customEditingStep = -1;
        if (m_customStepButton) m_customStepButton->setText(UiLanguage::translate(QStringLiteral("TAMBAH LANGKAH")));
        refreshCustomFlowEditor();
    });
    connect(m_customTriggerType, &QComboBox::currentIndexChanged, this, [this](int) {
        if (m_customAfterFlow) m_customAfterFlow->setEnabled(m_customTriggerType->currentData().toString() == "AFTER_FLOW");
    });
    connect(m_customAfterComplete, &QComboBox::currentIndexChanged, this, [this](int) {
        if (m_customNextFlow) m_customNextFlow->setEnabled(m_customAfterComplete->currentData().toString() == "RUN_FLOW");
    });
    const auto refreshStepFields = [this](const QString &rawAction) {
        const QString action = rawAction.trimmed().toUpper();
        const bool usesRole = action == "CLICK_ROLE" || action == "WAIT_ROLE";
        const bool usesAsset = action == "CLICK_ASSET" || action == "WAIT_ASSET";
        const bool usesFlow = action == "RUN_FLOW";
        if (m_customRole) m_customRole->setEnabled(usesRole);
        if (m_customAsset) m_customAsset->setEnabled(usesAsset);
        if (m_customRunFlowTarget) m_customRunFlowTarget->setEnabled(usesFlow);
        if (m_customValue) m_customValue->setEnabled(!usesFlow && !ScrollStep::isScroll(action));
    };
    connect(m_customAction, &QComboBox::currentTextChanged, this, refreshStepFields);
    refreshStepFields(m_customAction->currentText());

    return page;
}

QWidget *ToolsPage::buildDiagnosticsPage()
{
    auto *page = new QWidget;

    auto *pageLayout =
        new QVBoxLayout(page);

    pageLayout->setContentsMargins(
        0, 0, 0, 0
    );

    auto *content =
        new QWidget;

    auto *layout =
        new QVBoxLayout(content);

    layout->setContentsMargins(
        0, 4, 0, 4
    );

    layout->setSpacing(10);
    const auto diagnostic = [layout](const QString &icon,const QString &title,
                                     const QString &hint,const QString &action) {
        auto *panel = TealGold::card();
        auto *column = static_cast<QVBoxLayout *>(panel->layout());
        auto *heading = TealGold::section(column,icon,title);
        auto *test = Studio::action(action,Studio::Test,"DiagnosticAction");
        heading->addWidget(test);
        column->addWidget(Studio::label(hint,"HintText",true));
        layout->addWidget(panel);
        return test;
    };
    auto *adb = diagnostic("device","Koneksi Emulator","Periksa koneksi ADB pada profil aktif.","TES KONEKSI ADB");
    auto *ocr = diagnostic("building","OCR Home","Baca Gold dan Elixir di Home.","TES OCR HOME");
    auto *enemyOcr = diagnostic("target","OCR Enemy","Baca Gold dan Elixir di layar lawan.","TES OCR ENEMY");

    connect(enemyOcr, &QPushButton::clicked, this, [this](){ testResourceOcr(true); });

    layout->addStretch();

    pageLayout->addWidget(
        scrollFor(content)
    );

    connect(
        adb,
        &QPushButton::clicked,
        this,
        [this]()
        {
            testAdbConnection();
        }
    );

    connect(
        ocr,
        &QPushButton::clicked,
        this,
        &ToolsPage::testHomeOcr
    );

    return page;
}

QString ToolsPage::dataPath(
    const QString &fileName
) const
{
    if (!m_assetLibrary)
        return QString();

    return m_assetLibrary
        ->globalPath(
            fileName
        );
}

QJsonObject ToolsPage::loadDataObject(
    const QString &fileName
) const
{
    QFile file(
        dataPath(
            fileName
        )
    );

    if (!file.open(QIODevice::ReadOnly))
        return QJsonObject();

    QJsonParseError error;

    const QJsonDocument document =
        QJsonDocument::fromJson(
            file.readAll(),
            &error
        );

    if (
        error.error
            !=
        QJsonParseError::NoError
        ||
        !document.isObject()
    )
    {
        return QJsonObject();
    }

    return document.object();
}

QJsonArray ToolsPage::loadDataSteps(
    const QString &fileName
) const
{
    return loadDataObject(
        fileName
    )
    .value("steps")
    .toArray();
}

bool ToolsPage::saveDataObject(
    const QString &fileName,
    const QJsonObject &object
)
{
    const QString path =
        dataPath(
            fileName
        );

    if (path.isEmpty())
        return false;

    QDir().mkpath(
        QFileInfo(path)
            .absolutePath()
    );

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    file.write(
        QJsonDocument(object)
            .toJson(
                QJsonDocument::Indented
            )
    );

    return file.commit();
}

bool ToolsPage::saveDataSteps(
    const QString &fileName,
    const QJsonArray &steps
)
{
    QJsonObject root;
    root["steps"] = steps;

    return saveDataObject(
        fileName,
        root
    );
}


QJsonObject ToolsPage::selectedGeometry() const
{
    const QJsonObject root =
        loadDataObject(
            "resolution_geometry.json"
        );

    return root
        .value("presets")
        .toObject()
        .value(
            selectedGeometryResolution()
        )
        .toObject();
}

QString ToolsPage::selectedGeometryResolution() const
{
    QString text =
        m_geometryResolution
            ? m_geometryResolution
                ->currentText()
                .trimmed()
                .toLower()
            : QString(
                "1920x1080"
            );

    text.remove(' ');

    const QStringList parts =
        text.split('x');

    if (parts.size() != 2)
        return "1920x1080";

    bool okW = false;
    bool okH = false;

    const int width =
        parts.at(0)
            .toInt(&okW);

    const int height =
        parts.at(1)
            .toInt(&okH);

    if (
        !okW
        ||
        !okH
        ||
        width <= 0
        ||
        height <= 0
    )
    {
        return "1920x1080";
    }

    return QString(
        "%1x%2"
    )
    .arg(width)
    .arg(height);
}

bool ToolsPage::saveGeometryForResolution(
    const QString &resolution,
    const QJsonObject &geometry
)
{
    QJsonObject root =
        loadDataObject(
            "resolution_geometry.json"
        );

    QJsonObject presets =
        root
            .value("presets")
            .toObject();

    presets[resolution] =
        geometry;

    root["presets"] =
        presets;

    const bool saved =
        saveDataObject(
            "resolution_geometry.json",
            root
        );

    if (saved)
    {
        emit globalGeometryChanged(
            resolution
        );
    }

    return saved;
}

bool ToolsPage::validateGeometryScreenshot(
    const QImage &screenshot
)
{
    if (screenshot.isNull())
        return false;

    const QString selected =
        selectedGeometryResolution();

    const QString actual =
        QString(
            "%1x%2"
        )
        .arg(
            screenshot.width()
        )
        .arg(
            screenshot.height()
        );

    if (selected == actual)
        return true;

    QMessageBox::critical(
        this,
        "Resolution Mismatch",
        QString(
            "Preset yang dipilih: %1\n"
            "Screenshot ADB saat ini: %2\n\n"
            "Ubah dropdown Resolution Setup atau ukuran emulator terlebih dahulu. Data tidak disimpan."
        )
        .arg(
            selected,
            actual
        )
    );

    return false;
}

void ToolsPage::setupGeometryRegion(
    const QString &key,
    const QString &labelText
)
{
    if (!m_visionEngine)
        return;

    QString error;

    const QImage screenshot =
        m_visionEngine
            ->captureScreenshot(
                &error
            );

    if (screenshot.isNull())
    {
        QMessageBox::critical(
            this,
            "Resolution Setup",
            error.isEmpty()
                ? "Screenshot ADB kosong."
                : error
        );

        return;
    }

    if (
        !validateGeometryScreenshot(
            screenshot
        )
    )
    {
        return;
    }

    QMessageBox::information(
        this,
        "Resolution Setup",
        QString(
            "%1 untuk preset %2.\n\n"
            "Drag area pada screenshot lalu ENTER/SPACE. ESC untuk batal."
        )
        .arg(
            labelText,
            selectedGeometryResolution()
        )
    );

    const VisionCropResult crop =
        m_visionEngine
            ->selectCrop(
                this,
                screenshot,
                QString(
                    "%1 [%2]"
                )
                .arg(
                    labelText,
                    selectedGeometryResolution()
                )
            );

    if (!crop.accepted)
        return;

    const QRect rect =
        crop.selection;

    if (rect.isEmpty())
        return;

    QJsonObject geometry =
        selectedGeometry();

    QJsonArray value;
    value.append(rect.x());
    value.append(rect.y());
    value.append(rect.width());
    value.append(rect.height());

    geometry[key] =
        value;

    if (
        !saveGeometryForResolution(
            selectedGeometryResolution(),
            geometry
        )
    )
    {
        QMessageBox::critical(
            this,
            "Resolution Setup",
            "Gagal menyimpan resolution_geometry.json."
        );

        return;
    }

    refreshResolution();
}

void ToolsPage::setupDeployCenter(
    const QString &side,
    const QString &sideLabel
)
{
    if (!m_visionEngine)
        return;

    QMessageBox::information(
        this,
        "Set Deploy Center",
        QString(
            "Pilih pusat base yang dipakai saat sisi serangan = %1.\n\n"
            "Klik titik pada screenshot ADB lalu ENTER/SPACE."
        )
        .arg(sideLabel)
    );

    QString error;

    const QImage screenshot =
        m_visionEngine
            ->captureScreenshot(
                &error
            );

    if (screenshot.isNull())
    {
        QMessageBox::critical(
            this,
            "Deploy Center",
            error.isEmpty()
                ? "Screenshot ADB kosong."
                : error
        );

        return;
    }

    if (
        !validateGeometryScreenshot(
            screenshot
        )
    )
    {
        return;
    }

    const VisionPointResult result =
        m_visionEngine
            ->selectPoint(
                this,
                screenshot,
                QString(
                    "Center %1"
                )
                .arg(sideLabel)
            );

    if (!result.accepted)
        return;

    QJsonObject geometry =
        selectedGeometry();

    QJsonObject centers =
        geometry
            .value("deploy_centers")
            .toObject();

    QJsonObject current =
        centers
            .value(side)
            .toObject();

    QJsonArray point;
    point.append(result.point.x());
    point.append(result.point.y());

    current["point"] =
        point;

    current["resolution"] =
        selectedGeometryResolution();

    centers[side] =
        current;

    geometry["deploy_centers"] =
        centers;

    if (
        !saveGeometryForResolution(
            selectedGeometryResolution(),
            geometry
        )
    )
    {
        QMessageBox::critical(
            this,
            "Deploy Center",
            "Gagal menyimpan resolution_geometry.json."
        );

        return;
    }

    refreshResolution();
}

void ToolsPage::setupDeployPoints(
    const QString &side,
    const QString &sideLabel,
    bool spell
)
{
    if (!m_visionEngine)
        return;

    const int minCount =
        spell
            ? 1
            : 3;

    const int maxCount =
        spell
            ? 15
            : 10;

    const QString title =
        spell
            ? "Set Spell Drop Points"
            : "Set Troop Drop Points";

    const QString targetName =
        spell
            ? "spell"
            : "pasukan";

    QMessageBox::information(
        this,
        title,
        QString(
            "Pilih %1 sampai %2 titik penurunan %3 untuk sisi %4.\n\n"
            "Klik kiri untuk menambah titik, klik kanan untuk undo. "
            "Tekan ENTER/SPACE untuk simpan."
        )
        .arg(minCount)
        .arg(maxCount)
        .arg(targetName)
        .arg(sideLabel)
    );

    QString error;

    const QImage screenshot =
        m_visionEngine
            ->captureScreenshot(
                &error
            );

    if (screenshot.isNull())
    {
        QMessageBox::critical(
            this,
            title,
            error.isEmpty()
                ? "Screenshot ADB kosong."
                : error
        );

        return;
    }

    if (
        !validateGeometryScreenshot(
            screenshot
        )
    )
    {
        return;
    }

    const VisionPointsResult result =
        m_visionEngine
            ->selectPoints(
                this,
                screenshot,
                QString(
                    "%1 %2"
                )
                .arg(
                    spell
                        ? "Spell Drop"
                        : "Troop Drop",
                    sideLabel
                ),
                minCount,
                maxCount
            );

    if (!result.accepted)
        return;

    QJsonArray points;

    for (
        const QPoint &point :
            result.points
    )
    {
        QJsonArray item;
        item.append(point.x());
        item.append(point.y());
        points.append(item);
    }

    QJsonObject geometry =
        selectedGeometry();

    QJsonObject centers =
        geometry
            .value("deploy_centers")
            .toObject();

    QJsonObject current =
        centers
            .value(side)
            .toObject();

    if (spell)
    {
        current["spell_points"] =
            points;

        current["spell_points_resolution"] =
            selectedGeometryResolution();
    }
    else
    {
        current["troop_points"] =
            points;

        current["troop_points_resolution"] =
            selectedGeometryResolution();
    }

    centers[side] =
        current;

    geometry["deploy_centers"] =
        centers;

    if (
        !saveGeometryForResolution(
            selectedGeometryResolution(),
            geometry
        )
    )
    {
        QMessageBox::critical(
            this,
            title,
            "Gagal menyimpan resolution_geometry.json."
        );

        return;
    }

    refreshResolution();
}

void ToolsPage::resetDeployGeometry()
{
    const QString resolution =
        selectedGeometryResolution();

    const QMessageBox::StandardButton answer =
        QMessageBox::question(
            this,
            "Reset Deployment Geometry",
            QString(
                "Reset semua pusat base, titik turun pasukan, dan titik spell untuk %1 ke default?"
            )
            .arg(resolution),
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (
        answer
        !=
        QMessageBox::Yes
    )
    {
        return;
    }

    QJsonObject geometry =
        selectedGeometry();

    geometry["deploy_centers"] =
        QJsonObject();

    geometry["spell_drop_mode"] =
        "BASE_CENTER";

    if (
        !saveGeometryForResolution(
            resolution,
            geometry
        )
    )
    {
        QMessageBox::critical(
            this,
            "Reset Deployment Geometry",
            "Gagal menyimpan resolution_geometry.json."
        );

        return;
    }

    refreshResolution();
}


QString ToolsPage::roleDisplay(
    const QString &role
) const
{
    for (
        const RoleDef &def :
            systemRoles()
    )
    {
        if (def.role == role)
        {
            return QString(
                "%1  [%2]"
            ).arg(
                def.label,
                def.role
            );
        }
    }

    return role;
}

QString ToolsPage::assetDisplay(
    const QString &assetId
) const
{
    if (
        !m_assetLibrary
        ||
        assetId.isEmpty()
    )
    {
        return "(none)";
    }

    const VisualAsset *asset =
        m_assetLibrary
            ->findById(
                assetId
            );

    if (!asset)
        return assetId;

    return QString(
        "%1  [%2]"
    ).arg(
        asset->name,
        asset->category
    );
}


QString ToolsPage::selectedRoleId(
    const QComboBox *combo
) const
{
    if (!combo)
        return QString();

    QString role = combo
        ->currentData()
        .toString()
        .trimmed()
        .toLower();

    if (role.isEmpty() && combo->isEditable())
    {
        if (
            combo->currentText()
                .trimmed()
            ==
            "(none)"
        )
        {
            return QString();
        }

        role = normalizedRoleId(
            combo->currentText()
        );
    }

    return role;
}

QString ToolsPage::selectedAssetId(
    const QComboBox *combo
) const
{
    if (!combo)
        return QString();

    return combo
        ->currentData()
        .toString()
        .trimmed();
}


double ToolsPage::parsedConfidence(
    const QLineEdit *entry,
    double fallback
) const
{
    bool ok = false;

    double value =
        entry
            ? entry
                ->text()
                .trimmed()
                .toDouble(&ok)
            : fallback;

    if (!ok)
        value = fallback;

    return qBound(
        0.10,
        value,
        0.99
    );
}

QString ToolsPage::roleDefaultCategory(
    const QString &role,
    const QString &fallback
) const
{
    const QString clean =
        role
            .trimmed()
            .toLower();

    for (
        const RoleDef &def :
            systemRoles()
    )
    {
        if (def.role == clean)
            return def.category;
    }

    for (
        const RoleDef &def :
            eventRoles()
    )
    {
        if (def.role == clean)
            return def.category;
    }

    return fallback;
}

void ToolsPage::captureAndAddAsset()
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    const QString name =
        m_assetName
            ? m_assetName
                ->text()
                .trimmed()
            : QString();

    if (name.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Visual Asset",
            "Nama asset wajib diisi."
        );

        return;
    }

    QString category =
        m_assetCategory
            ? m_assetCategory
                ->currentText()
                .trimmed()
                .toLower()
            : QString("ui");

    const QString role =
        selectedRoleId(
            m_assetRole
        );

    if (!role.isEmpty())
    {
        category =
            roleDefaultCategory(
                role,
                category
            );

        if (m_assetCategory)
        {
            const int index =
                m_assetCategory
                    ->findText(
                        category
                    );

            if (index >= 0)
            {
                m_assetCategory
                    ->setCurrentIndex(
                        index
                    );
            }
        }
    }

    const QStringList validCategories = {
        "troops",
        "heroes",
        "spells",
        "collectors",
        "buttons",
        "ui"
    };

    if (
        !validCategories.contains(
            category
        )
    )
    {
        QMessageBox::warning(
            this,
            "Visual Asset",
            "Kategori asset tidak valid."
        );

        return;
    }

    const double confidence =
        parsedConfidence(
            m_assetConfidence,
            0.80
        );

    QMessageBox::information(
        this,
        "Capture Asset",
        "Layar ADB akan muncul. Drag kotak hanya pada bagian gambar yang unik dan stabil.\n\n"
        "ENTER / SPACE = simpan\nESC = batal"
    );

    QString error;

    const VisionCropResult crop =
        m_visionEngine
            ->captureCrop(
                this,
                name,
                &error
            );

    if (!crop.accepted)
    {
        if (!error.isEmpty())
        {
            QMessageBox::critical(
                this,
                "Visual Asset",
                error
            );
        }

        return;
    }

    QString assetId;

    if (
        !m_assetLibrary
            ->createAsset(
                name,
                category,
                role,
                confidence,
                crop.image,
                crop.captureResolution,
                &assetId,
                &error
            )
    )
    {
        QMessageBox::critical(
            this,
            "Visual Asset",
            error.isEmpty()
                ? "Gagal menyimpan visual asset."
                : error
        );

        return;
    }

    if (m_assetName)
        m_assetName->clear();

    if (m_assetRole)
        m_assetRole->setCurrentIndex(0);

    refreshAll();
    emit assetLibraryReloaded();

    QMessageBox::information(
        this,
        "Visual Asset",
        QString(
            "Asset berhasil ditambahkan.\n\n%1\nID: %2"
        )
        .arg(
            name,
            assetId
        )
    );
}

void ToolsPage::scanActiveLineup()
{
    if (
        !m_profileManager
        ||
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    const LineupData lineup =
        m_profileManager
            ->loadLineup();

    if (lineup.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Lineup Scan",
            "Lineup masih kosong."
        );

        return;
    }

    QString error;

    const QVector<VisionMatch> result =
        m_visionEngine
            ->scanLineupRows(
                lineup,
                &error
            );

    if (!error.isEmpty())
    {
        QMessageBox::critical(
            this,
            "Lineup Scan",
            error
        );

        return;
    }

    QStringList lines;

    for (
        int row = 0;
        row < lineup.size();
        ++row
    )
    {
        const LineupItem &item =
            lineup[
                row
            ];

        const QString assetId =
            item.assetId.trimmed();

        if (assetId.isEmpty())
            continue;

        const VisualAsset *asset =
            m_assetLibrary
                ->findById(
                    assetId
                );

        const QString name =
            asset
                ? asset->name
                : assetId;

        int duplicateTotal = 0;
        int duplicateOrdinal = 0;

        for (
            int check = 0;
            check < lineup.size();
            ++check
        )
        {
            if (
                lineup[check]
                    .assetId
                    .trimmed()
                !=
                assetId
            )
            {
                continue;
            }

            ++duplicateTotal;

            if (check <= row)
                duplicateOrdinal = duplicateTotal;
        }

        const QString instanceLabel =
            duplicateTotal > 1
                ? QString(
                    " [%1/%2]"
                )
                  .arg(
                      duplicateOrdinal
                  )
                  .arg(
                      duplicateTotal
                  )
                : QString();

        const VisionMatch match =
            row < result.size()
                ? result[
                    row
                  ]
                : VisionMatch();

        if (match.found)
        {
            lines
                << QString(
                    "#%1 %2%3: (%4, %5) score=%6"
                )
                   .arg(
                       row + 1
                   )
                   .arg(
                       name
                   )
                   .arg(
                       instanceLabel
                   )
                   .arg(
                       match.x
                   )
                   .arg(
                       match.y
                   )
                   .arg(
                       match.score,
                       0,
                       'f',
                       4
                   );
        }
        else
        {
            lines
                << QString(
                    "#%1 %2%3: NOT FOUND"
                )
                   .arg(
                       row + 1
                   )
                   .arg(
                       name
                   )
                   .arg(
                       instanceLabel
                   );
        }
    }

    QMessageBox::information(
        this,
        "Lineup Scan",
        lines.isEmpty()
            ? "Tidak ada visual asset di lineup."
            : lines.join("\n")
    );
}

void ToolsPage::addVisualAssetVariant(
    const QString &assetId,
    const QString &name
)
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    QMessageBox::information(
        this,
        "Add Variant",
        QString(
            "Capture variant tambahan untuk '%1'.\n\n"
            "Gunakan ini kalau tampilan gambar bisa beda tetapi tetap merepresentasikan asset yang sama.\n"
            "Drag area di screenshot ADB lalu ENTER/SPACE."
        )
        .arg(name)
    );

    QString error;

    const VisionCropResult crop =
        m_visionEngine
            ->captureCrop(
                this,
                QString(
                    "%1 Variant"
                )
                .arg(name),
                &error
            );

    if (!crop.accepted)
    {
        if (!error.isEmpty())
        {
            QMessageBox::critical(
                this,
                "Add Variant",
                error
            );
        }

        return;
    }

    if (
        !m_assetLibrary
            ->addVariant(
                assetId,
                crop.image,
                crop.captureResolution,
                &error
            )
    )
    {
        QMessageBox::critical(
            this,
            "Add Variant",
            error.isEmpty()
                ? "Gagal menyimpan variant."
                : error
        );

        return;
    }

    refreshAssets();
    refreshRoles();
    refreshEvent();
    refreshRecoveryButtons();
    emit assetLibraryReloaded();
}

void ToolsPage::recaptureVisualAsset(
    const QString &assetId,
    const QString &name
)
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    QMessageBox::information(
        this,
        "Recapture Asset",
        QString(
            "Capture ulang '%1'.\n\n"
            "Drag area di screenshot ADB lalu ENTER/SPACE."
        )
        .arg(name)
    );

    QString error;

    const VisionCropResult crop =
        m_visionEngine
            ->captureCrop(
                this,
                name,
                &error
            );

    if (!crop.accepted)
    {
        if (!error.isEmpty())
        {
            QMessageBox::critical(
                this,
                "Recapture Asset",
                error
            );
        }

        return;
    }

    if (
        !m_assetLibrary
            ->recaptureAsset(
                assetId,
                crop.image,
                crop.captureResolution,
                &error
            )
    )
    {
        QMessageBox::critical(
            this,
            "Recapture Asset",
            error.isEmpty()
                ? "Gagal menyimpan recapture."
                : error
        );

        return;
    }

    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::setRuntimeRunning(bool running)
{
    m_runtimeRunning = running;
    if (m_wallFlowPage) m_wallFlowPage->setRuntimeRunning(running);
    if (m_automationPage) m_automationPage->setRuntimeRunning(running);
    for (auto *button : findChildren<QPushButton *>()) {
        if (button->property("assetEditAction").toBool())
            button->setEnabled(!running && button->property("canEditIdle").toBool());
    }
}

void ToolsPage::editVisualAsset(const QString &assetId)
{
    if (!m_assetLibrary || m_runtimeRunning) return;
    const auto *found = m_assetLibrary->findById(assetId);
    if (!found) return;
    const VisualAsset original = *found;
    QDialog dialog(this);
    dialog.setObjectName("AssetEditDialog");
    dialog.setWindowTitle(UiLanguage::translate(QStringLiteral("Edit aset")));
    dialog.resize(390, 310);
    auto *layout = new QVBoxLayout(&dialog);
    layout->setSpacing(8);
    TealGold::dialogHeader(&dialog,layout,"settings");
    auto *form = new QGridLayout;
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(6);
    auto *name = new QLineEdit(original.name);
    name->setObjectName("AssetEditName");
    auto *category = new Studio::ComboBox;
    category->setObjectName("AssetEditCategory");
    for (const auto &value : {"troops", "heroes", "spells", "buttons", "ui", "collectors", "other"})
        category->addItem(assetCategoryTitle(value), value);
    int categoryIndex = category->findData(assetCategoryKey(original.category));
    if (categoryIndex < 0) {
        category->addItem(original.category, original.category);
        categoryIndex = category->count() - 1;
    }
    category->setCurrentIndex(categoryIndex);
    auto *role = new Studio::ComboBox;
    role->setObjectName("AssetEditRole");
    role->addItem(UiLanguage::translate(QStringLiteral("(none)")), QString());
    for (const auto &def : systemRoles()) role->addItem(def.label + " (" + def.role + ")", def.role);
    int roleIndex = role->findData(original.role);
    if (roleIndex < 0) {
        role->addItem(original.role, original.role);
        roleIndex = role->count() - 1;
    }
    role->setCurrentIndex(roleIndex);
    auto *confidence = new QDoubleSpinBox;
    confidence->setObjectName("AssetEditConfidence");
    confidence->setRange(0.10, 0.99);
    confidence->setDecimals(2);
    confidence->setSingleStep(0.01);
    confidence->setValue(original.confidence);
    const QList<QPair<QString, QWidget *>> fields = {
        {QStringLiteral("NAMA"), name}, {QStringLiteral("KATEGORI"), category},
        {QStringLiteral("ROLE"), role}, {QStringLiteral("Keyakinan"), confidence}};
    for (int i = 0; i < fields.size(); ++i) {
        form->addWidget(Studio::label(fields[i].first, "FieldLabel"), i, 0);
        form->addWidget(fields[i].second, i, 1);
    }
    form->setColumnStretch(1, 1);
    layout->addLayout(form);
    layout->addWidget(Studio::label(QStringLiteral("ID dan gambar tetap. Tipe deployment pada lineup lama tidak berubah."), "HintText", true));
    auto *errorLabel = Studio::label(QString(), "FormError", true);
    errorLabel->setProperty("uiLiteral", true);
    layout->addWidget(errorLabel);
    connect(name, &QLineEdit::textEdited, errorLabel, &QLabel::clear);
    connect(category, qOverload<int>(&QComboBox::currentIndexChanged), errorLabel, &QLabel::clear);
    connect(role, qOverload<int>(&QComboBox::currentIndexChanged), errorLabel, &QLabel::clear);
    connect(confidence, qOverload<double>(&QDoubleSpinBox::valueChanged), errorLabel, &QLabel::clear);
    auto *buttons = new QDialogButtonBox;
    auto *save = buttons->addButton(UiLanguage::translate(QStringLiteral("SIMPAN")), QDialogButtonBox::AcceptRole);
    save->setObjectName("AssetEditSave");
    auto *cancel = buttons->addButton(UiLanguage::translate(QStringLiteral("BATAL")), QDialogButtonBox::RejectRole);
    cancel->setObjectName("AssetEditCancel");
    layout->addWidget(buttons);
    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(save, &QPushButton::clicked, &dialog, [&]() {
        QString error;
        if (!m_assetLibrary->updateAsset(assetId, name->text(), category->currentData().toString(),
                role->currentData().toString(), confidence->value(), &error)) {
            errorLabel->setText(UiLanguage::translate(error));
            return;
        }
        dialog.accept();
    });
    UiLanguage::apply(&dialog);
    if (dialog.exec() != QDialog::Accepted) return;
    // Keep the edited asset selected even if its name/category no longer
    // matches the previous filter. No asset ID or file path is changed.
    {
        const QSignalBlocker searchBlock(m_assetSearch), filterBlock(m_assetFilter);
        m_assetSearch->clear();
        m_assetFilter->setCurrentIndex(0);
    }
    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::makePrimaryAssetImage(const QString &assetId, const QString &imageValue)
{
    if (!m_assetLibrary || m_runtimeRunning) return;
    QString error;
    if (!m_assetLibrary->setPrimaryImage(assetId, imageValue, &error)) {
        QMessageBox::warning(this, UiLanguage::translate(QStringLiteral("Jadikan utama")), UiLanguage::translate(error));
        return;
    }
    refreshAssets();
    refreshRoles();
    refreshEvent();
    emit assetLibraryReloaded();
}

void ToolsPage::testVisualAsset(
    const QString &assetId,
    const QString &name
)
{
    if (!m_visionEngine) return;
    QString error;
    // Use ONE screenshot for the visual-template test and the runtime payment
    // test. Previously the TEST popup could say "detected" while the payment
    // detector rejected the exact same role with no explanation.
    const QImage screen=m_visionEngine->captureScreenshot(&error);
    if (screen.isNull()) {
        QMessageBox::warning(this,"Vision Test",error.isEmpty()
            ? QString("Screenshot tidak tersedia.") : error);
        return;
    }
    const VisionMatch found=m_visionEngine->detectAssetOnImage(assetId,screen,&error);
    if (!error.isEmpty()) {
        QMessageBox::critical(this,"Vision Test",error);
        return;
    }
    const VisualAsset *asset=m_assetLibrary ? m_assetLibrary->findById(assetId) : nullptr;
    const QString role=asset ? asset->role.trimmed().toLower() : QString();
    if (role=="upgrade_gold" || role=="upgrade_elixir") {
        const QJsonObject config=m_profileManager
            ? m_profileManager->loadConfig().automation : QJsonObject();
        QString diagnostic;
        const auto status=m_visionEngine->detectUpgradeMoreResourceState(
            role,screen,nullptr,AutomationConfig::upgradeMoreCostRect(config,role),
            config,&diagnostic);
        const QString text=QString("%1\n"
            "Template TEST: %2%3\n"
            "Runtime tombol: %4\n"
            "Harga: %5\n"
            "Detail: %6")
            .arg(name)
            .arg(found.found?QString("FOUND"):QString("NOT_FOUND"))
            .arg(found.found?QString(" @(%1,%2), score=%3")
                .arg(found.x).arg(found.y).arg(found.score,0,'f',4):QString())
            .arg(status.found?QString("FOUND @(%1,%2)")
                .arg(status.center.x()).arg(status.center.y()):QString("NOT_FOUND"))
            .arg(status.found?status.state:QString("UNKNOWN"))
            .arg(diagnostic);
        if (status.readable())
            QMessageBox::information(this,"Vision Test",text);
        else
            QMessageBox::warning(this,"Vision Test",text+QString(
                "\nBelum aman untuk pembayaran. Lihat detail validasi di atas."));
        return;
    }
    if (found.found) {
        QString result = QString("%1 terdeteksi.\nPosition: (%2, %3)\nScore: %4")
                .arg(name).arg(found.x).arg(found.y).arg(found.score,0,'f',4);
        if (asset && asset->usesVariantPriority())
            result += QString("\nPriority: %1\nTemplate: %2").arg(found.variantPriority).arg(QFileInfo(found.templatePath).fileName());
        QMessageBox::information(this,"Vision Test",result);
    } else {
        const double confidence=asset ? asset->confidence : 0.80;
        QMessageBox::warning(this,"Vision Test",
            QString("%1 tidak terdeteksi pada confidence %2.")
                .arg(name).arg(confidence,0,'f',2));
    }
}

void ToolsPage::captureSystemRole(
    const QString &role,
    const QString &labelText,
    const QString &category,
    QLineEdit *confidenceEntry,
    bool roleAlreadyHasAsset
)
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    const double confidence =
        parsedConfidence(
            confidenceEntry,
            0.80
        );

    QMessageBox::information(
        this,
        roleAlreadyHasAsset
            ? "Add Variant"
            : "Capture System Role",
        QString(
            "%1 untuk %2.\n\n"
            "Drag area di screenshot ADB lalu ENTER/SPACE."
        )
        .arg(
            roleAlreadyHasAsset
                ? "Capture template tambahan"
                : "Capture gambar",
            labelText
        )
    );

    QString error;

    const VisionCropResult crop =
        m_visionEngine
            ->captureCrop(
                this,
                labelText,
                &error
            );

    if (!crop.accepted)
    {
        if (!error.isEmpty())
        {
            QMessageBox::critical(
                this,
                "System Role",
                error
            );
        }

        return;
    }

    QString createdId;

    // Sama seperti final Python: tombol ADD VARIANT di System Roles
    // membuat template asset baru dengan role yang sama. Confidence role
    // kemudian berlaku ke seluruh asset pada role tersebut.
    if (
        !m_assetLibrary
            ->createAsset(
                labelText,
                category,
                role,
                confidence,
                crop.image,
                crop.captureResolution,
                &createdId,
                &error
            )
    )
    {
        QMessageBox::critical(
            this,
            "System Role",
            error.isEmpty()
                ? "Gagal menyimpan System Role."
                : error
        );

        return;
    }

    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::captureEventRole(
    const QString &role,
    const QString &labelText,
    QLineEdit *confidenceEntry,
    bool replace
)
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    const double confidence =
        parsedConfidence(
            confidenceEntry,
            0.80
        );

    QMessageBox::information(
        this,
        replace
            ? "Replace Event Step"
            : "Capture Event Step",
        QString(
            "%1 gambar untuk %2.\n\n"
            "Drag area tombol di screenshot ADB lalu ENTER/SPACE."
        )
        .arg(
            replace
                ? "Replace"
                : "Capture",
            labelText
        )
    );

    QString error;

    const VisionCropResult crop =
        m_visionEngine
            ->captureCrop(
                this,
                labelText,
                &error
            );

    if (!crop.accepted)
    {
        if (!error.isEmpty())
        {
            QMessageBox::critical(
                this,
                "Event",
                error
            );
        }

        return;
    }

    if (
        !m_assetLibrary
            ->captureEventRole(
                role,
                labelText,
                confidence,
                crop.image,
                crop.captureResolution,
                replace,
                &error
            )
    )
    {
        QMessageBox::critical(
            this,
            "Event",
            error.isEmpty()
                ? "Gagal menyimpan gambar Event."
                : error
        );

        return;
    }

    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::addEventVariant(
    const QString &role,
    const QString &labelText
)
{
    if (
        !m_assetLibrary
        ||
        !m_visionEngine
    )
    {
        return;
    }

    const QList<VisualAsset> assets =
        m_assetLibrary
            ->assetsForRole(
                role
            );

    if (assets.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Event",
            QString(
                "%1 belum di-capture."
            )
            .arg(labelText)
        );

        return;
    }

    addVisualAssetVariant(
        assets.first().id,
        labelText
    );
}

void ToolsPage::testEventRole(
    const QString &role,
    const QString &labelText
)
{
    if (!m_assetLibrary)
        return;

    const QList<VisualAsset> assets =
        m_assetLibrary
            ->assetsForRole(
                role
            );

    if (assets.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Event",
            QString(
                "%1 belum di-capture."
            )
            .arg(labelText)
        );

        return;
    }

    testVisualAsset(
        assets.first().id,
        labelText
    );
}

void ToolsPage::saveRoleConfidence(
    const QString &role,
    QLineEdit *entry
)
{
    bool ok = false;

    double confidence =
        entry
            ? entry
                ->text()
                .trimmed()
                .toDouble(&ok)
            : 0.80;

    if (!ok)
        confidence = 0.80;

    confidence =
        qBound(
            0.10,
            confidence,
            0.99
        );

    if (entry)
    {
        entry->setText(
            QString::number(
                confidence,
                'f',
                2
            )
        );
    }

    if (
        !m_assetLibrary
        ||
        m_assetLibrary
            ->assetsForRole(role)
            .isEmpty()
    )
    {
        QMessageBox::information(
            this,
            "System Visual Roles",
            QString(
                "%1 belum punya asset.\n\n"
                "Nilai %2 sudah dinormalisasi di form. "
                "Saat backend Capture dipindahkan, nilai row ini yang akan dipakai seperti Python final."
            )
            .arg(
                roleDisplay(role),
                QString::number(
                    confidence,
                    'f',
                    2
                )
            )
        );

        return;
    }

    if (
        !m_assetLibrary
            ->updateRoleConfidence(
                role,
                confidence
            )
    )
    {
        QMessageBox::critical(
            this,
            "System Visual Roles",
            "Gagal menyimpan confidence."
        );

        return;
    }

    refreshAssets();
    refreshRoles();
    refreshEvent();

    emit assetLibraryReloaded();
}

void ToolsPage::saveEventConfidence(
    const QString &role,
    QLineEdit *entry
)
{
    bool ok = false;

    double confidence =
        entry
            ? entry
                ->text()
                .trimmed()
                .toDouble(&ok)
            : 0.80;

    if (!ok)
        confidence = 0.80;

    confidence =
        qBound(
            0.10,
            confidence,
            0.99
        );

    if (entry)
    {
        entry->setText(
            QString::number(
                confidence,
                'f',
                2
            )
        );
    }

    if (
        !m_assetLibrary
        ||
        m_assetLibrary
            ->assetsForRole(role)
            .isEmpty()
    )
    {
        QMessageBox::information(
            this,
            "Event",
            "Event Step ini belum punya gambar. Confidence belum memiliki asset untuk disimpan."
        );

        return;
    }

    if (
        !m_assetLibrary
            ->updateRoleConfidence(
                role,
                confidence
            )
    )
    {
        QMessageBox::critical(
            this,
            "Event",
            "Gagal menyimpan confidence event."
        );

        return;
    }

    refreshAssets();
    refreshEvent();

    emit assetLibraryReloaded();
}

void ToolsPage::deleteVisualAssetImage(
    const QString &assetId,
    const QString &name,
    const QString &imageValue,
    bool primary
)
{
    if (!m_assetLibrary) return;
    QMessageBox confirm(QMessageBox::Question,
        UiLanguage::translate(QStringLiteral("Hapus gambar")),
        UiLanguage::translate(QStringLiteral("Hapus gambar ini dari aset?")),
        QMessageBox::Yes | QMessageBox::No, this);
    confirm.setTextFormat(Qt::PlainText);
    confirm.setDefaultButton(QMessageBox::No);
    confirm.setInformativeText(name + (primary
        ? QStringLiteral("\n\n") + UiLanguage::translate(QStringLiteral("Varian lain akan menjadi gambar utama."))
        : QString()));
    if (confirm.exec() != QMessageBox::Yes) return;

    QString error, warning;
    if (!m_assetLibrary->deleteImage(assetId, imageValue, &error, &warning)) {
        QMessageBox::warning(this, UiLanguage::translate(QStringLiteral("Hapus gambar")),
            UiLanguage::translate(error));
        m_assetLibrary->reload();
        refreshAssets();
        return;
    }
    // Only the image list changes. Asset IDs used by lineups/flows stay intact.
    refreshAssets();
    refreshRoles();
    refreshEvent();
    refreshRecoveryButtons();
    emit assetLibraryReloaded();
    if (!warning.isEmpty()) {
        QMessageBox::warning(this, UiLanguage::translate(QStringLiteral("Hapus gambar")),
            UiLanguage::translate(warning));
    }
}

void ToolsPage::deleteVisualAsset(
    const QString &assetId,
    const QString &name
)
{
    if (!m_assetLibrary)
        return;

    const auto answer =
        QMessageBox::question(
            this,
            UiLanguage::translate(QStringLiteral("Hapus aset")),
            UiLanguage::translate(QStringLiteral("Hapus aset beserta semua gambarnya?"))
                + QStringLiteral("\n\n") + name,
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    // Final Python juga membersihkan referensi asset dari Lineup aktif
    // serta Flow global agar tidak menyisakan ID yang sudah tidak valid.
    if (m_profileManager)
    {
        LineupData lineup =
            m_profileManager
                ->loadLineup();

        for (
            int i = lineup.size() - 1;
            i >= 0;
            --i
        )
        {
            if (
                lineup.at(i)
                    .assetId
                ==
                assetId
            )
            {
                lineup.removeAt(i);
            }
        }

        m_profileManager
            ->saveLineup(
                lineup
            );
    }

    for (
        const QString &fileName :
        {
            QString(
                "attack_flow.json"
            ),
            QString(
                "find_enemy_flow.json"
            ),
            QString(
                "rank_enemy_flow.json"
            )
        }
    )
    {
        QJsonArray steps =
            loadDataSteps(
                fileName
            );

        bool changed = false;

        for (
            int i = 0;
            i < steps.size();
            ++i
        )
        {
            if (!steps.at(i).isObject())
                continue;

            QJsonObject step =
                steps.at(i)
                    .toObject();

            if (
                step.value(
                    "asset_id"
                )
                .toString()
                ==
                assetId
            )
            {
                step["asset_id"] =
                    QString();

                steps.replace(
                    i,
                    step
                );

                changed = true;
            }
        }

        if (changed)
        {
            saveDataSteps(
                fileName,
                steps
            );
        }
    }

    const bool removed =
        m_assetLibrary
            ->deleteAsset(
                assetId,
                true
            );

    if (!removed)
    {
        QMessageBox::warning(
            this,
            "Delete Asset",
            "Asset metadata sudah diproses, tetapi ada image yang tidak dapat dihapus atau asset tidak ditemukan."
        );
    }

    refreshDynamicChoices();
    refreshAssets();
    refreshRoles();
    refreshEvent();
    refreshFindFlow(false);
    refreshFindFlow(true);
    refreshBattleFlow();

    emit assetLibraryReloaded();
}

void ToolsPage::deleteEventRole(
    const QString &role,
    const QString &labelText
)
{
    if (
        !m_assetLibrary
        ||
        m_assetLibrary
            ->assetsForRole(role)
            .isEmpty()
    )
    {
        return;
    }

    const auto answer =
        QMessageBox::question(
            this,
            "Delete Event Step",
            QString(
                "Hapus gambar dan semua variant untuk %1?"
            ).arg(labelText),
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    m_assetLibrary
        ->deleteRoleAssets(
            role,
            true
        );

    refreshDynamicChoices();
    refreshAssets();
    refreshEvent();

    emit assetLibraryReloaded();
}

QJsonArray ToolsPage::defaultFindFlow()
{
    QJsonArray steps;

    auto addRole =
        [&](const QString &role)
    {
        QJsonObject step;
        step["action"] = "CLICK_ROLE";
        step["role"] = role;
        step["asset_id"] = "";
        step["value"] = 1;
        steps.append(step);
    };

    auto addWait =
        [&](double seconds)
    {
        QJsonObject step;
        step["action"] = "WAIT";
        step["role"] = "";
        step["asset_id"] = "";
        step["value"] = seconds;
        steps.append(step);
    };

    addRole("attack");
    addWait(1.0);
    addRole("multiplayer");
    addWait(1.0);
    addRole("start_search");
    addWait(4.0);

    return steps;
}

QJsonArray ToolsPage::defaultRankFlow()
{
    QJsonArray steps =
        defaultFindFlow();

    for (
        int i = 0;
        i < steps.size();
        ++i
    )
    {
        if (!steps.at(i).isObject())
            continue;

        QJsonObject step =
            steps.at(i).toObject();

        if (
            step.value("role")
                .toString()
                .trimmed()
                .toLower()
            ==
            "multiplayer"
        )
        {
            step["role"] =
                "rank_multiplayer";

            steps.replace(
                i,
                step
            );
        }
    }

    return steps;
}

void ToolsPage::addFindFlowStep(
    bool rank
)
{
    QComboBox *actionCombo =
        rank
            ? m_rankAction
            : m_findAction;

    QComboBox *roleCombo =
        rank
            ? m_rankRole
            : m_findRole;

    QComboBox *assetCombo =
        rank
            ? m_rankAsset
            : m_findAsset;

    QLineEdit *valueEntry =
        rank
            ? m_rankValue
            : m_findValue;

    QLineEdit *labelEntry =
        rank
            ? m_rankLabel
            : m_findLabel;

    if (
        !actionCombo
        ||
        !roleCombo
        ||
        !assetCombo
        ||
        !valueEntry
    )
    {
        return;
    }

    const QString action =
        actionCombo
            ->currentText()
            .trimmed()
            .toUpper();

    const QString role =
        selectedRoleId(
            roleCombo
        );

    const QString assetId =
        selectedAssetId(
            assetCombo
        );

    if (
        (
            action == "CLICK_ROLE"
            ||
            action == "WAIT_ROLE"
        )
        &&
        role.isEmpty()
    )
    {
        QMessageBox::warning(
            this,
            rank
                ? "Flow Rank"
                : "Find Enemy Flow",
            QString(
                "Action %1 membutuhkan System Role."
            ).arg(action)
        );

        return;
    }

    if (
        (
            action == "CLICK_ASSET"
            ||
            action == "WAIT_ASSET"
        )
        &&
        assetId.isEmpty()
    )
    {
        QMessageBox::warning(
            this,
            rank
                ? "Flow Rank"
                : "Find Enemy Flow",
            QString(
                "Action %1 membutuhkan Custom Asset."
            ).arg(action)
        );

        return;
    }

    const QString rawValue =
        valueEntry
            ->text()
            .trimmed()
            .isEmpty()
                ? QString("1")
                : valueEntry
                    ->text()
                    .trimmed();

    bool ok = false;

    QJsonValue value;

    if (
        action == "WAIT"
        ||
        action == "WAIT_ROLE"
        ||
        action == "WAIT_ASSET"
    )
    {
        double seconds =
            rawValue.toDouble(&ok);

        if (!ok)
            seconds = 1.0;

        seconds =
            qMax(
                0.1,
                seconds
            );

        value = seconds;
    }
    else
    {
        int count =
            static_cast<int>(
                rawValue
                    .toDouble(&ok)
            );

        if (!ok)
            count = 1;

        count =
            qMax(
                1,
                count
            );

        value = count;
    }

    QJsonObject step;

    step["action"] =
        action;

    step["label"] =
        labelEntry
            ? labelEntry
                ->text()
                .trimmed()
            : QString();

    step["role"] =
        (
            action == "CLICK_ROLE"
            ||
            action == "WAIT_ROLE"
        )
            ? role
            : QString();

    step["asset_id"] =
        (
            action == "CLICK_ASSET"
            ||
            action == "WAIT_ASSET"
        )
            ? assetId
            : QString();

    step["value"] =
        value;

    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    QJsonArray steps =
        loadDataSteps(
            fileName
        );

    if (ScrollStep::isScroll(action) && !configureScrollStep(step)) return;
    steps.append(step);

    if (
        !saveDataSteps(
            fileName,
            steps
        )
    )
    {
        QMessageBox::critical(
            this,
            rank
                ? "Flow Rank"
                : "Find Enemy Flow",
            "Gagal menyimpan flow."
        );

        return;
    }

    if (labelEntry)
        labelEntry->clear();

    refreshFindFlow(
        rank
    );
}

void ToolsPage::clearFindFlow(
    bool rank
)
{
    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    if (
        !saveDataSteps(
            fileName,
            QJsonArray()
        )
    )
    {
        QMessageBox::critical(
            this,
            rank
                ? "Flow Rank"
                : "Flow Biasa",
            "Gagal mengosongkan flow."
        );

        return;
    }

    refreshFindFlow(
        rank
    );
}

void ToolsPage::resetFindFlow(
    bool rank
)
{
    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    const QJsonArray steps =
        rank
            ? defaultRankFlow()
            : defaultFindFlow();

    if (
        !saveDataSteps(
            fileName,
            steps
        )
    )
    {
        QMessageBox::critical(
            this,
            rank
                ? "Flow Rank"
                : "Flow Biasa",
            "Gagal reset flow default."
        );

        return;
    }

    refreshFindFlow(
        rank
    );
}

void ToolsPage::moveFindFlowStep(
    bool rank,
    int index,
    int delta
)
{
    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    QJsonArray steps =
        loadDataSteps(
            fileName
        );

    const int target =
        index + delta;

    if (
        index < 0
        ||
        index >= steps.size()
        ||
        target < 0
        ||
        target >= steps.size()
    )
    {
        return;
    }

    const QJsonValue current =
        steps.at(index);

    const QJsonValue other =
        steps.at(target);

    steps.replace(
        index,
        other
    );

    steps.replace(
        target,
        current
    );

    saveDataSteps(
        fileName,
        steps
    );

    refreshFindFlow(
        rank
    );
}

void ToolsPage::duplicateFindFlowStep(
    bool rank,
    int index
)
{
    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    QJsonArray steps =
        loadDataSteps(
            fileName
        );

    if (
        index < 0
        ||
        index >= steps.size()
    )
    {
        return;
    }

    steps.insert(
        index + 1,
        steps.at(index)
    );

    saveDataSteps(
        fileName,
        steps
    );

    refreshFindFlow(
        rank
    );
}

void ToolsPage::deleteFindFlowStep(
    bool rank,
    int index
)
{
    const QString fileName =
        rank
            ? "rank_enemy_flow.json"
            : "find_enemy_flow.json";

    QJsonArray steps =
        loadDataSteps(
            fileName
        );

    if (
        index < 0
        ||
        index >= steps.size()
    )
    {
        return;
    }

    steps.removeAt(index);

    saveDataSteps(
        fileName,
        steps
    );

    refreshFindFlow(
        rank
    );
}

QJsonArray ToolsPage::effectiveBattleFlow() const
{
    const QJsonArray saved = loadDataSteps("attack_flow.json");
    return saved.isEmpty() ? BattleEngine::defaultAttackFlow() : saved;
}

void ToolsPage::addBattleFlowStep()
{
    if (!m_battleAction || !m_battleAsset || !m_battleValue || !m_battleTarget)
        return;

    const QString action = m_battleAction->currentText().trimmed().toUpper();
    const QString assetId = selectedAssetId(m_battleAsset);
    if ((action == "DEPLOY" || action == "HERO_SKILL" || action == "CLICK_ASSET") && assetId.isEmpty()) {
        QMessageBox::warning(this, "Battle Flow", QString("Action %1 membutuhkan asset.").arg(action));
        return;
    }

    const QString rawValue = m_battleValue->text().trimmed().isEmpty() ? QString("1") : m_battleValue->text().trimmed();
    bool ok = false;
    QJsonValue value;
    if (action == "WAIT" || action == "RETURN_HOME") {
        double seconds = rawValue.toDouble(&ok);
        if (!ok) seconds = 1.0;
        value = seconds;
    } else {
        int count = static_cast<int>(rawValue.toDouble(&ok));
        if (!ok) count = 1;
        value = count;
    }

    QJsonObject step;
    step["action"] = action;
    step["asset_id"] = assetId;
    step["value"] = value;
    step["target_mode"] = m_battleTarget->currentText().trimmed().toUpper().isEmpty()
        ? QString("SIDE") : m_battleTarget->currentText().trimmed().toUpper();

    if (ScrollStep::isScroll(action) && !configureScrollStep(step)) return;
    QJsonArray steps = effectiveBattleFlow();
    if (m_battleEditingStep >= 0 && m_battleEditingStep < steps.size())
        steps.replace(m_battleEditingStep, step);
    else
        steps.append(step);

    if (!saveDataSteps("attack_flow.json", steps)) {
        QMessageBox::critical(this, "Battle Flow", "Gagal menyimpan Battle Flow.");
        return;
    }

    m_battleEditingStep = -1;
    if (m_battleSaveStepButton) m_battleSaveStepButton->setText(UiLanguage::translate(QStringLiteral("TAMBAH LANGKAH")));
    refreshBattleFlow();
}

void ToolsPage::clearBattleFlow()
{
    // CLEAR CUSTOM berarti override sengaja dikosongkan; runtime akan fallback ke legacy.
    resetBattleFlow();
}

void ToolsPage::resetBattleFlow()
{
    if (!saveDataSteps("attack_flow.json", QJsonArray())) {
        QMessageBox::critical(this, "Battle Flow", "Gagal reset Battle Flow.");
        return;
    }
    m_battleEditingStep = -1;
    if (m_battleSaveStepButton) m_battleSaveStepButton->setText(UiLanguage::translate(QStringLiteral("TAMBAH LANGKAH")));
    refreshBattleFlow();
}

void ToolsPage::moveBattleFlowStep(int index, int delta)
{
    QJsonArray steps = effectiveBattleFlow();
    const int target = index + delta;
    if (index < 0 || index >= steps.size() || target < 0 || target >= steps.size()) return;
    const QJsonValue current = steps.at(index);
    steps.replace(index, steps.at(target));
    steps.replace(target, current);
    saveDataSteps("attack_flow.json", steps);
    refreshBattleFlow();
}

void ToolsPage::duplicateBattleFlowStep(int index)
{
    QJsonArray steps = effectiveBattleFlow();
    if (index < 0 || index >= steps.size()) return;
    steps.insert(index + 1, steps.at(index));
    saveDataSteps("attack_flow.json", steps);
    refreshBattleFlow();
}

void ToolsPage::editBattleFlowStep(int index)
{
    if (m_battleEditorToggle) m_battleEditorToggle->setChecked(true);
    const QJsonArray steps = effectiveBattleFlow();
    if (index < 0 || index >= steps.size() || !steps.at(index).isObject()) return;
    const QJsonObject step = steps.at(index).toObject();
    if (ScrollStep::isScroll(step.value("action").toString())) {
        QJsonObject edited = step;
        if (!configureScrollStep(edited)) return;
        QJsonArray updated = steps; updated.replace(index, edited);
        if (!saveDataSteps("attack_flow.json", updated)) QMessageBox::warning(this,"Battle Flow",UiLanguage::translate("Gagal menyimpan flow."));
        refreshBattleFlow(); return;
    }
    const QString action = step.value("action").toString().trimmed().toUpper();
    if (m_battleAction) {
        int pos = m_battleAction->findText(action);
        if (pos < 0) { m_battleAction->addItem(action); pos = m_battleAction->findText(action); }
        m_battleAction->setCurrentIndex(pos);
    }
    if (m_battleAsset) {
        const QString assetId = step.value("asset_id").toString();
        const int pos = m_battleAsset->findData(assetId);
        if (pos >= 0) m_battleAsset->setCurrentIndex(pos);
    }
    if (m_battleValue) m_battleValue->setText(step.value("value").toVariant().toString().isEmpty() ? "1" : step.value("value").toVariant().toString());
    if (m_battleTarget) {
        const int pos = m_battleTarget->findText(step.value("target_mode").toString("SIDE"));
        if (pos >= 0) m_battleTarget->setCurrentIndex(pos);
    }
    m_battleEditingStep = index;
    if (m_battleSaveStepButton) m_battleSaveStepButton->setText(UiLanguage::translate(QStringLiteral("PERBARUI LANGKAH")));
}

void ToolsPage::deleteBattleFlowStep(int index)
{
    QJsonArray steps = effectiveBattleFlow();
    if (index < 0 || index >= steps.size()) return;
    steps.removeAt(index);
    saveDataSteps("attack_flow.json", steps);
    refreshBattleFlow();
}

QJsonObject ToolsPage::loadCustomFlowRoot() const
{
    return CustomFlowStore::load(dataPath("custom_flows.json"));
}

bool ToolsPage::saveCustomFlowRoot(const QJsonObject &root)
{
    QString validationError;
    if (!CustomFlowStore::validateNoCycles(root, &validationError)) {
        QMessageBox::warning(this, "Custom Flow", validationError);
        return false;
    }
    QString error;
    if (!CustomFlowStore::save(dataPath("custom_flows.json"), root, &error)) {
        QMessageBox::critical(this, "Custom Flow", QString("Gagal menyimpan custom flow: %1").arg(error));
        return false;
    }
    emit customFlowsChanged();
    return true;
}

QString ToolsPage::selectedCustomFlowId() const
{
    return m_customFlowSelect ? m_customFlowSelect->currentData().toString().trimmed() : QString();
}

void ToolsPage::createCustomFlow()
{
    QJsonObject root = loadCustomFlowRoot();
    QJsonArray flows = root.value("flows").toArray();
    const QString id = QString("cf_%1").arg(QUuid::createUuid().toString(QUuid::Id128).left(12));
    QJsonObject flow;
    flow["id"] = id;
    flow["name"] = QString("New Flow %1").arg(flows.size() + 1);
    flow["enabled"] = true;
    flow["show_dashboard"] = true;
    flow["trigger_type"] = "MANUAL_ONLY";
    flow["after_flow_id"] = "";
    flow["after_complete"] = "STOP";
    flow["next_flow_id"] = "";
    flow["steps"] = QJsonArray();
    flows.append(flow);
    root["flows"] = flows;
    if (!saveCustomFlowRoot(root)) return;
    refreshCustomFlows();
    if (m_customFlowSelect) {
        const int pos = m_customFlowSelect->findData(id);
        if (pos >= 0) m_customFlowSelect->setCurrentIndex(pos);
    }
}

void ToolsPage::saveCustomFlowMeta()
{
    const QString id = selectedCustomFlowId();
    if (id.isEmpty()) return;
    const QString name = m_customFlowName ? m_customFlowName->text().trimmed() : QString();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "Custom Flow", "Nama flow tidak boleh kosong.");
        return;
    }

    const bool afterFlow = m_customTriggerType && m_customTriggerType->currentData().toString() == "AFTER_FLOW";
    const bool runNext = m_customAfterComplete && m_customAfterComplete->currentData().toString() == "RUN_FLOW";
    if (afterFlow && (!m_customAfterFlow || m_customAfterFlow->currentData().toString().isEmpty())) {
        QMessageBox::warning(this, "Custom Flow", "Pilih flow untuk RUN AFTER.");
        return;
    }
    if (runNext && (!m_customNextFlow || m_customNextFlow->currentData().toString().isEmpty())) {
        QMessageBox::warning(this, "Custom Flow", "Pilih NEXT FLOW untuk AFTER COMPLETE.");
        return;
    }

    QJsonObject root = loadCustomFlowRoot();
    QJsonArray flows = root.value("flows").toArray();
    for (int i = 0; i < flows.size(); ++i) {
        QJsonObject flow = flows.at(i).toObject();
        if (flow.value("id").toString() != id) continue;
        flow["name"] = name;
        flow["show_dashboard"] = m_customDashboardMode && m_customDashboardMode->currentData().toBool();
        flow["enabled"] = true;
        flow["trigger_type"] = (m_customTriggerType && m_customTriggerType->currentData().toString() == "AFTER_FLOW") ? "AFTER_FLOW" : "MANUAL_ONLY";
        flow["after_flow_id"] = m_customAfterFlow ? m_customAfterFlow->currentData().toString() : QString();
        flow["after_complete"] = (m_customAfterComplete && m_customAfterComplete->currentData().toString() == "RUN_FLOW") ? "RUN_FLOW" : "STOP";
        flow["next_flow_id"] = m_customNextFlow ? m_customNextFlow->currentData().toString() : QString();
        flows.replace(i, flow);
        break;
    }
    root["flows"] = flows;
    if (!saveCustomFlowRoot(root)) return;
    refreshCustomFlows();
    const int pos = m_customFlowSelect ? m_customFlowSelect->findData(id) : -1;
    if (pos >= 0) m_customFlowSelect->setCurrentIndex(pos);
}

void ToolsPage::duplicateCustomFlow()
{
    const QString id = selectedCustomFlowId();
    if (id.isEmpty()) return;
    QJsonObject root = loadCustomFlowRoot();
    QJsonArray flows = root.value("flows").toArray();
    QJsonObject source = CustomFlowStore::flowById(root, id);
    if (source.isEmpty()) return;
    const QString newId = QString("cf_%1").arg(QUuid::createUuid().toString(QUuid::Id128).left(12));
    source["id"] = newId;
    source["name"] = source.value("name").toString("Flow") + " Copy";
    source["trigger_type"] = "MANUAL_ONLY";
    source["after_flow_id"] = "";
    flows.append(source);
    root["flows"] = flows;
    if (!saveCustomFlowRoot(root)) return;
    refreshCustomFlows();
    const int pos = m_customFlowSelect ? m_customFlowSelect->findData(newId) : -1;
    if (pos >= 0) m_customFlowSelect->setCurrentIndex(pos);
}

void ToolsPage::deleteCustomFlow()
{
    const QString id = selectedCustomFlowId();
    if (id.isEmpty()) return;
    if (QMessageBox::question(this, "Delete Custom Flow", "Hapus flow ini? Referensi RUN_FLOW / AFTER FLOW ke flow ini juga akan dibersihkan.") != QMessageBox::Yes)
        return;

    QJsonObject root = loadCustomFlowRoot();
    QJsonArray flows = root.value("flows").toArray();
    QJsonArray cleaned;
    for (const QJsonValue &value : flows) {
        QJsonObject flow = value.toObject();
        if (flow.value("id").toString() == id) continue;
        if (flow.value("after_flow_id").toString() == id) {
            flow["trigger_type"] = "MANUAL_ONLY";
            flow["after_flow_id"] = "";
        }
        if (flow.value("next_flow_id").toString() == id) {
            flow["after_complete"] = "STOP";
            flow["next_flow_id"] = "";
        }
        const QJsonArray steps = flow.value("steps").toArray();
        QJsonArray keptSteps;
        for (const QJsonValue &stepValue : steps) {
            const QJsonObject step = stepValue.toObject();
            if (step.value("action").toString().toUpper() == "RUN_FLOW" && step.value("flow_id").toString() == id)
                continue;
            keptSteps.append(step);
        }
        flow["steps"] = keptSteps;
        cleaned.append(flow);
    }
    root["flows"] = cleaned;
    if (!saveCustomFlowRoot(root)) return;
    refreshCustomFlows();
}

void ToolsPage::addOrUpdateCustomFlowStep()
{
    const QString id = selectedCustomFlowId();
    if (id.isEmpty() || !m_customAction) return;
    const QString action = m_customAction->currentText().trimmed().toUpper();
    QJsonObject step;
    step["action"] = action;
    step["value"] = m_customValue ? m_customValue->text().trimmed().toDouble() : 1.0;
    step["skippable"] = m_customStepPolicy ? m_customStepPolicy->currentData().toBool() : false;

    if (action == "CLICK_ROLE" || action == "WAIT_ROLE") {
        const QString role = m_customRole ? m_customRole->currentData().toString() : QString();
        if (role.isEmpty()) { QMessageBox::warning(this, "Custom Flow", "Action ini membutuhkan System Role."); return; }
        step["role"] = role;
    } else if (action == "CLICK_ASSET" || action == "WAIT_ASSET") {
        const QString asset = m_customAsset ? m_customAsset->currentData().toString() : QString();
        if (asset.isEmpty()) { QMessageBox::warning(this, "Custom Flow", "Action ini membutuhkan Custom Asset."); return; }
        step["asset_id"] = asset;
    } else if (action == "RUN_FLOW") {
        const QString target = m_customRunFlowTarget ? m_customRunFlowTarget->currentData().toString() : QString();
        if (target.isEmpty()) { QMessageBox::warning(this, "Custom Flow", "Pilih flow target."); return; }
        step["flow_id"] = target;
    }

    if (ScrollStep::isScroll(action) && !configureScrollStep(step)) return;
    QJsonObject root = loadCustomFlowRoot();
    QJsonArray flows = root.value("flows").toArray();
    for (int i = 0; i < flows.size(); ++i) {
        QJsonObject flow = flows.at(i).toObject();
        if (flow.value("id").toString() != id) continue;
        QJsonArray steps = flow.value("steps").toArray();
        if (m_customEditingStep >= 0 && m_customEditingStep < steps.size())
            steps.replace(m_customEditingStep, step);
        else
            steps.append(step);
        flow["steps"] = steps;
        flows.replace(i, flow);
        break;
    }
    root["flows"] = flows;
    if (!saveCustomFlowRoot(root)) return;
    m_customEditingStep = -1;
    if (m_customStepButton) m_customStepButton->setText(UiLanguage::translate(QStringLiteral("TAMBAH LANGKAH")));
    refreshCustomFlowEditor();
}

void ToolsPage::editCustomFlowStep(int index)
{
    if (m_customEditorToggle) m_customEditorToggle->setChecked(true);
    const QJsonObject flow = CustomFlowStore::flowById(loadCustomFlowRoot(), selectedCustomFlowId());
    const QJsonArray steps = flow.value("steps").toArray();
    if (index < 0 || index >= steps.size()) return;
    const QJsonObject step = steps.at(index).toObject();
    if (ScrollStep::isScroll(step.value("action").toString())) {
        QJsonObject edited = step;
        if (!configureScrollStep(edited)) return;
        QJsonObject root = loadCustomFlowRoot(); QJsonArray flows = root.value("flows").toArray();
        for (int i=0;i<flows.size();++i) {
            QJsonObject current = flows[i].toObject();
            if (current.value("id").toString() != selectedCustomFlowId()) continue;
            QJsonArray updated = current.value("steps").toArray();
            if (index >= updated.size()) return;
            updated.replace(index,edited); current["steps"] = updated; flows.replace(i,current); break;
        }
        root["flows"] = flows; if (saveCustomFlowRoot(root)) refreshCustomFlowEditor(); return;
    }
    const QString action = step.value("action").toString().toUpper();
    if (m_customAction) { const int p = m_customAction->findText(action); if (p >= 0) m_customAction->setCurrentIndex(p); }
    if (m_customRole) { const int p = m_customRole->findData(step.value("role").toString()); if (p >= 0) m_customRole->setCurrentIndex(p); }
    if (m_customAsset) { const int p = m_customAsset->findData(step.value("asset_id").toString()); if (p >= 0) m_customAsset->setCurrentIndex(p); }
    if (m_customValue) m_customValue->setText(step.value("value").toVariant().toString().isEmpty() ? "1" : step.value("value").toVariant().toString());
    if (m_customStepPolicy) {
        // Backward compatibility: sebelum v33 CLICK_ROLE/CLICK_ASSET memang bersifat skip-on-missing.
        const bool legacySkippable = action == "CLICK_ROLE" || action == "CLICK_ASSET";
        const bool skippable = step.contains("skippable") ? step.value("skippable").toBool(false) : legacySkippable;
        const int p = m_customStepPolicy->findData(skippable);
        if (p >= 0) m_customStepPolicy->setCurrentIndex(p);
    }
    if (m_customRunFlowTarget) { const int p = m_customRunFlowTarget->findData(step.value("flow_id").toString()); if (p >= 0) m_customRunFlowTarget->setCurrentIndex(p); }
    m_customEditingStep = index;
    if (m_customStepButton) m_customStepButton->setText(UiLanguage::translate(QStringLiteral("PERBARUI LANGKAH")));
}

void ToolsPage::moveCustomFlowStep(int index, int delta)
{
    const QString id = selectedCustomFlowId(); if (id.isEmpty()) return;
    QJsonObject root = loadCustomFlowRoot(); QJsonArray flows = root.value("flows").toArray();
    for (int i=0;i<flows.size();++i){QJsonObject flow=flows.at(i).toObject();if(flow.value("id").toString()!=id)continue;QJsonArray steps=flow.value("steps").toArray();int target=index+delta;if(index<0||index>=steps.size()||target<0||target>=steps.size())return;QJsonValue a=steps.at(index);steps.replace(index,steps.at(target));steps.replace(target,a);flow["steps"]=steps;flows.replace(i,flow);break;}
    root["flows"]=flows;if(saveCustomFlowRoot(root))refreshCustomFlowEditor();
}

void ToolsPage::duplicateCustomFlowStep(int index)
{
    const QString id=selectedCustomFlowId();if(id.isEmpty())return;QJsonObject root=loadCustomFlowRoot();QJsonArray flows=root.value("flows").toArray();
    for(int i=0;i<flows.size();++i){QJsonObject flow=flows.at(i).toObject();if(flow.value("id").toString()!=id)continue;QJsonArray steps=flow.value("steps").toArray();if(index<0||index>=steps.size())return;steps.insert(index+1,steps.at(index));flow["steps"]=steps;flows.replace(i,flow);break;}
    root["flows"]=flows;if(saveCustomFlowRoot(root))refreshCustomFlowEditor();
}

void ToolsPage::deleteCustomFlowStep(int index)
{
    const QString id=selectedCustomFlowId();if(id.isEmpty())return;QJsonObject root=loadCustomFlowRoot();QJsonArray flows=root.value("flows").toArray();
    for(int i=0;i<flows.size();++i){QJsonObject flow=flows.at(i).toObject();if(flow.value("id").toString()!=id)continue;QJsonArray steps=flow.value("steps").toArray();if(index<0||index>=steps.size())return;steps.removeAt(index);flow["steps"]=steps;flows.replace(i,flow);break;}
    root["flows"]=flows;if(saveCustomFlowRoot(root))refreshCustomFlowEditor();
}

void ToolsPage::testAdbConnection()
{
    if (!m_profileManager)
    {
        QMessageBox::critical(
            this,
            "ADB",
            "ProfileManager belum tersedia."
        );

        return;
    }

    const ConfigData config =
        m_profileManager
            ->loadConfig();

    const QString adb =
        config.adbPath.trimmed();

    const QString device =
        QString(
            "127.0.0.1:%1"
        ).arg(
            config.port
        );

    if (
        adb.isEmpty()
        ||
        !QFileInfo::exists(adb)
    )
    {
        QMessageBox::critical(
            this,
            "ADB",
            QString(
                "adb.exe tidak ditemukan:\n%1"
            ).arg(adb)
        );

        return;
    }

    QProcess connectProcess;

    connectProcess.start(
        adb,
        QStringList{
            "connect",
            device
        }
    );

    if (
        !connectProcess
            .waitForFinished(
                10000
            )
    )
    {
        connectProcess.kill();

        QMessageBox::critical(
            this,
            "ADB",
            "ADB connect timeout."
        );

        return;
    }

    QProcess devicesProcess;

    devicesProcess.start(
        adb,
        QStringList{
            "devices"
        }
    );

    if (
        !devicesProcess
            .waitForFinished(
                10000
            )
    )
    {
        devicesProcess.kill();

        QMessageBox::critical(
            this,
            "ADB",
            "ADB devices timeout."
        );

        return;
    }

    const QString output =
        QString::fromLocal8Bit(
            devicesProcess
                .readAllStandardOutput()
        );

    const bool connected =
        output.contains(
            device
                +
            "\tdevice"
        )
        ||
        output.contains(
            device
                +
            " device"
        );

    if (connected)
    {
        QMessageBox::information(
            this,
            "ADB",
            QString(
                "Connected\n%1"
            ).arg(device)
        );
    }
    else
    {
        QMessageBox::critical(
            this,
            "ADB",
            QString(
                "Offline\n%1\n\n%2"
            )
            .arg(
                device,
                output.trimmed()
            )
        );
    }
}

void ToolsPage::refreshDynamicChoices()
{
    auto fillRoles =
        [&](QComboBox *combo)
    {
        if (!combo)
            return;

        combo->clear();

        combo->addItem(
            "(none)",
            QString()
        );

        for (
            const RoleDef &def :
                systemRoles()
        )
        {
            combo->addItem(
                QString(
                    "%1  [%2]"
                ).arg(
                    def.label,
                    def.role
                ),
                def.role
            );
        }

        if (!m_assetLibrary)
            return;

        QSet<QString> knownRoles;

        for (const RoleDef &def : systemRoles())
            knownRoles.insert(def.role);

        for (const VisualAsset &asset : m_assetLibrary->assets())
        {
            const QString role = asset.role
                .trimmed()
                .toLower();

            if (role.isEmpty() || knownRoles.contains(role))
                continue;

            knownRoles.insert(role);
            combo->addItem(
                QString("%1  [%2]")
                    .arg(asset.name, role),
                role
            );
        }
    };

    fillRoles(
        m_assetRole
    );

    fillRoles(
        m_findRole
    );

    fillRoles(
        m_rankRole
    );

    fillRoles(
        m_customRole
    );

    auto fillAssets =
        [&](QComboBox *combo)
    {
        if (!combo)
            return;

        combo->clear();

        combo->addItem(
            "(none)",
            QString()
        );

        if (!m_assetLibrary)
            return;

        for (
            const VisualAsset &asset :
                m_assetLibrary
                    ->assets()
        )
        {
            combo->addItem(
                QString(
                    "%1  [%2]"
                ).arg(
                    asset.name,
                    asset.id
                ),
                asset.id
            );
        }
    };

    fillAssets(
        m_findAsset
    );

    fillAssets(
        m_rankAsset
    );

    fillAssets(
        m_battleAsset
    );

    fillAssets(
        m_customAsset
    );

    refreshRecoveryChoices();
    refreshCustomFlowTargets();
}

void ToolsPage::refreshAssets()
{
    if(!m_assetTree || !m_assetLibrary)return;
    const QString previous=m_assetTree->currentItem()?m_assetTree->currentItem()->data(0,Qt::UserRole).toString():QString();
    QSignalBlocker blocker(m_assetTree);m_assetTree->clear();
    auto assets=m_assetLibrary->assets();const int total=assets.size();
    const QString query=m_assetSearch->text().trimmed(),wanted=m_assetFilter->currentData().toString();
    assets.erase(std::remove_if(assets.begin(),assets.end(),[&](const VisualAsset &a){
        const QString key=assetCategoryKey(a.category),filter=assetCategoryOrder(key)==6?QStringLiteral("other"):key;
        return (!wanted.isEmpty()&&wanted!=filter)||(!query.isEmpty()&&!(a.name+" "+a.role+" "+a.category).contains(query,Qt::CaseInsensitive));
    }),assets.end());
    std::stable_sort(assets.begin(),assets.end(),[](const VisualAsset &a,const VisualAsset &b){
        const int ca=assetCategoryOrder(a.category),cb=assetCategoryOrder(b.category);
        if(ca!=cb)return ca<cb;
        const int compared=assetCategoryKey(a.category).compare(assetCategoryKey(b.category),Qt::CaseInsensitive);
        return compared?compared<0:a.name.compare(b.name,Qt::CaseInsensitive)<0;
    });
    QTreeWidgetItem *group=nullptr,*selected=nullptr,*first=nullptr;
    QString groupKey;
    for(const auto &a:assets) {
        const QString category=assetCategoryKey(a.category);
        if(!group||category!=groupKey) {
            groupKey=category;group=new QTreeWidgetItem(m_assetTree);
            const int count=std::count_if(assets.begin(),assets.end(),[&](const VisualAsset &item){return assetCategoryKey(item.category)==category;});
            group->setText(0,QStringLiteral("%1 (%2)").arg(assetCategoryTitle(category)).arg(count));
            group->setData(0,Qt::UserRole+1,category);
            QFont font=group->font(0);font.setBold(true);group->setFont(0,font);group->setForeground(0,QColor("#F8DB83"));
            group->setExpanded(!query.isEmpty()||!m_collapsedAssetCategories.contains(category));
        }
        auto *item=new QTreeWidgetItem(group);item->setText(0,a.name);item->setData(0,Qt::UserRole,a.id);
        item->setToolTip(0,a.name+"\n"+a.role);item->setText(1,QString::number((a.imageValue.isEmpty()?0:1)+a.templateValues.size()));
        item->setTextAlignment(1,Qt::AlignCenter);
        QPixmap pixmap(a.imagePath);
        if(!pixmap.isNull())item->setIcon(0,QIcon(pixmap.scaled(23,23,Qt::KeepAspectRatio,Qt::SmoothTransformation)));
        if(!first)first=item;if(a.id==previous)selected=item;
    }
    if(!selected)selected=first;
    if(selected)m_assetTree->setCurrentItem(selected);
    m_assetCount->setText(UiLanguage::translate(QStringLiteral("%1 dari %2 aset")).arg(assets.size()).arg(total));
    showAssetDetails(selected?selected->data(0,Qt::UserRole).toString():QString());
}

void ToolsPage::showAssetDetails(const QString &id)
{
    if(!m_assetRows)return;
    clearVBox(m_assetRows);
    auto *host=new QWidget;auto *layout=new QVBoxLayout(host);
    layout->setContentsMargins(10,10,10,10);layout->setSpacing(8);
    m_assetRows->addWidget(host);m_assetRows->addStretch();
    const auto *found=m_assetLibrary?m_assetLibrary->findById(id):nullptr;
    if(!found) {
        layout->addWidget(TealGold::glyph("target",30),0,Qt::AlignHCenter);
        auto *hint = Studio::label("Pilih aset untuk melihat detail.","HintText",true);
        hint->setAlignment(Qt::AlignCenter);
        layout->addWidget(hint);
        return;
    }
    const VisualAsset asset=*found;
    auto *title = Studio::label({},"TgSection",true);
    title->setProperty("uiLiteral",true);
    TealGold::setShortText(title,asset.name,216);
    layout->addWidget(title);
    auto *preview=new QLabel;preview->setObjectName("AssetDetailPreview");preview->setAlignment(Qt::AlignCenter);preview->setFixedHeight(88);
    QPixmap pixmap(asset.imagePath);
    if(!pixmap.isNull())preview->setPixmap(pixmap.scaled(200,76,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    else preview->setText(QStringLiteral("Gambar belum tersedia."));
    layout->addWidget(preview);
    const auto property=[&](const QString &caption,const QString &value){
        auto *line=new QHBoxLayout;line->setSpacing(6);
        line->addWidget(Studio::label(caption,"TinyCaption"));
        auto *text=Studio::label(value,"MetricValue",true);text->setProperty("uiLiteral",true);text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        text->setAlignment(Qt::AlignRight|Qt::AlignVCenter);line->addWidget(text,1);layout->addLayout(line);
    };
    property(QStringLiteral("KATEGORI"),assetCategoryTitle(asset.category));
    property(QStringLiteral("ROLE"),asset.role.isEmpty()?QStringLiteral("-"):asset.role);
    property(QStringLiteral("Keyakinan"),QString::number(asset.confidence,'f',2));
    property(QStringLiteral("Resolusi"),asset.captureResolution.isEmpty()?QStringLiteral("-"):asset.captureResolution);
    auto *metaLabel=Studio::label(QStringLiteral("%1 template").arg((asset.imageValue.isEmpty()?0:1)+asset.templateValues.size()),"HintText");
    metaLabel->setWordWrap(true);layout->addWidget(metaLabel);
    auto *actions=new QGridLayout;actions->setSpacing(5);actions->setColumnStretch(0,1);actions->setColumnStretch(1,1);
    auto *test=Studio::action(QStringLiteral("TEST"),Studio::Test,"PrimaryButton");
    auto *variant=button(QStringLiteral("Varian baru"));auto *recapture=button(QStringLiteral("Capture ulang"));auto *remove=button(QStringLiteral("DELETE"),"DangerButton");
    remove->setProperty("deleteWholeAsset", true);
    remove->setToolTip(QStringLiteral("Hapus aset beserta semua gambarnya."));
    variant->setToolTip(QStringLiteral("ADD VARIANT"));recapture->setToolTip(QStringLiteral("RECAPTURE"));
    actions->addWidget(variant,1,0);actions->addWidget(recapture,1,1);actions->addWidget(remove,2,0,1,2);layout->addLayout(actions);
    auto *edit = button(QStringLiteral("Edit aset"));
    edit->setObjectName("EditAssetButton");
    edit->setProperty("assetEditAction", true);
    edit->setProperty("canEditIdle", true);
    edit->setEnabled(!m_runtimeRunning);
    edit->setToolTip(QStringLiteral("Ubah nama, kategori, role, dan confidence saat bot berhenti."));
    actions->addWidget(test, 0, 0);
    actions->addWidget(edit, 0, 1);
    connect(edit, &QPushButton::clicked, this, [this, id = asset.id]() { editVisualAsset(id); });
    connect(test,&QPushButton::clicked,this,[this,id=asset.id,name=asset.name](){testVisualAsset(id,name);});
    connect(variant,&QPushButton::clicked,this,[this,id=asset.id,name=asset.name](){addVisualAssetVariant(id,name);});
    connect(recapture,&QPushButton::clicked,this,[this,id=asset.id,name=asset.name](){recaptureVisualAsset(id,name);});
    connect(remove,&QPushButton::clicked,this,[this,id=asset.id,name=asset.name](){deleteVisualAsset(id,name);});

    // Two compact thumbnail columns fit the existing inspector. Extra rows
    // scroll vertically with the details, without widening the application.
    auto *galleryTitle = Studio::label(QStringLiteral("Gambar aset"), "SectionCaption");
    layout->addWidget(galleryTitle);
    layout->addWidget(Studio::label(QStringLiteral("Klik gambar untuk preview."), "HintText", true));
    auto *gallery = new QWidget;
    gallery->setObjectName("AssetImageGallery");
    auto *images = new QGridLayout(gallery);
    images->setContentsMargins(0, 0, 0, 0);
    images->setSpacing(6);
    images->setColumnStretch(0, 1);
    images->setColumnStretch(1, 1);
    layout->addWidget(gallery);
    auto *selection = new QButtonGroup(gallery);
    selection->setExclusive(true);
    QStringList values, paths;
    if (!asset.imageValue.isEmpty()) {
        values << asset.imageValue;
        paths << asset.imagePath;
    }
    for (int i = 0; i < asset.templateValues.size(); ++i) {
        if (values.contains(asset.templateValues.at(i))) continue;
        values << asset.templateValues.at(i);
        paths << asset.templatePaths.value(i);
    }
    const bool canDelete = values.size() > 1;
    for (int i = 0; i < values.size(); ++i) {
        const QString value = values.at(i), path = paths.at(i);
        const bool primary = value == asset.imageValue;
        const int variantNumber = asset.imageValue.isEmpty() ? i + 1 : i;
        auto *tile = card("AssetImageTile");
        tile->setMinimumWidth(0);
        auto *tileLayout = new QVBoxLayout(tile);
        tileLayout->setContentsMargins(4, 4, 4, 4);
        tileLayout->setSpacing(3);
        auto *thumb = new QToolButton;
        thumb->setObjectName("AssetImageThumb");
        thumb->setProperty("imageValue", value);
        thumb->setCheckable(true);
        thumb->setChecked(i == 0);
        thumb->setCursor(Qt::PointingHandCursor);
        thumb->setMinimumWidth(0);
        thumb->setFixedHeight(58);
        thumb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        thumb->setIconSize(QSize(70, 50));
        thumb->setToolTip(value);
        thumb->setProperty("uiLiteral", true);
        const QPixmap image(path);
        if (!image.isNull()) {
            thumb->setIcon(QIcon(image.scaled(70, 50, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        } else {
            thumb->setText(QStringLiteral("?"));
            thumb->setToolTip(UiLanguage::translate(QStringLiteral("Gambar belum tersedia.")) + "\n" + value);
        }
        thumb->setAccessibleName(primary ? QStringLiteral("Utama")
            : UiLanguage::translate(QStringLiteral("Varian %1")).arg(variantNumber));
        selection->addButton(thumb);
        tileLayout->addWidget(thumb);
        auto *caption = new QHBoxLayout;
        caption->setContentsMargins(0, 0, 0, 0);
        caption->setSpacing(2);
        auto *kind = Studio::label(primary ? QStringLiteral("Utama")
            : UiLanguage::translate(QStringLiteral("Varian %1")).arg(variantNumber), "AssetImageCaption", true);
        caption->addWidget(kind, 1);
        auto *deleteImage = Studio::iconAction(Studio::Trash, QStringLiteral("Hapus gambar"), true);
        deleteImage->setProperty("assetImageDelete", true);
        deleteImage->setProperty("imageValue", value);
        deleteImage->setFixedSize(24, 24);
        deleteImage->setEnabled(canDelete);
        if (!canDelete) deleteImage->setToolTip(QStringLiteral("Gambar terakhir. Gunakan Delete aset."));
        caption->addWidget(deleteImage);
        tileLayout->addLayout(caption);
        auto *makePrimary = button(primary ? QStringLiteral("Utama") : QStringLiteral("Jadikan utama"));
        makePrimary->setObjectName("SetPrimaryImageButton");
        makePrimary->setProperty("imageValue", value);
        makePrimary->setProperty("assetEditAction", true);
        makePrimary->setProperty("canEditIdle", !primary && !image.isNull());
        makePrimary->setEnabled(!m_runtimeRunning && !primary && !image.isNull());
        makePrimary->setMinimumWidth(0);
        tileLayout->addWidget(makePrimary);
        if (asset.usesVariantPriority()) {
            auto *priority = button(QString("Priority: %1").arg(asset.priorityForImage(value)));
            priority->setObjectName("BattlePopupVariantPriority");
            priority->setProperty("uiLiteral", true);
            priority->setProperty("assetEditAction", true);
            priority->setProperty("canEditIdle", true);
            priority->setEnabled(!m_runtimeRunning);
            priority->setToolTip("1 = highest priority. Equal priority uses highest confidence.");
            priority->setMinimumWidth(0);
            tileLayout->addWidget(priority);
            connect(priority, &QPushButton::clicked, this, [this, id = asset.id, value]() {
                if (m_runtimeRunning || !m_assetLibrary) return;
                const auto *current = m_assetLibrary->findById(id);
                if (!current || !current->usesVariantPriority()) return;
                bool ok = false;
                const int selected = QInputDialog::getInt(this, "Battle Popup Priority",
                    "Priority (1 = highest, 99 = lowest):", current->priorityForImage(value), 1, 99, 1, &ok);
                if (!ok || m_runtimeRunning) return;
                QString error;
                if (!m_assetLibrary->setVariantPriority(id, value, selected, &error)) {
                    QMessageBox::warning(this, "Battle Popup Priority", error);
                    return;
                }
                refreshAssets();
                emit assetLibraryReloaded();
            });
        }
        connect(makePrimary, &QPushButton::clicked, this, [this, id = asset.id, value]() {
            makePrimaryAssetImage(id, value);
        });
        images->addWidget(tile, i / 2, i % 2);
        connect(thumb, &QToolButton::clicked, preview, [preview, path]() {
            const QPixmap selected(path);
            preview->clear();
            if (!selected.isNull())
                preview->setPixmap(selected.scaled(170, 68, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            else preview->setText(UiLanguage::translate(QStringLiteral("Gambar belum tersedia.")));
        });
        connect(deleteImage, &QPushButton::clicked, this,
            [this, id = asset.id, name = asset.name, value, primary]() {
                deleteVisualAssetImage(id, name, value, primary);
            });
    }
}

void ToolsPage::refreshRoles()
{
    clearGrid(
        m_roleGrid
    );

    if (
        !m_roleGrid
        ||
        !m_assetLibrary
    )
    {
        return;
    }

    const QList<RoleDef> defs =
        systemRoles();

    for (
        int i = 0;
        i < defs.size();
        ++i
    )
    {
        const RoleDef def =
            defs.at(i);

        const QList<VisualAsset> assets =
            m_assetLibrary
                ->assetsForRole(
                    def.role
                );

        auto *roleCard =
            card("MiniCard");

        auto *layout =
            new QVBoxLayout(
                roleCard
            );

        layout->setContentsMargins(
            8, 7, 8, 7
        );

        layout->setSpacing(4);

        layout->addWidget(
            label(
                def.label,
                "RoleTitle"
            )
        );

        QString status;
        const bool hasAssets =
            !assets.isEmpty();

        if (hasAssets)
        {
            status =
                QString(
                    "%1 • READY • %2 template"
                ).arg(
                    def.role
                )
                 .arg(
                     assets.size()
                 );
        }
        else if (
            def.battleExitAlternative
        )
        {
            bool otherReady = false;

            for (
                const QString &other :
                {
                    QString("end_battle"),
                    QString("surrender")
                }
            )
            {
                if (
                    other != def.role
                    &&
                    !m_assetLibrary
                        ->assetsForRole(
                            other
                        )
                        .isEmpty()
                )
                {
                    otherReady = true;
                    break;
                }
            }

            status =
                otherReady
                    ? QString(
                        "%1 • ALTERNATIVE • OTHER READY"
                    ).arg(def.role)
                    : QString(
                        "%1 • ONE OF TWO REQUIRED • MISSING"
                    ).arg(def.role);
        }
        else if (def.required)
        {
            status =
                QString(
                    "%1 • REQUIRED • MISSING"
                ).arg(
                    def.role
                );
        }
        else
        {
            status =
                QString(
                    "%1 • OPTIONAL • MISSING"
                ).arg(
                    def.role
                );
        }

        auto *statusLabel =
            label(
                status,
                hasAssets
                    ? "RoleReady"
                    : (
                        def.required
                        || (
                            def.battleExitAlternative
                            &&
                            status.contains(
                                "MISSING"
                            )
                        )
                            ? "RoleMissing"
                            : "RoleOptional"
                    )
            );

        layout->addWidget(
            statusLabel
        );
        statusLabel->setWordWrap(true);
        statusLabel->setMinimumWidth(0);

        auto *controls =
            new QHBoxLayout;

        controls->setSpacing(5);

        controls->addWidget(
            label(
                "Keyakinan",
                "TinyCaption"
            )
        );

        double confidence = 0.80;

        if (hasAssets)
            confidence =
                assets.first()
                    .confidence;

        auto *conf =
            new QLineEdit(
                QString::number(
                    confidence,
                    'f',
                    2
                )
            );

        conf->setAlignment(
            Qt::AlignCenter
        );

        conf->setFixedWidth(
            54
        );

        auto *save = Studio::iconAction(Studio::Save, QStringLiteral("Simpan confidence"));

        auto *capture =
            button(
                hasAssets
                    ? "ADD VARIANT"
                    : "CAPTURE",
                hasAssets
                    ? "SmallButton"
                    : "GoldSoftButton"
            );

        controls->addWidget(conf);
        controls->addWidget(save);
        controls->addStretch();
        controls->addWidget(capture);

        layout->addLayout(controls);

        connect(
            save,
            &QPushButton::clicked,
            this,
            [this, role = def.role, conf]()
            {
                saveRoleConfidence(
                    role,
                    conf
                );
            }
        );

        connect(
            capture,
            &QPushButton::clicked,
            this,
            [this, role = def.role, name = def.label, category = def.category, conf, hasAssets]()
            {
                captureSystemRole(
                    role,
                    name,
                    category,
                    conf,
                    hasAssets
                );
            }
        );

        const auto rc =
            std::div(
                i,
                2
            );

        m_roleGrid->addWidget(
            roleCard,
            rc.quot,
            rc.rem
        );
    }
}


QJsonObject ToolsPage::loadBattlePopupRoot() const
{
    return BattlePopupStore::load(
        dataPath(
            "battle_popup_watchers.json"
        )
    );
}

bool ToolsPage::saveBattlePopupRoot(
    const QJsonObject &root
)
{
    QString error;

    if (
        !BattlePopupStore::save(
            dataPath(
                "battle_popup_watchers.json"
            ),
            root,
            &error
        )
    )
    {
        QMessageBox::critical(
            this,
            "Battle Popup Watcher",
            error.isEmpty()
                ? "Gagal menyimpan Battle Popup Watcher."
                : error
        );

        return false;
    }

    return true;
}

void ToolsPage::createBattlePopup()
{
    bool ok = false;

    const QString name =
        QInputDialog::getText(
            this,
            "New Battle Popup",
            "Nama popup:",
            QLineEdit::Normal,
            "Battle Popup",
            &ok
        )
        .trimmed();

    if (
        !ok
        ||
        name.isEmpty()
    )
    {
        return;
    }

    QJsonObject root =
        loadBattlePopupRoot();

    QJsonArray watchers =
        BattlePopupStore::watchers(
            root
        );

    const QString id =
        QString(
            "bp_%1"
        )
        .arg(
            QUuid::createUuid()
                .toString(
                    QUuid::Id128
                )
                .left(12)
        );

    QJsonObject watcher;

    watcher["id"] =
        id;

    watcher["name"] =
        name;

    watcher["role"] =
        QString(
            "battle_popup_%1"
        )
        .arg(id);

    watcher["enabled"] =
        true;

    watcher["after_click_wait"] =
        0.65;

    watcher["cooldown"] =
        2.0;

    watchers.append(
        watcher
    );

    root["version"] =
        1;

    root["watchers"] =
        watchers;

    if (
        !root.contains(
            "enabled"
        )
    )
    {
        root["enabled"] =
            true;
    }

    if (
        saveBattlePopupRoot(
            root
        )
    )
    {
        refreshBattlePopups();
    }
}

void ToolsPage::saveBattlePopup(
    const QString &watcherId,
    QLineEdit *nameEntry,
    QComboBox *enabledCombo,
    QLineEdit *confidenceEntry,
    QLineEdit *waitEntry,
    QLineEdit *cooldownEntry
)
{
    QJsonObject root =
        loadBattlePopupRoot();

    QJsonArray watchers =
        BattlePopupStore::watchers(
            root
        );

    bool found = false;
    QString role;

    for (
        int i = 0;
        i < watchers.size();
        ++i
    )
    {
        if (
            !watchers
                .at(i)
                .isObject()
        )
        {
            continue;
        }

        QJsonObject watcher =
            watchers
                .at(i)
                .toObject();

        if (
            watcher
                .value("id")
                .toString()
            !=
            watcherId
        )
        {
            continue;
        }

        QString name =
            nameEntry
                ? nameEntry
                    ->text()
                    .trimmed()
                : watcher
                    .value("name")
                    .toString();

        if (name.isEmpty())
            name = "Battle Popup";

        bool waitOk = false;
        bool cooldownOk = false;

        double wait =
            waitEntry
                ? waitEntry
                    ->text()
                    .trimmed()
                    .toDouble(
                        &waitOk
                    )
                : 0.65;

        double cooldown =
            cooldownEntry
                ? cooldownEntry
                    ->text()
                    .trimmed()
                    .toDouble(
                        &cooldownOk
                    )
                : 2.0;

        if (!waitOk)
            wait = 0.65;

        if (!cooldownOk)
            cooldown = 2.0;

        wait =
            qBound(
                0.0,
                wait,
                10.0
            );

        cooldown =
            qBound(
                0.0,
                cooldown,
                60.0
            );

        watcher["name"] =
            name;

        watcher["enabled"] =
            enabledCombo
                ? enabledCombo
                    ->currentData()
                    .toBool()
                : true;

        watcher["after_click_wait"] =
            wait;

        watcher["cooldown"] =
            cooldown;

        role =
            watcher
                .value("role")
                .toString();

        watchers[i] =
            watcher;

        found = true;
        break;
    }

    if (!found)
        return;

    root["watchers"] =
        watchers;

    if (
        !saveBattlePopupRoot(
            root
        )
    )
    {
        return;
    }

    if (
        m_assetLibrary
        &&
        !role.isEmpty()
        &&
        !m_assetLibrary
            ->assetsForRole(
                role
            )
            .isEmpty()
    )
    {
        m_assetLibrary
            ->updateRoleConfidence(
                role,
                parsedConfidence(
                    confidenceEntry,
                    0.80
                )
            );
    }

    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::deleteBattlePopup(
    const QString &watcherId,
    const QString &role,
    const QString &name
)
{
    const auto answer =
        QMessageBox::question(
            this,
            "Delete Battle Popup",
            QString(
                "Hapus watcher '%1' beserta gambar/variant-nya?"
            )
            .arg(name),
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (
        answer
        !=
        QMessageBox::Yes
    )
    {
        return;
    }

    QJsonObject root =
        loadBattlePopupRoot();

    const QJsonArray current =
        BattlePopupStore::watchers(
            root
        );

    QJsonArray kept;

    for (
        const QJsonValue &value
        :
        current
    )
    {
        if (
            !value.isObject()
            ||
            value
                .toObject()
                .value("id")
                .toString()
            !=
            watcherId
        )
        {
            kept.append(
                value
            );
        }
    }

    root["watchers"] =
        kept;

    if (
        !saveBattlePopupRoot(
            root
        )
    )
    {
        return;
    }

    if (
        m_assetLibrary
        &&
        !role.isEmpty()
    )
    {
        m_assetLibrary
            ->deleteRoleAssets(
                role,
                true
            );
    }

    refreshAll();
    emit assetLibraryReloaded();
}

void ToolsPage::refreshBattlePopups()
{
    clearVBox(
        m_battlePopupRows
    );

    if (
        !m_battlePopupRows
        ||
        !m_assetLibrary
    )
    {
        return;
    }

    const QJsonObject root =
        loadBattlePopupRoot();

    const QJsonArray watchers =
        BattlePopupStore::watchers(
            root
        );

    for (
        const QJsonValue &value
        :
        watchers
    )
    {
        if (!value.isObject())
            continue;

        const QJsonObject watcher =
            value.toObject();

        const QString id =
            watcher
                .value("id")
                .toString();

        const QString role =
            watcher
                .value("role")
                .toString();

        const QString name =
            watcher
                .value("name")
                .toString(
                    "Battle Popup"
                );

        const QList<VisualAsset> assets =
            m_assetLibrary
                ->assetsForRole(
                    role
                );

        auto *row =
            card(
                "MiniCard"
            );

        auto *rowLayout =
            new QVBoxLayout(
                row
            );

        rowLayout->setContentsMargins(
            8, 7, 8, 7
        );

        rowLayout->setSpacing(
            6
        );

        auto *head =
            new QHBoxLayout;

        auto *nameEntry =
            new QLineEdit(
                name
            );

        nameEntry->setPlaceholderText(
            "Nama popup"
        );

        head->addWidget(
            nameEntry,
            1
        );

        head->addWidget(
            label(
                assets.isEmpty()
                    ? "belum ada gambar"
                    : QString(
                        "%1 template"
                    )
                    .arg(
                        assets.size()
                    ),
                assets.isEmpty()
                    ? "RoleOptional"
                    : "RoleReady"
            )
        );

        rowLayout->addLayout(
            head
        );

        auto *settings =
            new QHBoxLayout;

        settings->setSpacing(
            5
        );

        settings->addWidget(
            label(
                "STATUS",
                "TinyCaption"
            )
        );

        auto *enabled =
            new ScrollSafeComboBox;

        enabled->addItem(
            "ON",
            true
        );

        enabled->addItem(
            "OFF",
            false
        );

        enabled->setFixedWidth(
            70
        );

        enabled->setCurrentIndex(
            watcher
                .value("enabled")
                .toBool(true)
                ? 0
                : 1
        );

        settings->addWidget(
            enabled
        );

        settings->addWidget(
            label(
                "CONF",
                "TinyCaption"
            )
        );

        double confidence =
            assets.isEmpty()
                ? 0.80
                : assets
                    .first()
                    .confidence;

        auto *conf =
            new QLineEdit(
                QString::number(
                    confidence,
                    'f',
                    2
                )
            );

        conf->setFixedWidth(
            52
        );

        conf->setAlignment(
            Qt::AlignCenter
        );

        settings->addWidget(
            conf
        );

        settings->addWidget(
            label(
                "WAIT",
                "TinyCaption"
            )
        );

        auto *wait =
            new QLineEdit(
                QString::number(
                    watcher
                        .value(
                            "after_click_wait"
                        )
                        .toDouble(
                            0.65
                        ),
                    'f',
                    2
                )
            );

        wait->setFixedWidth(
            52
        );

        wait->setAlignment(
            Qt::AlignCenter
        );

        settings->addWidget(
            wait
        );

        settings->addWidget(
            label(
                "COOLDOWN",
                "TinyCaption"
            )
        );

        auto *cooldown =
            new QLineEdit(
                QString::number(
                    watcher
                        .value(
                            "cooldown"
                        )
                        .toDouble(
                            2.0
                        ),
                    'f',
                    1
                )
            );

        cooldown->setFixedWidth(
            52
        );

        cooldown->setAlignment(
            Qt::AlignCenter
        );

        settings->addWidget(
            cooldown
        );

        auto *save =
            button(
                "SAVE"
            );

        settings->addWidget(
            save
        );

        rowLayout->addLayout(
            settings
        );

        auto *actions =
            new QHBoxLayout;

        actions->setSpacing(
            5
        );

        if (assets.isEmpty())
        {
            auto *capture =
                button(
                    "CAPTURE",
                    "GoldSoftButton"
                );

            actions->addWidget(
                capture
            );

            connect(
                capture,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry,
                    conf
                ]()
                {
                    captureEventRole(
                        role,
                        nameEntry
                            ->text()
                            .trimmed(),
                        conf,
                        false
                    );
                }
            );
        }
        else
        {
            auto *replace =
                button(
                    "REPLACE",
                    "GoldSoftButton"
                );

            auto *variant =
                button(
                    "VARIANT"
                );

            auto *test =
                button(
                    "TEST"
                );

            actions->addWidget(
                replace
            );

            actions->addWidget(
                variant
            );

            actions->addWidget(
                test
            );

            connect(
                replace,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry,
                    conf
                ]()
                {
                    captureEventRole(
                        role,
                        nameEntry
                            ->text()
                            .trimmed(),
                        conf,
                        true
                    );
                }
            );

            connect(
                variant,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry
                ]()
                {
                    addEventVariant(
                        role,
                        nameEntry
                            ->text()
                            .trimmed()
                    );
                }
            );

            connect(
                test,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry
                ]()
                {
                    testEventRole(
                        role,
                        nameEntry
                            ->text()
                            .trimmed()
                    );
                }
            );
        }

        actions->addStretch();

        auto *remove =
            button(
                "DELETE",
                "DangerButton"
            );

        actions->addWidget(
            remove
        );

        rowLayout->addLayout(
            actions
        );

        connect(
            save,
            &QPushButton::clicked,
            this,
            [
                this,
                id,
                nameEntry,
                enabled,
                conf,
                wait,
                cooldown
            ]()
            {
                saveBattlePopup(
                    id,
                    nameEntry,
                    enabled,
                    conf,
                    wait,
                    cooldown
                );
            }
        );

        connect(
            remove,
            &QPushButton::clicked,
            this,
            [
                this,
                id,
                role,
                nameEntry
            ]()
            {
                deleteBattlePopup(
                    id,
                    role,
                    nameEntry
                        ->text()
                        .trimmed()
                );
            }
        );

        m_battlePopupRows
            ->addWidget(
                row
            );
    }

    if (
        watchers.isEmpty()
    )
    {
        auto *empty =
            label(
                "Belum ada Battle Popup. Klik + ADD POPUP, capture gambarnya, lalu watcher akan memantaunya selama battle.",
                "HintText"
            );

        empty->setAlignment(
            Qt::AlignCenter
        );

        empty->setWordWrap(
            true
        );

        m_battlePopupRows
            ->addWidget(
                empty
            );
    }

    m_battlePopupRows
        ->addStretch();
}

QJsonObject ToolsPage::loadRecoveryRoot() const
{
    return RecoveryButtonStore::load(
        dataPath(
            "recovery_buttons.json"
        )
    );
}

bool ToolsPage::saveRecoveryRoot(
    const QJsonObject &root
)
{
    QString error;

    if (
        !RecoveryButtonStore::save(
            dataPath(
                "recovery_buttons.json"
            ),
            root,
            &error
        )
    )
    {
        QMessageBox::critical(
            this,
            "Recovery Buttons",
            error.isEmpty()
                ? "Gagal menyimpan Recovery Buttons."
                : error
        );

        return false;
    }

    return true;
}

void ToolsPage::refreshRecoveryChoices()
{
    if (!m_recoveryRole)
        return;

    const QString currentRole =
        selectedRoleId(
            m_recoveryRole
        );

    const QJsonArray configured =
        RecoveryButtonStore::buttons(
            loadRecoveryRoot()
        );

    QSet<QString> usedRoles;

    for (const QJsonValue &value : configured)
    {
        if (!value.isObject())
            continue;

        const QString role = value.toObject()
            .value("role")
            .toString()
            .trimmed()
            .toLower();

        if (!role.isEmpty())
            usedRoles.insert(role);
    }

    m_recoveryRole->clear();

    QSet<QString> addedRoles;

    const auto addChoice =
        [this, &usedRoles, &addedRoles](
            const QString &roleValue,
            const QString &nameValue
        )
    {
        const QString role =
            roleValue
                .trimmed()
                .toLower();

        if (
            role.isEmpty()
            ||
            usedRoles.contains(role)
            ||
            addedRoles.contains(role)
        )
        {
            return;
        }

        addedRoles.insert(role);
        m_recoveryRole->addItem(
            QString("%1  [%2]")
                .arg(
                    nameValue.trimmed().isEmpty()
                        ? role
                        : nameValue.trimmed(),
                    role
                ),
            role
        );
    };

    for (const RoleDef &def : systemRoles())
        addChoice(def.role, def.label);

    if (m_assetLibrary)
    {
        for (const VisualAsset &asset : m_assetLibrary->assets())
            addChoice(asset.role, asset.name);
    }

    const int previousIndex =
        m_recoveryRole
            ->findData(
                currentRole
            );

    if (previousIndex >= 0)
    {
        m_recoveryRole
            ->setCurrentIndex(
                previousIndex
            );
    }
    else if (m_recoveryRole->count() > 0)
    {
        m_recoveryRole->setCurrentIndex(0);
    }
    else
    {
        m_recoveryRole->setEditText(QString());
    }

    if (m_recoveryRole->lineEdit())
    {
        m_recoveryRole
            ->lineEdit()
            ->setPlaceholderText(
                "Pilih atau ketik role baru"
            );
    }
}

void ToolsPage::addRecoveryButton()
{
    const QString role =
        selectedRoleId(
            m_recoveryRole
        );

    if (role.isEmpty())
    {
        QMessageBox::warning(
            this,
            "Recovery Buttons",
            "Role tombol wajib diisi."
        );
        return;
    }

    QJsonObject root =
        loadRecoveryRoot();

    QJsonArray buttons =
        RecoveryButtonStore::buttons(
            root
        );

    for (const QJsonValue &value : buttons)
    {
        if (
            value.isObject()
            &&
            value.toObject()
                .value("role")
                .toString()
                .trimmed()
                .toLower()
            ==
            role
        )
        {
            QMessageBox::warning(
                this,
                "Recovery Buttons",
                "Role tersebut sudah ada di daftar recovery."
            );
            return;
        }
    }

    QJsonObject item;

    const QJsonArray defaults =
        RecoveryButtonStore::buttons(
            RecoveryButtonStore::defaultRoot()
        );

    for (const QJsonValue &value : defaults)
    {
        if (
            value.isObject()
            &&
            value.toObject()
                .value("role")
                .toString()
            ==
            role
        )
        {
            item = value.toObject();
            break;
        }
    }

    if (item.isEmpty())
    {
        item["role"] = role;
        item["name"] = role;
        item["enabled"] = true;
        item["wait_seconds"] = 2.0;
        item["click_count"] = 1;
    }

    const QString requestedName =
        m_recoveryName
            ? m_recoveryName
                ->text()
                .trimmed()
            : QString();

    if (!requestedName.isEmpty())
    {
        item["name"] =
            requestedName;
    }
    else if (item.value("name").toString() == role)
    {
        for (const RoleDef &def : systemRoles())
        {
            if (def.role == role)
            {
                item["name"] = def.label;
                break;
            }
        }

        if (
            item.value("name").toString() == role
            &&
            m_assetLibrary
        )
        {
            const QList<VisualAsset> roleAssets =
                m_assetLibrary
                    ->assetsForRole(
                        role
                    );

            if (!roleAssets.isEmpty())
                item["name"] = roleAssets.first().name;
        }
    }

    buttons.append(item);
    root["version"] = 1;
    root["buttons"] = buttons;

    if (!saveRecoveryRoot(root))
        return;

    if (m_recoveryName)
        m_recoveryName->clear();

    refreshRecoveryChoices();
    refreshRecoveryButtons();
}

void ToolsPage::saveRecoveryButton(
    const QString &role,
    QLineEdit *nameEntry,
    QComboBox *enabledCombo,
    QLineEdit *confidenceEntry,
    QLineEdit *waitEntry,
    QComboBox *clickCombo
)
{
    QJsonObject root =
        loadRecoveryRoot();

    QJsonArray buttons =
        RecoveryButtonStore::buttons(
            root
        );

    bool found = false;

    for (int index = 0; index < buttons.size(); ++index)
    {
        if (!buttons.at(index).isObject())
            continue;

        QJsonObject item =
            buttons.at(index)
                .toObject();

        if (
            item.value("role")
                .toString()
            !=
            role
        )
        {
            continue;
        }

        QString name =
            nameEntry
                ? nameEntry
                    ->text()
                    .trimmed()
                : item.value("name")
                    .toString();

        if (name.isEmpty())
            name = role;

        bool waitOk = false;
        double waitSeconds =
            waitEntry
                ? waitEntry
                    ->text()
                    .trimmed()
                    .toDouble(
                        &waitOk
                    )
                : item.value("wait_seconds")
                    .toDouble(2.0);

        if (!waitOk && waitEntry)
            waitSeconds = 2.0;

        item["name"] = name;
        item["enabled"] =
            enabledCombo
                ? enabledCombo
                    ->currentData()
                    .toBool()
                : true;
        item["wait_seconds"] =
            qBound(
                0.0,
                waitSeconds,
                60.0
            );
        item["click_count"] =
            qBound(
                1,
                clickCombo
                    ? clickCombo
                        ->currentData()
                        .toInt()
                    : 1,
                3
            );

        buttons[index] = item;
        found = true;
        break;
    }

    if (!found)
        return;

    root["buttons"] = buttons;

    if (!saveRecoveryRoot(root))
        return;

    if (
        m_assetLibrary
        &&
        !m_assetLibrary
            ->assetsForRole(
                role
            )
            .isEmpty()
    )
    {
        m_assetLibrary
            ->updateRoleConfidence(
                role,
                parsedConfidence(
                    confidenceEntry,
                    0.80
                )
            );
    }

    refreshAssets();
    refreshRoles();
    refreshEvent();
    refreshRecoveryButtons();
    emit assetLibraryReloaded();
}

void ToolsPage::moveRecoveryButton(
    const QString &role,
    int delta
)
{
    QJsonObject root =
        loadRecoveryRoot();

    QJsonArray buttons =
        RecoveryButtonStore::buttons(
            root
        );

    int current = -1;

    for (int index = 0; index < buttons.size(); ++index)
    {
        if (
            buttons.at(index).isObject()
            &&
            buttons.at(index)
                .toObject()
                .value("role")
                .toString()
            ==
            role
        )
        {
            current = index;
            break;
        }
    }

    const int target =
        current + delta;

    if (
        current < 0
        ||
        target < 0
        ||
        target >= buttons.size()
    )
    {
        return;
    }

    const QJsonValue moving =
        buttons.at(current);

    buttons.removeAt(current);
    buttons.insert(target, moving);
    root["buttons"] = buttons;

    if (!saveRecoveryRoot(root))
        return;

    refreshRecoveryButtons();
}

void ToolsPage::deleteRecoveryButton(
    const QString &role,
    const QString &name
)
{
    const auto answer =
        QMessageBox::question(
            this,
            "Hapus Tombol Recovery",
            QString(
                "Hapus '%1' dari recovery?\n\nGambar role tetap disimpan dan tidak dihapus."
            )
            .arg(name),
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    QJsonObject root =
        loadRecoveryRoot();

    const QJsonArray current =
        RecoveryButtonStore::buttons(
            root
        );

    QJsonArray kept;

    for (const QJsonValue &value : current)
    {
        if (
            !value.isObject()
            ||
            value.toObject()
                .value("role")
                .toString()
            !=
            role
        )
        {
            kept.append(value);
        }
    }

    root["buttons"] = kept;

    if (!saveRecoveryRoot(root))
        return;

    refreshRecoveryChoices();
    refreshRecoveryButtons();
}

void ToolsPage::resetRecoveryButtons()
{
    const auto answer =
        QMessageBox::question(
            this,
            "Reset Recovery Buttons",
            "Kembalikan daftar, urutan, jeda, dan jumlah klik ke default?",
            QMessageBox::Yes
                |
            QMessageBox::No,
            QMessageBox::No
        );

    if (answer != QMessageBox::Yes)
        return;

    if (
        !saveRecoveryRoot(
            RecoveryButtonStore::defaultRoot()
        )
    )
    {
        return;
    }

    refreshRecoveryChoices();
    refreshRecoveryButtons();
}

void ToolsPage::refreshRecoveryButtons()
{
    clearVBox(
        m_recoveryRows
    );

    if (
        !m_recoveryRows
        ||
        !m_assetLibrary
    )
    {
        return;
    }

    const QJsonArray buttons =
        RecoveryButtonStore::buttons(
            loadRecoveryRoot()
        );

    for (int index = 0; index < buttons.size(); ++index)
    {
        if (!buttons.at(index).isObject())
            continue;

        const QJsonObject item =
            buttons.at(index)
                .toObject();

        const QString role =
            item.value("role")
                .toString();

        const QString name =
            item.value("name")
                .toString(role);

        const QList<VisualAsset> assets =
            m_assetLibrary
                ->assetsForRole(
                    role
                );

        auto *row =
            card("MiniCard");

        auto *rowLayout =
            new QVBoxLayout(row);

        rowLayout->setContentsMargins(
            8, 7, 8, 7
        );

        rowLayout->setSpacing(6);

        auto *head =
            new QHBoxLayout;

        auto *number =
            label(
                QString("%1")
                    .arg(
                        index + 1,
                        2,
                        10,
                        QLatin1Char('0')
                    ),
                "FlowNumber"
            );

        auto *nameEntry =
            new QLineEdit(name);

        nameEntry->setPlaceholderText(
            "Nama tombol recovery"
        );

        head->addWidget(number);
        head->addWidget(nameEntry, 1);
        head->addWidget(
            label(
                QString("ROLE · %1").arg(role),
                "TinyCaption"
            )
        );
        head->addWidget(
            label(
                assets.isEmpty()
                    ? "belum ada gambar"
                    : QString("%1 template")
                        .arg(assets.size()),
                assets.isEmpty()
                    ? "RoleOptional"
                    : "RoleReady"
            )
        );

        rowLayout->addLayout(head);

        auto *settings =
            new QHBoxLayout;

        settings->setSpacing(5);

        settings->addWidget(
            label("STATUS", "TinyCaption")
        );

        auto *enabled =
            new ScrollSafeComboBox;

        enabled->addItem("ON", true);
        enabled->addItem("OFF", false);
        enabled->setFixedWidth(70);
        enabled->setCurrentIndex(
            item.value("enabled")
                .toBool(true)
                ? 0
                : 1
        );

        settings->addWidget(enabled);
        settings->addWidget(
            label("CONF", "TinyCaption")
        );

        const double confidence =
            assets.isEmpty()
                ? 0.80
                : assets.first()
                    .confidence;

        auto *confidenceEntry =
            new QLineEdit(
                QString::number(
                    confidence,
                    'f',
                    2
                )
            );

        confidenceEntry->setFixedWidth(52);
        confidenceEntry->setAlignment(
            Qt::AlignCenter
        );

        settings->addWidget(confidenceEntry);
        settings->addWidget(
            label("WAIT", "TinyCaption")
        );

        auto *waitEntry =
            new QLineEdit(
                QString::number(
                    item.value("wait_seconds")
                        .toDouble(2.0),
                    'f',
                    1
                )
            );

        waitEntry->setFixedWidth(52);
        waitEntry->setAlignment(
            Qt::AlignCenter
        );

        settings->addWidget(waitEntry);
        settings->addWidget(
            label("KLIK", "TinyCaption")
        );

        auto *clickCombo =
            new ScrollSafeComboBox;

        clickCombo->addItem("1x", 1);
        clickCombo->addItem("2x", 2);
        clickCombo->addItem("3x", 3);
        clickCombo->setFixedWidth(66);

        const int clickIndex =
            clickCombo->findData(
                item.value("click_count")
                    .toInt(1)
            );

        clickCombo->setCurrentIndex(
            clickIndex >= 0
                ? clickIndex
                : 0
        );

        settings->addWidget(clickCombo);

        auto *save =
            button("SAVE");

        settings->addWidget(save);
        settings->addStretch();

        auto *up =
            button("↑");

        auto *down =
            button("↓");

        up->setFixedWidth(30);
        down->setFixedWidth(30);
        up->setEnabled(index > 0);
        down->setEnabled(index + 1 < buttons.size());

        // Keep row ordering next to the row name, leaving the fields enough width.
        head->addWidget(up);
        head->addWidget(down);

        rowLayout->addLayout(settings);

        auto *actions =
            new QHBoxLayout;

        actions->setSpacing(5);

        if (assets.isEmpty())
        {
            auto *capture =
                button(
                    "CAPTURE",
                    "GoldSoftButton"
                );

            actions->addWidget(capture);

            connect(
                capture,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry,
                    confidenceEntry
                ]()
                {
                    const QString labelText =
                        nameEntry->text().trimmed().isEmpty()
                            ? role
                            : nameEntry->text().trimmed();

                    captureEventRole(
                        role,
                        labelText,
                        confidenceEntry,
                        false
                    );
                }
            );
        }
        else
        {
            auto *replace =
                button(
                    "REPLACE",
                    "GoldSoftButton"
                );

            auto *variant =
                button("VARIANT");

            auto *test =
                button("TEST");

            actions->addWidget(replace);
            actions->addWidget(variant);
            actions->addWidget(test);

            connect(
                replace,
                &QPushButton::clicked,
                this,
                [
                    this,
                    role,
                    nameEntry,
                    confidenceEntry
                ]()
                {
                    const QString labelText =
                        nameEntry->text().trimmed().isEmpty()
                            ? role
                            : nameEntry->text().trimmed();

                    captureEventRole(
                        role,
                        labelText,
                        confidenceEntry,
                        true
                    );
                }
            );

            connect(
                variant,
                &QPushButton::clicked,
                this,
                [this, role, nameEntry]()
                {
                    const QString labelText =
                        nameEntry->text().trimmed().isEmpty()
                            ? role
                            : nameEntry->text().trimmed();

                    addEventVariant(
                        role,
                        labelText
                    );
                }
            );

            connect(
                test,
                &QPushButton::clicked,
                this,
                [this, role, nameEntry]()
                {
                    const QString labelText =
                        nameEntry->text().trimmed().isEmpty()
                            ? role
                            : nameEntry->text().trimmed();

                    testEventRole(
                        role,
                        labelText
                    );
                }
            );
        }

        actions->addStretch();

        auto *remove =
            button(
                "DELETE",
                "DangerButton"
            );

        actions->addWidget(remove);
        rowLayout->addLayout(actions);

        connect(
            save,
            &QPushButton::clicked,
            this,
            [
                this,
                role,
                nameEntry,
                enabled,
                confidenceEntry,
                waitEntry,
                clickCombo
            ]()
            {
                saveRecoveryButton(
                    role,
                    nameEntry,
                    enabled,
                    confidenceEntry,
                    waitEntry,
                    clickCombo
                );
            }
        );

        connect(
            up,
            &QPushButton::clicked,
            this,
            [this, role]()
            {
                moveRecoveryButton(
                    role,
                    -1
                );
            }
        );

        connect(
            down,
            &QPushButton::clicked,
            this,
            [this, role]()
            {
                moveRecoveryButton(
                    role,
                    1
                );
            }
        );

        connect(
            remove,
            &QPushButton::clicked,
            this,
            [this, role, nameEntry]()
            {
                deleteRecoveryButton(
                    role,
                    nameEntry
                        ->text()
                        .trimmed()
                );
            }
        );

        m_recoveryRows->addWidget(row);
    }

    if (buttons.isEmpty())
    {
        auto *empty =
            label(
                "Belum ada tombol recovery. Tambahkan role atau gunakan Reset Default.",
                "HintText"
            );

        empty->setAlignment(
            Qt::AlignCenter
        );
        empty->setWordWrap(true);
        m_recoveryRows->addWidget(empty);
    }

    m_recoveryRows->addStretch();
}

void ToolsPage::refreshEvent()
{
    clearGrid(
        m_eventGrid
    );

    if (
        !m_eventGrid
        ||
        !m_assetLibrary
    )
    {
        return;
    }

    const QList<RoleDef> defs =
        eventRoles();

    for (
        int i = 0;
        i < defs.size();
        ++i
    )
    {
        const RoleDef def =
            defs.at(i);

        const QList<VisualAsset> assets =
            m_assetLibrary
                ->assetsForRole(
                    def.role
                );

        auto *eventCard =
            card("MiniCard");

        auto *layout =
            new QVBoxLayout(
                eventCard
            );

        layout->setContentsMargins(
            8, 7, 8, 7
        );

        layout->setSpacing(5);

        auto *head =
            new QHBoxLayout;

        head->addWidget(
            label(
                def.label,
                "RoleTitle"
            )
        );

        head->addStretch();

        head->addWidget(
            label(
                assets.isEmpty()
                    ? "belum diset"
                    : QString(
                        "%1 template"
                    ).arg(
                        assets.size()
                    ),
                assets.isEmpty()
                    ? "RoleOptional"
                    : "RoleReady"
            )
        );

        layout->addLayout(head);

        auto *controls =
            new QHBoxLayout;

        controls->setSpacing(5);

        controls->addWidget(
            label(
                "CONF",
                "TinyCaption"
            )
        );

        double confidence = 0.80;

        if (!assets.isEmpty())
            confidence =
                assets.first()
                    .confidence;

        auto *conf =
            new QLineEdit(
                QString::number(
                    confidence,
                    'f',
                    2
                )
            );

        conf->setAlignment(
            Qt::AlignCenter
        );

        conf->setFixedWidth(
            52
        );

        auto *save =
            button("SAVE");

        controls->addWidget(conf);
        controls->addWidget(save);
        controls->addStretch();

        if (assets.isEmpty())
        {
            auto *capture =
                button(
                    "CAPTURE",
                    "GoldSoftButton"
                );

            controls->addWidget(capture);

            connect(
                capture,
                &QPushButton::clicked,
                this,
                [this, role = def.role, name = def.label, conf]()
                {
                    captureEventRole(
                        role,
                        name,
                        conf,
                        false
                    );
                }
            );
        }
        else
        {
            auto *replace =
                button(
                    "REPLACE",
                    "GoldSoftButton"
                );

            auto *variant =
                button("VARIANT");

            auto *test =
                button("TEST");

            auto *remove =
                button(
                    "DELETE",
                    "DangerButton"
                );

            controls->addWidget(replace);
            controls->addWidget(variant);
            controls->addWidget(test);
            controls->addWidget(remove);

            connect(
                replace,
                &QPushButton::clicked,
                this,
                [this, role = def.role, name = def.label, conf]()
                {
                    captureEventRole(
                        role,
                        name,
                        conf,
                        true
                    );
                }
            );

            connect(
                variant,
                &QPushButton::clicked,
                this,
                [this, role = def.role, name = def.label]()
                {
                    addEventVariant(
                        role,
                        name
                    );
                }
            );

            connect(
                test,
                &QPushButton::clicked,
                this,
                [this, role = def.role, name = def.label]()
                {
                    testEventRole(
                        role,
                        name
                    );
                }
            );

            connect(
                remove,
                &QPushButton::clicked,
                this,
                [this, role = def.role, name = def.label]()
                {
                    deleteEventRole(
                        role,
                        name
                    );
                }
            );
        }

        connect(
            save,
            &QPushButton::clicked,
            this,
            [this, role = def.role, conf]()
            {
                saveEventConfidence(
                    role,
                    conf
                );
            }
        );

        layout->addLayout(controls);

        m_eventGrid->addWidget(
            eventCard,
            i,
            0
        );
    }
}

void ToolsPage::refreshResolution()
{
    if (
        !m_geometryResolution
        ||
        !m_geometryPresetStatus
        ||
        !m_geometryOcrStatus
        ||
        !m_deployGrid
    )
    {
        return;
    }

    const QJsonObject geometry =
        selectedGeometry();

    m_geometryPresetStatus->setText(
        geometry.isEmpty()
            ? "Belum ada preset custom. Runtime memakai fallback scaled sampai diset."
            : "Preset global tersedia."
    );

    m_geometryOcrStatus->setText(
        QString(
            "Home Gold: %1   |   Home Elixir: %2\n"
            "Enemy Gold: %3   |   Enemy Elixir: %4"
        )
        .arg(
            rectStatus(
                geometry,
                "home_gold_area"
            ),
            rectStatus(
                geometry,
                "home_elixir_area"
            ),
            rectStatus(
                geometry,
                "loot_gold_area"
            ),
            rectStatus(
                geometry,
                "loot_elixir_area"
            )
        )
    );

    clearGrid(
        m_deployGrid
    );

    const QJsonObject centers =
        geometry
            .value(
                "deploy_centers"
            )
            .toObject();

    const QList<QPair<QString, QString>> sides = {
        {"KIRI_ATAS", "Kiri Atas"},
        {"KIRI_BAWAH", "Kiri Bawah"},
        {"KANAN_ATAS", "Kanan Atas"},
        {"KANAN_BAWAH", "Kanan Bawah"}
    };

    for (
        int i = 0;
        i < sides.size();
        ++i
    )
    {
        const QString side =
            sides.at(i).first;

        const QString sideLabel =
            sides.at(i).second;

        const QJsonObject data =
            centers.value(side)
                .toObject();

        const QJsonArray point =
            data.value("point")
                .toArray();

        const QString resolution =
            data.value("resolution")
                .toString("-");

        const QJsonArray troopPoints =
            data.value(
                "troop_points"
            )
            .toArray();

        const QString troopResolution =
            data.value(
                "troop_points_resolution"
            )
            .toString("-");

        const QJsonArray spellPoints =
            data.value(
                "spell_points"
            )
            .toArray();

        const QString spellResolution =
            data.value(
                "spell_points_resolution"
            )
            .toString("-");

        QString centerStatus =
            "Base Center: DEFAULT";

        if (point.size() >= 2)
        {
            centerStatus =
                QString(
                    "Base Center: %1, %2 @ %3"
                )
                .arg(
                    point.at(0).toInt()
                )
                .arg(
                    point.at(1).toInt()
                )
                .arg(
                    resolution
                );
        }

        const QString troopStatus =
            troopPoints.isEmpty()
                ? "Troop Drop: DEFAULT 3 points"
                : QString(
                    "Troop Drop: %1 custom point @ %2"
                )
                  .arg(
                      troopPoints.size()
                  )
                  .arg(
                      troopResolution
                  );

        const QString spellStatus =
            spellPoints.isEmpty()
                ? "Spell Points: belum diset"
                : QString(
                    "Spell Points: %1 custom point @ %2"
                )
                  .arg(
                      spellPoints.size()
                  )
                  .arg(
                      spellResolution
                  );

        auto *sideCard =
            card("MiniCard");

        auto *layout =
            new QVBoxLayout(
                sideCard
            );

        layout->setContentsMargins(
            8, 7, 8, 7
        );

        layout->setSpacing(3);

        layout->addWidget(
            label(
                sideLabel,
                "RoleTitle"
            )
        );

        layout->addWidget(
            label(
                centerStatus,
                "HintText"
            )
        );

        layout->addWidget(
            label(
                troopStatus,
                "HintText"
            )
        );

        layout->addWidget(
            label(
                spellStatus,
                "HintText"
            )
        );

        auto *actions =
            new QHBoxLayout;

        actions->setSpacing(4);

        auto *base =
            button(
                "SET BASE CENTER"
            );

        auto *troop =
            button(
                "SET TROOP DROP",
                "GoldSoftButton"
            );

        auto *spell =
            button(
                "SET SPELL POINTS"
            );

        actions->addWidget(
            base,
            1
        );

        actions->addWidget(
            troop,
            1
        );

        actions->addWidget(
            spell,
            1
        );

        layout->addLayout(actions);

        connect(
            base,
            &QPushButton::clicked,
            this,
            [this, side, sideLabel]()
            {
                setupDeployCenter(
                    side,
                    sideLabel
                );
            }
        );

        connect(
            troop,
            &QPushButton::clicked,
            this,
            [this, side, sideLabel]()
            {
                setupDeployPoints(
                    side,
                    sideLabel,
                    false
                );
            }
        );

        connect(
            spell,
            &QPushButton::clicked,
            this,
            [this, side, sideLabel]()
            {
                setupDeployPoints(
                    side,
                    sideLabel,
                    true
                );
            }
        );

        m_deployGrid->addWidget(
            sideCard,
            i,
            0
        );
    }
}

void ToolsPage::refreshFindFlow(
    bool rank
)
{
    QVBoxLayout *rows =
        rank
            ? m_rankFlowRows
            : m_findFlowRows;

    clearVBox(rows);

    if (!rows)
        return;

    const QJsonArray steps =
        loadDataSteps(
            rank
                ? "rank_enemy_flow.json"
                : "find_enemy_flow.json"
        );

    for (
        int i = 0;
        i < steps.size();
        ++i
    )
    {
        if (!steps.at(i).isObject())
            continue;

        const QJsonObject step =
            steps.at(i).toObject();

        auto *row =
            card("FlowRow");

        auto *layout =
            new QHBoxLayout(row);

        layout->setContentsMargins(
            6, 5, 6, 5
        );

        layout->setSpacing(6);

        auto *number =
            label(
                QString("%1")
                    .arg(
                        i + 1,
                        2,
                        10,
                        QLatin1Char('0')
                    ),
                "FlowNumber"
            );

        number->setFixedSize(
            28,
            28
        );

        number->setAlignment(
            Qt::AlignCenter
        );

        auto *info =
            new QVBoxLayout;

        info->setSpacing(1);

        info->addWidget(
            label(
                flowTitle(
                    step,
                    i,
                    m_assetLibrary
                ),
                "LineupAsset"
            )
        );

        info->addWidget(
            label(
                flowSubtext(step),
                "HintText"
            )
        );

        auto *up =
            button(
                "↑",
                "FlowActionButton"
            );

        auto *down =
            button(
                "↓",
                "FlowActionButton"
            );

        auto *dup =
            button(
                "DUP",
                "FlowActionButton"
            );

        auto *remove =
            button(
                "×",
                "FlowDangerButton"
            );

        up->setFixedWidth(30);
        down->setFixedWidth(30);
        dup->setFixedWidth(46);
        remove->setFixedWidth(30);

        up->setEnabled(
            i > 0
        );

        down->setEnabled(
            i < steps.size() - 1
        );

        layout->addWidget(number);
        layout->addLayout(info, 1);
        if (ScrollStep::isScroll(step.value("action").toString())) {
            auto *edit = button("EDIT", "FlowActionButton"); edit->setFixedWidth(40);
            layout->addWidget(edit);
            connect(edit, &QPushButton::clicked, this, [this,rank,i]() { editFindScrollStep(rank,i); });
        }
        layout->addWidget(up);
        layout->addWidget(down);
        layout->addWidget(dup);
        layout->addWidget(remove);

        connect(
            up,
            &QPushButton::clicked,
            this,
            [this, rank, i]()
            {
                moveFindFlowStep(
                    rank,
                    i,
                    -1
                );
            }
        );

        connect(
            down,
            &QPushButton::clicked,
            this,
            [this, rank, i]()
            {
                moveFindFlowStep(
                    rank,
                    i,
                    1
                );
            }
        );

        connect(
            dup,
            &QPushButton::clicked,
            this,
            [this, rank, i]()
            {
                duplicateFindFlowStep(
                    rank,
                    i
                );
            }
        );

        connect(
            remove,
            &QPushButton::clicked,
            this,
            [this, rank, i]()
            {
                deleteFindFlowStep(
                    rank,
                    i
                );
            }
        );

        rows->addWidget(row);
    }

    if (steps.isEmpty())
    {
        auto *emptyTitle =
            label(
                rank
                    ? "Flow Rank kosong. Runtime akan memakai default Attack → Rank Multiplayer → Start Search."
                    : "Flow kosong. Runtime akan memakai default Attack → Multiplayer → Start Search.",
                "HintText"
            );

        emptyTitle->setAlignment(
            Qt::AlignCenter
        );

        rows->addWidget(
            emptyTitle
        );

        auto *emptyHint =
            label(
                rank
                    ? "RESET DEFAULT untuk memunculkan step Rank bawaan lalu sisipkan step khusus Rank bila diperlukan."
                    : "RESET DEFAULT untuk memunculkan step bawaan lalu sisipkan Clan Castle / CC troops di antaranya.",
                "HintText"
            );

        emptyHint->setAlignment(
            Qt::AlignCenter
        );

        rows->addWidget(
            emptyHint
        );
    }

    rows->addStretch();
}

void ToolsPage::refreshBattleFlow()
{
    clearVBox(m_battleFlowRows);
    if (!m_battleFlowRows) return;

    const QJsonArray saved = loadDataSteps("attack_flow.json");
    const bool usingDefault = saved.isEmpty();
    const QJsonArray steps = usingDefault ? BattleEngine::defaultAttackFlow() : saved;

    auto *state = label(
        usingDefault
            ? "DEFAULT / LEGACY ACTIVE • belum ada custom override"
            : "CUSTOM BATTLE FLOW ACTIVE",
        "HintText");
    state->setAlignment(Qt::AlignCenter);
    m_battleFlowRows->addWidget(state);

    for (int i = 0; i < steps.size(); ++i) {
        if (!steps.at(i).isObject()) continue;
        const QJsonObject step = steps.at(i).toObject();
        auto *row = card("FlowRow");
        auto *layout = new QHBoxLayout(row);
        layout->setContentsMargins(6, 5, 6, 5);
        layout->setSpacing(6);

        auto *number = label(QString("%1").arg(i + 1, 2, 10, QLatin1Char('0')), "FlowNumber");
        number->setFixedSize(28, 28);
        number->setAlignment(Qt::AlignCenter);

        auto *info = new QVBoxLayout;
        info->setSpacing(1);
        info->addWidget(label(flowTitle(step, i, m_assetLibrary), "LineupAsset"));

        QStringList details;
        if (usingDefault) details << "factory legacy phase";
        if (step.contains("value")) details << QString("value=%1").arg(step.value("value").toVariant().toString());
        const QString target = step.value("target_mode").toString().trimmed();
        if (!target.isEmpty()) details << QString("target=%1").arg(target);
        info->addWidget(label(ScrollStep::isScroll(step.value("action").toString()) ? flowSubtext(step) : details.join("  •  "), "HintText"));

        auto *edit = button("EDIT", "FlowActionButton");
        auto *up = button("↑", "FlowActionButton");
        auto *down = button("↓", "FlowActionButton");
        auto *dup = button("DUP", "FlowActionButton");
        auto *remove = button("×", "FlowDangerButton");
        edit->setFixedWidth(46); up->setFixedWidth(30); down->setFixedWidth(30); dup->setFixedWidth(46); remove->setFixedWidth(30);
        up->setEnabled(i > 0); down->setEnabled(i < steps.size() - 1);

        layout->addWidget(number);
        layout->addLayout(info, 1);
        layout->addWidget(edit);
        layout->addWidget(up);
        layout->addWidget(down);
        layout->addWidget(dup);
        layout->addWidget(remove);

        connect(edit, &QPushButton::clicked, this, [this, i]() { editBattleFlowStep(i); });
        connect(up, &QPushButton::clicked, this, [this, i]() { moveBattleFlowStep(i, -1); });
        connect(down, &QPushButton::clicked, this, [this, i]() { moveBattleFlowStep(i, 1); });
        connect(dup, &QPushButton::clicked, this, [this, i]() { duplicateBattleFlowStep(i); });
        connect(remove, &QPushButton::clicked, this, [this, i]() { deleteBattleFlowStep(i); });
        m_battleFlowRows->addWidget(row);
    }
    m_battleFlowRows->addStretch();
}

void ToolsPage::refreshCustomFlowTargets()
{
    if (!m_customFlowSelect) return;
    const QString currentId = selectedCustomFlowId();
    const QJsonObject root = loadCustomFlowRoot();
    const QJsonArray flows = root.value("flows").toArray();

    auto refill = [&](QComboBox *combo, bool includeBuiltIns, bool includeSelf) {
        if (!combo) return;
        const QString old = combo->currentData().toString();
        combo->blockSignals(true);
        combo->clear();
        combo->addItem("-- none --", QString());
        if (includeBuiltIns) {
            for (const QString &id : CustomFlowStore::builtInFlowIds())
                combo->addItem(CustomFlowStore::builtInFlowName(id), id);
        }
        for (const QJsonValue &value : flows) {
            const QJsonObject flow = value.toObject();
            const QString id = flow.value("id").toString();
            if (id.isEmpty() || (!includeSelf && id == currentId)) continue;
            combo->addItem(flow.value("name").toString(id), id);
        }
        int pos = combo->findData(old);
        combo->setCurrentIndex(pos >= 0 ? pos : 0);
        combo->blockSignals(false);
    };

    refill(m_customAfterFlow, true, false);
    refill(m_customNextFlow, false, false);
    refill(m_customRunFlowTarget, false, false);
}

void ToolsPage::refreshCustomFlows()
{
    if (!m_customFlowSelect) return;
    const QString keep = selectedCustomFlowId();
    const QJsonObject root = loadCustomFlowRoot();
    const QJsonArray flows = root.value("flows").toArray();

    m_customFlowSelect->blockSignals(true);
    m_customFlowSelect->clear();
    for (const QJsonValue &value : flows) {
        const QJsonObject flow = value.toObject();
        const QString id = flow.value("id").toString().trimmed();
        if (id.isEmpty()) continue;
        QString name = flow.value("name").toString(id);
        if (flow.value("show_dashboard").toBool(false)) name += "  • DASHBOARD";
        m_customFlowSelect->addItem(name, id);
    }
    int pos = m_customFlowSelect->findData(keep);
    if (pos < 0 && m_customFlowSelect->count() > 0) pos = 0;
    m_customFlowSelect->setCurrentIndex(pos);
    m_customFlowSelect->blockSignals(false);
    refreshCustomFlowTargets();
    refreshCustomFlowEditor();
}

void ToolsPage::refreshCustomFlowEditor()
{
    clearVBox(m_customFlowRows);
    const QString id = selectedCustomFlowId();
    const QJsonObject root = loadCustomFlowRoot();
    const QJsonObject flow = CustomFlowStore::flowById(root, id);
    const bool hasFlow = !flow.isEmpty();

    for (QWidget *w : QList<QWidget *>{m_customFlowName, m_customDashboardMode, m_customTriggerType, m_customAfterFlow, m_customAfterComplete, m_customNextFlow, m_customAction, m_customRole, m_customAsset, m_customValue, m_customStepPolicy, m_customRunFlowTarget, m_customStepButton})
        if (w) w->setEnabled(hasFlow);

    if (!hasFlow) {
        if (m_customFlowName) m_customFlowName->clear();
        if (m_customFlowRows) {
            auto *empty = label("Belum ada Flow Kustom. Klik + FLOW BARU.", "HintText");
            empty->setAlignment(Qt::AlignCenter);
            m_customFlowRows->addWidget(empty);
            m_customFlowRows->addStretch();
        }
        return;
    }

    refreshCustomFlowTargets();
    if (m_customFlowName) m_customFlowName->setText(flow.value("name").toString());
    if (m_customDashboardMode) {
        const int p = m_customDashboardMode->findData(flow.value("show_dashboard").toBool(false));
        if (p >= 0) m_customDashboardMode->setCurrentIndex(p);
    }
    if (m_customTriggerType) {
        const QString trigger = flow.value("trigger_type").toString("MANUAL_ONLY");
        const int index = m_customTriggerType->findData(trigger);
        if (index >= 0) m_customTriggerType->setCurrentIndex(index);
    }
    if (m_customAfterFlow) {
        const int p = m_customAfterFlow->findData(flow.value("after_flow_id").toString());
        m_customAfterFlow->setCurrentIndex(p >= 0 ? p : 0);
        m_customAfterFlow->setEnabled(flow.value("trigger_type").toString() == "AFTER_FLOW");
    }
    if (m_customAfterComplete) {
        const QString afterComplete = flow.value("after_complete").toString("STOP");
        const int index = m_customAfterComplete->findData(afterComplete);
        if (index >= 0) m_customAfterComplete->setCurrentIndex(index);
    }
    if (m_customNextFlow) {
        const int p = m_customNextFlow->findData(flow.value("next_flow_id").toString());
        m_customNextFlow->setCurrentIndex(p >= 0 ? p : 0);
        m_customNextFlow->setEnabled(flow.value("after_complete").toString() == "RUN_FLOW");
    }

    const QString editorAction = m_customAction ? m_customAction->currentText().trimmed().toUpper() : QString();
    const bool editorUsesRole = editorAction == "CLICK_ROLE" || editorAction == "WAIT_ROLE";
    const bool editorUsesAsset = editorAction == "CLICK_ASSET" || editorAction == "WAIT_ASSET";
    const bool editorUsesFlow = editorAction == "RUN_FLOW";
    if (m_customRole) m_customRole->setEnabled(editorUsesRole);
    if (m_customAsset) m_customAsset->setEnabled(editorUsesAsset);
    if (m_customRunFlowTarget) m_customRunFlowTarget->setEnabled(editorUsesFlow);
    if (m_customValue) m_customValue->setEnabled(!editorUsesFlow && !ScrollStep::isScroll(editorAction));

    const QJsonArray steps = flow.value("steps").toArray();
    for (int i = 0; i < steps.size(); ++i) {
        const QJsonObject step = steps.at(i).toObject();
        const QString action = step.value("action").toString().toUpper();
        QString detail;
        if (!step.value("role").toString().isEmpty()) detail = roleDisplay(step.value("role").toString());
        else if (!step.value("asset_id").toString().isEmpty()) detail = assetDisplay(step.value("asset_id").toString());
        else if (!step.value("flow_id").toString().isEmpty()) detail = CustomFlowStore::flowName(root, step.value("flow_id").toString());

        auto *row = card("FlowRow");
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(6, 5, 6, 5);
        rowLayout->setSpacing(6);
        auto *number = label(QString("%1").arg(i + 1, 2, 10, QLatin1Char('0')), "FlowNumber");
        number->setFixedSize(28, 28); number->setAlignment(Qt::AlignCenter);
        auto *info = new QVBoxLayout;
        info->setSpacing(1);
        info->addWidget(label(detail.isEmpty() ? action : QString("%1  •  %2").arg(action, detail), "LineupAsset"));
        const bool legacySkippable = action == "CLICK_ROLE" || action == "CLICK_ASSET";
        const bool skippable = step.contains("skippable") ? step.value("skippable").toBool(false) : legacySkippable;
        info->addWidget(label(
            ScrollStep::isScroll(action) ? flowSubtext(step) : QString("value=%1  •  %2").arg(step.value("value").toVariant().toString(), skippable ? "SKIPPABLE" : "REQUIRED"),
            "HintText"));
        auto *edit = button("EDIT", "FlowActionButton"); auto *up = button("↑", "FlowActionButton"); auto *down = button("↓", "FlowActionButton"); auto *dup = button("DUP", "FlowActionButton"); auto *remove = button("×", "FlowDangerButton");
        edit->setFixedWidth(46); up->setFixedWidth(30); down->setFixedWidth(30); dup->setFixedWidth(46); remove->setFixedWidth(30);
        up->setEnabled(i > 0); down->setEnabled(i < steps.size() - 1);
        rowLayout->addWidget(number); rowLayout->addLayout(info, 1); rowLayout->addWidget(edit); rowLayout->addWidget(up); rowLayout->addWidget(down); rowLayout->addWidget(dup); rowLayout->addWidget(remove);
        connect(edit, &QPushButton::clicked, this, [this, i]() { editCustomFlowStep(i); });
        connect(up, &QPushButton::clicked, this, [this, i]() { moveCustomFlowStep(i, -1); });
        connect(down, &QPushButton::clicked, this, [this, i]() { moveCustomFlowStep(i, 1); });
        connect(dup, &QPushButton::clicked, this, [this, i]() { duplicateCustomFlowStep(i); });
        connect(remove, &QPushButton::clicked, this, [this, i]() { deleteCustomFlowStep(i); });
        m_customFlowRows->addWidget(row);
    }
    if (steps.isEmpty()) {
        auto *empty = label("Flow masih kosong. Tambahkan CLICK_ROLE / CLICK_ASSET / WAIT / ZOOM_OUT / SWIPE / RUN_FLOW.", "HintText");
        empty->setAlignment(Qt::AlignCenter);
        m_customFlowRows->addWidget(empty);
    }
    m_customFlowRows->addStretch();
}

void ToolsPage::refreshAll()
{
    if (m_assetLibrary)
        m_assetLibrary->reload();

    refreshDynamicChoices();
    refreshAssets();
    refreshRoles();
    refreshEvent();
    refreshBattlePopups();
    refreshRecoveryButtons();
    refreshResolution();
    refreshFindFlow(false);
    refreshFindFlow(true);
    refreshBattleFlow();
    refreshCustomFlows();
    if (m_wallFlowPage) m_wallFlowPage->refresh();
    if (m_automationPage) m_automationPage->reload();
}

void ToolsPage::testHomeOcr() { testResourceOcr(false); }

void ToolsPage::testResourceOcr(bool enemy)
{
    if (m_runtimeRunning || !m_ocrEngine) return;
    const auto result = enemy ? m_ocrEngine->debugEnemyLoot() : m_ocrEngine->debugHomeResources();
    if (!result.error.isEmpty()) {
        QMessageBox::warning(this, "OCR gagal dibaca", result.error);
        return;
    }
    QMessageBox::information(this, enemy ? "Enemy OCR - Single Pass" : "Home OCR - Single Pass",
        QString("GOLD: '%1' = %2\nELIXIR: '%3' = %4\nFrames: %5\n\n%6\n\n"
                "Pipeline sama dengan runtime. File debug: debug_%7_<port>_*_crop/processed.png di folder project.")
            .arg(result.goldRaw).arg(result.gold).arg(result.elixirRaw).arg(result.elixir)
            .arg(result.attempts).arg(result.diagnostic).arg(enemy ? "enemy" : "home"));
}

void ToolsPage::showPending(
    const QString &feature
)
{
    QMessageBox::information(
        this,
        "Melati C++",
        QString(
            "%1\n\n"
            "Bagian data/edit sudah dipindahkan pada v8. "
            "Aksi ini masih membutuhkan backend Vision/Capture/OCR C++ dan belum diaktifkan."
        ).arg(feature)
    );
}


bool ToolsPage::configureScrollStep(QJsonObject &step)
{
    if (m_runtimeRunning) {
        QMessageBox::information(this, UiLanguage::translate("Atur scroll"), UiLanguage::translate("Hentikan bot sebelum mengubah scroll."));
        return false;
    }
    QStringList roles;
    for (const auto &def : systemRoles()) roles << def.role;
    for (const auto &asset : m_assetLibrary->assets()) {
        if (!asset.role.isEmpty() && !roles.contains(asset.role)) roles << asset.role;
    }
    ScrollStepDialog dialog(step, roles, [this](QString *error) {
        return m_visionEngine->captureScreenshot(error);
    }, this);
    if (dialog.exec() != QDialog::Accepted) return false;
    step = dialog.resultStep(); return true;
}

void ToolsPage::editFindScrollStep(bool rank, int index)
{
    const QString fileName = rank ? "rank_enemy_flow.json" : "find_enemy_flow.json";
    QJsonArray steps = loadDataSteps(fileName);
    if (index < 0 || index >= steps.size()) return;
    QJsonObject step = steps[index].toObject();
    if (!configureScrollStep(step)) return;
    steps.replace(index, step);
    if (!saveDataSteps(fileName, steps)) QMessageBox::warning(this,"Flow",UiLanguage::translate("Gagal menyimpan flow."));
    refreshFindFlow(rank);
}
