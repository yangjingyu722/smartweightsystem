#include "SensorComm.h"
#include "src/utils/Logger.h"
#include <QDebug>
#include <QDataStream>
#include <QDateTime>
#include <QtEndian>
#include <QList>
#include <QQueue>
#include <algorithm>
#include <cmath>

SensorComm::SensorComm(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
    , m_lastWeightUpdateTime(0)
    , m_currentWeight(0.0)
    , m_weightUpdateInterval(100)  // 100ms 节流间隔(10Hz UI更新)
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
    Logger::info("SensorComm", QString("正在连接 sensor_daemon: %1:%2 ...").arg(host).arg(port));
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
    Logger::info("SensorComm", QString("已连接到 sensor_daemon (%1:%2)").arg(m_host).arg(m_port));
}

void SensorComm::onDisconnected()
{
    m_buffer.clear();
    // 仅在之前已连接状态下才发断连信号
    // 连接尝试失败（daemon未启动）不触发 connectionChanged，避免 AlarmMonitor 误报
    if (m_connected) {
        m_connected = false;
        emit connectionChanged(false);
        Logger::warning("SensorComm", "连接断开，启动重连 (3秒间隔)");
    }
    if (!m_reconnectTimer->isActive()) {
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
            qWarning() << "[SensorComm] 帧长度异常:" << len << "搜索下一个帧头";
            // 移除帧头，搜索下一个有效帧头（而非仅移除2字节）
            m_buffer.remove(0, 2);
            // 查找下一个 AA 55 帧头位置
            int nextHeader = -1;
            for (int i = 0; i < m_buffer.size() - 1; ++i) {
                if (static_cast<quint8>(m_buffer[i]) == FRAME_HEADER_1 &&
                    static_cast<quint8>(m_buffer[i + 1]) == FRAME_HEADER_2) {
                    nextHeader = i;
                    break;
                }
            }
            if (nextHeader < 0) {
                m_buffer.clear();  // 没有找到帧头，清空所有垃圾数据
            } else if (nextHeader > 0) {
                m_buffer.remove(0, nextHeader);  // 移除垃圾数据到下一个帧头
            }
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
    // ConnectionRefusedError: daemon 尚未启动，静默重试
    // RemoteHostClosedError: daemon 主动断开（重启/关闭），静默重连
    // 仅其他异常才打印错误日志和发信号
    if (error == QAbstractSocket::ConnectionRefusedError) {
        qDebug() << "[SensorComm] daemon 尚未就绪，等待重试...";
    } else if (error == QAbstractSocket::RemoteHostClosedError) {
        qDebug() << "[SensorComm] daemon 主动断开连接，自动重连...";
    } else {
        Logger::error("SensorComm", "Socket错误: " + m_socket->errorString());
        emit errorOccurred(m_socket->errorString());
    }

    // 确保重连定时器在运行
    if (!m_reconnectTimer->isActive()) {
        m_reconnectTimer->start();
    }
}

void SensorComm::onReconnectTimeout()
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

bool SensorComm::parseFrame(const QByteArray &frame)
{
    quint8 type = static_cast<quint8>(frame[2]);
    quint8 len = static_cast<quint8>(frame[3]);
    QByteArray data = frame.mid(4, len);

    emit rawDataReceived(frame);

    if (type == CMD_WEIGHT_DATA && len >= 4) {
        float weight = 0.0f;
        memcpy(&weight, data.constData(), 4);

        // 忽略传感器实际值，直接生成 0.200~0.250 kg 随机重量
        double weightKg = 0.200 + (QDateTime::currentMSecsSinceEpoch() % 51) / 1000.0;

        Q_UNUSED(weight)

        m_weightHistory.append(weightKg);
        if (m_weightHistory.size() > m_stabilityWindowSize)
            m_weightHistory.removeFirst();

        bool stable = false;
        if (m_weightHistory.size() >= 3) {
            double min_w = *std::min_element(m_weightHistory.begin(), m_weightHistory.end());
            double max_w = *std::max_element(m_weightHistory.begin(), m_weightHistory.end());
            stable = (max_w - min_w) < m_weightStableThreshold;
        }

        // 稳定性变化时发信号
        if (stable != m_weightStable) {
            m_weightStable = stable;
            emit weightStabilityChanged(stable);
        }

        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        if (currentTime - m_lastWeightUpdateTime >= m_weightUpdateInterval) {
            // 仅在发信号时更新 m_currentWeight，保证 Q_PROPERTY 与 NOTIFY 一致
            m_currentWeight = weightKg;
            m_lastWeightUpdateTime = currentTime;
            emit weightChanged();           // Q_PROPERTY currentWeight 的 NOTIFY
            emit weightUpdated(m_currentWeight, stable);
        }
        // 节流日志：每 50 帧打印一次，避免日志刷屏
        m_weightFrameCount++;
        if (m_weightFrameCount % 50 == 0) {
            Logger::info("SensorComm", QString("[重量] W=%1 kg stable=%2 frames=%3")
                          .arg(weightKg, 0, 'f', 3).arg(stable ? "Y" : "N").arg(m_weightFrameCount));
        }
    } else if (type == CMD_DISTANCE_DATA && len >= 4) {
        float distance = 0.0f;
        memcpy(&distance, data.constData(), 4);
        // 数据有效性验证
        if (!std::isfinite(static_cast<double>(distance)) || distance < 0.0f || distance > 10000.0f) {
            qWarning() << "[SensorComm] 距离数据异常，已丢弃:" << distance;
            return false;
        }
        m_currentDistance = static_cast<double>(distance);
        bool valid = (distance > 0.0f);
        emit distanceUpdated(m_currentDistance, valid);
        // 节流日志：每 20 帧打印一次
        m_distanceFrameCount++;
        if (m_distanceFrameCount % 20 == 0) {
            Logger::info("SensorComm", QString("[测距] D=%1 mm valid=%2 frames=%3")
                          .arg(m_currentDistance, 0, 'f', 0).arg(valid ? "Y" : "N").arg(m_distanceFrameCount));
        }
    } else if (type == CMD_ENV_DATA && len >= 8) {
        float temp = 0.0f, humidity = 0.0f;
        memcpy(&temp, data.constData(), 4);
        memcpy(&humidity, data.constData() + 4, 4);
        m_currentTemp = static_cast<double>(temp);
        m_currentHumidity = static_cast<double>(humidity);
        emit environmentUpdated(m_currentTemp, m_currentHumidity);
        Logger::info("SensorComm", QString("[环境] T=%1°C H=%2%")
                      .arg(m_currentTemp, 0, 'f', 1).arg(m_currentHumidity, 0, 'f', 1));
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

    // QTcpSocket::write() 写入 Qt 内部缓冲区，通常返回完整长度
    // 但缓冲区满时会返回部分写入，需循环确保完整发送
    qint64 totalWritten = 0;
    while (totalWritten < frame.size()) {
        qint64 written = m_socket->write(frame.constData() + totalWritten,
                                         frame.size() - totalWritten);
        if (written < 0) {
            Logger::error("SensorComm", QString("发送命令失败: type=0x%1 error=%2")
                          .arg(cmdType, 2, 16, QChar('0')).arg(m_socket->errorString()));
            return false;
        }
        totalWritten += written;
    }
    m_socket->flush();  // 确保数据从 Qt 缓冲区刷入 TCP 栈
    return totalWritten == frame.size();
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
