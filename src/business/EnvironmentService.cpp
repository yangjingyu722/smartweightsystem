#include "EnvironmentService.h"
#include "src/database/DBManager.h"
#include "src/communication/MqttClient.h"
#include <QDebug>

EnvironmentService::EnvironmentService(DBManager *db, MqttClient *mqtt, QObject *parent)
    : QObject(parent), m_db(db), m_mqtt(mqtt),
      m_lastSaveTime(QDateTime::currentDateTime().addSecs(-61)),
      m_lastMqttReportTime(QDateTime::currentDateTime().addSecs(-61)) {}

void EnvironmentService::setMqttClient(MqttClient *mqtt)
{
    m_mqtt = mqtt;
}

void EnvironmentService::updateData(double temp, double humidity)
{
    m_temperature = temp;
    m_humidity = humidity;
    emit dataUpdated(temp, humidity);

    // 每60秒写入一次数据库，避免频繁写入
    if (m_lastSaveTime.secsTo(QDateTime::currentDateTime()) >= 60) {
        if (m_db) {
            m_db->insertEnvironment(temp, humidity);
        }
        m_lastSaveTime = QDateTime::currentDateTime();
    }

    // 每60秒通过MQTT上报一次环境数据
    if (m_mqtt && m_lastMqttReportTime.secsTo(QDateTime::currentDateTime()) >= 60) {
        QString sensorStatus = "normal";
        if (temp > 35.0 || temp < 0.0) sensorStatus = "warning";
        if (humidity > 90.0 || humidity < 20.0) sensorStatus = "warning";

        m_mqtt->publishEnvironment(temp, humidity, sensorStatus);
        m_lastMqttReportTime = QDateTime::currentDateTime();
    }
}

QVariantMap EnvironmentService::getLatest()
{
    if (!m_db) return {};
    return m_db->getLatestEnvironment();
}

QVariantList EnvironmentService::getTodayData()
{
    if (!m_db) return {};
    return m_db->getEnvironmentByDate(QDate::currentDate());
}
