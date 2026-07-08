#ifndef DBSIGNALPROXY_H
#define DBSIGNALPROXY_H

#include <QObject>
#include <QVariantList>

class AsyncDbReader;

// 主线程信号代理：桥接后台线程 AsyncDbReader 与 QML
// QML 不能直接连接不同线程的对象，此代理解决跨线程信号连接问题
// 所有方法通过 QueuedConnection 转发到后台线程，结果信号在主线程发出
class DbSignalProxy : public QObject
{
    Q_OBJECT

public:
    explicit DbSignalProxy(AsyncDbReader *reader, QObject *parent = nullptr);

    // 供 QML 调用的方法（转发到后台线程）
    Q_INVOKABLE void fetchRecentOrders(int count);
    Q_INVOKABLE void fetchTotalOrderCount();
    Q_INVOKABLE void fetchHourlySales(const QString &dateStr);
    Q_INVOKABLE void fetchDailySales(int days);
    Q_INVOKABLE void fetchSalesRanking(const QString &dateStr, int limit);
    Q_INVOKABLE void fetchInterceptedLoss(const QString &dateStr);
    Q_INVOKABLE void fetchRecentAlarms(int count);
    Q_INVOKABLE void fetchAllGoods();
    Q_INVOKABLE void fetchSearchGoods(const QString &keyword);
    Q_INVOKABLE void refreshStats();

signals:
    // 与 AsyncDbReader 完全一致的信号（在主线程发出，QML 可安全连接）
    void statsResult(int orders, double sales, int alarms);
    void recentOrdersResult(const QVariantList &orders);
    void totalOrderCountResult(int count);
    void hourlySalesResult(const QVariantList &data);
    void dailySalesResult(const QVariantList &data);
    void salesRankingResult(const QVariantList &data);
    void interceptedLossResult(double loss);
    void recentAlarmsResult(const QVariantList &alarms);
    void allGoodsResult(const QVariantList &goods);
    void searchGoodsResult(const QVariantList &goods);

private:
    AsyncDbReader *m_reader;
};

#endif // DBSIGNALPROXY_H
