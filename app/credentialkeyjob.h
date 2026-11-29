#ifndef CREDENTIALKEYJOB_H
#define CREDENTIALKEYJOB_H

#include <QObject>
#include <QProcess>
#include <QTimer>

// Only PBKDF2 runs in the child. Passwords travel through private pipes, never
// arguments, environment, files or diagnostics. The child has no vault path.
class CredentialKeyJob : public QObject
{
    Q_OBJECT
public:
    explicit CredentialKeyJob(QObject *parent = nullptr);
    ~CredentialKeyJob() override;
    void start(const QString &password, const QByteArray &salt, int iterations);
    void cancel();
    bool isRunning() const { return active; }
signals:
    void finished(const QByteArray &keys, const QString &error);
private:
    void fail(const QString &error);
    QProcess process;
    QTimer deadline;
    QByteArray request, response;
    bool active = false;
};

// Handle this mode before QApplication, settings and diagnostic initialization.
int RunCredentialKeyHelper(int argc, char **argv);

#endif
