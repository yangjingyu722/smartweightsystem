#ifndef CHECKOUTSERVICE_H
#define CHECKOUTSERVICE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <atomic>

class DBManager;
class MqttClient;

class CheckoutService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double currentWeight READ currentWeight NOTIFY weightChanged)
    Q_PROPERTY(double currentPrice READ currentPrice NOTIFY priceChanged)
    Q_PROPERTY(double totalAmount READ totalAmount NOTIFY amountChanged)
    Q_PROPERTY(QString currentGoodsName READ currentGoodsName NOTIFY goodsChanged)
    Q_PROPERTY(double unitPrice READ unitPrice NOTIFY goodsChanged)
    Q_PROPERTY(QString goodsUnit READ goodsUnit NOTIFY goodsChanged)
    Q_PROPERTY(bool isPricedByWeight READ isPricedByWeight NOTIFY goodsChanged)
    Q_PROPERTY(QString goodsImage READ goodsImage NOTIFY goodsChanged)
    Q_PROPERTY(bool hasActiveOrder READ hasActiveOrder NOTIFY orderStateChanged)
    Q_PROPERTY(QString orderStatus READ orderStatus NOTIFY orderStateChanged)
    Q_PROPERTY(double confidence READ confidence NOTIFY goodsChanged)
    Q_PROPERTY(bool aiRecognized READ aiRecognized NOTIFY goodsChanged)
    Q_PROPERTY(bool isCheckoutBusy READ isCheckoutBusy NOTIFY checkoutBusyChanged)
    Q_PROPERTY(QVariantList cartItems READ cartItems NOTIFY cartChanged)
    Q_PROPERTY(double cartTotal READ cartTotal NOTIFY cartChanged)
    Q_PROPERTY(int cartCount READ cartCount NOTIFY cartChanged)

public:
    explicit CheckoutService(DBManager *db, MqttClient *mqtt, QObject *parent = nullptr);

    Q_INVOKABLE void updateWeight(double weight);
    Q_INVOKABLE void setGoodsById(int goodsId, bool aiRecognized = false, double aiConfidence = 0.0);
    Q_INVOKABLE bool setGoodsByBarcode(const QString &barcode);
    Q_INVOKABLE void setGoodsByName(const QString &name);
    Q_INVOKABLE bool checkout(int operatorId = 1, const QString &paymentMethod = "cash");
    Q_INVOKABLE void cancelOrder();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void addManualItem(const QString &name, double weight, double unitPrice);

    // ===== 购物车操作 =====
    // 将当前商品加入购物车 (称重商品: 重量×单价; 计件商品: 个数×单价)
    // 同一商品多次添加时自动合并: 称重商品累加重量, 计件商品累加个数
    Q_INVOKABLE void addToCart();
    // 手动添加指定商品到购物车 (unit: "kg"=称重 或 "个"=计件)
    Q_INVOKABLE void addCustomToCart(const QString &name, double weightOrQty, double unitPrice, const QString &unit = "kg");
    // 从购物车移除指定索引的商品
    Q_INVOKABLE void removeFromCart(int index);
    // 清空购物车
    Q_INVOKABLE void clearCart();

    double currentWeight() const { return m_currentWeight; }
    double currentPrice() const { return m_currentPrice; }
    double totalAmount() const { return m_totalAmount; }
    QString currentGoodsName() const { return m_goodsName; }
    double unitPrice() const { return m_unitPrice; }
    QString goodsUnit() const { return m_goodsUnit; }
    bool isPricedByWeight() const { return m_goodsUnit == "kg"; }
    QString goodsImage() const { return m_goodsImage; }
    bool hasActiveOrder() const { return m_hasActiveOrder; }
    QString orderStatus() const { return m_orderStatus; }
    double confidence() const { return m_aiConfidence; }
    bool aiRecognized() const { return m_aiRecognized; }
    bool isCheckoutBusy() const { return m_checkoutInProgress.load(); }

    // 购物车
    QVariantList cartItems() const { return m_cartItems; }
    double cartTotal() const { return m_cartTotal; }
    int cartCount() const { return m_cartItems.size(); }

signals:
    void weightChanged(double weight);
    void priceChanged(double price);
    void amountChanged(double amount);
    void goodsChanged();
    void orderStateChanged();
    void checkoutStarted();
    void checkoutSuccess(const QString &orderNo, double amount);
    void checkoutFailed(const QString &reason);
    void checkoutBusyChanged();
    void cartChanged();

private:
    void recalculate();
    QString generateOrderNo();

    DBManager *m_db = nullptr;
    MqttClient *m_mqtt = nullptr;

    double m_currentWeight = 0.0;
    double m_unitPrice = 0.0;
    double m_currentPrice = 0.0;
    double m_totalAmount = 0.0;
    int m_goodsId = 0;
    QString m_goodsName;
    QString m_goodsImage;
    QString m_goodsCategory;
    QString m_goodsUnit = "kg";   // "kg" = 称重计价, "个" = 计件计价
    bool m_hasActiveOrder = false;
    QString m_orderStatus;
    bool m_aiRecognized = false;
    double m_aiConfidence = 0.0;

    std::atomic<bool> m_checkoutInProgress{false};

    // ===== 购物车 =====
    struct CartItem {
        int goodsId = 0;
        QString name;
        QString unit;           // "kg" = 称重, "个" = 计件
        double unitPrice = 0.0; // 元/kg 或 元/个
        double weight = 0.0;    // kg (称重商品用)
        int quantity = 1;       // 数量 (计件商品=个数, 称重商品=称重次数)
        double subtotal = 0.0;  // 元
        bool aiRecognized = false;
        double aiConfidence = 0.0;
    };
    QList<CartItem> m_cart;
    QVariantList m_cartItems;      // QML 绑定用的 QVariantList
    double m_cartTotal = 0.0;

    void rebuildCartVariantList();
    void recalcCartTotal();
    // 查找购物车中是否已存在指定 goodsId 的商品，返回索引 (-1=不存在)
    int findInCart(int goodsId) const;
    // 计算单个 CartItem 的小计
    static double calcSubtotal(const CartItem &item);
};

#endif // CHECKOUTSERVICE_H
