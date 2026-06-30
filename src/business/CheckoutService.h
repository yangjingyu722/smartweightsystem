#ifndef CHECKOUTSERVICE_H
#define CHECKOUTSERVICE_H

#include <QObject>
#include <QTimer>
#include <QThread>

class DBManager;
class MqttClient;

// 结算业务服务：计价、生成订单、状态管理
class CheckoutService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double currentWeight READ currentWeight NOTIFY weightChanged)
    Q_PROPERTY(double currentPrice READ currentPrice NOTIFY priceChanged)
    Q_PROPERTY(double totalAmount READ totalAmount NOTIFY amountChanged)
    Q_PROPERTY(QString currentGoodsName READ currentGoodsName NOTIFY goodsChanged)
    Q_PROPERTY(double unitPrice READ unitPrice NOTIFY goodsChanged)
    Q_PROPERTY(QString goodsImage READ goodsImage NOTIFY goodsChanged)
    Q_PROPERTY(bool hasActiveOrder READ hasActiveOrder NOTIFY orderStateChanged)
    Q_PROPERTY(QString orderStatus READ orderStatus NOTIFY orderStateChanged)

public:
    explicit CheckoutService(DBManager *db, MqttClient *mqtt, QObject *parent = nullptr);

    // 重量更新（来自 SensorComm）
    Q_INVOKABLE void updateWeight(double weight);

    // 商品识别结果（来自 VisionComm / RFID）
    Q_INVOKABLE void setGoodsById(int goodsId);
    Q_INVOKABLE void setGoodsByBarcode(const QString &barcode);
    Q_INVOKABLE void setGoodsByName(const QString &name);

    // 结算操作
    Q_INVOKABLE void checkout(int operatorId = 1, const QString &paymentMethod = "cash");
    Q_INVOKABLE void cancelOrder();
    Q_INVOKABLE void reset();

    // 手动添加商品（无传感器场景）
    Q_INVOKABLE void addManualItem(const QString &name, double weight, double unitPrice);

    // 查询
    double currentWeight() const { return m_currentWeight; }
    double currentPrice() const { return m_currentPrice; }
    double totalAmount() const { return m_totalAmount; }
    QString currentGoodsName() const { return m_goodsName; }
    double unitPrice() const { return m_unitPrice; }
    QString goodsImage() const { return m_goodsImage; }
    bool hasActiveOrder() const { return m_hasActiveOrder; }
    QString orderStatus() const { return m_orderStatus; }

signals:
    void weightChanged(double weight);
    void priceChanged(double price);
    void amountChanged(double amount);
    void goodsChanged();
    void orderStateChanged();
    void checkoutSuccess(const QString &orderNo, double amount);
    void checkoutFailed(const QString &reason);

private:
    void recalculate();
    QString generateOrderNo();
    void doCheckoutAsync(int operatorId, const QString &paymentMethod);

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
    bool m_hasActiveOrder = false;
    QString m_orderStatus;

    // 异步结算标志
    bool m_checkoutInProgress = false;
};

#endif // CHECKOUTSERVICE_H
