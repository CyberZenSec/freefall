#pragma once
#include <QProcess>
#include <QObject>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(QString action READ action NOTIFY changed)
    Q_PROPERTY(bool available READ available CONSTANT)
public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;
    bool running() const { return process.state() != QProcess::NotRunning; }
    bool available() const { return !client.isEmpty(); }
    QString output() const { return QString::fromUtf8(log); }
    static QStringList arguments(const QString &request, bool window, const QString &target);
    Q_INVOKABLE void offline(const QString &request);
    Q_INVOKABLE void preview(const QString &request, bool window, const QString &target);
    Q_INVOKABLE void stop();
    QString action() const { return launchName; }
    Q_INVOKABLE void invalidate();
    Q_INVOKABLE void launch(const QString &request);
signals:
    void changed();
private:
    void drain();
    QProcess process;
    QString client, reviewed, launchName;
    QByteArray log;
    bool local = false;
    bool cancelled = false;
};
