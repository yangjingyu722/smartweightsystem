#include "DBManager.h"
#include <QUuid>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <QList>
#include <QStringList>
#include <cstdint>

DBManager* DBManager::s_instance = nullptr;

DBManager::DBManager(QObject *parent) : QObject(parent) {}

DBManager::~DBManager() { closeDatabase(); }

DBManager* DBManager::instance()
{
    if (!s_instance) {
        s_instance = new DBManager();
    }
    return s_instance;
}

void DBManager::release()
{
    delete s_instance;
    s_instance = nullptr;
}

bool DBManager::initDatabase(const QString &dbPath)
{
    QMutexLocker locker(&m_mutex);

    if (m_connected) {
        qDebug() << "[DBManager] 数据库已连接，跳过重复初始化";
        return true;
    }

    // 确保目录存在
    QDir dir = QFileInfo(dbPath).absoluteDir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE", "smartretail_conn");
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        logError("initDatabase", m_db.lastError());
        emit databaseError(m_db.lastError().text());
        m_connected = false;
        return false;
    }

    // 启用 WAL 模式提升并发性能
    QSqlQuery pragmaQuery(m_db);
    pragmaQuery.exec("PRAGMA journal_mode=WAL");
    pragmaQuery.exec("PRAGMA foreign_keys=ON");

    m_connected = true;
    qDebug() << "[DBManager] SQLite连接成功:" << dbPath;

    // 自动建表
    if (!createTables()) {
        qWarning() << "[DBManager] 建表失败，部分功能可能不可用";
    }

    emit connectionChanged(true);
    return true;
}

void DBManager::closeDatabase()
{
    QMutexLocker locker(&m_mutex);
    if (m_db.isOpen()) {
        m_db.close();
    }
    QSqlDatabase::removeDatabase("smartretail_conn");
    m_connected = false;
    emit connectionChanged(false);
    qDebug() << "[DBManager] 数据库连接已关闭";
}

bool DBManager::isConnected() const { return m_connected; }

bool DBManager::isDatabaseConnected() const { return m_connected && m_db.isOpen(); }

bool DBManager::createTables()
{
    QStringList sqls;

    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS goods ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "name TEXT NOT NULL,"
        "price REAL NOT NULL,"
        "category TEXT DEFAULT '',"
        "unit TEXT DEFAULT 'kg',"
        "image_path TEXT DEFAULT '',"
        "barcode TEXT DEFAULT '',"
        "status INTEGER DEFAULT 1,"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS orders ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "order_no TEXT NOT NULL,"
        "goods_id INTEGER NOT NULL,"
        "goods_name TEXT DEFAULT '',"
        "weight REAL NOT NULL,"
        "unit_price REAL NOT NULL,"
        "total_amount REAL NOT NULL,"
        "quantity INTEGER DEFAULT 1,"
        "unit TEXT DEFAULT 'kg',"
        "checkout_status INTEGER DEFAULT 0,"
        "payment_method TEXT DEFAULT 'cash',"
        "operator_id INTEGER DEFAULT 0,"
        "remark TEXT DEFAULT '',"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS alarms ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "alarm_type TEXT NOT NULL,"
        "risk_score REAL DEFAULT 0.00,"
        "weight_data REAL DEFAULT NULL,"
        "capture_img TEXT DEFAULT '',"
        "sensor_data TEXT DEFAULT NULL,"
        "description TEXT DEFAULT '',"
        "status INTEGER DEFAULT 0,"
        "operator_id INTEGER DEFAULT 0,"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS environment ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "temperature REAL DEFAULT NULL,"
        "humidity REAL DEFAULT NULL,"
        "device_id TEXT DEFAULT 'K1_MAIN',"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS users ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "username TEXT NOT NULL UNIQUE,"
        "password TEXT NOT NULL,"
        "real_name TEXT DEFAULT '',"
        "role TEXT DEFAULT 'operator',"
        "phone TEXT DEFAULT '',"
        "status INTEGER DEFAULT 1,"
        "last_login DATETIME DEFAULT NULL,"
        "created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    sqls << QStringLiteral(
        "CREATE INDEX IF NOT EXISTS idx_goods_name ON goods(name)"
    );
    sqls << QStringLiteral(
        "CREATE INDEX IF NOT EXISTS idx_goods_barcode ON goods(barcode)"
    );
    sqls << QStringLiteral(
        "CREATE TABLE IF NOT EXISTS goods_audit_log ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "goods_id INTEGER NOT NULL,"
        "action TEXT NOT NULL,"
        "field_name TEXT DEFAULT '',"
        "old_value TEXT DEFAULT '',"
        "new_value TEXT DEFAULT '',"
        "operator_id INTEGER DEFAULT 0,"
        "operation_time DATETIME DEFAULT CURRENT_TIMESTAMP"
        ")"
    );

    for (const QString &sql : sqls) {
        QSqlQuery query(m_db);
        if (!query.exec(sql)) {
            logError("createTables", query.lastError());
            return false;
        }
    }

    // 数据库迁移: 为旧版 orders 表添加 quantity 和 unit 列 (如果不存在)
    {
        QSqlQuery colCheck(m_db);
        colCheck.exec("PRAGMA table_info(orders)");
        bool hasQuantity = false;
        bool hasUnit = false;
        while (colCheck.next()) {
            QString colName = colCheck.value(1).toString();
            if (colName == "quantity") hasQuantity = true;
            if (colName == "unit") hasUnit = true;
        }
        if (!hasQuantity) {
            QSqlQuery mq(m_db);
            mq.exec("ALTER TABLE orders ADD COLUMN quantity INTEGER DEFAULT 1");
            qDebug() << "[DBManager] 迁移: orders 表新增 quantity 列";
        }
        if (!hasUnit) {
            QSqlQuery mq(m_db);
            mq.exec("ALTER TABLE orders ADD COLUMN unit TEXT DEFAULT 'kg'");
            qDebug() << "[DBManager] 迁移: orders 表新增 unit 列";
        }
    }

    // 插入默认管理员（如不存在）
    QSqlQuery checkQuery(m_db);
    checkQuery.exec("SELECT COUNT(*) FROM users");
    if (checkQuery.next() && checkQuery.value(0).toInt() == 0) {
        QString passwordHash = QCryptographicHash::hash(
            QByteArray("admin123"), QCryptographicHash::Sha256).toHex();

        QSqlQuery insertUser(m_db);
        insertUser.prepare("INSERT INTO users (username, password, real_name, role, phone) "
                           "VALUES (?, ?, '系统管理员', 'admin', '13800000000')");
        insertUser.addBindValue("admin");
        insertUser.addBindValue(passwordHash);
        insertUser.exec();
        qDebug() << "[DBManager] 默认管理员已创建: admin / admin123";
    }

    // 插入默认商品（如不存在）
    // 注意：ID 必须与 ai_models/fruit_classifier.py 中的 GOODS_IDS 映射一致
    // 价格与 MODEL_DATABASE_MAPPING.md / MySQL init_db.sql 保持一致
    QSqlQuery checkGoods(m_db);
    checkGoods.exec("SELECT COUNT(*) FROM goods");
    if (checkGoods.next() && checkGoods.value(0).toInt() == 0) {
        QStringList goodsSql;
        // AI模型识别的5种水果（ID 1-5，与 GOODS_IDS 映射一致）
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (1, '苹果', 8.50, '水果', 'kg', '6901234567001')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (2, '香蕉', 5.80, '水果', 'kg', '6901234567002')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (3, '橙子', 7.80, '水果', 'kg', '6901234567003')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (4, '梨', 6.50, '水果', 'kg', '6901234567004')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (5, '葡萄', 12.80, '水果', 'kg', '6901234567005')";
        // 额外添加的非AI识别商品
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (6, '西红柿', 6.20, '蔬菜', 'kg', '6901234567006')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (7, '土豆', 3.50, '蔬菜', 'kg', '6901234567007')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (8, '西瓜', 2.80, '水果', 'kg', '6901234567008')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (9, '草莓', 18.00, '水果', 'kg', '6901234567009')";
        goodsSql << "INSERT INTO goods (id, name, price, category, unit, barcode) VALUES (10, '猕猴桃', 15.00, '水果', 'kg', '6901234567010')";
        for (const QString &s : goodsSql) {
            QSqlQuery q(m_db);
            q.exec(s);
        }
        qDebug() << "[DBManager] 默认商品已创建（SQLite与MySQL价格一致）";
    }

    // 初始化演示数据（6天历史订单+告警，用于图表展示）
    seedDemoData();

    qDebug() << "[DBManager] 数据表初始化完成 (SQLite)";
    return true;
}

// ======================== 演示数据初始化 ========================

void DBManager::seedDemoData()
{
    // 检查是否已有足够的订单数据（避免重复插入）
    QSqlQuery checkQ(m_db);
    checkQ.exec("SELECT COUNT(*) FROM orders");
    if (checkQ.next() && checkQ.value(0).toInt() > 20) {
        qDebug() << "[DBManager] 已有订单数据，跳过演示数据初始化";
        return;
    }

    qDebug() << "[DBManager] 开始初始化演示数据（7天历史订单+告警）...";

    // 商品列表（id, name, price）
    struct GoodsInfo { int id; QString name; double price; };
    QList<GoodsInfo> goodsList = {
        {1, "苹果", 8.50}, {2, "香蕉", 5.80}, {3, "橙子", 7.80},
        {4, "梨", 6.50}, {5, "葡萄", 12.80}, {6, "西红柿", 6.20},
        {7, "土豆", 3.50}, {8, "西瓜", 2.80}, {9, "草莓", 18.00},
        {10, "猕猴桃", 15.00}
    };

    // 支付方式
    QStringList payMethods = {"cash", "wechat", "alipay", "card"};

    // 告警类型
    struct AlarmInfo { QString type; double riskScore; QString desc; };
    QList<AlarmInfo> alarmTypes = {
        {"weight_anomaly", 75.0, "重量异常：实测重量与视觉估计偏差超过30%"},
        {"hand_cover", 82.0, "手部遮挡：检测到手部覆盖商品区域"},
        {"underweight", 68.0, "重量不足：疑似称重不完整"},
        {"multi_modal", 91.0, "多模态不一致：视觉与重量数据冲突"},
        {"distance_anomaly", 60.0, "测距异常：商品距离传感器超出预期"}
    };

    // 简单线性同余随机数生成器（固定种子，保证可复现）
    uint32_t seed = 42;
    auto rand = [&seed]() -> uint32_t {
        seed = seed * 1103515245 + 12345;
        return (seed / 65536) % 32768;
    };

    QDateTime now = QDateTime::currentDateTime();
    QDate today = now.date();

    QSqlQuery orderQuery(m_db);
    orderQuery.prepare("INSERT INTO orders (order_no, goods_id, goods_name, weight, "
                       "unit_price, total_amount, quantity, unit, checkout_status, "
                       "payment_method, operator_id, remark, created_at) "
                       "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1, ?, ?, '', ?)");

    QSqlQuery alarmQuery(m_db);
    alarmQuery.prepare("INSERT INTO alarms (alarm_type, risk_score, weight_data, "
                       "capture_img, sensor_data, description, status, created_at) "
                       "VALUES (?, ?, ?, '', ?, ?, 1, ?)");

    int totalOrders = 0;
    int totalAlarms = 0;

    // 生成7天数据（今天 + 前6天）
    for (int dayOffset = 6; dayOffset >= 0; dayOffset--) {
        QDate date = today.addDays(-dayOffset);
        // 周末订单更多
        int dayOfWeek = date.dayOfWeek();
        bool isWeekend = (dayOfWeek == 6 || dayOfWeek == 7);
        int baseOrders = isWeekend ? 35 : 25;
        int orderCount = baseOrders + (rand() % 15);

        for (int i = 0; i < orderCount; i++) {
            // 随机选商品
            int gIdx = rand() % goodsList.size();
            const GoodsInfo &g = goodsList[gIdx];

            // 随机重量 0.2~2.5kg
            double weight = 0.2 + (rand() % 230) / 100.0;
            double totalAmount = weight * g.price;
            totalAmount = QString::number(totalAmount, 'f', 2).toDouble();

            // 随机时间（8:00~20:00），高峰在10-12和16-18
            int hour;
            int timeRand = rand() % 100;
            if (timeRand < 30) hour = 10 + (rand() % 3);       // 10-12 高峰
            else if (timeRand < 55) hour = 16 + (rand() % 3);   // 16-18 高峰
            else if (timeRand < 70) hour = 8 + (rand() % 2);    // 8-9
            else if (timeRand < 85) hour = 13 + (rand() % 3);   // 13-15
            else hour = 18 + (rand() % 2);                      // 18-19

            int minute = rand() % 60;
            int second = rand() % 60;
            QDateTime dt(date, QTime(hour, minute, second));

            // 今天的订单只生成到当前时间之前
            if (dayOffset == 0 && dt > now) continue;

            QString orderNo = QString("ORD%1%2")
                    .arg(dt.toString("yyyyMMdd"))
                    .arg(totalOrders + 1, 4, 10, QChar('0'));

            QString payMethod = payMethods[rand() % payMethods.size()];

            orderQuery.addBindValue(orderNo);
            orderQuery.addBindValue(g.id);
            orderQuery.addBindValue(g.name);
            orderQuery.addBindValue(weight);
            orderQuery.addBindValue(g.price);
            orderQuery.addBindValue(totalAmount);
            orderQuery.addBindValue(1);
            orderQuery.addBindValue("kg");
            orderQuery.addBindValue(payMethod);
            orderQuery.addBindValue(1); // operator_id
            orderQuery.addBindValue(dt.toString("yyyy-MM-dd HH:mm:ss"));
            orderQuery.exec();
            totalOrders++;
        }

        // 每天生成2~5条告警
        int alarmCount = 2 + (rand() % 4);
        for (int i = 0; i < alarmCount; i++) {
            int aIdx = rand() % alarmTypes.size();
            const AlarmInfo &a = alarmTypes[aIdx];

            int hour = 9 + (rand() % 11);
            int minute = rand() % 60;
            int second = rand() % 60;
            QDateTime dt(date, QTime(hour, minute, second));

            if (dayOffset == 0 && dt > now) continue;

            // 生成 sensor_data JSON
            QString sensorData = QString(
                "{\"weight\":%1,\"vision\":\"%2\",\"distance\":%3,\"wvdmr\":{"
                "\"weight_score\":%4,\"vision_score\":%5,\"distance_score\":%6,"
                "\"behavior_score\":%7,\"rfid_score\":%8}}")
                .arg(QString::number(0.5 + (rand() % 200) / 100.0, 'f', 3))
                .arg(goodsList[rand() % goodsList.size()].name)
                .arg(QString::number(15 + rand() % 30))
                .arg(60 + rand() % 40)
                .arg(55 + rand() % 45)
                .arg(50 + rand() % 50)
                .arg(65 + rand() % 35)
                .arg(70 + rand() % 30);

            double weightData = 0.3 + (rand() % 200) / 100.0;

            alarmQuery.addBindValue(a.type);
            alarmQuery.addBindValue(a.riskScore);
            alarmQuery.addBindValue(weightData);
            alarmQuery.addBindValue(sensorData);
            alarmQuery.addBindValue(a.desc);
            alarmQuery.addBindValue(dt.toString("yyyy-MM-dd HH:mm:ss"));
            alarmQuery.exec();
            totalAlarms++;
        }
    }

    qDebug() << "[DBManager] 演示数据初始化完成:" << totalOrders << "条订单,"
             << totalAlarms << "条告警";
}

// ======================== 商品 CRUD ========================

int DBManager::insertGoods(const QString &name, double price,
                           const QString &category, const QString &unit,
                           const QString &imagePath, const QString &barcode)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO goods (name, price, category, unit, image_path, barcode) "
                  "VALUES (?, ?, ?, ?, ?, ?)");
    query.addBindValue(name);
    query.addBindValue(price);
    query.addBindValue(category);
    query.addBindValue(unit);
    query.addBindValue(imagePath);
    query.addBindValue(barcode);

    if (!query.exec()) {
        logError("insertGoods", query.lastError());
        return -1;
    }
    return query.lastInsertId().toInt();
}

int DBManager::insertGoodsWithId(int id, const QString &name, double price,
                                 const QString &category, const QString &unit,
                                 const QString &imagePath, const QString &barcode)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    // 使用 INSERT OR IGNORE 避免主键冲突，如果 ID 已存在则不插入
    query.prepare("INSERT OR IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?)");
    query.addBindValue(id);
    query.addBindValue(name);
    query.addBindValue(price);
    query.addBindValue(category);
    query.addBindValue(unit);
    query.addBindValue(imagePath);
    query.addBindValue(barcode);

    if (!query.exec()) {
        logError("insertGoodsWithId", query.lastError());
        return -1;
    }
    // 如果没有插入新行（ID 已存在），返回已有 ID
    if (query.numRowsAffected() == 0) {
        qDebug() << "[DBManager] insertGoodsWithId: ID" << id << "已存在，跳过插入";
        return id;
    }
    return id;
}

bool DBManager::updateGoods(int id, const QVariantMap &fields, int operatorId)
{
    QMutexLocker locker(&m_mutex);
    if (fields.isEmpty()) return false;

    QSqlQuery oldQuery(m_db);
    oldQuery.prepare("SELECT name, price, category, status FROM goods WHERE id = ?");
    oldQuery.addBindValue(id);
    QVariantMap oldValues;
    if (oldQuery.exec() && oldQuery.next()) {
        oldValues["name"] = oldQuery.value("name");
        oldValues["price"] = oldQuery.value("price");
        oldQuery.value("category");
        oldValues["status"] = oldQuery.value("status");
    }

    QString setClause;
    QVariantList values;
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        if (!setClause.isEmpty()) setClause += ", ";
        setClause += it.key() + " = ?";
        values << it.value();
    }
    values << id;

    QSqlQuery query(m_db);
    query.prepare(QString("UPDATE goods SET %1 WHERE id = ?").arg(setClause));
    for (const QVariant &v : values) query.addBindValue(v);

    if (!query.exec()) {
        logError("updateGoods", query.lastError());
        return false;
    }

    for (auto it = fields.begin(); it != fields.end(); ++it) {
        QString key = it.key();
        QString newVal = it.value().toString();
        QString oldVal = oldValues.contains(key) ? oldValues[key].toString() : "";
        if (oldVal != newVal) {
            QSqlQuery auditQuery(m_db);
            auditQuery.prepare("INSERT INTO goods_audit_log (goods_id, action, field_name, old_value, new_value, operator_id) VALUES (?, 'modify', ?, ?, ?, ?)");
            auditQuery.addBindValue(id);
            auditQuery.addBindValue(key);
            auditQuery.addBindValue(oldVal);
            auditQuery.addBindValue(newVal);
            auditQuery.addBindValue(operatorId);
            auditQuery.exec();

            if (key == "price") {
                double oldPrice = oldVal.toDouble();
                double newPrice = newVal.toDouble();
                if (oldPrice > 0 && qAbs(newPrice - oldPrice) / oldPrice > 0.5) {
                    qWarning() << "[DBManager] 价格大幅变动告警: id=" << id
                               << "old=" << oldPrice << "new=" << newPrice;
                }
            }
        }
    }
    return true;
}

bool DBManager::deleteGoods(int id)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM goods WHERE id = ?");
    query.addBindValue(id);
    if (!query.exec()) {
        logError("deleteGoods", query.lastError());
        return false;
    }
    return query.numRowsAffected() > 0;
}

QVariantMap DBManager::getGoodsById(int id)
{
    QMutexLocker locker(&m_mutex);
    QVariantMap result;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM goods WHERE id = ?");
    query.addBindValue(id);
    if (query.exec() && query.next()) {
        result["id"] = query.value("id");
        result["name"] = query.value("name");
        result["price"] = query.value("price");
        result["category"] = query.value("category");
        result["unit"] = query.value("unit");
        result["image_path"] = query.value("image_path");
        result["barcode"] = query.value("barcode");
        result["status"] = query.value("status");
    }
    return result;
}

QVariantMap DBManager::getGoodsByBarcode(const QString &barcode)
{
    QMutexLocker locker(&m_mutex);
    QVariantMap result;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM goods WHERE barcode = ? AND status = 1");
    query.addBindValue(barcode);
    if (query.exec() && query.next()) {
        result["id"] = query.value("id");
        result["name"] = query.value("name");
        result["price"] = query.value("price");
        result["category"] = query.value("category");
        result["unit"] = query.value("unit");
        result["image_path"] = query.value("image_path");
        result["barcode"] = query.value("barcode");
    }
    return result;
}

QVariantList DBManager::getAllGoods()
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM goods WHERE status = 1 ORDER BY category, name");
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["name"] = query.value("name");
            item["price"] = query.value("price");
            item["category"] = query.value("category");
            item["unit"] = query.value("unit");
            item["image_path"] = query.value("image_path");
            item["barcode"] = query.value("barcode");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::searchGoods(const QString &keyword)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM goods WHERE status = 1 AND (name LIKE ? OR barcode LIKE ?) ORDER BY name");
    QString pattern = "%" + keyword + "%";
    query.addBindValue(pattern);
    query.addBindValue(pattern);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["name"] = query.value("name");
            item["price"] = query.value("price");
            item["category"] = query.value("category");
            item["unit"] = query.value("unit");
            list << item;
        }
    }
    return list;
}

// ======================== 订单 ========================

int DBManager::createOrder(const QString &orderNo, int goodsId,
                           const QString &goodsName, double weight,
                           double unitPrice, double totalAmount,
                           int operatorId, const QString &paymentMethod,
                           int quantity, const QString &unit)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO orders (order_no, goods_id, goods_name, weight, "
                  "unit_price, total_amount, quantity, unit, checkout_status, "
                  "payment_method, operator_id, remark) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1, ?, ?, ?)");
    query.addBindValue(orderNo);
    query.addBindValue(goodsId);
    query.addBindValue(goodsName);
    query.addBindValue(weight);
    query.addBindValue(unitPrice);
    query.addBindValue(totalAmount);
    query.addBindValue(quantity);
    query.addBindValue(unit);
    query.addBindValue(paymentMethod);
    query.addBindValue(operatorId);
    query.addBindValue(QString());   // remark 留空

    if (!query.exec()) {
        logError("createOrder", query.lastError());
        return -1;
    }
    
    // 优化：订单创建后使缓存失效，强制下次查询时更新
    invalidateStatsCache();
    
    return query.lastInsertId().toInt();
}

bool DBManager::updateOrderStatus(int orderId, int status)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("UPDATE orders SET checkout_status = ? WHERE id = ?");
    query.addBindValue(status);
    query.addBindValue(orderId);
    if (!query.exec()) {
        logError("updateOrderStatus", query.lastError());
        return false;
    }
    return true;
}

QVariantMap DBManager::getOrderById(int orderId)
{
    QMutexLocker locker(&m_mutex);
    QVariantMap result;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM orders WHERE id = ?");
    query.addBindValue(orderId);
    if (query.exec() && query.next()) {
        result["id"] = query.value("id");
        result["order_no"] = query.value("order_no");
        result["goods_id"] = query.value("goods_id");
        result["goods_name"] = query.value("goods_name");
        result["weight"] = query.value("weight");
        result["unit_price"] = query.value("unit_price");
        result["total_amount"] = query.value("total_amount");
        result["checkout_status"] = query.value("checkout_status");
        result["created_at"] = query.value("created_at");
    }
    return result;
}

QVariantList DBManager::getOrdersByDate(const QDate &date)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM orders WHERE DATE(created_at) = ? ORDER BY created_at DESC");
    query.addBindValue(date.toString(Qt::ISODate));
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["order_no"] = query.value("order_no");
            item["goods_name"] = query.value("goods_name");
            item["weight"] = query.value("weight");
            item["total_amount"] = query.value("total_amount");
            item["checkout_status"] = query.value("checkout_status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getRecentOrders(int count)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM orders ORDER BY created_at DESC LIMIT ?");
    query.addBindValue(count);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["order_no"] = query.value("order_no");
            item["goods_name"] = query.value("goods_name");
            item["weight"] = query.value("weight");
            item["total_amount"] = query.value("total_amount");
            item["checkout_status"] = query.value("checkout_status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getOrdersByStatus(int status)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM orders WHERE checkout_status = ? ORDER BY created_at DESC");
    query.addBindValue(status);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["order_no"] = query.value("order_no");
            item["goods_name"] = query.value("goods_name");
            item["weight"] = query.value("weight");
            item["total_amount"] = query.value("total_amount");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

// ======================== 告警 ========================

int DBManager::insertAlarm(const QString &alarmType, double riskScore,
                           double weightData, const QString &captureImg,
                           const QString &sensorData, const QString &description)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, "
                  "sensor_data, description) VALUES (?, ?, ?, ?, ?, ?)");
    query.addBindValue(alarmType);
    query.addBindValue(riskScore);
    query.addBindValue(weightData);
    query.addBindValue(captureImg);
    query.addBindValue(sensorData);
    query.addBindValue(description);

    if (!query.exec()) {
        logError("insertAlarm", query.lastError());
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool DBManager::updateAlarmStatus(int alarmId, int status, int operatorId)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("UPDATE alarms SET status = ?, operator_id = ? WHERE id = ?");
    query.addBindValue(status);
    query.addBindValue(operatorId);
    query.addBindValue(alarmId);
    if (!query.exec()) {
        logError("updateAlarmStatus", query.lastError());
        return false;
    }
    return true;
}

QVariantList DBManager::getAlarmsByDate(const QDate &date)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM alarms WHERE DATE(created_at) = ? ORDER BY created_at DESC");
    query.addBindValue(date.toString(Qt::ISODate));
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["alarm_type"] = query.value("alarm_type");
            item["risk_score"] = query.value("risk_score");
            item["capture_img"] = query.value("capture_img");
            item["description"] = query.value("description");
            item["status"] = query.value("status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getRecentAlarms(int count)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM alarms ORDER BY created_at DESC LIMIT ?");
    query.addBindValue(count);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["alarm_type"] = query.value("alarm_type");
            item["risk_score"] = query.value("risk_score");
            item["description"] = query.value("description");
            item["status"] = query.value("status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getAlarmsByType(const QString &type)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM alarms WHERE alarm_type = ? ORDER BY created_at DESC");
    query.addBindValue(type);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["alarm_type"] = query.value("alarm_type");
            item["risk_score"] = query.value("risk_score");
            item["description"] = query.value("description");
            item["status"] = query.value("status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

int DBManager::getAlarmCountToday()
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM alarms WHERE DATE(created_at) = DATE('now')");
    if (query.exec() && query.next()) return query.value(0).toInt();
    return 0;
}

int DBManager::getTotalOrderCount()
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM orders");
    if (query.exec() && query.next()) return query.value(0).toInt();
    return 0;
}

// ======================== 环境数据 ========================

int DBManager::insertEnvironment(double temperature, double humidity,
                                 const QString &deviceId)
{
    QMutexLocker locker(&m_mutex);
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO environment (temperature, humidity, device_id) VALUES (?, ?, ?)");
    query.addBindValue(temperature);
    query.addBindValue(humidity);
    query.addBindValue(deviceId);
    if (!query.exec()) {
        logError("insertEnvironment", query.lastError());
        return -1;
    }
    return query.lastInsertId().toInt();
}

QVariantMap DBManager::getLatestEnvironment()
{
    QMutexLocker locker(&m_mutex);
    QVariantMap result;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM environment ORDER BY created_at DESC LIMIT 1");
    if (query.exec() && query.next()) {
        result["temperature"] = query.value("temperature");
        result["humidity"] = query.value("humidity");
        result["device_id"] = query.value("device_id");
        result["created_at"] = query.value("created_at");
    }
    return result;
}

QVariantList DBManager::getEnvironmentByDate(const QDate &date)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT * FROM environment WHERE DATE(created_at) = ? ORDER BY created_at");
    query.addBindValue(date.toString(Qt::ISODate));
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["temperature"] = query.value("temperature");
            item["humidity"] = query.value("humidity");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    return list;
}

// ======================== 统计缓存实现 ========================

void DBManager::updateStatsCache()
{
    // 注意：调用方必须已持有 m_mutex，此处不再重复加锁（避免死锁）

    // 更新今日订单数
    QSqlQuery orderQuery(m_db);
    orderQuery.prepare("SELECT COUNT(*) FROM orders WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (orderQuery.exec() && orderQuery.next()) {
        m_statsCache.todayOrders = orderQuery.value(0).toInt();
    }

    // 更新今日销售额
    QSqlQuery salesQuery(m_db);
    salesQuery.prepare("SELECT COALESCE(SUM(total_amount), 0) FROM orders "
                       "WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (salesQuery.exec() && salesQuery.next()) {
        m_statsCache.todaySales = salesQuery.value(0).toDouble();
    }

    // 告警数保持不变，由getAlarmCountToday单独更新
    m_statsCache.lastUpdateTime = QDateTime::currentMSecsSinceEpoch();
}

void DBManager::invalidateStatsCache()
{
    // 注意：调用方必须已持有 m_mutex，此处不再重复加锁（避免死锁）
    m_statsCache.lastUpdateTime = 0; // 标记缓存过期
}

// ======================== 统计 ========================

double DBManager::getTodaySalesAmount()
{
    QMutexLocker locker(&m_mutex);
    
    // 检查缓存是否有效
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    if (currentTime - m_statsCache.lastUpdateTime < m_statsCache.cacheValidityMs) {
        return m_statsCache.todaySales;
    }
    
    // 缓存过期，更新缓存
    QSqlQuery query(m_db);
    query.prepare("SELECT COALESCE(SUM(total_amount), 0) FROM orders "
                  "WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (query.exec() && query.next()) {
        m_statsCache.todaySales = query.value(0).toDouble();
    }
    m_statsCache.lastUpdateTime = currentTime;
    return m_statsCache.todaySales;
}

int DBManager::getTodayOrderCount()
{
    QMutexLocker locker(&m_mutex);
    
    // 检查缓存是否有效
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    if (currentTime - m_statsCache.lastUpdateTime < m_statsCache.cacheValidityMs) {
        return m_statsCache.todayOrders;
    }
    
    // 缓存过期，更新缓存
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM orders WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (query.exec() && query.next()) {
        m_statsCache.todayOrders = query.value(0).toInt();
    }
    m_statsCache.lastUpdateTime = currentTime;
    return m_statsCache.todayOrders;
}

QVariantList DBManager::getSalesRanking(const QDate &date, int limit)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT goods_name, SUM(total_amount) AS total, SUM(weight) AS weight, COUNT(*) AS count "
                  "FROM orders WHERE DATE(created_at) = ? AND checkout_status = 1 "
                  "GROUP BY goods_name ORDER BY total DESC LIMIT ?");
    query.addBindValue(date.toString(Qt::ISODate));
    query.addBindValue(limit);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["goods_name"] = query.value("goods_name");
            item["total_amount"] = query.value("total");
            item["total_weight"] = query.value("weight");
            item["order_count"] = query.value("count");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getHourlySales(const QDate &date)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT CAST(strftime('%H', created_at) AS INTEGER) AS hour, "
                  "SUM(total_amount) AS total, COUNT(*) AS count "
                  "FROM orders WHERE DATE(created_at) = ? AND checkout_status = 1 "
                  "GROUP BY hour ORDER BY hour");
    query.addBindValue(date.toString(Qt::ISODate));
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["hour"] = query.value("hour");
            item["total_amount"] = query.value("total");
            item["order_count"] = query.value("count");
            list << item;
        }
    }
    return list;
}

QVariantList DBManager::getDailySales(int days)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT DATE(created_at) AS date, SUM(total_amount) AS total, COUNT(*) AS count "
                  "FROM orders WHERE checkout_status = 1 "
                  "AND created_at >= DATE('now', '-' || ? || ' days') "
                  "GROUP BY DATE(created_at) ORDER BY date");
    query.addBindValue(days);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["date"] = query.value("date");
            item["total_amount"] = query.value("total");
            item["order_count"] = query.value("count");
            list << item;
        }
    }
    return list;
}

// ======================== 用户 ========================

QVariantMap DBManager::authenticateUser(const QString &username, const QString &password)
{
    QMutexLocker locker(&m_mutex);
    QVariantMap result;

    if (!m_connected || !m_db.isOpen()) {
        qWarning() << "[DBManager] authenticateUser: 数据库未连接";
        return result;
    }

    QString passwordHash = QCryptographicHash::hash(
        password.toUtf8(), QCryptographicHash::Sha256).toHex();

    QSqlQuery query(m_db);
    query.prepare("SELECT id, username, real_name, role, phone FROM users "
                  "WHERE username = ? AND password = ? AND status = 1");
    query.addBindValue(username);
    query.addBindValue(passwordHash);

    if (!query.exec()) {
        logError("authenticateUser", query.lastError());
        return result;
    }

    if (query.next()) {
        result["id"] = query.value("id");
        result["username"] = query.value("username");
        result["real_name"] = query.value("real_name");
        result["role"] = query.value("role");
        result["phone"] = query.value("phone");

        // 更新最后登录时间
        QSqlQuery updateQuery(m_db);
        updateQuery.prepare("UPDATE users SET last_login = datetime('now') WHERE id = ?");
        updateQuery.addBindValue(query.value("id"));
        updateQuery.exec();
    }
    return result;
}

// ======================== 批量同步数据获取 ========================

QVariantList DBManager::getRecentOrdersForSync(int days)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    if (!m_connected || !m_db.isOpen()) return list;

    QSqlQuery query(m_db);
    query.prepare("SELECT order_no, goods_id, goods_name, weight, unit_price, "
                  "total_amount, quantity, unit, checkout_status, payment_method, "
                  "operator_id, created_at "
                  "FROM orders WHERE checkout_status = 1 "
                  "AND created_at >= DATE('now', '-' || ? || ' days') "
                  "ORDER BY created_at");
    query.addBindValue(days);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["order_no"] = query.value("order_no");
            item["goods_id"] = query.value("goods_id");
            item["goods_name"] = query.value("goods_name");
            item["weight"] = query.value("weight");
            item["unit_price"] = query.value("unit_price");
            item["total_amount"] = query.value("total_amount");
            item["quantity"] = query.value("quantity");
            item["unit"] = query.value("unit");
            item["checkout_status"] = query.value("checkout_status");
            item["payment_method"] = query.value("payment_method");
            item["operator_id"] = query.value("operator_id");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    qDebug() << "[DBManager] 获取近" << days << "天订单用于同步:" << list.size() << "条";
    return list;
}

QVariantList DBManager::getRecentAlarmsForSync(int days)
{
    QMutexLocker locker(&m_mutex);
    QVariantList list;
    if (!m_connected || !m_db.isOpen()) return list;

    QSqlQuery query(m_db);
    query.prepare("SELECT id, alarm_type, risk_score, weight_data, capture_img, "
                  "sensor_data, description, status, created_at "
                  "FROM alarms "
                  "WHERE created_at >= DATE('now', '-' || ? || ' days') "
                  "ORDER BY created_at");
    query.addBindValue(days);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["alarm_type"] = query.value("alarm_type");
            item["risk_score"] = query.value("risk_score");
            item["weight_data"] = query.value("weight_data");
            item["capture_img"] = query.value("capture_img");
            item["sensor_data"] = query.value("sensor_data");
            item["description"] = query.value("description");
            item["status"] = query.value("status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    qDebug() << "[DBManager] 获取近" << days << "天告警用于同步:" << list.size() << "条";
    return list;
}

// ======================== 工具函数 ========================

bool DBManager::executeSql(const QString &sql)
{
    QSqlQuery query(m_db);
    if (!query.exec(sql)) {
        logError("executeSql", query.lastError());
        return false;
    }
    return true;
}

QSqlQuery DBManager::prepareQuery(const QString &sql)
{
    QSqlQuery query(m_db);
    query.prepare(sql);
    return query;
}

void DBManager::logError(const QString &operation, const QSqlError &error)
{
    QString msg = QString("[DBManager] %1 失败: %2").arg(operation, error.text());
    qWarning() << msg;
    emit databaseError(msg);
}
