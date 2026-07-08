#ifndef ASYNCDBREADER_H
#define ASYNCDBREADER_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QSqlDatabase>
#include <QDate>

// 后台线程异步数据库读取器
// 在独立线程中运行，拥有独立的 SQLite 连接，避免阻塞 UI 线程
// 用于统计查询、历史记录加载等耗时操作
class AsyncDbReader : public QObject
{
    Q_OBJECT

public:
    explicit AsyncDbReader(const QString &dbPath, QObject *parent = nullptr);
    ~AsyncDbReader();

    // 初始化后台数据库连接（在 moveToThread 后由 main 调用）
    Q_INVOKABLE void initialize();

signals:
    // 统计结果信号（供 main.cpp 更新 MQTT 心跳数据）
    void statsResult(int orders, double sales, int alarms);

    // 订单查询结果（供 SalesHistoryPage 使用）
    void recentOrdersResult(const QVariantList &orders);
    void totalOrderCountResult(int count);

    // AI 统计页面数据（供 AIStatsPage 使用）
    void hourlySalesResult(const QVariantList &data);
    void dailySalesResult(const QVariantList &data);
    void salesRankingResult(const QVariantList &data);
    void interceptedLossResult(double loss);

    // 告警查询结果（供 AlarmPage 使用）
    void recentAlarmsResult(const QVariantList &alarms);

    // 商品查询结果（供 WarehouseService 使用）
    void allGoodsResult(const QVariantList &goods);
    void searchGoodsResult(const QVariantList &goods);

public slots:
    // 触发统计刷新（一次查询获取订单数+销售额+告警数）
    void refreshStats();

    // 订单查询
    void fetchRecentOrders(int count);
    void fetchTotalOrderCount();

    // AI 统计页面数据查询
    void fetchHourlySales(const QString &dateStr);
    void fetchDailySales(int days);
    void fetchSalesRanking(const QString &dateStr, int limit);
    void fetchInterceptedLoss(const QString &dateStr);

    // 告警查询
    void fetchRecentAlarms(int count);

    // 商品查询
    void fetchAllGoods();
    void fetchSearchGoods(const QString &keyword);

private:
    QString m_dbPath;
    QSqlDatabase m_db;
    bool m_initialized = false;
    bool m_initFailed = false;

    void logError(const QString &operation);
};

#endif // ASYNCDBREADER_H
