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
            // 解析传感器数据为WVDMR得分
            QJsonObject wvdmrScores;
            QJsonDocument sensorDoc = QJsonDocument::fromJson(sensorData.toUtf8());
            if (sensorDoc.isObject()) {
                QJsonObject sensorObj = sensorDoc.object();
                wvdmrScores["weight"] = sensorObj["w"].toDouble();
                wvdmrScores["vision"] = sensorObj["v"].toDouble();
                wvdmrScores["distance"] = sensorObj["d"].toDouble();
                wvdmrScores["motion"] = sensorObj["m"].toDouble();
                wvdmrScores["rfid"] = sensorObj["r"].toDouble();
            }

            bool isFraud = riskScore >= 75.0; // 默认阈值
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
    return m_db->updateAlarmStatus(alarmId, status, operatorId);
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
