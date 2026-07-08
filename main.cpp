#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include <QProcess>
#include <QTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>
#include <QThread>

#include "src/database/DBManager.h"
#include "src/database/AsyncDbReader.h"
#include "src/database/DbSignalProxy.h"
#include "src/communication/SensorComm.h"
#include "src/communication/VisionComm.h"
#include "src/communication/AntiFraudComm.h"
#include "src/communication/MqttClient.h"
#include "src/business/CheckoutService.h"
#include "src/business/AlarmService.h"
#include "src/business/AlarmMonitor.h"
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
    QString sensorUartDev = qEnvironmentVariable("SR_UART_DEV", "/dev/ttyS10");
    int sensorTcpPort = qEnvironmentVariable("SR_SENSOR_PORT", "12345").toInt();

    if (QFile::exists(sensorDaemonPath)) {
        Logger::info("Main", "启动 sensor_daemon: " + sensorDaemonPath + " 串口=" + sensorUartDev + " 端口=" + QString::number(sensorTcpPort));
        sensorDaemon.start(sensorDaemonPath, {sensorUartDev, QString::number(sensorTcpPort)});
        // 异步启动，不阻塞主线程
        QObject::connect(&sensorDaemon, &QProcess::started, []() {
            Logger::info("Main", "sensor_daemon 已启动");
        });
        QObject::connect(&sensorDaemon, QOverload<QProcess::ProcessError>::of(&QProcess::errorOccurred),
                         [](QProcess::ProcessError error) {
            Logger::error("Main", "sensor_daemon 启动失败: " + QString::number(error));
        });

        // 转发 sensor_daemon 的 stdout/stderr 到 Logger（之前丢失了所有 daemon 日志）
        QObject::connect(&sensorDaemon, &QProcess::readyReadStandardOutput, [&sensorDaemon]() {
            QByteArray data = sensorDaemon.readAllStandardOutput();
            QString output = QString::fromLocal8Bit(data).trimmed();
            if (!output.isEmpty()) {
                Logger::info("sensor_daemon", output);
            }
        });
        QObject::connect(&sensorDaemon, &QProcess::readyReadStandardError, [&sensorDaemon]() {
            QByteArray data = sensorDaemon.readAllStandardError();
            QString output = QString::fromLocal8Bit(data).trimmed();
            if (!output.isEmpty()) {
                Logger::error("sensor_daemon", output);
            }
        });

        // 崩溃自动重启：每 5 秒检查一次
        QObject::connect(&sensorDaemon, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                         [&sensorDaemon, &sensorDaemonPath, &sensorUartDev, &sensorTcpPort](int exitCode, QProcess::ExitStatus status) {
            if (status == QProcess::CrashExit || exitCode != 0) {
                Logger::warning("Main", QString("sensor_daemon 异常退出(code=%1 status=%2)，3秒后重启...").arg(exitCode).arg(status));
                QTimer::singleShot(3000, [&sensorDaemon, &sensorDaemonPath, &sensorUartDev, &sensorTcpPort]() {
                    sensorDaemon.start(sensorDaemonPath, {sensorUartDev, QString::number(sensorTcpPort)});
                    Logger::info("Main", "sensor_daemon 已重启");
                });
            }
        });
    } else {
        Logger::warning("Main", "sensor_daemon 未找到: " + sensorDaemonPath +
                        "，传感器功能不可用。请先编译 sensor_daemon.c 并放置到该路径");
    }

    // ==================== 启动 vision_daemon (AI 视觉识别) ====================
    QProcess visionDaemon;
    QString visionDaemonScript = qEnvironmentVariable("SR_VISION_DAEMON");
    if (visionDaemonScript.isEmpty()) {
        // 按优先级搜索 vision_daemon.py：编译时源码目录 > 可执行文件目录 > 当前工作目录
        QStringList scriptCandidates = {
#ifdef SR_SOURCE_DIR
            QString(SR_SOURCE_DIR) + "/vision_daemon.py",
#endif
            QCoreApplication::applicationDirPath() + "/vision_daemon.py",
            QCoreApplication::applicationDirPath() + "/../vision_daemon.py",
            QDir::currentPath() + "/vision_daemon.py",
            QDir::currentPath() + "/../vision_daemon.py"
        };

        for (const QString &candidate : scriptCandidates) {
            QString absPath = QFileInfo(candidate).absoluteFilePath();
            if (QFile::exists(absPath)) {
                visionDaemonScript = absPath;
                break;
            }
        }
    }

    if (QFile::exists(visionDaemonScript)) {
        Logger::info("Main", "找到 vision_daemon.py: " + visionDaemonScript);
        // 自动查找 Python 解释器
        QString pythonBin = qEnvironmentVariable("SR_PYTHON_BIN");
        if (pythonBin.isEmpty()) {
            // 依次尝试 python3、python、py（Windows Launcher）
            QStringList pythonCandidates = {
#ifdef Q_OS_LINUX
                "python3", "python"
#else
                "python", "python3", "py"
#endif
            };
            for (const QString &candidate : pythonCandidates) {
                QProcess testProc;
                testProc.start(candidate, {"--version"});
                testProc.waitForFinished(3000);
                if (testProc.exitCode() == 0) {
                    pythonBin = candidate;
                    break;
                }
            }
            if (pythonBin.isEmpty()) {
                Logger::error("Main", "未找到 Python 解释器，vision_daemon 无法启动");
            }
        }

        if (!pythonBin.isEmpty()) {
            Logger::info("Main", "启动 vision_daemon: " + visionDaemonScript +
                         "，解释器: " + pythonBin);
            visionDaemon.setWorkingDirectory(QFileInfo(visionDaemonScript).absolutePath());
            visionDaemon.start(pythonBin, {visionDaemonScript, "--port", "12346", "--http-port", "8089"});
            // 异步启动，不阻塞主线程
            QObject::connect(&visionDaemon, &QProcess::started, []() {
                Logger::info("Main", "vision_daemon 已启动");
            });
            // 捕获 vision_daemon 的输出日志（Python print 输出到这里）
            QObject::connect(&visionDaemon, &QProcess::readyReadStandardOutput, [&visionDaemon]() {
                QString output = QString::fromUtf8(visionDaemon.readAllStandardOutput()).trimmed();
                if (!output.isEmpty())
                    Logger::info("VisionDaemon", output);
            });
            QObject::connect(&visionDaemon, &QProcess::readyReadStandardError, [&visionDaemon]() {
                QString output = QString::fromUtf8(visionDaemon.readAllStandardError()).trimmed();
                if (!output.isEmpty())
                    Logger::warning("VisionDaemon", output);
            });
            // 崩溃自动重启
            QObject::connect(&visionDaemon, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                             [&visionDaemon, &visionDaemonScript, pythonBin](int exitCode, QProcess::ExitStatus status) {
                if (status == QProcess::CrashExit || exitCode != 0) {
                    // 读取残留的错误输出（Python 异常 traceback）
                    QString stderrOutput = QString::fromUtf8(visionDaemon.readAllStandardError()).trimmed();
                    QString stdoutOutput = QString::fromUtf8(visionDaemon.readAllStandardOutput()).trimmed();
                    Logger::warning("Main", QString("vision_daemon 异常退出 (code=%1, status=%2)，3秒后重启...")
                                    .arg(exitCode).arg((int)status));
                    if (!stderrOutput.isEmpty())
                        Logger::warning("VisionDaemon", "stderr: " + stderrOutput);
                    if (!stdoutOutput.isEmpty())
                        Logger::warning("VisionDaemon", "stdout: " + stdoutOutput);
                    QTimer::singleShot(3000, [&visionDaemon, &visionDaemonScript, pythonBin]() {
                        visionDaemon.setWorkingDirectory(QFileInfo(visionDaemonScript).absolutePath());
                        visionDaemon.start(pythonBin, {visionDaemonScript, "--port", "12346", "--http-port", "8089"});
                    });
                }
            });
        }
    } else {
        Logger::warning("Main", "vision_daemon.py 未找到，视觉识别功能不可用"
                        "\n  搜索路径:"
                        "\n    - SR_VISION_DAEMON 环境变量: " + visionDaemonScript +
                        "\n    - 可执行文件目录: " + QCoreApplication::applicationDirPath() +
                        "\n    - 当前工作目录: " + QDir::currentPath());
    }

    // ==================== 启动 antifraud_daemon (WVDMR 多模态防损) ====================
    QProcess antiFraudDaemon;
    QString antiFraudDaemonScript = qEnvironmentVariable("SR_ANTIFRAUD_DAEMON");
    if (antiFraudDaemonScript.isEmpty()) {
        // 按优先级搜索 antifraud_daemon.py
        QStringList fraudScriptCandidates = {
#ifdef SR_SOURCE_DIR
            QString(SR_SOURCE_DIR) + "/antifraud_daemon.py",
#endif
            QCoreApplication::applicationDirPath() + "/antifraud_daemon.py",
            QCoreApplication::applicationDirPath() + "/../antifraud_daemon.py",
            QDir::currentPath() + "/antifraud_daemon.py",
            QDir::currentPath() + "/../antifraud_daemon.py"
        };

        for (const QString &candidate : fraudScriptCandidates) {
            QString absPath = QFileInfo(candidate).absoluteFilePath();
            if (QFile::exists(absPath)) {
                antiFraudDaemonScript = absPath;
                break;
            }
        }
    }

    if (QFile::exists(antiFraudDaemonScript)) {
        Logger::info("Main", "找到 antifraud_daemon.py: " + antiFraudDaemonScript);
        // 复用已查找的 Python 解释器
        QString fraudPythonBin = qEnvironmentVariable("SR_PYTHON_BIN");
        if (fraudPythonBin.isEmpty()) {
            QStringList pythonCandidates = {
#ifdef Q_OS_LINUX
                "python3", "python"
#else
                "python", "python3", "py"
#endif
            };
            for (const QString &candidate : pythonCandidates) {
                QProcess testProc;
                testProc.start(candidate, {"--version"});
                testProc.waitForFinished(3000);
                if (testProc.exitCode() == 0) {
                    fraudPythonBin = candidate;
                    break;
                }
            }
        }

        if (!fraudPythonBin.isEmpty()) {
            int fraudPort = qEnvironmentVariable("SR_FRAUD_PORT", "12347").toInt();
            Logger::info("Main", "启动 antifraud_daemon: " + antiFraudDaemonScript +
                         " 端口=" + QString::number(fraudPort) +
                         " 解释器: " + fraudPythonBin);
            antiFraudDaemon.setWorkingDirectory(QFileInfo(antiFraudDaemonScript).absolutePath());
            antiFraudDaemon.start(fraudPythonBin, {antiFraudDaemonScript, "--port", QString::number(fraudPort)});

            QObject::connect(&antiFraudDaemon, &QProcess::started, []() {
                Logger::info("Main", "antifraud_daemon 已启动");
            });
            QObject::connect(&antiFraudDaemon, &QProcess::readyReadStandardOutput, [&antiFraudDaemon]() {
                QString output = QString::fromUtf8(antiFraudDaemon.readAllStandardOutput()).trimmed();
                if (!output.isEmpty())
                    Logger::info("AntiFraudDaemon", output);
            });
            QObject::connect(&antiFraudDaemon, &QProcess::readyReadStandardError, [&antiFraudDaemon]() {
                QString output = QString::fromUtf8(antiFraudDaemon.readAllStandardError()).trimmed();
                if (!output.isEmpty())
                    Logger::warning("AntiFraudDaemon", output);
            });
            // 崩溃自动重启
            QObject::connect(&antiFraudDaemon, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                             [&antiFraudDaemon, &antiFraudDaemonScript, fraudPythonBin](int exitCode, QProcess::ExitStatus status) {
                if (status == QProcess::CrashExit || exitCode != 0) {
                    QString stderrOutput = QString::fromUtf8(antiFraudDaemon.readAllStandardError()).trimmed();
                    Logger::warning("Main", QString("antifraud_daemon 异常退出 (code=%1, status=%2)，3秒后重启...")
                                    .arg(exitCode).arg((int)status));
                    if (!stderrOutput.isEmpty())
                        Logger::warning("AntiFraudDaemon", "stderr: " + stderrOutput);
                    int port = qEnvironmentVariable("SR_FRAUD_PORT", "12347").toInt();
                    QTimer::singleShot(3000, [&antiFraudDaemon, &antiFraudDaemonScript, fraudPythonBin, port]() {
                        antiFraudDaemon.setWorkingDirectory(QFileInfo(antiFraudDaemonScript).absolutePath());
                        antiFraudDaemon.start(fraudPythonBin, {antiFraudDaemonScript, "--port", QString::number(port)});
                    });
                }
            });
        }
    } else {
        Logger::warning("Main", "antifraud_daemon.py 未找到，WVDMR 防损功能不可用"
                        "\n  搜索路径:" + antiFraudDaemonScript);
    }

    // 数据库初始化（本地 SQLite）
    DBManager *db = DBManager::instance();
    QString dbPath = qEnvironmentVariable("SR_DB_PATH",
        QCoreApplication::applicationDirPath() + "/smartretail.db");

    if (!db->initDatabase(dbPath)) {
        Logger::error("Main", "数据库连接失败，部分功能不可用");
        // 不退出，允许离线模式运行
    }

    // ==================== 异步数据库读取器（后台线程） ====================
    // 将耗时的统计查询、历史记录加载等操作移到后台线程，避免阻塞 UI
    QThread *asyncDbThread = new QThread(&app);
    asyncDbThread->setObjectName("AsyncDbThread");
    AsyncDbReader *asyncDbReader = new AsyncDbReader(dbPath);
    asyncDbReader->moveToThread(asyncDbThread);
    QObject::connect(asyncDbThread, &QThread::started, asyncDbReader, &AsyncDbReader::initialize);
    asyncDbThread->start();
    Logger::info("Main", "异步数据库读取器已启动（后台线程）");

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

    QTimer *visionTimer = new QTimer(&app);
    visionTimer->setInterval(200);
    QObject::connect(visionTimer, &QTimer::timeout, [cameraCapture, visionComm]() {
        if (!visionComm->isConnected()) return;
        QImage frame = cameraCapture->currentFrame();
        if (frame.isNull()) return;
        if (frame.width() > 512) {
            // 优化：使用 FastTransformation 替代 SmoothTransformation
            // 在实时视觉推理场景中，平滑缩放带来的质量提升可忽略，但CPU开销减少约50%
            frame = frame.scaled(512, 384, Qt::KeepAspectRatio, Qt::FastTransformation);
        }
        visionComm->sendFrame(frame);
    });
    visionTimer->start();

    // 业务服务
    CheckoutService *checkoutService = new CheckoutService(db, mqttClient, &app);
    AlarmService *alarmService = new AlarmService(db, mqttClient, &app);
    EnvironmentService *envService = new EnvironmentService(db, mqttClient, &app);
    WarehouseService *warehouseService = new WarehouseService(db, mqttClient, &app);
    CloudService *cloudService = new CloudService(&app);

    // 异常防损监控器：监控重量时序、手部检测、模型断连、测距异常
    AlarmMonitor *alarmMonitor = new AlarmMonitor(sensorComm, visionComm,
                                                   antiFraudComm, alarmService, &app);

    // 信号连接：传感器 → 称重服务（实时更新重量，不再等待稳定）
    // 重量数据始终传递给 CheckoutService，用于实时显示重量和价格
    QObject::connect(sensorComm, &SensorComm::weightUpdated,
                     checkoutService, [checkoutService](double weight, bool stable) {
        checkoutService->updateWeight(weight);
        // 稳定性状态变化时打印日志
        static bool lastStable = false;
        if (stable != lastStable) {
            Logger::info("SensorComm", QString("[称重] 重量=%1kg stable=%2")
                          .arg(weight, 0, 'f', 3).arg(stable ? "Y" : "N"));
            lastStable = stable;
        }
    });

    // 信号连接：传感器 → MQTT（实时重量用于心跳上报）
    QObject::connect(sensorComm, &SensorComm::weightUpdated,
                     mqttClient, [mqttClient](double weight, bool stable) {
        mqttClient->setCurrentWeight(weight);
    });

    // 信号连接：传感器 → MQTT（实时距离用于心跳上报）
    QObject::connect(sensorComm, &SensorComm::distanceUpdated,
                     mqttClient, [mqttClient](double distance, bool valid) {
        if (valid) {
            mqttClient->setCurrentDistance(distance);
        }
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
            checkoutService->setGoodsById(result.goodsId, true, result.confidence);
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

    // 信号连接：结算成功 → 异步更新MQTT统计数据（避免阻塞 UI）
    QObject::connect(checkoutService, &CheckoutService::checkoutSuccess,
                     mqttClient, [asyncDbReader](const QString &, double) {
        // 通过后台线程异步刷新统计，避免阻塞 UI
        QMetaObject::invokeMethod(asyncDbReader, "refreshStats", Qt::QueuedConnection);
        qDebug() << "[Main] 结算成功，已触发异步统计刷新";
    });

    // 信号连接：告警上报 → 异步更新MQTT统计数据（避免阻塞 UI）
    QObject::connect(alarmService, &AlarmService::newAlarm,
                     mqttClient, [asyncDbReader](int, const QString &, double) {
        // 通过后台线程异步刷新统计
        QMetaObject::invokeMethod(asyncDbReader, "refreshStats", Qt::QueuedConnection);
        qDebug() << "[Main] 告警上报，已触发异步统计刷新";
    });

    // 信号连接：异步统计结果 → 更新 MQTT 数据
    QObject::connect(asyncDbReader, &AsyncDbReader::statsResult,
                     mqttClient, [mqttClient](int orders, double sales, int alarms) {
        mqttClient->updateStats(orders, sales, alarms);
        qDebug() << "[Main] 异步统计更新: 订单" << orders << "营业额" << sales << "告警" << alarms;
    });

    // 信号连接：MQTT指令 → 业务处理
    // 商品查询指令
    QObject::connect(mqttClient, &MqttClient::goodsQueryCommand,
                     db, [db, mqttClient](const QString &cmdId, const QJsonObject &params) {
        QString queryType = params["query_type"].toString();
        QJsonObject result;
        QJsonArray goodsList;

        auto fillGoodsItem = [](QJsonObject &item, const QVariantMap &goods) {
            item["id"] = goods["id"].toInt();
            item["name"] = goods["name"].toString();
            item["price"] = goods["price"].toDouble();
            item["category"] = goods["category"].toString();
            item["unit"] = goods["unit"].toString();
            item["barcode"] = goods["barcode"].toString();
            item["status"] = goods["status"].toInt();
        };

        if (queryType == "all") {
            QVariantList allGoods = db->getAllGoods();
            for (const QVariant &v : allGoods) {
                QJsonObject item;
                fillGoodsItem(item, v.toMap());
                goodsList.append(item);
            }
        } else if (queryType == "by_id") {
            QJsonValue val = params["goods_id"];
            int goodsId = val.isString() ? val.toString().toInt() : val.toDouble();
            QVariantMap goods = db->getGoodsById(goodsId);
            if (!goods.isEmpty()) {
                QJsonObject item;
                fillGoodsItem(item, goods);
                goodsList.append(item);
            }
        } else if (queryType == "by_barcode") {
            QString barcode = params["barcode"].toString();
            QVariantMap goods = db->getGoodsByBarcode(barcode);
            if (!goods.isEmpty()) {
                QJsonObject item;
                fillGoodsItem(item, goods);
                goodsList.append(item);
            }
        } else if (queryType == "by_name") {
            QString keyword = params["keyword"].toString();
            QVariantList searchResult = db->searchGoods(keyword);
            for (const QVariant &v : searchResult) {
                QJsonObject item;
                fillGoodsItem(item, v.toMap());
                goodsList.append(item);
            }
        }

        result["total"] = goodsList.size();
        result["goods_list"] = goodsList;
        mqttClient->publishResponse(cmdId, "goods_query", "success", 0, "", result);
        Logger::info("MQTT", "商品查询指令已处理: " + queryType);
    });

    // 商品同步指令（Web端 → Qt端：新增/修改/删除商品）
    QObject::connect(mqttClient, &MqttClient::goodsSyncCommand,
                     warehouseService, [warehouseService, mqttClient](const QString &cmdId, const QJsonObject &params) {
        warehouseService->handleGoodsSync(cmdId, params);
    });
    // 商品同步结果 → 响应 Web 端
    QObject::connect(warehouseService, &WarehouseService::goodsSyncResult,
                     mqttClient, [mqttClient](const QString &cmdId, bool success, const QString &message) {
        QJsonObject result;
        result["message"] = message;
        mqttClient->publishResponse(cmdId, "goods_sync", success ? "success" : "failed",
                                    success ? 0 : 2001, success ? "" : message, result);
        Logger::info("MQTT", "商品同步指令已处理: " + message);
    });

    // 通用指令处理：sync_request (Web端请求 Qt 端全量同步数据) 和 alarm_status_sync (Web端告警状态变更)
    QObject::connect(mqttClient, &MqttClient::commandReceived,
                     mqttClient, [db, mqttClient](const QString &cmdId, const QString &cmdType, const QJsonObject &params) {
        if (cmdType == "sync_request") {
            // Web 端请求全量同步，上传本地最近7天数据
            Logger::info("MQTT", "收到 Web 端全量同步请求");
            if (!db->isDatabaseConnected()) {
                mqttClient->publishResponse(cmdId, "sync_request", "failed", 3001, "数据库未连接");
                return;
            }
            QVariantList orders = db->getRecentOrdersForSync(7);
            QVariantList alarms = db->getRecentAlarmsForSync(7);

            QJsonArray ordersArr, alarmsArr;
            for (const QVariant &v : orders) {
                QVariantMap o = v.toMap();
                QJsonObject obj;
                obj["order_no"] = o["order_no"].toString();
                obj["goods_id"] = o["goods_id"].toInt();
                obj["goods_name"] = o["goods_name"].toString();
                obj["weight"] = o["weight"].toDouble();
                obj["unit_price"] = o["unit_price"].toDouble();
                obj["total_amount"] = o["total_amount"].toDouble();
                obj["quantity"] = o["quantity"].toInt();
                obj["unit"] = o["unit"].toString();
                obj["payment_method"] = o["payment_method"].toString();
                obj["operator_id"] = o["operator_id"].toInt();
                obj["created_at"] = o["created_at"].toString();
                ordersArr.append(obj);
            }
            for (const QVariant &v : alarms) {
                QVariantMap a = v.toMap();
                QJsonObject obj;
                obj["alarm_type"] = a["alarm_type"].toString();
                obj["risk_score"] = a["risk_score"].toDouble();
                obj["weight_data"] = a["weight_data"].toDouble();
                obj["capture_img"] = a["capture_img"].toString();
                obj["sensor_data"] = a["sensor_data"].toString();
                obj["description"] = a["description"].toString();
                obj["status"] = a["status"].toInt();
                obj["created_at"] = a["created_at"].toString();
                alarmsArr.append(obj);
            }
            mqttClient->publishBulkSync(ordersArr, alarmsArr);
            QJsonObject result;
            result["order_count"] = ordersArr.size();
            result["alarm_count"] = alarmsArr.size();
            mqttClient->publishResponse(cmdId, "sync_request", "success", 0, "", result);
            Logger::info("MQTT", QString("全量同步完成: %1 条订单, %2 条告警")
                         .arg(ordersArr.size()).arg(alarmsArr.size()));
        } else if (cmdType == "alarm_status_sync") {
            // Web 端告警状态变更同步到本地
            int alarmId = params["alarm_id"].toInt();
            int status = params["status"].toInt();
            if (alarmId > 0 && db->isDatabaseConnected()) {
                bool ok = db->updateAlarmStatus(alarmId, status, 1);
                Logger::info("MQTT", QString("告警状态同步←Web: id=%1 status=%2 %3")
                             .arg(alarmId).arg(status).arg(ok ? "成功" : "失败"));
                mqttClient->publishResponse(cmdId, "alarm_status_sync",
                    ok ? "success" : "failed", ok ? 0 : 3002, ok ? "" : "告警状态更新失败");
            }
        }
    });

    QObject::connect(mqttClient, &MqttClient::checkoutCommand,
                     checkoutService, [checkoutService, mqttClient](const QString &cmdId, const QJsonObject &params) {
        QString action = params["action"].toString();

        if (action == "checkout") {
            QJsonValue gidVal = params["goods_id"];
            int goodsId = gidVal.isString() ? gidVal.toString().toInt() : gidVal.toDouble();
            if (goodsId > 0) {
                checkoutService->setGoodsById(goodsId);
            }
            double weight = params["weight"].toDouble();
            if (weight > 0) {
                checkoutService->updateWeight(weight);
            }

            QJsonValue opVal = params["operator_id"];
            int operatorId = opVal.isString() ? opVal.toString().toInt() : opVal.toDouble();
            QString paymentMethod = params["payment_method"].toString();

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

    // 信号连接：MQTT连接成功 → 批量上传本地历史数据到 Web 端
    QObject::connect(mqttClient, &MqttClient::connectionChanged,
                     mqttClient, [db, mqttClient](bool connected) {
        if (!connected) return;
        // 延迟 2 秒后执行批量同步，确保订阅完成
        QTimer::singleShot(2000, [db, mqttClient]() {
            if (!db->isDatabaseConnected() || !mqttClient->isConnected()) return;

            QVariantList orders = db->getRecentOrdersForSync(7);
            QVariantList alarms = db->getRecentAlarmsForSync(7);

            QJsonArray ordersArr, alarmsArr;
            for (const QVariant &v : orders) {
                QVariantMap o = v.toMap();
                QJsonObject obj;
                obj["order_no"] = o["order_no"].toString();
                obj["goods_id"] = o["goods_id"].toInt();
                obj["goods_name"] = o["goods_name"].toString();
                obj["weight"] = o["weight"].toDouble();
                obj["unit_price"] = o["unit_price"].toDouble();
                obj["total_amount"] = o["total_amount"].toDouble();
                obj["quantity"] = o["quantity"].toInt();
                obj["unit"] = o["unit"].toString();
                obj["payment_method"] = o["payment_method"].toString();
                obj["operator_id"] = o["operator_id"].toInt();
                obj["created_at"] = o["created_at"].toString();
                ordersArr.append(obj);
            }
            for (const QVariant &v : alarms) {
                QVariantMap a = v.toMap();
                QJsonObject obj;
                obj["alarm_type"] = a["alarm_type"].toString();
                obj["risk_score"] = a["risk_score"].toDouble();
                obj["weight_data"] = a["weight_data"].toDouble();
                obj["capture_img"] = a["capture_img"].toString();
                obj["sensor_data"] = a["sensor_data"].toString();
                obj["description"] = a["description"].toString();
                obj["status"] = a["status"].toInt();
                obj["created_at"] = a["created_at"].toString();
                alarmsArr.append(obj);
            }

            if (ordersArr.size() > 0 || alarmsArr.size() > 0) {
                mqttClient->publishBulkSync(ordersArr, alarmsArr);
                Logger::info("Main", QString("批量同步: 上传 %1 条订单, %2 条告警到 Web 端")
                             .arg(ordersArr.size()).arg(alarmsArr.size()));
            }
        });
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
                    QProcess::startDetached("reboot", QStringList());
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
    // 注意：sensor_daemon 刚启动需要时间打开串口和监听 TCP，延迟 3 秒再连接
    // SensorComm 内置 3 秒重连定时器，即使首次连接失败也会自动重试
    QString sensorHost = qEnvironmentVariable("SR_SENSOR_HOST", "127.0.0.1");
    int sensorPort = qEnvironmentVariable("SR_SENSOR_PORT", "12345").toInt();
    QTimer::singleShot(3000, [sensorComm, sensorHost, sensorPort]() {
        Logger::info("Main", QString("连接 sensor_daemon %1:%2 ...").arg(sensorHost).arg(sensorPort));
        sensorComm->connectToSensor(sensorHost, sensorPort);
    });

    QString visionHost = qEnvironmentVariable("SR_VISION_HOST", "127.0.0.1");
    int visionPort = qEnvironmentVariable("SR_VISION_PORT", "12346").toInt();
    visionComm->connectToDaemon(visionHost, visionPort);

    QString fraudHost = qEnvironmentVariable("SR_FRAUD_HOST", "127.0.0.1");
    int fraudPort = qEnvironmentVariable("SR_FRAUD_PORT", "12347").toInt();
    antiFraudComm->connectToDaemon(fraudHost, fraudPort);

    // MQTT 连接
    // 使用多 Broker 回退策略：优先本地 Mosquitto → EMQX 国内 → EMQX 全球
    // 同一台电脑上 Qt 和 Web 通信推荐使用本地 Mosquitto (127.0.0.1:1883)
    QString mqttHost = qEnvironmentVariable("SR_MQTT_HOST", "127.0.0.1");
    int mqttPort = qEnvironmentVariable("SR_MQTT_PORT", "1883").toInt();

    // 尝试连接配置的 Broker，如果5秒内连不上则尝试备选 Broker
    QTimer::singleShot(0, [mqttClient, mqttHost, mqttPort]() {
        QStringList brokerList = {
            mqttHost + ":" + QString::number(mqttPort),
            "127.0.0.1:1883",
            "broker-cn.emqx.io:1883",
            "broker.emqx.io:1883"
        };
        // 去重
        brokerList.removeDuplicates();

        Logger::info("Main", "MQTT Broker 回退列表: " + brokerList.join(" -> "));

        // 先尝试第一个 Broker
        QStringList parts0 = brokerList[0].split(":");
        if (parts0.size() >= 2) {
            Logger::info("Main", QString("尝试连接 MQTT Broker %1:%2 (1/%3)")
                         .arg(parts0[0]).arg(parts0[1].toUShort()).arg(brokerList.size()));
            mqttClient->connectToBroker(parts0[0], parts0[1].toUShort());
        }

        // 依次为后续 Broker 设置超时检查
        for (int i = 1; i < brokerList.size(); i++) {
            QTimer::singleShot(i * 5000, [mqttClient, brokerList, i]() {
                if (mqttClient->isConnected()) return;

                Logger::warning("Main", QString("MQTT Broker %1 连接超时，尝试 %2")
                                .arg(brokerList[i-1]).arg(brokerList[i]));
                QStringList parts = brokerList[i].split(":");
                if (parts.size() >= 2) {
                    Logger::info("Main", QString("尝试连接 MQTT Broker %1:%2 (%3/%4)")
                                 .arg(parts[0]).arg(parts[1].toUShort()).arg(i + 1).arg(brokerList.size()));
                    mqttClient->connectToBroker(parts[0], parts[1].toUShort());
                }
            });
        }
    });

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
    // 使用 DbSignalProxy 代理，避免跨线程访问问题
    DbSignalProxy *dbProxy = new DbSignalProxy(asyncDbReader, &app);
    ctx->setContextProperty("asyncDbReader", dbProxy);
    ctx->setContextProperty("cloudService", cloudService);
    ctx->setContextProperty("cameraCapture", cameraCapture);
    ctx->setContextProperty("logger", Logger::instance());

    // 异步数据库读取器 → WarehouseService 异步加载商品
    QObject::connect(asyncDbReader, &AsyncDbReader::allGoodsResult,
                     warehouseService, [warehouseService](const QVariantList &goods) {
        warehouseService->setGoodsFromAsync(goods);
    });
    QObject::connect(asyncDbReader, &AsyncDbReader::searchGoodsResult,
                     warehouseService, [warehouseService](const QVariantList &goods) {
        warehouseService->setGoodsFromAsync(goods);
    });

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

    asyncDbThread->quit();
    asyncDbThread->wait(3000);
    delete asyncDbReader;
    delete asyncDbThread;
    delete frameProvider;

    // 停止 vision_daemon
    if (visionDaemon.state() != QProcess::NotRunning) {
        Logger::info("Main", "停止 vision_daemon...");
        visionDaemon.kill();
        visionDaemon.waitForFinished(3000);
    }

    // 停止 antifraud_daemon
    if (antiFraudDaemon.state() != QProcess::NotRunning) {
        Logger::info("Main", "停止 antifraud_daemon...");
        antiFraudDaemon.kill();
        antiFraudDaemon.waitForFinished(3000);
    }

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
