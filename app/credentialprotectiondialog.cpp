#include "credentialprotectiondialog.h"
#include "credentialprotection.h"
#include "communitycredentialservice.h"
#include "usmcredentialservice.h"
#include "dialoglayout.h"
#include "credentialkeyjob.h"
#include <QApplication>
#include <QPointer>
#include <QProgressBar>
#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
using ApplyKey = std::function<bool(const CredentialVault::PreparedKey *)>;
using KeyDone = std::function<void(bool, const QString &)>;

// A modal child prevents concurrent credential edits, while its event loop
// remains free to repaint, service timers and Cancel. It never owns services.
void runPasswordWork(CredentialProtection *protection, QWidget *parent, const QString &password,
                     CredentialVault::KeyOperation operation, const ApplyKey &apply, const KeyDone &done)
{
    auto prepared = protection->prepareKey(operation, password);
    if (!prepared.valid) { done(false, protection->error()); return; }
    auto *progress = new QDialog(parent);
    progress->setAttribute(Qt::WA_DeleteOnClose);
    progress->setObjectName("CredentialKeyProgress"); progress->setWindowTitle(QObject::tr("Password protection"));
    auto *layout = new QVBoxLayout(progress);
    layout->addWidget(new QLabel(QObject::tr("Checking the password…"), progress));
    auto *bar = new QProgressBar(progress); bar->setRange(0, 0); layout->addWidget(bar);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, progress); layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, progress, &QDialog::reject);
    auto *job = new CredentialKeyJob(progress);
    auto completed = std::make_shared<bool>(false);
    QPointer<CredentialProtection> guard(protection);
    QObject::connect(progress, &QDialog::finished, job, [job, done, completed] {
        job->cancel();
        if (!*completed) { *completed = true; done(false, QString()); }
    });
    QObject::connect(protection, &QObject::destroyed, progress, &QDialog::reject);
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, progress, &QDialog::reject);
    QPointer<QDialog> progressGuard(progress);
    QObject::connect(job, &CredentialKeyJob::finished, progress,
        [progressGuard, guard, prepared, apply, done, completed](const QByteArray &keys, const QString &error) mutable {
            auto progress = progressGuard;
            if (!guard) { progress->reject(); return; }
            prepared.keys = keys;
            const bool success = error.isEmpty() && apply(&prepared);
            if (!progress || !guard) return;
            const QString message = error.isEmpty() ? guard->error() : error;
            prepared.keys.fill('\0');
            *completed = true;
            progress->accept();
            done(success, message);
        });
    progress->open();
    job->start(password, prepared.salt, prepared.iterations);
}
}

bool PromptToUnlockCredentials(CredentialProtection *protection, QWidget *parent,
    const std::function<bool(const QString &, const CredentialVault::PreparedKey *)> &attempt)
{
    QPointer<QDialog> dialog = new QDialog(parent);
    dialog->setObjectName("CredentialUnlockPrompt"); dialog->setWindowTitle(QObject::tr("Unlock credentials"));
    auto *layout = new QVBoxLayout(dialog);
    auto *hint = new QLabel(QObject::tr("Enter the master password to unlock the saved credentials."), dialog);
    hint->setObjectName("CredentialUnlockHint"); hint->setWordWrap(true); layout->addWidget(hint);
    auto *password = new QLineEdit(dialog); password->setObjectName("CredentialUnlockPassword");
    password->setEchoMode(QLineEdit::Password); password->setAccessibleName(QObject::tr("Master password"));
    layout->addWidget(password);
    auto *bar = new QProgressBar(dialog); bar->setObjectName("CredentialUnlockProgress");
    bar->setRange(0, 0); bar->hide(); layout->addWidget(bar);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
    layout->addWidget(buttons);
    QPointer<CredentialProtection> guard(protection);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    QObject::connect(protection, &QObject::destroyed, dialog, &QDialog::reject);
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, [=] {
        if (!guard || !password->isEnabled()) return;
        const QString entered = password->text();
        auto prepared = guard->prepareKey(CredentialVault::KeyOperation::Unlock, entered);
        if (!prepared.valid) { hint->setText(guard->error()); return; }
        password->setEnabled(false); buttons->button(QDialogButtonBox::Ok)->setEnabled(false);
        hint->setText(QObject::tr("Checking the password…")); bar->show();
        auto *job = new CredentialKeyJob(dialog);
        QObject::connect(dialog, &QDialog::finished, job, &CredentialKeyJob::cancel);
        QObject::connect(job, &CredentialKeyJob::finished, dialog,
            [=](const QByteArray &keys, const QString &error) mutable {
                job->deleteLater();
                if (!guard) { dialog->reject(); return; }
                prepared.keys = keys;
                const bool success = error.isEmpty() && (attempt ? attempt(entered, &prepared)
                                                                 : guard->unlockVault(entered, &prepared));
                prepared.keys.fill('\0');
                if (!dialog || !guard) return; // completion callbacks may close their owner
                if (success) { password->clear(); dialog->accept(); return; }
                hint->setText(error.isEmpty() ? guard->error() : error);
                bar->hide(); password->setEnabled(true); password->selectAll(); password->setFocus();
                buttons->button(QDialogButtonBox::Ok)->setEnabled(true);
            });
        job->start(entered, prepared.salt, prepared.iterations);
    });
    DialogLayout::initialize(*dialog, QSize(440, 180));
    const bool unlocked = dialog->exec() == QDialog::Accepted;
    if (dialog) delete dialog;
    return unlocked;
}

CredentialProtectionDialog::CredentialProtectionDialog(CredentialProtection *p,
    CommunityCredentialService *c, UsmCredentialService *u, const QString &legacyFile, QWidget *parent)
    : QDialog(parent), protection(p), communities(c), users(u), legacyUsmFile(legacyFile)
{
    setObjectName("CredentialProtectionDialog"); setWindowTitle(tr("Password protection"));
    auto *layout = new QVBoxLayout(this);
    summary = new QLabel(this); summary->setObjectName("CredentialProtectionSummary");
    summary->setWordWrap(true); summary->setProperty("heading", true);
    detail = new QLabel(this); detail->setObjectName("CredentialProtectionDetail"); detail->setWordWrap(true);
    result = new QLabel(this); result->setObjectName("CredentialProtectionResult"); result->setWordWrap(true);
    layout->addWidget(summary); layout->addWidget(detail); layout->addWidget(result); layout->addStretch();
    auto *actions = new QHBoxLayout;
    turnOnButton = new QPushButton(tr("Turn on…"), this); turnOnButton->setObjectName("CredentialProtectionOn");
    turnOffButton = new QPushButton(tr("Turn off…"), this); turnOffButton->setObjectName("CredentialProtectionOff");
    changeButton = new QPushButton(tr("Change password…"), this); changeButton->setObjectName("CredentialProtectionChange");
    unlockButton = new QPushButton(tr("Unlock…"), this); unlockButton->setObjectName("CredentialProtectionUnlock");
    for (auto *b : {turnOnButton, unlockButton, changeButton, turnOffButton}) { b->setAutoDefault(false); actions->addWidget(b); }
    actions->addStretch(); layout->addLayout(actions);
    auto *close = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(close, &QDialogButtonBox::rejected, this, &QDialog::accept);
    layout->addWidget(close);
    connect(turnOnButton, &QPushButton::clicked, this, &CredentialProtectionDialog::turnOn);
    connect(turnOffButton, &QPushButton::clicked, this, &CredentialProtectionDialog::turnOff);
    connect(changeButton, &QPushButton::clicked, this, &CredentialProtectionDialog::changePassword);
    connect(unlockButton, &QPushButton::clicked, this, &CredentialProtectionDialog::unlock);
    DialogLayout::initialize(*this, QSize(520, 280));
    refresh();
}

void CredentialProtectionDialog::refresh()
{
    const bool on = protection->isEnabled(), open = protection->isUnlocked();
    const bool unreadable = !on && (communities->isLocked() || users->isLocked());
    turnOnButton->setVisible(!on && !unreadable);
    unlockButton->setVisible(on && !open);
    changeButton->setVisible(on && open);
    turnOffButton->setVisible(on && open);
    if (unreadable) {
        summary->setText(tr("The protected credentials cannot be opened."));
        detail->setText(tr("The credential files say their secrets are password protected, but the vault file is missing:\n%1\n\n"
                           "Restore the vault file from a backup. Nothing was deleted; without it the secrets must be entered again.")
                            .arg(protection->vaultPath()));
    } else if (!on) {
        summary->setText(tr("Saved credentials are not password protected."));
        detail->setText(tr("Communities and SNMPv3 passwords are kept in this computer's settings folder as readable text, "
                           "so anyone who can read your files can read them. A master password encrypts them. "
                           "If you forget it, the saved secrets cannot be recovered and must be entered again."));
    } else if (!open) {
        summary->setText(tr("Saved credentials are locked."));
        detail->setText(tr("Enter the master password to use them. Until then the credential names are listed, "
                           "but no secret is loaded or sent."));
    } else {
        summary->setText(tr("Saved credentials are password protected."));
        detail->setText(tr("Communities and SNMPv3 passwords are stored encrypted. The master password is asked "
                           "for when MIB Navigator starts. It is never saved."));
    }
}

bool CredentialProtectionDialog::askNewPassword(QString *password)
{
    bool ok = false;
    const QString first = QInputDialog::getText(this, tr("Master password"),
        tr("Choose a master password."), QLineEdit::Password, QString(), &ok);
    if (!ok) return false;
    if (first.isEmpty()) { result->setText(tr("The master password cannot be empty.")); return false; }
    const QString second = QInputDialog::getText(this, tr("Master password"),
        tr("Enter the master password again."), QLineEdit::Password, QString(), &ok);
    if (!ok) return false;
    if (first != second) { result->setText(tr("The two passwords did not match. Nothing was changed.")); return false; }
    *password = first;
    return true;
}

void CredentialProtectionDialog::setBusy(bool busy)
{
    for (auto *button : {turnOnButton, turnOffButton, changeButton, unlockButton}) button->setEnabled(!busy);
}

void CredentialProtectionDialog::turnOn()
{
    result->clear();
    QString password;
    if (!askNewPassword(&password)) return;
    setBusy(true);
    QPointer<CredentialProtectionDialog> self(this);
    runPasswordWork(protection, this, password, CredentialVault::KeyOperation::Create,
        [this, password](const CredentialVault::PreparedKey *key) { return protection->enable(password, communities, users, key); },
        [self](bool success, const QString &error) {
            if (!self) return;
            self->setBusy(false); self->refresh();
            if (!success) { self->result->setText(error); return; }
            QString message = tr("Password protection is on. Saved secrets are now encrypted.");
            if (!self->legacyUsmFile.isEmpty() && QFile::exists(self->legacyUsmFile))
                message += tr("\n\nAn older MIB Navigator or SnmpB file, %1, may still contain SNMPv3 passwords as readable text. "
                              "It is no longer used and was not changed or deleted; remove it yourself if you do not need it.")
                               .arg(self->legacyUsmFile);
            self->result->setText(message);
        });
}

void CredentialProtectionDialog::turnOff()
{
    result->clear();
    bool accepted = false;
    const QString password = QInputDialog::getText(this, tr("Turn off password protection"),
        tr("Saved communities and SNMPv3 passwords will be stored as readable text again.\n\nEnter the master password to confirm."),
        QLineEdit::Password, QString(), &accepted);
    if (!accepted) return;
    if (!protection->disable(password, communities, users)) {
        result->setText(protection->error()); refresh();
        QMessageBox::warning(this, tr("Password protection"), protection->error());
        return;
    }
    result->setText(tr("Password protection is off."));
    refresh();
    QMessageBox::information(this, tr("Password protection"), tr("Password protection is off."));
}

void CredentialProtectionDialog::changePassword()
{
    result->clear();
    bool ok = false;
    const QString current = QInputDialog::getText(this, tr("Change master password"),
        tr("Enter the current master password."), QLineEdit::Password, QString(), &ok);
    if (!ok) return;
    QString replacement;
    if (!askNewPassword(&replacement)) return;
    setBusy(true);
    QPointer<CredentialProtectionDialog> self(this);
    runPasswordWork(protection, this, replacement, CredentialVault::KeyOperation::ChangePassword,
        [this, current, replacement](const CredentialVault::PreparedKey *key) {
            return protection->changePassword(current, replacement, key);
        }, [self](bool success, const QString &error) {
            if (!self) return;
            self->setBusy(false); self->refresh();
            self->result->setText(success ? tr("The master password was changed.") : error);
        });
}

void CredentialProtectionDialog::unlock()
{
    result->clear();
    QPointer<CredentialProtectionDialog> self(this);
    const bool unlocked = PromptToUnlockCredentials(protection, this,
        [this](const QString &password, const CredentialVault::PreparedKey *key) {
            return protection->unlock(password, communities, users, key);
        });
    if (!self) return;
    if (unlocked) self->result->setText(tr("Credentials unlocked."));
    self->refresh();
}
