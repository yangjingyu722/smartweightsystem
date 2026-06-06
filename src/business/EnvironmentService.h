#ifndef ENVIRONMENTSERVICE_H
#define ENVIRONMENTSERVICE_H

#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <QVariantMap>
#include <QVariantList>

class DBManager;
class MqttClient;

// 环境监测服务：温湿度数据采集、存储与MQTT上报
class EnvironmentService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double temperature READ temperature NOTIFY dataUpdated)
    Q_PROPERTY(double humidity READ humidity NOTIFY dataUpdated)

public:
    explicit EnvironmentService(DBManager *db, MqttClient *mqtt = nullptr, QObject *parent = nullptr);

    void updateData(double temp, double humidity);
    double temperature() const { return m_temperature; }
    double humidity() const { return m_humidity; }

    // 设置MQTT客户端（延迟绑定）
    void setMqttClient(MqttClient *mqtt);

    Q_INVOKABLE QVariantMap getLatest();
    Q_INVOKABLE QVariantList getTodayData();

signals:
    void dataUpdated(double temp, double humidity);

private:
    DBManager *m_db = nullptr;
    MqttClient *m_mqtt = nullptr;
    double m_temperature = 0.0;
    double m_humidity = 0.0;
    QDateTime m_lastSaveTime;
    QDateTime m_lastMqttReportTime;
};

#endif // ENVIRONMENTSERVICE_H
