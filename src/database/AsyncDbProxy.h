#ifndef ASYNCDBPROXY_H
#define ASYNCDBPROXY_H

#include <QObject>
#include <QPointer>
#include <QVariantList>

class AsyncDbReader;

// QML 只能安全地访问 UI 线程里的 QObject。
// 该代理位于主线程，将 QML 请求转发到后台线程中的 AsyncDbReader。
class AsyncDbProxy : public QObject
{
    Q_OBJECT

public:
    explicit AsyncDbProxy(AsyncDbReader *worker, QObject *parent = nullptr);

    Q_INVOKABLE void refreshStats();
    Q_INVOKABLE void fetchRecentOrders(int count);
    Q_INVOKABLE void fetchTotalOrderCount();
    Q_INVOKABLE void fetchHourlySales(const QString &dateStr);
    Q_INVOKABLE void fetchDailySales(int days);
    Q_INVOKABLE void fetchSalesRanking(const QString &dateStr, int limit);
    Q_INVOKABLE void fetchInterceptedLoss(const QString &dateStr);
    Q_INVOKABLE void fetchRecentAlarms(int count);
    Q_INVOKABLE void fetchAllGoods();
    Q_INVOKABLE void fetchSearchGoods(const QString &keyword);

signals:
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
    QPointer<AsyncDbReader> m_worker;
};

#endif // ASYNCDBPROXY_H
