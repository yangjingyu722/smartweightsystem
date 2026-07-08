#include "VisionComm.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QBuffer>
#include <QtEndian>
#include <QDebug>
#include <QAbstractSocket>

VisionComm::VisionComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
    , m_responseTimer(new QTimer(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &VisionComm::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &VisionComm::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &VisionComm::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &VisionComm::onError);

    // 修复：重连前检查 Socket 状态，避免在 ConnectingState 时重复调用 connectToHost
    // 修复：调用 abort() 重置 Socket，否则 Windows 上连接失败后无法重新连接
    connect(m_reconnectTimer, &QTimer::timeout, this, [this]() {
        if (m_connected) return;

        QAbstractSocket::SocketState state = m_socket->state();
        if (state == QAbstractSocket::ConnectingState ||
            state == QAbstractSocket::HostLookupState) {
            // 上一次连接尝试仍在进行中，跳过本次
            return;
        }

        // 关键修复：如果 Socket 处于异常状态（如 ClosingState），先强制重置
        if (state != QAbstractSocket::UnconnectedState) {
            m_socket->abort();
        }

        qDebug() << "[VisionComm] 尝试连接" << m_host << ":" << m_port
                 << "(socket state:" << state << ")";
        m_socket->connectToHost(m_host, m_port);
    });

    connect(m_responseTimer, &QTimer::timeout, this, [this]() {
        if (m_waitingResponse) {
            qDebug() << "[VisionComm] ⚠ 响应超时，重置 waitingResponse"
                     << "(daemon 可能处理较慢或已崩溃)";
        }
        m_waitingResponse = false;
    });

    m_reconnectTimer->setInterval(2000);
    // K1 上 ONNX 推理可能较慢，超时从 3s 放宽到 10s
    m_responseTimer->setInterval(10000);
    m_responseTimer->setSingleShot(true);
}

VisionComm::~VisionComm()
{
    m_reconnectTimer->stop();
    m_responseTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}

bool VisionComm::connectToDaemon(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;

    qDebug() << "[VisionComm] 初始化连接到" << host << ":" << port;

    // 修复：不立即调用 connectToHost，因为 daemon 可能还没启动
    // 改为仅启动重连定时器，由定时器负责所有连接尝试
    // 这样可以避免第一次连接失败后 Socket 进入异常状态
    m_reconnectTimer->start();

    return true;
}

bool VisionComm::hasDetection() const
{
    return m_lastResult.handDetected || m_lastResult.goodsId > 0;
}

static int s_frameSentCount = 0;
static int s_frameSkipCount = 0;

void VisionComm::sendFrame(const QImage &frame)
{
    // 调试日志：追踪帧发送/跳过原因
    if (!m_connected) {
        if (s_frameSkipCount % 50 == 0)
            qDebug() << "[VisionComm] 跳过帧: 未连接";
        s_frameSkipCount++;
        return;
    }
    if (frame.isNull()) {
        if (s_frameSkipCount % 50 == 0)
            qDebug() << "[VisionComm] 跳过帧: frame.isNull()";
        s_frameSkipCount++;
        return;
    }
    if (m_waitingResponse) {
        if (s_frameSkipCount % 50 == 0)
            qDebug() << "[VisionComm] 跳过帧: 等待上一帧响应";
        s_frameSkipCount++;
        return;
    }

    QByteArray jpegData;
    QBuffer buffer(&jpegData);
    buffer.open(QIODevice::WriteOnly);
    if (!frame.save(&buffer, "JPG", 75)) {
        qWarning() << "[VisionComm] JPEG 编码失败";
        return;
    }

    if (jpegData.size() > 1024 * 1024) {
        qWarning() << "[VisionComm] JPEG 数据过大:" << jpegData.size();
        return;
    }

    QByteArray packet;
    packet.resize(4);
    qToBigEndian<quint32>(static_cast<quint32>(jpegData.size()),
                          reinterpret_cast<uchar *>(packet.data()));
    packet.append(jpegData);

    m_waitingResponse = true;
    qint64 written = m_socket->write(packet);
    m_responseTimer->start();

    s_frameSentCount++;
    if (s_frameSentCount % 10 == 1) {
        qDebug() << "[VisionComm] 发送帧 #" << s_frameSentCount
                 << "JPEG大小:" << jpegData.size()
                 << "写入:" << written
                 << "总包:" << packet.size();
    }
}

void VisionComm::onConnected()
{
    m_connected = true;
    m_waitingResponse = false;
    m_recvBuffer.clear();
    m_reconnectTimer->stop();
    m_responseTimer->stop();
    qDebug() << "[VisionComm] ✓ 已连接到 vision_daemon" << m_host << ":" << m_port;
    emit connectionChanged(true);
}

void VisionComm::onDisconnected()
{
    // 仅在之前已连接状态下才发断连信号
    // 连接尝试失败（daemon未启动）不触发 connectionChanged，避免 AlarmMonitor 误报
    bool wasConnected = m_connected;
    m_connected = false;
    m_waitingResponse = false;
    m_recvBuffer.clear();
    m_responseTimer->stop();

    if (wasConnected) {
        qDebug() << "[VisionComm] ✗ 与 vision_daemon 断开连接，启动自动重连";
        emit connectionChanged(false);
    }

    // 修复：断开后先 abort 重置 Socket，再启动重连定时器
    m_socket->abort();
    if (!m_reconnectTimer->isActive()) {
        m_reconnectTimer->start();
    }
}

static int s_responseCount = 0;

void VisionComm::onReadyRead()
{
    m_recvBuffer.append(m_socket->readAll());
    while (m_recvBuffer.size() >= 4) {
        quint32 payloadSize = qFromBigEndian<quint32>(
            reinterpret_cast<const uchar *>(m_recvBuffer.constData()));

        if (payloadSize > 1024 * 1024) {
            qWarning() << "[VisionComm] 响应过大:" << payloadSize << "，清空缓冲区";
            m_recvBuffer.clear();
            return;
        }

        int sz = static_cast<int>(payloadSize);
        if (m_recvBuffer.size() < sz + 4)
            break;

        QByteArray payload = m_recvBuffer.mid(4, sz);
        m_recvBuffer.remove(0, sz + 4);

        m_waitingResponse = false;
        m_responseTimer->stop();
        m_lastResult = parseJson(payload);
        emit resultUpdated();

        s_responseCount++;
        if (s_responseCount % 10 == 1) {
            qDebug() << "[VisionComm] 收到响应 #" << s_responseCount
                     << "大小:" << payload.size()
                     << "goods_id:" << m_lastResult.goodsId
                     << "name:" << m_lastResult.goodsNameCn
                     << "conf:" << m_lastResult.confidence
                     << "hand:" << m_lastResult.handDetected
                     << "boxes:" << m_lastResult.boundingBoxes.size()
                     << "category:" << m_lastResult.category;
        }

        if (m_lastResult.goodsId > 0 || !m_lastResult.goodsName.isEmpty()) {
            emit recognitionResult(m_lastResult);
        }
    }
}

void VisionComm::onError(QAbstractSocket::SocketError error)
{
    QString errorMsg = m_socket->errorString();

    // 关键修复：连接失败后必须 abort 重置 Socket
    // 否则 Windows 上 Socket 会卡在异常状态，后续 connectToHost 全部静默失败
    m_socket->abort();

    // RemoteHostClosedError 是正常断开（daemon 重启/关闭），静默重连
    // ConnectionRefusedError 是 daemon 尚未启动，静默重试
    // 仅其他异常才打印警告
    if (error == QAbstractSocket::RemoteHostClosedError) {
        qDebug() << "[VisionComm] daemon 主动断开连接，2秒后自动重连...";
    } else if (error == QAbstractSocket::ConnectionRefusedError) {
        qDebug() << "[VisionComm] daemon 尚未就绪，等待重试...";
    } else {
        qWarning() << "[VisionComm] 连接错误:" << error << "-" << errorMsg;
    }

    // 仅在非预期断开时通知 UI（RemoteHostClosedError 和 ConnectionRefusedError 由自动重连处理）
    if (error != QAbstractSocket::RemoteHostClosedError &&
        error != QAbstractSocket::ConnectionRefusedError) {
        emit errorOccurred(errorMsg);
    }

    // 确保重连定时器在运行
    if (!m_reconnectTimer->isActive()) {
        m_reconnectTimer->start();
    }
}

VisionResult VisionComm::parseJson(const QByteArray &jsonData)
{
    VisionResult result;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (!doc.isObject()) return result;

    QJsonObject obj = doc.object();
    result.goodsId = obj["goods_id"].toInt();
    result.goodsName = obj["goods_name"].toString();
    result.goodsNameCn = obj["goods_name_cn"].toString();
    result.confidence = obj["confidence"].toDouble();
    result.category = obj["category"].toString();
    result.handDetected = obj["hand_detected"].toBool();

    for (const QJsonValue &v : obj["bounding_boxes"].toArray()) {
        if (!v.isObject()) continue;
        QJsonObject box = v.toObject();
        QVariantMap item;
        item["x"] = box["x"].toInt();
        item["y"] = box["y"].toInt();
        item["w"] = box["w"].toInt();
        item["h"] = box["h"].toInt();
        item["label"] = box["label"].toString();
        item["conf"] = box["conf"].toDouble();
        result.boundingBoxes.append(item);
    }
    return result;
}
