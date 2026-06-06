#ifndef FRAMEIMAGEPROVIDER_H
#define FRAMEIMAGEPROVIDER_H

#include <QQuickImageProvider>
#include <QImage>
#include <QMutex>
#include <QMutexLocker>

// QML ImageProvider：将 CameraCapture 的帧暴露给 QML Image 元素
// 用法: Image { source: "image://frame/0" }
class FrameImageProvider : public QQuickImageProvider
{
public:
    FrameImageProvider()
        : QQuickImageProvider(QQuickImageProvider::Image)
    {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QMutexLocker lock(&m_mutex);
        Q_UNUSED(id)

        QImage img = m_currentFrame;
        if (img.isNull()) {
            // 返回占位图
            img = QImage(640, 480, QImage::Format_RGB32);
            img.fill(Qt::black);
        }

        if (size) *size = img.size();
        if (requestedSize.isValid()) {
            return img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        return img;
    }

    void updateFrame(const QImage &frame)
    {
        QMutexLocker lock(&m_mutex);
        m_currentFrame = frame;
    }

private:
    QImage m_currentFrame;
    QMutex m_mutex;
};

#endif // FRAMEIMAGEPROVIDER_H
