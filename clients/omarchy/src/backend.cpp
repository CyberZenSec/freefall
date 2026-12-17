#include "backend.h"
#include <QStandardPaths>
#include <QCoreApplication>
#include <QFileInfo>

Backend::Backend(QObject *parent) : QObject(parent), client(QStandardPaths::findExecutable("freefall-linux")) {
    process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&process, &QProcess::readyRead, this, &Backend::drain);
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            log = process.errorString().toUtf8();
            emit changed();
        }
    });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        drain();
        if (cancelled) log += tr("Preview stopped.").toUtf8();
        else if (local && status == QProcess::NormalExit && code == 2)
            log = tr("Try a single command such as “next tab” or “zoom in”.").toUtf8();
        else if (status != QProcess::NormalExit || code != 0)
            log += tr("Preview failed. Check the client and local server.").toUtf8();
        else if (log.trimmed().isEmpty()) log = tr("Preview finished.").toUtf8();
        else if (local && !reviewed.isEmpty()) {
            // Only the offline parser can propose a launch. No arguments
            // or program names are taken from user or server output.
            const auto line = log.trimmed().toLower();
            for (const QString &app : {QString("terminal"), QString("browser"), QString("files"), QString("editor")})
                if (line == "open \"" + app.toUtf8() + "\"") launchName = app;
            if (line == "open \"file manager\"") launchName = "files";
        }
        emit changed();
    });
}

Backend::~Backend() {
    process.disconnect(this);
    if (running()) {
        process.kill();
        process.waitForFinished(1000);
    }
}

void Backend::drain() {
    log += process.readAll();
    log = log.right(65536);
    emit changed();
}

QStringList Backend::arguments(const QString &request, bool window, const QString &target) {
    if (request.trimmed().isEmpty() || (window && target.trimmed().isEmpty())) return {};
    QStringList args{"--mode", "dry-run"};
    if (window) args << "--private" << target.trimmed();
    else args << "--fake";
    return args << "--text" << request.trimmed();
}

void Backend::preview(const QString &request, bool window, const QString &target) {
    const auto args = arguments(request, window, target);
    if (!available() || running() || args.isEmpty()) return;
    invalidate();
    log.clear();
    cancelled = false;
    local = false;
    process.start(client, args, QIODevice::ReadOnly);
    emit changed();
}

void Backend::stop() {
    if (running()) {
        cancelled = true;
        process.kill();
    }
}

void Backend::offline(const QString &request) {
    if (running() || request.trimmed().isEmpty()) return;
    const auto root = QCoreApplication::applicationDirPath();
    const QString path = "/lib/freefall-omarchy/preview.py";
    const auto script = QFileInfo::exists(root + path) ? root + path : root + "/.." + path;
    invalidate();
    log.clear();
    cancelled = false;
    local = true;
    reviewed = request;
    process.start("python3", {"-E", "-s", "-B", script});
    process.write(request.toUtf8());
    process.closeWriteChannel();
    emit changed();
}

void Backend::invalidate() {
    reviewed.clear();
    launchName.clear();
    log.clear();
    emit changed();
}

void Backend::launch(const QString &request) {
    if (running() || launchName.isEmpty() || reviewed != request) return;
    const auto program = QStandardPaths::findExecutable("omarchy-launch-" + launchName);
    invalidate();
    const bool launched = !program.isEmpty() && QProcess::startDetached(program, {});
    log = launched ? tr("Launch requested.").toUtf8() : tr("Omarchy launcher unavailable.").toUtf8();
    emit changed();
}
