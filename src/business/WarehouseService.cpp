#include "WarehouseService.h"
#include "../database/DBManager.h"
#include <QDebug>

WarehouseService::WarehouseService(DBManager *db, QObject *parent)
    : QObject(parent), m_db(db)
{
    // 检查数据库是否可用
    m_dbAvailable = m_db && m_db->isConnected();

    // 初始化内存降级数据（异步加载完成前或数据库不可用时使用）
    // 与 AI 模型 GOODS_IDS 映射一致：apple→1, banana→2, orange→3, pear→4, grape→5
    qDebug() << "[WarehouseService] 初始化，使用异步加载模式";
    QVariantMap apple;
    apple["id"] = 1; apple["name"] = "苹果"; apple["price"] = 8.50;
    apple["category"] = "水果"; apple["unit"] = "kg";
    m_memoryGoods << apple;

    QVariantMap banana;
    banana["id"] = 2; banana["name"] = "香蕉"; banana["price"] = 5.80;
    banana["category"] = "水果"; banana["unit"] = "kg";
    m_memoryGoods << banana;

    QVariantMap orange;
    orange["id"] = 3; orange["name"] = "橙子"; orange["price"] = 7.80;
    orange["category"] = "水果"; orange["unit"] = "kg";
    m_memoryGoods << orange;

    QVariantMap pear;
    pear["id"] = 4; pear["name"] = "梨"; pear["price"] = 6.50;
    pear["category"] = "水果"; pear["unit"] = "kg";
    m_memoryGoods << pear;

    QVariantMap grape;
    grape["id"] = 5; grape["name"] = "葡萄"; grape["price"] = 12.80;
    grape["category"] = "水果"; grape["unit"] = "kg";
    m_memoryGoods << grape;

    m_nextMemId = 100;

    // 数据库不可用时直接使用内存数据
    if (!m_dbAvailable) {
        m_goodsList = m_memoryGoods;
        emit goodsListChanged();
        qDebug() << "[WarehouseService] 数据库不可用，使用内存存储模式";
    }
    // 数据库可用时不立即加载，等待 QML 通过 asyncDbReader 异步加载
}

void WarehouseService::loadGoods()
{
    if (m_dbAvailable && m_db) {
        m_goodsList = m_db->getAllGoods();
    } else {
        m_goodsList = m_memoryGoods;
    }
    emit goodsListChanged();
}

void WarehouseService::loadFromMemory()
{
    m_goodsList = m_memoryGoods;
    emit goodsListChanged();
}

void WarehouseService::loadFromMemory(const QString &keyword)
{
    m_goodsList.clear();
    for (const QVariant &v : m_memoryGoods) {
        QVariantMap item = v.toMap();
        if (item["name"].toString().contains(keyword, Qt::CaseInsensitive)) {
            m_goodsList << item;
        }
    }
    emit goodsListChanged();
}

void WarehouseService::searchGoods(const QString &keyword)
{
    if (keyword.isEmpty()) {
        loadGoods();
        return;
    }

    if (m_dbAvailable && m_db) {
        m_goodsList = m_db->searchGoods(keyword);
        emit goodsListChanged();
    } else {
        loadFromMemory(keyword);
    }
}

bool WarehouseService::addGoods(const QString &name, double price,
                                const QString &category, const QString &unit,
                                const QString &barcode)
{
    if (name.isEmpty()) {
        qDebug() << "[WarehouseService] addGoods: 商品名称为空";
        return false;
    }

    // 尝试数据库
    if (m_dbAvailable && m_db) {
        int id = m_db->insertGoods(name, price, category, unit, "", barcode);
        if (id > 0) {
            loadGoods();
            qDebug() << "[WarehouseService] 数据库新增成功, id=" << id;
            return true;
        }
        qDebug() << "[WarehouseService] 数据库插入失败，降级到内存存储";
    }

    // 内存模式
    QVariantMap item;
    item["id"] = m_nextMemId++;
    item["name"] = name;
    item["price"] = price;
    item["category"] = category;
    item["unit"] = unit;
    item["barcode"] = barcode;
    m_memoryGoods << item;
    loadFromMemory();
    qDebug() << "[WarehouseService] 内存新增成功:" << name << price << unit;
    return true;
}

bool WarehouseService::modifyGoods(int id, const QString &name, double price,
                                   const QString &category, const QString &unit,
                                   const QString &barcode)
{
    if (id <= 0 || name.isEmpty()) return false;

    // 尝试数据库
    if (m_dbAvailable && m_db) {
        QVariantMap fields;
        fields["name"] = name;
        fields["price"] = price;
        fields["category"] = category;
        fields["unit"] = unit;
        fields["barcode"] = barcode;
        if (m_db->updateGoods(id, fields)) {
            loadGoods();
            return true;
        }
    }

    // 内存模式
    for (int i = 0; i < m_memoryGoods.size(); i++) {
        QVariantMap item = m_memoryGoods[i].toMap();
        if (item["id"].toInt() == id) {
            item["name"] = name;
            item["price"] = price;
            item["category"] = category;
            item["unit"] = unit;
            item["barcode"] = barcode;
            m_memoryGoods[i] = item;
            loadFromMemory();
            qDebug() << "[WarehouseService] 内存修改成功:" << name;
            return true;
        }
    }
    return false;
}

bool WarehouseService::removeGoods(int id)
{
    if (id <= 0) return false;

    // 尝试数据库（软删除）
    if (m_dbAvailable && m_db) {
        QVariantMap fields;
        fields["status"] = 0;
        if (m_db->updateGoods(id, fields)) {
            loadGoods();
            return true;
        }
    }

    // 内存模式
    for (int i = 0; i < m_memoryGoods.size(); i++) {
        if (m_memoryGoods[i].toMap()["id"].toInt() == id) {
            m_memoryGoods.removeAt(i);
            loadFromMemory();
            qDebug() << "[WarehouseService] 内存删除成功, id=" << id;
            return true;
        }
    }
    return false;
}

void WarehouseService::setGoodsFromAsync(const QVariantList &goods)
{
    m_goodsList = goods;
    emit goodsListChanged();
    qDebug() << "[WarehouseService] 异步加载商品完成，数量:" << goods.size();
}
