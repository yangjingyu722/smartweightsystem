#ifndef CLOUDSERVICE_H
#define CLOUDSERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>

// 云端大模型智能决策服务
// 通过 HTTP REST 调用 DeepSeek API（OpenAI兼容接口），获取经营分析建议
class CloudService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(bool loading READ isLoading NOTIFY loadingChanged)
    Q_PROPERTY(QString lastAdvice READ lastAdvice NOTIFY adviceChanged)

public:
    explicit CloudService(QObject *parent = nullptr);

    bool isConnected() const { return m_connected; }
    bool isLoading() const { return m_loading; }
    QString lastAdvice() const { return m_lastAdvice; }

    // 经营数据分析请求
    Q_INVOKABLE void analyzeStoreData(const QJsonObject &dailyData);

    // 销量预测请求
    Q_INVOKABLE void requestSalesForecast(const QJsonArray &historyData);

    // 补货建议请求
    Q_INVOKABLE void requestInventoryAdvice(const QJsonArray &stockData);

    // 综合运营建议（汇总调用）
    Q_INVOKABLE void requestFullReport(const QJsonObject &storeData);

    // 使用内置建议（离线兜底）
    Q_INVOKABLE QJsonObject getDefaultAdvice();

signals:
    void connectionChanged(bool connected);
    void loadingChanged(bool loading);
    void adviceChanged(const QString &advice);
    void adviceReceived(const QJsonObject &advice);
    void forecastReceived(const QJsonObject &forecast);
    void inventoryAdviceReceived(const QJsonObject &advice);
    void errorOccurred(const QString &error);

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    void sendChatRequest(const QString &prompt, const QString &requestType);
    void setLoading(bool loading);
    QJsonObject parseAssistantMessage(const QJsonObject &response);

    QNetworkAccessManager *m_networkManager = nullptr;
    QString m_apiUrl;
    QString m_apiKey;
    QString m_model;
    bool m_connected = false;
    bool m_loading = false;
    QString m_lastAdvice;
    QString m_pendingRequestType;
};

#endif // CLOUDSERVICE_H
