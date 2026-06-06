/****************************************************************************
** Meta object code from reading C++ file 'DBManager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/database/DBManager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DBManager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DBManager_t {
    QByteArrayData data[71];
    char stringdata0[818];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DBManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DBManager_t qt_meta_stringdata_DBManager = {
    {
QT_MOC_LITERAL(0, 0, 9), // "DBManager"
QT_MOC_LITERAL(1, 10, 13), // "databaseError"
QT_MOC_LITERAL(2, 24, 0), // ""
QT_MOC_LITERAL(3, 25, 5), // "error"
QT_MOC_LITERAL(4, 31, 17), // "connectionChanged"
QT_MOC_LITERAL(5, 49, 9), // "connected"
QT_MOC_LITERAL(6, 59, 19), // "isDatabaseConnected"
QT_MOC_LITERAL(7, 79, 11), // "insertGoods"
QT_MOC_LITERAL(8, 91, 4), // "name"
QT_MOC_LITERAL(9, 96, 5), // "price"
QT_MOC_LITERAL(10, 102, 8), // "category"
QT_MOC_LITERAL(11, 111, 4), // "unit"
QT_MOC_LITERAL(12, 116, 9), // "imagePath"
QT_MOC_LITERAL(13, 126, 7), // "barcode"
QT_MOC_LITERAL(14, 134, 11), // "updateGoods"
QT_MOC_LITERAL(15, 146, 2), // "id"
QT_MOC_LITERAL(16, 149, 6), // "fields"
QT_MOC_LITERAL(17, 156, 11), // "deleteGoods"
QT_MOC_LITERAL(18, 168, 12), // "getGoodsById"
QT_MOC_LITERAL(19, 181, 17), // "getGoodsByBarcode"
QT_MOC_LITERAL(20, 199, 11), // "getAllGoods"
QT_MOC_LITERAL(21, 211, 11), // "searchGoods"
QT_MOC_LITERAL(22, 223, 7), // "keyword"
QT_MOC_LITERAL(23, 231, 11), // "createOrder"
QT_MOC_LITERAL(24, 243, 7), // "orderNo"
QT_MOC_LITERAL(25, 251, 7), // "goodsId"
QT_MOC_LITERAL(26, 259, 9), // "goodsName"
QT_MOC_LITERAL(27, 269, 6), // "weight"
QT_MOC_LITERAL(28, 276, 9), // "unitPrice"
QT_MOC_LITERAL(29, 286, 11), // "totalAmount"
QT_MOC_LITERAL(30, 298, 10), // "operatorId"
QT_MOC_LITERAL(31, 309, 6), // "remark"
QT_MOC_LITERAL(32, 316, 17), // "updateOrderStatus"
QT_MOC_LITERAL(33, 334, 7), // "orderId"
QT_MOC_LITERAL(34, 342, 6), // "status"
QT_MOC_LITERAL(35, 349, 12), // "getOrderById"
QT_MOC_LITERAL(36, 362, 15), // "getOrdersByDate"
QT_MOC_LITERAL(37, 378, 4), // "date"
QT_MOC_LITERAL(38, 383, 15), // "getRecentOrders"
QT_MOC_LITERAL(39, 399, 5), // "count"
QT_MOC_LITERAL(40, 405, 17), // "getOrdersByStatus"
QT_MOC_LITERAL(41, 423, 11), // "insertAlarm"
QT_MOC_LITERAL(42, 435, 9), // "alarmType"
QT_MOC_LITERAL(43, 445, 9), // "riskScore"
QT_MOC_LITERAL(44, 455, 10), // "weightData"
QT_MOC_LITERAL(45, 466, 10), // "captureImg"
QT_MOC_LITERAL(46, 477, 10), // "sensorData"
QT_MOC_LITERAL(47, 488, 11), // "description"
QT_MOC_LITERAL(48, 500, 17), // "updateAlarmStatus"
QT_MOC_LITERAL(49, 518, 7), // "alarmId"
QT_MOC_LITERAL(50, 526, 15), // "getAlarmsByDate"
QT_MOC_LITERAL(51, 542, 15), // "getRecentAlarms"
QT_MOC_LITERAL(52, 558, 15), // "getAlarmsByType"
QT_MOC_LITERAL(53, 574, 4), // "type"
QT_MOC_LITERAL(54, 579, 18), // "getAlarmCountToday"
QT_MOC_LITERAL(55, 598, 17), // "insertEnvironment"
QT_MOC_LITERAL(56, 616, 11), // "temperature"
QT_MOC_LITERAL(57, 628, 8), // "humidity"
QT_MOC_LITERAL(58, 637, 8), // "deviceId"
QT_MOC_LITERAL(59, 646, 20), // "getLatestEnvironment"
QT_MOC_LITERAL(60, 667, 20), // "getEnvironmentByDate"
QT_MOC_LITERAL(61, 688, 19), // "getTodaySalesAmount"
QT_MOC_LITERAL(62, 708, 18), // "getTodayOrderCount"
QT_MOC_LITERAL(63, 727, 15), // "getSalesRanking"
QT_MOC_LITERAL(64, 743, 5), // "limit"
QT_MOC_LITERAL(65, 749, 14), // "getHourlySales"
QT_MOC_LITERAL(66, 764, 13), // "getDailySales"
QT_MOC_LITERAL(67, 778, 4), // "days"
QT_MOC_LITERAL(68, 783, 16), // "authenticateUser"
QT_MOC_LITERAL(69, 800, 8), // "username"
QT_MOC_LITERAL(70, 809, 8) // "password"

    },
    "DBManager\0databaseError\0\0error\0"
    "connectionChanged\0connected\0"
    "isDatabaseConnected\0insertGoods\0name\0"
    "price\0category\0unit\0imagePath\0barcode\0"
    "updateGoods\0id\0fields\0deleteGoods\0"
    "getGoodsById\0getGoodsByBarcode\0"
    "getAllGoods\0searchGoods\0keyword\0"
    "createOrder\0orderNo\0goodsId\0goodsName\0"
    "weight\0unitPrice\0totalAmount\0operatorId\0"
    "remark\0updateOrderStatus\0orderId\0"
    "status\0getOrderById\0getOrdersByDate\0"
    "date\0getRecentOrders\0count\0getOrdersByStatus\0"
    "insertAlarm\0alarmType\0riskScore\0"
    "weightData\0captureImg\0sensorData\0"
    "description\0updateAlarmStatus\0alarmId\0"
    "getAlarmsByDate\0getRecentAlarms\0"
    "getAlarmsByType\0type\0getAlarmCountToday\0"
    "insertEnvironment\0temperature\0humidity\0"
    "deviceId\0getLatestEnvironment\0"
    "getEnvironmentByDate\0getTodaySalesAmount\0"
    "getTodayOrderCount\0getSalesRanking\0"
    "limit\0getHourlySales\0getDailySales\0"
    "days\0authenticateUser\0username\0password"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DBManager[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      38,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  204,    2, 0x06 /* Public */,
       4,    1,  207,    2, 0x06 /* Public */,

 // methods: name, argc, parameters, tag, flags
       6,    0,  210,    2, 0x02 /* Public */,
       7,    6,  211,    2, 0x02 /* Public */,
      14,    2,  224,    2, 0x02 /* Public */,
      17,    1,  229,    2, 0x02 /* Public */,
      18,    1,  232,    2, 0x02 /* Public */,
      19,    1,  235,    2, 0x02 /* Public */,
      20,    0,  238,    2, 0x02 /* Public */,
      21,    1,  239,    2, 0x02 /* Public */,
      23,    8,  242,    2, 0x02 /* Public */,
      23,    7,  259,    2, 0x22 /* Public | MethodCloned */,
      32,    2,  274,    2, 0x02 /* Public */,
      35,    1,  279,    2, 0x02 /* Public */,
      36,    1,  282,    2, 0x02 /* Public */,
      38,    1,  285,    2, 0x02 /* Public */,
      38,    0,  288,    2, 0x22 /* Public | MethodCloned */,
      40,    1,  289,    2, 0x02 /* Public */,
      41,    6,  292,    2, 0x02 /* Public */,
      48,    3,  305,    2, 0x02 /* Public */,
      48,    2,  312,    2, 0x22 /* Public | MethodCloned */,
      50,    1,  317,    2, 0x02 /* Public */,
      51,    1,  320,    2, 0x02 /* Public */,
      51,    0,  323,    2, 0x22 /* Public | MethodCloned */,
      52,    1,  324,    2, 0x02 /* Public */,
      54,    0,  327,    2, 0x02 /* Public */,
      55,    3,  328,    2, 0x02 /* Public */,
      55,    2,  335,    2, 0x22 /* Public | MethodCloned */,
      59,    0,  340,    2, 0x02 /* Public */,
      60,    1,  341,    2, 0x02 /* Public */,
      61,    0,  344,    2, 0x02 /* Public */,
      62,    0,  345,    2, 0x02 /* Public */,
      63,    2,  346,    2, 0x02 /* Public */,
      63,    1,  351,    2, 0x22 /* Public | MethodCloned */,
      65,    1,  354,    2, 0x02 /* Public */,
      66,    1,  357,    2, 0x02 /* Public */,
      66,    0,  360,    2, 0x22 /* Public | MethodCloned */,
      68,    2,  361,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::Bool,    5,

 // methods: parameters
    QMetaType::Bool,
    QMetaType::Int, QMetaType::QString, QMetaType::Double, QMetaType::QString, QMetaType::QString, QMetaType::QString, QMetaType::QString,    8,    9,   10,   11,   12,   13,
    QMetaType::Bool, QMetaType::Int, QMetaType::QVariantMap,   15,   16,
    QMetaType::Bool, QMetaType::Int,   15,
    QMetaType::QVariantMap, QMetaType::Int,   15,
    QMetaType::QVariantMap, QMetaType::QString,   13,
    QMetaType::QVariantList,
    QMetaType::QVariantList, QMetaType::QString,   22,
    QMetaType::Int, QMetaType::QString, QMetaType::Int, QMetaType::QString, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Int, QMetaType::QString,   24,   25,   26,   27,   28,   29,   30,   31,
    QMetaType::Int, QMetaType::QString, QMetaType::Int, QMetaType::QString, QMetaType::Double, QMetaType::Double, QMetaType::Double, QMetaType::Int,   24,   25,   26,   27,   28,   29,   30,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int,   33,   34,
    QMetaType::QVariantMap, QMetaType::Int,   33,
    QMetaType::QVariantList, QMetaType::QDate,   37,
    QMetaType::QVariantList, QMetaType::Int,   39,
    QMetaType::QVariantList,
    QMetaType::QVariantList, QMetaType::Int,   34,
    QMetaType::Int, QMetaType::QString, QMetaType::Double, QMetaType::Double, QMetaType::QString, QMetaType::QString, QMetaType::QString,   42,   43,   44,   45,   46,   47,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int, QMetaType::Int,   49,   34,   30,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int,   49,   34,
    QMetaType::QVariantList, QMetaType::QDate,   37,
    QMetaType::QVariantList, QMetaType::Int,   39,
    QMetaType::QVariantList,
    QMetaType::QVariantList, QMetaType::QString,   53,
    QMetaType::Int,
    QMetaType::Int, QMetaType::Double, QMetaType::Double, QMetaType::QString,   56,   57,   58,
    QMetaType::Int, QMetaType::Double, QMetaType::Double,   56,   57,
    QMetaType::QVariantMap,
    QMetaType::QVariantList, QMetaType::QDate,   37,
    QMetaType::Double,
    QMetaType::Int,
    QMetaType::QVariantList, QMetaType::QDate, QMetaType::Int,   37,   64,
    QMetaType::QVariantList, QMetaType::QDate,   37,
    QMetaType::QVariantList, QMetaType::QDate,   37,
    QMetaType::QVariantList, QMetaType::Int,   67,
    QMetaType::QVariantList,
    QMetaType::QVariantMap, QMetaType::QString, QMetaType::QString,   69,   70,

       0        // eod
};

void DBManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DBManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->databaseError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->connectionChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: { bool _r = _t->isDatabaseConnected();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 3: { int _r = _t->insertGoods((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4])),(*reinterpret_cast< const QString(*)>(_a[5])),(*reinterpret_cast< const QString(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 4: { bool _r = _t->updateGoods((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QVariantMap(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 5: { bool _r = _t->deleteGoods((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 6: { QVariantMap _r = _t->getGoodsById((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 7: { QVariantMap _r = _t->getGoodsByBarcode((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 8: { QVariantList _r = _t->getAllGoods();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 9: { QVariantList _r = _t->searchGoods((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 10: { int _r = _t->createOrder((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])),(*reinterpret_cast< int(*)>(_a[7])),(*reinterpret_cast< const QString(*)>(_a[8])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 11: { int _r = _t->createOrder((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< double(*)>(_a[4])),(*reinterpret_cast< double(*)>(_a[5])),(*reinterpret_cast< double(*)>(_a[6])),(*reinterpret_cast< int(*)>(_a[7])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->updateOrderStatus((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { QVariantMap _r = _t->getOrderById((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 14: { QVariantList _r = _t->getOrdersByDate((*reinterpret_cast< const QDate(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 15: { QVariantList _r = _t->getRecentOrders((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 16: { QVariantList _r = _t->getRecentOrders();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 17: { QVariantList _r = _t->getOrdersByStatus((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 18: { int _r = _t->insertAlarm((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4])),(*reinterpret_cast< const QString(*)>(_a[5])),(*reinterpret_cast< const QString(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 19: { bool _r = _t->updateAlarmStatus((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 20: { bool _r = _t->updateAlarmStatus((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 21: { QVariantList _r = _t->getAlarmsByDate((*reinterpret_cast< const QDate(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 22: { QVariantList _r = _t->getRecentAlarms((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 23: { QVariantList _r = _t->getRecentAlarms();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 24: { QVariantList _r = _t->getAlarmsByType((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 25: { int _r = _t->getAlarmCountToday();
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 26: { int _r = _t->insertEnvironment((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 27: { int _r = _t->insertEnvironment((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 28: { QVariantMap _r = _t->getLatestEnvironment();
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 29: { QVariantList _r = _t->getEnvironmentByDate((*reinterpret_cast< const QDate(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 30: { double _r = _t->getTodaySalesAmount();
            if (_a[0]) *reinterpret_cast< double*>(_a[0]) = std::move(_r); }  break;
        case 31: { int _r = _t->getTodayOrderCount();
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 32: { QVariantList _r = _t->getSalesRanking((*reinterpret_cast< const QDate(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 33: { QVariantList _r = _t->getSalesRanking((*reinterpret_cast< const QDate(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 34: { QVariantList _r = _t->getHourlySales((*reinterpret_cast< const QDate(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 35: { QVariantList _r = _t->getDailySales((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 36: { QVariantList _r = _t->getDailySales();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 37: { QVariantMap _r = _t->authenticateUser((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (DBManager::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DBManager::databaseError)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (DBManager::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&DBManager::connectionChanged)) {
                *result = 1;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DBManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DBManager.data,
    qt_meta_data_DBManager,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DBManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DBManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DBManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DBManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 38)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 38;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 38)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 38;
    }
    return _id;
}

// SIGNAL 0
void DBManager::databaseError(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void DBManager::connectionChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
