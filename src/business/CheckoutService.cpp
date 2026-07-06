#include "CheckoutService.h"
#include "src/database/DBManager.h"
#include "src/communication/MqttClient.h"
#include <QDateTime>
#include <QUuid>
#include <QDebug>
#include <QTimer>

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

void CheckoutService::setGoodsById(int goodsId, bool aiRecognized, double aiConfidence)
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
    m_aiRecognized = aiRecognized;
    m_aiConfidence = aiConfidence;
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
    if (m_checkoutInProgress.exchange(true)) {
        qDebug() << "[CheckoutService] 结算进行中，忽略重复请求";
        return false;
    }

    emit checkoutBusyChanged();

    recalculate();
    QString orderNo = generateOrderNo();

    // 捕获所有需要的值（按值拷贝），避免在异步回调中访问成员变量时发生竞争
    int goodsId = m_goodsId;
    QString goodsName = m_goodsName;
    double weight = m_currentWeight;
    double unitPrice = m_unitPrice;
    double totalAmount = m_totalAmount;
    bool aiRecognized = m_aiRecognized;
    double aiConfidence = m_aiConfidence;

    if (weight <= 0.0 || weight > 100.0) {
        m_checkoutInProgress = false;
        emit checkoutBusyChanged();
        emit checkoutFailed("重量异常(0-100kg)");
        return false;
    }

    if (goodsId <= 0) {
        m_checkoutInProgress = false;
        emit checkoutBusyChanged();
        emit checkoutFailed("未识别商品");
        return false;
    }

    // 立即通知 UI 结算已开始（显示加载状态）
    m_orderStatus = "结算中";
    emit orderStateChanged();
    emit checkoutStarted();

    // 优化：将 DB 写入延迟到下一个事件循环，让 UI 先渲染加载状态
    // SQLite INSERT 通常 < 5ms，但如果有锁竞争也不会导致界面卡死
    QTimer::singleShot(0, this, [this, orderNo, goodsId, goodsName, weight,
                                  unitPrice, totalAmount, operatorId,
                                  paymentMethod, aiRecognized, aiConfidence]() {
        bool dbOk = true;
        if (m_db) {
            int orderId = m_db->createOrder(orderNo, goodsId, goodsName, weight,
                                             unitPrice, totalAmount, operatorId, paymentMethod);
            dbOk = (orderId >= 0);
        }

        if (!dbOk) {
            m_checkoutInProgress = false;
            m_hasActiveOrder = false;
            m_orderStatus = "结算失败";
            emit orderStateChanged();
            emit checkoutBusyChanged();
            emit checkoutFailed("数据库写入失败");
            return;
        }

        // MQTT 发布异步执行，不阻塞 UI
        if (m_mqtt) {
            QTimer::singleShot(100, this, [this, orderNo, goodsId, goodsName,
                                            weight, unitPrice, totalAmount,
                                            operatorId, paymentMethod,
                                            aiRecognized, aiConfidence]() {
                m_mqtt->publishTransaction(orderNo, goodsId, goodsName, weight,
                                           unitPrice, totalAmount,
                                           paymentMethod, operatorId, "",
                                           aiRecognized, aiConfidence, 0);
            });
        }

        m_orderStatus = "已结算";
        emit orderStateChanged();
        m_checkoutInProgress = false;
        emit checkoutBusyChanged();
        emit checkoutSuccess(orderNo, totalAmount);
        qDebug() << "[CheckoutService] 订单已结算:" << orderNo << "金额:" << totalAmount;
    });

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
    m_aiRecognized = false;
    m_aiConfidence = 0.0;
    m_checkoutInProgress = false;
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
           QString("%1").arg(QDateTime::currentMSecsSinceEpoch() % 10000, 4, 10, QLatin1Char('0'));
}
