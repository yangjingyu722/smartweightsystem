#include "SensorComm.h"
#include <QDebug>
#include <QDataStream>
#include <QDateTime>
#include <QtEndian>

SensorComm::SensorComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
    , m_lastWeightUpdateTime(0)
    , m_currentWeight(0.0)
    , m_weightUpdateInterval(20)
{
    connect(m_socket, &QTcpSocket::connected, this, &SensorComm::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &SensorComm::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &SensorComm::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &SensorComm::onError);
    connect(m_reconnectTimer, &QTimer::timeout, this, &SensorComm::onReconnectTimeout);
    m_reconnectTimer->setInterval(3000);
}

SensorComm::~SensorComm() { disconnect(); }

bool SensorComm::connectToSensor(const QString &host, quint16 port)
{
    m_host = host;
    m_port = port;
    qDebug() << "[SensorComm] 连接到 sensor_daemon:" << host << port;
    // 异步连接，不阻塞主线程
    m_socket->connectToHost(host, port);
    // 启动重连定时器，连接成功后会自动停止
    m_reconnectTimer->start();
    return true;
}

void SensorComm::disconnect()
{
    m_reconnectTimer->stop();
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
    m_buffer.clear();
    m_connected = false;
    emit connectionChanged(false);
    qDebug() << "[SensorComm] 已断开连接";
}

bool SensorComm::isConnected() const { return m_connected; }

void SensorComm::onConnected()
{
    m_connected = true;
    m_reconnectTimer->stop();
    emit connectionChanged(true);
    qDebug() << "[SensorComm] 已连接到 sensor_daemon";
}

void SensorComm::onDisconnected()
{
    m_buffer.clear();
    if (m_connected) {
        m_connected = false;
        emit connectionChanged(false);
        qWarning() << "[SensorComm] 连接断开，启动重连";
        m_reconnectTimer->start();
    }
}

void SensorComm::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    // 查找帧头 AA 55
    while (m_buffer.size() >= 6) {
        int headerPos = -1;
        for (int i = 0; i < m_buffer.size() - 1; ++i) {
            if (static_cast<quint8>(m_buffer[i]) == FRAME_HEADER_1 &&
                static_cast<quint8>(m_buffer[i + 1]) == FRAME_HEADER_2) {
                headerPos = i;
                break;
            }
        }

        if (headerPos < 0) {
            m_buffer.clear();
            return;
        }

        // 移除帧头前的垃圾数据
        if (headerPos > 0) {
            m_buffer.remove(0, headerPos);
        }

        if (m_buffer.size() < 6) return; // 数据不够

        // 解析: AA 55 TYPE LEN DATA... CRC(2bytes)
        quint8 len = static_cast<quint8>(m_buffer[3]);
        if (len > 200) {
            qWarning() << "[SensorComm] 帧长度异常:" << len << "丢弃";
            m_buffer.remove(0, 2);
            return;
        }
        int frameLen = 4 + len + 2; // header(2) + type(1) + len(1) + data(len) + crc(2)

        if (m_buffer.size() < frameLen) return; // 帧不完整

        QByteArray frame = m_buffer.left(frameLen);
        m_buffer.remove(0, frameLen);

        // CRC校验
        QByteArray payload = frame.mid(2, 2 + len); // TYPE + LEN + DATA
        quint16 receivedCrc = static_cast<quint8>(frame[frameLen - 2]) << 8 |
                              static_cast<quint8>(frame[frameLen - 1]);
        quint16 calcCrc = calculateCRC(payload);

        if (receivedCrc == calcCrc) {
            parseFrame(frame);
        } else {
            qWarning() << "[SensorComm] CRC校验失败，丢弃帧";
        }
    }
}

void SensorComm::onError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    emit errorOccurred(m_socket->errorString());
}

void SensorComm::onReconnectTimeout()
{
    if (!m_connected) {
        m_socket->connectToHost(m_host, m_port);
    }
}

bool SensorComm::parseFrame(const QByteArray &frame)
{
    quint8 type = static_cast<quint8>(frame[2]);
    quint8 len = static_cast<quint8>(frame[3]);
    QByteArray data = frame.mid(4, len);

    emit rawDataReceived(frame);

    if (type == CMD_WEIGHT_DATA && len >= 4) {
        quint32 raw;
        memcpy(&raw, data.constData(), 4);
        float weight = static_cast<float>(qFromLittleEndian<quint32>(raw));
        bool stable = qAbs(weight - m_currentWeight) < 0.002;
        m_currentWeight = static_cast<double>(weight);
        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        if (currentTime - m_lastWeightUpdateTime >= m_weightUpdateInterval) {
            emit weightUpdated(m_currentWeight, stable);
            m_lastWeightUpdateTime = currentTime;
        }
    } else if (type == CMD_ENV_DATA && len >= 8) {
        quint32 rawT, rawH;
        memcpy(&rawT, data.constData(), 4);
        memcpy(&rawH, data.constData() + 4, 4);
        float temp = static_cast<float>(qFromLittleEndian<quint32>(rawT));
        float humidity = static_cast<float>(qFromLittleEndian<quint32>(rawH));
        m_currentTemp = static_cast<double>(temp);
        m_currentHumidity = static_cast<double>(humidity);
        emit environmentUpdated(m_currentTemp, m_currentHumidity);

    } else {
        qWarning() << "[SensorComm] 未知帧类型:" << Qt::hex << type;
        return false;
    }
    return true;
}

bool SensorComm::sendCommand(quint8 cmdType, const QByteArray &data)
{
    if (!m_connected) return false;

    QByteArray frame;
    frame.append(static_cast<char>(FRAME_HEADER_1));
    frame.append(static_cast<char>(FRAME_HEADER_2));
    frame.append(static_cast<char>(cmdType));
    frame.append(static_cast<char>(data.size()));
    frame.append(data);

    quint16 crc = calculateCRC(frame.mid(2));
    frame.append(static_cast<char>((crc >> 8) & 0xFF));
    frame.append(static_cast<char>(crc & 0xFF));

    qint64 written = m_socket->write(frame);
    return written == frame.size();
}

bool SensorComm::tareWeight()
{
    return sendCommand(CMD_TARE);
}

bool SensorComm::calibrateWeight()
{
    return sendCommand(CMD_CALIBRATE);
}

quint16 SensorComm::calculateCRC(const QByteArray &data)
{
    quint16 crc = 0xFFFF;
    for (char byte : data) {
        crc ^= static_cast<quint8>(byte);
        for (int i = 0; i < 8; ++i) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}
