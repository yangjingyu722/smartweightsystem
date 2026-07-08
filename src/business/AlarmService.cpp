#include "AlarmService.h"
#include "src/database/DBManager.h"
#include "src/communication/MqttClient.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QDebug>

AlarmService::AlarmService(DBManager *db, MqttClient *mqtt, QObject *parent)
    : QObject(parent), m_db(db), m_mqtt(mqtt) {}

int AlarmService::reportAlarm(const QString &alarmType, double riskScore,
                              double weightData, const QString &captureImg,
                              const QString &sensorData, const QString &description)
{
    if (!m_db) return -1;

    int alarmId = m_db->insertAlarm(alarmType, riskScore, weightData,
                                    captureImg, sensorData, description);
    if (alarmId > 0) {
        emit newAlarm(alarmId, alarmType, riskScore);
        emit alarmCountChanged();

        // MQTT上报告警（使用新的详细上报方法）
        if (m_mqtt) {
            QJsonObject wvdmrScores;
            QJsonDocument sensorDoc = QJsonDocument::fromJson(sensorData.toUtf8());
            if (sensorDoc.isObject()) {
                QJsonObject sensorObj = sensorDoc.object();
                wvdmrScores["weight_score"] = sensorObj["weight_score"].toDouble(0.0);
                wvdmrScores["vision_score"] = sensorObj["vision_score"].toDouble(0.0);
                wvdmrScores["distance_score"] = sensorObj["distance_score"].toDouble(0.0);
                wvdmrScores["motion_score"] = sensorObj["motion_score"].toDouble(0.0);
                wvdmrScores["rfid_score"] = sensorObj["rfid_score"].toDouble(0.0);
            }

            bool isFraud = riskScore >= 75.0;
            m_mqtt->publishAlarm(alarmId, alarmType, riskScore, weightData,
                                 captureImg, description, wvdmrScores, isFraud, 0);
        }

        qDebug() << "[AlarmService] 新告警:" << alarmType << "风险:" << riskScore;
    }
    return alarmId;
}

bool AlarmService::handleAlarm(int alarmId, int status, int operatorId)
{
    if (!m_db) return false;
    bool ok = m_db->updateAlarmStatus(alarmId, status, operatorId);

    // MQTT 同步告警状态到 Web 端
    // 使用标准 header+payload 格式，包含 device_id 供 Web 端构造 alarm_uuid 查找
    if (ok && m_mqtt && m_mqtt->isConnected()) {
        QJsonObject header;
        header["device_id"] = m_mqtt->deviceId();
        header["data_type"] = QStringLiteral("alarm_status");
        header["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        QJsonObject payload;
        payload["alarm_id"] = alarmId;       // Qt 本地 SQLite ID
        payload["status"] = status;
        payload["operator_id"] = operatorId;
        payload["action"] = "status_update";
        header["payload"] = payload;
        m_mqtt->publishCustom("/store/alarm_status", header, 1);
        qDebug() << "[AlarmService] 告警状态已同步到Web: id=" << alarmId << "status=" << status;
    }

    return ok;
}

QVariantList AlarmService::getTodayAlarms()
{
    if (!m_db) return {};
    return m_db->getAlarmsByDate(QDate::currentDate());
}

QVariantList AlarmService::getRecentAlarms(int count)
{
    if (!m_db) return {};
    return m_db->getRecentAlarms(count);
}

QVariantList AlarmService::getAlarmsByType(const QString &type)
{
    if (!m_db) return {};
    return m_db->getAlarmsByType(type);
}

int AlarmService::todayAlarmCount()
{
    if (!m_db) return 0;
    return m_db->getAlarmCountToday();
}
