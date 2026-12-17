#pragma once
#include <QProcess>
#include <QTimer>

class Voice : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
public:
    explicit Voice(QObject *parent = nullptr);
    ~Voice() override;
    bool busy() const { return state != Idle; }
    bool recording() const { return state == Recording; }
    QString message() const { return status; }
    Q_INVOKABLE void record(bool local);
    Q_INVOKABLE void finish();
    Q_INVOKABLE void cancel();
signals:
    void changed();
    void transcribed(const QString &text);
private:
    enum State { Idle, Recording, Finishing, Decoding, Discarding } state = Idle;
    QProcess mic, decoder;
    QTimer timer;
    QByteArray audio;
    QString status;
    bool onDevice = false;
    void reset(const QString &message);
    void decode();
};
