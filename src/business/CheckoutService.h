#ifndef CHECKOUTSERVICE_H
#define CHECKOUTSERVICE_H

#include <QObject>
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
    Q_PROPERTY(QString goodsImage READ goodsImage NOTIFY goodsChanged)
    Q_PROPERTY(bool hasActiveOrder READ hasActiveOrder NOTIFY orderStateChanged)
    Q_PROPERTY(QString orderStatus READ orderStatus NOTIFY orderStateChanged)
    Q_PROPERTY(double confidence READ confidence NOTIFY goodsChanged)
    Q_PROPERTY(bool aiRecognized READ aiRecognized NOTIFY goodsChanged)
    Q_PROPERTY(bool isCheckoutBusy READ isCheckoutBusy NOTIFY checkoutBusyChanged)

public:
    explicit CheckoutService(DBManager *db, MqttClient *mqtt, QObject *parent = nullptr);

    Q_INVOKABLE void updateWeight(double weight);
    Q_INVOKABLE void setGoodsById(int goodsId, bool aiRecognized = false, double aiConfidence = 0.0);
    Q_INVOKABLE void setGoodsByBarcode(const QString &barcode);
    Q_INVOKABLE void setGoodsByName(const QString &name);
    Q_INVOKABLE bool checkout(int operatorId = 1, const QString &paymentMethod = "cash");
    Q_INVOKABLE void cancelOrder();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void addManualItem(const QString &name, double weight, double unitPrice);

    double currentWeight() const { return m_currentWeight; }
    double currentPrice() const { return m_currentPrice; }
    double totalAmount() const { return m_totalAmount; }
    QString currentGoodsName() const { return m_goodsName; }
    double unitPrice() const { return m_unitPrice; }
    QString goodsImage() const { return m_goodsImage; }
    bool hasActiveOrder() const { return m_hasActiveOrder; }
    QString orderStatus() const { return m_orderStatus; }
    double confidence() const { return m_aiConfidence; }
    bool aiRecognized() const { return m_aiRecognized; }
    bool isCheckoutBusy() const { return m_checkoutInProgress.load(); }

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
    bool m_hasActiveOrder = false;
    QString m_orderStatus;
    bool m_aiRecognized = false;
    double m_aiConfidence = 0.0;

    std::atomic<bool> m_checkoutInProgress{false};
};

#endif // CHECKOUTSERVICE_H
