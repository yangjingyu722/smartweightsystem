#include "WarehouseService.h"
#include "../database/DBManager.h"
#include "../communication/MqttClient.h"
#include "../utils/Logger.h"
#include <QDebug>

WarehouseService::WarehouseService(DBManager *db, MqttClient *mqtt, QObject *parent)
    : QObject(parent), m_db(db), m_mqtt(mqtt)
{
    // 检查数据库是否可用
    m_dbAvailable = m_db && m_db->isConnected();

    // 初始化内存降级数据（异步加载完成前或数据库不可用时使用）
    // 与 AI 模型 GOODS_IDS 映射一致：apple→1, banana→2, orange→3, pear→4, grape→5
    qDebug() << "[WarehouseService] 初始化，使用异步加载模式";
    QVariantMap apple;
    apple["id"] = 1; apple["name"] = "苹果"; apple["price"] = 8.50;
    apple["category"] = "水果"; apple["unit"] = "kg"; apple["barcode"] = "6901234567001";
    m_memoryGoods << apple;

    QVariantMap banana;
    banana["id"] = 2; banana["name"] = "香蕉"; banana["price"] = 5.80;
    banana["category"] = "水果"; banana["unit"] = "kg"; banana["barcode"] = "6901234567002";
    m_memoryGoods << banana;

    QVariantMap orange;
    orange["id"] = 3; orange["name"] = "橙子"; orange["price"] = 7.80;
    orange["category"] = "水果"; orange["unit"] = "kg"; orange["barcode"] = "6901234567003";
    m_memoryGoods << orange;

    QVariantMap pear;
    pear["id"] = 4; pear["name"] = "梨"; pear["price"] = 6.50;
    pear["category"] = "水果"; pear["unit"] = "kg"; pear["barcode"] = "6901234567004";
    m_memoryGoods << pear;

    QVariantMap grape;
    grape["id"] = 5; grape["name"] = "葡萄"; grape["price"] = 12.80;
    grape["category"] = "水果"; grape["unit"] = "kg"; grape["barcode"] = "6901234567005";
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

void WarehouseService::setMqttClient(MqttClient *mqtt)
{
    m_mqtt = mqtt;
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
        // 搜索名称或条形码
        if (item["name"].toString().contains(keyword, Qt::CaseInsensitive) ||
            item["barcode"].toString().contains(keyword, Qt::CaseInsensitive)) {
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

QVariantMap WarehouseService::findByBarcode(const QString &barcode)
{
    if (barcode.isEmpty()) return QVariantMap();

    if (m_dbAvailable && m_db) {
        return m_db->getGoodsByBarcode(barcode);
    }

    // 内存模式
    for (const QVariant &v : m_memoryGoods) {
        QVariantMap item = v.toMap();
        if (item["barcode"].toString() == barcode) {
            return item;
        }
    }
    return QVariantMap();
}

void WarehouseService::publishGoodsChange(const QString &action, int goodsId, const QString &name,
                                           double price, const QString &category,
                                           const QString &unit, const QString &barcode)
{
    // 远程同步操作不再上报，避免循环
    if (m_remoteSyncing || !m_mqtt) return;

    m_mqtt->publishGoodsSync(action, goodsId, name, price, category, unit, barcode);
    Logger::info("WarehouseService", QString("[商品同步→Web] %1 id=%2 name=%3 barcode=%4")
                  .arg(action).arg(goodsId).arg(name).arg(barcode));
}

bool WarehouseService::addGoods(const QString &name, double price,
                                const QString &category, const QString &unit,
                                const QString &barcode)
{
    if (name.isEmpty()) {
        qDebug() << "[WarehouseService] addGoods: 商品名称为空";
        return false;
    }

    int newId = -1;

    // 尝试数据库
    if (m_dbAvailable && m_db) {
        newId = m_db->insertGoods(name, price, category, unit, "", barcode);
        if (newId > 0) {
            loadGoods();
            qDebug() << "[WarehouseService] 数据库新增成功, id=" << newId;
            // MQTT 同步到 Web 端
            publishGoodsChange("add", newId, name, price, category, unit, barcode);
            return true;
        }
        qDebug() << "[WarehouseService] 数据库插入失败，降级到内存存储";
    }

    // 内存模式
    if (newId < 0) {
        newId = m_nextMemId++;
    }
    QVariantMap item;
    item["id"] = newId;
    item["name"] = name;
    item["price"] = price;
    item["category"] = category;
    item["unit"] = unit;
    item["barcode"] = barcode;
    m_memoryGoods << item;
    loadFromMemory();
    qDebug() << "[WarehouseService] 内存新增成功:" << name << price << unit;
    // MQTT 同步到 Web 端
    publishGoodsChange("add", newId, name, price, category, unit, barcode);
    return true;
}

bool WarehouseService::modifyGoods(int id, const QString &name, double price,
                                   const QString &category, const QString &unit,
                                   const QString &barcode)
{
    if (id <= 0 || name.isEmpty()) return false;

    bool success = false;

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
            success = true;
        }
    }

    // 内存模式
    if (!success) {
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
                success = true;
                qDebug() << "[WarehouseService] 内存修改成功:" << name;
                break;
            }
        }
    }

    if (success) {
        // MQTT 同步到 Web 端
        publishGoodsChange("modify", id, name, price, category, unit, barcode);
    }
    return success;
}

bool WarehouseService::removeGoods(int id)
{
    if (id <= 0) return false;

    bool success = false;

    // 尝试数据库（软删除）
    if (m_dbAvailable && m_db) {
        QVariantMap fields;
        fields["status"] = 0;
        if (m_db->updateGoods(id, fields)) {
            loadGoods();
            success = true;
        }
    }

    // 内存模式
    if (!success) {
        for (int i = 0; i < m_memoryGoods.size(); i++) {
            if (m_memoryGoods[i].toMap()["id"].toInt() == id) {
                m_memoryGoods.removeAt(i);
                loadFromMemory();
                success = true;
                qDebug() << "[WarehouseService] 内存删除成功, id=" << id;
                break;
            }
        }
    }

    if (success) {
        // MQTT 同步到 Web 端 (删除时只传 id, 其他字段留空)
        publishGoodsChange("delete", id, "", 0.0, "", "", "");
    }
    return success;
}

void WarehouseService::setGoodsFromAsync(const QVariantList &goods)
{
    m_goodsList = goods;
    emit goodsListChanged();
    qDebug() << "[WarehouseService] 异步加载商品完成，数量:" << goods.size();
}

// ======================== 远程商品同步（Web端 → Qt端）========================

void WarehouseService::handleGoodsSync(const QString &cmdId, const QJsonObject &params)
{
    QString action = params["action"].toString();
    QString name = params["name"].toString();
    double price = params["price"].toDouble();
    QString category = params["category"].toString();
    QString unit = params["unit"].toString();
    QString barcode = params["barcode"].toString();

    QJsonValue gidVal = params["goods_id"];
    int goodsId = gidVal.isString() ? gidVal.toString().toInt() : gidVal.toInt();

    // 标记为远程同步，避免循环上报
    m_remoteSyncing = true;

    bool success = false;
    QString message;

    if (action == "add") {
        // Web端新增的商品同步到本地
        if (m_dbAvailable && m_db) {
            // 检查是否已存在（按 ID 或条形码去重）
            QVariantMap existing = m_db->getGoodsById(goodsId);
            if (!existing.isEmpty()) {
                // 已存在则更新
                QVariantMap fields;
                fields["name"] = name;
                fields["price"] = price;
                fields["category"] = category;
                fields["unit"] = unit;
                fields["barcode"] = barcode;
                fields["status"] = 1;
                success = m_db->updateGoods(goodsId, fields);
                message = "商品已存在，已更新";
            } else {
                // 不存在则插入（使用 Web 端指定的 ID，保持本地与远程 ID 一致）
                int newId = m_db->insertGoodsWithId(goodsId, name, price, category, unit, "", barcode);
                success = (newId > 0);
                message = success ? "新增成功" : "新增失败";
            }
            if (success) loadGoods();
        } else {
            // 内存模式
            QVariantMap item;
            item["id"] = goodsId > 0 ? goodsId : m_nextMemId++;
            item["name"] = name;
            item["price"] = price;
            item["category"] = category;
            item["unit"] = unit;
            item["barcode"] = barcode;
            m_memoryGoods << item;
            loadFromMemory();
            success = true;
            message = "内存新增成功";
        }
        Logger::info("WarehouseService", QString("[商品同步←Web] 新增 id=%1 name=%2 barcode=%3 %4")
                      .arg(goodsId).arg(name).arg(barcode).arg(message));

    } else if (action == "modify") {
        if (m_dbAvailable && m_db) {
            QVariantMap fields;
            fields["name"] = name;
            fields["price"] = price;
            fields["category"] = category;
            fields["unit"] = unit;
            fields["barcode"] = barcode;
            success = m_db->updateGoods(goodsId, fields);
            if (success) loadGoods();
        } else {
            for (int i = 0; i < m_memoryGoods.size(); i++) {
                if (m_memoryGoods[i].toMap()["id"].toInt() == goodsId) {
                    QVariantMap item = m_memoryGoods[i].toMap();
                    item["name"] = name;
                    item["price"] = price;
                    item["category"] = category;
                    item["unit"] = unit;
                    item["barcode"] = barcode;
                    m_memoryGoods[i] = item;
                    loadFromMemory();
                    success = true;
                    break;
                }
            }
        }
        message = success ? "修改成功" : "商品不存在";
        Logger::info("WarehouseService", QString("[商品同步←Web] 修改 id=%1 name=%2 %3")
                      .arg(goodsId).arg(name).arg(message));

    } else if (action == "delete") {
        if (m_dbAvailable && m_db) {
            QVariantMap fields;
            fields["status"] = 0;
            success = m_db->updateGoods(goodsId, fields);
            if (success) loadGoods();
        } else {
            for (int i = 0; i < m_memoryGoods.size(); i++) {
                if (m_memoryGoods[i].toMap()["id"].toInt() == goodsId) {
                    m_memoryGoods.removeAt(i);
                    loadFromMemory();
                    success = true;
                    break;
                }
            }
        }
        message = success ? "删除成功" : "商品不存在";
        Logger::info("WarehouseService", QString("[商品同步←Web] 删除 id=%1 %2")
                      .arg(goodsId).arg(message));

    } else {
        message = "未知操作: " + action;
        Logger::warning("WarehouseService", "[商品同步←Web] " + message);
    }

    m_remoteSyncing = false;

    // 发送响应
    emit goodsSyncResult(cmdId, success, message);
}
