#ifndef CREDENTIALSECRETSTORE_H
#define CREDENTIALSECRETSTORE_H

#include <QByteArray>
#include <QHash>
#include <QString>

// Where credential secrets live while password protection is on. The repositories only know
// this interface, so they compile without the cryptography; CredentialVault implements it.
class CredentialSecretStore
{
public:
    virtual ~CredentialSecretStore() = default;
    virtual bool isUnlocked() const = 0;
    virtual const QHash<QString, QByteArray> &secrets() const = 0;
    // Replaces every stored secret (and persists them); false leaves the stored set unchanged.
    virtual bool store(const QHash<QString, QByteArray> &all) = 0;
};

namespace CredentialSecretKeys
{
inline QString community(const QString &id, const QString &field) { return QStringLiteral("community/") + id + QLatin1Char('/') + field; }
inline QString usm(const QString &id, const QString &field) { return QStringLiteral("usm/") + id + QLatin1Char('/') + field; }
inline QString communityPrefix() { return QStringLiteral("community/"); }
inline QString usmPrefix() { return QStringLiteral("usm/"); }
}

// Publish new secrets before metadata needs them. Retain secrets for deleted
// records until the metadata no longer references them. An interrupted cleanup
// leaves encrypted, unreferenced entries that the next save can prune.
template<class WriteMetadata>
bool commitProtectedCredentials(CredentialSecretStore &store, const QString &prefix,
                                const QHash<QString, QByteArray> &mine, WriteMetadata writeMetadata)
{
    if (!store.isUnlocked()) return false;
    const auto previous = store.secrets();
    auto staged = previous;
    for (auto it = mine.cbegin(); it != mine.cend(); ++it) staged.insert(it.key(), it.value());
    if (!store.store(staged)) return false;
    if (!writeMetadata()) {
        store.store(previous);
        return false;
    }

    auto pruned = staged;
    pruned.removeIf([&](auto it) { return it.key().startsWith(prefix) && !mine.contains(it.key()); });
    // The metadata is already committed. Report that outcome even if pruning
    // fails, so the service does not keep advertising deleted credentials.
    if (pruned.size() != staged.size()) store.store(pruned);
    return true;
}

#endif
