#include "CheckoutService.h"
#include "src/database/DBManager.h"
#include "src/communication/MqttClient.h"
#include <QDateTime>
#include <QUuid>
#include <QDebug>

CheckoutService::CheckoutService(DBManager *db, MqttClient *mqtt, QObject *parent)
    : QObject(parent), m_db(db), m_mqtt(mqtt)
{
    reset();
}

void CheckoutService::updateWeight(double weight)
{
    if (qFuzzyCompare(m_currentWeight, weight)) return;
    m_currentWeight = weight;
    emit weightChanged(m_currentWeight);
    recalculate();
}

void CheckoutService::setGoodsById(int goodsId)
{
    if (!m_db) return;
    QVariantMap goods = m_db->getGoodsById(goodsId);
    if (goods.isEmpty()) {
        qWarning() << "[CheckoutService] 商品不存在:" << goodsId;
        return;
    }
    m_goodsId = goodsId;
    m_goodsName = goods["name"].toString();
    m_unitPrice = goods["price"].toDouble();
    m_goodsImage = goods["image_path"].toString();
    m_goodsCategory = goods["category"].toString();
    m_hasActiveOrder = true;
    m_orderStatus = "待结算";
    emit goodsChanged();
    emit orderStateChanged();
    recalculate();
}

void CheckoutService::setGoodsByBarcode(const QString &barcode)
{
    if (!m_db) return;
    QVariantMap goods = m_db->getGoodsByBarcode(barcode);
    if (goods.isEmpty()) {
        qWarning() << "[CheckoutService] 条码未匹配:" << barcode;
        return;
    }
    setGoodsById(goods["id"].toInt());
}

void CheckoutService::setGoodsByName(const QString &name)
{
    if (!m_db) return;
    QVariantList goodsList = m_db->searchGoods(name);
    if (!goodsList.isEmpty()) {
        setGoodsById(goodsList.first().toMap()["id"].toInt());
    }
}

bool CheckoutService::checkout(int operatorId, const QString &paymentMethod)
{
    if (!m_hasActiveOrder) {
        emit checkoutFailed("无有效订单");
        return false;
    }
    if (m_currentWeight <= 0.0) {
        emit checkoutFailed("重量为零，无法结算");
        return false;
    }

    qint64 startTime = QDateTime::currentMSecsSinceEpoch();
    recalculate();
    QString orderNo = generateOrderNo();

    // 数据库可选：手动添加商品时db可能不可用
    if (m_db) {
        int orderId = m_db->createOrder(orderNo, m_goodsId, m_goodsName,
                                        m_currentWeight, m_unitPrice, m_totalAmount,
                                        operatorId, paymentMethod);
        if (orderId >= 0) {
            qDebug() << "[CheckoutService] 订单已入库:" << orderNo;
        }
    }

    int durationMs = static_cast<int>(QDateTime::currentMSecsSinceEpoch() - startTime);

    // MQTT上报交易数据（使用新的详细上报方法）
    if (m_mqtt) {
        m_mqtt->publishTransaction(orderNo, m_goodsId, m_goodsName,
                                   m_currentWeight, m_unitPrice, m_totalAmount,
                                   paymentMethod, operatorId, "", false, 0.0, durationMs);
    }

    m_orderStatus = "已结算";
    emit orderStateChanged();
    emit checkoutSuccess(orderNo, m_totalAmount);

    qDebug() << "[CheckoutService] 结算成功:" << orderNo << "金额:" << m_totalAmount << "耗时:" << durationMs << "ms";
    return true;
}

void CheckoutService::cancelOrder()
{
    m_hasActiveOrder = false;
    m_orderStatus = "已取消";
    emit orderStateChanged();
    reset();
}

void CheckoutService::reset()
{
    m_goodsId = 0;
    m_goodsName.clear();
    m_goodsImage.clear();
    m_goodsCategory.clear();
    m_unitPrice = 0.0;
    m_currentPrice = 0.0;
    m_totalAmount = 0.0;
    m_hasActiveOrder = false;
    m_orderStatus = "等待商品";
    emit goodsChanged();
    emit priceChanged(0.0);
    emit amountChanged(0.0);
    emit orderStateChanged();
}

void CheckoutService::addManualItem(const QString &name, double weight, double unitPrice)
{
    m_goodsId = 0;
    m_goodsName = name;
    m_unitPrice = unitPrice;
    m_currentWeight = weight;
    m_hasActiveOrder = true;
    m_orderStatus = "待结算";
    recalculate();
    emit goodsChanged();
    emit orderStateChanged();
    emit weightChanged(m_currentWeight);
}

void CheckoutService::recalculate()
{
    m_currentPrice = m_currentWeight * m_unitPrice;
    m_totalAmount = m_currentPrice;
    emit priceChanged(m_currentPrice);
    emit amountChanged(m_totalAmount);
}

QString CheckoutService::generateOrderNo()
{
    return QDateTime::currentDateTime().toString("yyyyMMddHHmmss") +
           QString::number(QDateTime::currentMSecsSinceEpoch() % 10000, 10, 4);
}
