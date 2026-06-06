#include "CameraCapture.h"
#include "FrameImageProvider.h"
#include <QDebug>
#include <QBuffer>

CameraCapture::CameraCapture(QObject *parent)
    : QObject(parent)
    , m_captureTimer(new QTimer(this))
{
    connect(m_captureTimer, &QTimer::timeout, this, &CameraCapture::captureFrame);
    memset(m_buffers, 0, sizeof(m_buffers));
}

CameraCapture::~CameraCapture()
{
    stopCapture();
}

void CameraCapture::setDevicePath(const QString &path)
{
    if (m_devicePath != path) {
        m_devicePath = path;
        emit devicePathChanged();
    }
}

void CameraCapture::setFps(int fps)
{
    if (fps != m_fps && fps > 0 && fps <= 60) {
        m_fps = fps;
        if (m_active) {
            m_captureTimer->setInterval(1000 / m_fps);
        }
        emit fpsChanged();
    }
}

bool CameraCapture::initDevice()
{
    qDebug() << "[CameraCapture] 打开设备:" << m_devicePath;
    // 打开设备
    m_fd = open(m_devicePath.toStdString().c_str(), O_RDWR | O_NONBLOCK);
    if (m_fd < 0) {
        qDebug() << "[CameraCapture] 打开设备失败:" << strerror(errno);
        emit errorOccurred(QString("无法打开设备 %1: %2").arg(m_devicePath, strerror(errno)));
        return false;
    }
    qDebug() << "[CameraCapture] 设备已打开, fd=" << m_fd;

    // 查询设备能力
    struct v4l2_capability cap;
    if (ioctl(m_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        qDebug() << "[CameraCapture] VIDIOC_QUERYCAP 失败:" << strerror(errno);
        emit errorOccurred("VIDIOC_QUERYCAP 失败");
        close(m_fd); m_fd = -1;
        return false;
    }
    qDebug() << "[CameraCapture] 驱动:" << (const char *)cap.driver
             << "卡片:" << (const char *)cap.card;

    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        qDebug() << "[CameraCapture] 设备不支持视频捕获, capabilities=" << cap.capabilities;
        emit errorOccurred("设备不支持视频捕获");
        close(m_fd); m_fd = -1;
        return false;
    }

    // 设置像素格式：优先 MJPEG
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = m_frameWidth;
    fmt.fmt.pix.height = m_frameHeight;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;

    qDebug() << "[CameraCapture] 请求格式: MJPEG " << m_frameWidth << "x" << m_frameHeight;
    if (ioctl(m_fd, VIDIOC_S_FMT, &fmt) < 0) {
        qDebug() << "[CameraCapture] MJPEG 失败, 尝试 YUYV:" << strerror(errno);
        // MJPEG 不支持，尝试 YUYV
        fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
        if (ioctl(m_fd, VIDIOC_S_FMT, &fmt) < 0) {
            qDebug() << "[CameraCapture] YUYV 也失败:" << strerror(errno);
            emit errorOccurred("无法设置视频格式");
            close(m_fd); m_fd = -1;
            return false;
        }
        m_pixelFormat = V4L2_PIX_FMT_YUYV;
        qDebug() << "[CameraCapture] 使用 YUYV 格式";
    } else {
        m_pixelFormat = V4L2_PIX_FMT_MJPEG;
        qDebug() << "[CameraCapture] 使用 MJPEG 格式";
    }

    // 记录实际分辨率
    m_frameWidth = fmt.fmt.pix.width;
    m_frameHeight = fmt.fmt.pix.height;
    qDebug() << "[CameraCapture] 实际分辨率:" << m_frameWidth << "x" << m_frameHeight
             << "格式:" << fmt.fmt.pix.pixelformat;
    emit resolutionChanged();

    // 请求缓冲区
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;

    if (ioctl(m_fd, VIDIOC_REQBUFS, &req) < 0) {
        qDebug() << "[CameraCapture] VIDIOC_REQBUFS 失败:" << strerror(errno);
        emit errorOccurred("VIDIOC_REQBUFS 失败");
        close(m_fd); m_fd = -1;
        return false;
    }

    qDebug() << "[CameraCapture] 分配了" << req.count << "个缓冲区";

    if (req.count < 2) {
        emit errorOccurred("缓冲区不足");
        close(m_fd); m_fd = -1;
        return false;
    }

    m_bufferCount = req.count;

    // 映射缓冲区
    for (int i = 0; i < m_bufferCount; ++i) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (ioctl(m_fd, VIDIOC_QUERYBUF, &buf) < 0) {
            qDebug() << "[CameraCapture] VIDIOC_QUERYBUF 失败:" << strerror(errno);
            emit errorOccurred("VIDIOC_QUERYBUF 失败");
            uninitDevice();
            return false;
        }

        m_buffers[i].length = buf.length;
        m_buffers[i].start = mmap(NULL, buf.length,
            PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, buf.m.offset);

        if (m_buffers[i].start == MAP_FAILED) {
            qDebug() << "[CameraCapture] mmap 失败:" << strerror(errno);
            emit errorOccurred("mmap 失败");
            uninitDevice();
            return false;
        }
        qDebug() << "[CameraCapture] 缓冲区" << i << "已映射, size=" << buf.length;
    }

    qDebug() << "[CameraCapture] 设备初始化完成";
    return true;
}

void CameraCapture::uninitDevice()
{
    for (int i = 0; i < m_bufferCount; ++i) {
        if (m_buffers[i].start && m_buffers[i].start != MAP_FAILED) {
            munmap(m_buffers[i].start, m_buffers[i].length);
            m_buffers[i].start = nullptr;
        }
    }
    m_bufferCount = 0;

    if (m_fd >= 0) {
        close(m_fd);
        m_fd = -1;
    }
}

bool CameraCapture::startStreaming()
{
    // 将所有缓冲区入队
    for (int i = 0; i < m_bufferCount; ++i) {
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;

        if (ioctl(m_fd, VIDIOC_QBUF, &buf) < 0) {
            emit errorOccurred("VIDIOC_QBUF 失败");
            return false;
        }
    }

    // 开始视频流
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(m_fd, VIDIOC_STREAMON, &type) < 0) {
        emit errorOccurred("VIDIOC_STREAMON 失败");
        return false;
    }

    m_streaming = true;
    return true;
}

void CameraCapture::stopStreaming()
{
    if (!m_streaming) return;

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ioctl(m_fd, VIDIOC_STREAMOFF, &type);
    m_streaming = false;
}

bool CameraCapture::readFrame()
{
    if (m_fd < 0 || !m_streaming) return false;

    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;

    // 非阻塞出队
    if (ioctl(m_fd, VIDIOC_DQBUF, &buf) < 0) {
        if (errno == EAGAIN) return false; // 没有帧可用
        emit errorOccurred("VIDIOC_DQBUF 失败");
        return false;
    }

    // 转换帧数据
    QImage frame;
    if (m_pixelFormat == V4L2_PIX_FMT_MJPEG) {
        frame = mjpegToImage(static_cast<char *>(m_buffers[buf.index].start), buf.bytesused);
    } else if (m_pixelFormat == V4L2_PIX_FMT_YUYV) {
        frame = yuyvToImage(static_cast<char *>(m_buffers[buf.index].start),
                            m_frameWidth, m_frameHeight);
    }

    // 重新入队缓冲区
    ioctl(m_fd, VIDIOC_QBUF, &buf);

    if (!frame.isNull()) {
        m_currentFrame = frame;
        return true;
    }

    return false;
}

void CameraCapture::captureFrame()
{
    if (readFrame()) {
        // 更新图像提供者（供 QML Image 绑定）
        if (m_imageProvider) {
            m_imageProvider->updateFrame(m_currentFrame);
        }
        emit frameReady();
    }
}

bool CameraCapture::startCapture()
{
    if (m_active) return true;

    qDebug() << "[CameraCapture] 开始启动摄像头...";

    // 自动检测摄像头设备
    if (m_devicePath.isEmpty()) {
        bool found = false;
        // 扫描所有 video 设备，找到支持视频捕获的
        for (int i = 0; i <= 30; ++i) {
            QString dev = QString("/dev/video%1").arg(i);
            int testFd = open(dev.toStdString().c_str(), O_RDWR | O_NONBLOCK);
            if (testFd < 0) continue;

            struct v4l2_capability cap;
            memset(&cap, 0, sizeof(cap));
            if (ioctl(testFd, VIDIOC_QUERYCAP, &cap) == 0) {
                // 必须支持视频捕获，且不是编解码器(mvx)、不是虚拟设备(vivi)
                if ((cap.capabilities & V4L2_CAP_VIDEO_CAPTURE) &&
                    strstr((const char *)cap.driver, "mvx") == nullptr &&
                    strstr((const char *)cap.driver, "vivi") == nullptr) {
                    close(testFd);
                    m_devicePath = dev;
                    emit devicePathChanged();
                    found = true;
                    qDebug() << "[CameraCapture] 发现摄像头:" << dev
                             << "驱动:" << (const char *)cap.driver
                             << "卡片:" << (const char *)cap.card;
                    break;
                }
            }
            close(testFd);
        }
        if (!found) {
            qDebug() << "[CameraCapture] 未找到可用摄像头";
            emit errorOccurred("未找到可用的摄像头设备");
            return false;
        }
    }

    qDebug() << "[CameraCapture] 初始化设备:" << m_devicePath;
    if (!initDevice()) {
        qDebug() << "[CameraCapture] 设备初始化失败";
        return false;
    }

    qDebug() << "[CameraCapture] 开始视频流...";
    if (!startStreaming()) {
        qDebug() << "[CameraCapture] 视频流启动失败";
        uninitDevice();
        return false;
    }

    m_active = true;
    m_captureTimer->setInterval(1000 / m_fps);
    m_captureTimer->start();

    emit activeChanged();
    qDebug() << "[CameraCapture] 摄像头已启动:" << m_devicePath
             << "分辨率:" << m_frameWidth << "x" << m_frameHeight
             << "帧率:" << m_fps;
    return true;
}

void CameraCapture::stopCapture()
{
    if (!m_active) return;

    m_captureTimer->stop();
    stopStreaming();
    uninitDevice();

    m_active = false;
    m_currentFrame = QImage();
    emit activeChanged();
    qDebug() << "[CameraCapture] 摄像头已停止";
}

QImage CameraCapture::mjpegToImage(const char *data, int size)
{
    if (!data || size <= 0) return QImage();

    // JPEG 数据直接用 QImage 加载
    QImage image;
    image.loadFromData(reinterpret_cast<const uchar *>(data), size, "JPEG");
    return image;
}

QImage CameraCapture::yuyvToImage(const char *data, int width, int height)
{
    if (!data || width <= 0 || height <= 0) return QImage();

    QImage image(width, height, QImage::Format_RGB32);
    const unsigned char *src = reinterpret_cast<const unsigned char *>(data);

    for (int y = 0; y < height; ++y) {
        QRgb *scanline = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < width; x += 2) {
            int idx = (y * width + x) * 2;
            int y0 = src[idx];
            int u  = src[idx + 1];
            int y1 = src[idx + 2];
            int v  = src[idx + 3];

            // YUV → RGB 转换
            auto yuvToRgb = [](int y_val, int u_val, int v_val) -> QRgb {
                int c = y_val - 16;
                int d = u_val - 128;
                int e = v_val - 128;
                int r = qBound(0, (298 * c + 409 * e + 128) >> 8, 255);
                int g = qBound(0, (298 * c - 100 * d - 208 * e + 128) >> 8, 255);
                int b = qBound(0, (298 * c + 516 * d + 128) >> 8, 255);
                return qRgb(r, g, b);
            };

            scanline[x] = yuvToRgb(y0, u, v);
            if (x + 1 < width) {
                scanline[x + 1] = yuvToRgb(y1, u, v);
            }
        }
    }

    return image;
}
