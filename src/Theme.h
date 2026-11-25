#pragma once
#include <QString>
#include <QPalette>
#include <QColor>

namespace Theme
{
// Midnight Gold color palette; compact Dashboard 2.0 layout preserved.
inline QPalette palette()
{
    QPalette p;
    p.setColor(QPalette::Window,QColor("#0B1521"));
    p.setColor(QPalette::WindowText,QColor("#E8EEF5"));
    p.setColor(QPalette::Base,QColor("#112232"));
    p.setColor(QPalette::AlternateBase,QColor("#172839"));
    p.setColor(QPalette::Text,QColor("#E8EEF5"));
    p.setColor(QPalette::Button,QColor("#1B2D40"));
    p.setColor(QPalette::ButtonText,QColor("#E8EEF5"));
    p.setColor(QPalette::Highlight,QColor("#D9B765"));
    p.setColor(QPalette::HighlightedText,QColor("#101923"));
    p.setColor(QPalette::Light,QColor("#32465A"));
    p.setColor(QPalette::Mid,QColor("#2C4156"));
    p.setColor(QPalette::Dark,QColor("#0A111C"));
    p.setColor(QPalette::PlaceholderText,QColor("#8297A9"));
    p.setColor(QPalette::Disabled,QPalette::Text,QColor("#8094A5"));
    p.setColor(QPalette::Disabled,QPalette::ButtonText,QColor("#8094A5"));
    return p;
}
inline const QString modernStyle =
    QString::fromUtf8(R"QSS(
QWidget { color: #DDE7EF; font-family: "Segoe UI", "Inter", sans-serif; font-size: 7.4pt; }
QMainWindow, QDialog, QWidget#AppBody, QFrame#ContentArea { background: #0B1521; }
QLabel { border: none; background: transparent; }
QScrollArea, QScrollArea > QWidget > QWidget, QStackedWidget { border: none; background: transparent; }
QFrame#DesktopCommandBar { background: #101E2D; border: none; border-bottom: 1px solid #30465B; }
QFrame#DesktopNavigation { background: #101E2D; border: none; border-bottom: 1px solid #30465B; }
QToolButton#DesktopNavButton { min-height: 25px; color: #DDE7EF; padding: 0 6px; font-size: 7.4pt; border: none; border-radius: 0; background: transparent; }
QToolButton#DesktopNavButton:hover { color: #DDE7EF; background: #253A4D; }
QToolButton#DesktopNavButton:checked { color: #101923; background: #D9B765; border-bottom: 2px solid #D9B765; }
QToolButton#DesktopNavButton:focus { border-top: 1px solid #D9B765; }
QStatusBar { background: #101E2D; border-top: 1px solid #30465B; }
QStatusBar::item { border: none; }
QStatusBar QLabel { font-size: 8pt; padding: 0 5px; }
QLineEdit#ActiveProfileName { background: transparent; border: none; min-height: 0; padding: 0 3px; color: #DDE7EF; font-size: 8pt; font-weight: 600; }
QLabel#ProfileSaveState { color: #5FDCAD; font-size: 8pt; }
QLabel#ProfileSaveState[failed="true"], QLabel#FormError { color: #F17E88; }
QLabel#ProfilePendingBadge { color: #E3BE73; background: #342C1D; border: 1px solid #786035; padding: 2px 5px; border-radius: 3px; font-size: 7.5pt; }
QComboBox#ProfileCombo[pending="true"] { border-color: #30465B; background: #0F2031; }
QLabel#PageTitle { font-size: 9.6pt; font-weight: 600; color: #ECF1F7; }
QLabel#PageSubtitle, QLabel#HintText, QLabel#GeometryStatus { color: #A6B7C7; font-size: 7.2pt; }
QLabel#CardTitle, QLabel#RoleTitle, QLabel#LineupAsset, QLabel#SessionTitle { font-size: 7.8pt; font-weight: 600; color: #ECF1F7; }
QLabel#FieldLabel, QLabel#FieldCaption, QLabel#TinyCaption, QLabel#PresetTitle, QLabel#ModernTopFieldCaption { color: #A6B7C7; font-size: 7.1pt; }
QLabel#SectionCaption, QLabel#PageEyebrow { color: #E3BE73; font-size: 7.2pt; font-weight: 600; }
QFrame#Card, QFrame#MiniCard, QFrame#ToolsRaisedCard, QFrame#LicenseHero, QFrame#AssetCreateDrawer { background: #112232; border: 1px solid #30465B; border-radius: 3px; }
QTabWidget#AutomationTabs::pane { background: #152638; border: 1px solid #30465B; border-radius: 3px; }
QTabBar::tab { color: #A6B7C7; background: #152638; border: 1px solid #30465B; padding: 3px 8px; font-size: 7.3pt; }
QTabBar::tab:selected { color: #101923; background: #D9B765; border-color: #D9B765; }
QTabBar::tab:hover:!selected { background: #253A4D; }
QFrame#RuntimeCard, QFrame#MetricCard { background: transparent; border: none; }
QLabel#MetricValue { color: #ECF1F7; font-size: 8.5pt; font-weight: 500; }
QLabel#CountBadge, QLabel#VersionBadge, QLabel#AutoSaveBadge { background: transparent; color: #E3BE73; font-size: 8pt; padding: 0; border: none; }
QLabel#StatusReady { color: #5FDCAD; font-size: 8pt; font-weight: 600; }
QLabel#StatusStopped { color: #F17E88; font-size: 8pt; }
QLabel#RuntimeStateBadge, QLabel#LicenseStatusBadge { color: #DDE7EF; background: #16342F; padding: 2px 6px; border: 1px solid #30465B; border-radius: 2px; font-size: 8pt; }
QLabel#RuntimeStateBadge[running="true"], QLabel#LicenseStatusBadge[active="true"] { background: #14503D; border-color: #246E5B; color: #ECF1F7; }
QLabel#LicenseStatusBadge[active="false"] { background: #3A1F2C; border-color: #30465B; color: #F17E88; }
QLabel#LicenseMetricValue { color: #ECF1F7; font-size: 8pt; }
QLabel#LicenseMetricValueStrong { color: #ECF1F7; font-size: 9pt; font-weight: 600; }
QFrame#LicenseStrip { background: #152638; border: 1px solid #30465B; border-radius: 3px; }
QFrame#DeveloperOfflineStrip { background: #123A32; border: 1px solid #246E5B; border-radius: 3px; }
)QSS") +
    QString::fromUtf8(R"QSS(QFrame#DeveloperOfflineStrip QLabel#CardTitle { color: #5FDCAD; }
QFrame#DeveloperOfflineStrip QLabel#HintText { color: #5FDCAD; }
QFrame#SessionStrip { background: #342A1A; border: 1px solid #30465B; border-radius: 3px; }
QLabel#SessionDuration, QLabel#SessionAttackCount, QLabel#SessionRecoveryCount { color: #ECF1F7; font-size: 8.5pt; font-weight: 600; }
QFrame#OptionRow { background: transparent; border: none; }
QPushButton, QToolButton { background: #152638; color: #DDE7EF; border: 1px solid #30465B; border-radius: 3px; padding: 0 5px; min-height: 20px; font-size: 7.3pt; font-weight: 500; }
QPushButton:hover, QToolButton:hover { background: #253A4D; border-color: #48627B; }
QPushButton:pressed, QToolButton:pressed { background: #2D4052; }
QPushButton:focus, QToolButton:focus { border: 1px solid #D9B765; }
QPushButton:disabled, QToolButton:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QPushButton#PrimaryButton, QPushButton#AssetEditSave, QPushButton#WallAdd, QPushButton#AutomationSave, QPushButton#UpgradeAddTarget { background: #D9B765; border-color: #D9B765; color: #0D1925; font-weight: 600; }
QPushButton#PrimaryButton:hover, QPushButton#AssetEditSave:hover, QPushButton#WallAdd:hover, QPushButton#AutomationSave:hover, QPushButton#UpgradeAddTarget:hover { background: #E6C878; }
QPushButton#PrimaryButton:disabled, QPushButton#WallAdd:disabled, QPushButton#AutomationSave:disabled, QPushButton#UpgradeAddTarget:disabled { color: #72869A; background: #5A4A2F; border-color: #D9B765; }
QPushButton#UpgradeDeleteTarget, QPushButton#WallDelete, QPushButton#DangerButton, QPushButton#FlowDangerButton, QPushButton#IconDangerButton { color: #F17E88; background: #3A1F2C; border-color: #754454; }
QPushButton#UpgradeDeleteTarget:hover, QPushButton#WallDelete:hover, QPushButton#DangerButton:hover, QPushButton#FlowDangerButton:hover, QPushButton#IconDangerButton:hover { background: #522738; border-color: #754454; }
QPushButton#WallDelete:disabled, QPushButton#DangerButton:disabled, QPushButton#IconDangerButton:disabled { color: #F17E88; background: #3A1F2C; border-color: #754454; }
QPushButton#GhostButton { background: #152638; }
QPushButton#GoldSoftButton { background: #342C1D; color: #E3BE73; border-color: #786035; }
QPushButton#PillButton, QPushButton#ModeTile { background: #152638; color: #DDE7EF; border: 1px solid #30465B; min-height: 21px; font-size: 7.3pt; padding: 0 5px; border-radius: 3px; }
QPushButton#PillButton:hover, QPushButton#ModeTile:hover { background: #253A4D; border-color: #48627B; }
QPushButton#PillButton:checked, QPushButton#ModeTile:checked { background: #D9B765; color: #101923; border-color: #D9B765; }
QPushButton#PillButton:checked:hover, QPushButton#ModeTile:checked:hover { background: #E6C878; }
QPushButton#PillButton:disabled, QPushButton#ModeTile:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QPushButton#TabButton, QPushButton#ToolsTabButton { background: #152638; color: #DDE7EF; min-height: 21px; padding: 0 7px; font-size: 7.3pt; border: 1px solid #30465B; border-radius: 2px; }
QPushButton#TabButton:checked, QPushButton#ToolsTabButton:checked { background: #D9B765; color: #101923; border-color: #D9B765; }
QFrame#SectionTabs, QFrame#ToolsTabsCard { border: none; background: transparent; }
QPushButton#IconButton, QPushButton#IconDangerButton { min-height: 20px; min-width: 20px; padding: 0; border-radius: 3px; }
QPushButton#IconButton { background: transparent; border-color: transparent; }
QPushButton#IconButton:hover { background: #253A4D; border-color: #48627B; }
QToolButton#ProfileMenuButton { padding: 0 4px; min-width: 23px; }
QToolButton#ProfileMenuButton::menu-indicator { image: none; width: 0; }
QPushButton#SmallButton, QPushButton#FlowActionButton, QPushButton#FlowDangerButton { min-height: 20px; padding: 0 4px; font-size: 7.2pt; }
)QSS") +
    QString::fromUtf8(R"QSS(QPushButton#SetPrimaryImageButton { min-height: 20px; min-width: 0; padding: 0 2px; font-size: 7.2pt; }
QToolButton#SkillStepButton { min-height: 0; min-width: 0; padding: 0; border: none; border-radius: 0; background: #152638; color: #DDE7EF; font-size: 7pt; }
QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background: #0F2031; color: #DDE7EF; border: 1px solid #30465B; border-radius: 3px; padding: 0 4px; min-height: 20px; font-size: 7.4pt; selection-background-color: #D9B765; selection-color: #101923; }
QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border-color: #D9B765; }
QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QComboBox { padding-right: 22px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 17px; border: none; background: #263B50; }
QComboBox::down-arrow { image: url(:/ui/studio_down.png); width: 8px; height: 5px; }
QComboBox QAbstractItemView { background: #0F2031; color: #DDE7EF; border: 1px solid #30465B; outline: none; selection-background-color: #D9B765; selection-color: #101923; padding: 2px; }
QSpinBox, QDoubleSpinBox { padding-right: 21px; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 17px; background: #263B50; border-left: 1px solid #30465B; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 17px; background: #263B50; border-left: 1px solid #30465B; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url(:/ui/studio_up.png); width: 8px; height: 5px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url(:/ui/studio_down.png); width: 8px; height: 5px; }
QSpinBox#LineupSkillSpin, QDoubleSpinBox#LineupSpellDelaySpin { min-height: 0; padding: 0 4px; border: none; background: transparent; font-size: 8pt; }
QDoubleSpinBox#LineupSpellDelaySpin { padding-right: 18px; }
QComboBox#LineupRowCombo { min-height: 0; background: #0F2031; border-color: #30465B; font-size: 8pt; padding-left: 5px; }
QFrame#LineupRow, QFrame#AssetRow, QFrame#FlowRow { background: #112232; border: 1px solid #30465B; border-radius: 2px; }
QFrame#LineupRow { border-left: 2px solid #219B86; }
QFrame#LineupRow[category="HERO"] { border-left-color: #D9B765; }
QFrame#LineupRow[category="SPELL"] { border-left-color: #AF7CCD; }
QLabel#LineupIndex, QLabel#FlowNumber { color: #DDE7EF; background: transparent; font-size: 8pt; }
QLabel#LineupQty { color: #DDE7EF; font-size: 8.5pt; }
QFrame#LineupSkillControl { background: #213346; border: 1px solid #30465B; border-radius: 2px; }
QLabel#LineupSkillLabel { color: #DDE7EF; font-size: 7pt; }
QFrame#AssetPreview { border: 1px solid #30465B; background: #112232; border-radius: 2px; }
QLabel#AssetMissingText { color: #DDE7EF; }
QLabel#RoleReady { color: #5FDCAD; background: #14503D; border-radius: 2px; padding: 2px 4px; font-size: 8pt; }
QLabel#RoleMissing { color: #F17E88; background: #3A1F2C; border-radius: 2px; padding: 2px 4px; font-size: 8pt; }
QLabel#RoleOptional { color: #E3BE73; background: #342C1D; border-radius: 2px; padding: 2px 4px; font-size: 8pt; }
QCheckBox { background: transparent; spacing: 6px; color: #DDE7EF; }
QCheckBox::indicator { width: 13px; height: 13px; border: 1px solid #30465B; border-radius: 2px; background: #112232; }
QCheckBox::indicator:checked { background: #159C7A; border-color: #159C7A; image: url(:/ui/studio_check.png); }
QTreeWidget { border: 1px solid #30465B; border-radius: 2px; background: #102130; alternate-background-color: #102130; outline: none; }
QTreeWidget::item { padding: 1px 3px; border: none; min-height: 21px; }
QTreeWidget::item:selected { background: #D9B765; color: #101923; }
QTreeWidget::item:hover { background: #253A4D; }
)QSS") +
    QString::fromUtf8(R"QSS(QHeaderView::section { background: #203447; color: #DDE7EF; border: none; border-bottom: 1px solid #30465B; padding: 4px 6px; font-size: 8pt; }
QFrame#AssetInspector { background: #112232; border: 1px solid #30465B; border-radius: 2px; }
QFrame#AssetImageTile { background: #112232; border: 1px solid #30465B; border-radius: 3px; }
QToolButton#AssetImageThumb { background: #152638; border: 1px solid #30465B; border-radius: 2px; padding: 0; min-width: 0; min-height: 0; }
QToolButton#AssetImageThumb:hover { background: #253A4D; border-color: #48627B; }
QToolButton#AssetImageThumb:checked { background: #243C4B; border-color: #D9B765; }
QLabel#AssetImageCaption { color: #A6B7C7; font-size: 7.5pt; }
QSplitter::handle { background: #152638; }
QPlainTextEdit { background: #0E1C2C; border: 1px solid #30465B; border-radius: 2px; padding: 6px; selection-background-color: #D9B765; }
QPlainTextEdit#RuntimeLog { background: #0E1C2C; color: #DDE7EF; font-family: "Cascadia Code", "Consolas", monospace; font-size: 8pt; }
QFrame#LogToolbar { background: transparent; border: none; }
QLabel#LicenseBrand { color: #E3BE73; font-size: 8pt; }
QLabel#LicenseStatus { background: #152638; color: #DDE7EF; border: 1px solid #30465B; border-radius: 2px; padding: 7px; }
QScrollBar:vertical { background: #0D1A29; width: 7px; margin: 1px 0; }
QScrollBar::handle:vertical { background: #1C2D3E; min-height: 25px; border-radius: 2px; }
QScrollBar::handle:vertical:hover { background: #253A4D; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: #0D1A29; height: 7px; }
QScrollBar::handle:horizontal { background: #1C2D3E; min-width: 25px; border-radius: 2px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QMenu { background: #112232; color: #DDE7EF; border: 1px solid #30465B; padding: 3px; }
QMenu::item { padding: 6px 18px; }
QMenu::item:selected { background: #D9B765; color: #101923; }
QToolTip { background: #253346; color: #DDE7EF; border: 1px solid #30465B; padding: 5px; }

/* Dashboard 2.0: scoped widgets; other pages retain the established theme. */
QWidget#DashboardV2Content { background: #0B1521; }
QFrame#DashboardHero { background: #142739; border: 1px solid #30465B; border-radius: 9px; }
QLabel#DashboardEyebrow { color: #E3BE73; font-weight: 700; font-size: 7.5pt; }
QLabel#DashboardHeading { color: #ECF1F7; font-size: 10pt; font-weight: 700; }
QLabel#DashboardSubtext { color: #A6B7C7; font-size: 7pt; }
QFrame#DashboardContext { background: #152638; border: 1px solid #30465B; border-radius: 5px; }
QLabel#DashboardContextKey { color: #A6B7C7; font-weight: 600; font-size: 6.8pt; }
QLabel#DashboardContextValue { color: #ECF1F7; font-weight: 600; font-size: 7.6pt; }
QFrame#DashboardStatTile { background: #182B3D; border: 1px solid #30465B; border-radius: 5px; }
QLabel#DashboardStatCaption { color: #A6B7C7; font-size: 6.9pt; font-weight: 600; }
QLabel#SessionDuration, QLabel#SessionAttackCount, QLabel#SessionWallCount, QLabel#SessionRecoveryCount {
    color: #ECF1F7; font-size: 9.7pt; font-weight: 700; padding: 0; }
QLabel#SessionWallCount { color: #E3BE73; }
QLabel#DashboardSessionFootnote { color: #A6B7C7; font-size: 6.8pt; font-weight: 500; }
QPushButton#DashStartButton, QPushButton#DashStopButton, QPushButton#DashAttackButton {
    font-size: 7.6pt; font-weight: 700; border-radius: 4px; min-height: 22px; max-height: 22px; }
QPushButton#DashStartButton { color: #0D1925; background: #D9B765; border: 1px solid #D9B765; }
QPushButton#DashStartButton:hover { background: #E6C878; }
QPushButton#DashStartButton:disabled { color: #72869A; background: #5A4A2F; border-color: #D9B765; }
QPushButton#DashStopButton { color: #F17E88; background: #152638; border: 1px solid #754454; }
)QSS") +
    QString::fromUtf8(R"QSS(QPushButton#DashStopButton:hover { background: #4C2635; }
QPushButton#DashStopButton:disabled { color: #887A85; background: #182535; border-color: #754454; }
QPushButton#DashAttackButton { color: #DDE7EF; background: #152638; border: 1px solid #30465B; }
QPushButton#DashAttackButton:hover { background: #253A4D; }
QPushButton#DashAttackButton:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QFrame#DashboardSectionCard, QFrame#DashboardUpgradeTargetsCard { background: #112232; border: 1px solid #30465B; border-radius: 5px; }
QLabel#DashboardSectionNumber { color: #E3BE73; background: #152638; border: 1px solid #30465B; border-radius: 3px; font-weight: 700; font-size: 7pt; }
QLabel#DashboardSectionTitle { color: #ECF1F7; font-size: 7.8pt; font-weight: 700; }
QLabel#DashboardSectionSubtitle { color: #A6B7C7; font-size: 7pt; }
QLabel#DashboardInlineNote { color: #DDE7EF; font-size: 7pt; }
QPushButton#DashboardModeUpgradeFarm, QPushButton#DashboardModeFarmOnly, QPushButton#DashboardModeRank { background: #152638; color: #DDE7EF; border: 1px solid #30465B; border-radius: 4px; min-height: 22px; max-height: 22px; font-weight: 700; font-size: 7.2pt; }
QPushButton#DashboardModeUpgradeFarm:hover, QPushButton#DashboardModeFarmOnly:hover, QPushButton#DashboardModeRank:hover { background: #253A4D; border-color: #48627B; }
QPushButton#DashboardModeUpgradeFarm:checked, QPushButton#DashboardModeFarmOnly:checked, QPushButton#DashboardModeRank:checked { background: #D9B765; color: #101923; border: 1px solid #D9B765; }
QPushButton#DashboardModeUpgradeFarm:checked:hover, QPushButton#DashboardModeFarmOnly:checked:hover, QPushButton#DashboardModeRank:checked:hover { background: #E6C878; }
QPushButton#DashboardModeUpgradeFarm:disabled, QPushButton#DashboardModeFarmOnly:disabled, QPushButton#DashboardModeRank:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QPushButton#DashboardModeUpgradeFarm:checked:disabled, QPushButton#DashboardModeFarmOnly:checked:disabled, QPushButton#DashboardModeRank:checked:disabled { color: #101923; background: #786742; border-color: #D9B765; }
QPushButton#DashboardAfterFarm, QPushButton#DashboardAfterUpgrade { background: #152638; color: #DDE7EF; border: 1px solid #30465B; min-height: 21px; font-size: 7.2pt; padding: 0 5px; border-radius: 4px; }
QPushButton#DashboardAfterFarm:checked, QPushButton#DashboardAfterUpgrade:checked { background: #D9B765; color: #101923; border-color: #D9B765; }
QPushButton#DashboardAfterFarm:disabled, QPushButton#DashboardAfterUpgrade:disabled { color: #72869A; background: #182535; border-color: #30465B; }
QPushButton#DashboardAfterFarm:checked:disabled, QPushButton#DashboardAfterUpgrade:checked:disabled { color: #101923; background: #786742; border-color: #D9B765; }
QFrame#DashboardRankContinuation { background: #152638; border: 1px solid #30465B; border-radius: 4px; }
QFrame#DashOptionRow { background: #152638; border: 1px solid #30465B; border-radius: 3px; }
QLabel#DashboardOptionLabel { color: #DDE7EF; font-size: 7.3pt; font-weight: 600; }
QPushButton#DashDisclosure { text-align: left; background: transparent; border: none; color: #DDE7EF; font-size: 7.6pt; font-weight: 700; min-height: 18px; max-height: 18px; padding: 0 3px; }
QPushButton#DashDisclosure:hover { background: #253A4D; }
QFrame#DashboardFooterStrip { background: #192938; border: 1px solid #30465B; border-radius: 4px; }
QLabel#DashboardFooterTitle { color: #DDE7EF; font-size: 7pt; font-weight: 700; }
QLabel#DashboardFooterValue { color: #A6B7C7; font-size: 7pt; }
)QSS");
inline const QString appStyle=modernStyle;
inline QString styleFor(bool) {return modernStyle;}
}
