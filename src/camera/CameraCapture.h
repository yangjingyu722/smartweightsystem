#ifndef CAMERACAPTURE_H
#define CAMERACAPTURE_H

#include <QObject>
#include <QImage>
#include <QTimer>
#include <QString>

class FrameImageProvider;

// V4L2 头文件
#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>

// 直接使用 V4L2 API 从 USB 摄像头捕获帧
// 不依赖 QtMultimedia，适用于嵌入式 Linux (SpacemiT K1 X MUSE Pi Pro)
class CameraCapture : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ isActive NOTIFY activeChanged)
    Q_PROPERTY(QString devicePath READ devicePath WRITE setDevicePath NOTIFY devicePathChanged)
    Q_PROPERTY(int fps READ fps WRITE setFps NOTIFY fpsChanged)
    Q_PROPERTY(int frameWidth READ frameWidth NOTIFY resolutionChanged)
    Q_PROPERTY(int frameHeight READ frameHeight NOTIFY resolutionChanged)

public:
    explicit CameraCapture(QObject *parent = nullptr);
    ~CameraCapture();

    bool isActive() const { return m_active; }
    QString devicePath() const { return m_devicePath; }
    int fps() const { return m_fps; }
    int frameWidth() const { return m_frameWidth; }
    int frameHeight() const { return m_frameHeight; }

    // QML 可调用
    Q_INVOKABLE bool startCapture();
    Q_INVOKABLE void stopCapture();
    Q_INVOKABLE void setDevicePath(const QString &path);
    Q_INVOKABLE void setFps(int fps);
    Q_INVOKABLE QImage currentFrame() const { return m_currentFrame; }

    // 设置图像提供者（在 main.cpp 中注册后调用）
    void setImageProvider(FrameImageProvider *provider) { m_imageProvider = provider; }

signals:
    void frameReady();
    void activeChanged();
    void devicePathChanged();
    void fpsChanged();
    void resolutionChanged();
    void errorOccurred(const QString &error);

private slots:
    void captureFrame();

private:
    bool initDevice();
    void uninitDevice();
    bool startStreaming();
    void stopStreaming();
    bool readFrame();

    // MJPEG → QImage
    QImage mjpegToImage(const char *data, int size);
    // YUYV → QImage
    QImage yuyvToImage(const char *data, int width, int height);

    // V4L2 缓冲区
    struct Buffer {
        void *start;
        size_t length;
    };

    QString m_devicePath;
    int m_fd = -1;
    int m_fps = 15;  // 优化：降低默认帧率从30fps到15fps，减少CPU占用
    int m_frameWidth = 640;
    int m_frameHeight = 480;
    bool m_active = false;
    bool m_streaming = false;

    Buffer m_buffers[4];
    int m_bufferCount = 0;
    __u32 m_pixelFormat = V4L2_PIX_FMT_MJPEG;

    QImage m_currentFrame;
    QTimer *m_captureTimer = nullptr;
    FrameImageProvider *m_imageProvider = nullptr;
};

#endif // CAMERACAPTURE_H
