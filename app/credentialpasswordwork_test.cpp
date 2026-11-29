#include "credentialkeyjob.h"
#include "credentialprotection.h"
#include "credentialprotectiondialog.h"
#include "communitycredentialservice.h"
#include "usmcredentialservice.h"
#include <QApplication>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QTemporaryDir>
#include <cstdio>

namespace {
int failures = 0;
void check(bool ok, const char *why)
{ if (!ok) { ++failures; std::fprintf(stderr, "FAIL: %s\n", why); } }
QByteArray bytes(const QString &path)
{ QFile file(path); return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray(); }
void write(const QString &path, const QByteArray &data)
{ QFile file(path); check(file.open(QIODevice::WriteOnly) && file.write(data) == data.size(), "fixture write"); }
void settle(int ms)
{ QEventLoop loop; QTimer::singleShot(ms, &loop, &QEventLoop::quit); loop.exec(); }

CredentialVault::PreparedKey derive(CredentialProtection &protection, CredentialVault::KeyOperation operation,
                                    const QString &password, bool production = false)
{
    auto prepared = protection.prepareKey(operation, password);
    check(prepared.valid, "a valid password operation produces a value request");
    if (!prepared.valid) return prepared;
    CredentialKeyJob job;
    QEventLoop loop; int beats = 0; qint64 largestGap = 0; QTimer heartbeat; QElapsedTimer interval; interval.start();
    QObject::connect(&heartbeat, &QTimer::timeout, &loop, [&] {
        largestGap = qMax(largestGap, interval.restart()); ++beats;
    }); heartbeat.start(10);
    QObject::connect(&job, &CredentialKeyJob::finished, &loop, [&](const QByteArray &key, const QString &error) {
        check(error.isEmpty() && key.size() == 64, "private helper derives the complete key without error");
        prepared.keys = key; loop.quit();
    });
    QTimer::singleShot(45000, &loop, [&] { check(false, "password helper deadline"); job.cancel(); loop.quit(); });
    job.start(password, prepared.salt, prepared.iterations); loop.exec();
    if (production) check(beats >= 3, "production-strength PBKDF2 leaves the UI event loop running");
    std::fprintf(stdout, "password-work: iterations=%d heartbeat-ticks=%d largest-gap-ms=%lld\n",
                 prepared.iterations, beats, static_cast<long long>(largestGap));
    return prepared;
}

struct Session {
    CredentialProtection protection;
    CommunityCredentialService communities;
    UsmCredentialService users;
    Session(const QString &root, int rounds)
        : protection(root + "/credentials.vault", rounds),
          communities(root + "/communities.ini", protection.activeSecretStore()),
          users({}, repository(root, protection)) {}
    static UsmCredentialRepository repository(const QString &root, CredentialProtection &protection)
    { UsmCredentialRepository repo(root + "/users.ini"); repo.setSecretStore(protection.activeSecretStore()); return repo; }
};
}

int main(int argc, char **argv)
{
    if (argc == 2 && QByteArray(argv[1]) == "--credential-key-helper") return RunCredentialKeyHelper(argc, argv);
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    QTemporaryDir directory;

    // Completion may notify a caller that closes the owning window. The
    // prompt must reacquire its guarded widgets after invoking that callback.
    {
        QTemporaryDir state; Session first(state.path(), 2000);
        check(first.protection.enable("completion-password", &first.communities, &first.users), "completion fixture protected");
        Session locked(state.path(), 2000);
        QPointer<QWidget> parent = new QWidget;
        const QByteArray original = bytes(locked.protection.vaultPath());
        QTimer driver;
        QObject::connect(&driver, &QTimer::timeout, &app, [&] {
            auto *prompt = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            auto *field = prompt ? prompt->findChild<QLineEdit *>("CredentialUnlockPassword") : nullptr;
            if (!field || !field->isEnabled()) return;
            field->setText("completion-password"); driver.stop();
            prompt->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
        }); driver.start(5);
        PromptToUnlockCredentials(&locked.protection, parent,
            [&](const QString &password, const CredentialVault::PreparedKey *key) {
                const bool unlocked = locked.protection.unlockVault(password, key);
                delete parent;
                return unlocked;
            });
        check(!parent && locked.protection.isUnlocked() && bytes(locked.protection.vaultPath()) == original,
              "completion-time parent destruction is safe and preserves committed state");
    }
    if (argc == 2 && QByteArray(argv[1]) == "--completion-lifetime-only") return failures ? 1 : 0;

    // Independent Python hashlib/cryptography reference vector in the original
    // MIBNAV-VAULT-1 format, including binary secret bytes.
    const QByteArray legacy = R"({"format":"MIBNAV-VAULT-1","kdf":"pbkdf2-hmac-sha256","cipher":"aes-256-cbc+hmac-sha256","iterations":2000,"salt":"AAECAwQFBgcICQoLDA0ODw==","iv":"EBESExQVFhcYGRobHB0eHw==","data":"DOS6iYWXfuf03fYdtehRoAaWEqIrr+Ashv/AC4cVFeQyzAUYiu9i0BpPe+mJdxi/sdge4RMoVp3YMZA2sFi6RJE5SMztj65qNfkGGtyvJNeIhu9jD9mVEhnNGJMXHx8V","mac":"9dV9fXTU5DCT3hYxxk9eoYcnEmyErTCJ7Ta4r6IRCmU="})";
    {
        const QString path = directory.filePath("legacy.vault"); write(path, legacy);
        CredentialVault vault(path);
        auto request = vault.prepareKey(CredentialVault::KeyOperation::Unlock, "legacy-password");
        CredentialKeyJob job; QEventLoop loop;
        QObject::connect(&job, &CredentialKeyJob::finished, &loop, [&](const QByteArray &keys, const QString &error) {
            check(error.isEmpty(), "legacy key derivation succeeds"); request.keys = keys; loop.quit();
        });
        job.start("legacy-password", request.salt, request.iterations); loop.exec();
        write(path, legacy + '\n');
        check(!vault.unlock("legacy-password", &request) && !vault.isUnlocked() && bytes(path) == legacy + '\n',
              "a vault changed during calculation rejects the stale result without writing");
        write(path, legacy);
        vault.lock();
        check(!vault.unlock("legacy-password", &request), "a changed in-memory revision rejects an old result");
        check(vault.unlock("legacy-password") && vault.secrets().value("community/legacy/read") == "legacy-read" &&
              vault.secrets().value("usm/legacy/auth") == QByteArray("auth\0\0bytes", 11),
              "the independent old-format vector unlocks byte-for-byte");
        auto values = vault.secrets(); values["community/legacy/read"] = "edited";
        check(vault.store(values), "a legacy vault remains editable");
        const auto stored = QJsonDocument::fromJson(bytes(path)).object();
        check(stored.value("iterations").toInt() == 2000 && stored.value("format").toString() == "MIBNAV-VAULT-1" &&
              stored.value("salt").toString() == "AAECAwQFBgcICQoLDA0ODw==" &&
              stored.value("iv").toString() != "EBESExQVFhcYGRobHB0eHw==", "saving retains compatible KDF metadata and refreshes the IV");
        const QByteArray changed = bytes(path); write(path, changed + '\n');
        check(!vault.store(values) && bytes(path) == changed + '\n', "unlocked saves never overwrite an externally changed vault");
    }

    // Full production-strength protect/restart/wrong-password/retry workflow.
    {
        QTemporaryDir state;
        Session first(state.path(), CredentialVault::DefaultIterations);
        CommunityCredentialRecord record; record.displayName = "Synthetic lab";
        record.readCommunity = CredentialSecret("private-synthetic-read");
        const QString id = first.communities.create(record);
        auto key = derive(first.protection, CredentialVault::KeyOperation::Create, "test-password", true);
        QElapsedTimer apply; apply.start();
        check(first.protection.enable("test-password", &first.communities, &first.users, &key), "prepared protection preserves the full repository workflow");
        check(apply.elapsed() < 1500, "publication and credential rewrites do not repeat PBKDF2");
        const QByteArray protectedFile = bytes(first.protection.vaultPath());
        Session restart(state.path(), CredentialVault::DefaultIterations);
        QTimer driver; int stage = 0, busyTicks = 0, ticks = 0;
        QObject::connect(&driver, &QTimer::timeout, &app, [&] {
            ++ticks;
            auto *prompt = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!prompt || prompt->objectName() != "CredentialUnlockPrompt") return;
            auto *field = prompt->findChild<QLineEdit *>("CredentialUnlockPassword");
            auto *buttons = prompt->findChild<QDialogButtonBox *>();
            if (!field->isEnabled()) { ++busyTicks; return; }
            if (stage == 0) { field->setText("wrong-password"); stage = 1; buttons->button(QDialogButtonBox::Ok)->click(); }
            else if (stage == 1 && prompt->findChild<QLabel *>("CredentialUnlockHint")->text().contains("incorrect")) {
                check(!restart.protection.isUnlocked() && bytes(first.protection.vaultPath()) == protectedFile,
                      "wrong-password retry stays locked and leaves the vault unchanged");
                field->setText("test-password"); stage = 2; buttons->button(QDialogButtonBox::Ok)->click();
            }
        }); driver.start(10);
        QTimer::singleShot(45000, &driver, [&] { check(false, "unlock workflow deadline"); if (auto *w = QApplication::activeModalWidget()) w->close(); });
        const bool unlocked = PromptToUnlockCredentials(&restart.protection, nullptr,
            [&](const QString &password, const CredentialVault::PreparedKey *prepared) {
                return restart.protection.unlock(password, &restart.communities, &restart.users, prepared);
            });
        driver.stop();
        check(unlocked && stage == 2 && busyTicks >= 3 && restart.communities.find(id) &&
              restart.communities.find(id)->readCommunity.bytes() == "private-synthetic-read",
              "busy feedback, responsive wrong-password retry and service reload form one complete workflow");
        std::fprintf(stdout, "password-work: unlock ticks=%d busy-ticks=%d\n", ticks, busyTicks);

        // Cancel and parent destruction must terminate work, leave files/state
        // alone, and prevent late completion from unlocking anything.
        for (bool destroyParent : {false, true}) {
            QByteArray cancelBytes = protectedFile;
            if (!destroyParent) {
                auto envelope = QJsonDocument::fromJson(protectedFile).object();
                envelope["iterations"] = 50000000; // accepted legacy upper bound; never wait for its calculation
                cancelBytes = QJsonDocument(envelope).toJson();
                write(first.protection.vaultPath(), cancelBytes);
            }
            Session locked(state.path(), CredentialVault::DefaultIterations);
            QPointer<QWidget> parent = new QWidget;
            QTimer cancelDriver; bool started = false; QElapsedTimer cancellation;
            QObject::connect(&cancelDriver, &QTimer::timeout, &app, [&] {
                auto *prompt = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                if (!prompt || started) return;
                auto *field = prompt->findChild<QLineEdit *>("CredentialUnlockPassword");
                if (!field) return;
                field->setText("test-password"); started = true;
                prompt->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok)->click();
                QPointer<QDialog> guard(prompt);
                QTimer::singleShot(100, &cancelDriver, [&, guard] {
                    cancellation.start();
                    if (destroyParent) delete parent;
                    else if (guard) guard->reject();
                });
            }); cancelDriver.start(10);
            const bool result = PromptToUnlockCredentials(&locked.protection, parent);
            cancelDriver.stop();
            check(started && !result && cancellation.isValid() && cancellation.elapsed() < 1500,
                  "Cancel/parent destruction returns promptly during production PBKDF2");
            std::fprintf(stdout, "password-work: cancel parent-destroyed=%d elapsed-ms=%lld\n", destroyParent,
                         static_cast<long long>(cancellation.isValid() ? cancellation.elapsed() : -1));
            settle(150);
            check(!locked.protection.isUnlocked() && bytes(locked.protection.vaultPath()) == cancelBytes,
                  "cancelled calculations never publish or rewrite later");
            if (parent) delete parent;
            write(first.protection.vaultPath(), protectedFile);
        }

        auto changedKey = derive(restart.protection, CredentialVault::KeyOperation::ChangePassword, "replacement-password");
        check(restart.protection.changePassword("test-password", "replacement-password", &changedKey), "a prepared password change commits safely");
        CredentialVault old(restart.protection.vaultPath()), replacement(restart.protection.vaultPath());
        check(!old.unlock("test-password") && replacement.unlock("replacement-password"), "password replacement preserves old-file compatibility and rejects the old password");
    }

    // Actual protection dialog: cancel or destroy its parent while Turn on is
    // deriving, before any credential file is changed.
    for (bool destroyParent : {false, true}) {
        QTemporaryDir state; Session session(state.path(), CredentialVault::DefaultIterations);
        CommunityCredentialRecord record; record.displayName = "Cancel fixture";
        record.readCommunity = CredentialSecret("unchanged-secret"); session.communities.create(record);
        const QByteArray original = bytes(state.filePath("communities.ini"));
        QPointer<CredentialProtectionDialog> dialog = new CredentialProtectionDialog(
            &session.protection, &session.communities, &session.users, {});
        dialog->show(); QTimer driver; int prompts = 0; bool cancelled = false;
        QObject::connect(&driver, &QTimer::timeout, &app, [&] {
            if (auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                ++prompts; input->setTextValue("cancel-test-password"); input->accept();
            } else if (dialog && dialog->findChild<QDialog *>("CredentialKeyProgress")) {
                auto *progress = dialog->findChild<QDialog *>("CredentialKeyProgress");
                cancelled = true;
                if (destroyParent) delete dialog;
                else progress->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Cancel)->click();
                driver.stop();
            }
        }); driver.start(10);
        dialog->findChild<QPushButton *>("CredentialProtectionOn")->click();
        QElapsedTimer deadline; deadline.start();
        while (!cancelled && deadline.elapsed() < 5000) settle(10);
        settle(150); driver.stop();
        check(prompts == 2 && cancelled && !session.protection.isEnabled() &&
              bytes(state.filePath("communities.ini")) == original,
              "Turn on cancellation/parent destruction keeps plaintext credentials intact and creates no vault");
        if (dialog) {
            check(dialog->findChild<QPushButton *>("CredentialProtectionOn")->isEnabled(), "Cancel restores available controls");
            delete dialog;
        }
    }
    {
        QTemporaryDir state; Session session(state.path(), 2000);
        CredentialProtectionDialog dialog(&session.protection, &session.communities, &session.users, {});
        dialog.show(); QTimer answer; int prompts = 0; bool changing = false;
        QObject::connect(&answer, &QTimer::timeout, &app, [&] {
            if (auto *input = qobject_cast<QInputDialog *>(QApplication::activeModalWidget())) {
                input->setTextValue(changing && prompts > 0 ? "ui-replacement" : "ui-password");
                ++prompts; input->accept();
            }
        }); answer.start(5);
        dialog.findChild<QPushButton *>("CredentialProtectionOn")->click();
        QElapsedTimer deadline; deadline.start();
        while (!session.protection.isEnabled() && deadline.elapsed() < 5000) settle(10);
        check(prompts == 2 && session.protection.isEnabled() &&
              dialog.findChild<QLabel *>("CredentialProtectionResult")->text().contains("on"),
              "the actual Turn on dialog finishes and publishes clear feedback");
        changing = true; prompts = 0;
        dialog.findChild<QPushButton *>("CredentialProtectionChange")->click();
        deadline.restart();
        while (!dialog.findChild<QLabel *>("CredentialProtectionResult")->text().contains("changed") && deadline.elapsed() < 5000) settle(10);
        answer.stop();
        CredentialVault reopen(session.protection.vaultPath());
        check(prompts == 3 && reopen.unlock("ui-replacement"), "actual Change password prompts publish a compatible replacement");
        dialog.close();
    }

    // Reject malformed requests through the helper protocol without diagnostics
    // containing input or generated key material.
    {
        CredentialKeyJob longPassword; QEventLoop wait; QByteArray derived;
        QObject::connect(&longPassword, &CredentialKeyJob::finished, &wait,
            [&](const QByteArray &keys, const QString &error) { check(error.isEmpty(), "long UTF-8 password pipe succeeds"); derived = keys; wait.quit(); });
        QTimer::singleShot(10000, &wait, [&] { longPassword.cancel(); wait.quit(); });
        longPassword.start(QString(20000, QChar(0x00e9)), "1234567890123456", 2000); wait.exec();
        check(derived.toBase64() == "oDNLbuOqQSDbx3wSX0pFR0p7J4yOazr761n0XwIjXZfzjVPrmcZGhNe+ERdTbruRw2IadB3B2UVfni9KVGjQbw==",
              "long passwords retain legacy UTF-8 compatibility across partial pipe reads");
        QProcess process;
        process.start(QCoreApplication::applicationFilePath(), {"--credential-key-helper"});
        check(process.waitForStarted(5000), "helper starts for malformed-input check");
        process.write("{\"password\":\"private-input-marker\"}"); process.closeWriteChannel();
        check(process.waitForFinished(5000) && process.exitCode() != 0 && process.readAllStandardOutput().isEmpty() &&
              process.readAllStandardError().isEmpty(), "malformed helper input fails closed and emits no secrets");
    }
    return failures ? 1 : 0;
}
