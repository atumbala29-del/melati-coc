#include "LineupPage.h"
#include "../widgets/Studio.h"
#include "../themes/TealGold.h"
#include "../UiLanguage.h"
#include <QGridLayout>

#include "../core/AssetLibrary.h"
#include "../core/LineupOrder.h"

#include <algorithm>
#include <functional>
#include <utility>

#include <QAbstractItemView>
#include <QApplication>
#include <QCursor>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QScrollBar>
#include <QTimer>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>

namespace
{
// A dedicated handle avoids intercepting asset pickers, quantity and skill controls.
constexpr auto kLineupDragMime = "application/x-melati-lineup-row";

class LineupDragHandle final : public QLabel
{
public:
    LineupDragHandle(int index, quint64 generation, QWidget *parent)
        : QLabel(QStringLiteral("\u22ee %1").arg(index + 1, 2, 10, QLatin1Char('0')), parent),
          m_index(index), m_generation(generation)
    {
        setObjectName("LineupIndex");
        setFixedSize(38, 30);
        setAlignment(Qt::AlignCenter);
        setCursor(Qt::OpenHandCursor);
        setToolTip(UiLanguage::translate(QStringLiteral("Tahan dan geser untuk mengubah urutan lineup.")));
        setAccessibleName(UiLanguage::translate(QStringLiteral("Pegangan urutan lineup")));
    }

    int index() const { return m_index; }
    quint64 generation() const { return m_generation; }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        m_pressed = event->button() == Qt::LeftButton;
        if (m_pressed) {
            m_press = event->position().toPoint();
            event->accept();
        } else QLabel::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        m_pressed = false;
        QLabel::mouseReleaseEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!m_pressed || !(event->buttons() & Qt::LeftButton) || !isEnabled())
            return;
        if ((event->position().toPoint() - m_press).manhattanLength() < QApplication::startDragDistance())
            return;
        m_pressed = false;
        auto *drag = new QDrag(this);
        auto *mime = new QMimeData;
        mime->setData(kLineupDragMime, QByteArray("1"));
        drag->setMimeData(mime);
        drag->setPixmap(grab());
        drag->setHotSpot(m_press);
        drag->exec(Qt::MoveAction, Qt::MoveAction);
        // No model changes here. Only the validated drop receiver can reorder.
    }

private:
    const int m_index;
    const quint64 m_generation;
    QPoint m_press;
    bool m_pressed = false;
};

class LineupRowsHost final : public QFrame
{
public:
    using MoveCallback = std::function<void(int, int, quint64)>;

    explicit LineupRowsHost(QScrollArea *scroll, MoveCallback callback)
        : m_scroll(scroll), m_move(std::move(callback))
    {
        setAcceptDrops(true);
        m_indicator = new QFrame(this);
        m_indicator->setStyleSheet(QStringLiteral("background-color: #F8DB83; border: none;"));
        m_indicator->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_indicator->hide();
        m_scrollTimer = new QTimer(this);
        m_scrollTimer->setInterval(45);
        connect(m_scrollTimer, &QTimer::timeout, this, [this]() { scrollNearEdge(); });
    }

    void resetRows(quint64 generation, int count)
    {
        clearDrag();
        m_generation = generation;
        m_count = count;
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override
    {
        if (!validSource(event)) { event->ignore(); return; }
        updateIndicator(event->position().toPoint().y());
        m_scrollTimer->start();
        event->setDropAction(Qt::MoveAction);
        event->accept();
    }

    void dragMoveEvent(QDragMoveEvent *event) override
    {
        if (!validSource(event)) { clearDrag(); event->ignore(); return; }
        updateIndicator(event->position().toPoint().y());
        if (!m_scrollTimer->isActive()) m_scrollTimer->start();
        event->setDropAction(Qt::MoveAction);
        event->accept();
    }

    void dragLeaveEvent(QDragLeaveEvent *event) override
    {
        clearDrag();
        event->accept();
    }

    void dropEvent(QDropEvent *event) override
    {
        const auto *handle = validSource(event);
        if (!handle) { clearDrag(); event->ignore(); return; }
        const int source = handle->index();
        const int target = LineupOrder::targetForInsertion(source,
            insertionBoundary(event->position().toPoint().y()), m_count);
        clearDrag();
        if (target < 0) { event->ignore(); return; }
        event->setDropAction(Qt::MoveAction);
        event->accept();
        if (source != target) m_move(source, target, m_generation);
    }

private:
    const LineupDragHandle *validSource(const QDropEvent *event) const
    {
        if (!isEnabled() || !event->mimeData()->hasFormat(kLineupDragMime)
            || !event->possibleActions().testFlag(Qt::MoveAction) || !layout()) return nullptr;
        const auto *handle = dynamic_cast<const LineupDragHandle *>(event->source());
        if (!handle || handle->generation() != m_generation || !handle->isEnabled()) return nullptr;
        const int index = handle->index();
        if (index < 0 || index >= m_count) return nullptr;
        auto *entry = layout()->itemAt(index);
        if (!entry || entry->widget() != handle->parentWidget()) return nullptr;
        return handle;
    }

    int insertionBoundary(int y) const
    {
        for (int i = 0; i < m_count; ++i) {
            auto *entry = layout()->itemAt(i);
            if (entry && entry->geometry().center().y() > y) return i;
        }
        return m_count;
    }

    void updateIndicator(int y)
    {
        if (m_count <= 0 || !layout()) return;
        const int boundary = insertionBoundary(y);
        auto *entry = layout()->itemAt(boundary == m_count ? m_count - 1 : boundary);
        if (!entry) return;
        const QRect rect = entry->geometry();
        const int lineY = boundary == m_count ? rect.bottom() - 1 : rect.top();
        m_indicator->setGeometry(rect.left(), lineY, rect.width(), 3);
        m_indicator->show();
        m_indicator->raise();
    }

    void clearDrag()
    {
        m_scrollTimer->stop();
        m_indicator->hide();
    }

    void scrollNearEdge()
    {
        if (!isEnabled() || !isVisible()) { clearDrag(); return; }
        const QPoint global = QCursor::pos();
        const QPoint pos = m_scroll->viewport()->mapFromGlobal(global);
        const QRect visible = m_scroll->viewport()->rect();
        if (!visible.contains(pos)) return;
        auto *bar = m_scroll->verticalScrollBar();
        const int edge = qMin(32, visible.height() / 3);
        int delta = 0;
        if (pos.y() < edge) delta = -12;
        else if (pos.y() >= visible.height() - edge) delta = 12;
        if (delta) {
            bar->setValue(bar->value() + delta);
            updateIndicator(mapFromGlobal(global).y());
        }
    }

    QScrollArea *m_scroll;
    MoveCallback m_move;
    QFrame *m_indicator = nullptr;
    QTimer *m_scrollTimer = nullptr;
    quint64 m_generation = 0;
    int m_count = 0;
};

class ScrollSafeComboBox : public QComboBox
{
public:
    using QComboBox::QComboBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        // v23: jangan biarkan scroll halaman mengubah pilihan combo yang hanya sedang di-hover.
        // Wheel tetap berfungsi ketika popup dropdown memang sedang terbuka.
        if (view() && view()->isVisible())
        {
            QComboBox::wheelEvent(event);
            return;
        }

        event->ignore();
    }
};

class ScrollSafeSpinBox : public QSpinBox
{
public:
    using QSpinBox::QSpinBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        // v23: scroll list tidak boleh mengubah QTY / hero skill secara tidak sengaja.
        event->ignore();
    }
};

class ScrollSafeDoubleSpinBox : public QDoubleSpinBox
{
public:
    using QDoubleSpinBox::QDoubleSpinBox;

protected:
    void wheelEvent(QWheelEvent *event) override
    {
        // v32: scroll halaman tidak boleh mengubah DELAY spell.
        event->ignore();
    }
};

QFrame *makeCard()
{
    auto *card = new QFrame;
    card->setObjectName("Card");
    return card;
}

QPushButton *makeSmallButton(
    const QString &text,
    const char *objectName =
        "SmallButton"
)
{
    auto *button =
        new QPushButton(text);

    button->setObjectName(
        objectName
    );

    button->setCursor(
        Qt::PointingHandCursor
    );

    button->setFocusPolicy(
        Qt::NoFocus
    );

    return button;
}

int categoryRankForAsset(const QString &category)
{
    const QString clean = category.trimmed().toLower();

    if (clean == "troops" || clean == "troop")
        return 0;
    if (clean == "heroes" || clean == "hero")
        return 1;
    if (clean == "spells" || clean == "spell")
        return 2;

    return 3;
}

QString categoryDisplayLabel(const QString &category)
{
    const int rank = categoryRankForAsset(category);

    if (rank == 0)
        return "TROOPS";
    if (rank == 1)
        return "HEROES";
    if (rank == 2)
        return "SPELLS";

    return category.trimmed().toUpper();
}


QString lineupItemType(const LineupItem &item)
{
    const QString explicitType =
        item.type
            .trimmed()
            .toUpper();

    if (
        explicitType == "TROOP"
        ||
        explicitType == "HERO"
        ||
        explicitType == "SPELL"
    )
    {
        return explicitType;
    }

    const QString category =
        item.category
            .trimmed()
            .toLower();

    if (
        category == "heroes"
        ||
        category == "hero"
    )
    {
        return "HERO";
    }

    if (
        category == "spells"
        ||
        category == "spell"
    )
    {
        return "SPELL";
    }

    return "TROOP";
}

QList<VisualAsset> sortedLineupAssets(AssetLibrary *assetLibrary)
{
    QList<VisualAsset> assets;

    if (assetLibrary)
        assets = assetLibrary->lineupAssets();

    std::stable_sort(
        assets.begin(),
        assets.end(),
        [](const VisualAsset &left, const VisualAsset &right)
        {
            const int leftRank = categoryRankForAsset(left.category);
            const int rightRank = categoryRankForAsset(right.category);

            if (leftRank != rightRank)
                return leftRank < rightRank;

            return left.name.compare(right.name, Qt::CaseInsensitive) < 0;
        }
    );

    return assets;
}

void populateLineupAssetCombo(
    QComboBox *combo,
    AssetLibrary *assetLibrary,
    const QString &currentId
)
{
    if (!combo)
        return;

    combo->blockSignals(true);
    combo->clear();

    const QList<VisualAsset> assets = sortedLineupAssets(assetLibrary);

    for (const VisualAsset &asset : assets)
    {
        combo->addItem(
            QString("[%1] %2")
                .arg(categoryDisplayLabel(asset.category), asset.name),
            asset.id
        );
    }

    int index = combo->findData(currentId);

    if (index < 0 && !currentId.trimmed().isEmpty())
    {
        combo->insertItem(
            0,
            QString("[MISSING] %1").arg(currentId),
            currentId
        );
        index = 0;
    }
    else if (index < 0 && currentId.trimmed().isEmpty())
    {
        combo->insertItem(
            0,
            "[LEGACY] Coordinate Slot",
            QString()
        );
        index = 0;
    }

    if (index < 0 && combo->count() > 0)
        index = 0;

    if (index >= 0)
        combo->setCurrentIndex(index);

    combo->blockSignals(false);
    combo->setEnabled(combo->count() > 0);
}
}

LineupPage::LineupPage(
    ProfileManager *profileManager,
    AssetLibrary *assetLibrary,
    QWidget *parent
)
    : QWidget(parent),
      m_profileManager(profileManager),
      m_assetLibrary(assetLibrary)
{
    setObjectName("LineupPage");
    auto *pageLayout = new QVBoxLayout(this);
    auto *header = TealGold::pageHeader(pageLayout,"Susunan Pasukan","Atur urutan troop, hero, dan spell.");
    QLabel *profile = nullptr;
    header->addWidget(TealGold::badge("profile",{},&profile),0,Qt::AlignTop);
    if (m_profileManager) {
        const auto showProfile = [profile](const QString &name) {
            TealGold::setShortText(profile,name,155);
        };
        showProfile(m_profileManager->activeProfile());
        connect(m_profileManager,&ProfileManager::activeProfileChanged,profile,showProfile);
    }

    auto *counts = new QHBoxLayout;
    counts->setSpacing(9);
    const auto counter = [counts](const QString &icon, const QString &title, const QColor &color) {
        auto *card = Studio::card("TgCounter");
        auto *row = new QHBoxLayout(card);
        row->setContentsMargins(11,8,11,8);
        row->addWidget(TealGold::glyph(icon,18,color));
        row->addWidget(TealGold::label(title,"FieldLabel"),1);
        auto *value = TealGold::label("0","TgCount");
        row->addWidget(value);
        counts->addWidget(card,1);
        return value;
    };
    m_troopCount = counter("troops","Troops",QColor("#70E9DE"));
    m_heroCount = counter("hero","Hero",QColor("#F8DB83"));
    m_spellCount = counter("spell","Spell",QColor("#DDB0F9"));
    pageLayout->addLayout(counts);

    auto *addCard = TealGold::card();
    auto *addLayout = static_cast<QVBoxLayout *>(addCard->layout());
    auto *pickerHeading = TealGold::section(addLayout,"lineup","Tambah Item Lineup");
    m_assetHint = Studio::label({},"HintText",true);
    m_assetHint->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    pickerHeading->addWidget(m_assetHint,1);
    auto *controls = new QHBoxLayout;
    controls->setSpacing(7);
    m_assetCombo=new ScrollSafeComboBox;
    m_assetCombo->setObjectName("LineupAssetPicker");
    m_assetCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_assetCombo->setMinimumContentsLength(10);
    m_assetCombo->setMinimumWidth(0);
    m_qtySpin=new ScrollSafeSpinBox;
    m_qtySpin->setRange(1,999); m_qtySpin->setValue(1); m_qtySpin->setFixedWidth(73);
    m_qtySpin->setAccessibleName(QStringLiteral("JUMLAH"));
    m_addButton=Studio::action(QStringLiteral("TAMBAH ASET"),Studio::Plus,"PrimaryButton");
    m_assetCombo->setAccessibleName(QStringLiteral("ASET VISUAL"));
    controls->addWidget(m_assetCombo,1);
    controls->addWidget(Studio::label("JUMLAH","TinyCaption"));
    controls->addWidget(m_qtySpin);
    controls->addWidget(m_addButton);
    addLayout->addLayout(controls);
    pageLayout->addWidget(addCard);
    auto *orderHead = new QHBoxLayout;
    orderHead->addWidget(Studio::label("URUTAN DEPLOYMENT","SectionCaption"));
    orderHead->addStretch();
    orderHead->addWidget(Studio::label("Tahan nomor baris, lalu geser.","HintText"));
    auto *clearButton = Studio::iconAction(Studio::Trash,"HAPUS SEMUA",true);
    orderHead->addWidget(clearButton);
    pageLayout->addLayout(orderHead);
    auto *scroll=new QScrollArea;
    scroll->setObjectName("LineupScroll");
    scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_rowsHost=new LineupRowsHost(scroll, [this](int source, int target, quint64 generation) {
        // Rebuild only after the drop event. Reject delayed drops after a profile reload.
        QTimer::singleShot(0, this, [this, source, target, generation]() {
            if (isEnabled() && generation == m_rowGeneration)
                moveItem(source, target - source);
        });
    });
    m_rowsLayout=new QVBoxLayout(m_rowsHost);
    m_rowsLayout->setContentsMargins(0,0,0,0); m_rowsLayout->setSpacing(7);
    scroll->setWidget(m_rowsHost); pageLayout->addWidget(scroll,1);

    connect(
        m_addButton,
        &QPushButton::clicked,
        this,
        &LineupPage::addSelectedAsset
    );

    connect(
        clearButton,
        &QPushButton::clicked,
        this,
        &LineupPage::clearAll
    );

    reloadAssetChoices();
    reloadFromProfile();
}

LineupData
LineupPage::currentData() const
{
    return m_lineup;
}

void LineupPage::setData(
    const LineupData &lineup
)
{
    m_loading = true;
    m_lineup = lineup;
    renderRows();
    m_loading = false;
}

void LineupPage::reloadFromProfile()
{
    if (!m_profileManager)
        return;

    setData(
        m_profileManager
            ->loadLineup()
    );
}

QString LineupPage::typeFromCategory(
    const QString &category
) const
{
    const QString clean =
        category
            .trimmed()
            .toLower();

    if (clean == "heroes")
        return "HERO";

    if (clean == "spells")
        return "SPELL";

    return "TROOP";
}

void LineupPage::reloadAssetChoices()
{
    if (!m_assetCombo)
        return;

    const QString currentId =
        selectedAssetId();

    m_assetCombo->blockSignals(
        true
    );

    m_assetCombo->clear();

    QList<VisualAsset> assets;

    if (m_assetLibrary)
    {
        assets =
            m_assetLibrary
                ->lineupAssets();
    }

    // v20: selector Add Lineup Item dikelompokkan berdasarkan tipe dan label tipe di depan:
    // TROOPS -> HEROES -> SPELLS. Di dalam tiap tipe, nama asset diurutkan alfabetis.
    const auto categoryRank = [](const QString &category)
    {
        const QString clean = category.trimmed().toLower();

        if (clean == "troops" || clean == "troop")
            return 0;
        if (clean == "heroes" || clean == "hero")
            return 1;
        if (clean == "spells" || clean == "spell")
            return 2;

        return 3;
    };

    std::stable_sort(
        assets.begin(),
        assets.end(),
        [&](const VisualAsset &left, const VisualAsset &right)
        {
            const int leftRank = categoryRank(left.category);
            const int rightRank = categoryRank(right.category);

            if (leftRank != rightRank)
                return leftRank < rightRank;

            return left.name.compare(right.name, Qt::CaseInsensitive) < 0;
        }
    );

    for (const VisualAsset &asset : assets)
    {
        const int rank =
            categoryRank(
                asset.category
            );

        QString typeLabel;

        if (rank == 0)
            typeLabel = "TROOPS";
        else if (rank == 1)
            typeLabel = "HEROES";
        else if (rank == 2)
            typeLabel = "SPELLS";
        else
            typeLabel =
                asset.category
                    .trimmed()
                    .toUpper();

        const QString display =
            QString("[%1] %2")
                .arg(
                    typeLabel,
                    asset.name
                );

        m_assetCombo->addItem(
            display,
            asset.id
        );
    }

    int index = -1;

    if (!currentId.isEmpty())
    {
        index =
            m_assetCombo
                ->findData(
                    currentId
                );
    }

    if (
        index < 0
        &&
        m_assetCombo
            ->count() > 0
    )
    {
        index = 0;
    }

    if (index >= 0)
    {
        m_assetCombo
            ->setCurrentIndex(
                index
            );
    }

    m_assetCombo->blockSignals(
        false
    );

    const bool hasAssets =
        m_assetCombo
            ->count() > 0;

    m_assetCombo
        ->setEnabled(
            hasAssets
        );

    m_addButton
        ->setEnabled(
            hasAssets
        );

    if (!m_assetHint)
        return;

    if (!m_assetLibrary)
    {
        m_assetHint->setText(
            "Asset Library belum tersedia."
        );
    }
    else if (
        !m_assetLibrary
            ->lastError()
            .isEmpty()
    )
    {
        m_assetHint->setText(
            m_assetLibrary
                ->lastError()
        );
    }
    else
    {
        m_assetHint->setText(
            UiLanguage::translate(QStringLiteral("%1 aset tersedia untuk lineup."))
            .arg(
                m_assetCombo
                    ->count()
            )
        );
    }
}

QString LineupPage::selectedAssetId() const
{
    if (!m_assetCombo)
        return QString();

    return m_assetCombo
        ->currentData()
        .toString()
        .trimmed();
}

void LineupPage::addSelectedAsset()
{
    if (!m_assetLibrary)
        return;

    const QString assetId =
        selectedAssetId();

    const VisualAsset *asset =
        m_assetLibrary
            ->findById(assetId);

    if (!asset)
        return;

    LineupItem item;

    item.assetId =
        asset->id;

    item.category =
        asset->category;

    item.type =
        typeFromCategory(
            asset->category
        );

    item.qty =
        qMax(
            1,
            m_qtySpin->value()
        );

    m_lineup.append(item);

    renderRows();
    saveToProfile();
}

void LineupPage::renderRows()
{
    if (!m_rowsLayout)
        return;

    ++m_rowGeneration;
    static_cast<LineupRowsHost *>(m_rowsHost)->resetRows(m_rowGeneration, static_cast<int>(m_lineup.size()));

    while (
        QLayoutItem *item =
            m_rowsLayout->takeAt(0)
    )
    {
        if (
            QWidget *widget =
                item->widget()
        )
        {
            widget->hide();
            widget->deleteLater();
        }

        delete item;
    }

    int troops=0,heroes=0,spells=0;
    for (const auto &item : m_lineup) {
        const QString type=lineupItemType(item);
        if (type=="HERO") heroes+=item.qty;
        else if (type=="SPELL") spells+=item.qty;
        else troops+=item.qty;
    }
    m_troopCount->setText(QString::number(troops));
    m_heroCount->setText(QString::number(heroes));
    m_spellCount->setText(QString::number(spells));

    if (m_lineup.isEmpty())
    {
        auto *emptyCard =
            makeCard();

        auto *emptyLayout =
            new QVBoxLayout(
                emptyCard
            );

        emptyLayout->setContentsMargins(
            10, 13, 10, 13
        );

        emptyLayout->setSpacing(6);
        emptyLayout->addWidget(TealGold::glyph("lineup",30),0,Qt::AlignHCenter);

        auto *emptyTitle =
            new QLabel(
                "Lineup masih kosong"
            );

        emptyTitle->setObjectName(
            "CardTitle"
        );

        emptyTitle->setAlignment(
            Qt::AlignCenter
        );

        auto *emptyHint =
            new QLabel(
                "Pilih aset lalu tekan Tambah Aset."
            );

        emptyHint->setObjectName(
            "HintText"
        );

        emptyHint->setAlignment(
            Qt::AlignCenter
        );

        emptyLayout->addWidget(
            emptyTitle
        );

        emptyLayout->addWidget(
            emptyHint
        );

        m_rowsLayout->addWidget(
            emptyCard
        );

        m_rowsLayout->addStretch();
        return;
    }

    for (
        int index = 0;
        index < m_lineup.size();
        ++index
    )
    {
        const LineupItem item =
            m_lineup.at(index);

        const VisualAsset *asset =
            m_assetLibrary
                ? m_assetLibrary
                    ->findById(
                        item.assetId
                    )
                : nullptr;

        auto *row = makeCard();
        row->setObjectName("LineupRow");
        row->setProperty("category",item.type.trimmed().toUpper());
        auto *layout = new QGridLayout(row);
        layout->setContentsMargins(7,7,9,7);
        layout->setHorizontalSpacing(7); layout->setVerticalSpacing(5);
        layout->setColumnStretch(2,1);

        auto *indexLabel = new LineupDragHandle(index, m_rowGeneration, row);

        auto *preview =
            new QFrame;

        preview->setObjectName(
            "AssetPreview"
        );

        preview->setFixedSize(
            34,
            34
        );

        auto *previewLayout =
            new QVBoxLayout(
                preview
            );

        previewLayout->setContentsMargins(
            2, 2, 2, 2
        );

        auto *image =
            new QLabel;

        image->setAlignment(
            Qt::AlignCenter
        );

        bool imageLoaded = false;

        if (
            asset
            &&
            asset->primaryExists
        )
        {
            QPixmap pixmap(
                asset->imagePath
            );

            if (!pixmap.isNull())
            {
                image->setPixmap(
                    pixmap.scaled(
                        28,
                        28,
                        Qt::KeepAspectRatio,
                        Qt::SmoothTransformation
                    )
                );

                imageLoaded = true;
            }
        }

        if (!imageLoaded)
        {
            const auto symbol = item.type == "SPELL" ? "spell" : item.type == "HERO" ? "hero" : "troops";
            image->setPixmap(TealGold::icon(symbol).pixmap(20,20));
            image->setProperty("uiLiteral",true);

            image->setObjectName(
                "AssetPreviewText"
            );
        }

        previewLayout->addWidget(
            image
        );

        auto *info =
            new QVBoxLayout;

        info->setSpacing(1);

        // v22: setiap row bisa langsung mengganti visual asset tanpa remove + add ulang.
        auto *rowAssetCombo =
            new ScrollSafeComboBox;

        rowAssetCombo->setObjectName(
            "LineupRowCombo"
        );

        rowAssetCombo->setMinimumWidth(
            110
        );

        rowAssetCombo->setFixedHeight(29);
        rowAssetCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        rowAssetCombo->setMinimumContentsLength(8);

        rowAssetCombo->setToolTip(
            "Ganti asset untuk row ini. QTY tetap dipertahankan; HERO otomatis menjadi QTY 1."
        );

        populateLineupAssetCombo(
            rowAssetCombo,
            m_assetLibrary,
            item.assetId
        );

        QString subText;

        if (asset)
        {
            subText =
                asset->primaryExists
                    ? "Image ready"
                    : "Image missing";
        }
        else
        {
            subText =
                item.assetId.isEmpty()
                    ? "Legacy coordinate-based slot"
                    : "Asset ID belum ditemukan di legacy library";
        }

        if (
            lineupItemType(item) == "SPELL"
            &&
            !item.assetId
                .trimmed()
                .isEmpty()
        )
        {
            int duplicateTotal = 0;
            int duplicateOrdinal = 0;

            for (
                int check = 0;
                check < m_lineup.size();
                ++check
            )
            {
                if (
                    lineupItemType(
                        m_lineup[
                            check
                        ]
                    ) != "SPELL"
                    ||
                    m_lineup[check]
                        .assetId
                        .trimmed()
                    !=
                    item.assetId
                        .trimmed()
                )
                {
                    continue;
                }

                ++duplicateTotal;

                if (check <= index)
                    duplicateOrdinal = duplicateTotal;
            }

            // v33.1: hint duplicate slot hanya relevan untuk SPELL yang
            // benar-benar muncul lebih dari satu kali.
            if (duplicateTotal > 1)
            {
                subText +=
                    QString(
                        " • Duplicate spell slot %1/%2"
                    )
                    .arg(
                        duplicateOrdinal
                    )
                    .arg(
                        duplicateTotal
                    );
            }
        }


        info->addWidget(rowAssetCombo);
        if (!imageLoaded || subText.contains("Duplicate"))
            info->addWidget(Studio::label(subText,"HintText",true));
        rowAssetCombo->setToolTip(subText);

        QSpinBox *heroSkillSpin = nullptr;
        QSpinBox *heroClicksSpin = nullptr;
        QDoubleSpinBox *heroDelaySpin = nullptr;
        QFrame *heroSkillControl = nullptr;

        if (item.type.trimmed().toUpper() == "HERO")
        {
            heroSkillControl =
                new QFrame;

            heroSkillControl->setObjectName(
                "LineupSkillControl"
            );

            auto *heroSettings = new QHBoxLayout(heroSkillControl);
            heroSettings->setContentsMargins(8, 4, 8, 4);
            heroSettings->setSpacing(12);
            auto *heroSkillLayout = new QHBoxLayout;
            heroSkillLayout->setContentsMargins(0,0,0,0);
            heroSkillLayout->setSpacing(5);
            heroSettings->addLayout(heroSkillLayout);

            auto *heroSkillLabel =
                new QLabel("SKILL");

            heroSkillLabel->setObjectName(
                "LineupSkillLabel"
            );

            heroSkillSpin =
                new ScrollSafeSpinBox;

            heroSkillSpin->setObjectName(
                "LineupSkillSpin"
            );

            heroSkillSpin->setRange(0, 999);
            heroSkillSpin->setValue(qMax(0, item.heroSkillAfterSpells));
            heroSkillSpin->setSpecialValueText("FLOW");
            heroSkillSpin->setSuffix(" spell");
            heroSkillSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);
            heroSkillSpin->setFixedWidth(74);
            heroSkillSpin->setFixedHeight(27);
            heroSkillSpin->setToolTip(
                "FLOW = ikut HERO_SKILL di Attack Flow. Nilai > 0 = aktifkan skill hero setelah total spell sebanyak nilai ini sudah turun; spell berikutnya tetap lanjut."
            );

            auto *skillUp = new QToolButton;
            skillUp->setObjectName("SkillStepButton");
            skillUp->setText("↑");
            skillUp->setFixedSize(20, 13);
            skillUp->setCursor(Qt::PointingHandCursor);
            skillUp->setFocusPolicy(Qt::NoFocus);
            skillUp->setEnabled(heroSkillSpin->value() < heroSkillSpin->maximum());

            auto *skillDown = new QToolButton;
            skillDown->setObjectName("SkillStepButton");
            skillDown->setText("↓");
            skillDown->setFixedSize(20, 13);
            skillDown->setCursor(Qt::PointingHandCursor);
            skillDown->setFocusPolicy(Qt::NoFocus);
            skillDown->setEnabled(heroSkillSpin->value() > heroSkillSpin->minimum());

            auto *skillSteps = new QVBoxLayout;
            skillSteps->setContentsMargins(0, 0, 0, 0);
            skillSteps->setSpacing(1);
            skillSteps->addWidget(skillUp);
            skillSteps->addWidget(skillDown);

            heroSkillLayout->addWidget(heroSkillLabel);
            heroSkillLayout->addWidget(heroSkillSpin);
            heroSkillLayout->addLayout(skillSteps);

            auto *clickRow = new QHBoxLayout;
            clickRow->setSpacing(3);
            auto *clickLabel = new QLabel(UiLanguage::translate(QStringLiteral("Klik")));
            clickLabel->setObjectName("LineupSkillLabel");
            heroClicksSpin = new ScrollSafeSpinBox;
            heroClicksSpin->setObjectName("LineupHeroClicksSpin");
            heroClicksSpin->setRange(1,10);
            heroClicksSpin->setValue(qBound(1,item.heroSkillClicks,10));
            heroClicksSpin->setFixedWidth(64);
            heroClicksSpin->setFixedHeight(27);
            heroClicksSpin->setToolTip(UiLanguage::translate(QStringLiteral("Jumlah total klik skill hero pada satu trigger.")));
            heroClicksSpin->setAccessibleName(UiLanguage::translate(QStringLiteral("Klik skill hero")));
            clickRow->addWidget(clickLabel,1);
            clickRow->addWidget(heroClicksSpin);
            heroSettings->addStretch();
            heroSettings->addLayout(clickRow);

            auto *delayRow = new QHBoxLayout;
            delayRow->setSpacing(3);
            auto *delayLabel = new QLabel(UiLanguage::translate(QStringLiteral("Jeda")));
            delayLabel->setObjectName("LineupSkillLabel");
            heroDelaySpin = new ScrollSafeDoubleSpinBox;
            heroDelaySpin->setObjectName("LineupHeroDelaySpin");
            heroDelaySpin->setRange(0.0,10.0);
            heroDelaySpin->setDecimals(1);
            heroDelaySpin->setSingleStep(0.1);
            heroDelaySpin->setValue(qBound(0.0,item.heroSkillDelaySeconds,10.0));
            heroDelaySpin->setSuffix(" s");
            heroDelaySpin->setFixedWidth(76);
            heroDelaySpin->setFixedHeight(27);
            heroDelaySpin->setToolTip(UiLanguage::translate(QStringLiteral("Jeda hanya berlaku antar klik skill hero. Spell tetap mengikuti jedanya sendiri.")));
            heroDelaySpin->setAccessibleName(UiLanguage::translate(QStringLiteral("Jeda skill hero")));
            heroDelaySpin->setEnabled(heroClicksSpin->value()>1);
            delayRow->addWidget(delayLabel,1);
            delayRow->addWidget(heroDelaySpin);
            heroSettings->addStretch();
            heroSettings->addLayout(delayRow);
            connect(heroClicksSpin,qOverload<int>(&QSpinBox::valueChanged),heroDelaySpin,
                    [heroDelaySpin](int clicks){ heroDelaySpin->setEnabled(clicks>1); });

            connect(
                skillUp,
                &QToolButton::clicked,
                heroSkillSpin,
                &QSpinBox::stepUp
            );

            connect(
                skillDown,
                &QToolButton::clicked,
                heroSkillSpin,
                &QSpinBox::stepDown
            );

            connect(
                heroSkillSpin,
                qOverload<int>(&QSpinBox::valueChanged),
                heroSkillControl,
                [heroSkillSpin, skillUp, skillDown](int value)
                {
                    skillDown->setEnabled(value > heroSkillSpin->minimum());
                    skillUp->setEnabled(value < heroSkillSpin->maximum());
                }
            );
        }

        QDoubleSpinBox *spellDelaySpin = nullptr;
        QFrame *spellDelayControl = nullptr;

        if (item.type.trimmed().toUpper() == "SPELL")
        {
            spellDelayControl = new QFrame;
            spellDelayControl->setObjectName("LineupSkillControl");

            auto *spellDelayLayout = new QHBoxLayout(spellDelayControl);
            spellDelayLayout->setContentsMargins(8, 4, 8, 4);
            spellDelayLayout->setSpacing(4);

            auto *spellDelayLabel = new QLabel("Jeda spell");
            spellDelayLabel->setObjectName("LineupSkillLabel");

            spellDelaySpin = new ScrollSafeDoubleSpinBox;
            spellDelaySpin->setObjectName("LineupSpellDelaySpin");
            spellDelaySpin->setRange(0.0, 10.0);
            spellDelaySpin->setDecimals(1);
            spellDelaySpin->setSingleStep(0.1);
            spellDelaySpin->setValue(qBound(0.0, item.spellDelaySeconds, 10.0));
            spellDelaySpin->setSuffix(" s");
            spellDelaySpin->setFixedWidth(76);
            spellDelaySpin->setFixedHeight(27);
            spellDelaySpin->setToolTip(
                "Jeda setelah cast dari row spell ini sebelum cast berikutnya. 0.0 = tanpa jeda. Berlaku di legacy battle dan Dynamic Flow."
            );

            spellDelayLayout->addWidget(spellDelayLabel,1);
            spellDelayLayout->addWidget(spellDelaySpin);
        }

        auto *minusButton =
            makeSmallButton("−");


        auto *qtyLabel =
            new QLabel(
                QString::number(
                    item.qty
                )
            );

        qtyLabel->setObjectName(
            "LineupQty"
        );

        qtyLabel->setAlignment(
            Qt::AlignCenter
        );

        qtyLabel->setFixedWidth(
            24
        );

        auto *plusButton =
            makeSmallButton("+");


        auto *upButton =
            makeSmallButton("↑");


        auto *downButton =
            makeSmallButton("↓");


        upButton->setText(QString()); upButton->setIcon(Studio::icon(Studio::Up));
        upButton->setAccessibleName(QStringLiteral("Pindah ke atas")); upButton->setToolTip(QStringLiteral("Pindah ke atas"));
        downButton->setText(QString()); downButton->setIcon(Studio::icon(Studio::Down));
        downButton->setAccessibleName(QStringLiteral("Pindah ke bawah")); downButton->setToolTip(QStringLiteral("Pindah ke bawah"));
        for (auto *control : {minusButton,plusButton,upButton,downButton}) {
            control->setFixedSize(27,27);
            control->setObjectName("IconButton");
        }
        minusButton->setAccessibleName("Kurangi jumlah");
        plusButton->setAccessibleName("Tambah jumlah");
        auto *removeButton=Studio::iconAction(Studio::Trash,QStringLiteral("HAPUS"),true);

        upButton->setEnabled(
            index > 0
        );

        downButton->setEnabled(
            index <
            m_lineup.size() - 1
        );

        connect(
            rowAssetCombo,
            qOverload<int>(&QComboBox::currentIndexChanged),
            this,
            [this, index, rowAssetCombo](int)
            {
                replaceRowAsset(
                    index,
                    rowAssetCombo->currentData().toString()
                );
            }
        );

        if (heroSkillSpin)
        {
            connect(
                heroSkillSpin,
                qOverload<int>(&QSpinBox::valueChanged),
                this,
                [this, index](int value)
                {
                    setHeroSkillAfterSpells(index, value);
                }
            );
        }

        if (heroClicksSpin)
            connect(heroClicksSpin,qOverload<int>(&QSpinBox::valueChanged),this,
                    [this,index](int value){ setHeroSkillClicks(index,value); });
        if (heroDelaySpin)
            connect(heroDelaySpin,qOverload<double>(&QDoubleSpinBox::valueChanged),this,
                    [this,index](double value){ setHeroSkillDelaySeconds(index,value); });

        if (spellDelaySpin)
        {
            connect(
                spellDelaySpin,
                qOverload<double>(&QDoubleSpinBox::valueChanged),
                this,
                [this, index](double value)
                {
                    setSpellDelaySeconds(index, value);
                }
            );
        }

        connect(
            minusButton,
            &QPushButton::clicked,
            this,
            [this, index]()
            {
                changeQty(
                    index,
                    -1
                );
            }
        );

        connect(
            plusButton,
            &QPushButton::clicked,
            this,
            [this, index]()
            {
                changeQty(
                    index,
                    1
                );
            }
        );

        connect(
            upButton,
            &QPushButton::clicked,
            this,
            [this, index]()
            {
                moveItem(
                    index,
                    -1
                );
            }
        );

        connect(
            downButton,
            &QPushButton::clicked,
            this,
            [this, index]()
            {
                moveItem(
                    index,
                    1
                );
            }
        );

        connect(
            removeButton,
            &QPushButton::clicked,
            this,
            [this, index]()
            {
                removeItem(index);
            }
        );

        layout->addWidget(indexLabel,0,0,Qt::AlignVCenter);
        layout->addWidget(preview,0,1,Qt::AlignVCenter);
        layout->addLayout(info,0,2);
        if (heroSkillControl) layout->addWidget(heroSkillControl,1,1,1,3);
        if (spellDelayControl) layout->addWidget(spellDelayControl,1,1,1,3);
        auto *actions=new QHBoxLayout;actions->setSpacing(3);
        actions->addWidget(minusButton);actions->addWidget(qtyLabel);actions->addWidget(plusButton);
        actions->addSpacing(4);actions->addWidget(upButton);actions->addWidget(downButton);actions->addWidget(removeButton);
        layout->addLayout(actions,0,3);

        m_rowsLayout->addWidget(
            row
        );
    }

    m_rowsLayout->addStretch();
}

void LineupPage::saveToProfile()
{
    if (
        m_loading
        ||
        !m_profileManager
    )
    {
        return;
    }

    m_profileManager
        ->saveLineup(
            m_lineup
        );
}

void LineupPage::clearAll()
{
    if (m_lineup.isEmpty())
        return;

    m_lineup.clear();

    renderRows();
    saveToProfile();
}

void LineupPage::moveItem(
    int index,
    int delta
)
{
    const int target =
        index + delta;

    if (delta == 0 || !isEnabled()) return;

    if (
        index < 0
        ||
        index >= m_lineup.size()
        ||
        target < 0
        ||
        target >= m_lineup.size()
    )
    {
        return;
    }

    m_lineup.move(
        index,
        target
    );

    renderRows();
    saveToProfile();
}

void LineupPage::removeItem(
    int index
)
{
    if (
        index < 0
        ||
        index >= m_lineup.size()
    )
    {
        return;
    }

    m_lineup.removeAt(index);

    renderRows();
    saveToProfile();
}

void LineupPage::changeQty(
    int index,
    int delta
)
{
    if (
        index < 0
        ||
        index >= m_lineup.size()
    )
    {
        return;
    }

    m_lineup[index].qty =
        qMax(
            1,
            m_lineup[index].qty
                + delta
        );

    renderRows();
    saveToProfile();
}

void LineupPage::replaceRowAsset(
    int index,
    const QString &assetId
)
{
    if (
        index < 0
        || index >= m_lineup.size()
        || !m_assetLibrary
    )
    {
        return;
    }

    const QString cleanId =
        assetId.trimmed();

    const VisualAsset *asset =
        m_assetLibrary->findById(cleanId);

    if (!asset)
        return;

    LineupItem &item =
        m_lineup[index];

    if (item.assetId == asset->id)
        return;

    const QString oldType =
        item.type.trimmed().toUpper();

    const QString newType =
        typeFromCategory(asset->category);

    item.assetId = asset->id;
    item.category = asset->category;
    item.type = newType;

    if (newType == "HERO")
    {
        item.qty = 1;

        if (oldType != "HERO")
            item.heroSkillAfterSpells = 0;
    }
    else
    {
        item.heroSkillAfterSpells = 0;
    }

    if (newType != "HERO" || oldType != "HERO") {
        item.heroSkillClicks = 1;
        item.heroSkillDelaySeconds = 0.5;
    }

    if (newType == "SPELL" && oldType != "SPELL")
        item.spellDelaySeconds = 0.5;

    saveToProfile();
    renderRows();
}

void LineupPage::setHeroSkillAfterSpells(
    int index,
    int spellCount
)
{
    if (
        index < 0
        || index >= m_lineup.size()
    )
    {
        return;
    }

    LineupItem &item =
        m_lineup[index];

    if (
        item.type.trimmed().toUpper()
        != "HERO"
    )
    {
        return;
    }

    item.heroSkillAfterSpells =
        qMax(0, spellCount);

    saveToProfile();
}

void LineupPage::setHeroSkillClicks(int index, int clicks)
{
    if (m_loading || index < 0 || index >= m_lineup.size()) return;
    auto &item = m_lineup[index];
    if (item.type.trimmed().toUpper() != "HERO") return;
    item.heroSkillClicks = qBound(1, clicks, 10);
    saveToProfile();
}

void LineupPage::setHeroSkillDelaySeconds(int index, double seconds)
{
    if (m_loading || index < 0 || index >= m_lineup.size()) return;
    auto &item = m_lineup[index];
    if (item.type.trimmed().toUpper() != "HERO") return;
    item.heroSkillDelaySeconds = qBound(0.0, seconds, 10.0);
    saveToProfile();
}

void LineupPage::setSpellDelaySeconds(
    int index,
    double seconds
)
{
    if (index < 0 || index >= m_lineup.size())
        return;

    LineupItem &item = m_lineup[index];

    if (item.type.trimmed().toUpper() != "SPELL")
        return;

    item.spellDelaySeconds = qBound(0.0, seconds, 10.0);
    saveToProfile();
}
