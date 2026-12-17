#include "voice.h"
#include <QCoreApplication>
#include <QFileInfo>

namespace {
constexpr int maxBytes = 16000 * 2 * 30;
QString library() {
    const auto root = QCoreApplication::applicationDirPath();
    const QString path = "/lib/freefall-omarchy/";
    return QFileInfo::exists(root + path + "voice.py") ? root + path : root + "/.." + path;
}
}

Voice::Voice(QObject *parent) : QObject(parent) {
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, [this] {
        // Never upload a recording just because the user left it running.
        cancel();
    });
    connect(&mic, &QProcess::readyReadStandardOutput, this, [this] {
        audio += mic.readAllStandardOutput();
        if (audio.size() > maxBytes) cancel();
    });
    connect(&mic, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) reset(tr("Install parec to use the microphone."));
    });
    connect(&mic, &QProcess::finished, this, [this] {
        audio += mic.readAllStandardOutput();
        if (state == Finishing) decode();
        else reset(state == Discarding ? QString() : tr("Microphone unavailable."));
    });
    connect(&decoder, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) reset(tr("Freefall speech runtime missing."));
    });
    connect(&decoder, &QProcess::finished, this, [this](int code, QProcess::ExitStatus result) {
        const auto text = QString::fromUtf8(decoder.readAllStandardOutput()).simplified();
        if (state == Discarding) reset({});
        else if (code == 4) reset(tr("Install Freefall’s Parakeet model first."));
        else if (code || result != QProcess::NormalExit) reset(tr("Transcription failed. Check the speech provider."));
        else if (text.isEmpty() || text.size() > 2000) reset(tr("Try a shorter, clearer recording."));
        else {
            reset({});
            emit transcribed(text);
        }
    });
}

Voice::~Voice() {
    for (auto *child : {&mic, &decoder}) {
        child->disconnect(this);
        if (child->state() != QProcess::NotRunning) {
            child->kill();
            child->waitForFinished(1000);
        }
    }
}

void Voice::reset(const QString &message) {
    timer.stop();
    audio.clear();
    state = Idle;
    status = message;
    emit changed();
}

void Voice::record(bool local) {
    if (busy()) return;
    if (!local && qEnvironmentVariableIsEmpty("OPENAI_API_KEY")) {
        reset(tr("Set OPENAI_API_KEY or choose Parakeet on this computer."));
        return;
    }
    onDevice = local;
    state = Recording;
    status = tr("Recording up to 30 seconds. Esc discards audio.");
    timer.start(30000);
    mic.start("parec", {"--raw", "--format=s16le", "--rate=16000", "--channels=1", "--latency-msec=50"});
    emit changed();
}

void Voice::finish() {
    if (!recording()) return;
    state = Finishing;
    timer.start(2000);
    mic.terminate();
    emit changed();
}

void Voice::cancel() {
    if (!busy()) return reset({});
    state = Discarding;
    if (mic.state() != QProcess::NotRunning) mic.kill();
    else if (decoder.state() != QProcess::NotRunning) decoder.kill();
    else reset({});
}

void Voice::decode() {
    if (audio.size() < 8000 || audio.size() > maxBytes)
        return reset(tr("Try a shorter, clearer recording."));
    state = Decoding;
    status = tr("Transcribing…");
    timer.start(45000);
    const auto dir = library();
    auto python = qEnvironmentVariable("FREEFALL_PYTHON");
    if (python.isEmpty()) {
        python = dir + "venv/bin/python";
        if (!QFileInfo::exists(python)) python = "python3";
    }
    decoder.start(python, {"-I", "-B", dir + "voice.py", onDevice ? "local" : "openai"});
    decoder.write(audio);
    decoder.closeWriteChannel();
    audio.clear();
    emit changed();
}
