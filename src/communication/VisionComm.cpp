#include "VisionComm.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

VisionComm::VisionComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &VisionComm::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &VisionComm::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &VisionComm::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &VisionComm::onError);
    connect(m_reconnectTimer, &QTimer::timeout, this, &VisionComm::onReconnectTimeout);
    m_reconnectTimer->setInterval(5000);
}

VisionComm::~VisionComm() { disconnect(); }

bool VisionComm::connectToDaemon(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    m_socket->connectToHost(host, port);
    if (!m_socket->waitForConnected(3000)) {
        qWarning() << "[VisionComm] 连接失败，启动重连";
        m_reconnectTimer->start();
        return false;
    }
    return true;
}

void VisionComm::disconnect()
{
    m_reconnectTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
    m_connected = false;
    emit connectionChanged(false);
}

bool VisionComm::isConnected() const { return m_connected; }

void VisionComm::requestRecognize()
{
    if (!m_connected) return;
    QJsonObject req;
    req["cmd"] = "recognize";
    QJsonDocument doc(req);
    m_socket->write(doc.toJson(QJsonDocument::Compact) + "\n");
}

void VisionComm::onConnected()
{
    m_connected = true;
    m_reconnectTimer->stop();
    emit connectionChanged(true);
    qDebug() << "[VisionComm] 已连接到 vision_daemon";
}

void VisionComm::onDisconnected()
{
    m_connected = false;
    emit connectionChanged(false);
    qWarning() << "[VisionComm] 连接断开，启动重连";
    m_reconnectTimer->start();
}

void VisionComm::onReadyRead()
{
    while (m_socket->canReadLine()) {
        QByteArray line = m_socket->readLine().trimmed();
        if (!line.isEmpty()) {
            processData(line);
        }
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
    VisionResult result = parseJson(data);
    if (result.goodsId > 0 || !result.goodsName.isEmpty()) {
        emit recognitionResult(result);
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
    result.confidence = obj["confidence"].toDouble();
    result.category = obj["category"].toString();
    result.handDetected = obj["hand_detected"].toBool();
    result.foreignObject = obj["foreign_object"].toBool();
    result.occlusion = obj["occlusion"].toBool();
    result.captureImagePath = obj["capture_image"].toString();
    result.rawData = QString::fromUtf8(jsonData);

    return result;
}
