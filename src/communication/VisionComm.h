#ifndef VISIONCOMM_H
#define VISIONCOMM_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>

// 与 vision_daemon 通信：接收 YOLOv8 商品识别结果
// 通过 TCP 接收 JSON 格式识别结果
struct VisionResult {
    int goodsId = 0;
    QString goodsName;
    double confidence = 0.0;
    QString category;
    bool handDetected = false;
    bool foreignObject = false;
    bool occlusion = false;
    QString captureImagePath;
    QString rawData;
};

Q_DECLARE_METATYPE(VisionResult)

class VisionComm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)

public:
    explicit VisionComm(QObject *parent = nullptr);
    ~VisionComm();

    // 连接到 vision_daemon (TCP)
    bool connectToDaemon(const QString &host, quint16 port);
    void disconnect();
    bool isConnected() const;

    // 发送请求：触发一次识别
    void requestRecognize();

signals:
    void recognitionResult(const VisionResult &result);
    void connectionChanged(bool connected);
    void errorOccurred(const QString &error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onReconnectTimeout();

private:
    void processData(const QByteArray &data);
    VisionResult parseJson(const QByteArray &jsonData);

    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QString m_host;
    quint16 m_port = 0;
    bool m_connected = false;
};

#endif // VISIONCOMM_H
