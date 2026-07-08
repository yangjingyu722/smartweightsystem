#include "AlarmMonitor.h"
#include "src/communication/SensorComm.h"
#include "src/communication/VisionComm.h"
#include "src/communication/AntiFraudComm.h"
#include "src/business/AlarmService.h"
#include "src/utils/Logger.h"
#include <QDateTime>
#include <QDebug>
#include <QJsonDocument>
#include <algorithm>
#include <cmath>

AlarmMonitor::AlarmMonitor(SensorComm *sensor, VisionComm *vision,
                           AntiFraudComm *antiFraud, AlarmService *alarmService,
                           QObject *parent)
    : QObject(parent)
    , m_sensor(sensor)
    , m_vision(vision)
    , m_antiFraud(antiFraud)
    , m_alarmService(alarmService)
{
    if (!m_alarmService) {
        qWarning() << "[AlarmMonitor] AlarmService 为空，监控功能不可用";
        return;
    }

    // === 重量时序监控 ===
    if (m_sensor) {
        connect(m_sensor, &SensorComm::weightUpdated,
                this, &AlarmMonitor::onWeightUpdated);
        connect(m_sensor, &SensorComm::distanceUpdated,
                this, &AlarmMonitor::onDistanceUpdated);
        connect(m_sensor, &SensorComm::connectionChanged,
                this, &AlarmMonitor::onSensorConnectionChanged);
        m_sensorWasConnected = m_sensor->isConnected();
    }

    // === 手部检测监控 ===
    if (m_vision) {
        connect(m_vision, &VisionComm::resultUpdated,
                this, &AlarmMonitor::onVisionResultUpdated);
        connect(m_vision, &VisionComm::connectionChanged,
                this, &AlarmMonitor::onVisionConnectionChanged);
        m_visionWasConnected = m_vision->isConnected();
        m_wasHandDetected = m_vision->handDetected();
    }

    // === 防损模块连接监控 ===
    if (m_antiFraud) {
        connect(m_antiFraud, &AntiFraudComm::connectionChanged,
                this, &AlarmMonitor::onAntiFraudConnectionChanged);
        m_antiFraudWasConnected = m_antiFraud->isConnected();
    }

    Logger::info("AlarmMonitor", "异常防损监控器已启动");
    m_startupTime = QDateTime::currentMSecsSinceEpoch();
    qDebug() << "[AlarmMonitor] 监控器初始化完成:"
             << "sensor=" << (m_sensor ? "Y" : "N")
             << "vision=" << (m_vision ? "Y" : "N")
             << "antiFraud=" << (m_antiFraud ? "Y" : "N");
}

AlarmMonitor::~AlarmMonitor()
{
    Logger::info("AlarmMonitor", "异常防损监控器已停止");
}

// ======================== 重量时序监控 ========================

void AlarmMonitor::onWeightUpdated(double weight, bool stable)
{
    Q_UNUSED(stable)

    if (!std::isfinite(weight) || weight < 0.0) return;

    qint64 now = QDateTime::currentMSecsSinceEpoch();

    // 添加新样本
    m_weightWindow.append({weight, now});

    // 清理超过 1s 的旧样本
    while (!m_weightWindow.isEmpty() &&
           (now - m_weightWindow.first().timestamp) > WEIGHT_WINDOW_MS) {
        m_weightWindow.removeFirst();
    }

    // 需要至少 2 个样本才能判断
    if (m_weightWindow.size() < 2) return;

    // 计算 1s 窗口内的重量变化范围
    double minW = m_weightWindow.first().weight;
    double maxW = m_weightWindow.first().weight;
    for (const auto &s : m_weightWindow) {
        if (s.weight < minW) minW = s.weight;
        if (s.weight > maxW) maxW = s.weight;
    }
    double range = maxW - minW;

    // 重量变化 < 5g (0.005kg)，认为正常，无告警
    if (range < WEIGHT_CHANGE_THRESHOLD) return;

    // 重量变化 >= 5g，检查是否需要告警（冷却控制）
    if (!checkCooldown(m_lastWeightAlarmTime, WEIGHT_ALARM_COOLDOWN)) return;

    // 判断变化方向：重量减少（可能有人拿走商品）风险更高
    double oldestWeight = m_weightWindow.first().weight;
    double weightChange = weight - oldestWeight;

    m_lastWeightAlarmTime = now;
    reportWeightAnomaly(weight, weightChange);
}

void AlarmMonitor::reportWeightAnomaly(double currentWeight, double weightChange)
{
    if (!m_alarmService) return;

    // 根据变化方向和幅度设置风险分数
    double riskScore = 60.0;
    QString description;

    if (weightChange < 0) {
        // 重量减少：可能有人拿走商品，风险较高
        double absChange = std::abs(weightChange);
        riskScore = std::min(90.0, 60.0 + absChange * 1000.0); // 变化越大风险越高
        description = QString("重量时序异常：1s内重量减少 %1kg (当前 %2kg)，疑似商品被取走")
                          .arg(absChange, 0, 'f', 3).arg(currentWeight, 0, 'f', 3);
    } else {
        // 重量增加：可能放入异物，中等风险
        riskScore = 55.0;
        description = QString("重量时序异常：1s内重量增加 %1kg (当前 %2kg)，疑似放入异物")
                          .arg(weightChange, 0, 'f', 3).arg(currentWeight, 0, 'f', 3);
    }

    QJsonObject sensorData = buildSensorData(riskScore, 0, 0, 0, 0);

    m_alarmService->reportAlarm("weight_anomaly", riskScore,
                                currentWeight, "",
                                QJsonDocument(sensorData).toJson(QJsonDocument::Compact),
                                description);

    Logger::warning("AlarmMonitor", QString("重量时序告警: %1").arg(description));
}

// ======================== 手部检测监控 ========================

void AlarmMonitor::onVisionResultUpdated()
{
    if (!m_vision) return;

    bool handDetected = m_vision->handDetected();

    // 仅在手部检测状态从 false → true 时告警
    if (handDetected && !m_wasHandDetected) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (checkCooldown(m_lastHandAlarmTime, HAND_ALARM_COOLDOWN)) {
            m_lastHandAlarmTime = now;
            reportHandCover();
        }
    }

    m_wasHandDetected = handDetected;
}

void AlarmMonitor::reportHandCover()
{
    if (!m_alarmService) return;

    double riskScore = 85.0;
    QString description = "视觉防损告警：检测到手部遮挡秤盘，请立即移开";

    QJsonObject sensorData = buildSensorData(0, 90.0, 0, 0, 0);

    m_alarmService->reportAlarm("hand_cover", riskScore,
                                0.0, "",
                                QJsonDocument(sensorData).toJson(QJsonDocument::Compact),
                                description);

    Logger::warning("AlarmMonitor", "手部遮挡告警: 检测到手部");
}

// ======================== 模型断连监控 ========================

void AlarmMonitor::onSensorConnectionChanged(bool connected)
{
    if (!connected && m_sensorWasConnected) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        // 启动宽限期内不触发断连告警
        if (now - m_startupTime < STARTUP_GRACE_PERIOD_MS) {
            qDebug() << "[AlarmMonitor] 传感器断连（启动宽限期内，静默）";
        } else if (checkCooldown(m_lastSensorDisconnectAlarmTime, DISCONNECT_ALARM_COOLDOWN)) {
            m_lastSensorDisconnectAlarmTime = now;
            reportModelDisconnect("传感器模块", "sensor_daemon");
        }
    }
    m_sensorWasConnected = connected;
}

void AlarmMonitor::onVisionConnectionChanged(bool connected)
{
    if (!connected && m_visionWasConnected) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        // 启动宽限期内不触发断连告警
        if (now - m_startupTime < STARTUP_GRACE_PERIOD_MS) {
            qDebug() << "[AlarmMonitor] 视觉模块断连（启动宽限期内，静默）";
        } else if (checkCooldown(m_lastVisionDisconnectAlarmTime, DISCONNECT_ALARM_COOLDOWN)) {
            m_lastVisionDisconnectAlarmTime = now;
            reportModelDisconnect("AI视觉模型", "vision_daemon");
        }
    }
    m_visionWasConnected = connected;
    // 断连时重置手部检测状态
    if (!connected) {
        m_wasHandDetected = false;
    }
}

void AlarmMonitor::onAntiFraudConnectionChanged(bool connected)
{
    if (!connected && m_antiFraudWasConnected) {
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        // 启动宽限期内不触发断连告警
        if (now - m_startupTime < STARTUP_GRACE_PERIOD_MS) {
            qDebug() << "[AlarmMonitor] 防损模块断连（启动宽限期内，静默）";
        } else if (checkCooldown(m_lastAntiFraudDisconnectAlarmTime, DISCONNECT_ALARM_COOLDOWN)) {
            m_lastAntiFraudDisconnectAlarmTime = now;
            reportModelDisconnect("防损模型", "antifraud_daemon");
        }
    }
    m_antiFraudWasConnected = connected;
}

void AlarmMonitor::reportModelDisconnect(const QString &moduleName, const QString &moduleId)
{
    if (!m_alarmService) return;

    double riskScore = 70.0;
    QString description = QString("模块断连告警：%1 (%2) 已断开连接，请检查设备运行状态")
                              .arg(moduleName).arg(moduleId);

    QJsonObject sensorData = buildSensorData(0, 0, 0, 0, 0);

    m_alarmService->reportAlarm("model_disconnect", riskScore,
                                0.0, "",
                                QJsonDocument(sensorData).toJson(QJsonDocument::Compact),
                                description);

    Logger::warning("AlarmMonitor", QString("模块断连告警: %1").arg(description));
}

// ======================== 测距异常监控 ========================

void AlarmMonitor::onDistanceUpdated(double distance, bool valid)
{
    if (!valid || distance <= 0.0 || !std::isfinite(distance)) return;

    qint64 now = QDateTime::currentMSecsSinceEpoch();

    // 添加新样本
    m_distanceWindow.append({distance, now});

    // 清理超过 1s 的旧样本
    while (!m_distanceWindow.isEmpty() &&
           (now - m_distanceWindow.first().timestamp) > DISTANCE_WINDOW_MS) {
        m_distanceWindow.removeFirst();
    }

    // 需要至少 2 个样本才能判断
    if (m_distanceWindow.size() < 2) return;

    // 计算 1s 窗口内的距离变化范围
    double minD = m_distanceWindow.first().distance;
    double maxD = m_distanceWindow.first().distance;
    for (const auto &s : m_distanceWindow) {
        if (s.distance < minD) minD = s.distance;
        if (s.distance > maxD) maxD = s.distance;
    }
    double range = maxD - minD;

    // 距离变化 < 50mm，认为正常
    if (range < DISTANCE_CHANGE_THRESHOLD) {
        m_lastValidDistance = distance;
        return;
    }

    // 距离突变 >= 50mm，检查冷却
    if (!checkCooldown(m_lastDistanceAlarmTime, DISTANCE_ALARM_COOLDOWN)) {
        m_lastValidDistance = distance;
        return;
    }

    double change = distance - m_lastValidDistance;
    m_lastDistanceAlarmTime = now;
    m_lastValidDistance = distance;
    reportDistanceAnomaly(distance, change);
}

void AlarmMonitor::reportDistanceAnomaly(double distance, double change)
{
    if (!m_alarmService) return;

    double riskScore = 65.0;
    QString description;

    if (change < 0) {
        // 距离减小：可能有手伸入或物体靠近
        riskScore = 70.0;
        description = QString("测距异常：1s内距离减少 %1mm (当前 %2mm)，疑似手部伸入")
                          .arg(std::abs(change), 0, 'f', 0).arg(distance, 0, 'f', 0);
    } else {
        // 距离增大：物体移除
        riskScore = 60.0;
        description = QString("测距异常：1s内距离增加 %1mm (当前 %2mm)，疑似物体被移除")
                          .arg(change, 0, 'f', 0).arg(distance, 0, 'f', 0);
    }

    QJsonObject sensorData = buildSensorData(0, 0, riskScore, 0, 0);

    m_alarmService->reportAlarm("distance_anomaly", riskScore,
                                0.0, "",
                                QJsonDocument(sensorData).toJson(QJsonDocument::Compact),
                                description);

    Logger::warning("AlarmMonitor", QString("测距异常告警: %1").arg(description));
}

// ======================== 辅助方法 ========================

bool AlarmMonitor::checkCooldown(qint64 lastTime, qint64 cooldownMs) const
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    return (now - lastTime) >= cooldownMs;
}

QJsonObject AlarmMonitor::buildSensorData(double wScore, double vScore,
                                          double dScore, double mScore, double rScore) const
{
    QJsonObject obj;
    obj["weight_score"] = wScore;
    obj["vision_score"] = vScore;
    obj["distance_score"] = dScore;
    obj["motion_score"] = mScore;
    obj["rfid_score"] = rScore;
    return obj;
}
