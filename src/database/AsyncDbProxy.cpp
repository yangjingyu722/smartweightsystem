#include "AsyncDbProxy.h"
#include "AsyncDbReader.h"

#include <QMetaObject>

AsyncDbProxy::AsyncDbProxy(AsyncDbReader *worker, QObject *parent)
    : QObject(parent)
    , m_worker(worker)
{
    if (!m_worker) {
        return;
    }

    connect(m_worker, &AsyncDbReader::statsResult,
            this, &AsyncDbProxy::statsResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::recentOrdersResult,
            this, &AsyncDbProxy::recentOrdersResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::totalOrderCountResult,
            this, &AsyncDbProxy::totalOrderCountResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::hourlySalesResult,
            this, &AsyncDbProxy::hourlySalesResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::dailySalesResult,
            this, &AsyncDbProxy::dailySalesResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::salesRankingResult,
            this, &AsyncDbProxy::salesRankingResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::interceptedLossResult,
            this, &AsyncDbProxy::interceptedLossResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::recentAlarmsResult,
            this, &AsyncDbProxy::recentAlarmsResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::allGoodsResult,
            this, &AsyncDbProxy::allGoodsResult, Qt::QueuedConnection);
    connect(m_worker, &AsyncDbReader::searchGoodsResult,
            this, &AsyncDbProxy::searchGoodsResult, Qt::QueuedConnection);
}

void AsyncDbProxy::refreshStats()
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "refreshStats", Qt::QueuedConnection);
    }
}

void AsyncDbProxy::fetchRecentOrders(int count)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchRecentOrders", Qt::QueuedConnection,
                                  Q_ARG(int, count));
    }
}

void AsyncDbProxy::fetchTotalOrderCount()
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchTotalOrderCount", Qt::QueuedConnection);
    }
}

void AsyncDbProxy::fetchHourlySales(const QString &dateStr)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchHourlySales", Qt::QueuedConnection,
                                  Q_ARG(QString, dateStr));
    }
}

void AsyncDbProxy::fetchDailySales(int days)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchDailySales", Qt::QueuedConnection,
                                  Q_ARG(int, days));
    }
}

void AsyncDbProxy::fetchSalesRanking(const QString &dateStr, int limit)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchSalesRanking", Qt::QueuedConnection,
                                  Q_ARG(QString, dateStr), Q_ARG(int, limit));
    }
}

void AsyncDbProxy::fetchInterceptedLoss(const QString &dateStr)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchInterceptedLoss", Qt::QueuedConnection,
                                  Q_ARG(QString, dateStr));
    }
}

void AsyncDbProxy::fetchRecentAlarms(int count)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchRecentAlarms", Qt::QueuedConnection,
                                  Q_ARG(int, count));
    }
}

void AsyncDbProxy::fetchAllGoods()
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchAllGoods", Qt::QueuedConnection);
    }
}

void AsyncDbProxy::fetchSearchGoods(const QString &keyword)
{
    if (m_worker) {
        QMetaObject::invokeMethod(m_worker, "fetchSearchGoods", Qt::QueuedConnection,
                                  Q_ARG(QString, keyword));
    }
}
