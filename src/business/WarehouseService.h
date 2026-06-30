#ifndef WAREHOUSESERVICE_H
#define WAREHOUSESERVICE_H

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class DBManager;

class WarehouseService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList goodsList READ goodsList NOTIFY goodsListChanged)
    Q_PROPERTY(int goodsCount READ goodsCount NOTIFY goodsListChanged)

public:
    explicit WarehouseService(DBManager *db, QObject *parent = nullptr);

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

    // 供 AsyncDbReader 异步回调设置商品列表（避免阻塞 UI 线程）
    void setGoodsFromAsync(const QVariantList &goods);

signals:
    void goodsListChanged();

private:
    DBManager *m_db;
    QVariantList m_goodsList;

    // 内存降级存储（数据库不可用时使用）
    QVariantList m_memoryGoods;
    int m_nextMemId = 100;
    bool m_dbAvailable = false;

    void loadFromMemory();
    void loadFromMemory(const QString &keyword);
};

#endif // WAREHOUSESERVICE_H
