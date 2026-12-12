#pragma once

#include <QMainWindow>
#include <QString>
#include <QSet>
#include <QElapsedTimer>
#include <QByteArray>
#include <QRect>

class QCloseEvent;
class QButtonGroup;
class QMoveEvent;
class QResizeEvent;
class QScrollArea;
class QTimer;
class RuntimeEngine;
class QPushButton;
class QPlainTextEdit;

class AssetLibrary;
class ConfigPage;
class DashboardPage;
class LineupPage;
#ifdef MELATI_LICENSE_ENFORCEMENT
class LicenseManager;
#endif
class ProfileManager;
class QComboBox;
class QLabel;
class QLineEdit;
class QStackedWidget;
class ToolsPage;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(
        QWidget *parent = nullptr
    );

protected:
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QStackedWidget *pages = nullptr;

    ProfileManager *profileManager = nullptr;
    AssetLibrary *assetLibrary = nullptr;
#ifdef MELATI_LICENSE_ENFORCEMENT
    LicenseManager *licenseManager = nullptr;
    bool m_licenseRecoveryOpen = false;
#endif

    DashboardPage *dashboardPage = nullptr;
    ConfigPage *configPage = nullptr;
    LineupPage *lineupPage = nullptr;
    ToolsPage *toolsPage = nullptr;

    QComboBox *profileCombo = nullptr;
    QComboBox *m_languageCombo = nullptr;
    QComboBox *m_themeCombo = nullptr;
    QScrollArea *m_sidebarScroll = nullptr;
    QWidget *m_classicBrand = nullptr;
    QWidget *m_commandBrand = nullptr;
    QWidget *m_runtimeCard = nullptr;
    QLabel *m_runtimeLight = nullptr;
    QLabel *m_navCaption = nullptr;
    QLabel *m_sidebarArt = nullptr;
    QWidget *m_orbitBar = nullptr;
    QLabel *m_orbitName = nullptr;
    QLabel *m_autoSaveCaption = nullptr;
    int m_navigationState = -1;
    QWidget *m_navigationBar = nullptr;
    QWidget *m_commandBar = nullptr;
    QWidget *m_profileControls = nullptr;
    QLineEdit *m_activeProfileName = nullptr;
    QLabel *m_profileCaption = nullptr;
    QLabel *m_profileSelectionHint = nullptr;
    QLabel *m_profileSaveState = nullptr;
    QSet<QString> m_failedProfileSections;
    bool m_profileHasSaved = false;
    QButtonGroup *m_navigationGroup = nullptr;

    bool m_rememberWindowPosition = false;
    bool m_windowGeometryReady = false;
    QByteArray m_lastWindowGeometry;
    QRect m_lastNormalWindowRect;
    QTimer *m_windowStateSaveTimer = nullptr;

    RuntimeEngine *m_primaryRuntime = nullptr;
    RuntimeEngine *m_secondaryRuntime = nullptr;
    QComboBox *m_secondaryProfile = nullptr;
    struct InstanceView {
        QLabel *profile = nullptr;
        QLabel *status = nullptr;
        QLabel *port = nullptr;
        QLabel *session = nullptr;
        QLabel *attacks = nullptr;
        QLabel *walls = nullptr;
        QLabel *recoveries = nullptr;
    };
    InstanceView m_primaryView, m_secondaryView;
    QLabel *m_systemPerformance = nullptr;
    QPlainTextEdit *m_secondaryLog = nullptr;
    QPushButton *m_startPrimary = nullptr;
    QPushButton *m_stopPrimary = nullptr;
    QPushButton *m_startSecondary = nullptr;
    QPushButton *m_stopSecondary = nullptr;
    QPushButton *m_startAll = nullptr;
    QPushButton *m_stopAll = nullptr;
    QTimer *m_dualStartTimer = nullptr;
    QString m_primaryStatus = "STOPPED", m_secondaryStatus = "STOPPED";
    QString m_primaryLaunchProfile, m_secondaryLaunchProfile;
    int m_primaryPort = 0, m_secondaryPort = 0;
    int m_primaryAttacks = 0, m_primaryWalls = 0, m_primaryRecoveries = 0;
    QElapsedTimer m_primaryClock, m_secondaryClock;
    qint64 m_primaryElapsed = 0, m_secondaryElapsed = 0;
    quint64 m_lastSystemIdle = 0, m_lastSystemTotal = 0;
    bool m_toolsLocked = false;
    int m_secondaryAttacks = 0, m_secondaryWalls = 0, m_secondaryRecoveries = 0;
    bool m_closing = false;
    QWidget *createInstancesPage();
    void refreshInstanceProfiles();
    void refreshInstanceControls();
    void refreshSystemPerformance();
    bool primaryLaunchAllowed();
    bool secondaryLaunchAllowed(bool notify = true);
    void startSecondary();
    void startAllInstances();
    void stopAllInstances();

    QWidget *createNavigationBar();
    QWidget *createCommandBar();
    void setCurrentPage(int pageIndex);
    void applySkin(bool orbit, bool persist = true);
    void sizeNavigation();
    QString windowStatePath() const;
    void loadWindowState();
    void saveWindowState();
    void captureWindowGeometry();
    void restoreRememberedWindowGeometry();
    void scheduleWindowStateSave();
    void updateProfileState();
    bool canReplaceProfileData();

    void refreshProfileCombo(
        const QString &selected =
            QString()
    );

    void loadSelectedProfile();
    void saveSelectedProfile();
    void createNewProfile();
    void deleteSelectedProfile();
};
