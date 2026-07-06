#ifndef VISIONCOMM_H
#define VISIONCOMM_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QVariantList>
#include <QImage>

struct VisionResult {
    int goodsId = 0;
    QString goodsName;
    QString goodsNameCn;
    double confidence = 0.0;
    QString category;
    bool handDetected = false;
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
    Q_PROPERTY(QString category READ category NOTIFY resultUpdated)
    Q_PROPERTY(QVariantList boundingBoxes READ boundingBoxes NOTIFY resultUpdated)

public:
    explicit VisionComm(QObject *parent = nullptr);
    ~VisionComm();

    bool connectToDaemon(const QString &host, quint16 port);
    void disconnect();
    bool isConnected() const { return m_connected; }

    Q_INVOKABLE void sendFrame(const QImage &frame);

    QString goodsName() const { return m_lastResult.goodsName; }
    QString goodsNameCn() const { return m_lastResult.goodsNameCn; }
    double confidence() const { return m_lastResult.confidence; }
    bool handDetected() const { return m_lastResult.handDetected; }
    bool hasDetection() const;
    QString category() const { return m_lastResult.category; }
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

private:
    void processBuffer();
    VisionResult parseJson(const QByteArray &jsonData);

    QTcpSocket *m_socket = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QTimer *m_responseTimer = nullptr;
    QString m_host;
    quint16 m_port = 12346;
    bool m_connected = false;
    bool m_waitingResponse = false;
    QByteArray m_recvBuffer;
    VisionResult m_lastResult;
};

#endif
