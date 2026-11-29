#include "credentialkeyjob.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QCryptographicHash>
#include <cstdio>

namespace {
// Accommodate the full UTF-8 range of the existing 32,767-character password
// control, including base64/JSON framing, without unbounded pipe allocation.
constexpr int MaximumRequestBytes = 262144;
bool validParameters(const QByteArray &password, const QByteArray &salt, int rounds)
{
    return !password.isEmpty() && password.size() <= 131072 && salt.size() == 16 &&
           rounds >= 1000 && rounds <= 50000000;
}
}

int RunCredentialKeyHelper(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QFile input, output;
    if (!input.open(stdin, QIODevice::ReadOnly) || !output.open(stdout, QIODevice::WriteOnly)) return 2;
    QByteArray bytes;
    while (bytes.size() <= MaximumRequestBytes) {
        const QByteArray part = input.read(qMin(4096, MaximumRequestBytes + 1 - int(bytes.size())));
        if (part.isEmpty()) break;
        bytes += part;
    }
    if (bytes.size() > MaximumRequestBytes) return 2;
    QJsonParseError parse;
    const auto document = QJsonDocument::fromJson(bytes, &parse);
    bytes.fill('\0');
    if (parse.error != QJsonParseError::NoError || !document.isObject()) return 2;
    const auto object = document.object();
    QByteArray password = QByteArray::fromBase64(object.value("password").toString().toLatin1());
    const QByteArray salt = QByteArray::fromBase64(object.value("salt").toString().toLatin1());
    const int rounds = object.value("iterations").toInt();
    if (!validParameters(password, salt, rounds)) return 2;
    QByteArray keys = QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256, password, salt, rounds, 64);
    password.fill('\0');
    if (keys.size() != 64) return 2;
    const QByteArray encoded = keys.toBase64() + '\n';
    keys.fill('\0');
    return output.write(encoded) == encoded.size() && output.flush() ? 0 : 2;
}

CredentialKeyJob::CredentialKeyJob(QObject *parent) : QObject(parent)
{
    deadline.setSingleShot(true);
    connect(&deadline, &QTimer::timeout, this, [this] { fail(tr("Password checking took too long. Try again.")); });
    connect(&process, &QProcess::started, this, [this] {
        if (!active) return;
        process.write(request); process.closeWriteChannel();
        request.fill('\0'); request.clear();
    });
    connect(&process, &QProcess::readyReadStandardOutput, this, [this] {
        response += process.readAllStandardOutput();
        if (response.size() > 1024) fail(tr("Password checking could not be completed."));
    });
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        fail(tr("Password checking could not be completed. Try again."));
    });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        if (!active) return;
        response += process.readAllStandardOutput();
        const QByteArray encoded = response.trimmed();
        QByteArray keys = QByteArray::fromBase64(encoded);
        if (code != 0 || status != QProcess::NormalExit || keys.size() != 64 || keys.toBase64() != encoded) {
            fail(tr("Password checking could not be completed. Try again.")); return;
        }
        active = false; deadline.stop(); response.fill('\0'); response.clear();
        emit finished(keys, QString());
        keys.fill('\0');
    });
}

CredentialKeyJob::~CredentialKeyJob()
{
    cancel();
    if (process.state() != QProcess::NotRunning) process.waitForFinished(1000);
}

void CredentialKeyJob::start(const QString &password, const QByteArray &salt, int iterations)
{
    if (active) return;
    active = true;
    if (!validParameters(password.toUtf8(), salt, iterations)) {
        // Deliver asynchronously, just like process completion.
        QTimer::singleShot(0, this, [this] { fail(tr("The password or vault parameters are unsupported.")); });
        return;
    }
    request = QJsonDocument(QJsonObject{{"password", QString::fromLatin1(password.toUtf8().toBase64())},
        {"salt", QString::fromLatin1(salt.toBase64())}, {"iterations", iterations}}).toJson(QJsonDocument::Compact);
    response.clear();
    deadline.start(600000);
    process.setProgram(QCoreApplication::applicationFilePath());
    process.setArguments({QStringLiteral("--credential-key-helper")});
    process.start();
}

void CredentialKeyJob::cancel()
{
    active = false; deadline.stop();
    request.fill('\0'); request.clear(); response.fill('\0'); response.clear();
    if (process.state() != QProcess::NotRunning) process.kill();
}

void CredentialKeyJob::fail(const QString &error)
{
    if (!active) return;
    cancel();
    emit finished(QByteArray(), error);
}
