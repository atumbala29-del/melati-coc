#pragma once

#include "ProfileManager.h"

#include <QHash>
#include <QJsonArray>
#include <QImage>
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>

class AssetLibrary;
class QWidget;

struct VisionCropResult
{
    bool accepted = false;
    QImage image;
    QRect selection;
    QString captureResolution;
};

struct VisionMatch
{
    bool found = false;
    int x = 0;
    int y = 0;
    double score = 0.0;
    QString templatePath;
    int variantPriority = 1;
};

struct VisionPointResult
{
    bool accepted = false;
    QPoint point;
    QString captureResolution;
};

struct UpgradeMoreButtonState
{
    bool found = false;
    QString role;
    QString state;
    QPoint center;
    QRect buttonRect;
    QRect costRect;
    double score = 0.0;
    double colorScore = 0.0;
    double iconRatio = 0.0;
    double combinedScore = 0.0;
    double redRatio = 0.0;
    double whiteRatio = 0.0;
    double redShare = 0.0;
    int redPixels = 0;
    bool readable() const { return found && (state=="ACTIVE" || state=="RED"); }
    // Blank/unreadable prices are UNKNOWN in both AUTO and MANUAL mode.
    bool manualCostArea = false;
};

struct VisionPointsResult
{
    bool accepted = false;
    QVector<QPoint> points;
    QString captureResolution;
};

class VisionEngine : public QObject
{
    Q_OBJECT

public:
    explicit VisionEngine(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        QObject *parent = nullptr
    );

    bool ensureAdbConnected(
        QString *error = nullptr
    ) const;

    QImage captureScreenshot(
        QString *error = nullptr
    ) const;

    VisionCropResult captureCrop(
        QWidget *parent,
        const QString &title,
        QString *error = nullptr
    ) const;

    VisionCropResult selectCrop(
        QWidget *parent,
        const QImage &screenshot,
        const QString &title
    ) const;

    VisionPointResult selectPoint(
        QWidget *parent,
        const QImage &screenshot,
        const QString &title
    ) const;

    VisionPointsResult selectPoints(
        QWidget *parent,
        const QImage &screenshot,
        const QString &title,
        int minCount,
        int maxCount
    ) const;

    VisionMatch detectAsset(
        const QString &assetId,
        QString *error = nullptr,
        const QString &scopeOverride = QString()
    ) const;

    VisionMatch detectAssetOnImage(
        const QString &assetId,
        const QImage &screen,
        QString *error = nullptr,
        const QString &scopeOverride = QString()
    ) const;

    // v31/v33.1: multi-match tersedia untuk visual yang benar-benar duplikat.
    // Runtime v34 hanya memakainya untuk SPELL duplikat; TROOP/HERO dan
    // SPELL unik tetap memakai best-match biasa tanpa ownership kiri -> kanan.
    QVector<VisionMatch> detectAssetMatchesOnImage(
        const QString &assetId,
        const QImage &screen,
        QString *error = nullptr,
        const QString &scopeOverride = QString(),
        int maxMatches = 0
    ) const;

    QVector<VisionMatch> scanLineupRows(
        const LineupData &lineup,
        QString *error = nullptr
    ) const;

    QHash<QString, VisionMatch> scanLineup(
        const LineupData &lineup,
        QString *error = nullptr
    ) const;

    UpgradeMoreButtonState detectUpgradeMoreResourceState(
        const QString &role,
        const QImage &screen,
        const UpgradeMoreButtonState *reference = nullptr,
        const QJsonArray &costArea = QJsonArray(),
        const QJsonObject &colorConfig = QJsonObject(),
        QString *diagnostic = nullptr
    ) const;

    static UpgradeMoreButtonState readUpgradePrice(
        const QImage &screen, const QRect &priceRect,
        const QJsonObject &colorConfig = QJsonObject());

    // Read only the label inside the detected Add Wall button. RED means
    // the selection cannot be expanded, regardless of currency affordability.
    static UpgradeMoreButtonState readAddWallLabel(
        const QImage &screen,
        const QRect &buttonRect
    );

    UpgradeMoreButtonState detectUpgradeMoreAddWallState(
        const QImage &screen
    ) const;

private:
    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;

    QString adbPath() const;
    QString adbDevice() const;
};
