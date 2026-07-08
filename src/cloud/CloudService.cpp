#include "CloudService.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkRequest>
#include <QDebug>
#include <QProcess>

CloudService::CloudService(QObject *parent)
    : QObject(parent)
{
    m_networkManager = new QNetworkAccessManager(this);
    connect(m_networkManager, &QNetworkAccessManager::finished,
            this, &CloudService::onReplyFinished);

    // 从环境变量读取 API 配置（默认使用 DeepSeek API）
    m_apiUrl = qEnvironmentVariable("SR_CLOUD_API_URL",
                "https://api.deepseek.com/v1/chat/completions");
    m_apiKey = qEnvironmentVariable("SR_CLOUD_API_KEY",
                "sk-65cb4d85c5f444f1985e7ae2878316bc");
    m_model = qEnvironmentVariable("SR_CLOUD_MODEL", "deepseek-chat");

    if (!m_apiKey.isEmpty()) {
        m_connected = true;
        qDebug() << "[CloudService] API 已配置, 模型:" << m_model;
    } else {
        m_connected = false;
        qDebug() << "[CloudService] API 未配置，将使用离线默认建议";
    }
    emit connectionChanged(m_connected);
}

void CloudService::analyzeStoreData(const QJsonObject &dailyData)
{
    QString prompt = "你是一位专业的零售门店运营分析师。请根据以下门店当日经营数据，给出简洁的经营分析和改进建议（中文）：\n\n";

    prompt += "## 当日经营数据\n";
    if (dailyData.contains("sales_amount"))
        prompt += "- 营业额: ¥" + QString::number(dailyData["sales_amount"].toDouble(), 'f', 2) + "\n";
    if (dailyData.contains("order_count"))
        prompt += "- 订单数: " + QString::number(dailyData["order_count"].toInt()) + "\n";
    if (dailyData.contains("alarm_count"))
        prompt += "- 异常告警数: " + QString::number(dailyData["alarm_count"].toInt()) + "\n";
    if (dailyData.contains("top_goods"))
        prompt += "- 热销商品: " + dailyData["top_goods"].toString() + "\n";
    if (dailyData.contains("peak_hour"))
        prompt += "- 客流高峰: " + dailyData["peak_hour"].toString() + "\n";
    if (dailyData.contains("temperature"))
        prompt += "- 环境温度: " + QString::number(dailyData["temperature"].toDouble()) + "℃\n";
    if (dailyData.contains("humidity"))
        prompt += "- 环境湿度: " + QString::number(dailyData["humidity"].toDouble()) + "%\n";

    prompt += "\n请从以下四个维度给出建议（每条50字以内）：\n";
    prompt += "1. 商品补货建议\n2. 定价优化建议\n3. 人力调配建议\n4. 防损风控建议\n";
    prompt += "请严格以JSON格式返回：{\"replenish\":\"...\",\"pricing\":\"...\",\"staffing\":\"...\",\"risk_control\":\"...\"}";

    sendChatRequest(prompt, "advice");
}

void CloudService::requestSalesForecast(const QJsonArray &historyData)
{
    QString prompt = "你是一位零售数据分析师。请根据以下近7天销售数据预测明日销量趋势：\n\n";

    for (int i = 0; i < historyData.size(); ++i) {
        QJsonObject day = historyData[i].toObject();
        prompt += "- " + day["date"].toString() + ": ¥" +
                  QString::number(day["amount"].toDouble(), 'f', 2) + "\n";
    }

    prompt += "\n请返回JSON格式：{\"trend\":\"上升/下降/平稳\",\"forecast_amount\":预测金额,\"reason\":\"原因分析\"}";

    sendChatRequest(prompt, "forecast");
}

void CloudService::requestInventoryAdvice(const QJsonArray &stockData)
{
    QString prompt = "你是一位零售库存管理专家。请根据以下商品库存数据给出补货建议：\n\n";

    for (int i = 0; i < stockData.size(); ++i) {
        QJsonObject item = stockData[i].toObject();
        // 优先使用 stock/quantity 字段，回退到 category 作为分类信息
        QString stockInfo;
        if (item.contains("stock")) {
            stockInfo = QString::number(item["stock"].toDouble(), 'f', 1);
        } else if (item.contains("quantity")) {
            stockInfo = QString::number(item["quantity"].toInt());
        } else {
            stockInfo = item["category"].toString() + "类";
        }
        prompt += "- " + item["name"].toString() +
                  ": 库存" + stockInfo +
                  ", 单价¥" + QString::number(item["price"].toDouble(), 'f', 2) + "\n";
    }

    prompt += "\n请返回JSON格式：{\"urgent\":[急需补货商品],\"normal\":[正常商品],\"reduce\":[可减少商品]}";

    sendChatRequest(prompt, "inventory");
}

void CloudService::requestFullReport(const QJsonObject &storeData)
{
    analyzeStoreData(storeData);
}

QJsonObject CloudService::getDefaultAdvice()
{
    QJsonObject advice;
    advice["replenish"] = "苹果与葡萄当前动销率较高，建议关注库存水平，及时补货以避免断货。";
    advice["pricing"] = "监测到下午时段香蕉识别频次下降，结合环境温湿度数据，可考虑适时促销。";
    advice["staffing"] = "预测傍晚时段将迎客流高峰，建议提前安排增援收银员。";
    advice["risk_control"] = "近期称重异常偶有发生，建议加强收银员规范化操作培训。";
    return advice;
}

void CloudService::sendChatRequest(const QString &prompt, const QString &requestType)
{
    m_pendingRequestType = requestType;

    if (!m_connected || m_apiKey.isEmpty()) {
        qDebug() << "[CloudService] API 未连接，返回默认建议";
        QJsonObject defaultAdvice = getDefaultAdvice();
        emit adviceReceived(defaultAdvice);
        m_lastAdvice = QJsonDocument(defaultAdvice).toJson(QJsonDocument::Compact);
        emit adviceChanged(m_lastAdvice);
        return;
    }

    setLoading(true);

    // 构建 OpenAI 兼容请求
    QJsonObject systemMsg;
    systemMsg["role"] = "system";
    systemMsg["content"] = "你是SmartRetail-AI智能零售系统的运营分析助手，负责分析门店数据并给出专业建议。";

    QJsonObject userMsg;
    userMsg["role"] = "user";
    userMsg["content"] = prompt;

    QJsonArray messages;
    messages.append(systemMsg);
    messages.append(userMsg);

    QJsonObject requestBody;
    requestBody["model"] = m_model;
    requestBody["messages"] = messages;
    requestBody["temperature"] = 0.7;
    requestBody["max_tokens"] = 500;

    QUrl url(m_apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());

    QByteArray jsonData = QJsonDocument(requestBody).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = m_networkManager->post(request, jsonData);

    // 超时兜底：30秒后主动中断请求
    QTimer::singleShot(30000, reply, [reply, this]() {
        if (reply && reply->isRunning()) {
            qDebug() << "[CloudService] 请求超时(30s)，主动中断";
            reply->abort();
        }
    });

    qDebug() << "[CloudService] 已发送" << requestType << "请求";
}

void CloudService::onReplyFinished(QNetworkReply *reply)
{
    setLoading(false);

    if (reply->error() != QNetworkReply::NoError) {
        QString errorMsg = reply->errorString();
        qDebug() << "[CloudService] 请求失败:" << errorMsg;
        emit errorOccurred(errorMsg);

        // 返回默认建议作为兜底
        QJsonObject defaultAdvice = getDefaultAdvice();
        emit adviceReceived(defaultAdvice);
        m_lastAdvice = QJsonDocument(defaultAdvice).toJson(QJsonDocument::Compact);
        emit adviceChanged(m_lastAdvice);

        reply->deleteLater();
        return;
    }

    QByteArray responseData = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(responseData);
    QJsonObject response = doc.object();

    QJsonObject assistantMsg = parseAssistantMessage(response);
    if (!assistantMsg.isEmpty()) {
        QString content = assistantMsg["content"].toString();

        // 尝试解析为 JSON
        QJsonDocument contentDoc = QJsonDocument::fromJson(content.toUtf8());
        if (contentDoc.isObject()) {
            QJsonObject adviceObj = contentDoc.object();
            emit adviceReceived(adviceObj);
            m_lastAdvice = QJsonDocument(adviceObj).toJson(QJsonDocument::Compact);
        } else {
            // 非 JSON 格式，包装为 JSON
            QJsonObject adviceObj;
            adviceObj["text"] = content;
            emit adviceReceived(adviceObj);
            m_lastAdvice = content;
        }
        emit adviceChanged(m_lastAdvice);
        qDebug() << "[CloudService] 收到建议:" << m_lastAdvice.left(100);
    }

    reply->deleteLater();
}

void CloudService::setLoading(bool loading)
{
    if (m_loading != loading) {
        m_loading = loading;
        emit loadingChanged(m_loading);
    }
}

QJsonObject CloudService::parseAssistantMessage(const QJsonObject &response)
{
    QJsonArray choices = response["choices"].toArray();
    if (choices.isEmpty()) return QJsonObject();

    QJsonObject message = choices[0].toObject()["message"].toObject();

    // deepseek-chat 模型使用 content 字段，deepseek-reasoner 使用 reasoning_content
    QString content = message["content"].toString();
    QString reasoning = message["reasoning_content"].toString();

    // 构建兼容的消息对象
    QJsonObject result;
    result["role"] = message["role"].toString();
    result["content"] = !content.isEmpty() ? content : reasoning;
    return result;
}
