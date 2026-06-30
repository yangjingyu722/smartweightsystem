#ifndef VISIONCOMM_H
#define VISIONCOMM_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QVariantList>
#include <QImage>

// 与 vision_daemon 通信：接收 YOLOv8 商品识别结果
// 通过 TCP 发送 JPEG 帧，接收长度前缀 JSON 识别结果
struct VisionResult {
    int goodsId = 0;
    QString goodsName;
    QString goodsNameCn;
    double confidence = 0.0;
    QString category;
    bool handDetected = false;
    bool foreignObject = false;
    bool occlusion = false;
    QString captureImagePath;
    QString rawData;
    QVariantList boundingBoxes;
};

Q_DECLARE_METATYPE(VisionResult)

class VisionComm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString goodsName READ goodsName NOTIFY resultUpdated)
    Q_PROPERTY(QString goodsNameCn READ goodsNameCn NOTIFY resultUpdated)
    Q_PROPERTY(double confidence READ confidence NOTIFY resultUpdated)
    Q_PROPERTY(bool handDetected READ handDetected NOTIFY resultUpdated)
    Q_PROPERTY(bool hasDetection READ hasDetection NOTIFY resultUpdated)
    Q_PROPERTY(QVariantList boundingBoxes READ boundingBoxes NOTIFY resultUpdated)

public:
    explicit VisionComm(QObject *parent = nullptr);
    ~VisionComm();

    // 连接到 vision_daemon (TCP)
    bool connectToDaemon(const QString &host, quint16 port);
    void disconnect();
    bool isConnected() const;

    // 发送一帧到 vision_daemon 进行推理
    Q_INVOKABLE void sendFrame(const QImage &frame);

    QString goodsName() const { return m_lastResult.goodsName; }
    QString goodsNameCn() const { return m_lastResult.goodsNameCn; }
    double confidence() const { return m_lastResult.confidence; }
    bool handDetected() const { return m_lastResult.handDetected; }
    bool hasDetection() const;
    QVariantList boundingBoxes() const { return m_lastResult.boundingBoxes; }

signals:
    void recognitionResult(const VisionResult &result);
    void connectionChanged(bool connected);
    void errorOccurred(const QString &error);
    void resultUpdated();

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError error);
    void onReconnectTimeout();

private:
    void processData(const QByteArray &data);
    VisionResult parseJson(const QByteArray &jsonData);
    void resetResult();

    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QString m_host;
    quint16 m_port = 0;
    bool m_connected = false;
    bool m_waitingResponse = false;
    QByteArray m_recvBuffer;
    VisionResult m_lastResult;
};

#endif // VISIONCOMM_H
