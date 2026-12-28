#include "UI/widgets/CameraPreview.h"

#include "i18n/I18n.h"

#include <QCamera>
#include <QCameraDevice>
#include <QHBoxLayout>
#include <QLabel>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVideoWidget>

namespace lc {

CameraPreview::CameraPreview(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_status = new QLabel(I18n::t("Preview comes from the Windows camera. The image is not faked."));
    m_status->setObjectName(QStringLiteral("Muted"));
    m_status->setWordWrap(true);

    auto *video = new QVideoWidget;
    video->setMinimumHeight(240);
    video->setStyleSheet(QStringLiteral("background:#0C1016; border-radius:12px;"));
    m_videoHost = video;

    auto *row = new QHBoxLayout;
    auto *start = new QPushButton(I18n::t("Open preview"));
    start->setObjectName(QStringLiteral("Primary"));
    auto *stop = new QPushButton(I18n::t("Stop"));
    row->addWidget(start);
    row->addWidget(stop);
    row->addStretch();

    layout->addWidget(m_status);
    layout->addWidget(video, 1);
    layout->addLayout(row);

    connect(start, &QPushButton::clicked, this, &CameraPreview::startCamera);
    connect(stop, &QPushButton::clicked, this, &CameraPreview::stopCamera);
}

CameraPreview::~CameraPreview()
{
    stopCamera();
}

void CameraPreview::startCamera()
{
    stopCamera();
    const QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    if (cameras.isEmpty()) {
        m_status->setText(I18n::t("Windows did not expose a video device. We do not show a fake frame."));
        return;
    }

    auto *camera = new QCamera(cameras.first(), this);
    auto *session = new QMediaCaptureSession(this);
    session->setCamera(camera);
    session->setVideoOutput(qobject_cast<QVideoWidget *>(m_videoHost));
    camera->start();
    m_camera = camera;
    m_session = session;
    m_started = camera->isActive() || camera->error() == QCamera::NoError;
    if (camera->error() != QCamera::NoError) {
        m_status->setText(I18n::t("Camera did not start: %1. Check the shutter and Windows permissions.")
                              .arg(camera->errorString()));
        m_started = false;
        return;
    }
    m_status->setText(I18n::t("Preview: %1. Cover the lens with your palm — the picture should darken.")
                          .arg(cameras.first().description()));
}

void CameraPreview::stopCamera()
{
    if (auto *camera = qobject_cast<QCamera *>(m_camera)) {
        camera->stop();
        camera->deleteLater();
    }
    if (auto *session = qobject_cast<QMediaCaptureSession *>(m_session)) {
        session->deleteLater();
    }
    m_camera = nullptr;
    m_session = nullptr;
}

} // namespace lc