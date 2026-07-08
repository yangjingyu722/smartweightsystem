#include "AntiFraudComm.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

AntiFraudComm::AntiFraudComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &AntiFraudComm::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &AntiFraudComm::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &AntiFraudComm::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &AntiFraudComm::onError);
    connect(m_reconnectTimer, &QTimer::timeout, this, &AntiFraudComm::onReconnectTimeout);
    m_reconnectTimer->setInterval(3000);  // 3秒重连间隔，与 SensorComm 一致
}

AntiFraudComm::~AntiFraudComm() { disconnect(); }

bool AntiFraudComm::connectToDaemon(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    qDebug() << "[AntiFraudComm] 连接到 anti_fraud_daemon:" << host << port;
    // 异步连接，不阻塞主线程
    m_socket->connectToHost(host, port);
    // 启动重连定时器，连接成功后会自动停止
    m_reconnectTimer->start();
    return true;
}

void AntiFraudComm::disconnect()
{
    m_reconnectTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
    m_connected = false;
    emit connectionChanged(false);
}

bool AntiFraudComm::isConnected() const { return m_connected; }

void AntiFraudComm::onConnected()
{
    m_connected = true;
    m_reconnectTimer->stop();
    emit connectionChanged(true);
    qDebug() << "[AntiFraudComm] 已连接到 anti_fraud_daemon";
}

void AntiFraudComm::onDisconnected()
{
    // 仅在之前已连接状态下才发断连信号
    // 连接尝试失败（daemon未启动）不触发 connectionChanged，避免 AlarmMonitor 误报
    if (m_connected) {
        m_connected = false;
        emit connectionChanged(false);
        qDebug() << "[AntiFraudComm] 与 antifraud_daemon 断开连接，启动自动重连";
    }
    // 重置 Socket 并启动重连
    m_socket->abort();
    if (!m_reconnectTimer->isActive()) {
        m_reconnectTimer->start();
    }
}

void AntiFraudComm::onReadyRead()
{
    while (m_socket->canReadLine()) {
        QByteArray line = m_socket->readLine().trimmed();
        if (!line.isEmpty()) {
            FraudResult result = parseJson(line);
            m_riskScore = result.riskScore;
            m_weightScore = result.weightScore;
            m_visionScore = result.visionScore;
            m_distanceScore = result.distanceScore;
            m_motionScore = result.motionScore;
            m_rfidScore = result.rfidScore;
            m_isFraud = result.isFraud;
            m_lastAlarmType = result.alarmType;
            emit wvdmrUpdated();

            if (result.isFraud) {
                emit fraudDetected(result);
            }
        }
    }
}

void AntiFraudComm::onError(QAbstractSocket::SocketError error)
{
    // ConnectionRefusedError: daemon 尚未启动，静默重试
    // RemoteHostClosedError: daemon 主动断开（重启/关闭），静默重连
    // 仅其他异常才打印警告和发信号
    if (error == QAbstractSocket::ConnectionRefusedError) {
        qDebug() << "[AntiFraudComm] daemon 尚未就绪，等待重试...";
    } else if (error == QAbstractSocket::RemoteHostClosedError) {
        qDebug() << "[AntiFraudComm] daemon 主动断开连接，自动重连...";
    } else {
        qWarning() << "[AntiFraudComm] 连接错误:" << error << "-" << m_socket->errorString();
        emit errorOccurred(m_socket->errorString());
    }

    // 重置 Socket 并确保重连定时器在运行
    m_socket->abort();
    if (!m_reconnectTimer->isActive()) {
        m_reconnectTimer->start();
    }
}

void AntiFraudComm::onReconnectTimeout()
{
    if (m_connected) return;

    QAbstractSocket::SocketState state = m_socket->state();
    // 上一次连接尝试仍在进行中，跳过
    if (state == QAbstractSocket::ConnectingState ||
        state == QAbstractSocket::HostLookupState) {
        return;
    }

    // Socket 处于异常状态时先重置
    if (state != QAbstractSocket::UnconnectedState) {
        m_socket->abort();
    }

    m_socket->connectToHost(m_host, m_port);
}

FraudResult AntiFraudComm::parseJson(const QByteArray &jsonData)
{
    FraudResult result;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData);
    if (!doc.isObject()) return result;

    QJsonObject obj = doc.object();
    result.riskScore = obj["risk_score"].toDouble();
    result.alarmType = obj["alarm_type"].toString();
    result.weightScore = obj["weight_score"].toDouble();
    result.visionScore = obj["vision_score"].toDouble();
    result.distanceScore = obj["distance_score"].toDouble();
    result.motionScore = obj["motion_score"].toDouble();
    result.rfidScore = obj["rfid_score"].toDouble();
    result.isFraud = obj["is_fraud"].toBool();
    result.description = obj["description"].toString();
    result.captureImagePath = obj["capture_image"].toString();
    result.rawData = QString::fromUtf8(jsonData);
    return result;
}
