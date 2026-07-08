#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariantMap>
#include <QVariantList>
#include <QMutex>
#include <QDateTime>

class DBManager : public QObject
{
    Q_OBJECT

public:
    static DBManager* instance();
    static void release();

    // 初始化与关闭
    bool initDatabase(const QString &dbPath);
    void closeDatabase();
    bool isConnected() const;
    Q_INVOKABLE bool isDatabaseConnected() const;

    // 商品 CRUD
    Q_INVOKABLE int insertGoods(const QString &name, double price,
                    const QString &category, const QString &unit,
                    const QString &imagePath, const QString &barcode);
    // 指定 ID 插入商品（用于 Web→Qt 远程同步，保持 ID 一致）
    Q_INVOKABLE int insertGoodsWithId(int id, const QString &name, double price,
                    const QString &category, const QString &unit,
                    const QString &imagePath, const QString &barcode);
    Q_INVOKABLE bool updateGoods(int id, const QVariantMap &fields, int operatorId = 0);
    Q_INVOKABLE bool deleteGoods(int id);
    Q_INVOKABLE QVariantMap getGoodsById(int id);
    Q_INVOKABLE QVariantMap getGoodsByBarcode(const QString &barcode);
    Q_INVOKABLE QVariantList getAllGoods();
    Q_INVOKABLE QVariantList searchGoods(const QString &keyword);

    // 订单
    Q_INVOKABLE int createOrder(const QString &orderNo, int goodsId,
                    const QString &goodsName, double weight,
                    double unitPrice, double totalAmount,
                    int operatorId, const QString &paymentMethod = "cash",
                    int quantity = 1, const QString &unit = "kg");
    Q_INVOKABLE bool updateOrderStatus(int orderId, int status);
    Q_INVOKABLE QVariantMap getOrderById(int orderId);
    Q_INVOKABLE QVariantList getOrdersByDate(const QDate &date);
    Q_INVOKABLE QVariantList getRecentOrders(int count = 20);
    Q_INVOKABLE QVariantList getOrdersByStatus(int status);

    // 告警
    Q_INVOKABLE int insertAlarm(const QString &alarmType, double riskScore,
                    double weightData, const QString &captureImg,
                    const QString &sensorData, const QString &description);
    Q_INVOKABLE bool updateAlarmStatus(int alarmId, int status, int operatorId = 0);
    Q_INVOKABLE QVariantList getAlarmsByDate(const QDate &date);
    Q_INVOKABLE QVariantList getRecentAlarms(int count = 50);
    Q_INVOKABLE QVariantList getAlarmsByType(const QString &type);
    Q_INVOKABLE int getAlarmCountToday();
    Q_INVOKABLE int getTotalOrderCount();

    // 环境数据
    Q_INVOKABLE int insertEnvironment(double temperature, double humidity,
                          const QString &deviceId = "K1_MAIN");
    Q_INVOKABLE QVariantMap getLatestEnvironment();
    Q_INVOKABLE QVariantList getEnvironmentByDate(const QDate &date);

    // 统计
    Q_INVOKABLE double getTodaySalesAmount();
    Q_INVOKABLE int getTodayOrderCount();
    Q_INVOKABLE QVariantList getSalesRanking(const QDate &date, int limit = 10);
    Q_INVOKABLE QVariantList getHourlySales(const QDate &date);
    Q_INVOKABLE QVariantList getDailySales(int days = 7);

    // 批量同步数据获取（供MQTT全量同步使用）
    Q_INVOKABLE QVariantList getRecentOrdersForSync(int days = 7);
    Q_INVOKABLE QVariantList getRecentAlarmsForSync(int days = 7);

    // 用户
    Q_INVOKABLE QVariantMap authenticateUser(const QString &username, const QString &password);

signals:
    void databaseError(const QString &error);
    void connectionChanged(bool connected);

private:
    explicit DBManager(QObject *parent = nullptr);
    ~DBManager();
    DBManager(const DBManager &) = delete;
    DBManager &operator=(const DBManager &) = delete;

    bool createTables();
    bool executeSql(const QString &sql);
    QSqlQuery prepareQuery(const QString &sql);
    void logError(const QString &operation, const QSqlError &error);
    void seedDemoData(); // 初始化演示数据（6天历史订单+告警）

    // 优化：统计缓存相关方法
    void updateStatsCache();
    void invalidateStatsCache();
    
    struct StatsCache {
        int todayOrders = 0;
        double todaySales = 0.0;
        int todayAlarms = 0;
        qint64 lastUpdateTime = 0;
        qint64 cacheValidityMs = 5000; // 缓存有效期5秒
    };

    static DBManager *s_instance;
    QSqlDatabase m_db;
    mutable QMutex m_mutex;
    bool m_connected = false;
    
    // 优化：统计缓存
    StatsCache m_statsCache;
};

#endif // DBMANAGER_H
