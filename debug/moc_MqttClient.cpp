/****************************************************************************
** Meta object code from reading C++ file 'MqttClient.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/communication/MqttClient.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MqttClient.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MqttClient_t {
    QByteArrayData data[43];
    char stringdata0[529];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MqttClient_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MqttClient_t qt_meta_stringdata_MqttClient = {
    {
QT_MOC_LITERAL(0, 0, 10), // "MqttClient"
QT_MOC_LITERAL(1, 11, 17), // "connectionChanged"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 9), // "connected"
QT_MOC_LITERAL(4, 40, 13), // "brokerChanged"
QT_MOC_LITERAL(5, 54, 4), // "host"
QT_MOC_LITERAL(6, 59, 12), // "statsUpdated"
QT_MOC_LITERAL(7, 72, 19), // "transactionReported"
QT_MOC_LITERAL(8, 92, 7), // "orderNo"
QT_MOC_LITERAL(9, 100, 13), // "alarmReported"
QT_MOC_LITERAL(10, 114, 7), // "alarmId"
QT_MOC_LITERAL(11, 122, 19), // "environmentReported"
QT_MOC_LITERAL(12, 142, 4), // "temp"
QT_MOC_LITERAL(13, 147, 8), // "humidity"
QT_MOC_LITERAL(14, 156, 17), // "heartbeatReported"
QT_MOC_LITERAL(15, 174, 15), // "commandReceived"
QT_MOC_LITERAL(16, 190, 5), // "cmdId"
QT_MOC_LITERAL(17, 196, 7), // "cmdType"
QT_MOC_LITERAL(18, 204, 6), // "params"
QT_MOC_LITERAL(19, 211, 17), // "goodsQueryCommand"
QT_MOC_LITERAL(20, 229, 15), // "checkoutCommand"
QT_MOC_LITERAL(21, 245, 13), // "configCommand"
QT_MOC_LITERAL(22, 259, 13), // "systemCommand"
QT_MOC_LITERAL(23, 273, 13), // "errorOccurred"
QT_MOC_LITERAL(24, 287, 5), // "error"
QT_MOC_LITERAL(25, 293, 11), // "onConnected"
QT_MOC_LITERAL(26, 305, 14), // "onDisconnected"
QT_MOC_LITERAL(27, 320, 11), // "onReadyRead"
QT_MOC_LITERAL(28, 332, 7), // "onError"
QT_MOC_LITERAL(29, 340, 28), // "QAbstractSocket::SocketError"
QT_MOC_LITERAL(30, 369, 18), // "onReconnectTimeout"
QT_MOC_LITERAL(31, 388, 13), // "onPingTimeout"
QT_MOC_LITERAL(32, 402, 18), // "onHeartbeatTimeout"
QT_MOC_LITERAL(33, 421, 18), // "onEnvReportTimeout"
QT_MOC_LITERAL(34, 440, 9), // "getConfig"
QT_MOC_LITERAL(35, 450, 3), // "key"
QT_MOC_LITERAL(36, 454, 12), // "defaultValue"
QT_MOC_LITERAL(37, 467, 9), // "setConfig"
QT_MOC_LITERAL(38, 477, 5), // "value"
QT_MOC_LITERAL(39, 483, 10), // "brokerHost"
QT_MOC_LITERAL(40, 494, 11), // "todayOrders"
QT_MOC_LITERAL(41, 506, 10), // "todaySales"
QT_MOC_LITERAL(42, 517, 11) // "todayAlarms"

    },
    "MqttClient\0connectionChanged\0\0connected\0"
    "brokerChanged\0host\0statsUpdated\0"
    "transactionReported\0orderNo\0alarmReported\0"
    "alarmId\0environmentReported\0temp\0"
    "humidity\0heartbeatReported\0commandReceived\0"
    "cmdId\0cmdType\0params\0goodsQueryCommand\0"
    "checkoutCommand\0configCommand\0"
    "systemCommand\0errorOccurred\0error\0"
    "onConnected\0onDisconnected\0onReadyRead\0"
    "onError\0QAbstractSocket::SocketError\0"
    "onReconnectTimeout\0onPingTimeout\0"
    "onHeartbeatTimeout\0onEnvReportTimeout\0"
    "getConfig\0key\0defaultValue\0setConfig\0"
    "value\0brokerHost\0todayOrders\0todaySales\0"
    "todayAlarms"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MqttClient[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      24,   14, // methods
       5,  206, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      13,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  134,    2, 0x06 /* Public */,
       4,    1,  137,    2, 0x06 /* Public */,
       6,    0,  140,    2, 0x06 /* Public */,
       7,    1,  141,    2, 0x06 /* Public */,
       9,    1,  144,    2, 0x06 /* Public */,
      11,    2,  147,    2, 0x06 /* Public */,
      14,    0,  152,    2, 0x06 /* Public */,
      15,    3,  153,    2, 0x06 /* Public */,
      19,    2,  160,    2, 0x06 /* Public */,
      20,    2,  165,    2, 0x06 /* Public */,
      21,    2,  170,    2, 0x06 /* Public */,
      22,    2,  175,    2, 0x06 /* Public */,
      23,    1,  180,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      25,    0,  183,    2, 0x08 /* Private */,
      26,    0,  184,    2, 0x08 /* Private */,
      27,    0,  185,    2, 0x08 /* Private */,
      28,    1,  186,    2, 0x08 /* Private */,
      30,    0,  189,    2, 0x08 /* Private */,
      31,    0,  190,    2, 0x08 /* Private */,
      32,    0,  191,    2, 0x08 /* Private */,
      33,    0,  192,    2, 0x08 /* Private */,

 // methods: name, argc, parameters, tag, flags
      34,    2,  193,    2, 0x02 /* Public */,
      34,    1,  198,    2, 0x22 /* Public | MethodCloned */,
      37,    2,  201,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void, QMetaType::QString,    5,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    8,
    QMetaType::Void, QMetaType::Int,   10,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,   12,   13,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::QJsonObject,   16,   17,   18,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonObject,   16,   18,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonObject,   16,   18,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonObject,   16,   18,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonObject,   16,   18,
    QMetaType::Void, QMetaType::QString,   24,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 29,   24,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // methods: parameters
    QMetaType::QVariant, QMetaType::QString, QMetaType::QVariant,   35,   36,
    QMetaType::QVariant, QMetaType::QString,   35,
    QMetaType::Void, QMetaType::QString, QMetaType::QVariant,   35,   38,

 // properties: name, type, flags
       3, QMetaType::Bool, 0x00495001,
      39, QMetaType::QString, 0x00495103,
      40, QMetaType::Int, 0x00495001,
      41, QMetaType::Double, 0x00495001,
      42, QMetaType::Int, 0x00495001,

 // properties: notify_signal_id
       0,
       1,
       2,
       2,
       2,

       0        // eod
};

void MqttClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MqttClient *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->connectionChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->brokerChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 2: _t->statsUpdated(); break;
        case 3: _t->transactionReported((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 4: _t->alarmReported((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->environmentReported((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 6: _t->heartbeatReported(); break;
        case 7: _t->commandReceived((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QJsonObject(*)>(_a[3]))); break;
        case 8: _t->goodsQueryCommand((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QJsonObject(*)>(_a[2]))); break;
        case 9: _t->checkoutCommand((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QJsonObject(*)>(_a[2]))); break;
        case 10: _t->configCommand((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QJsonObject(*)>(_a[2]))); break;
        case 11: _t->systemCommand((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QJsonObject(*)>(_a[2]))); break;
        case 12: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 13: _t->onConnected(); break;
        case 14: _t->onDisconnected(); break;
        case 15: _t->onReadyRead(); break;
        case 16: _t->onError((*reinterpret_cast< QAbstractSocket::SocketError(*)>(_a[1]))); break;
        case 17: _t->onReconnectTimeout(); break;
        case 18: _t->onPingTimeout(); break;
        case 19: _t->onHeartbeatTimeout(); break;
        case 20: _t->onEnvReportTimeout(); break;
        case 21: { QVariant _r = _t->getConfig((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< QVariant*>(_a[0]) = std::move(_r); }  break;
        case 22: { QVariant _r = _t->getConfig((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariant*>(_a[0]) = std::move(_r); }  break;
        case 23: _t->setConfig((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QVariant(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 16:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractSocket::SocketError >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MqttClient::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::connectionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::brokerChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::statsUpdated)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::transactionReported)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::alarmReported)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::environmentReported)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::heartbeatReported)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & , const QString & , const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::commandReceived)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & , const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::goodsQueryCommand)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & , const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::checkoutCommand)) {
                *result = 9;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & , const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::configCommand)) {
                *result = 10;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & , const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::systemCommand)) {
                *result = 11;
                return;
            }
        }
        {
            using _t = void (MqttClient::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MqttClient::errorOccurred)) {
                *result = 12;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<MqttClient *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->isConnected(); break;
        case 1: *reinterpret_cast< QString*>(_v) = _t->brokerHost(); break;
        case 2: *reinterpret_cast< int*>(_v) = _t->todayOrders(); break;
        case 3: *reinterpret_cast< double*>(_v) = _t->todaySales(); break;
        case 4: *reinterpret_cast< int*>(_v) = _t->todayAlarms(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
        auto *_t = static_cast<MqttClient *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 1: _t->setBrokerHost(*reinterpret_cast< QString*>(_v)); break;
        default: break;
        }
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject MqttClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_MqttClient.data,
    qt_meta_data_MqttClient,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MqttClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MqttClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MqttClient.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int MqttClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 24)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 24;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 24)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 24;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 5;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 5;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void MqttClient::connectionChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void MqttClient::brokerChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void MqttClient::statsUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void MqttClient::transactionReported(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void MqttClient::alarmReported(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void MqttClient::environmentReported(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void MqttClient::heartbeatReported()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void MqttClient::commandReceived(const QString & _t1, const QString & _t2, const QJsonObject & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void MqttClient::goodsQueryCommand(const QString & _t1, const QJsonObject & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void MqttClient::checkoutCommand(const QString & _t1, const QJsonObject & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 9, _a);
}

// SIGNAL 10
void MqttClient::configCommand(const QString & _t1, const QJsonObject & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 10, _a);
}

// SIGNAL 11
void MqttClient::systemCommand(const QString & _t1, const QJsonObject & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 11, _a);
}

// SIGNAL 12
void MqttClient::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 12, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
