#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include <QProcess>
#include <QTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>

#include "src/database/DBManager.h"
#include "src/communication/SensorComm.h"
#include "src/communication/VisionComm.h"
#include "src/communication/AntiFraudComm.h"
#include "src/communication/MqttClient.h"
#include "src/business/CheckoutService.h"
#include "src/business/AlarmService.h"
#include "src/business/EnvironmentService.h"
#include "src/business/WarehouseService.h"
#include "src/utils/Logger.h"
#include "src/cloud/CloudService.h"
#include "src/camera/CameraCapture.h"
#include "src/camera/FrameImageProvider.h"

int main(int argc, char *argv[])
{
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));

    QGuiApplication app(argc, argv);
    app.setApplicationName("SmartRetail-AI");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("SmartRetail");

    // 日志初始化（跨平台路径）
    QString logPath = qEnvironmentVariable("SR_LOG_PATH",
        QCoreApplication::applicationDirPath() + "/app.log");
    QDir().mkpath(QFileInfo(logPath).absolutePath());
    Logger::instance()->setLogFile(logPath);
    Logger::info("Main", "SmartRetail-AI 系统启动");

    // ==================== 启动 sensor_daemon (UART→TCP 桥接) ====================
    // sensor_daemon 从串口读取 WS63 称重数据，转换为 TCP 协议供 SensorComm 使用
    QProcess sensorDaemon;
    QString sensorDaemonPath = qEnvironmentVariable("SR_SENSOR_DAEMON",
        QCoreApplication::applicationDirPath() + "/sensor_daemon");
    QString sensorUartDev = qEnvironmentVariable("SR_UART_DEV", "/dev/ttyS4");
    int sensorTcpPort = qEnvironmentVariable("SR_SENSOR_PORT", "12345").toInt();

    if (QFile::exists(sensorDaemonPath)) {
        Logger::info("Main", "启动 sensor_daemon: " + sensorDaemonPath);
        sensorDaemon.start(sensorDaemonPath, {sensorUartDev, QString::number(sensorTcpPort)});
        if (sensorDaemon.waitForStarted(3000)) {
            Logger::info("Main", "sensor_daemon 已启动 (PID:" +
                         QString::number(sensorDaemon.processId()) + ")");
        } else {
            Logger::error("Main", "sensor_daemon 启动失败: " + sensorDaemon.errorString());
        }

        // 崩溃自动重启：每 5 秒检查一次
        QObject::connect(&sensorDaemon, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                         [&sensorDaemon, &sensorDaemonPath, &sensorUartDev, &sensorTcpPort](int exitCode, QProcess::ExitStatus status) {
            if (status == QProcess::CrashExit || exitCode != 0) {
                Logger::warning("Main", "sensor_daemon 异常退出(code:" +
                               QString::number(exitCode) + ")，3秒后重启...");
                QTimer::singleShot(3000, [&sensorDaemon, &sensorDaemonPath, &sensorUartDev, &sensorTcpPort]() {
                    sensorDaemon.start(sensorDaemonPath, {sensorUartDev, QString::number(sensorTcpPort)});
                    Logger::info("Main", "sensor_daemon 已重启");
                });
            }
        });
    } else {
        Logger::warning("Main", "sensor_daemon 未找到: " + sensorDaemonPath +
                        "，传感器功能不可用");
    }

    // 数据库初始化（本地 SQLite）
    DBManager *db = DBManager::instance();
    QString dbPath = qEnvironmentVariable("SR_DB_PATH",
        QCoreApplication::applicationDirPath() + "/smartretail.db");

    if (!db->initDatabase(dbPath)) {
        Logger::error("Main", "数据库连接失败，部分功能不可用");
        // 不退出，允许离线模式运行
    }

    // 通信模块
    SensorComm *sensorComm = new SensorComm(&app);
    VisionComm *visionComm = new VisionComm(&app);
    AntiFraudComm *antiFraudComm = new AntiFraudComm(&app);
    MqttClient *mqttClient = new MqttClient(&app);

    // 设置数据库连接状态（供 MQTT 心跳上报）
    mqttClient->setDatabaseConnected(db->isDatabaseConnected());

    // 摄像头捕获模块
    CameraCapture *cameraCapture = new CameraCapture(&app);
    FrameImageProvider *frameProvider = new FrameImageProvider();
    cameraCapture->setImageProvider(frameProvider);

    // 业务服务
    CheckoutService *checkoutService = new CheckoutService(db, mqttClient, &app);
    AlarmService *alarmService = new AlarmService(db, mqttClient, &app);
    EnvironmentService *envService = new EnvironmentService(db, mqttClient, &app);
    WarehouseService *warehouseService = new WarehouseService(db, &app);
    CloudService *cloudService = new CloudService(&app);

    // 信号连接：传感器 → 称重服务
    QObject::connect(sensorComm, &SensorComm::weightUpdated,
                     checkoutService, [checkoutService](double weight, bool stable) {
        if (stable) checkoutService->updateWeight(weight);
    });

    // 信号连接：传感器 → MQTT（实时重量用于心跳上报）
    QObject::connect(sensorComm, &SensorComm::weightUpdated,
                     mqttClient, [mqttClient](double weight, bool) {
        mqttClient->setCurrentWeight(weight);
    });

    // 信号连接：传感器 → 环境服务
    QObject::connect(sensorComm, &SensorComm::environmentUpdated,
                     envService, [envService](double temp, double humidity) {
        envService->updateData(temp, humidity);
    });

    // 信号连接：视觉识别 → 商品匹配
    QObject::connect(visionComm, &VisionComm::recognitionResult,
                     checkoutService, [checkoutService](const VisionResult &result) {
        if (result.goodsId > 0) {
            checkoutService->setGoodsById(result.goodsId);
        }
    });

    // 信号连接：防损模块 → 告警
    QObject::connect(antiFraudComm, &AntiFraudComm::fraudDetected,
                     alarmService, [alarmService](const FraudResult &result) {
        if (result.isFraud) {
            alarmService->reportAlarm(result.alarmType, result.riskScore,
                                      0.0, result.captureImagePath,
                                      result.rawData, result.description);
        }
    });

    // 信号连接：各模块连接状态 → MQTT心跳上报
    QObject::connect(sensorComm, &SensorComm::connectionChanged,
                     mqttClient, &MqttClient::setSensorConnected);
    QObject::connect(visionComm, &VisionComm::connectionChanged,
                     mqttClient, &MqttClient::setVisionConnected);
    QObject::connect(antiFraudComm, &AntiFraudComm::connectionChanged,
                     mqttClient, &MqttClient::setAntiFraudConnected);

    // 信号连接：结算成功 → 更新MQTT统计数据
    QObject::connect(checkoutService, &CheckoutService::checkoutSuccess,
                     mqttClient, [mqttClient, db](const QString &orderNo, double amount) {
        // 更新本地统计
        int todayOrders = db->getTodayOrderCount();
        double todaySales = db->getTodaySalesAmount();
        int todayAlarms = db->getAlarmCountToday();
        mqttClient->updateStats(todayOrders, todaySales, todayAlarms);
        qDebug() << "[Main] 统计更新: 订单" << todayOrders << "营业额" << todaySales << "告警" << todayAlarms;
    });

    // 信号连接：告警上报 → 更新MQTT统计数据
    QObject::connect(alarmService, &AlarmService::newAlarm,
                     mqttClient, [mqttClient, db](int alarmId, const QString &type, double riskScore) {
        int todayOrders = db->getTodayOrderCount();
        double todaySales = db->getTodaySalesAmount();
        int todayAlarms = db->getAlarmCountToday();
        mqttClient->updateStats(todayOrders, todaySales, todayAlarms);
        qDebug() << "[Main] 告警统计更新: 告警" << todayAlarms;
    });

    // 信号连接：MQTT指令 → 业务处理
    // 商品查询指令
    QObject::connect(mqttClient, &MqttClient::goodsQueryCommand,
                     db, [db, mqttClient](const QString &cmdId, const QJsonObject &params) {
        QString queryType = params["query_type"].toString();
        QJsonObject result;
        QJsonArray goodsList;

        if (queryType == "all") {
            QVariantList allGoods = db->getAllGoods();
            for (const QVariant &v : allGoods) {
                QJsonObject item;
                QVariantMap map = v.toMap();
                item["id"] = map["id"].toInt();
                item["name"] = map["name"].toString();
                item["price"] = map["price"].toDouble();
                item["category"] = map["category"].toString();
                item["unit"] = map["unit"].toString();
                item["barcode"] = map["barcode"].toString();
                item["status"] = map["status"].toInt();
                goodsList.append(item);
            }
        } else if (queryType == "by_id") {
            int goodsId = params["goods_id"].toInt();
            QVariantMap goods = db->getGoodsById(goodsId);
            if (!goods.isEmpty()) {
                QJsonObject item;
                item["id"] = goods["id"].toInt();
                item["name"] = goods["name"].toString();
                item["price"] = goods["price"].toDouble();
                item["category"] = goods["category"].toString();
                item["unit"] = goods["unit"].toString();
                goodsList.append(item);
            }
        } else if (queryType == "by_barcode") {
            QString barcode = params["barcode"].toString();
            QVariantMap goods = db->getGoodsByBarcode(barcode);
            if (!goods.isEmpty()) {
                QJsonObject item;
                item["id"] = goods["id"].toInt();
                item["name"] = goods["name"].toString();
                item["price"] = goods["price"].toDouble();
                goodsList.append(item);
            }
        } else if (queryType == "by_name") {
            QString keyword = params["keyword"].toString();
            QVariantList searchResult = db->searchGoods(keyword);
            for (const QVariant &v : searchResult) {
                QJsonObject item;
                QVariantMap map = v.toMap();
                item["id"] = map["id"].toInt();
                item["name"] = map["name"].toString();
                item["price"] = map["price"].toDouble();
                goodsList.append(item);
            }
        }

        result["total"] = goodsList.size();
        result["goods_list"] = goodsList;
        mqttClient->publishResponse(cmdId, "goods_query", "success", 0, "", result);
        Logger::info("MQTT", "商品查询指令已处理: " + queryType);
    });

    // 远程结算指令
    QObject::connect(mqttClient, &MqttClient::checkoutCommand,
                     checkoutService, [checkoutService, mqttClient](const QString &cmdId, const QJsonObject &params) {
        QString action = params["action"].toString();

        if (action == "checkout") {
            int goodsId = params["goods_id"].toInt();
            if (goodsId > 0) {
                checkoutService->setGoodsById(goodsId);
            }
            double weight = params["weight"].toDouble();
            if (weight > 0) {
                checkoutService->updateWeight(weight);
            }

            int operatorId = params["operator_id"].toInt();
            QString paymentMethod = params["payment_method"].toString();
            QString remark = params["remark"].toString();

            bool success = checkoutService->checkout(operatorId, paymentMethod);

            QJsonObject result;
            if (success) {
                result["goods_name"] = checkoutService->currentGoodsName();
                result["weight"] = checkoutService->currentWeight();
                result["total_amount"] = checkoutService->totalAmount();
                result["payment_method"] = paymentMethod;
                mqttClient->publishResponse(cmdId, "checkout", "success", 0, "", result);
            } else {
                mqttClient->publishResponse(cmdId, "checkout", "failed", 1001, "结算失败");
            }
        } else if (action == "cancel") {
            checkoutService->cancelOrder();
            mqttClient->publishResponse(cmdId, "checkout", "success");
        } else if (action == "reset") {
            checkoutService->reset();
            mqttClient->publishResponse(cmdId, "checkout", "success");
        }

        Logger::info("MQTT", "远程结算指令已处理: " + action);
    });

    // 系统控制指令
    QObject::connect(mqttClient, &MqttClient::systemCommand,
                     mqttClient, [mqttClient, sensorComm](const QString &cmdId, const QJsonObject &params) {
        QString action = params["action"].toString();

        if (action == "tare") {
            bool ok = sensorComm->tareWeight();
            mqttClient->publishResponse(cmdId, "system",
                ok ? "success" : "failed", ok ? 0 : 1401, ok ? "" : "去皮失败");
        } else if (action == "calibrate") {
            bool ok = sensorComm->calibrateWeight();
            mqttClient->publishResponse(cmdId, "system",
                ok ? "success" : "failed", ok ? 0 : 1402, ok ? "" : "校准失败");
        } else if (action == "sync_time") {
            // 时间同步由系统处理，此处仅响应
            mqttClient->publishResponse(cmdId, "system", "success");
        } else if (action == "reboot" || action == "shutdown" || action == "restart_app") {
            mqttClient->publishResponse(cmdId, "system", "success");
            Logger::info("MQTT", "系统控制指令: " + action + "，即将执行...");
            // 延迟执行，确保响应消息发出
            QTimer::singleShot(2000, [action]() {
                if (action == "reboot") {
                    QProcess::startDetached("reboot");
                } else if (action == "shutdown") {
                    QProcess::startDetached("shutdown", {"-h", "now"});
                } else {
                    QCoreApplication::quit();
                }
            });
        } else {
            mqttClient->publishResponse(cmdId, "system", "failed", 4, "不支持的系统操作");
        }

        Logger::info("MQTT", "系统控制指令已处理: " + action);
    });

    // 尝试连接通信模块（失败不影响主程序）
    QString sensorHost = qEnvironmentVariable("SR_SENSOR_HOST", "127.0.0.1");
    int sensorPort = qEnvironmentVariable("SR_SENSOR_PORT", "12345").toInt();
    sensorComm->connectToSensor(sensorHost, sensorPort);

    QString visionHost = qEnvironmentVariable("SR_VISION_HOST", "127.0.0.1");
    int visionPort = qEnvironmentVariable("SR_VISION_PORT", "12346").toInt();
    visionComm->connectToDaemon(visionHost, visionPort);

    QString fraudHost = qEnvironmentVariable("SR_FRAUD_HOST", "127.0.0.1");
    int fraudPort = qEnvironmentVariable("SR_FRAUD_PORT", "12347").toInt();
    antiFraudComm->connectToDaemon(fraudHost, fraudPort);

    // MQTT 连接
    // 使用 EMQX 国内公共节点（与 Web 端保持一致）
    QString mqttHost = qEnvironmentVariable("SR_MQTT_HOST", "broker-cn.emqx.io");
    int mqttPort = qEnvironmentVariable("SR_MQTT_PORT", "1883").toInt();
    mqttClient->connectToBroker(mqttHost, mqttPort);

    // 初始化MQTT统计数据
    if (db->isDatabaseConnected()) {
        int todayOrders = db->getTodayOrderCount();
        double todaySales = db->getTodaySalesAmount();
        int todayAlarms = db->getAlarmCountToday();
        mqttClient->updateStats(todayOrders, todaySales, todayAlarms);
        Logger::info("Main", "初始化统计: 订单" + QString::number(todayOrders) +
                     " 营业额" + QString::number(todaySales) +
                     " 告警" + QString::number(todayAlarms));
    }

    // QML 引擎
    QQmlApplicationEngine engine;

    // 注册图像提供者（摄像头帧）
    engine.addImageProvider(QLatin1String("frame"), frameProvider);

    // 注册到 QML 上下文
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("checkoutService", checkoutService);
    ctx->setContextProperty("alarmService", alarmService);
    ctx->setContextProperty("envService", envService);
    ctx->setContextProperty("sensorComm", sensorComm);
    ctx->setContextProperty("visionComm", visionComm);
    ctx->setContextProperty("antiFraudComm", antiFraudComm);
    ctx->setContextProperty("mqttClient", mqttClient);
    ctx->setContextProperty("warehouseService", warehouseService);
    ctx->setContextProperty("dbManager", db);
    ctx->setContextProperty("cloudService", cloudService);
    ctx->setContextProperty("cameraCapture", cameraCapture);
    ctx->setContextProperty("logger", Logger::instance());

    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
            Logger::error("Main", "QML加载失败");
            QCoreApplication::exit(-1);
        }
    }, Qt::QueuedConnection);
    engine.load(url);

    Logger::info("Main", "SmartRetail-AI 界面加载完成");

    int ret = app.exec();

    // 清理
    Logger::info("Main", "SmartRetail-AI 系统退出");

    // 停止 sensor_daemon
    if (sensorDaemon.state() != QProcess::NotRunning) {
        Logger::info("Main", "停止 sensor_daemon...");
        sensorDaemon.kill();
        sensorDaemon.waitForFinished(3000);
    }

    DBManager::release();
    Logger::release();

    return ret;
}
