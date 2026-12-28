#pragma once

#include <QByteArray>
#include <QWidget>

class QLabel;
class QPushButton;
class QIODevice;

namespace lc {

class AudioProbe : public QWidget {
    Q_OBJECT

public:
    explicit AudioProbe(QWidget *parent = nullptr);
    ~AudioProbe() override;

    bool played() const { return m_played; }
    bool recorded() const { return m_recorded; }
    bool playbackHeard() const { return m_playback; }

private:
    void playTone(int leftGain, int rightGain);
    void startRecording();
    void playRecording();
    void setStatus(const QString &text);

    bool m_played = false;
    bool m_recorded = false;
    bool m_playback = false;
    QByteArray m_recording;
    QLabel *m_status = nullptr;
    QPushButton *m_record = nullptr;
    QIODevice *m_sinkDevice = nullptr;
    QIODevice *m_sourceDevice = nullptr;
};

} // namespace lc
