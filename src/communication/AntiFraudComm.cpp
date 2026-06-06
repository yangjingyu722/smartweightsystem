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
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &AntiFraudComm::onError);
    connect(m_reconnectTimer, &QTimer::timeout, this, &AntiFraudComm::onReconnectTimeout);
    m_reconnectTimer->setInterval(5000);
}

AntiFraudComm::~AntiFraudComm() { disconnect(); }

bool AntiFraudComm::connectToDaemon(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    m_socket->connectToHost(host, port);
    if (!m_socket->waitForConnected(3000)) {
        qWarning() << "[AntiFraudComm] 连接失败，启动重连";
        m_reconnectTimer->start();
        return false;
    }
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
    m_connected = false;
    emit connectionChanged(false);
    m_reconnectTimer->start();
}

void AntiFraudComm::onReadyRead()
{
    while (m_socket->canReadLine()) {
        QByteArray line = m_socket->readLine().trimmed();
        if (!line.isEmpty()) {
            FraudResult result = parseJson(line);
            if (result.riskScore > 0) {
                // 更新 WVDMR 状态缓存
                m_riskScore = result.riskScore;
                m_weightScore = result.weightScore;
                m_visionScore = result.visionScore;
                m_distanceScore = result.distanceScore;
                m_motionScore = result.motionScore;
                m_rfidScore = result.rfidScore;
                m_isFraud = result.isFraud;
                m_lastAlarmType = result.alarmType;
                emit wvdmrUpdated();

                emit fraudDetected(result);
            }
        }
    }
}

void AntiFraudComm::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    emit errorOccurred(m_socket->errorString());
}

void AntiFraudComm::onReconnectTimeout()
{
    if (!m_connected) {
        m_socket->connectToHost(m_host, m_port);
    }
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
