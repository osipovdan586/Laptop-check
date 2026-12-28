#pragma once

#include <QWidget>

class QLabel;

namespace lc {

class CameraPreview : public QWidget {
    Q_OBJECT

public:
    explicit CameraPreview(QWidget *parent = nullptr);
    ~CameraPreview() override;

    bool started() const { return m_started; }

private:
    void startCamera();
    void stopCamera();

    bool m_started = false;
    QLabel *m_status = nullptr;
    QWidget *m_videoHost = nullptr;
    QObject *m_camera = nullptr;
    QObject *m_session = nullptr;
};

} // namespace lc
