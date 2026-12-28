#include "UI/widgets/AudioProbe.h"

#include "i18n/I18n.h"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QAudioSource>
#include <QBuffer>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaDevices>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QtMath>

namespace lc {
namespace {

QAudioFormat pcmStereo()
{
    QAudioFormat format;
    format.setSampleRate(44100);
    format.setChannelCount(2);
    format.setSampleFormat(QAudioFormat::Int16);
    return format;
}

QByteArray makeTone(int hz, int milliseconds, int leftGain, int rightGain)
{
    const int rate = 44100;
    const int samples = rate * milliseconds / 1000;
    QByteArray data;
    data.resize(samples * 4);
    auto *pcm = reinterpret_cast<qint16 *>(data.data());
    for (int i = 0; i < samples; ++i) {
        const double sample = std::sin(2.0 * 3.14159265358979323846 * hz * i / rate) * 0.28 * 32767.0;
        pcm[i * 2] = static_cast<qint16>(sample * leftGain);
        pcm[i * 2 + 1] = static_cast<qint16>(sample * rightGain);
    }
    return data;
}

} // namespace

AudioProbe::AudioProbe(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_status = new QLabel(I18n::t("A test tone is generated in software. Judge by ear."));
    m_status->setObjectName(QStringLiteral("Muted"));
    m_status->setWordWrap(true);

    auto *row = new QHBoxLayout;
    auto *both = new QPushButton(I18n::t("Both channels"));
    auto *left = new QPushButton(I18n::t("Left"));
    auto *right = new QPushButton(I18n::t("Right"));
    m_record = new QPushButton(I18n::t("Record 3 seconds"));
    auto *playRec = new QPushButton(I18n::t("Play recording"));
    both->setObjectName(QStringLiteral("Primary"));
    row->addWidget(both);
    row->addWidget(left);
    row->addWidget(right);
    row->addWidget(m_record);
    row->addWidget(playRec);

    layout->addWidget(m_status);
    layout->addLayout(row);

    connect(both, &QPushButton::clicked, this, [this]() { playTone(1, 1); });
    connect(left, &QPushButton::clicked, this, [this]() { playTone(1, 0); });
    connect(right, &QPushButton::clicked, this, [this]() { playTone(0, 1); });
    connect(m_record, &QPushButton::clicked, this, &AudioProbe::startRecording);
    connect(playRec, &QPushButton::clicked, this, &AudioProbe::playRecording);
}

AudioProbe::~AudioProbe() = default;

void AudioProbe::setStatus(const QString &text)
{
    m_status->setText(text);
}

void AudioProbe::playTone(int leftGain, int rightGain)
{
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    if (device.isNull()) {
        setStatus(I18n::t("Windows audio output is unavailable. We do not substitute a fake result."));
        return;
    }
    const QAudioFormat format = pcmStereo();
    auto *sink = new QAudioSink(device, format, this);
    auto *buffer = new QBuffer(this);
    buffer->setData(makeTone(440, 1200, leftGain, rightGain));
    buffer->open(QIODevice::ReadOnly);
    sink->start(buffer);
    m_played = true;
    const QString side = (leftGain && rightGain) ? I18n::t("both channels")
        : (leftGain ? I18n::t("left channel") : I18n::t("right channel"));
    setStatus(I18n::t("Playing test tone: %1.").arg(side));
    connect(sink, &QAudioSink::stateChanged, this, [this, sink, buffer](QAudio::State state) {
        if (state == QAudio::IdleState || state == QAudio::StoppedState) {
            sink->deleteLater();
            buffer->deleteLater();
            setStatus(I18n::t("Playback finished. Listen for crackling and balance."));
        }
    });
}

void AudioProbe::startRecording()
{
    const QAudioDevice device = QMediaDevices::defaultAudioInput();
    if (device.isNull()) {
        setStatus(I18n::t("Windows microphone is unavailable. We do not substitute a fake recording."));
        return;
    }
    m_recording.clear();
    QAudioFormat format = pcmStereo();
    format.setChannelCount(1);
    auto *source = new QAudioSource(device, format, this);
    QIODevice *io = source->start();
    if (io == nullptr) {
        setStatus(I18n::t("Could not start recording."));
        source->deleteLater();
        return;
    }
    m_record->setEnabled(false);
    setStatus(I18n::t("Recording for 3 seconds. Speak into the microphone."));
    connect(io, &QIODevice::readyRead, this, [this, io]() {
        m_recording.append(io->readAll());
    });
    QTimer::singleShot(3000, this, [this, source]() {
        source->stop();
        source->deleteLater();
        m_recorded = !m_recording.isEmpty();
        m_record->setEnabled(true);
        setStatus(m_recorded ? I18n::t("Recording ready. Press «Play recording».")
                             : I18n::t("Recording buffer is empty."));
    });
}

void AudioProbe::playRecording()
{
    if (m_recording.isEmpty()) {
        setStatus(I18n::t("Record audio first."));
        return;
    }
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    if (device.isNull()) {
        setStatus(I18n::t("No audio output to play the recording."));
        return;
    }
    QAudioFormat format = pcmStereo();
    format.setChannelCount(1);
    auto *sink = new QAudioSink(device, format, this);
    auto *buffer = new QBuffer(this);
    buffer->setData(m_recording);
    buffer->open(QIODevice::ReadOnly);
    sink->start(buffer);
    m_playback = true;
    setStatus(I18n::t("Playing your recording. Listen for noise and dropouts."));
    connect(sink, &QAudioSink::stateChanged, this, [sink, buffer](QAudio::State state) {
        if (state == QAudio::IdleState || state == QAudio::StoppedState) {
            sink->deleteLater();
            buffer->deleteLater();
        }
    });
}

} // namespace lc