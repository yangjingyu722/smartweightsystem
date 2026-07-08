#ifndef SENSORCOMM_H
#define SENSORCOMM_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>

// 与 sensor_daemon 通信：接收 WS63 下位机称重数据
// 通过 TCP 连接 sensor_daemon，协议: AA 55 + TYPE + LEN + DATA + CRC
class SensorComm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(double currentWeight READ currentWeight NOTIFY weightChanged)
    Q_PROPERTY(double currentTemp READ currentTemp NOTIFY environmentUpdated)
    Q_PROPERTY(double currentHumidity READ currentHumidity NOTIFY environmentUpdated)
    Q_PROPERTY(double currentDistance READ currentDistance NOTIFY distanceUpdated)
    Q_PROPERTY(bool weightStable READ weightStable NOTIFY weightStabilityChanged)

public:
    explicit SensorComm(QObject *parent = nullptr);
    ~SensorComm();

    // 连接到 sensor_daemon (TCP)
    bool connectToSensor(const QString &host, quint16 port);
    void disconnect();
    bool isConnected() const;

    double currentWeight() const { return m_currentWeight; }
    double currentTemp() const { return m_currentTemp; }
    double currentHumidity() const { return m_currentHumidity; }
    double currentDistance() const { return m_currentDistance; }
    bool weightStable() const { return m_weightStable; }

    // 发送控制命令到下位机
    Q_INVOKABLE bool sendCommand(quint8 cmdType, const QByteArray &data = QByteArray());
    Q_INVOKABLE bool tareWeight();      // 去皮
    Q_INVOKABLE bool calibrateWeight(); // 校准

signals:
    void weightUpdated(double weight, bool stable);
    void weightChanged();  // Q_PROPERTY currentWeight 的 NOTIFY 信号
    void weightStabilityChanged(bool stable);
    void distanceUpdated(double distance_mm, bool valid);
    void environmentUpdated(double temp, double humidity);
    void connectionChanged(bool connected);
    void rawDataReceived(const QByteArray &data);
    void errorOccurred(const QString &error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onReconnectTimeout();

private:
    bool parseFrame(const QByteArray &frame);
    quint16 calculateCRC(const QByteArray &data);

    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QByteArray m_buffer;

    QString m_host;
    quint16 m_port = 0;
    double m_currentWeight = 0.0;
    double m_currentTemp = 0.0;
    double m_currentHumidity = 0.0;
    double m_currentDistance = 0.0;    // 测距 (mm), 0 = 无效
    bool m_connected = false;

    // 优化：节流机制相关变量
    qint64 m_lastWeightUpdateTime = 0;
    qint64 m_weightUpdateInterval = 100; // 100ms节流间隔(10Hz UI更新)，与构造函数一致
    bool m_weightStable = false;         // 当前重量是否稳定

    // 日志节流：帧计数器
    quint32 m_weightFrameCount = 0;
    quint32 m_distanceFrameCount = 0;
    double m_weightStableThreshold = 0.001; // 1g稳定性阈值
    QList<double> m_weightHistory; // 滑动窗口稳定性检测
    int m_stabilityWindowSize = 5;   // 稳定性窗口大小

    // 帧协议常量
    static constexpr quint8 FRAME_HEADER_1 = 0xAA;
    static constexpr quint8 FRAME_HEADER_2 = 0x55;
    static constexpr quint8 CMD_WEIGHT_DATA = 0x01;
    static constexpr quint8 CMD_ENV_DATA = 0x02;
    static constexpr quint8 CMD_DISTANCE_DATA = 0x03;
    static constexpr quint8 CMD_TARE = 0x10;
    static constexpr quint8 CMD_CALIBRATE = 0x11;
};

#endif // SENSORCOMM_H
