#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QJsonObject>
#include <QJsonArray>
#include <QQueue>
#include <QMutex>

// MQTT 云端通信客户端（基于 QTcpSocket 手动实现 MQTT 3.1.1 协议）
// 支持数据上报（交易/告警/环境/心跳）和指令下发（查询/结算/配置/系统）
class MqttClient : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString brokerHost READ brokerHost WRITE setBrokerHost NOTIFY brokerChanged)
    Q_PROPERTY(int todayOrders READ todayOrders NOTIFY statsUpdated)
    Q_PROPERTY(double todaySales READ todaySales NOTIFY statsUpdated)
    Q_PROPERTY(int todayAlarms READ todayAlarms NOTIFY statsUpdated)

public:
    explicit MqttClient(QObject *parent = nullptr);
    ~MqttClient();

    // ======================== 连接管理 ========================
    bool connectToBroker(const QString &host, quint16 port = 1883,
                         const QString &clientId = QString(),
                         const QString &username = QString(),
                         const QString &password = QString());
    void disconnectFromBroker();
    bool isConnected() const;

    QString brokerHost() const { return m_brokerHost; }
    void setBrokerHost(const QString &host);
    QString deviceId() const { return m_deviceId; }

    // ======================== 连接状态设置（供外部模块调用） ========================
    Q_INVOKABLE void setSensorConnected(bool connected);
    Q_INVOKABLE void setVisionConnected(bool connected);
    Q_INVOKABLE void setAntiFraudConnected(bool connected);
    Q_INVOKABLE void setDatabaseConnected(bool connected);
    Q_INVOKABLE void setCurrentWeight(double weight);
    Q_INVOKABLE void setCurrentDistance(double distance_mm);

    // ======================== 数据上报 ========================

    // 交易数据上报
    bool publishTransaction(const QJsonObject &data);
    bool publishTransaction(const QString &orderNo, int goodsId, const QString &goodsName,
                            double weight, double unitPrice, double totalAmount,
                            const QString &paymentMethod, int operatorId,
                            const QString &operatorName = "", bool aiRecognized = false,
                            double aiConfidence = 0.0, int durationMs = 0,
                            int quantity = 1, const QString &unit = "kg",
                            const QString &category = "");

    // 告警数据上报
    bool publishAlarm(const QJsonObject &data);
    bool publishAlarm(int alarmId, const QString &alarmType, double riskScore,
                      double weightData, const QString &captureImg,
                      const QString &description, const QJsonObject &wvdmrScores,
                      bool isFraud, int status = 0);

    // 环境数据上报
    bool publishEnvironment(double temperature, double humidity,
                            const QString &sensorStatus = "normal");

    // 设备心跳上报
    bool publishHeartbeat(const QString &status = "online");

    // 指令响应上报
    bool publishResponse(const QString &cmdId, const QString &cmdType,
                         const QString &status, int errorCode = 0,
                         const QString &errorMsg = "",
                         const QJsonObject &result = QJsonObject());

    // 商品数据同步上报 (Qt端 → Web端)
    bool publishGoodsSync(const QString &action, int goodsId, const QString &name,
                          double price, const QString &category, const QString &unit,
                          const QString &barcode);

    // 批量历史数据同步上报 (Qt端 → Web端，首次连接或Web请求时触发)
    bool publishBulkSync(const QJsonArray &orders, const QJsonArray &alarms);
    bool publishOrderSync(const QJsonObject &orderData);
    bool publishAlarmSync(const QJsonObject &alarmData);

    // 自定义主题上报（默认 QoS 1，环境/心跳应传 QoS 0）
    bool publishCustom(const QString &topic, const QJsonObject &data, quint8 qos = 1);

    // ======================== 指令订阅 ========================

    // 订阅所有指令主题
    bool subscribeAllCommands();

    // 订阅单个主题
    bool subscribeTopic(const QString &topic, quint8 qos = 1);

    // ======================== 统计数据 ========================

    int todayOrders() const { return m_todayOrders; }
    double todaySales() const { return m_todaySales; }
    int todayAlarms() const { return m_todayAlarms; }

    // 更新统计数据（供外部调用）
    void updateStats(int orders, double sales, int alarms);

    // ======================== 配置管理 ========================

    // 获取配置值
    Q_INVOKABLE QVariant getConfig(const QString &key, const QVariant &defaultValue = QVariant()) const;

    // 设置配置值
    Q_INVOKABLE void setConfig(const QString &key, const QVariant &value);

signals:
    void connectionChanged(bool connected);
    void brokerChanged(const QString &host);
    void statsUpdated();

    // 数据上报信号
    void transactionReported(const QString &orderNo);
    void alarmReported(int alarmId);
    void environmentReported(double temp, double humidity);
    void heartbeatReported();

    // 指令接收信号
    void commandReceived(const QString &cmdId, const QString &cmdType, const QJsonObject &params);
    void goodsQueryCommand(const QString &cmdId, const QJsonObject &params);
    void goodsSyncCommand(const QString &cmdId, const QJsonObject &params);
    void checkoutCommand(const QString &cmdId, const QJsonObject &params);
    void configCommand(const QString &cmdId, const QJsonObject &params);
    void systemCommand(const QString &cmdId, const QJsonObject &params);

    // 错误信号
    void errorOccurred(const QString &error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onReconnectTimeout();
    void onPingTimeout();
    void onPubackTimeout();

private:
    // MQTT 3.1.1 协议实现
    void sendConnectPacket();
    void sendPublishPacket(const QString &topic, const QByteArray &payload, quint8 qos = 0);
    void sendSubscribePacket(const QString &topic, quint8 qos);
    void sendPingReq();
    void processData();

    QByteArray buildMqttString(const QString &str);
    QByteArray encodeRemainingLength(int length);

    // PUBACK 处理
    void handlePuback(quint16 packetId);

    // 消息构建
    QJsonObject buildMessageHeader(const QString &dataType);
    QString generateMsgId();
    QString generateCmdId();

    // QoS 1 待确认消息
    struct PendingAck {
        QString topic;
        QByteArray payload;
        qint64 sentTime;
    };
    QMap<quint16, PendingAck> m_pendingAcks;
    quint16 m_nextPacketId = 0;

    // 缓冲区上限
    static constexpr int MAX_BUFFER_SIZE = 1048576; // 1MB

    // PUBACK 超时重传
    static constexpr int PUBACK_TIMEOUT_MS = 5000;     // 5秒超时
    static constexpr int PUBACK_MAX_RETRIES = 3;       // 最大重试次数
    QMap<quint16, int> m_pubackRetryCount;             // 重试计数

    // 实际连接状态（供心跳上报使用）
    bool m_sensorConnected = false;
    bool m_visionConnected = false;
    bool m_antiFraudConnected = false;
    bool m_dbConnected = false;
    double m_currentWeight = 0.0;
    double m_currentDistance = 0.0;   // 测距 (mm)

    // 重连退避
    int m_reconnectAttempts = 0;
    static constexpr int RECONNECT_MAX_INTERVAL_MS = 30000; // 最大30秒

    // PINGRESP 超时检测
    qint64 m_lastPingReqTime = 0;      // 上次发送 PINGREQ 的时间
    qint64 m_lastPingRespTime = 0;     // 上次收到 PINGRESP 的时间
    static constexpr int PINGRESP_TIMEOUT_MS = 90000;  // 90秒无响应则判定连接已死

    // 指令分发
    void dispatchCommand(const QJsonObject &message);
    void processGoodsQuery(const QString &cmdId, const QJsonObject &params);
    void processGoodsSync(const QString &cmdId, const QJsonObject &params);
    void processCheckoutCommand(const QString &cmdId, const QJsonObject &params);
    void processConfigCommand(const QString &cmdId, const QJsonObject &params);
    void processSystemCommand(const QString &cmdId, const QJsonObject &params);

    // 离线缓存
    void cacheMessage(const QString &topic, const QJsonObject &data);
    void flushCachedMessages();

    // 成员变量
    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QTimer *m_pingTimer = nullptr;  // 优化：合并心跳和其他定期任务到此定时器
    QTimer *m_pubackTimer = nullptr;
    QString m_brokerHost;
    quint16 m_brokerPort = 1883;
    QString m_clientId;
    QString m_username;
    QString m_password;
    bool m_connected = false;
    bool m_intentionalDisconnect = false;  // 标记是否为主动断开（避免触发重连）
    QByteArray m_rxBuffer;

    // 优化：任务计数器，用于在ping定时器中调度不同任务
    int m_taskCounter = 0;

    // MQTT Keep Alive（秒），与 Broker 协商的心跳间隔
    static constexpr int MQTT_KEEP_ALIVE_SEC = 90;  // 90秒，对不稳定网络更宽容

    // 设备信息
    QString m_deviceId;
    int m_todayOrders = 0;
    double m_todaySales = 0.0;
    int m_todayAlarms = 0;

    // 配置
    QMap<QString, QVariant> m_configs;

    // 离线消息缓存
    struct CachedMessage {
        QString topic;
        QJsonObject data;
        qint64 timestamp;
    };
    QQueue<CachedMessage> m_cachedMessages;
    QMutex m_cacheMutex;
    static const int MAX_CACHED_MESSAGES = 1000;

    // 缓存的 IP 地址（避免每次心跳都遍历网络接口）
    QString m_cachedIpAddress;
    qint64 m_lastIpUpdateTime = 0;
    void updateCachedIpAddress();

    // MQTT主题常量
    static constexpr const char* TOPIC_TRANSACTION = "/store/data";
    static constexpr const char* TOPIC_ALARM = "/store/alarm";
    static constexpr const char* TOPIC_ENVIRONMENT = "/store/environment";
    static constexpr const char* TOPIC_HEARTBEAT = "/store/heartbeat";
    static constexpr const char* TOPIC_RESPONSE = "/store/response";
    static constexpr const char* TOPIC_CMD = "/store/cmd";
    static constexpr const char* TOPIC_GOODS_SYNC = "/store/goods_sync";
    static constexpr const char* TOPIC_BULK_SYNC = "/store/bulk_sync";
    static constexpr const char* TOPIC_CMD_GOODS = "/store/cmd/goods";
    static constexpr const char* TOPIC_CMD_CHECKOUT = "/store/cmd/checkout";
    static constexpr const char* TOPIC_CMD_CONFIG = "/store/cmd/config";
    static constexpr const char* TOPIC_CMD_SYSTEM = "/store/cmd/system";
};

#endif // MQTTCLIENT_H
