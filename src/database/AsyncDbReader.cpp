#include "AsyncDbReader.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDateTime>

AsyncDbReader::AsyncDbReader(const QString &dbPath, QObject *parent)
    : QObject(parent), m_dbPath(dbPath)
{
}

AsyncDbReader::~AsyncDbReader()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    QSqlDatabase::removeDatabase("async_readonly_conn");
}

void AsyncDbReader::initialize()
{
    if (m_initialized || m_initFailed) return;

    m_db = QSqlDatabase::addDatabase("QSQLITE", "async_readonly_conn");
    m_db.setDatabaseName(m_dbPath);

    if (!m_db.open()) {
        qWarning() << "[AsyncDbReader] 后台数据库连接失败:" << m_db.lastError().text();
        m_initFailed = true;
        return;
    }

    QSqlQuery pragma(m_db);
    pragma.exec("PRAGMA journal_mode=WAL");
    pragma.exec("PRAGMA temp_store=MEMORY");
    pragma.exec("PRAGMA cache_size=1000");
    pragma.exec("PRAGMA mmap_size=268435456");

    m_initialized = true;
    qDebug() << "[AsyncDbReader] 后台只读数据库连接已建立";
}

void AsyncDbReader::logError(const QString &operation)
{
    qWarning() << "[AsyncDbReader]" << operation << "失败:" << m_db.lastError().text();
}

void AsyncDbReader::refreshStats()
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    int orders = 0;
    double sales = 0.0;
    int alarms = 0;

    QSqlQuery q1(m_db);
    q1.prepare("SELECT COUNT(*) FROM orders WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (q1.exec() && q1.next()) orders = q1.value(0).toInt();

    QSqlQuery q2(m_db);
    q2.prepare("SELECT COALESCE(SUM(total_amount), 0) FROM orders WHERE DATE(created_at) = DATE('now') AND checkout_status = 1");
    if (q2.exec() && q2.next()) sales = q2.value(0).toDouble();

    QSqlQuery q3(m_db);
    q3.prepare("SELECT COUNT(*) FROM alarms WHERE DATE(created_at) = DATE('now')");
    if (q3.exec() && q3.next()) alarms = q3.value(0).toInt();

    emit statsResult(orders, sales, alarms);
}

void AsyncDbReader::fetchRecentOrders(int count)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, order_no, goods_name, weight, quantity, unit, unit_price, "
                  "total_amount, checkout_status, created_at "
                  "FROM orders ORDER BY created_at DESC LIMIT ?");
    query.addBindValue(count);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["id"] = query.value("id");
            item["order_no"] = query.value("order_no");
            item["goods_name"] = query.value("goods_name");
            item["weight"] = query.value("weight");
            item["quantity"] = query.value("quantity");
            item["unit"] = query.value("unit");
            item["unit_price"] = query.value("unit_price");
            item["total_amount"] = query.value("total_amount");
            item["checkout_status"] = query.value("checkout_status");
            item["created_at"] = query.value("created_at");
            list << item;
        }
    }
    emit recentOrdersResult(list);
}

void AsyncDbReader::fetchTotalOrderCount()
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM orders");
    int count = 0;
    if (query.exec() && query.next()) count = query.value(0).toInt();
    emit totalOrderCountResult(count);
}

void AsyncDbReader::fetchHourlySales(const QString &dateStr)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT CAST(strftime('%H', created_at) AS INTEGER) AS hour, "
                  "SUM(total_amount) AS total, COUNT(*) AS count "
                  "FROM orders WHERE DATE(created_at) = ? AND checkout_status = 1 "
                  "GROUP BY hour ORDER BY hour");
    query.addBindValue(dateStr);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["hour"] = query.value("hour");
            item["total_amount"] = query.value("total");
            item["order_count"] = query.value("count");
            list << item;
        }
    }
    emit hourlySalesResult(list);
}

void AsyncDbReader::fetchDailySales(int days)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QVariantList list;
    QSqlQuery query(m_db);
    // 使用递归CTE生成完整的日期序列，LEFT JOIN填充无订单的日期为0
    // 这样趋势图始终有完整的N个数据点，不会因缺失日期导致折线断裂
    QString sql = QString(
        "WITH RECURSIVE date_series(d) AS ("
        "  SELECT DATE('now', '-%1 days')"
        "  UNION ALL"
        "  SELECT DATE(d, '+1 day') FROM date_series WHERE d < DATE('now')"
        ") "
        "SELECT ds.d AS date, "
        "COALESCE(SUM(o.total_amount), 0) AS total, "
        "COUNT(o.id) AS count "
        "FROM date_series ds "
        "LEFT JOIN orders o ON DATE(o.created_at) = ds.d AND o.checkout_status = 1 "
        "GROUP BY ds.d ORDER BY ds.d").arg(days - 1);
    query.prepare(sql);
    if (query.exec()) {
        while (query.next()) {
            QVariantMap item;
            item["date"] = query.value("date");
            item["total_amount"] = query.value("total");
            item["order_count"] = query.value("count");
            list << item;
        }
    } else {
        logError("fetchDailySales");
    }
    emit dailySalesResult(list);
}

void AsyncDbReader::fetchSalesRanking(const QString &dateStr, int limit)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT goods_name, SUM(total_amount) AS total, SUM(weight) AS weight, COUNT(*) AS count "
                  "FROM orders WHERE DATE(created_at) = ? AND checkout_status = 1 "
                  "GROUP BY goods_name ORDER BY total DESC LIMIT ?");
    query.addBindValue(dateStr);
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
    emit salesRankingResult(list);
}

void AsyncDbReader::fetchInterceptedLoss(const QString &dateStr)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    // 拦截损失 = 今日告警数 × 今日平均客单价
    QSqlQuery alarmQ(m_db);
    alarmQ.prepare("SELECT COUNT(*) FROM alarms WHERE DATE(created_at) = ?");
    alarmQ.addBindValue(dateStr);
    int alarmCount = 0;
    if (alarmQ.exec() && alarmQ.next()) alarmCount = alarmQ.value(0).toInt();

    QSqlQuery avgQ(m_db);
    avgQ.prepare("SELECT COALESCE(AVG(total_amount), 0) FROM orders "
                 "WHERE DATE(created_at) = ? AND checkout_status = 1");
    avgQ.addBindValue(dateStr);
    double avgAmount = 35.0; // 默认值
    if (avgQ.exec() && avgQ.next()) {
        double val = avgQ.value(0).toDouble();
        if (val > 0) avgAmount = val;
    }

    double loss = alarmCount * avgAmount;
    emit interceptedLossResult(loss);
}

void AsyncDbReader::fetchRecentAlarms(int count)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

    QVariantList list;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, alarm_type, risk_score, description, status, created_at "
                  "FROM alarms ORDER BY created_at DESC LIMIT ?");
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
    emit recentAlarmsResult(list);
}

void AsyncDbReader::fetchAllGoods()
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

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
    emit allGoodsResult(list);
}

void AsyncDbReader::fetchSearchGoods(const QString &keyword)
{
    if (m_initFailed) return;
    if (!m_initialized) initialize();
    if (!m_db.isOpen()) return;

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
    emit searchGoodsResult(list);
}
