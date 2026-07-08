#include "DbSignalProxy.h"
#include "AsyncDbReader.h"
#include <QMetaObject>
#include <QThread>

DbSignalProxy::DbSignalProxy(AsyncDbReader *reader, QObject *parent)
    : QObject(parent), m_reader(reader)
{
    // 将后台线程的信号通过 QueuedConnection 转发到主线程的代理信号
    // 这些连接自动处理跨线程信号传递
    connect(m_reader, &AsyncDbReader::statsResult,
            this, &DbSignalProxy::statsResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::recentOrdersResult,
            this, &DbSignalProxy::recentOrdersResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::totalOrderCountResult,
            this, &DbSignalProxy::totalOrderCountResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::hourlySalesResult,
            this, &DbSignalProxy::hourlySalesResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::dailySalesResult,
            this, &DbSignalProxy::dailySalesResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::salesRankingResult,
            this, &DbSignalProxy::salesRankingResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::interceptedLossResult,
            this, &DbSignalProxy::interceptedLossResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::recentAlarmsResult,
            this, &DbSignalProxy::recentAlarmsResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::allGoodsResult,
            this, &DbSignalProxy::allGoodsResult, Qt::QueuedConnection);
    connect(m_reader, &AsyncDbReader::searchGoodsResult,
            this, &DbSignalProxy::searchGoodsResult, Qt::QueuedConnection);
}

// 所有方法通过 QueuedConnection 转发到后台线程的 AsyncDbReader 槽函数

void DbSignalProxy::fetchRecentOrders(int count)
{
    QMetaObject::invokeMethod(m_reader, "fetchRecentOrders",
                              Qt::QueuedConnection, Q_ARG(int, count));
}

void DbSignalProxy::fetchTotalOrderCount()
{
    QMetaObject::invokeMethod(m_reader, "fetchTotalOrderCount", Qt::QueuedConnection);
}

void DbSignalProxy::fetchHourlySales(const QString &dateStr)
{
    QMetaObject::invokeMethod(m_reader, "fetchHourlySales",
                              Qt::QueuedConnection, Q_ARG(QString, dateStr));
}

void DbSignalProxy::fetchDailySales(int days)
{
    QMetaObject::invokeMethod(m_reader, "fetchDailySales",
                              Qt::QueuedConnection, Q_ARG(int, days));
}

void DbSignalProxy::fetchSalesRanking(const QString &dateStr, int limit)
{
    QMetaObject::invokeMethod(m_reader, "fetchSalesRanking",
                              Qt::QueuedConnection,
                              Q_ARG(QString, dateStr), Q_ARG(int, limit));
}

void DbSignalProxy::fetchInterceptedLoss(const QString &dateStr)
{
    QMetaObject::invokeMethod(m_reader, "fetchInterceptedLoss",
                              Qt::QueuedConnection, Q_ARG(QString, dateStr));
}

void DbSignalProxy::fetchRecentAlarms(int count)
{
    QMetaObject::invokeMethod(m_reader, "fetchRecentAlarms",
                              Qt::QueuedConnection, Q_ARG(int, count));
}

void DbSignalProxy::fetchAllGoods()
{
    QMetaObject::invokeMethod(m_reader, "fetchAllGoods", Qt::QueuedConnection);
}

void DbSignalProxy::fetchSearchGoods(const QString &keyword)
{
    QMetaObject::invokeMethod(m_reader, "fetchSearchGoods",
                              Qt::QueuedConnection, Q_ARG(QString, keyword));
}

void DbSignalProxy::refreshStats()
{
    QMetaObject::invokeMethod(m_reader, "refreshStats", Qt::QueuedConnection);
}
