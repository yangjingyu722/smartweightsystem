#ifndef VISIONFRAMEPROVIDER_H
#define VISIONFRAMEPROVIDER_H

#include <QObject>
#include <QQuickImageProvider>
#include <QImage>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>

// QML ImageProvider：从 VisionComm 获取带标注的帧并暴露给 QML
// 同时继承 QObject 以支持信号槽连接
class VisionFrameProvider : public QObject, public QQuickImageProvider
{
    Q_OBJECT

public:
    VisionFrameProvider(QObject *parent = nullptr)
        : QObject(parent)
        , QQuickImageProvider(QQuickImageProvider::Image)
    {
        qDebug() << "[VisionFrameProvider] 初始化完成";
    }

    ~VisionFrameProvider() {
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QMutexLocker lock(&m_mutex);
        Q_UNUSED(id)

        QImage img = m_currentFrame;
        if (img.isNull()) {
            // 返回黑色占位图
            img = QImage(640, 480, QImage::Format_RGB32);
            img.fill(Qt::black);
        }

        if (size) *size = img.size();
        if (requestedSize.isValid()) {
            return img.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        return img;
    }

signals:
    // 帧更新信号（通知 QML 刷新）
    void frameUpdated();

public slots:
    // 更新帧（由 VisionComm 调用）
    void updateFrame(const QImage &frame) {
        QMutexLocker lock(&m_mutex);
        m_currentFrame = frame;
        qDebug() << "[VisionFrameProvider] 收到标注帧:" << frame.width() << "x" << frame.height();
        emit frameUpdated();
    }

private:
    QImage m_currentFrame;
    QMutex m_mutex;
};

#endif // VISIONFRAMEPROVIDER_H
