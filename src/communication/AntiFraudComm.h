#ifndef ANTIFRAUDCOMM_H
#define ANTIFRAUDCOMM_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>

// 与 anti_fraud_daemon 通信：接收 WVDMR 多模态融合防损决策结果
struct FraudResult {
    double riskScore = 0.0;        // 综合风险分数 0~100
    QString alarmType;             // 异常类型
    double weightScore = 0.0;      // W维度
    double visionScore = 0.0;      // V维度
    double distanceScore = 0.0;    // D维度
    double motionScore = 0.0;      // M维度
    double rfidScore = 0.0;        // R维度
    bool isFraud = false;
    QString description;
    QString captureImagePath;
    QString rawData;
};

Q_DECLARE_METATYPE(FraudResult)

class AntiFraudComm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(double riskScore READ riskScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(double weightScore READ weightScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(double visionScore READ visionScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(double distanceScore READ distanceScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(double motionScore READ motionScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(double rfidScore READ rfidScore NOTIFY wvdmrUpdated)
    Q_PROPERTY(bool isFraud READ isFraud NOTIFY wvdmrUpdated)
    Q_PROPERTY(QString lastAlarmType READ lastAlarmType NOTIFY wvdmrUpdated)

public:
    explicit AntiFraudComm(QObject *parent = nullptr);
    ~AntiFraudComm();

    bool connectToDaemon(const QString &host, quint16 port);
    void disconnect();
    bool isConnected() const;

    // WVDMR 各维度得分（供 QML 绑定）
    double riskScore() const { return m_riskScore; }
    double weightScore() const { return m_weightScore; }
    double visionScore() const { return m_visionScore; }
    double distanceScore() const { return m_distanceScore; }
    double motionScore() const { return m_motionScore; }
    double rfidScore() const { return m_rfidScore; }
    bool isFraud() const { return m_isFraud; }
    QString lastAlarmType() const { return m_lastAlarmType; }

signals:
    void fraudDetected(const FraudResult &result);
    void connectionChanged(bool connected);
    void wvdmrUpdated();
    void errorOccurred(const QString &error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onReconnectTimeout();

private:
    FraudResult parseJson(const QByteArray &jsonData);

    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QString m_host;
    quint16 m_port = 0;
    bool m_connected = false;

    // WVDMR 状态缓存
    double m_riskScore = 0.0;
    double m_weightScore = 0.0;
    double m_visionScore = 0.0;
    double m_distanceScore = 0.0;
    double m_motionScore = 0.0;
    double m_rfidScore = 0.0;
    bool m_isFraud = false;
    QString m_lastAlarmType;
};

#endif // ANTIFRAUDCOMM_H
