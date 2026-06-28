#include "MqttClient.h"
#include <QDebug>
#include <QDateTime>
#include <QJsonDocument>
#include <QUuid>
#include <QSysInfo>
#include <QNetworkInterface>
#include <QRandomGenerator>

MqttClient::MqttClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_reconnectTimer(new QTimer(this))
    , m_pingTimer(new QTimer(this))
    , m_heartbeatTimer(new QTimer(this))
    , m_envReportTimer(new QTimer(this))
{
    // TCP信号连接
    connect(m_socket, &QTcpSocket::connected, this, &MqttClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &MqttClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &MqttClient::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &MqttClient::onError);

    // 重连定时器
    m_reconnectTimer->setInterval(qEnvironmentVariable("SR_MQTT_RECONNECT_INTERVAL", "5000").toInt());
    connect(m_reconnectTimer, &QTimer::timeout, this, &MqttClient::onReconnectTimeout);

    // Ping保活定时器
    m_pingTimer->setInterval(30000);
    connect(m_pingTimer, &QTimer::timeout, this, &MqttClient::onPingTimeout);

    // 心跳上报定时器
    int heartbeatInterval = qEnvironmentVariable("SR_HEARTBEAT_INTERVAL", "30").toInt() * 1000;
    m_heartbeatTimer->setInterval(heartbeatInterval);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &MqttClient::onHeartbeatTimeout);

    // 环境数据上报定时器
    int envInterval = qEnvironmentVariable("SR_ENV_REPORT_INTERVAL", "60").toInt() * 1000;
    m_envReportTimer->setInterval(envInterval);
    connect(m_envReportTimer, &QTimer::timeout, this, &MqttClient::onEnvReportTimeout);

    // PUBACK 超时检查定时器（每2秒检查一次）
    m_pubackTimer = new QTimer(this);
    m_pubackTimer->setInterval(2000);
    connect(m_pubackTimer, &QTimer::timeout, this, &MqttClient::onPubackTimeout);

    // 初始化设备ID
    m_deviceId = qEnvironmentVariable("SR_DEVICE_ID", "K1_001");

    // 初始化默认配置
    m_configs["heartbeat_interval"] = heartbeatInterval / 1000;
    m_configs["env_report_interval"] = envInterval / 1000;
    m_configs["weight_stable_threshold"] = 0.002;
    m_configs["weight_stable_time_ms"] = 500;
    m_configs["alarm_auto_report"] = true;
    m_configs["camera_enabled"] = true;
    m_configs["camera_fps"] = 10;
    m_configs["npu_enabled"] = true;
    m_configs["wvdmr_threshold"] = 0.75;
    m_configs["display_brightness"] = 80;
    m_configs["volume"] = 50;

    qDebug() << "[MqttClient] 初始化完成, 设备ID:" << m_deviceId;
}

MqttClient::~MqttClient() { disconnectFromBroker(); }

// ======================== 连接管理 ========================

bool MqttClient::connectToBroker(const QString &host, quint16 port,
                                 const QString &clientId,
                                 const QString &username,
                                 const QString &password)
{
    m_brokerHost = host;
    m_brokerPort = port;
    m_clientId = clientId.isEmpty() ?
        QString("SmartRetail-%1-%2").arg(m_deviceId).arg(QDateTime::currentMSecsSinceEpoch() % 10000) :
        clientId;
    m_username = username;
    m_password = password;

    qDebug() << "[MqttClient] 连接 Broker:" << host << port << "ClientID:" << m_clientId;
    m_socket->connectToHost(host, port);
    return true;
}

void MqttClient::disconnectFromBroker()
{
    m_heartbeatTimer->stop();
    m_envReportTimer->stop();
    m_pingTimer->stop();
    m_reconnectTimer->stop();
    m_pubackTimer->stop();
    m_pendingAcks.clear();
    m_pubackRetryCount.clear();

    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        // 发送 DISCONNECT 包
        QByteArray disconnect;
        disconnect.append(static_cast<char>(0xE0)); // DISCONNECT
        disconnect.append(static_cast<char>(0x00)); // 剩余长度=0
        m_socket->write(disconnect);
        m_socket->flush();
        m_socket->disconnectFromHost();
    }
    m_connected = false;
    emit connectionChanged(false);
    qDebug() << "[MqttClient] 已断开连接";
}

bool MqttClient::isConnected() const { return m_connected; }

void MqttClient::setBrokerHost(const QString &host)
{
    if (m_brokerHost != host) {
        m_brokerHost = host;
        emit brokerChanged(host);
    }
}

// ======================== 数据上报 ========================

bool MqttClient::publishTransaction(const QJsonObject &data)
{
    return publishCustom(TOPIC_TRANSACTION, data);
}

bool MqttClient::publishTransaction(const QString &orderNo, int goodsId, const QString &goodsName,
                                    double weight, double unitPrice, double totalAmount,
                                    const QString &paymentMethod, int operatorId,
                                    const QString &operatorName, bool aiRecognized,
                                    double aiConfidence, int durationMs)
{
    QJsonObject header = buildMessageHeader("transaction");
    QJsonObject payload;
    payload["order_no"] = orderNo;
    payload["goods_id"] = goodsId;
    payload["goods_name"] = goodsName;
    payload["weight"] = weight;
    payload["unit_price"] = unitPrice;
    payload["total_amount"] = totalAmount;
    payload["payment_method"] = paymentMethod;
    payload["operator_id"] = operatorId;
    payload["operator_name"] = operatorName;
    payload["ai_recognized"] = aiRecognized;
    payload["ai_confidence"] = aiConfidence;
    payload["checkout_duration_ms"] = durationMs;

    header["payload"] = payload;

    // 更新统计
    m_todayOrders++;
    m_todaySales += totalAmount;
    emit statsUpdated();

    bool ok = publishCustom(TOPIC_TRANSACTION, header);
    if (ok) {
        emit transactionReported(orderNo);
        qDebug() << "[MqttClient] 交易数据已上报:" << orderNo << "金额:" << totalAmount;
    }
    return ok;
}

bool MqttClient::publishAlarm(const QJsonObject &data)
{
    return publishCustom(TOPIC_ALARM, data);
}

bool MqttClient::publishAlarm(int alarmId, const QString &alarmType, double riskScore,
                              double weightData, const QString &captureImg,
                              const QString &description, const QJsonObject &wvdmrScores,
                              bool isFraud, int status)
{
    QJsonObject header = buildMessageHeader("alarm");
    QJsonObject payload;
    payload["alarm_id"] = alarmId;
    payload["alarm_type"] = alarmType;
    payload["risk_score"] = riskScore;
    payload["weight_data"] = weightData;
    payload["capture_img"] = captureImg;
    payload["description"] = description;
    payload["wvdmr_scores"] = wvdmrScores;
    payload["is_fraud"] = isFraud;
    payload["status"] = status;

    header["payload"] = payload;

    // 更新统计
    m_todayAlarms++;
    emit statsUpdated();

    bool ok = publishCustom(TOPIC_ALARM, header);
    if (ok) {
        emit alarmReported(alarmId);
        qDebug() << "[MqttClient] 告警数据已上报:" << alarmType << "风险:" << riskScore;
    }
    return ok;
}

bool MqttClient::publishEnvironment(double temperature, double humidity,
                                    const QString &sensorStatus)
{
    QJsonObject header = buildMessageHeader("environment");
    QJsonObject payload;
    payload["temperature"] = temperature;
    payload["humidity"] = humidity;
    payload["sensor_status"] = sensorStatus;
    payload["sampling_rate_hz"] = 100;
    payload["uptime_seconds"] = QDateTime::currentSecsSinceEpoch() % 86400;

    header["payload"] = payload;

    bool ok = publishCustom(TOPIC_ENVIRONMENT, header, 0); // 协议规定 QoS 0
    if (ok) {
        emit environmentReported(temperature, humidity);
    }
    return ok;
}

bool MqttClient::publishHeartbeat(const QString &status)
{
    QJsonObject header = buildMessageHeader("heartbeat");
    QJsonObject payload;
    payload["status"] = status;
    payload["cpu_usage"] = 35.0 + QRandomGenerator::global()->bounded(20);
    payload["memory_usage"] = 60.0 + QRandomGenerator::global()->bounded(15);
    payload["disk_usage"] = 45.0;
    payload["network_latency_ms"] = 10 + QRandomGenerator::global()->bounded(20);
    payload["sensor_connected"] = m_sensorConnected;
    payload["vision_connected"] = m_visionConnected;
    payload["antifraud_connected"] = m_antiFraudConnected;
    payload["mqtt_connected"] = m_connected;
    payload["db_connected"] = m_dbConnected;
    payload["current_weight"] = m_currentWeight;
    payload["today_orders"] = m_todayOrders;
    payload["today_sales"] = m_todaySales;
    payload["today_alarms"] = m_todayAlarms;
    payload["firmware_version"] = "2.0.0";

    // 获取IP地址
    foreach (const QNetworkInterface &net, QNetworkInterface::allInterfaces()) {
        if (net.flags().testFlag(QNetworkInterface::IsUp) &&
            !net.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            foreach (const QNetworkAddressEntry &entry, net.addressEntries()) {
                if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    payload["ip_address"] = entry.ip().toString();
                    break;
                }
            }
        }
    }

    header["payload"] = payload;

    bool ok = publishCustom(TOPIC_HEARTBEAT, header, 0); // 协议规定 QoS 0
    if (ok) {
        emit heartbeatReported();
    }
    return ok;
}

bool MqttClient::publishResponse(const QString &cmdId, const QString &cmdType,
                                 const QString &status, int errorCode,
                                 const QString &errorMsg, const QJsonObject &result)
{
    QJsonObject header = buildMessageHeader("cmd_response");
    QJsonObject payload;
    payload["cmd_id"] = cmdId;
    payload["cmd_type"] = cmdType;
    payload["status"] = status;
    payload["error_code"] = errorCode;
    payload["error_msg"] = errorMsg;
    payload["result"] = result;

    header["payload"] = payload;

    return publishCustom(TOPIC_RESPONSE, header);
}

bool MqttClient::publishCustom(const QString &topic, const QJsonObject &data, quint8 qos)
{
    if (!m_connected) {
        if (qos > 0) {
            // QoS 1+ 消息离线时缓存，重连后补发
            qDebug() << "[MqttClient] 未连接，消息缓存(QoS" << qos << "):" << topic;
            cacheMessage(topic, data);
        } else {
            // QoS 0 消息离线时直接丢弃（最多一次语义）
            qDebug() << "[MqttClient] 未连接，QoS0消息丢弃:" << topic;
        }
        return false;
    }

    QJsonDocument doc(data);
    QByteArray payload = doc.toJson(QJsonDocument::Compact);
    sendPublishPacket(topic, payload, qos);
    return true;
}

// ======================== 指令订阅 ========================

bool MqttClient::subscribeAllCommands()
{
    if (!m_connected) return false;

    bool ok = true;
    ok &= subscribeTopic(TOPIC_CMD, 1);
    ok &= subscribeTopic(TOPIC_CMD_GOODS, 1);
    ok &= subscribeTopic(TOPIC_CMD_CHECKOUT, 1);
    ok &= subscribeTopic(TOPIC_CMD_CONFIG, 1);
    ok &= subscribeTopic(TOPIC_CMD_SYSTEM, 1);

    qDebug() << "[MqttClient] 已订阅所有指令主题";
    return ok;
}

bool MqttClient::subscribeTopic(const QString &topic, quint8 qos)
{
    if (!m_connected) return false;
    sendSubscribePacket(topic, qos);
    return true;
}

// ======================== 统计数据 ========================

void MqttClient::updateStats(int orders, double sales, int alarms)
{
    m_todayOrders = orders;
    m_todaySales = sales;
    m_todayAlarms = alarms;
    emit statsUpdated();
}

// ======================== 配置管理 ========================

QVariant MqttClient::getConfig(const QString &key, const QVariant &defaultValue) const
{
    return m_configs.value(key, defaultValue);
}

void MqttClient::setConfig(const QString &key, const QVariant &value)
{
    m_configs[key] = value;
    qDebug() << "[MqttClient] 配置更新:" << key << "=" << value;

    // 动态调整定时器
    if (key == "heartbeat_interval") {
        m_heartbeatTimer->setInterval(value.toInt() * 1000);
    } else if (key == "env_report_interval") {
        m_envReportTimer->setInterval(value.toInt() * 1000);
    }
}

// ======================== MQTT 3.1.1 协议实现 ========================

void MqttClient::onConnected()
{
    qDebug() << "[MqttClient] TCP连接成功，发送CONNECT包";
    m_reconnectTimer->stop();
    m_reconnectAttempts = 0;
    m_reconnectTimer->setInterval(qEnvironmentVariable("SR_MQTT_RECONNECT_INTERVAL", "5000").toInt());
    sendConnectPacket();
}

void MqttClient::onDisconnected()
{
    m_pingTimer->stop();
    m_heartbeatTimer->stop();
    m_envReportTimer->stop();
    m_pubackTimer->stop();

    if (m_connected) {
        m_connected = false;
        emit connectionChanged(false);
        qWarning() << "[MqttClient] 连接断开，启动重连";
        m_reconnectTimer->start();
    }
}

void MqttClient::onReadyRead()
{
    m_rxBuffer.append(m_socket->readAll());
    if (m_rxBuffer.size() > MAX_BUFFER_SIZE) {
        qWarning() << "[MqttClient] 缓冲区溢出(" << m_rxBuffer.size() << "bytes)，清空";
        m_rxBuffer.clear();
        return;
    }
    processData();
}

void MqttClient::onError(QAbstractSocket::SocketError error)
{
    qWarning() << "[MqttClient] Socket错误:" << error
               << "说明:" << m_socket->errorString()
               << "目标:" << m_brokerHost << ":" << m_brokerPort;
    emit errorOccurred(m_socket->errorString());
    if (!m_connected) {
        m_reconnectTimer->start();
    }
}

void MqttClient::onReconnectTimeout()
{
    if (!m_connected && m_socket->state() == QAbstractSocket::UnconnectedState) {
        m_reconnectAttempts++;
        int delay = qMin(m_reconnectAttempts * 5000, RECONNECT_MAX_INTERVAL_MS);
        qDebug() << "[MqttClient] 尝试重连(第" << m_reconnectAttempts << "次, 间隔" << delay << "ms)"
                 << "目标:" << m_brokerHost << ":" << m_brokerPort;
        m_reconnectTimer->setInterval(delay);
        m_rxBuffer.clear();  // 清理上次连接残留的数据，避免干扰新的 CONNECT/CONNACK 握手
        m_socket->connectToHost(m_brokerHost, m_brokerPort);
    }
}

void MqttClient::onPingTimeout()
{
    if (m_connected) {
        sendPingReq();
    }
}

void MqttClient::onHeartbeatTimeout()
{
    if (m_connected) {
        publishHeartbeat();
    }
}

void MqttClient::onEnvReportTimeout()
{
    // 环境数据由 EnvironmentService 通过信号触发，此处仅作为备用定时器
    // 实际数据通过 publishEnvironment() 由外部调用
}

// ======================== PUBACK 超时重传 ========================

void MqttClient::onPubackTimeout()
{
    if (m_pendingAcks.isEmpty()) return;

    qint64 now = QDateTime::currentMSecsSinceEpoch();
    QList<quint16> timeoutKeys;

    for (auto it = m_pendingAcks.begin(); it != m_pendingAcks.end(); ++it) {
        quint16 packetId = it.key();
        const PendingAck &ack = it.value();

        if (now - ack.sentTime > PUBACK_TIMEOUT_MS) {
            int retryCount = m_pubackRetryCount.value(packetId, 0);

            if (retryCount >= PUBACK_MAX_RETRIES) {
                qWarning() << "[MqttClient] PUBACK 超时，放弃重传, PacketID:" << packetId
                         << "主题:" << ack.topic << "已重试:" << retryCount << "次";
                timeoutKeys.append(packetId);
            } else {
                // 重新发送
                m_pubackRetryCount[packetId] = retryCount + 1;
                qDebug() << "[MqttClient] PUBACK 超时重传, PacketID:" << packetId
                         << "第" << (retryCount + 1) << "次重试";

                QByteArray packet;
                quint8 type = 0x32; // PUBLISH QoS 1
                QByteArray varHeader;
                varHeader.append(buildMqttString(ack.topic));
                varHeader.append(static_cast<char>((packetId >> 8) & 0xFF));
                varHeader.append(static_cast<char>(packetId & 0xFF));

                packet.append(static_cast<char>(type));
                packet.append(encodeRemainingLength(varHeader.size() + ack.payload.size()));
                packet.append(varHeader);
                packet.append(ack.payload);

                m_socket->write(packet);
                m_socket->flush();

                // 更新发送时间
                PendingAck &mutableAck = m_pendingAcks[packetId];
                mutableAck.sentTime = now;
            }
        }
    }

    // 清理超时放弃的消息
    for (quint16 key : timeoutKeys) {
        m_pendingAcks.remove(key);
        m_pubackRetryCount.remove(key);
    }
}

// ======================== QoS 1 PUBACK 处理 ========================

void MqttClient::handlePuback(quint16 packetId)
{
    if (m_pendingAcks.contains(packetId)) {
        PendingAck ack = m_pendingAcks.take(packetId);
        m_pubackRetryCount.remove(packetId);
        qDebug() << "[MqttClient] PUBACK 确认, PacketID:" << packetId
                 << "主题:" << ack.topic
                 << "耗时:" << (QDateTime::currentMSecsSinceEpoch() - ack.sentTime) << "ms";
    } else {
        qWarning() << "[MqttClient] 收到未知 PUBACK, PacketID:" << packetId;
    }
}

// ======================== 连接状态设置 ========================

void MqttClient::setSensorConnected(bool connected)
{
    m_sensorConnected = connected;
}

void MqttClient::setVisionConnected(bool connected)
{
    m_visionConnected = connected;
}

void MqttClient::setAntiFraudConnected(bool connected)
{
    m_antiFraudConnected = connected;
}

void MqttClient::setDatabaseConnected(bool connected)
{
    m_dbConnected = connected;
}

void MqttClient::setCurrentWeight(double weight)
{
    m_currentWeight = weight;
}

void MqttClient::sendConnectPacket()
{
    // MQTT 3.1.1 CONNECT 包
    QByteArray varHeader;
    // 协议名 "MQTT"
    varHeader.append(buildMqttString("MQTT"));
    // 协议级别 (4 = MQTT 3.1.1)
    varHeader.append(static_cast<char>(0x04));
    // 连接标志
    quint8 flags = 0x02; // Clean Session
    if (!m_username.isEmpty()) flags |= 0x80;
    if (!m_password.isEmpty()) flags |= 0x40;
    varHeader.append(static_cast<char>(flags));
    // Keep Alive (60秒)
    varHeader.append(static_cast<char>(0x00));
    varHeader.append(static_cast<char>(0x3C));

    // Payload: Client ID
    QByteArray payload;
    payload.append(buildMqttString(m_clientId));
    if (!m_username.isEmpty()) payload.append(buildMqttString(m_username));
    if (!m_password.isEmpty()) payload.append(buildMqttString(m_password));

    // 构建完整包
    QByteArray packet;
    packet.append(static_cast<char>(0x10)); // CONNECT
    packet.append(encodeRemainingLength(varHeader.size() + payload.size()));
    packet.append(varHeader);
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();
}

void MqttClient::sendPublishPacket(const QString &topic, const QByteArray &payload, quint8 qos)
{
    QByteArray varHeader;
    varHeader.append(buildMqttString(topic));

    // QoS 1/2 需要 Packet Identifier
    if (qos > 0) {
        m_nextPacketId++;
        if (m_nextPacketId == 0) m_nextPacketId = 1;
        varHeader.append(static_cast<char>((m_nextPacketId >> 8) & 0xFF));
        varHeader.append(static_cast<char>(m_nextPacketId & 0xFF));

        // 记录待确认消息（用于 PUBACK 超时重传）
        PendingAck pending;
        pending.topic = topic;
        pending.payload = payload;
        pending.sentTime = QDateTime::currentMSecsSinceEpoch();
        m_pendingAcks[m_nextPacketId] = pending;
    }

    QByteArray packet;
    quint8 type = 0x30; // PUBLISH, QoS 0, No retain
    type |= (qos << 1);
    packet.append(static_cast<char>(type));
    packet.append(encodeRemainingLength(varHeader.size() + payload.size()));
    packet.append(varHeader);
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();
}

void MqttClient::sendSubscribePacket(const QString &topic, quint8 qos)
{
    // Packet Identifier（递增）
    m_nextPacketId++;
    if (m_nextPacketId == 0) m_nextPacketId = 1;

    QByteArray varHeader;
    varHeader.append(static_cast<char>((m_nextPacketId >> 8) & 0xFF));
    varHeader.append(static_cast<char>(m_nextPacketId & 0xFF));

    QByteArray payload;
    payload.append(buildMqttString(topic));
    payload.append(static_cast<char>(qos));

    QByteArray packet;
    packet.append(static_cast<char>(0x82)); // SUBSCRIBE
    packet.append(encodeRemainingLength(varHeader.size() + payload.size()));
    packet.append(varHeader);
    packet.append(payload);

    m_socket->write(packet);
    m_socket->flush();
    qDebug() << "[MqttClient] 订阅主题:" << topic;
}

void MqttClient::sendPingReq()
{
    QByteArray ping;
    ping.append(static_cast<char>(0xC0)); // PINGREQ
    ping.append(static_cast<char>(0x00));
    m_socket->write(ping);
    m_socket->flush();
}

void MqttClient::processData()
{
    while (m_rxBuffer.size() >= 2) {
        quint8 type = static_cast<quint8>(m_rxBuffer[0]);

        // 解码剩余长度
        int multiplier = 1;
        int remainingLength = 0;
        int index = 1;
        quint8 encodedByte;
        do {
            if (index >= m_rxBuffer.size()) return; // 数据不足
            encodedByte = static_cast<quint8>(m_rxBuffer[index]);
            remainingLength += (encodedByte & 0x7F) * multiplier;
            multiplier *= 128;
            index++;
        } while ((encodedByte & 0x80) != 0);

        int totalLen = index + remainingLength;
        if (m_rxBuffer.size() < totalLen) return; // 数据不足

        QByteArray packet = m_rxBuffer.left(totalLen);
        m_rxBuffer.remove(0, totalLen);

        // 处理 PUBLISH 包（入站消息）
        // 固定头第1字节: 0x30 | (DUP<<3) | (QoS<<1) | RETAIN
        // 不能用精确值匹配，否则带 DUP/RETAIN 标志的消息（如 broker 重传）会被丢弃
        if ((type & 0xF0) == 0x30) {
            quint8 qos = (type & 0x06) >> 1;
            if (qos == 0) {
                // QoS 0: topic_len(2) + topic + payload
                if (packet.size() >= 4) {
                    int topicLen = (static_cast<quint8>(packet[2]) << 8) | static_cast<quint8>(packet[3]);
                    if (packet.size() >= 4 + topicLen) {
                        QString topic = QString::fromUtf8(packet.mid(4, topicLen));
                        QByteArray message = packet.mid(4 + topicLen);
                        qDebug() << "[MqttClient] 收到消息(QoS0), 主题:" << topic;
                        QJsonDocument doc = QJsonDocument::fromJson(message);
                        if (doc.isObject() && topic.startsWith("/store/cmd")) {
                            dispatchCommand(doc.object());
                        }
                    }
                }
            } else if (qos == 1) {
                // QoS 1: topic_len(2) + topic + packet_id(2) + payload，需回复 PUBACK
                if (packet.size() >= 6) {
                    int topicLen = (static_cast<quint8>(packet[2]) << 8) | static_cast<quint8>(packet[3]);
                    if (packet.size() >= 6 + topicLen) {
                        QString topic = QString::fromUtf8(packet.mid(4, topicLen));
                        quint16 inboundPacketId = (static_cast<quint8>(packet[4 + topicLen]) << 8)
                                                | static_cast<quint8>(packet[5 + topicLen]);
                        QByteArray message = packet.mid(6 + topicLen);
                        // 发送 PUBACK
                        QByteArray puback;
                        puback.append(static_cast<char>(0x40)); // PUBACK
                        puback.append(static_cast<char>(0x02)); // 剩余长度=2
                        puback.append(static_cast<char>((inboundPacketId >> 8) & 0xFF));
                        puback.append(static_cast<char>(inboundPacketId & 0xFF));
                        m_socket->write(puback);
                        m_socket->flush();
                        qDebug() << "[MqttClient] 收到消息(QoS1), 主题:" << topic << "PacketID:" << inboundPacketId;
                        QJsonDocument doc = QJsonDocument::fromJson(message);
                        if (doc.isObject() && topic.startsWith("/store/cmd")) {
                            dispatchCommand(doc.object());
                        }
                    }
                }
            } else {
                // QoS 2 暂不支持入站
                qWarning() << "[MqttClient] 收到 QoS2 PUBLISH，暂不支持, 跳过";
            }
            continue; // 已处理 PUBLISH，跳过下方 switch
        }

        // 处理其他类型包
        switch (type) {
        case 0x20: { // CONNACK
            if (packet.size() >= 4) {
                quint8 returnCode = static_cast<quint8>(packet[3]);
                if (returnCode == 0x00) {
                    m_connected = true;
                    emit connectionChanged(true);
                    m_pingTimer->start();
                    m_heartbeatTimer->start();
                    m_envReportTimer->start();
                    m_pubackTimer->start();

                    qDebug() << "[MqttClient] MQTT连接成功(CONNACK)";

                    // 订阅所有指令主题
                    subscribeAllCommands();

                    // 发送上线心跳
                    publishHeartbeat("online");

                    // 刷发离线缓存消息
                    flushCachedMessages();
                } else {
                    qWarning() << "[MqttClient] CONNACK 失败, 返回码:" << returnCode
                               << "(1=协议版本不支持 2=ClientID被拒 4=用户名密码错误 5=未授权)";
                    // 主动断开 TCP，否则 socket 仍为 ConnectedState，
                    // onReconnectTimeout 中的 UnconnectedState 判断不成立，重连无法真正执行
                    m_socket->abort();
                    m_reconnectTimer->start();
                }
            }
            break;
        }
        case 0x90: { // SUBACK
            // SUBACK: packet_id(2) + return_code...
            if (packet.size() >= 5) {
                quint16 subackPacketId = (static_cast<quint8>(packet[2]) << 8) | static_cast<quint8>(packet[3]);
                // 检查每个订阅的返回码 (0x00=QoS0, 0x01=QoS1, 0x02=QoS2, 0x80=失败)
                for (int i = 4; i < packet.size(); ++i) {
                    quint8 returnCode = static_cast<quint8>(packet[i]);
                    if (returnCode == 0x80) {
                        qWarning() << "[MqttClient] SUBACK 订阅失败, PacketID:" << subackPacketId << "第" << (i - 3) << "个主题";
                    }
                }
            }
            qDebug() << "[MqttClient] 订阅确认(SUBACK)";
            break;
        }
        case 0xD0: { // PINGRESP
            // 心跳响应，无需处理
            break;
        }
        case 0x40: { // PUBACK (QoS 1 确认)
            if (packet.size() >= 4) {
                quint16 ackPacketId = (static_cast<quint8>(packet[2]) << 8) | static_cast<quint8>(packet[3]);
                handlePuback(ackPacketId);
            }
            break;
        }
        default:
            // 未知包类型，跳过当前包（不清空整个缓冲区）
            qWarning() << "[MqttClient] 未知包类型:" << hex << type << dec
                       << "跳过" << totalLen << "字节";
            // totalLen 已在上面计算，已从 buffer 移除
            break;
        }
    }
}

// ======================== 消息构建 ========================

QJsonObject MqttClient::buildMessageHeader(const QString &dataType)
{
    QJsonObject header;
    header["device_id"] = m_deviceId;
    header["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    header["msg_id"] = generateMsgId();
    header["version"] = "1.0";
    header["data_type"] = dataType;
    return header;
}

QString MqttClient::generateMsgId()
{
    return QString("MSG%1%2")
        .arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"))
        .arg(QString::number(QDateTime::currentMSecsSinceEpoch() % 100000, 10, 5));
}

QString MqttClient::generateCmdId()
{
    return QString("CMD%1%2")
        .arg(QDateTime::currentDateTime().toString("yyyyMMddHHmmss"))
        .arg(QString::number(QDateTime::currentMSecsSinceEpoch() % 100000, 10, 5));
}

// ======================== 指令分发 ========================

void MqttClient::dispatchCommand(const QJsonObject &message)
{
    QString cmdId = message["cmd_id"].toString();
    QString cmdType = message["cmd_type"].toString();
    QString targetDevice = message["target_device"].toString();
    QJsonObject params = message["params"].toObject();

    // 检查目标设备
    if (!targetDevice.isEmpty() && targetDevice != "all" && targetDevice != m_deviceId) {
        qDebug() << "[MqttClient] 指令非本设备目标，忽略:" << cmdId;
        return;
    }

    qDebug() << "[MqttClient] 收到指令:" << cmdType << "ID:" << cmdId;

    // 发送通用信号
    emit commandReceived(cmdId, cmdType, params);

    // 根据指令类型分发处理
    if (cmdType == "goods_query") {
        processGoodsQuery(cmdId, params);
    } else if (cmdType == "checkout") {
        processCheckoutCommand(cmdId, params);
    } else if (cmdType == "config") {
        processConfigCommand(cmdId, params);
    } else if (cmdType == "system") {
        processSystemCommand(cmdId, params);
    } else {
        qWarning() << "[MqttClient] 未知指令类型:" << cmdType;
        publishResponse(cmdId, cmdType, "failed", 4, "不支持的指令类型");
    }
}

void MqttClient::processGoodsQuery(const QString &cmdId, const QJsonObject &params)
{
    emit goodsQueryCommand(cmdId, params);
}

void MqttClient::processCheckoutCommand(const QString &cmdId, const QJsonObject &params)
{
    emit checkoutCommand(cmdId, params);
}

void MqttClient::processConfigCommand(const QString &cmdId, const QJsonObject &params)
{
    QString action = params["action"].toString();

    if (action == "get") {
        QString key = params["config_key"].toString();
        QJsonObject result;
        result["config_key"] = key;
        result["config_value"] = QJsonValue::fromVariant(getConfig(key));
        publishResponse(cmdId, "config", "success", 0, "", result);
    } else if (action == "set") {
        QString key = params["config_key"].toString();
        QVariant value = params["config_value"].toVariant();
        setConfig(key, value);
        publishResponse(cmdId, "config", "success");
    } else if (action == "set_batch") {
        QJsonObject configs = params["configs"].toObject();
        for (auto it = configs.begin(); it != configs.end(); ++it) {
            setConfig(it.key(), it.value().toVariant());
        }
        publishResponse(cmdId, "config", "success");
    } else if (action == "reset") {
        // 重置为默认配置
        m_configs.clear();
        m_configs["heartbeat_interval"] = 30;
        m_configs["env_report_interval"] = 60;
        m_configs["weight_stable_threshold"] = 0.002;
        m_configs["wvdmr_threshold"] = 0.75;
        publishResponse(cmdId, "config", "success");
    }

    emit configCommand(cmdId, params);
}

void MqttClient::processSystemCommand(const QString &cmdId, const QJsonObject &params)
{
    emit systemCommand(cmdId, params);
}

// ======================== 离线缓存 ========================

void MqttClient::cacheMessage(const QString &topic, const QJsonObject &data)
{
    QMutexLocker locker(&m_cacheMutex);

    if (m_cachedMessages.size() >= MAX_CACHED_MESSAGES) {
        m_cachedMessages.dequeue(); // 移除最旧的消息
    }

    CachedMessage msg;
    msg.topic = topic;
    msg.data = data;
    msg.timestamp = QDateTime::currentMSecsSinceEpoch();
    m_cachedMessages.enqueue(msg);

    qDebug() << "[MqttClient] 消息已缓存, 当前缓存数:" << m_cachedMessages.size();
}

void MqttClient::flushCachedMessages()
{
    QMutexLocker locker(&m_cacheMutex);

    if (m_cachedMessages.isEmpty()) return;

    qDebug() << "[MqttClient] 刷发离线缓存消息:" << m_cachedMessages.size() << "条";

    while (!m_cachedMessages.isEmpty()) {
        CachedMessage msg = m_cachedMessages.dequeue();
        QJsonDocument doc(msg.data);
        QByteArray payload = doc.toJson(QJsonDocument::Compact);
        sendPublishPacket(msg.topic, payload, 1);
    }
}

// ======================== 工具函数 ========================

QByteArray MqttClient::buildMqttString(const QString &str)
{
    QByteArray data = str.toUtf8();
    QByteArray result;
    result.append(static_cast<char>((data.size() >> 8) & 0xFF));
    result.append(static_cast<char>(data.size() & 0xFF));
    result.append(data);
    return result;
}

QByteArray MqttClient::encodeRemainingLength(int length)
{
    QByteArray result;
    do {
        quint8 encodedByte = length % 128;
        length /= 128;
        if (length > 0) encodedByte |= 0x80;
        result.append(static_cast<char>(encodedByte));
    } while (length > 0);
    return result;
}
