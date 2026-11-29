#ifndef CREDENTIALVAULT_H
#define CREDENTIALVAULT_H

#include <QByteArray>
#include <QHash>
#include <QString>
#include "credentialsecretstore.h"

// Password-protected storage for saved credential secrets (communities and SNMPv3 passwords).
//
// The vault file holds a salt, an IV, the ciphertext and a MAC. The key comes from the master
// password with PBKDF2-HMAC-SHA256; the payload is encrypted with AES-256-CBC and
// authenticated with HMAC-SHA256 (encrypt-then-MAC), so a wrong password and a damaged file
// are both detected before anything is decrypted. Nothing here touches widgets, SNMP state or
// the credential records themselves: callers hand it a flat map of "<credentialId>/<field>"
// to secret bytes and get the same map back after unlocking.
//
// The master password is never stored. If it is lost the secrets cannot be recovered; the
// callers keep the non-secret credential details (IDs, names, users, protocols) in their own
// files so the user can re-enter the secrets.
class CredentialVault : public CredentialSecretStore
{
public:
    static constexpr int DefaultIterations = 600000;
    explicit CredentialVault(const QString &fileName, int iterations = DefaultIterations);
    ~CredentialVault() override { lock(); }

    enum class KeyOperation { Create, Unlock, ChangePassword };
    // A value-only request. Computing its key must not read/write the vault or
    // access services. Publication checks both the file and in-memory revision.
    struct PreparedKey {
        KeyOperation operation = KeyOperation::Unlock;
        QString path;
        QByteArray salt, fileHash, passwordHash, keys;
        int iterations = 0;
        quint64 revision = 0;
        bool fileExisted = false;
        bool valid = false;
    };
    PreparedKey prepareKey(KeyOperation operation, const QString &password);

    bool exists() const;                       // a vault file is present (protection is on)
    bool isUnlocked() const override { return unlocked; }
    QString error() const { return lastError; }
    QString path() const { return fileName; }

    // Turns protection on: encrypts `secrets` under `password`. Fails (changing nothing) if a
    // vault already exists or the file cannot be written.
    bool create(const QString &password, const QHash<QString, QByteArray> &secrets,
                const PreparedKey *prepared = nullptr);
    // Decrypts the vault. A wrong password or a damaged/unsupported file returns false and
    // leaves the vault locked and the file untouched.
    bool unlock(const QString &password, const PreparedKey *prepared = nullptr);
    void lock();
    // Replaces every stored secret and rewrites the file; requires an unlocked vault.
    bool store(const QHash<QString, QByteArray> &secrets) override;
    // True if `password` is the master password of the unlocked vault (for actions that must
    // re-confirm it, such as turning protection off).
    bool verifyPassword(const QString &password) const;
    bool changePassword(const QString &currentPassword, const QString &newPassword,
                        const PreparedKey *prepared = nullptr);
    const QHash<QString, QByteArray> &secrets() const override { return values; }
    // Turns protection off: after the caller has written the secrets back to its own files.
    bool removeFile();

private:
    bool write(const QString &password, const QHash<QString, QByteArray> &secrets,
               const PreparedKey *prepared = nullptr);
    bool validateKey(const PreparedKey &prepared, KeyOperation operation, const QString &password);
    QString fileName;
    int iterations;
    bool unlocked = false;
    QString lastError;
    QHash<QString, QByteArray> values;
    QString sessionPassword;   // kept only while unlocked for password re-confirmation
    QByteArray sessionKeys, sessionSalt, sessionFileHash;
    quint64 revision = 0;
};

#endif
