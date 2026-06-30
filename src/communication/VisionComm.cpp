#include "VisionComm.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QBuffer>
#include <QtEndian>
#include <QDebug>

VisionComm::VisionComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &VisionComm::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &VisionComm::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &VisionComm::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &VisionComm::onError);
    connect(m_reconnectTimer, &QTimer::timeout, this, &VisionComm::onReconnectTimeout);
    m_reconnectTimer->setInterval(5000);
}

VisionComm::~VisionComm() { disconnect(); }

bool VisionComm::connectToDaemon(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    qDebug() << "[VisionComm] 连接到 vision_daemon:" << host << port;
    // 异步连接，不阻塞主线程
    m_socket->connectToHost(host, port);
    // 启动重连定时器，连接成功后会自动停止
    m_reconnectTimer->start();
    return true;
}

void VisionComm::disconnect()
{
    m_reconnectTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
    m_connected = false;
    m_waitingResponse = false;
    m_recvBuffer.clear();
    resetResult();
    emit connectionChanged(false);
}

bool VisionComm::isConnected() const { return m_connected; }

bool VisionComm::hasDetection() const
{
    return m_lastResult.handDetected
        || m_lastResult.goodsId > 0
        || !m_lastResult.goodsName.isEmpty()
        || !m_lastResult.boundingBoxes.isEmpty();
}

void VisionComm::sendFrame(const QImage &frame)
{
    if (!m_connected || m_waitingResponse || frame.isNull()) {
        return;
    }

    QByteArray jpegData;
    QBuffer buffer(&jpegData);
    buffer.open(QIODevice::WriteOnly);
    if (!frame.save(&buffer, "JPG", 85)) {
        qWarning() << "[VisionComm] JPEG 编码失败";
        return;
    }

    QByteArray packet;
    packet.resize(4);
    qToBigEndian<quint32>(static_cast<quint32>(jpegData.size()),
                          reinterpret_cast<uchar *>(packet.data()));
    packet.append(jpegData);

    m_waitingResponse = true;
    m_socket->write(packet);
    qDebug() << "[VisionComm] 发送帧:" << jpegData.size() << "字节";
}

void VisionComm::onConnected()
{
    m_connected = true;
    m_waitingResponse = false;
    m_recvBuffer.clear();
    m_reconnectTimer->stop();
    emit connectionChanged(true);
    qDebug() << "[VisionComm] 已连接到 vision_daemon";
}

void VisionComm::onDisconnected()
{
    m_connected = false;
    m_waitingResponse = false;
    m_recvBuffer.clear();
    resetResult();
    emit connectionChanged(false);
    qWarning() << "[VisionComm] 连接断开，启动重连";
    m_reconnectTimer->start();
}

void VisionComm::onReadyRead()
{
    m_recvBuffer.append(m_socket->readAll());

    while (m_recvBuffer.size() >= 4) {
        quint32 payloadSize = qFromBigEndian<quint32>(
            reinterpret_cast<const uchar *>(m_recvBuffer.constData()));

        if (m_recvBuffer.size() < static_cast<int>(payloadSize) + 4) {
            return;
        }

        QByteArray payload = m_recvBuffer.mid(4, payloadSize);
        m_recvBuffer.remove(0, payloadSize + 4);
        processData(payload);
    }
}

void VisionComm::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    emit errorOccurred(m_socket->errorString());
}

void VisionComm::onReconnectTimeout()
{
    if (!m_connected) {
        m_socket->connectToHost(m_host, m_port);
    }
}

void VisionComm::processData(const QByteArray &data)
{
    m_waitingResponse = false;
    m_lastResult = parseJson(data);
    emit resultUpdated();

    qDebug() << "[VisionComm] 解析结果:"
             << "商品:" << m_lastResult.goodsName
             << "中文:" << m_lastResult.goodsNameCn
             << "置信度:" << m_lastResult.confidence
             << "框数:" << m_lastResult.boundingBoxes.size();

    if (m_lastResult.goodsId > 0 || !m_lastResult.goodsName.isEmpty()) {
        emit recognitionResult(m_lastResult);
    }
}

VisionResult VisionComm::parseJson(const QByteArray &jsonData)
{
    VisionResult result;
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &error);

    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "[VisionComm] JSON解析失败:" << error.errorString();
        return result;
    }

    QJsonObject obj = doc.object();
    result.goodsId = obj["goods_id"].toInt();
    result.goodsName = obj["goods_name"].toString();
    result.goodsNameCn = obj["goods_name_cn"].toString();
    result.confidence = obj["confidence"].toDouble();
    result.category = obj["category"].toString();
    result.handDetected = obj["hand_detected"].toBool();
    result.foreignObject = obj["foreign_object"].toBool();
    result.occlusion = obj["occlusion"].toBool();
    result.captureImagePath = obj["capture_image"].toString();
    result.rawData = QString::fromUtf8(jsonData);

    QJsonArray boxes = obj["bounding_boxes"].toArray();
    for (const QJsonValue &value : boxes) {
        if (!value.isObject()) {
            continue;
        }
        QJsonObject box = value.toObject();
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

void VisionComm::resetResult()
{
    m_lastResult = VisionResult();
    emit resultUpdated();
}
