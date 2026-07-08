#ifndef ALARMMONITOR_H
#define ALARMMONITOR_H

#include <QObject>
#include <QList>
#include <QJsonObject>

class SensorComm;
class VisionComm;
class AntiFraudComm;
class AlarmService;

/**
 * @brief 异常防损监控器
 *
 * 实时监控多个传感器和模块的运行状态，检测异常行为并上报告警。
 *
 * 监控维度：
 * 1. 重量时序：1s 内重量变化 >= 5g 触发告警
 * 2. 手部检测：视觉模块检测到手部遮挡时触发告警
 * 3. 模型断连：传感器/视觉/防损模块断开连接时触发告警
 * 4. 测距异常：ToF 测距数据突变时触发告警
 *
 * 每种告警类型设有独立冷却时间，防止告警风暴。
 */
class AlarmMonitor : public QObject
{
    Q_OBJECT

public:
    explicit AlarmMonitor(SensorComm *sensor, VisionComm *vision,
                          AntiFraudComm *antiFraud, AlarmService *alarmService,
                          QObject *parent = nullptr);
    ~AlarmMonitor();

private slots:
    // 重量数据更新
    void onWeightUpdated(double weight, bool stable);
    // 测距数据更新
    void onDistanceUpdated(double distance, bool valid);
    // 视觉识别结果更新（检测手部）
    void onVisionResultUpdated();
    // 模块连接状态变化
    void onSensorConnectionChanged(bool connected);
    void onVisionConnectionChanged(bool connected);
    void onAntiFraudConnectionChanged(bool connected);

private:
    // === 重量时序监控 ===
    struct WeightSample {
        double weight;       // 重量 (kg)
        qint64 timestamp;    // 时间戳 (ms)
    };
    QList<WeightSample> m_weightWindow;
    static constexpr double WEIGHT_CHANGE_THRESHOLD = 0.020;  // 20g = 0.020kg (考虑传感器噪声)
    static constexpr qint64 WEIGHT_WINDOW_MS = 1000;          // 1s 时间窗口

    // === 测距监控 ===
    struct DistanceSample {
        double distance;     // 距离 (mm)
        qint64 timestamp;    // 时间戳 (ms)
    };
    QList<DistanceSample> m_distanceWindow;
    static constexpr double DISTANCE_CHANGE_THRESHOLD = 50.0; // 50mm 突变阈值
    static constexpr qint64 DISTANCE_WINDOW_MS = 1000;        // 1s 时间窗口
    double m_lastValidDistance = 0.0;

    // === 告警冷却控制 ===
    qint64 m_lastWeightAlarmTime = 0;
    qint64 m_lastHandAlarmTime = 0;
    qint64 m_lastSensorDisconnectAlarmTime = 0;
    qint64 m_lastVisionDisconnectAlarmTime = 0;
    qint64 m_lastAntiFraudDisconnectAlarmTime = 0;
    qint64 m_lastDistanceAlarmTime = 0;

    static constexpr qint64 WEIGHT_ALARM_COOLDOWN = 3000;     // 重量告警冷却 3s
    static constexpr qint64 HAND_ALARM_COOLDOWN = 5000;       // 手部告警冷却 5s
    static constexpr qint64 DISCONNECT_ALARM_COOLDOWN = 60000; // 断连告警冷却 60s（避免频繁告警）
    static constexpr qint64 DISTANCE_ALARM_COOLDOWN = 3000;   // 测距告警冷却 3s

    // 启动宽限期：系统启动后 30 秒内不触发模块断连告警
    // 因为 daemon 进程需要时间初始化，期间连接失败是正常的
    static constexpr qint64 STARTUP_GRACE_PERIOD_MS = 30000;
    qint64 m_startupTime = 0;  // AlarmMonitor 创建时间

    // === 状态跟踪 ===
    bool m_wasHandDetected = false;
    bool m_sensorWasConnected = false;
    bool m_visionWasConnected = false;
    bool m_antiFraudWasConnected = false;

    // === 模块引用 ===
    SensorComm *m_sensor = nullptr;
    VisionComm *m_vision = nullptr;
    AntiFraudComm *m_antiFraud = nullptr;
    AlarmService *m_alarmService = nullptr;

    // === 内部方法 ===
    bool checkCooldown(qint64 lastTime, qint64 cooldownMs) const;
    void reportWeightAnomaly(double currentWeight, double weightChange);
    void reportHandCover();
    void reportModelDisconnect(const QString &moduleName, const QString &moduleId);
    void reportDistanceAnomaly(double distance, double change);

    QJsonObject buildSensorData(double wScore, double vScore,
                                double dScore, double mScore, double rScore) const;
};

#endif // ALARMMONITOR_H
