#include "VisionEngine.h"
#include "../themes/TealGold.h"
#include "../UiLanguage.h"

#include "AssetLibrary.h"
#include "AutomationConfig.h"

#include <QDialog>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QMutex>
#include <QMutexLocker>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QPushButton>
#include <QVBoxLayout>

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
class RoiSelectorWidget final : public QWidget
{
public:
    explicit RoiSelectorWidget(
        const QImage &image,
        QWidget *parent = nullptr
    )
        : QWidget(parent),
          m_image(image)
    {
        setMouseTracking(true);
        setMinimumSize(400, 225);
        setFocusPolicy(Qt::StrongFocus);
    }

    QRect selectedImageRect() const
    {
        if (
            m_image.isNull()
            ||
            m_selection.width() < 2
            ||
            m_selection.height() < 2
        )
        {
            return QRect();
        }

        const QRectF target =
            imageTargetRect();

        if (
            target.width() <= 0.0
            ||
            target.height() <= 0.0
        )
        {
            return QRect();
        }

        const QRectF clipped =
            QRectF(m_selection)
                .intersected(target);

        if (
            clipped.width() < 2.0
            ||
            clipped.height() < 2.0
        )
        {
            return QRect();
        }

        const double sx =
            static_cast<double>(
                m_image.width()
            )
            /
            target.width();

        const double sy =
            static_cast<double>(
                m_image.height()
            )
            /
            target.height();

        int x =
            qRound(
                (clipped.left()
                    -
                 target.left())
                *
                sx
            );

        int y =
            qRound(
                (clipped.top()
                    -
                 target.top())
                *
                sy
            );

        int w =
            qRound(
                clipped.width()
                *
                sx
            );

        int h =
            qRound(
                clipped.height()
                *
                sy
            );

        x = qBound(
            0,
            x,
            qMax(
                0,
                m_image.width() - 1
            )
        );

        y = qBound(
            0,
            y,
            qMax(
                0,
                m_image.height() - 1
            )
        );

        w = qBound(
            1,
            w,
            m_image.width() - x
        );

        h = qBound(
            1,
            h,
            m_image.height() - y
        );

        return QRect(
            x,
            y,
            w,
            h
        );
    }

protected:
    void paintEvent(
        QPaintEvent *
    ) override
    {
        QPainter painter(this);

        painter.fillRect(
            rect(),
            QColor("#070d13")
        );

        if (m_image.isNull())
            return;

        const QRectF target =
            imageTargetRect();

        painter.setRenderHint(
            QPainter::SmoothPixmapTransform,
            true
        );

        painter.drawImage(
            target,
            m_image
        );

        painter.setPen(
            QPen(
                QColor("#40576b"),
                1
            )
        );

        painter.drawRect(
            target.adjusted(
                0.5,
                0.5,
                -0.5,
                -0.5
            )
        );

        if (
            m_selection.width() >= 2
            &&
            m_selection.height() >= 2
        )
        {
            painter.setBrush(
                QColor(
                    226,
                    183,
                    80,
                    40
                )
            );

            painter.setPen(
                QPen(
                    QColor("#e2b750"),
                    2
                )
            );

            painter.drawRect(
                m_selection.normalized()
            );
        }
    }

    void mousePressEvent(
        QMouseEvent *event
    ) override
    {
        if (
            event->button()
            !=
            Qt::LeftButton
        )
        {
            return;
        }

        const QPoint point =
            event->position()
                .toPoint();

        if (
            !imageTargetRect()
                .contains(point)
        )
        {
            return;
        }

        m_dragging = true;
        m_start = point;
        m_selection =
            QRect(
                m_start,
                m_start
            );

        update();
    }

    void mouseMoveEvent(
        QMouseEvent *event
    ) override
    {
        if (!m_dragging)
            return;

        QPoint point =
            event->position()
                .toPoint();

        const QRectF target =
            imageTargetRect();

        point.setX(
            qBound(
                qRound(target.left()),
                point.x(),
                qRound(target.right())
            )
        );

        point.setY(
            qBound(
                qRound(target.top()),
                point.y(),
                qRound(target.bottom())
            )
        );

        m_selection =
            QRect(
                m_start,
                point
            )
            .normalized();

        update();
    }

    void mouseReleaseEvent(
        QMouseEvent *event
    ) override
    {
        if (
            event->button()
            !=
            Qt::LeftButton
        )
        {
            return;
        }

        if (m_dragging)
        {
            QPoint point =
                event->position()
                    .toPoint();

            const QRectF target =
                imageTargetRect();

            point.setX(
                qBound(
                    qRound(target.left()),
                    point.x(),
                    qRound(target.right())
                )
            );

            point.setY(
                qBound(
                    qRound(target.top()),
                    point.y(),
                    qRound(target.bottom())
                )
            );

            m_selection =
                QRect(
                    m_start,
                    point
                )
                .normalized();

            m_dragging = false;
            update();
        }
    }

private:
    QRectF imageTargetRect() const
    {
        if (m_image.isNull())
            return QRectF();

        const QSizeF available =
            size();

        const QSizeF source =
            m_image.size();

        const double scale =
            qMin(
                available.width()
                    /
                source.width(),
                available.height()
                    /
                source.height()
            );

        const QSizeF targetSize(
            source.width()
                *
            scale,
            source.height()
                *
            scale
        );

        return QRectF(
            (
                available.width()
                    -
                targetSize.width()
            )
                /
            2.0,
            (
                available.height()
                    -
                targetSize.height()
            )
                /
            2.0,
            targetSize.width(),
            targetSize.height()
        );
    }

    QImage m_image;
    bool m_dragging = false;
    QPoint m_start;
    QRect m_selection;
};

class RoiDialog final : public QDialog
{
public:
    explicit RoiDialog(
        const QImage &image,
        const QString &title,
        QWidget *parent = nullptr
    )
        : QDialog(parent)
    {
        setWindowTitle(
            QString(
                "%1 - Drag area, ENTER/SPACE = Save, ESC = Cancel"
            )
            .arg(title)
        );

        setModal(true);
        resize(1100, 690);

        auto *layout =
            new QVBoxLayout(this);

        setObjectName("CropDialog");
        TealGold::dialogHeader(this,layout,"position",title);

        auto *hint =
            new QLabel(
                "Drag kotak hanya pada bagian gambar yang unik dan stabil. ENTER/SPACE untuk simpan, ESC untuk batal."
            );

        hint->setObjectName("HintText");
        hint->setWordWrap(true);

        m_selector =
            new RoiSelectorWidget(
                image,
                this
            );

        auto *buttons =
            new QHBoxLayout;

        auto *cancel =
            new QPushButton(
                "CANCEL"
            );

        auto *save =
            new QPushButton(
                "SAVE CROP"
            );

        cancel->setCursor(
            Qt::PointingHandCursor
        );

        save->setCursor(
            Qt::PointingHandCursor
        );

        buttons->addStretch();
        save->setObjectName("PrimaryButton");
        buttons->addWidget(cancel);
        buttons->addWidget(save);

        layout->addWidget(hint);
        layout->addWidget(
            m_selector,
            1
        );
        layout->addLayout(buttons);

        connect(
            cancel,
            &QPushButton::clicked,
            this,
            &QDialog::reject
        );

        connect(
            save,
            &QPushButton::clicked,
            this,
            [this]()
            {
                acceptIfValid();
            }
        );

        m_selector->setFocus();
    }

    QRect selectedImageRect() const
    {
        return m_selector
            ? m_selector
                ->selectedImageRect()
            : QRect();
    }

protected:
    void keyPressEvent(
        QKeyEvent *event
    ) override
    {
        if (
            event->key()
                ==
            Qt::Key_Return
            ||
            event->key()
                ==
            Qt::Key_Enter
            ||
            event->key()
                ==
            Qt::Key_Space
        )
        {
            acceptIfValid();
            return;
        }

        if (
            event->key()
                ==
            Qt::Key_Escape
        )
        {
            reject();
            return;
        }

        QDialog::keyPressEvent(
            event
        );
    }

private:
    void acceptIfValid()
    {
        if (
            selectedImageRect()
                .isEmpty()
        )
        {
            return;
        }

        accept();
    }

    RoiSelectorWidget *m_selector =
        nullptr;
};


class PointSelectorWidget final : public QWidget
{
public:
    PointSelectorWidget(
        const QImage &image,
        int minCount,
        int maxCount,
        QWidget *parent = nullptr
    )
        : QWidget(parent),
          m_image(image),
          m_minCount(qMax(1, minCount)),
          m_maxCount(qMax(m_minCount, maxCount))
    {
        setMouseTracking(true);
        setMinimumSize(400, 225);
        setFocusPolicy(Qt::StrongFocus);
    }

    QVector<QPoint> selectedImagePoints() const
    {
        QVector<QPoint> result;

        if (m_image.isNull())
            return result;

        const QRectF target =
            imageTargetRect();

        if (
            target.width() <= 0.0
            ||
            target.height() <= 0.0
        )
        {
            return result;
        }

        const double sx =
            static_cast<double>(
                m_image.width()
            )
            /
            target.width();

        const double sy =
            static_cast<double>(
                m_image.height()
            )
            /
            target.height();

        for (
            const QPoint &point :
                m_points
        )
        {
            int x =
                qRound(
                    (
                        point.x()
                        -
                        target.left()
                    )
                    *
                    sx
                );

            int y =
                qRound(
                    (
                        point.y()
                        -
                        target.top()
                    )
                    *
                    sy
                );

            x = qBound(
                0,
                x,
                qMax(
                    0,
                    m_image.width() - 1
                )
            );

            y = qBound(
                0,
                y,
                qMax(
                    0,
                    m_image.height() - 1
                )
            );

            result.append(
                QPoint(x, y)
            );
        }

        return result;
    }

    int count() const
    {
        return m_points.size();
    }

    int minCount() const
    {
        return m_minCount;
    }

    int maxCount() const
    {
        return m_maxCount;
    }

protected:
    void paintEvent(
        QPaintEvent *
    ) override
    {
        QPainter painter(this);

        painter.fillRect(
            rect(),
            QColor("#070d13")
        );

        if (m_image.isNull())
            return;

        const QRectF target =
            imageTargetRect();

        painter.setRenderHint(
            QPainter::SmoothPixmapTransform,
            true
        );

        painter.drawImage(
            target,
            m_image
        );

        painter.setPen(
            QPen(
                QColor("#40576b"),
                1
            )
        );

        painter.drawRect(
            target.adjusted(
                0.5,
                0.5,
                -0.5,
                -0.5
            )
        );

        painter.setRenderHint(
            QPainter::Antialiasing,
            true
        );

        for (
            int i = 0;
            i < m_points.size();
            ++i
        )
        {
            const QPoint point =
                m_points.at(i);

            painter.setPen(
                QPen(
                    QColor("#41d17c"),
                    2
                )
            );

            painter.drawLine(
                point + QPoint(-13, 0),
                point + QPoint(13, 0)
            );

            painter.drawLine(
                point + QPoint(0, -13),
                point + QPoint(0, 13)
            );

            painter.drawEllipse(
                point,
                10,
                10
            );

            painter.setPen(
                QColor("#41d17c")
            );

            painter.drawText(
                point + QPoint(13, -10),
                QString::number(i + 1)
            );
        }

        painter.setPen(
            QColor("#e2b750")
        );

        painter.drawText(
            QPoint(18, 28),
            QString(
                "Points: %1/%2  (minimum %3)"
            )
            .arg(
                m_points.size()
            )
            .arg(
                m_maxCount
            )
            .arg(
                m_minCount
            )
        );
    }

    void mousePressEvent(
        QMouseEvent *event
    ) override
    {
        const QPoint point =
            event
                ->position()
                .toPoint();

        if (
            event->button()
            ==
            Qt::LeftButton
        )
        {
            if (
                m_points.size()
                    <
                m_maxCount
                &&
                imageTargetRect()
                    .contains(point)
            )
            {
                m_points.append(point);
                update();
            }

            return;
        }

        if (
            event->button()
            ==
            Qt::RightButton
        )
        {
            if (!m_points.isEmpty())
            {
                m_points.removeLast();
                update();
            }

            return;
        }
    }

private:
    QRectF imageTargetRect() const
    {
        if (m_image.isNull())
            return QRectF();

        const QSizeF available =
            size();

        const QSizeF source =
            m_image.size();

        const double scale =
            qMin(
                available.width()
                    /
                source.width(),
                available.height()
                    /
                source.height()
            );

        const QSizeF targetSize(
            source.width()
                *
            scale,
            source.height()
                *
            scale
        );

        return QRectF(
            (
                available.width()
                    -
                targetSize.width()
            )
                /
            2.0,
            (
                available.height()
                    -
                targetSize.height()
            )
                /
            2.0,
            targetSize.width(),
            targetSize.height()
        );
    }

    QImage m_image;
    int m_minCount = 1;
    int m_maxCount = 1;
    QVector<QPoint> m_points;
};

class PointsDialog final : public QDialog
{
public:
    PointsDialog(
        const QImage &image,
        const QString &title,
        int minCount,
        int maxCount,
        QWidget *parent = nullptr
    )
        : QDialog(parent)
    {
        setWindowTitle(
            QString(
                "%1 - Left click = Add, Right click = Undo, ENTER/SPACE = Save, ESC = Cancel"
            )
            .arg(title)
        );

        setModal(true);
        resize(1100, 690);

        auto *layout =
            new QVBoxLayout(this);

        setObjectName("PointsDialog");
        TealGold::dialogHeader(this,layout,"target",title);

        auto *hint =
            new QLabel(
                UiLanguage::translate(
                    "Pilih %1 sampai %2 titik. Klik kiri menambah titik, klik kanan membatalkan titik terakhir. Urutan klik disimpan."
                )
                .arg(minCount)
                .arg(maxCount)
            );

        hint->setObjectName("HintText");
        hint->setWordWrap(true);

        m_selector =
            new PointSelectorWidget(
                image,
                minCount,
                maxCount,
                this
            );

        auto *buttons =
            new QHBoxLayout;

        auto *cancel =
            new QPushButton(
                "CANCEL"
            );

        auto *save =
            new QPushButton(
                "SAVE POINTS"
            );

        cancel->setCursor(
            Qt::PointingHandCursor
        );

        save->setCursor(
            Qt::PointingHandCursor
        );

        buttons->addStretch();
        save->setObjectName("PrimaryButton");
        buttons->addWidget(cancel);
        buttons->addWidget(save);

        layout->addWidget(hint);
        layout->addWidget(
            m_selector,
            1
        );
        layout->addLayout(buttons);

        connect(
            cancel,
            &QPushButton::clicked,
            this,
            &QDialog::reject
        );

        connect(
            save,
            &QPushButton::clicked,
            this,
            [this]()
            {
                acceptIfValid();
            }
        );

        m_selector->setFocus();
    }

    QVector<QPoint> selectedImagePoints() const
    {
        return m_selector
            ? m_selector
                ->selectedImagePoints()
            : QVector<QPoint>();
    }

protected:
    void keyPressEvent(
        QKeyEvent *event
    ) override
    {
        if (
            event->key()
                ==
            Qt::Key_Return
            ||
            event->key()
                ==
            Qt::Key_Enter
            ||
            event->key()
                ==
            Qt::Key_Space
        )
        {
            acceptIfValid();
            return;
        }

        if (
            event->key()
                ==
            Qt::Key_Escape
        )
        {
            reject();
            return;
        }

        QDialog::keyPressEvent(
            event
        );
    }

private:
    void acceptIfValid()
    {
        if (!m_selector)
            return;

        if (
            m_selector->count()
                <
            m_selector->minCount()
            ||
            m_selector->count()
                >
            m_selector->maxCount()
        )
        {
            return;
        }

        accept();
    }

    PointSelectorWidget *m_selector =
        nullptr;
};


cv::Mat qImageToBgr(
    const QImage &image
)
{
    if (image.isNull())
        return cv::Mat();

    QImage converted =
        image.convertToFormat(
            QImage::Format_BGR888
        );

    cv::Mat view(
        converted.height(),
        converted.width(),
        CV_8UC3,
        converted.bits(),
        converted.bytesPerLine()
    );

    return view.clone();
}

// Shared, bounded decoded-template cache. No screenshots are cached here.
struct TemplateCacheEntry
{
    cv::Mat image;
    QDateTime modified;
    qint64 fileSize = 0;
    qint64 bytes = 0;
    quint64 used = 0;
};

struct TemplateCache
{
    QMutex mutex;
    QHash<QString, TemplateCacheEntry> entries;
    qint64 bytes = 0;
    quint64 clock = 0;
};

TemplateCache &decodedTemplateCache()
{
    static TemplateCache cache;
    return cache;
}

void clearDecodedTemplateCache()
{
    auto &cache = decodedTemplateCache();
    QMutexLocker lock(&cache.mutex);
    cache.entries.clear();
    cache.bytes = 0;
    cache.clock = 0;
}

cv::Mat readCvImage(const QString &path, int flags)
{
    constexpr qint64 maxBytes = 16 * 1024 * 1024;
    constexpr int maxEntries = 256;
    auto &cache = decodedTemplateCache();
    const QFileInfo info(path);
    if (!info.isFile()) return {};
    const QString key = info.absoluteFilePath() + QLatin1Char('|') + QString::number(flags);
    QMutexLocker lock(&cache.mutex);
    auto found = cache.entries.find(key);
    if (found != cache.entries.end()) {
        if (found->modified == info.lastModified() && found->fileSize == info.size()) {
            found->used = ++cache.clock;
            // A caller may modify its Mat in place. Never expose cached pixels.
            return found->image.clone();
        }
        cache.bytes -= found->bytes;
        cache.entries.erase(found);
    }
    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly)) return {};
    const QByteArray bytes = file.readAll();
    if (bytes.isEmpty()) return {};
    const std::vector<uchar> buffer(bytes.begin(), bytes.end());
    cv::Mat image = cv::imdecode(buffer, flags);
    if (image.empty()) return image;
    const qint64 decodedBytes = static_cast<qint64>(image.total() * image.elemSize());
    if (decodedBytes <= 0 || decodedBytes > maxBytes) return image;
    const QFileInfo after(info.absoluteFilePath());
    if (after.size() != info.size() || after.lastModified() != info.lastModified()) return image;
    while (!cache.entries.isEmpty() &&
           (cache.bytes + decodedBytes > maxBytes || cache.entries.size() >= maxEntries)) {
        auto victim = cache.entries.begin();
        for (auto it = cache.entries.begin(); it != cache.entries.end(); ++it)
            if (it->used < victim->used) victim = it;
        cache.bytes -= victim->bytes;
        cache.entries.erase(victim);
    }
    cache.entries.insert(key, TemplateCacheEntry{image.clone(), info.lastModified(),
                                                info.size(), decodedBytes, ++cache.clock});
    cache.bytes += decodedBytes;
    return image;
}

cv::Mat scaledTemplate(
    const cv::Mat &source,
    const VisualAsset &asset,
    int screenWidth,
    int screenHeight
)
{
    if (source.empty())
        return source;

    const QStringList parts =
        asset.captureResolution
            .toLower()
            .trimmed()
            .split('x');

    if (parts.size() != 2)
        return source;

    bool okW = false;
    bool okH = false;

    const int sourceWidth =
        parts.at(0)
            .toInt(&okW);

    const int sourceHeight =
        parts.at(1)
            .toInt(&okH);

    if (
        !okW
        ||
        !okH
        ||
        sourceWidth <= 0
        ||
        sourceHeight <= 0
    )
    {
        return source;
    }

    const double sx =
        static_cast<double>(
            screenWidth
        )
        /
        sourceWidth;

    const double sy =
        static_cast<double>(
            screenHeight
        )
        /
        sourceHeight;

    const int newWidth =
        qMax(
            1,
            qRound(
                source.cols
                *
                sx
            )
        );

    const int newHeight =
        qMax(
            1,
            qRound(
                source.rows
                *
                sy
            )
        );

    if (
        newWidth == source.cols
        &&
        newHeight == source.rows
    )
    {
        return source;
    }

    cv::Mat resized;

    cv::resize(
        source,
        resized,
        cv::Size(
            newWidth,
            newHeight
        ),
        0.0,
        0.0,
        (
            sx < 1.0
            ||
            sy < 1.0
        )
            ? cv::INTER_AREA
            : cv::INTER_CUBIC
    );

    return resized;
}

double redRatio(
    const cv::Mat &bgr
)
{
    if (bgr.empty())
        return 0.0;

    cv::Mat hsv;

    cv::cvtColor(
        bgr,
        hsv,
        cv::COLOR_BGR2HSV
    );

    cv::Mat red1;
    cv::Mat red2;
    cv::Mat red;

    cv::inRange(
        hsv,
        cv::Scalar(0, 90, 70),
        cv::Scalar(
            12,
            255,
            255
        ),
        red1
    );

    cv::inRange(
        hsv,
        cv::Scalar(
            168,
            90,
            70
        ),
        cv::Scalar(
            179,
            255,
            255
        ),
        red2
    );

    cv::bitwise_or(
        red1,
        red2,
        red
    );

    return
        static_cast<double>(
            cv::countNonZero(red)
        )
        /
        static_cast<double>(
            red.rows
            *
            red.cols
        );
}

bool validateColorSensitiveMatch(
    const cv::Mat &live,
    const cv::Mat &templ
)
{
    if (
        live.empty()
        ||
        templ.empty()
        ||
        live.size() != templ.size()
        ||
        live.type() != templ.type()
    )
    {
        return false;
    }

    cv::Mat corr;

    cv::matchTemplate(
        live,
        templ,
        corr,
        cv::TM_CCOEFF_NORMED
    );

    const double colorCorr =
        static_cast<double>(
            corr.at<float>(0, 0)
        );

    const double liveRed =
        redRatio(live);

    const double templateRed =
        redRatio(templ);

    const double extraRed =
        liveRed
        -
        templateRed;

    const bool redState =
        liveRed >= 0.012
        &&
        extraRed >= 0.008
        &&
        liveRed
            >=
        (
            templateRed * 1.45
            +
            0.004
        );

    cv::Mat liveHsv;
    cv::Mat templateHsv;

    cv::cvtColor(
        live,
        liveHsv,
        cv::COLOR_BGR2HSV
    );

    cv::cvtColor(
        templ,
        templateHsv,
        cv::COLOR_BGR2HSV
    );

    double deltaSum = 0.0;
    int deltaCount = 0;

    double valueOnlySum = 0.0;
    int valueOnlyCount = 0;

    for (
        int y = 0;
        y < liveHsv.rows;
        ++y
    )
    {
        const cv::Vec3b *liveRow =
            liveHsv.ptr<cv::Vec3b>(y);

        const cv::Vec3b *templateRow =
            templateHsv.ptr<cv::Vec3b>(y);

        for (
            int x = 0;
            x < liveHsv.cols;
            ++x
        )
        {
            const int liveH =
                liveRow[x][0];

            const int templateH =
                templateRow[x][0];

            int hueDiff =
                std::abs(
                    liveH
                    -
                    templateH
                );

            hueDiff =
                qMin(
                    hueDiff,
                    180 - hueDiff
                );

            const double hue =
                static_cast<double>(
                    hueDiff
                )
                /
                90.0;

            const double saturation =
                static_cast<double>(
                    std::abs(
                        static_cast<int>(
                            liveRow[x][1]
                        )
                        -
                        static_cast<int>(
                            templateRow[x][1]
                        )
                    )
                )
                /
                255.0;

            const double value =
                static_cast<double>(
                    std::abs(
                        static_cast<int>(
                            liveRow[x][2]
                        )
                        -
                        static_cast<int>(
                            templateRow[x][2]
                        )
                    )
                )
                /
                255.0;

            if (
                liveRow[x][1] >= 45
                ||
                templateRow[x][1] >= 45
            )
            {
                deltaSum +=
                    0.50 * hue
                    +
                    0.35 * saturation
                    +
                    0.15 * value;

                ++deltaCount;
            }

            valueOnlySum += value;
            ++valueOnlyCount;
        }
    }

    const double hsvSimilarity =
        deltaCount > 0
            ? 1.0
                -
              (
                  deltaSum
                  /
                  deltaCount
              )
            : 1.0
                -
              (
                  valueOnlyCount > 0
                      ? valueOnlySum
                            /
                        valueOnlyCount
                      : 1.0
              );

    return
        !redState
        &&
        colorCorr >= 0.62
        &&
        hsvSimilarity >= 0.72;
}

QStringList imagePaths(
    const VisualAsset &asset
)
{
    QStringList result;

    if (
        asset.primaryExists
        &&
        !asset.imagePath.isEmpty()
    )
    {
        result << asset.imagePath;
    }

    for (
        const QString &path :
            asset.templatePaths
    )
    {
        if (
            QFileInfo::exists(path)
            &&
            !result.contains(path)
        )
        {
            result << path;
        }
    }

    return result;
}

struct MultiVisionCandidate
{
    VisionMatch match;
    QRect rect;
};

QVector<VisionMatch> detectAssetMultiMatches(
    const VisualAsset &asset,
    const QImage &screenImage,
    const QString &scopeOverride,
    int maxMatches
)
{
    QVector<VisionMatch> output;

    if (screenImage.isNull())
        return output;

    cv::Mat screen =
        qImageToBgr(
            screenImage
        );

    if (screen.empty())
        return output;

    const int screenWidth =
        screen.cols;

    const int screenHeight =
        screen.rows;

    int x0 = 0;
    int y0 = 0;
    int x1 = screenWidth;
    int y1 = screenHeight;

    const QString effectiveScope =
        scopeOverride.isEmpty()
            ? asset.searchScope
            : scopeOverride;

    if (
        asset.hasSearchRegion
        &&
        !asset.searchRegion.isEmpty()
    )
    {
        x0 =
            qBound(
                0,
                asset.searchRegion.x(),
                qMax(
                    0,
                    screenWidth - 1
                )
            );

        y0 =
            qBound(
                0,
                asset.searchRegion.y(),
                qMax(
                    0,
                    screenHeight - 1
                )
            );

        x1 =
            qBound(
                x0 + 1,
                x0
                    +
                asset.searchRegion.width(),
                screenWidth
            );

        y1 =
            qBound(
                y0 + 1,
                y0
                    +
                asset.searchRegion.height(),
                screenHeight
            );
    }
    else if (
        effectiveScope
            .trimmed()
            .toLower()
        ==
        "battle_bar"
    )
    {
        y0 =
            static_cast<int>(
                screenHeight
                *
                0.76
            );
    }

    if (
        x1 <= x0
        ||
        y1 <= y0
    )
    {
        return output;
    }

    const cv::Rect searchRect(
        x0,
        y0,
        x1 - x0,
        y1 - y0
    );

    cv::Mat crop =
        screen(searchRect);

    cv::Mat gray;

    cv::cvtColor(
        crop,
        gray,
        cv::COLOR_BGR2GRAY
    );

    const double confidence =
        qBound(
            0.10,
            asset.confidence,
            0.99
        );

    const bool colorSensitive =
        asset.role == "upgrade_gold"
        ||
        asset.role == "upgrade_elixir";

    QVector<MultiVisionCandidate> candidates;

    for (
        const QString &path :
            imagePaths(asset)
    )
    {
        cv::Mat templateGray =
            readCvImage(
                path,
                cv::IMREAD_GRAYSCALE
            );

        if (templateGray.empty())
            continue;

        templateGray =
            scaledTemplate(
                templateGray,
                asset,
                screenWidth,
                screenHeight
            );

        const int templateWidth =
            templateGray.cols;

        const int templateHeight =
            templateGray.rows;

        if (
            templateWidth <= 0
            ||
            templateHeight <= 0
            ||
            templateWidth > gray.cols
            ||
            templateHeight > gray.rows
        )
        {
            continue;
        }

        cv::Mat match;

        cv::matchTemplate(
            gray,
            templateGray,
            match,
            cv::TM_CCOEFF_NORMED
        );

        cv::Mat working =
            match.clone();

        cv::Mat templateColor;

        if (colorSensitive)
        {
            templateColor =
                readCvImage(
                    path,
                    cv::IMREAD_COLOR
                );

            if (!templateColor.empty())
            {
                templateColor =
                    scaledTemplate(
                        templateColor,
                        asset,
                        screenWidth,
                        screenHeight
                    );

                if (
                    templateColor.cols
                        !=
                    templateWidth
                    ||
                    templateColor.rows
                        !=
                    templateHeight
                )
                {
                    cv::resize(
                        templateColor,
                        templateColor,
                        cv::Size(
                            templateWidth,
                            templateHeight
                        ),
                        0.0,
                        0.0,
                        cv::INTER_AREA
                    );
                }
            }
        }

        // Ambil peak berulang pada template yang sama. Area peak langsung
        // disuppress agar satu ikon tidak dihitung berkali-kali.
        for (
            int iteration = 0;
            iteration < 64;
            ++iteration
        )
        {
            double score = 0.0;
            cv::Point location;

            cv::minMaxLoc(
                working,
                nullptr,
                &score,
                nullptr,
                &location
            );

            if (score < confidence)
                break;

            const int suppressRadiusX =
                qMax(
                    6,
                    templateWidth * 3 / 5
                );

            const int suppressRadiusY =
                qMax(
                    6,
                    templateHeight * 3 / 5
                );

            const int sx0 =
                qMax(
                    0,
                    location.x
                        -
                    suppressRadiusX
                );

            const int sy0 =
                qMax(
                    0,
                    location.y
                        -
                    suppressRadiusY
                );

            const int sx1 =
                qMin(
                    working.cols,
                    location.x
                        +
                    suppressRadiusX
                        +
                    1
                );

            const int sy1 =
                qMin(
                    working.rows,
                    location.y
                        +
                    suppressRadiusY
                        +
                    1
                );

            if (
                sx1 > sx0
                &&
                sy1 > sy0
            )
            {
                working(
                    cv::Rect(
                        sx0,
                        sy0,
                        sx1 - sx0,
                        sy1 - sy0
                    )
                )
                .setTo(
                    cv::Scalar(-1.0)
                );
            }

            if (
                colorSensitive
                &&
                templateColor.empty()
            )
            {
                continue;
            }

            if (colorSensitive)
            {
                const cv::Rect liveRect(
                    location.x,
                    location.y,
                    templateWidth,
                    templateHeight
                );

                cv::Mat live =
                    crop(liveRect);

                if (
                    !validateColorSensitiveMatch(
                        live,
                        templateColor
                    )
                )
                {
                    continue;
                }
            }

            VisionMatch vision;
            vision.found = true;
            vision.x =
                x0
                +
                location.x
                +
                templateWidth / 2;

            vision.y =
                y0
                +
                location.y
                +
                templateHeight / 2;

            vision.score =
                score;

            vision.templatePath =
                path;

            MultiVisionCandidate candidate;
            candidate.match =
                vision;

            candidate.rect =
                QRect(
                    x0
                        +
                    location.x,
                    y0
                        +
                    location.y,
                    templateWidth,
                    templateHeight
                );

            candidates.append(
                candidate
            );
        }
    }

    std::sort(
        candidates.begin(),
        candidates.end(),
        [](
            const MultiVisionCandidate &left,
            const MultiVisionCandidate &right
        )
        {
            return
                left.match.score
                >
                right.match.score;
        }
    );

    QVector<MultiVisionCandidate> unique;

    for (
        const MultiVisionCandidate &candidate :
            candidates
    )
    {
        bool duplicate =
            false;

        for (
            const MultiVisionCandidate &kept :
            unique
        )
        {
            const QRect overlap =
                candidate.rect
                    .intersected(
                        kept.rect
                    );

            const int candidateArea =
                candidate.rect.width()
                *
                candidate.rect.height();

            const int keptArea =
                kept.rect.width()
                *
                kept.rect.height();

            const int overlapArea =
                overlap.isEmpty()
                    ? 0
                    : overlap.width()
                        *
                      overlap.height();

            const int minArea =
                qMax(
                    1,
                    qMin(
                        candidateArea,
                        keptArea
                    )
                );

            const double overlapRatio =
                static_cast<double>(
                    overlapArea
                )
                /
                static_cast<double>(
                    minArea
                );

            const int dx =
                qAbs(
                    candidate.match.x
                    -
                    kept.match.x
                );

            const int dy =
                qAbs(
                    candidate.match.y
                    -
                    kept.match.y
                );

            const int closeX =
                qMax(
                    12,
                    qMax(
                        candidate.rect.width(),
                        kept.rect.width()
                    )
                    /
                    2
                );

            const int closeY =
                qMax(
                    12,
                    qMax(
                        candidate.rect.height(),
                        kept.rect.height()
                    )
                    /
                    2
                );

            if (
                overlapRatio >= 0.35
                ||
                (
                    dx <= closeX
                    &&
                    dy <= closeY
                )
            )
            {
                duplicate =
                    true;
                break;
            }
        }

        if (duplicate)
            continue;

        unique.append(
            candidate
        );

        if (
            maxMatches > 0
            &&
            unique.size()
                >=
            maxMatches
        )
        {
            break;
        }
    }

    std::sort(
        unique.begin(),
        unique.end(),
        [](
            const MultiVisionCandidate &left,
            const MultiVisionCandidate &right
        )
        {
            if (
                left.match.x
                !=
                right.match.x
            )
            {
                return
                    left.match.x
                    <
                    right.match.x;
            }

            if (
                left.match.y
                !=
                right.match.y
            )
            {
                return
                    left.match.y
                    <
                    right.match.y;
            }

            return
                left.match.score
                >
                right.match.score;
        }
    );

    output.reserve(
        unique.size()
    );

    for (
        const MultiVisionCandidate &candidate :
            unique
    )
    {
        output.append(
            candidate.match
        );
    }

    return output;
}
}

VisionEngine::VisionEngine(
    ProfileManager *profileManager,
    AssetLibrary *assetLibrary,
    QObject *parent
)
    : QObject(parent),
      m_profileManager(profileManager),
      m_assetLibrary(assetLibrary)
{
    if (m_assetLibrary)
        connect(m_assetLibrary, &AssetLibrary::reloaded, this,
                []() { clearDecodedTemplateCache(); }, Qt::DirectConnection);
}

QString VisionEngine::adbPath() const
{
    if (!m_profileManager)
        return QString();

    return m_profileManager
        ->loadConfig()
        .adbPath
        .trimmed();
}

QString VisionEngine::adbDevice() const
{
    if (!m_profileManager)
        return QString();

    return QString(
        "127.0.0.1:%1"
    )
    .arg(
        m_profileManager
            ->loadConfig()
            .port
    );
}

bool VisionEngine::ensureAdbConnected(
    QString *error
) const
{
    const QString adb =
        adbPath();

    const QString device =
        adbDevice();

    if (
        adb.isEmpty()
        ||
        !QFileInfo::exists(adb)
    )
    {
        if (error)
        {
            *error =
                QString(
                    "ADB tidak ditemukan:\n%1"
                )
                .arg(adb);
        }

        return false;
    }

    QProcess connectProcess;

    connectProcess.start(
        adb,
        {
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

        if (error)
        {
            *error =
                QString(
                    "Timeout saat connect ADB ke %1."
                )
                .arg(device);
        }

        return false;
    }

    QProcess devicesProcess;

    devicesProcess.start(
        adb,
        {"devices"}
    );

    if (
        !devicesProcess
            .waitForFinished(
                10000
            )
    )
    {
        devicesProcess.kill();

        if (error)
        {
            *error =
                "Timeout saat membaca adb devices.";
        }

        return false;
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

    if (
        !connected
        &&
        error
    )
    {
        *error =
            QString(
                "ADB offline.\nDevice: %1\n\n%2"
            )
            .arg(
                device,
                output.trimmed()
            );
    }

    return connected;
}

QImage VisionEngine::captureScreenshot(QString *error) const
{
    if (error) error->clear();
    if (!m_profileManager) {
        if (error) *error = "Profile manager tidak tersedia.";
        return {};
    }
    const auto config = m_profileManager->loadConfig();
    const QString adb = config.adbPath.trimmed();
    const QString device = QString("127.0.0.1:%1").arg(config.port);
    if (adb.isEmpty() || !QFileInfo::exists(adb)) {
        if (error) *error = QString("ADB tidak ditemukan: %1").arg(adb);
        return {};
    }

    // A successful, freshly decoded screencap is already evidence that this
    // device is connected. Avoid two extra adb processes on every capture.
    QString failure;
    bool reconnect = false;
    const auto capture = [&]() -> QImage {
        reconnect = false;
        QProcess process;
        process.start(adb, {"-s", device, "exec-out", "screencap", "-p"});
        if (!process.waitForStarted(5000)) {
            failure = "ADB screenshot gagal start: " + process.errorString();
            return {};
        }
        if (!process.waitForFinished(15000)) {
            process.kill();
            process.waitForFinished(1000);
            failure = "Timeout saat mengambil screenshot ADB.";
            return {};
        }
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            failure = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            if (failure.isEmpty())
                failure = QString("Screenshot ADB exit code %1.").arg(process.exitCode());
            reconnect = true;
            return {};
        }
        const QImage image = QImage::fromData(process.readAllStandardOutput(), "PNG");
        if (image.isNull()) {
            failure = "Data screenshot ADB kosong atau bukan PNG.";
            return {};
        }
        return image;
    };

    QImage image = capture();
    if (!image.isNull()) return image;
    if (reconnect) {
        // Preserve recovery when a device is genuinely disconnected.
        QString connectError;
        if (ensureAdbConnected(&connectError)) {
            image = capture();
            if (!image.isNull()) return image;
        } else if (!connectError.isEmpty()) {
            failure = connectError;
        }
    }
    if (error) *error = failure;
    return {};
}

VisionCropResult VisionEngine::captureCrop(
    QWidget *parent,
    const QString &title,
    QString *error
) const
{
    const QImage screenshot =
        captureScreenshot(
            error
        );

    if (screenshot.isNull())
        return VisionCropResult();

    return selectCrop(
        parent,
        screenshot,
        title
    );
}

VisionCropResult VisionEngine::selectCrop(
    QWidget *parent,
    const QImage &screenshot,
    const QString &title
) const
{
    VisionCropResult result;

    if (screenshot.isNull())
        return result;

    RoiDialog dialog(
        screenshot,
        title,
        parent
    );

    if (
        dialog.exec()
        !=
        QDialog::Accepted
    )
    {
        return result;
    }

    const QRect rect =
        dialog.selectedImageRect();

    if (rect.isEmpty())
        return result;

    const QImage crop =
        screenshot.copy(rect);

    if (crop.isNull())
        return result;

    result.accepted = true;
    result.image = crop;
    result.selection = rect;

    result.captureResolution =
        QString(
            "%1x%2"
        )
        .arg(
            screenshot.width()
        )
        .arg(
            screenshot.height()
        );

    return result;
}

VisionPointResult VisionEngine::selectPoint(
    QWidget *parent,
    const QImage &screenshot,
    const QString &title
) const
{
    VisionPointResult result;

    const VisionPointsResult points =
        selectPoints(
            parent,
            screenshot,
            title,
            1,
            1
        );

    if (
        !points.accepted
        ||
        points.points.isEmpty()
    )
    {
        return result;
    }

    result.accepted = true;
    result.point =
        points.points.first();

    result.captureResolution =
        points.captureResolution;

    return result;
}

VisionPointsResult VisionEngine::selectPoints(
    QWidget *parent,
    const QImage &screenshot,
    const QString &title,
    int minCount,
    int maxCount
) const
{
    VisionPointsResult result;

    if (screenshot.isNull())
        return result;

    minCount =
        qMax(
            1,
            minCount
        );

    maxCount =
        qMax(
            minCount,
            maxCount
        );

    PointsDialog dialog(
        screenshot,
        title,
        minCount,
        maxCount,
        parent
    );

    if (
        dialog.exec()
        !=
        QDialog::Accepted
    )
    {
        return result;
    }

    const QVector<QPoint> points =
        dialog.selectedImagePoints();

    if (
        points.size() < minCount
        ||
        points.size() > maxCount
    )
    {
        return result;
    }

    result.accepted = true;
    result.points = points;

    result.captureResolution =
        QString(
            "%1x%2"
        )
        .arg(
            screenshot.width()
        )
        .arg(
            screenshot.height()
        );

    return result;
}

VisionMatch VisionEngine::detectAsset(
    const QString &assetId,
    QString *error,
    const QString &scopeOverride
) const
{
    const QImage screenshot =
        captureScreenshot(
            error
        );

    if (screenshot.isNull())
        return VisionMatch();

    return detectAssetOnImage(
        assetId,
        screenshot,
        error,
        scopeOverride
    );
}

VisionMatch VisionEngine::detectAssetOnImage(
    const QString &assetId,
    const QImage &screenImage,
    QString *error,
    const QString &scopeOverride
) const
{
    VisionMatch best;

    if (
        !m_assetLibrary
        ||
        screenImage.isNull()
    )
    {
        return best;
    }

    const VisualAsset *assetPtr =
        m_assetLibrary
            ->findById(
                assetId
            );

    if (!assetPtr)
    {
        if (error)
        {
            *error =
                QString(
                    "Asset tidak ditemukan: %1"
                )
                .arg(assetId);
        }

        return best;
    }

    const VisualAsset asset =
        *assetPtr;

    cv::Mat screen =
        qImageToBgr(
            screenImage
        );

    if (screen.empty())
    {
        if (error)
            *error = "Screenshot kosong.";

        return best;
    }

    const int screenWidth =
        screen.cols;

    const int screenHeight =
        screen.rows;

    int x0 = 0;
    int y0 = 0;
    int x1 = screenWidth;
    int y1 = screenHeight;

    const QString effectiveScope =
        scopeOverride.isEmpty()
            ? asset.searchScope
            : scopeOverride;

    if (
        asset.hasSearchRegion
        &&
        !asset.searchRegion.isEmpty()
    )
    {
        x0 =
            qBound(
                0,
                asset.searchRegion.x(),
                qMax(
                    0,
                    screenWidth - 1
                )
            );

        y0 =
            qBound(
                0,
                asset.searchRegion.y(),
                qMax(
                    0,
                    screenHeight - 1
                )
            );

        x1 =
            qBound(
                x0 + 1,
                x0
                    +
                asset.searchRegion.width(),
                screenWidth
            );

        y1 =
            qBound(
                y0 + 1,
                y0
                    +
                asset.searchRegion.height(),
                screenHeight
            );
    }
    else if (
        effectiveScope
            .trimmed()
            .toLower()
        ==
        "battle_bar"
    )
    {
        y0 =
            static_cast<int>(
                screenHeight
                *
                0.76
            );
    }

    if (
        x1 <= x0
        ||
        y1 <= y0
    )
    {
        return best;
    }

    const cv::Rect searchRect(
        x0,
        y0,
        x1 - x0,
        y1 - y0
    );

    cv::Mat crop =
        screen(searchRect);

    cv::Mat gray;

    cv::cvtColor(
        crop,
        gray,
        cv::COLOR_BGR2GRAY
    );

    const double confidence =
        qBound(
            0.10,
            asset.confidence,
            0.99
        );

    const bool colorSensitive =
        asset.role == "upgrade_gold"
        ||
        asset.role == "upgrade_elixir";

    const bool usePriority = asset.usesVariantPriority();
    QStringList candidates = imagePaths(asset);
    if (usePriority) {
        std::stable_sort(candidates.begin(), candidates.end(), [&asset](const QString &a, const QString &b) {
            return asset.priorityForPath(a) < asset.priorityForPath(b);
        });
    }
    for (const QString &path : candidates)
    {
        const int priority = usePriority ? asset.priorityForPath(path) : 1;
        // Once a valid match exists, skip all lower-priority groups.
        if (usePriority && best.found && priority > best.variantPriority) break;
        cv::Mat templateGray =
            readCvImage(
                path,
                cv::IMREAD_GRAYSCALE
            );

        if (templateGray.empty())
            continue;

        templateGray =
            scaledTemplate(
                templateGray,
                asset,
                screenWidth,
                screenHeight
            );

        const int templateWidth =
            templateGray.cols;

        const int templateHeight =
            templateGray.rows;

        if (
            templateWidth <= 0
            ||
            templateHeight <= 0
            ||
            templateWidth > gray.cols
            ||
            templateHeight > gray.rows
        )
        {
            continue;
        }

        cv::Mat match;

        cv::matchTemplate(
            gray,
            templateGray,
            match,
            cv::TM_CCOEFF_NORMED
        );

        double score = 0.0;
        cv::Point location;

        cv::minMaxLoc(
            match,
            nullptr,
            &score,
            nullptr,
            &location
        );

        if (score < confidence)
            continue;

        if (colorSensitive)
        {
            cv::Mat templateColor =
                readCvImage(
                    path,
                    cv::IMREAD_COLOR
                );

            if (templateColor.empty())
                continue;

            templateColor =
                scaledTemplate(
                    templateColor,
                    asset,
                    screenWidth,
                    screenHeight
                );

            if (
                templateColor.cols
                    !=
                templateWidth
                ||
                templateColor.rows
                    !=
                templateHeight
            )
            {
                cv::resize(
                    templateColor,
                    templateColor,
                    cv::Size(
                        templateWidth,
                        templateHeight
                    ),
                    0.0,
                    0.0,
                    cv::INTER_AREA
                );
            }

            const cv::Rect liveRect(
                location.x,
                location.y,
                templateWidth,
                templateHeight
            );

            cv::Mat live =
                crop(liveRect);

            if (
                !validateColorSensitiveMatch(
                    live,
                    templateColor
                )
            )
            {
                continue;
            }
        }

        if (
            !best.found
            ||
            score > best.score
        )
        {
            best.found = true;
            best.x =
                x0
                +
                location.x
                +
                templateWidth / 2;

            best.y =
                y0
                +
                location.y
                +
                templateHeight / 2;

            best.score = score;
            best.templatePath = path;
            best.variantPriority = priority;
        }
    }

    return best;
}

QVector<VisionMatch>
VisionEngine::detectAssetMatchesOnImage(
    const QString &assetId,
    const QImage &screenImage,
    QString *error,
    const QString &scopeOverride,
    int maxMatches
) const
{
    QVector<VisionMatch> result;

    if (
        !m_assetLibrary
        ||
        screenImage.isNull()
    )
    {
        return result;
    }

    const VisualAsset *assetPtr =
        m_assetLibrary
            ->findById(
                assetId
            );

    if (!assetPtr)
    {
        if (error)
        {
            *error =
                QString(
                    "Asset tidak ditemukan: %1"
                )
                .arg(assetId);
        }

        return result;
    }

    return detectAssetMultiMatches(
        *assetPtr,
        screenImage,
        scopeOverride,
        qMax(0, maxMatches)
    );
}

UpgradeMoreButtonState VisionEngine::detectUpgradeMoreResourceState(
    const QString &role,
    const QImage &screenImage,
    const UpgradeMoreButtonState *reference,
    const QJsonArray &costArea,
    const QJsonObject &colorConfig,
    QString *diagnostic
) const
{
    UpgradeMoreButtonState best;
    if (diagnostic) diagnostic->clear();
    int strictCandidates = 0;
    int iconColorRejected = 0;
    int iconShapeRejected = 0;

    if (
        !m_assetLibrary
        ||
        screenImage.isNull()
    )
    {
        return best;
    }

    const QString normalizedRole =
        role.trimmed().toLower();

    if (
        normalizedRole != "upgrade_gold"
        &&
        normalizedRole != "upgrade_elixir"
    )
    {
        return best;
    }

    cv::Mat screen =
        qImageToBgr(screenImage);

    if (screen.empty())
        return best;

    cv::Mat grayScreen;
    cv::cvtColor(
        screen,
        grayScreen,
        cv::COLOR_BGR2GRAY
    );

    const int screenWidth = screen.cols;
    const int screenHeight = screen.rows;

    const QList<VisualAsset> assets =
        m_assetLibrary->assetsForRole(
            normalizedRole
        );

    for (const VisualAsset &asset : assets)
    {
        if (!asset.enabled)
            continue;

        const double requiredScore = qBound(0.35, asset.confidence, 0.99);

        for (const QString &path : imagePaths(asset))
        {
            cv::Mat templateColor =
                readCvImage(
                    path,
                    cv::IMREAD_COLOR
                );

            if (templateColor.empty())
                continue;

            templateColor =
                scaledTemplate(
                    templateColor,
                    asset,
                    screenWidth,
                    screenHeight
                );

            const int th = templateColor.rows;
            const int tw = templateColor.cols;

            if (
                th < 12
                ||
                tw < 12
                ||
                th > screenHeight
                ||
                tw > screenWidth
            )
            {
                continue;
            }

            cv::Mat templateGray;
            cv::cvtColor(
                templateColor,
                templateGray,
                cv::COLOR_BGR2GRAY
            );

            cv::Mat mask(
                th,
                tw,
                CV_8UC1,
                cv::Scalar(255)
            );

            const int mx0 =
                qMax(
                    0,
                    static_cast<int>(
                        std::lround(
                            tw * 0.03
                        )
                    )
                );

            const int mx1 =
                qMin(
                    tw,
                    static_cast<int>(
                        std::lround(
                            tw * 0.73
                        )
                    )
                );

            const int my0 =
                qMax(
                    0,
                    static_cast<int>(
                        std::lround(
                            th * 0.01
                        )
                    )
                );

            const int my1 =
                qMin(
                    th,
                    static_cast<int>(
                        std::lround(
                            th * 0.30
                        )
                    )
                );

            if (
                mx1 > mx0
                &&
                my1 > my0
            )
            {
                mask(
                    cv::Rect(
                        mx0,
                        my0,
                        mx1 - mx0,
                        my1 - my0
                    )
                ).setTo(0);
            }

            if (AutomationConfig::validUpgradeMoreCostRect(costArea)) {
                const int x0=qBound(0,qRound(costArea[0].toDouble()*tw),tw-1);
                const int y0=qBound(0,qRound(costArea[1].toDouble()*th),th-1);
                const int x1=qBound(x0+1,qRound((costArea[0].toDouble()+costArea[2].toDouble())*tw),tw);
                const int y1=qBound(y0+1,qRound((costArea[1].toDouble()+costArea[3].toDouble())*th),th);
                mask(cv::Rect(x0,y0,x1-x0,y1-y0)).setTo(0);
            }

            cv::Mat correlation;
            int offsetY = 0;

            try
            {
                cv::matchTemplate(
                    grayScreen,
                    templateGray,
                    correlation,
                    cv::TM_CCOEFF_NORMED,
                    mask
                );
            }
            catch (const cv::Exception &)
            {
                const int ay0 =
                    qMax(
                        0,
                        static_cast<int>(
                            std::lround(
                                th * 0.30
                            )
                        )
                    );

                const cv::Mat anchor =
                    templateGray(
                        cv::Rect(
                            0,
                            ay0,
                            tw,
                            th - ay0
                        )
                    );

                if (
                    anchor.empty()
                    ||
                    anchor.rows > screenHeight
                    ||
                    anchor.cols > screenWidth
                )
                {
                    continue;
                }

                cv::matchTemplate(
                    grayScreen,
                    anchor,
                    correlation,
                    cv::TM_CCOEFF_NORMED
                );

                offsetY = ay0;
            }

            // Flat/masked regions may yield NaN/Inf with normalized correlation.
            cv::patchNaNs(correlation, -1.0);
            correlation.setTo(-1.0f, correlation > 1.0001f);
            cv::Mat work = correlation.clone();

            struct Candidate
            {
                double score = 0.0;
                int x = 0;
                int y = 0;
            };

            QVector<Candidate> candidates;

            for (int index = 0; index < 12; ++index)
            {
                double score = 0.0;
                cv::Point location;

                cv::minMaxLoc(
                    work,
                    nullptr,
                    &score,
                    nullptr,
                    &location
                );

                if (score < requiredScore)
                    break;

                const int x = location.x;
                const int y = location.y - offsetY;

                if (
                    x >= 0
                    &&
                    y >= 0
                    &&
                    x + tw <= screenWidth
                    &&
                    y + th <= screenHeight
                )
                {
                    candidates.append(
                        Candidate{
                            score,
                            x,
                            y
                        }
                    );
                }

                const int sx0 =
                    qMax(
                        0,
                        static_cast<int>(
                            location.x - tw * 0.55
                        )
                    );

                const int sx1 =
                    qMin(
                        work.cols,
                        static_cast<int>(
                            location.x + tw * 0.55
                        ) + 1
                    );

                const int sy0 =
                    qMax(
                        0,
                        static_cast<int>(
                            location.y - th * 0.55
                        )
                    );

                const int sy1 =
                    qMin(
                        work.rows,
                        static_cast<int>(
                            location.y + th * 0.55
                        ) + 1
                    );

                if (
                    sx1 > sx0
                    &&
                    sy1 > sy0
                )
                {
                    work(
                        cv::Rect(
                            sx0,
                            sy0,
                            sx1 - sx0,
                            sy1 - sy0
                        )
                    ).setTo(-1.0f);
                }
            }

            for (const Candidate &candidate : candidates)
            {
                ++strictCandidates;
                const int x = candidate.x;
                const int y = candidate.y;

                const cv::Rect liveRect(
                    x,
                    y,
                    tw,
                    th
                );

                cv::Mat live =
                    screen(liveRect);

                if (
                    live.empty()
                    ||
                    live.size() != templateColor.size()
                )
                {
                    continue;
                }

                const QPoint candidateCenter(
                    x + tw / 2,
                    y + th / 2
                );

                // Resource identity comes from its template and icon, not a fixed
                // left/right arrangement or a previous screen coordinate.
                if (reference && reference->found &&
                    reference->buttonRect.intersects(QRect(x,y,tw,th))) continue;

                const int ix0 =
                    qMax(
                        0,
                        static_cast<int>(
                            std::lround(
                                tw * 0.68
                            )
                        )
                    );

                const int ix1 = tw;
                const int iy0 = 0;
                const int iy1 =
                    qMin(
                        th,
                        qMax(
                            1,
                            static_cast<int>(
                                std::lround(
                                    th * 0.42
                                )
                            )
                        )
                    );

                const cv::Mat iconRoi =
                    live(
                        cv::Rect(
                            ix0,
                            iy0,
                            ix1 - ix0,
                            iy1 - iy0
                        )
                    );

                cv::Mat iconHsv;
                cv::cvtColor(
                    iconRoi,
                    iconHsv,
                    cv::COLOR_BGR2HSV
                );

                // Both prices share the same hammer/button artwork. A grayscale
                // match can therefore put the GOLD asset on an ELIXIR button.
                // Validate the resource icon itself, including the absence of
                // the opposite resource color, before accepting a candidate.
                cv::Mat goldMask, elixirMask;
                cv::inRange(iconHsv,
                            cv::Scalar(18, 80, 100),
                            cv::Scalar(38, 255, 255), goldMask);
                cv::inRange(iconHsv,
                            cv::Scalar(135, 75, 90),
                            cv::Scalar(170, 255, 255), elixirMask);

                const bool isGold = normalizedRole == "upgrade_gold";
                const cv::Mat &iconMask = isGold ? goldMask : elixirMask;
                const cv::Mat &oppositeMask = isGold ? elixirMask : goldMask;
                const double iconArea = qMax(1.0, double(iconMask.total()));
                const int iconPixels = cv::countNonZero(iconMask);
                const double iconRatio = iconPixels / iconArea;
                const double oppositeRatio = cv::countNonZero(oppositeMask) / iconArea;

                // Gold and Elixir buttons share the same beige frame. Beige
                // highlights frequently fall into the broad GOLD HSV range
                // even when the real resource icon is PURPLE. For Elixir,
                // require the characteristic purple connected component, but
                // DO NOT compare purple pixel count with beige/yellow pixels.
                // For Gold, reject any substantial purple droplet evidence.
                const double minIconRatio = isGold ? 0.045 : 0.035;
                const bool wrongCurrency = isGold && oppositeRatio >= 0.025;
                if (iconPixels < 8 || iconRatio < minIconRatio || wrongCurrency) {
                    ++iconColorRejected;
                    continue;
                }

                cv::Mat componentLabels, componentStats, componentCentroids;
                const int componentCount = cv::connectedComponentsWithStats(
                    iconMask, componentLabels, componentStats,
                    componentCentroids, 8);
                int largestIndex = -1;
                int largestArea = 0;
                for (int c=1;c<componentCount;++c) {
                    const int area = componentStats.at<int>(c,cv::CC_STAT_AREA);
                    if (area > largestArea) {
                        largestArea = area;
                        largestIndex = c;
                    }
                }
                if (largestIndex < 0 ||
                    largestArea < qMax(8, int(std::lround(iconArea * .025)))) {
                    ++iconShapeRejected;
                    continue;
                }
                const int blobWidth = componentStats.at<int>(
                    largestIndex,cv::CC_STAT_WIDTH);
                const int blobHeight = componentStats.at<int>(
                    largestIndex,cv::CC_STAT_HEIGHT);
                if (blobWidth < qMax(3, int(iconRoi.cols * .12)) ||
                    blobHeight < qMax(3, int(iconRoi.rows * .12))) {
                    ++iconShapeRejected;
                    continue;
                }

                const cv::Rect iconBounds =
                    cv::boundingRect(
                        iconMask
                    );

                const int iconLeft =
                    ix0
                    +
                    iconBounds.x;

                const int iconTop =
                    iy0
                    +
                    iconBounds.y;

                const int iconBottom =
                    iy0
                    +
                    iconBounds.y
                    +
                    iconBounds.height
                    -
                    1;

                const int cx0 =
                    qMax(
                        0,
                        static_cast<int>(
                            std::lround(
                                tw * 0.04
                            )
                        )
                    );

                const int cx1 =
                    qMin(
                        tw,
                        qMax(
                            cx0 + 1,
                            iconLeft
                            -
                            qMax(
                                2,
                                static_cast<int>(
                                    std::lround(
                                        tw * 0.02
                                    )
                                )
                            )
                        )
                    );

                const int cy0 =
                    qMax(
                        0,
                        qMin(
                            iconTop
                            -
                            qMax(
                                2,
                                static_cast<int>(
                                    std::lround(
                                        th * 0.05
                                    )
                                )
                            ),
                            static_cast<int>(
                                std::lround(
                                    th * 0.02
                                )
                            )
                        )
                    );

                int cy1 =
                    qMin(
                        th,
                        qMax(
                            qMax(
                                cy0 + 1,
                                iconBottom
                                +
                                qMax(
                                    2,
                                    static_cast<int>(
                                        std::lround(
                                            th * 0.04
                                        )
                                    )
                                )
                            ),
                            static_cast<int>(
                                std::lround(
                                    th * 0.27
                                )
                            )
                        )
                    );

                cy1 =
                    qMin(
                        cy1,
                        qMax(
                            cy0 + 1,
                            static_cast<int>(
                                std::lround(
                                    th * 0.34
                                )
                            )
                        )
                    );

                // Optional manual crop: normalized relative to this matched
                // Gold/Elixir button. The button position itself remains dynamic.
                const bool useManualArea =
                    AutomationConfig::validUpgradeMoreCostRect(costArea);
                int finalCx0 = cx0;
                int finalCy0 = cy0;
                int finalCx1 = cx1;
                int finalCy1 = cy1;
                if (useManualArea) {
                    finalCx0 = qBound(0, qRound(costArea[0].toDouble()*tw), tw);
                    finalCy0 = qBound(0, qRound(costArea[1].toDouble()*th), th);
                    finalCx1 = qBound(0, qRound(
                        (costArea[0].toDouble()+costArea[2].toDouble())*tw), tw);
                    finalCy1 = qBound(0, qRound(
                        (costArea[1].toDouble()+costArea[3].toDouble())*th), th);
                }

                if (finalCx1-finalCx0 < 4 || finalCy1-finalCy0 < 4)
                    continue;

                const cv::Mat costRoi =
                    live(
                        cv::Rect(
                            finalCx0,
                            finalCy0,
                            finalCx1 - finalCx0,
                            finalCy1 - finalCy0
                        )
                    );

                if (costRoi.empty())
                    continue;

                const QRect priceRect(x+finalCx0,y+finalCy0,finalCx1-finalCx0,finalCy1-finalCy0);
                const auto price=readUpgradePrice(screenImage,priceRect,colorConfig);

                cv::Mat difference;
                cv::absdiff(
                    live,
                    templateColor,
                    difference
                );

                const cv::Scalar diffMean =
                    cv::mean(
                        difference,
                        mask
                    );

                const double colorError =
                    (
                        diffMean[0]
                        +
                        diffMean[1]
                        +
                        diffMean[2]
                    )
                    /
                    (3.0 * 255.0);

                const double colorScore =
                    qBound(
                        0.0,
                        1.0 - colorError,
                        1.0
                    );

                const double combinedScore =
                    candidate.score * 0.58
                    +
                    colorScore * 0.22
                    +
                    qMin(
                        1.0,
                        iconRatio * 5.0
                    ) * 0.20;

                if (
                    !best.found
                    ||
                    combinedScore
                        >
                    best.combinedScore
                )
                {
                    best.found = true;
                    best.role = normalizedRole;
                    best.state = price.state;
                    best.center = candidateCenter;
                    best.buttonRect =
                        QRect(
                            x,
                            y,
                            tw,
                            th
                        );
                    best.costRect =
                        QRect(
                            x + finalCx0,
                            y + finalCy0,
                            finalCx1 - finalCx0,
                            finalCy1 - finalCy0
                        );
                    best.manualCostArea = useManualArea;
                    best.score = candidate.score;
                    best.colorScore = colorScore;
                    best.iconRatio = iconRatio;
                    best.combinedScore = combinedScore;
                    best.redRatio = price.redRatio;
                    best.whiteRatio = price.whiteRatio;
                    best.redPixels = price.redPixels;
                    best.redShare = price.redShare;
                }
            }
        }
    }

    if (best.found) {
        if (diagnostic) {
            *diagnostic = QString("STRICT: role=%1 score=%2 icon=%3 state=%4; "
                                  "candidates=%5 icon_color_rejected=%6 icon_shape_rejected=%7")
                .arg(normalizedRole).arg(best.score,0,'f',3)
                .arg(best.iconRatio,0,'f',3).arg(best.state)
                .arg(strictCandidates).arg(iconColorRejected).arg(iconShapeRejected);
        }
        return best;
    }

    // Recovery path for a previously TEST-successful asset. The standard
    // asset matcher uses a color-sensitive comparison of the full image.
    // It can recognize a valid Elixir icon when its saturation/size changes
    // enough to fail the stricter fixed HSV blob filter above. This fallback
    // does NOT trust a grayscale-only hammer match: it requires a high-score
    // color-sensitive asset match AND checks the intended resource hue on the
    // live screenshot. Price status is ALWAYS read from the fresh screenshot.
    int assetMatches = 0;
    int fallbackHueRejected = 0;
    int fallbackGeometryRejected = 0;
    for (const VisualAsset &asset : assets) {
        if (!asset.enabled) continue;
        const VisionMatch match = detectAssetOnImage(asset.id, screenImage);
        if (!match.found || match.score < qMax(0.85, asset.confidence)) continue;
        ++assetMatches;
        cv::Mat templ = readCvImage(match.templatePath, cv::IMREAD_COLOR);
        if (templ.empty()) continue;
        templ = scaledTemplate(templ, asset, screenWidth, screenHeight);
        const int tw=templ.cols,th=templ.rows;
        const int x=match.x-tw/2,y=match.y-th/2;
        const QRect button(x,y,tw,th);
        if (tw<20 || th<20 || !screenImage.rect().contains(button) ||
            (reference && reference->found &&
             button.intersects(reference->buttonRect))) {
            ++fallbackGeometryRejected;
            continue;
        }
        const cv::Mat live=screen(cv::Rect(x,y,tw,th));
        if (!validateColorSensitiveMatch(live,templ)) {
            ++fallbackHueRejected;
            continue;
        }

        // Use a wider icon zone than the strict matcher, allowing the droplet
        // or coin to shift slightly under MEmu scaling/animation.
        const int ix0=qBound(0,int(std::lround(tw*0.52)),tw-1);
        const int iy1=qBound(1,int(std::lround(th*0.34)),th);
        const cv::Rect iconZone(ix0,0,tw-ix0,iy1);
        cv::Mat liveHsv,templateHsv;
        cv::cvtColor(live(iconZone),liveHsv,cv::COLOR_BGR2HSV);
        cv::cvtColor(templ(iconZone),templateHsv,cv::COLOR_BGR2HSV);
        const bool goldRole=normalizedRole=="upgrade_gold";
        // Saturation 35 (rather than the strict 75/80) accepts softer game
        // rendering without accepting the opposite currency's dominant hue.
        // Gold also appears in beige button artwork; require saturation 85
        // to isolate the coin instead of treating the whole beige background
        // as the coin. Purple stays at 35 for antialiased droplets.
        const cv::Scalar low=goldRole?cv::Scalar(14,85,100):cv::Scalar(122,35,65);
        const cv::Scalar high=goldRole?cv::Scalar(45,255,255):cv::Scalar(178,255,255);
        const cv::Scalar otherLow=goldRole?cv::Scalar(122,35,65):cv::Scalar(14,85,100);
        const cv::Scalar otherHigh=goldRole?cv::Scalar(178,255,255):cv::Scalar(45,255,255);
        cv::Mat expectedMask,actualMask,wrongMask;
        cv::inRange(templateHsv,low,high,expectedMask);
        cv::inRange(liveHsv,low,high,actualMask);
        cv::inRange(liveHsv,otherLow,otherHigh,wrongMask);
        const double expectedRatio=double(cv::countNonZero(expectedMask))/expectedMask.total();
        const double actualRatio=double(cv::countNonZero(actualMask))/actualMask.total();
        const double otherRatio=double(cv::countNonZero(wrongMask))/wrongMask.total();
        // The opposite GOLD range includes yellow/brown frame highlights
        // when checking ELIXIR. That is not evidence against a purple drop.
        // Only Gold needs an explicit veto against a visible purple icon.
        const bool wrongCurrency=goldRole && otherRatio>=0.025;
        if (expectedRatio<0.025 ||
            actualRatio<qMax(0.012,expectedRatio*0.22) || wrongCurrency) {
            ++fallbackHueRejected;
            continue;
        }

        int cx0=qMax(0,int(std::lround(tw*.04)));
        int cx1=qMin(tw,int(std::lround(tw*.80)));
        int cy0=qMax(0,int(std::lround(th*.02)));
        int cy1=qMin(th,int(std::lround(th*.30)));
        // For automatic prices, determine the right boundary from the icon
        // position in the ASSET (not a live glyph that can be anti-aliased).
        const cv::Rect expectedBounds=cv::boundingRect(expectedMask);
        if (!expectedBounds.empty()) {
            const int iconLeft=ix0+expectedBounds.x;
            cx1=qMin(tw,qMax(cx0+4,iconLeft-qMax(2,int(std::lround(tw*.02)))));
            cy1=qMin(th,qMax(cy0+4,int(std::lround(th*.27))));
        }
        const bool manual=AutomationConfig::validUpgradeMoreCostRect(costArea);
        if (manual) {
            cx0=qBound(0,qRound(costArea[0].toDouble()*tw),tw);
            cy0=qBound(0,qRound(costArea[1].toDouble()*th),th);
            cx1=qBound(0,qRound((costArea[0].toDouble()+costArea[2].toDouble())*tw),tw);
            cy1=qBound(0,qRound((costArea[1].toDouble()+costArea[3].toDouble())*th),th);
        }
        if (cx1-cx0<4 || cy1-cy0<4) {
            ++fallbackGeometryRejected;
            continue;
        }
        const QRect priceRect(x+cx0,y+cy0,cx1-cx0,cy1-cy0);
        const auto price=readUpgradePrice(screenImage,priceRect,colorConfig);
        UpgradeMoreButtonState recovered;
        recovered.found=true;
        recovered.role=normalizedRole;
        recovered.center=button.center();
        recovered.buttonRect=button;
        recovered.costRect=priceRect;
        recovered.manualCostArea=manual;
        recovered.state=price.state;
        recovered.score=match.score;
        recovered.iconRatio=actualRatio;
        recovered.combinedScore=match.score;
        recovered.redRatio=price.redRatio;
        recovered.whiteRatio=price.whiteRatio;
        recovered.redShare=price.redShare;
        recovered.redPixels=price.redPixels;
        if (!best.found || recovered.score>best.score) best=recovered;
    }
    if (diagnostic) {
        *diagnostic = best.found
            ? QString("ASSET_FALLBACK: role=%1 score=%2 icon=%3 price=%4; "
                      "strict_candidates=%5 rejected_color=%6 rejected_shape=%7")
                .arg(normalizedRole).arg(best.score,0,'f',3)
                .arg(best.iconRatio,0,'f',3).arg(best.state)
                .arg(strictCandidates).arg(iconColorRejected).arg(iconShapeRejected)
            : QString("NOT_FOUND: role=%1 strict_candidates=%2 rejected_icon_color=%3 "
                      "rejected_icon_shape=%4 TEST_matches=%5 fallback_hue_rejected=%6 "
                      "fallback_geometry_rejected=%7")
                .arg(normalizedRole).arg(strictCandidates).arg(iconColorRejected)
                .arg(iconShapeRejected).arg(assetMatches)
                .arg(fallbackHueRejected).arg(fallbackGeometryRejected);
    }
    return best;
}

UpgradeMoreButtonState VisionEngine::readUpgradePrice(
    const QImage &screenImage, const QRect &priceRect, const QJsonObject &colorConfig)
{
    UpgradeMoreButtonState result;
    result.state="UNKNOWN";
    result.costRect=priceRect;
    if (screenImage.isNull() || priceRect.width()<4 || priceRect.height()<4 ||
        !screenImage.rect().contains(priceRect)) return result;
    const cv::Mat roi=qImageToBgr(screenImage.copy(priceRect));
    if (roi.empty()) return result;
    cv::Mat hsv,redLow,redHigh,red,white;
    cv::cvtColor(roi,hsv,cv::COLOR_BGR2HSV);
    auto setting=[&](const QString &key){return AutomationConfig::number(colorConfig,key);};
    const int hue=int(setting("price_red_hue"));
    const double sat=setting("price_red_saturation"),value=setting("price_red_value");
    cv::inRange(hsv,cv::Scalar(0,sat,value),cv::Scalar(hue,255,255),redLow);
    cv::inRange(hsv,cv::Scalar(180-hue,sat,value),cv::Scalar(179,255,255),redHigh);
    cv::bitwise_or(redLow,redHigh,red);
    cv::inRange(hsv,cv::Scalar(0,0,setting("price_white_value")),
        cv::Scalar(179,setting("price_white_saturation"),255),white);
    // Reject uniform backgrounds and broad highlights. Count separate text-sized
    // components instead of interpreting every bright beige pixel as a digit.
    const auto textPixels=[](const cv::Mat &mask,int *glyphs) {
        cv::Mat labels,stats,centers;
        const int n=cv::connectedComponentsWithStats(mask,labels,stats,centers,8);
        int pixels=0;*glyphs=0;
        for (int i=1;i<n;++i) {
            const int w=stats.at<int>(i,cv::CC_STAT_WIDTH),h=stats.at<int>(i,cv::CC_STAT_HEIGHT);
            const int area=stats.at<int>(i,cv::CC_STAT_AREA);
            if (area<3 || h<std::max(2,mask.rows/6) || w>mask.cols*.5 ||
                w>mask.rows*2.5 || area>mask.total()*.35) continue;
            pixels+=area;++*glyphs;
        }
        return pixels;
    };
    int redGlyphs=0,whiteGlyphs=0;
    result.redPixels=textPixels(red,&redGlyphs);
    const int whitePixels=textPixels(white,&whiteGlyphs);
    const double area=roi.total();
    result.redRatio=result.redPixels/area;
    result.whiteRatio=whitePixels/area;
    result.redShare=double(result.redPixels)/std::max(1,result.redPixels+whitePixels);
    result.found=true;
    const double minRed=setting("price_red_percent")/100.0;
    // CoC's antialiased numerals can merge into ONE connected red component.
    // A strongly red, non-white price crop is still RED, but never ACTIVE.
    // Honour the user's configured minimum red percentage as well.
    const bool mergedRedGlyph = redGlyphs>=1 && result.redPixels>=12 &&
        result.redRatio>=std::max(0.12,minRed) &&
        result.redShare>=0.92 && result.whiteRatio<=0.015;
    if ((redGlyphs>=2 && result.redPixels>=8 && result.redRatio>=minRed) || mergedRedGlyph)
        result.state="RED";
    else if (whiteGlyphs>=2 && whitePixels>=8 && result.whiteRatio>=setting("price_white_percent")/100.0 &&
             result.redRatio<minRed && result.redShare<.25)
        result.state="ACTIVE";
    return result;
}

UpgradeMoreButtonState VisionEngine::readAddWallLabel(
    const QImage &screenImage,
    const QRect &buttonRect)
{
    UpgradeMoreButtonState result;
    result.role = "add_wall";
    result.state = "UNKNOWN";
    result.center = buttonRect.center();
    result.buttonRect = buttonRect;
    if (screenImage.isNull() || buttonRect.width() < 24 ||
        buttonRect.height() < 24 || !screenImage.rect().contains(buttonRect)) {
        return result;
    }

    // The tower icon remains unchanged, while "Add Wall" changes from white
    // to red when the game refuses additional walls. Ignore the icon and
    // beige frame when analyzing text, and reject undecidable colors.
    const int x0 = buttonRect.x() + int(std::lround(buttonRect.width() * 0.07));
    const int x1 = buttonRect.x() + int(std::lround(buttonRect.width() * 0.93));
    const int y0 = buttonRect.y() + int(std::lround(buttonRect.height() * 0.62));
    const int y1 = buttonRect.y() + int(std::lround(buttonRect.height() * 0.94));
    const QRect label(x0,y0,x1-x0,y1-y0);
    if (label.width() < 10 || label.height() < 8 ||
        !screenImage.rect().contains(label)) return result;

    const cv::Mat bgr = qImageToBgr(screenImage.copy(label));
    if (bgr.empty()) return result;
    cv::Mat hsv,red1,red2,red,white;
    cv::cvtColor(bgr,hsv,cv::COLOR_BGR2HSV);
    cv::inRange(hsv,cv::Scalar(0,65,85),cv::Scalar(15,255,255),red1);
    cv::inRange(hsv,cv::Scalar(165,65,85),cv::Scalar(179,255,255),red2);
    cv::bitwise_or(red1,red2,red);
    // Restrict white saturation: the light-brown button background must not
    // count as white lettering, which would allow an unsafe Add click.
    cv::inRange(hsv,cv::Scalar(0,0,178),cv::Scalar(179,42,255),white);

    auto countGlyphs=[](const cv::Mat &mask,int &glyphs) {
        cv::Mat labels,stats,centroids;
        const int count=cv::connectedComponentsWithStats(
            mask,labels,stats,centroids,8);
        int pixels=0;
        glyphs=0;
        for(int i=1;i<count;++i) {
            const int w=stats.at<int>(i,cv::CC_STAT_WIDTH);
            const int h=stats.at<int>(i,cv::CC_STAT_HEIGHT);
            const int area=stats.at<int>(i,cv::CC_STAT_AREA);
            if (area<3 || h<std::max(2,mask.rows/6) ||
                w>mask.cols*.60 || w>mask.rows*2.5 ||
                area>mask.total()*.40) continue;
            pixels+=area;
            ++glyphs;
        }
        return pixels;
    };
    int redGlyphs=0,whiteGlyphs=0;
    const int redPixels=countGlyphs(red,redGlyphs);
    const int whitePixels=countGlyphs(white,whiteGlyphs);
    const double area=std::max(1.0,static_cast<double>(bgr.total()));
    result.found=true;
    result.costRect=label;
    result.redPixels=redPixels;
    result.redRatio=redPixels/area;
    result.whiteRatio=whitePixels/area;
    result.redShare=double(redPixels)/std::max(1,redPixels+whitePixels);

    if (redGlyphs>=2 && redPixels>=std::max(12,int(area*.025)) &&
        redPixels>whitePixels*1.1) {
        result.state="RED";
    } else if (whiteGlyphs>=2 &&
        whitePixels>=std::max(12,int(area*.025)) &&
        redPixels<std::max(10,int(area*.012))) {
        result.state="ACTIVE";
    }
    return result;
}

UpgradeMoreButtonState VisionEngine::detectUpgradeMoreAddWallState(
    const QImage &screenImage) const
{
    UpgradeMoreButtonState best;
    if (!m_assetLibrary || screenImage.isNull()) return best;

    const cv::Mat screen=qImageToBgr(screenImage);
    if (screen.empty()) return best;
    cv::Mat grayScreen;
    cv::cvtColor(screen,grayScreen,cv::COLOR_BGR2GRAY);

    const auto assets=m_assetLibrary->assetsForRole("add_wall");
    for(const auto &asset:assets) {
        if (!asset.enabled) continue;
        const double confidence=qBound(.10,asset.confidence,.99);
        for(const auto &path:imagePaths(asset)) {
            cv::Mat templateGray=readCvImage(path,cv::IMREAD_GRAYSCALE);
            if (templateGray.empty()) continue;
            templateGray=scaledTemplate(
                templateGray,asset,screen.cols,screen.rows);
            const int tw=templateGray.cols,th=templateGray.rows;
            if(tw<24 || th<24 || tw>screen.cols || th>screen.rows) continue;

            // Match unchanged tower icon and upper button frame. Full-template
            // matching alone is unreliable after the Add Wall caption turns
            // red; do not lower the user's configured asset confidence.
            const int topHeight=std::max(12,int(std::lround(th*.60)));
            const cv::Mat upperTemplate=templateGray.rowRange(0,topHeight);
            for(const auto &pattern : {templateGray,upperTemplate}) {
                cv::Scalar mean,stddev;
                cv::meanStdDev(pattern,mean,stddev);
                if(stddev[0]<9.0) continue;
                cv::Mat matches;
                cv::matchTemplate(grayScreen,pattern,matches,cv::TM_CCOEFF_NORMED);
                double score=0;
                cv::Point location;
                cv::minMaxLoc(matches,nullptr,&score,nullptr,&location);
                if(!std::isfinite(score) || score<confidence) continue;
                if(location.x+tw>screen.cols || location.y+th>screen.rows) continue;

                const QRect liveRect(location.x,location.y,tw,th);
                auto candidate=readAddWallLabel(screenImage,liveRect);
                candidate.score=score;
                // Prefer a readable label when a second variant is nearby.
                if(!best.found ||
                    (candidate.readable()&&!best.readable()) ||
                    (candidate.readable()==best.readable() && score>best.score)) {
                    best=candidate;
                }
            }
        }
    }
    return best;
}

QVector<VisionMatch>
VisionEngine::scanLineupRows(
    const LineupData &lineup,
    QString *error
) const
{
    QVector<VisionMatch> result;
    result.resize(
        lineup.size()
    );

    const QImage screenshot =
        captureScreenshot(
            error
        );

    if (screenshot.isNull())
        return result;

    auto lineupType =
        [](
            const LineupItem &item
        )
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
                return QString("HERO");
            }

            if (
                category == "spells"
                ||
                category == "spell"
            )
            {
                return QString("SPELL");
            }

            return QString("TROOP");
        };

    QHash<QString, int> spellCount;
    QHash<QString, QVector<int>> duplicateSpellRows;

    for (
        int index = 0;
        index < lineup.size();
        ++index
    )
    {
        const QString assetId =
            lineup[index]
                .assetId
                .trimmed();

        if (
            assetId.isEmpty()
            ||
            lineupType(lineup[index]) != "SPELL"
        )
        {
            continue;
        }

        spellCount[
            assetId
        ] += 1;
    }

    for (
        int index = 0;
        index < lineup.size();
        ++index
    )
    {
        const QString assetId =
            lineup[index]
                .assetId
                .trimmed();

        if (assetId.isEmpty())
            continue;

        const bool duplicateSpell =
            lineupType(lineup[index]) == "SPELL"
            &&
            spellCount.value(assetId) > 1;

        if (duplicateSpell)
        {
            duplicateSpellRows[
                assetId
            ]
            .append(
                index
            );

            continue;
        }

        // v33.1: TROOP, HERO, dan SPELL unik memakai best-match biasa.
        // Urutan row lineup tidak dipakai untuk menentukan posisi mereka.
        result[
            index
        ]
        =
            detectAssetOnImage(
                assetId,
                screenshot,
                nullptr,
                "battle_bar"
            );
    }

    // v33.1: hanya SPELL yang benar-benar duplikat memakai multi-match
    // dan ownership kiri -> kanan.
    for (
        auto it =
            duplicateSpellRows.constBegin();
        it != duplicateSpellRows.constEnd();
        ++it
    )
    {
        const QString assetId =
            it.key();

        const QVector<int> rows =
            it.value();

        const QVector<VisionMatch> matches =
            detectAssetMatchesOnImage(
                assetId,
                screenshot,
                nullptr,
                "battle_bar",
                rows.size()
            );

        const int assignCount =
            qMin(
                rows.size(),
                matches.size()
            );

        for (
            int ordinal = 0;
            ordinal < assignCount;
            ++ordinal
        )
        {
            result[
                rows[
                    ordinal
                ]
            ]
            =
                matches[
                    ordinal
                ];
        }
    }

    return result;
}

QHash<QString, VisionMatch>
VisionEngine::scanLineup(
    const LineupData &lineup,
    QString *error
) const
{
    QHash<QString, VisionMatch> result;

    const QVector<VisionMatch> rows =
        scanLineupRows(
            lineup,
            error
        );

    for (
        int index = 0;
        index < lineup.size();
        ++index
    )
    {
        const QString assetId =
            lineup[index]
                .assetId
                .trimmed();

        if (
            assetId.isEmpty()
            ||
            result.contains(
                assetId
            )
        )
        {
            continue;
        }

        result.insert(
            assetId,
            index < rows.size()
                ? rows[index]
                : VisionMatch()
        );
    }

    return result;
}
