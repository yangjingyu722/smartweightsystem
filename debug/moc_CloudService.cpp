/****************************************************************************
** Meta object code from reading C++ file 'CloudService.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/cloud/CloudService.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'CloudService.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_CloudService_t {
    QByteArrayData data[27];
    char stringdata0[357];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CloudService_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CloudService_t qt_meta_stringdata_CloudService = {
    {
QT_MOC_LITERAL(0, 0, 12), // "CloudService"
QT_MOC_LITERAL(1, 13, 17), // "connectionChanged"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 9), // "connected"
QT_MOC_LITERAL(4, 42, 14), // "loadingChanged"
QT_MOC_LITERAL(5, 57, 7), // "loading"
QT_MOC_LITERAL(6, 65, 13), // "adviceChanged"
QT_MOC_LITERAL(7, 79, 6), // "advice"
QT_MOC_LITERAL(8, 86, 14), // "adviceReceived"
QT_MOC_LITERAL(9, 101, 16), // "forecastReceived"
QT_MOC_LITERAL(10, 118, 8), // "forecast"
QT_MOC_LITERAL(11, 127, 23), // "inventoryAdviceReceived"
QT_MOC_LITERAL(12, 151, 13), // "errorOccurred"
QT_MOC_LITERAL(13, 165, 5), // "error"
QT_MOC_LITERAL(14, 171, 15), // "onReplyFinished"
QT_MOC_LITERAL(15, 187, 14), // "QNetworkReply*"
QT_MOC_LITERAL(16, 202, 5), // "reply"
QT_MOC_LITERAL(17, 208, 16), // "analyzeStoreData"
QT_MOC_LITERAL(18, 225, 9), // "dailyData"
QT_MOC_LITERAL(19, 235, 20), // "requestSalesForecast"
QT_MOC_LITERAL(20, 256, 11), // "historyData"
QT_MOC_LITERAL(21, 268, 22), // "requestInventoryAdvice"
QT_MOC_LITERAL(22, 291, 9), // "stockData"
QT_MOC_LITERAL(23, 301, 17), // "requestFullReport"
QT_MOC_LITERAL(24, 319, 9), // "storeData"
QT_MOC_LITERAL(25, 329, 16), // "getDefaultAdvice"
QT_MOC_LITERAL(26, 346, 10) // "lastAdvice"

    },
    "CloudService\0connectionChanged\0\0"
    "connected\0loadingChanged\0loading\0"
    "adviceChanged\0advice\0adviceReceived\0"
    "forecastReceived\0forecast\0"
    "inventoryAdviceReceived\0errorOccurred\0"
    "error\0onReplyFinished\0QNetworkReply*\0"
    "reply\0analyzeStoreData\0dailyData\0"
    "requestSalesForecast\0historyData\0"
    "requestInventoryAdvice\0stockData\0"
    "requestFullReport\0storeData\0"
    "getDefaultAdvice\0lastAdvice"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CloudService[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      13,   14, // methods
       3,  116, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   79,    2, 0x06 /* Public */,
       4,    1,   82,    2, 0x06 /* Public */,
       6,    1,   85,    2, 0x06 /* Public */,
       8,    1,   88,    2, 0x06 /* Public */,
       9,    1,   91,    2, 0x06 /* Public */,
      11,    1,   94,    2, 0x06 /* Public */,
      12,    1,   97,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      14,    1,  100,    2, 0x08 /* Private */,

 // methods: name, argc, parameters, tag, flags
      17,    1,  103,    2, 0x02 /* Public */,
      19,    1,  106,    2, 0x02 /* Public */,
      21,    1,  109,    2, 0x02 /* Public */,
      23,    1,  112,    2, 0x02 /* Public */,
      25,    0,  115,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Bool,    3,
    QMetaType::Void, QMetaType::Bool,    5,
    QMetaType::Void, QMetaType::QString,    7,
    QMetaType::Void, QMetaType::QJsonObject,    7,
    QMetaType::Void, QMetaType::QJsonObject,   10,
    QMetaType::Void, QMetaType::QJsonObject,    7,
    QMetaType::Void, QMetaType::QString,   13,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 15,   16,

 // methods: parameters
    QMetaType::Void, QMetaType::QJsonObject,   18,
    QMetaType::Void, QMetaType::QJsonArray,   20,
    QMetaType::Void, QMetaType::QJsonArray,   22,
    QMetaType::Void, QMetaType::QJsonObject,   24,
    QMetaType::QJsonObject,

 // properties: name, type, flags
       3, QMetaType::Bool, 0x00495001,
       5, QMetaType::Bool, 0x00495001,
      26, QMetaType::QString, 0x00495001,

 // properties: notify_signal_id
       0,
       1,
       2,

       0        // eod
};

void CloudService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<CloudService *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->connectionChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 1: _t->loadingChanged((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->adviceChanged((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 3: _t->adviceReceived((*reinterpret_cast< const QJsonObject(*)>(_a[1]))); break;
        case 4: _t->forecastReceived((*reinterpret_cast< const QJsonObject(*)>(_a[1]))); break;
        case 5: _t->inventoryAdviceReceived((*reinterpret_cast< const QJsonObject(*)>(_a[1]))); break;
        case 6: _t->errorOccurred((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 7: _t->onReplyFinished((*reinterpret_cast< QNetworkReply*(*)>(_a[1]))); break;
        case 8: _t->analyzeStoreData((*reinterpret_cast< const QJsonObject(*)>(_a[1]))); break;
        case 9: _t->requestSalesForecast((*reinterpret_cast< const QJsonArray(*)>(_a[1]))); break;
        case 10: _t->requestInventoryAdvice((*reinterpret_cast< const QJsonArray(*)>(_a[1]))); break;
        case 11: _t->requestFullReport((*reinterpret_cast< const QJsonObject(*)>(_a[1]))); break;
        case 12: { QJsonObject _r = _t->getDefaultAdvice();
            if (_a[0]) *reinterpret_cast< QJsonObject*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 7:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QNetworkReply* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (CloudService::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::connectionChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::loadingChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::adviceChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::adviceReceived)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::forecastReceived)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(const QJsonObject & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::inventoryAdviceReceived)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (CloudService::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CloudService::errorOccurred)) {
                *result = 6;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<CloudService *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< bool*>(_v) = _t->isConnected(); break;
        case 1: *reinterpret_cast< bool*>(_v) = _t->isLoading(); break;
        case 2: *reinterpret_cast< QString*>(_v) = _t->lastAdvice(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject CloudService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_CloudService.data,
    qt_meta_data_CloudService,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *CloudService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CloudService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CloudService.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int CloudService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 13)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 13;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 13)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 13;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 3;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 3;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void CloudService::connectionChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void CloudService::loadingChanged(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void CloudService::adviceChanged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void CloudService::adviceReceived(const QJsonObject & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void CloudService::forecastReceived(const QJsonObject & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void CloudService::inventoryAdviceReceived(const QJsonObject & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void CloudService::errorOccurred(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
