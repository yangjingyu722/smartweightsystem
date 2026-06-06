/****************************************************************************
** Meta object code from reading C++ file 'SensorComm.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/communication/SensorComm.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'SensorComm.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SensorComm_t {
    QByteArrayData data[27];
    char stringdata0[326];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SensorComm_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SensorComm_t qt_meta_stringdata_SensorComm = {
    {
QT_MOC_LITERAL(0, 0, 10), // "SensorComm"
QT_MOC_LITERAL(1, 11, 13), // "weightUpdated"
QT_MOC_LITERAL(2, 25, 0), // ""
QT_MOC_LITERAL(3, 26, 6), // "weight"
QT_MOC_LITERAL(4, 33, 6), // "stable"
QT_MOC_LITERAL(5, 40, 18), // "environmentUpdated"
QT_MOC_LITERAL(6, 59, 4), // "temp"
QT_MOC_LITERAL(7, 64, 8), // "humidity"
QT_MOC_LITERAL(8, 73, 17), // "connectionChanged"
QT_MOC_LITERAL(9, 91, 9), // "connected"
QT_MOC_LITERAL(10, 101, 15), // "rawDataReceived"
QT_MOC_LITERAL(11, 117, 4), // "data"
QT_MOC_LITERAL(12, 122, 13), // "errorOccurred"
QT_MOC_LITERAL(13, 136, 5), // "error"
QT_MOC_LITERAL(14, 142, 11), // "onConnected"
QT_MOC_LITERAL(15, 154, 14), // "onDisconnected"
QT_MOC_LITERAL(16, 169, 11), // "onReadyRead"
QT_MOC_LITERAL(17, 181, 7), // "onError"
QT_MOC_LITERAL(18, 189, 28), // "QAbstractSocket::SocketError"
QT_MOC_LITERAL(19, 218, 18), // "onReconnectTimeout"
QT_MOC_LITERAL(20, 237, 11), // "sendCommand"
QT_MOC_LITERAL(21, 249, 7), // "cmdType"
QT_MOC_LITERAL(22, 257, 10), // "tareWeight"
QT_MOC_LITERAL(23, 268, 15), // "calibrateWeight"
QT_MOC_LITERAL(24, 284, 13), // "currentWeight"
QT_MOC_LITERAL(25, 298, 11), // "currentTemp"
QT_MOC_LITERAL(26, 310, 15) // "currentHumidity"

    },
    "SensorComm\0weightUpdated\0\0weight\0"
    "stable\0environmentUpdated\0temp\0humidity\0"
    "connectionChanged\0connected\0rawDataReceived\0"
    "data\0errorOccurred\0error\0onConnected\0"
    "onDisconnected\0onReadyRead\0onError\0"
    "QAbstractSocket::SocketError\0"
    "onReconnectTimeout\0sendCommand\0cmdType\0"
    "tareWeight\0calibrateWeight\0currentWeight\0"
    "currentTemp\0currentHumidity"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SensorComm[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      14,   14, // methods
       4,  120, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   84,    2, 0x06 /* Public */,
       5,    2,   89,    2, 0x06 /* Public */,
       8,    1,   94,    2, 0x06 /* Public */,
      10,    1,   97,    2, 0x06 /* Public */,
      12,    1,  100,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      14,    0,  103,    2, 0x08 /* Private */,
      15,    0,  104,    2, 0x08 /* Private */,
      16,    0,  105,    2, 0x08 /* Private */,
      17,    1,  106,    2, 0x08 /* Private */,
      19,    0,  109,    2, 0x08 /* Private */,

 // methods: name, argc, parameters, tag, flags
      20,    2,  110,    2, 0x02 /* Public */,
      20,    1,  115,    2, 0x22 /* Public | MethodCloned */,
      22,    0,  118,    2, 0x02 /* Public */,
      23,    0,  119,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Double, QMetaType::Bool,    3,    4,
    QMetaType::Void, QMetaType::Double, QMetaType::Double,    6,    7,
    QMetaType::Void, QMetaType::Bool,    9,
    QMetaType::Void, QMetaType::QByteArray,   11,
    QMetaType::Void, QMetaType::QString,   13,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 18,   13,
    QMetaType::Void,

 // methods: parameters
    QMetaType::Bool, QMetaType::UChar, QMetaType::QByteArray,   21,   11,
    QMetaType::Bool, QMetaType::UChar,   21,
    QMetaType::Bool,
    QMetaType::Bool,

 // properties: name, type, flags
       9, QMetaType::Bool, 0x00495001,
      24, QMetaType::Double, 0x00495001,
      25, QMetaType::Double, 0x00495001,
      26, QMetaType::Double, 0x00495001,

 // properties: notify_signal_id
       2,
       0,
       1,
       1,

       0        // eod
};

void SensorComm::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<SensorComm *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->weightUpdated((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 1: _t->environmentUpdated((*reinterpret_cast< double(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 2: _t->connectionChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 3: _t->rawDataReceived((*reinterpret_cast< const QByteArray(*)>(_a[1]))); break;
        case 4: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 5: _t->onConnected(); break;
        case 6: _t->onDisconnected(); break;
        case 7: _t->onReadyRead(); break;
        case 8: _t->onError((*reinterpret_cast< QAbstractSocket::SocketError(*)>(_a[1]))); break;
        case 9: _t->onReconnectTimeout(); break;
        case 10: { bool _r = _t->sendCommand((*reinterpret_cast< quint8(*)>(_a[1])),(*reinterpret_cast< const QByteArray(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 11: { bool _r = _t->sendCommand((*reinterpret_cast< quint8(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->tareWeight();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->calibrateWeight();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 8:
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
            using _t = void (SensorComm::*)(double , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorComm::weightUpdated)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (SensorComm::*)(double , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorComm::environmentUpdated)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (SensorComm::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorComm::connectionChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (SensorComm::*)(const QByteArray & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorComm::rawDataReceived)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (SensorComm::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SensorComm::errorOccurred)) {
                *result = 4;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<SensorComm *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->isConnected(); break;
        case 1: *reinterpret_cast< double*>(_v) = _t->currentWeight(); break;
        case 2: *reinterpret_cast< double*>(_v) = _t->currentTemp(); break;
        case 3: *reinterpret_cast< double*>(_v) = _t->currentHumidity(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject SensorComm::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_SensorComm.data,
    qt_meta_data_SensorComm,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *SensorComm::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SensorComm::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SensorComm.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SensorComm::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 4;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void SensorComm::weightUpdated(double _t1, bool _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void SensorComm::environmentUpdated(double _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void SensorComm::connectionChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void SensorComm::rawDataReceived(const QByteArray & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void SensorComm::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
