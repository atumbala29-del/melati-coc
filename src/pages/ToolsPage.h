#pragma once

#include <QJsonArray>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QSet>
#include <QWidget>

class AssetLibrary;
class ProfileManager;
class VisionEngine;
class OcrEngine;
class WallFlowPage;
class AutomationPage;
class QButtonGroup;
class QTreeWidget;
class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class QWidget;

class ToolsPage : public QWidget
{
    Q_OBJECT

public:
    explicit ToolsPage(
        ProfileManager *profileManager,
        AssetLibrary *assetLibrary,
        QWidget *parent = nullptr
    );
    void setRuntimeRunning(bool running);

signals:
    void assetLibraryReloaded();

    void globalGeometryChanged(
        const QString &resolution
    );

    void customFlowsChanged();
    void runCustomFlowRequested(const QString &flowId);

private:
    struct RoleDef
    {
        QString role;
        QString label;
        QString category;
        bool required = false;
        bool battleExitAlternative = false;
    };

    ProfileManager *m_profileManager = nullptr;
    AssetLibrary *m_assetLibrary = nullptr;
    bool m_runtimeRunning = false;
    VisionEngine *m_visionEngine = nullptr;
    OcrEngine *m_ocrEngine = nullptr;

    QStackedWidget *m_stack = nullptr;
    QButtonGroup *m_tabGroup = nullptr;

    QWidget *m_assetsPage = nullptr;
    QWidget *m_rolesPage = nullptr;
    QWidget *m_eventPage = nullptr;
    QWidget *m_recoveryPage = nullptr;
    QWidget *m_resolutionPage = nullptr;
    QWidget *m_findFlowPage = nullptr;
    QWidget *m_rankFlowPage = nullptr;
    QWidget *m_battleFlowPage = nullptr;
    QWidget *m_customFlowsPage = nullptr;
    QWidget *m_diagnosticsPage = nullptr;
    WallFlowPage *m_wallFlowPage = nullptr;
    AutomationPage *m_automationPage = nullptr;
    bool configureScrollStep(QJsonObject &step);
    void editFindScrollStep(bool rank, int index);

    QVBoxLayout *m_assetRows = nullptr;
    QTreeWidget *m_assetTree = nullptr;
    QGridLayout *m_roleGrid = nullptr;
    QGridLayout *m_eventGrid = nullptr;
    QVBoxLayout *m_battlePopupRows = nullptr;
    QVBoxLayout *m_recoveryRows = nullptr;
    QGridLayout *m_deployGrid = nullptr;

    QVBoxLayout *m_findFlowRows = nullptr;
    QVBoxLayout *m_rankFlowRows = nullptr;
    QVBoxLayout *m_battleFlowRows = nullptr;
    QPushButton *m_battleEditorToggle = nullptr;
    QPushButton *m_customEditorToggle = nullptr;
    QVBoxLayout *m_customFlowRows = nullptr;

    QComboBox *m_geometryResolution = nullptr;
    QLabel *m_geometryPresetStatus = nullptr;
    QLabel *m_geometryOcrStatus = nullptr;

    QComboBox *m_assetCategory = nullptr;
    QComboBox *m_assetRole = nullptr;
    QLineEdit *m_assetName = nullptr;
    QLineEdit *m_assetConfidence = nullptr;
    QSet<QString> m_collapsedAssetCategories;
    QLineEdit *m_assetSearch = nullptr;
    QComboBox *m_assetFilter = nullptr;
    QLabel *m_assetCount = nullptr;

    QComboBox *m_recoveryRole = nullptr;
    QLineEdit *m_recoveryName = nullptr;

    QComboBox *m_findAction = nullptr;
    QComboBox *m_findRole = nullptr;
    QComboBox *m_findAsset = nullptr;
    QLineEdit *m_findValue = nullptr;
    QLineEdit *m_findLabel = nullptr;

    QComboBox *m_rankAction = nullptr;
    QComboBox *m_rankRole = nullptr;
    QComboBox *m_rankAsset = nullptr;
    QLineEdit *m_rankValue = nullptr;
    QLineEdit *m_rankLabel = nullptr;

    QComboBox *m_battleAction = nullptr;
    QComboBox *m_battleAsset = nullptr;
    QLineEdit *m_battleValue = nullptr;
    QComboBox *m_battleTarget = nullptr;
    int m_battleEditingStep = -1;
    QPushButton *m_battleSaveStepButton = nullptr;

    QComboBox *m_customFlowSelect = nullptr;
    QLineEdit *m_customFlowName = nullptr;
    QComboBox *m_customDashboardMode = nullptr;
    QComboBox *m_customTriggerType = nullptr;
    QComboBox *m_customAfterFlow = nullptr;
    QComboBox *m_customAfterComplete = nullptr;
    QComboBox *m_customNextFlow = nullptr;
    QComboBox *m_customAction = nullptr;
    QComboBox *m_customRole = nullptr;
    QComboBox *m_customAsset = nullptr;
    QLineEdit *m_customValue = nullptr;
    QComboBox *m_customStepPolicy = nullptr;
    QComboBox *m_customRunFlowTarget = nullptr;
    int m_customEditingStep = -1;
    QPushButton *m_customStepButton = nullptr;

    void buildUi();

    QWidget *buildAssetsPage();
    QWidget *buildRolesPage();
    QWidget *buildEventPage();
    QWidget *buildRecoveryPage();
    QWidget *buildResolutionPage();
    QWidget *buildFindFlowPage(bool rank);
    QWidget *buildBattleFlowPage();
    QWidget *buildCustomFlowsPage();
    QWidget *buildDiagnosticsPage();

    void refreshAll();
    void refreshDynamicChoices();
    void refreshAssets();
    void showAssetDetails(const QString &id);
    void refreshRoles();
    void refreshEvent();
    void refreshBattlePopups();
    void refreshRecoveryChoices();
    void refreshRecoveryButtons();
    void refreshResolution();
    void refreshFindFlow(bool rank);
    void refreshBattleFlow();
    void refreshCustomFlows();
    void refreshCustomFlowEditor();
    void refreshCustomFlowTargets();

    QString dataPath(
        const QString &fileName
    ) const;

    QJsonObject loadDataObject(
        const QString &fileName
    ) const;

    QJsonArray loadDataSteps(
        const QString &fileName
    ) const;

    bool saveDataObject(
        const QString &fileName,
        const QJsonObject &object
    );

    bool saveDataSteps(
        const QString &fileName,
        const QJsonArray &steps
    );

    QJsonObject selectedGeometry() const;

    QString selectedGeometryResolution() const;

    bool saveGeometryForResolution(
        const QString &resolution,
        const QJsonObject &geometry
    );

    bool validateGeometryScreenshot(
        const QImage &screenshot
    );

    void setupGeometryRegion(
        const QString &key,
        const QString &label
    );

    void setupDeployCenter(
        const QString &side,
        const QString &sideLabel
    );

    void setupDeployPoints(
        const QString &side,
        const QString &sideLabel,
        bool spell
    );

    void resetDeployGeometry();

    QString roleDisplay(
        const QString &role
    ) const;

    QString assetDisplay(
        const QString &assetId
    ) const;

    QString selectedRoleId(
        const QComboBox *combo
    ) const;

    QString selectedAssetId(
        const QComboBox *combo
    ) const;

    double parsedConfidence(
        const QLineEdit *entry,
        double fallback = 0.80
    ) const;

    QString roleDefaultCategory(
        const QString &role,
        const QString &fallback
    ) const;

    void captureAndAddAsset();
    void scanActiveLineup();

    void addVisualAssetVariant(
        const QString &assetId,
        const QString &name
    );

    void recaptureVisualAsset(
        const QString &assetId,
        const QString &name
    );

    void testVisualAsset(
        const QString &assetId,
        const QString &name
    );
    void editVisualAsset(const QString &assetId);
    void makePrimaryAssetImage(const QString &assetId, const QString &imageValue);

    void captureSystemRole(
        const QString &role,
        const QString &label,
        const QString &category,
        QLineEdit *confidenceEntry,
        bool roleAlreadyHasAsset
    );

    void captureEventRole(
        const QString &role,
        const QString &label,
        QLineEdit *confidenceEntry,
        bool replace
    );

    void addEventVariant(
        const QString &role,
        const QString &label
    );

    void testEventRole(
        const QString &role,
        const QString &label
    );

    void saveRoleConfidence(
        const QString &role,
        QLineEdit *entry
    );

    void saveEventConfidence(
        const QString &role,
        QLineEdit *entry
    );

    void deleteVisualAsset(
        const QString &assetId,
        const QString &name
    );

    void deleteVisualAssetImage(
        const QString &assetId,
        const QString &name,
        const QString &imageValue,
        bool primary
    );

    void deleteEventRole(
        const QString &role,
        const QString &label
    );

    QJsonObject loadBattlePopupRoot() const;
    bool saveBattlePopupRoot(const QJsonObject &root);
    void createBattlePopup();
    void saveBattlePopup(
        const QString &watcherId,
        QLineEdit *nameEntry,
        QComboBox *enabledCombo,
        QLineEdit *confidenceEntry,
        QLineEdit *waitEntry,
        QLineEdit *cooldownEntry
    );
    void deleteBattlePopup(
        const QString &watcherId,
        const QString &role,
        const QString &name
    );

    QJsonObject loadRecoveryRoot() const;
    bool saveRecoveryRoot(const QJsonObject &root);
    void addRecoveryButton();
    void saveRecoveryButton(
        const QString &role,
        QLineEdit *nameEntry,
        QComboBox *enabledCombo,
        QLineEdit *confidenceEntry,
        QLineEdit *waitEntry,
        QComboBox *clickCombo
    );
    void moveRecoveryButton(
        const QString &role,
        int delta
    );
    void deleteRecoveryButton(
        const QString &role,
        const QString &name
    );
    void resetRecoveryButtons();

    void addFindFlowStep(bool rank);
    void clearFindFlow(bool rank);
    void resetFindFlow(bool rank);
    void moveFindFlowStep(
        bool rank,
        int index,
        int delta
    );
    void duplicateFindFlowStep(
        bool rank,
        int index
    );
    void deleteFindFlowStep(
        bool rank,
        int index
    );

    void addBattleFlowStep();
    void clearBattleFlow();
    void moveBattleFlowStep(
        int index,
        int delta
    );
    void duplicateBattleFlowStep(
        int index
    );
    void editBattleFlowStep(int index);
    void deleteBattleFlowStep(
        int index
    );
    void resetBattleFlow();
    QJsonArray effectiveBattleFlow() const;

    QJsonObject loadCustomFlowRoot() const;
    bool saveCustomFlowRoot(const QJsonObject &root);
    QString selectedCustomFlowId() const;
    void createCustomFlow();
    void saveCustomFlowMeta();
    void duplicateCustomFlow();
    void deleteCustomFlow();
    void addOrUpdateCustomFlowStep();
    void editCustomFlowStep(int index);
    void moveCustomFlowStep(int index, int delta);
    void duplicateCustomFlowStep(int index);
    void deleteCustomFlowStep(int index);

    void testAdbConnection();

    void testHomeOcr();
    void testResourceOcr(bool enemy);

    void showPending(
        const QString &feature
    );

    static QJsonArray defaultFindFlow();
    static QJsonArray defaultRankFlow();

    static QList<RoleDef> systemRoles();
    static QList<RoleDef> eventRoles();
};
