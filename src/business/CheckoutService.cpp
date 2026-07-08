#include "CheckoutService.h"
#include "src/database/DBManager.h"
#include "src/communication/MqttClient.h"
#include "src/utils/Logger.h"
#include <QDateTime>
#include <QUuid>
#include <QDebug>
#include <QTimer>
#include <QJsonObject>
#include <QRandomGenerator>
#include <cmath>

CheckoutService::CheckoutService(DBManager *db, MqttClient *mqtt, QObject *parent)
    : QObject(parent), m_db(db), m_mqtt(mqtt)
{
    reset();
}

void CheckoutService::updateWeight(double weight)
{
    // 数据有效性验证
    if (!std::isfinite(weight) || weight < 0.0) return;
    // qFuzzyCompare 对 0 不可靠，使用加 1.0 的技巧
    if (qFuzzyCompare(1.0 + m_currentWeight, 1.0 + weight)) return;
    m_currentWeight = weight;
    emit weightChanged(m_currentWeight);
    recalculate();

    // 打印重量和价格计算日志 (每次重量变化)
    if (m_hasActiveOrder && m_unitPrice > 0.0 && m_goodsUnit == "kg") {
        Logger::info("CheckoutService", QString("[称重] 商品=%1 重量=%2kg 单价=%3元/kg 应付=%4元")
                      .arg(m_goodsName)
                      .arg(m_currentWeight, 0, 'f', 3)
                      .arg(m_unitPrice, 0, 'f', 2)
                      .arg(m_currentPrice, 0, 'f', 2));
    }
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
    // 从数据库读取计价单位: "kg"=称重, "个"=计件
    m_goodsUnit = goods["unit"].toString();
    if (m_goodsUnit.isEmpty()) m_goodsUnit = "kg";  // 默认按称重
    m_aiRecognized = aiRecognized;
    m_aiConfidence = aiConfidence;
    m_hasActiveOrder = true;
    m_orderStatus = "待结算";
    emit goodsChanged();
    emit orderStateChanged();
    recalculate();

    if (m_goodsUnit == "kg") {
        Logger::info("CheckoutService", QString("[选品] 商品=%1 单价=%2元/kg (称重计价)")
                      .arg(m_goodsName).arg(m_unitPrice, 0, 'f', 2));
    } else {
        Logger::info("CheckoutService", QString("[选品] 商品=%1 单价=%2元/个 (计件计价)")
                      .arg(m_goodsName).arg(m_unitPrice, 0, 'f', 2));
    }
}

bool CheckoutService::setGoodsByBarcode(const QString &barcode)
{
    if (!m_db) return false;
    QVariantMap goods = m_db->getGoodsByBarcode(barcode);
    if (goods.isEmpty()) {
        qWarning() << "[CheckoutService] 条码未匹配:" << barcode;
        return false;
    }
    setGoodsById(goods["id"].toInt());
    return true;
}

void CheckoutService::setGoodsByName(const QString &name)
{
    if (!m_db) return;
    QVariantList goodsList = m_db->searchGoods(name);
    if (!goodsList.isEmpty()) {
        setGoodsById(goodsList.first().toMap()["id"].toInt());
    }
}

// ======================== 购物车操作 ========================

int CheckoutService::findInCart(int goodsId) const
{
    for (int i = 0; i < m_cart.size(); ++i) {
        if (m_cart[i].goodsId == goodsId && goodsId > 0)
            return i;
    }
    return -1;
}

double CheckoutService::calcSubtotal(const CartItem &item)
{
    if (item.unit == "个") {
        return item.unitPrice * item.quantity;
    } else {
        // 称重商品: 重量(kg) × 单价(元/kg)
        return item.weight * item.unitPrice;
    }
}

void CheckoutService::addToCart()
{
    if (!m_hasActiveOrder) {
        qWarning() << "[CheckoutService] 无有效商品，无法加入购物车";
        return;
    }
    if (m_unitPrice <= 0.0) {
        qWarning() << "[CheckoutService] 单价为零，无法加入购物车";
        return;
    }

    // 计件商品不需要重量，称重商品需要重量 > 0
    if (m_goodsUnit == "kg" && m_currentWeight <= 0.0) {
        qWarning() << "[CheckoutService] 重量为零，无法加入购物车";
        return;
    }

    // 查找购物车中是否已存在同一商品
    int existingIdx = findInCart(m_goodsId);

    if (existingIdx >= 0) {
        // ===== 同商品合并: 只更新数量/重量，不新增行 =====
        CartItem &item = m_cart[existingIdx];
        if (item.unit == "个") {
            // 计件商品: 个数 +1
            item.quantity += 1;
        } else {
            // 称重商品: 重量累加, 称重次数 +1
            item.weight += m_currentWeight;
            item.quantity += 1;
        }
        item.subtotal = calcSubtotal(item);

        Logger::info("CheckoutService", QString("[合并购物车] %1 数量=%2 重量=%3kg 单价=%4元 小计=%5元 | 购物车共%6行 总计=%7元")
                      .arg(item.name)
                      .arg(item.quantity)
                      .arg(item.weight, 0, 'f', 3)
                      .arg(item.unitPrice, 0, 'f', 2)
                      .arg(item.subtotal, 0, 'f', 2)
                      .arg(m_cart.size())
                      .arg(m_cartTotal, 0, 'f', 2));
    } else {
        // ===== 新商品: 创建新行 =====
        CartItem item;
        item.goodsId = m_goodsId;
        item.name = m_goodsName;
        item.unit = m_goodsUnit;
        item.unitPrice = m_unitPrice;
        item.aiRecognized = m_aiRecognized;
        item.aiConfidence = m_aiConfidence;

        if (m_goodsUnit == "个") {
            // 计件商品: 默认 1 个
            item.quantity = 1;
            item.weight = 0.0;
        } else {
            // 称重商品: 使用当前重量
            item.weight = m_currentWeight;
            item.quantity = 1;
        }
        item.subtotal = calcSubtotal(item);
        m_cart.append(item);

        if (m_goodsUnit == "个") {
            Logger::info("CheckoutService", QString("[加入购物车] %1 单价=%2元/个 数量=%3 小计=%4元 | 购物车共%5行 总计=%6元")
                          .arg(item.name)
                          .arg(item.unitPrice, 0, 'f', 2)
                          .arg(item.quantity)
                          .arg(item.subtotal, 0, 'f', 2)
                          .arg(m_cart.size())
                          .arg(m_cartTotal, 0, 'f', 2));
        } else {
            Logger::info("CheckoutService", QString("[加入购物车] %1 重量=%2kg 单价=%3元/kg 小计=%4元 | 购物车共%5行 总计=%6元")
                          .arg(item.name)
                          .arg(item.weight, 0, 'f', 3)
                          .arg(item.unitPrice, 0, 'f', 2)
                          .arg(item.subtotal, 0, 'f', 2)
                          .arg(m_cart.size())
                          .arg(m_cartTotal, 0, 'f', 2));
        }
    }

    recalcCartTotal();
    rebuildCartVariantList();
    emit cartChanged();

    // 加入购物车后重置当前商品，准备称下一个
    m_goodsId = 0;
    m_goodsName.clear();
    m_goodsImage.clear();
    m_goodsCategory.clear();
    m_goodsUnit = "kg";
    m_unitPrice = 0.0;
    m_currentPrice = 0.0;
    m_totalAmount = 0.0;
    m_aiRecognized = false;
    m_aiConfidence = 0.0;
    m_hasActiveOrder = false;
    m_orderStatus = "等待商品";
    emit goodsChanged();
    emit priceChanged(0.0);
    emit amountChanged(0.0);
    emit orderStateChanged();
}

void CheckoutService::addCustomToCart(const QString &name, double weightOrQty, double unitPrice, const QString &unit)
{
    if (name.isEmpty() || weightOrQty <= 0.0 || unitPrice <= 0.0) return;

    QString actualUnit = unit.isEmpty() ? "kg" : unit;

    // 手动添加的商品 goodsId=0，不参与合并 (每次手动添加视为独立行)
    CartItem item;
    item.goodsId = 0;
    item.name = name;
    item.unit = actualUnit;
    item.unitPrice = unitPrice;

    if (actualUnit == "个") {
        item.quantity = static_cast<int>(weightOrQty);
        item.weight = 0.0;
    } else {
        item.weight = weightOrQty;
        item.quantity = 1;
    }
    item.subtotal = calcSubtotal(item);
    m_cart.append(item);

    recalcCartTotal();
    rebuildCartVariantList();
    emit cartChanged();

    if (actualUnit == "个") {
        Logger::info("CheckoutService", QString("[手动加入购物车] %1 单价=%2元/个 数量=%3 小计=%4元 | 购物车共%5行 总计=%6元")
                      .arg(name)
                      .arg(unitPrice, 0, 'f', 2)
                      .arg(item.quantity)
                      .arg(item.subtotal, 0, 'f', 2)
                      .arg(m_cart.size())
                      .arg(m_cartTotal, 0, 'f', 2));
    } else {
        Logger::info("CheckoutService", QString("[手动加入购物车] %1 重量=%2kg 单价=%3元/kg 小计=%4元 | 购物车共%5行 总计=%6元")
                      .arg(name)
                      .arg(weightOrQty, 0, 'f', 3)
                      .arg(unitPrice, 0, 'f', 2)
                      .arg(item.subtotal, 0, 'f', 2)
                      .arg(m_cart.size())
                      .arg(m_cartTotal, 0, 'f', 2));
    }
}

void CheckoutService::removeFromCart(int index)
{
    if (index < 0 || index >= m_cart.size()) return;
    QString name = m_cart[index].name;
    m_cart.removeAt(index);
    recalcCartTotal();
    rebuildCartVariantList();
    emit cartChanged();
    Logger::info("CheckoutService", QString("[移除购物车] %1 | 剩余%2行 总计=%3元")
                  .arg(name).arg(m_cart.size()).arg(m_cartTotal, 0, 'f', 2));
}

void CheckoutService::clearCart()
{
    m_cart.clear();
    m_cartTotal = 0.0;
    m_cartItems.clear();
    emit cartChanged();
    Logger::info("CheckoutService", "购物车已清空");
}

void CheckoutService::recalcCartTotal()
{
    m_cartTotal = 0.0;
    for (const auto &item : m_cart) {
        m_cartTotal += item.subtotal;
    }
}

void CheckoutService::rebuildCartVariantList()
{
    m_cartItems.clear();
    for (int i = 0; i < m_cart.size(); i++) {
        const auto &item = m_cart[i];
        QVariantMap map;
        map["index"] = i;
        map["name"] = item.name;
        map["unit"] = item.unit;
        map["unitPrice"] = item.unitPrice;
        map["subtotal"] = item.subtotal;
        map["quantity"] = item.quantity;
        map["weight"] = item.weight;
        map["isPricedByWeight"] = (item.unit == "kg");

        if (item.unit == "个") {
            // 计件商品显示
            map["qtyText"] = QString::number(item.quantity) + " 个";
            map["weightText"] = QString::number(item.quantity) + " 个";
            map["unitPriceText"] = "¥" + QString::number(item.unitPrice, 'f', 2) + "/个";
        } else {
            // 称重商品显示
            map["qtyText"] = QString::number(item.weight, 'f', 3) + " kg";
            map["weightText"] = QString::number(item.weight, 'f', 3) + " kg";
            map["unitPriceText"] = "¥" + QString::number(item.unitPrice, 'f', 2) + "/kg";
        }
        map["subtotalText"] = "¥" + QString::number(item.subtotal, 'f', 2);
        m_cartItems.append(map);
    }
}

// ======================== 结算 ========================

bool CheckoutService::checkout(int operatorId, const QString &paymentMethod)
{
    // 优先从购物车结算多个商品
    if (m_cart.isEmpty()) {
        // 购物车为空时，使用单商品结算（兼容旧流程）
        if (!m_hasActiveOrder) {
            emit checkoutFailed("无有效订单");
            return false;
        }
        // 称重商品需要重量 > 0
        if (m_goodsUnit == "kg" && m_currentWeight <= 0.0) {
            emit checkoutFailed("重量为零，无法结算");
            return false;
        }
        // 将当前商品加入购物车再结算
        addToCart();
    }

    if (m_cart.isEmpty()) {
        emit checkoutFailed("购物车为空");
        return false;
    }

    if (m_checkoutInProgress.exchange(true)) {
        qDebug() << "[CheckoutService] 结算进行中，忽略重复请求";
        return false;
    }

    emit checkoutBusyChanged();

    QString orderNo = generateOrderNo();
    double totalAmount = m_cartTotal;
    int itemCount = m_cart.size();

    Logger::info("CheckoutService", QString("[结算开始] 订单=%1 共%2行 总计=%3元 支付=%4")
                  .arg(orderNo).arg(itemCount).arg(totalAmount, 0, 'f', 2).arg(paymentMethod));

    // 捕获购物车数据（按值拷贝）
    QList<CartItem> cartSnapshot = m_cart;

    // 立即通知 UI
    m_orderStatus = "结算中";
    emit orderStateChanged();
    emit checkoutStarted();

    // 异步写入数据库
    QTimer::singleShot(0, this, [this, orderNo, cartSnapshot, totalAmount,
                                  itemCount, operatorId, paymentMethod]() {
        bool dbOk = true;
        if (m_db) {
            for (const auto &item : cartSnapshot) {
                // weight 字段: 称重商品存实际重量, 计件商品存数量(兼容旧数据库 schema)
                double dbWeight = (item.unit == "个") ? item.quantity : item.weight;
                int orderId = m_db->createOrder(orderNo, item.goodsId, item.name,
                                                 dbWeight, item.unitPrice,
                                                 item.subtotal, operatorId, paymentMethod,
                                                 item.quantity, item.unit);
                if (orderId < 0) {
                    dbOk = false;
                    break;
                }
            }
        }

        if (!dbOk) {
            m_checkoutInProgress = false;
            m_orderStatus = "结算失败";
            emit orderStateChanged();
            emit checkoutBusyChanged();
            emit checkoutFailed("数据库写入失败");
            return;
        }

        // MQTT 发布: 逐条上报每个商品 (立即发布，QoS 1 保证可靠投递)
        if (m_mqtt) {
            for (const auto &item : cartSnapshot) {
                double dbWeight = (item.unit == "个") ? item.quantity : item.weight;
                m_mqtt->publishTransaction(orderNo, item.goodsId, item.name,
                                           dbWeight, item.unitPrice,
                                           item.subtotal, paymentMethod, operatorId,
                                           "", item.aiRecognized, item.aiConfidence, 0,
                                           item.quantity, item.unit,
                                           /*category*/ QStringLiteral(""));
            }
            // 发送订单汇总消息 (整个订单的总金额和商品数)
            QJsonObject summary;
            summary["order_no"] = orderNo;
            summary["total_amount"] = totalAmount;
            summary["item_count"] = itemCount;
            summary["payment_method"] = paymentMethod;
            summary["operator_id"] = operatorId;
            summary["timestamp"] = QDateTime::currentDateTime().toString(Qt::ISODate);
            m_mqtt->publishCustom("/store/order_summary", summary);
            Logger::info("CheckoutService", QString("[订单汇总上报] %1 共%2件 总计=%3元")
                          .arg(orderNo).arg(itemCount).arg(totalAmount, 0, 'f', 2));
        }

        m_orderStatus = "已结算";
        emit orderStateChanged();
        m_checkoutInProgress = false;
        emit checkoutBusyChanged();
        emit checkoutSuccess(orderNo, totalAmount);

        Logger::info("CheckoutService", QString("[结算完成] 订单=%1 共%2行 总计=%3元")
                      .arg(orderNo).arg(itemCount).arg(totalAmount, 0, 'f', 2));

        // 清空购物车
        m_cart.clear();
        m_cartTotal = 0.0;
        m_cartItems.clear();
        emit cartChanged();
    });

    return true;
}

void CheckoutService::cancelOrder()
{
    m_hasActiveOrder = false;
    m_orderStatus = "已取消";
    emit orderStateChanged();
    // 取消订单同时清空购物车
    clearCart();
    reset();
}

void CheckoutService::reset()
{
    m_goodsId = 0;
    m_goodsName.clear();
    m_goodsImage.clear();
    m_goodsCategory.clear();
    m_goodsUnit = "kg";
    m_unitPrice = 0.0;
    m_currentPrice = 0.0;
    m_totalAmount = 0.0;
    m_currentWeight = 0.0;
    m_aiRecognized = false;
    m_aiConfidence = 0.0;
    m_checkoutInProgress = false;
    m_hasActiveOrder = false;
    m_orderStatus = "等待商品";
    // 重置同时清空购物车
    m_cart.clear();
    m_cartTotal = 0.0;
    m_cartItems.clear();
    emit goodsChanged();
    emit priceChanged(0.0);
    emit amountChanged(0.0);
    emit weightChanged(0.0);
    emit orderStateChanged();
    emit cartChanged();
}

void CheckoutService::addManualItem(const QString &name, double weight, double unitPrice)
{
    m_goodsId = 0;
    m_goodsName = name;
    m_unitPrice = unitPrice;
    m_goodsUnit = "kg";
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
    if (m_goodsUnit == "个") {
        // 计件商品: 价格 = 单价 × 1 (每次识别为1个)
        m_currentPrice = m_unitPrice;
    } else {
        // 称重商品: 价格 = 重量(kg) × 单价(元/kg)
        // 水果类按 1000g(=1kg) 多少钱计算，重量单位为 kg，直接相乘
        m_currentPrice = m_currentWeight * m_unitPrice;
    }
    m_totalAmount = m_currentPrice;
    emit priceChanged(m_currentPrice);
    emit amountChanged(m_totalAmount);
}

QString CheckoutService::generateOrderNo()
{
    // 加入随机后缀防止同一秒内碰撞
    // 格式: yyyyMMddHHmmss + 毫秒尾数(4位) + 随机数(2位)
    return QDateTime::currentDateTime().toString("yyyyMMddHHmmss") +
           QString("%1").arg(QDateTime::currentMSecsSinceEpoch() % 10000, 4, 10, QLatin1Char('0')) +
           QString("%1").arg(QRandomGenerator::global()->bounded(100), 2, 10, QLatin1Char('0'));
}
