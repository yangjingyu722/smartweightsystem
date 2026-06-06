#ifndef ALARMSERVICE_H
#define ALARMSERVICE_H

#include <QObject>
#include <QVariantList>

class DBManager;
class MqttClient;

// 告警业务服务：接收防损结果、存储告警、MQTT上报
class AlarmService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int todayAlarmCount READ todayAlarmCount NOTIFY alarmCountChanged)

public:
    explicit AlarmService(DBManager *db, MqttClient *mqtt, QObject *parent = nullptr);

    // 处理防损告警
    Q_INVOKABLE int reportAlarm(const QString &alarmType, double riskScore,
                                double weightData, const QString &captureImg,
                                const QString &sensorData, const QString &description);

    // 处理告警状态
    Q_INVOKABLE bool handleAlarm(int alarmId, int status, int operatorId = 0);

    // 查询
    Q_INVOKABLE QVariantList getTodayAlarms();
    Q_INVOKABLE QVariantList getRecentAlarms(int count = 50);
    Q_INVOKABLE QVariantList getAlarmsByType(const QString &type);
    int todayAlarmCount();

signals:
    void newAlarm(int alarmId, const QString &type, double riskScore);
    void alarmCountChanged();

private:
    DBManager *m_db = nullptr;
    MqttClient *m_mqtt = nullptr;
};

#endif // ALARMSERVICE_H
