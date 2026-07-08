#ifndef WAREHOUSESERVICE_H
#define WAREHOUSESERVICE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonObject>

class DBManager;
class MqttClient;

class WarehouseService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList goodsList READ goodsList NOTIFY goodsListChanged)
    Q_PROPERTY(int goodsCount READ goodsCount NOTIFY goodsListChanged)

public:
    explicit WarehouseService(DBManager *db, MqttClient *mqtt = nullptr, QObject *parent = nullptr);

    QVariantList goodsList() const { return m_goodsList; }
    int goodsCount() const { return m_goodsList.size(); }

    Q_INVOKABLE void loadGoods();
    Q_INVOKABLE void searchGoods(const QString &keyword);
    Q_INVOKABLE bool addGoods(const QString &name, double price,
                              const QString &category, const QString &unit,
                              const QString &barcode = "");
    Q_INVOKABLE bool modifyGoods(int id, const QString &name, double price,
                                 const QString &category, const QString &unit,
                                 const QString &barcode = "");
    Q_INVOKABLE bool removeGoods(int id);

    // 通过条形码查询商品（供收银页面扫码用）
    Q_INVOKABLE QVariantMap findByBarcode(const QString &barcode);

    // 设置MQTT客户端（延迟绑定）
    void setMqttClient(MqttClient *mqtt);

    // 供 AsyncDbReader 异步回调设置商品列表（避免阻塞 UI 线程）
    void setGoodsFromAsync(const QVariantList &goods);

public slots:
    // 处理来自 Web 端的远程商品同步指令
    void handleGoodsSync(const QString &cmdId, const QJsonObject &params);

signals:
    void goodsListChanged();
    void goodsSyncResult(const QString &cmdId, bool success, const QString &message);

private:
    DBManager *m_db;
    MqttClient *m_mqtt = nullptr;
    QVariantList m_goodsList;

    // 内存降级存储（数据库不可用时使用）
    QVariantList m_memoryGoods;
    int m_nextMemId = 100;
    bool m_dbAvailable = false;

    // 标记当前操作来自远程同步（避免循环上报）
    bool m_remoteSyncing = false;

    void loadFromMemory();
    void loadFromMemory(const QString &keyword);

    // MQTT 上报商品变更到 Web 端
    void publishGoodsChange(const QString &action, int goodsId, const QString &name,
                            double price, const QString &category,
                            const QString &unit, const QString &barcode);
};

#endif // WAREHOUSESERVICE_H
