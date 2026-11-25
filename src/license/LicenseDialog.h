#pragma once

#include <QDialog>
#include <QString>

class QLabel;
class LicenseManager;
class QLineEdit;
class QPushButton;

class LicenseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LicenseDialog(
        LicenseManager *manager,
        QWidget *parent = nullptr,
        const QString &initialMessage = QString(),
        bool validateCachedOnOpen = true
    );

private:
    LicenseManager *m_manager = nullptr;
    QLabel *m_status = nullptr;
    QLabel *m_deviceId = nullptr;
    QLabel *m_server = nullptr;
    QLineEdit *m_licenseKey = nullptr;
    QPushButton *m_activate = nullptr;
    QPushButton *m_retry = nullptr;
    QString m_initialMessage;
    bool m_validateCachedOnOpen = true;

    void validateExisting();
    void activateEnteredKey();
    void setBusy(bool busy, const QString &message = QString());
    void showCurrentStateAndAccept();
};
