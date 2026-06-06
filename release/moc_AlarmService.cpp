/****************************************************************************
** Meta object code from reading C++ file 'AlarmService.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/business/AlarmService.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'AlarmService.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_AlarmService_t {
    QByteArrayData data[21];
    char stringdata0[230];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_AlarmService_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_AlarmService_t qt_meta_stringdata_AlarmService = {
    {
QT_MOC_LITERAL(0, 0, 12), // "AlarmService"
QT_MOC_LITERAL(1, 13, 8), // "newAlarm"
QT_MOC_LITERAL(2, 22, 0), // ""
QT_MOC_LITERAL(3, 23, 7), // "alarmId"
QT_MOC_LITERAL(4, 31, 4), // "type"
QT_MOC_LITERAL(5, 36, 9), // "riskScore"
QT_MOC_LITERAL(6, 46, 17), // "alarmCountChanged"
QT_MOC_LITERAL(7, 64, 11), // "reportAlarm"
QT_MOC_LITERAL(8, 76, 9), // "alarmType"
QT_MOC_LITERAL(9, 86, 10), // "weightData"
QT_MOC_LITERAL(10, 97, 10), // "captureImg"
QT_MOC_LITERAL(11, 108, 10), // "sensorData"
QT_MOC_LITERAL(12, 119, 11), // "description"
QT_MOC_LITERAL(13, 131, 11), // "handleAlarm"
QT_MOC_LITERAL(14, 143, 6), // "status"
QT_MOC_LITERAL(15, 150, 10), // "operatorId"
QT_MOC_LITERAL(16, 161, 14), // "getTodayAlarms"
QT_MOC_LITERAL(17, 176, 15), // "getRecentAlarms"
QT_MOC_LITERAL(18, 192, 5), // "count"
QT_MOC_LITERAL(19, 198, 15), // "getAlarmsByType"
QT_MOC_LITERAL(20, 214, 15) // "todayAlarmCount"

    },
    "AlarmService\0newAlarm\0\0alarmId\0type\0"
    "riskScore\0alarmCountChanged\0reportAlarm\0"
    "alarmType\0weightData\0captureImg\0"
    "sensorData\0description\0handleAlarm\0"
    "status\0operatorId\0getTodayAlarms\0"
    "getRecentAlarms\0count\0getAlarmsByType\0"
    "todayAlarmCount"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_AlarmService[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       1,  100, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   59,    2, 0x06 /* Public */,
       6,    0,   66,    2, 0x06 /* Public */,

 // methods: name, argc, parameters, tag, flags
       7,    6,   67,    2, 0x02 /* Public */,
      13,    3,   80,    2, 0x02 /* Public */,
      13,    2,   87,    2, 0x22 /* Public | MethodCloned */,
      16,    0,   92,    2, 0x02 /* Public */,
      17,    1,   93,    2, 0x02 /* Public */,
      17,    0,   96,    2, 0x22 /* Public | MethodCloned */,
      19,    1,   97,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::Double,    3,    4,    5,
    QMetaType::Void,

 // methods: parameters
    QMetaType::Int, QMetaType::QString, QMetaType::Double, QMetaType::Double, QMetaType::QString, QMetaType::QString, QMetaType::QString,    8,    5,    9,   10,   11,   12,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int, QMetaType::Int,    3,   14,   15,
    QMetaType::Bool, QMetaType::Int, QMetaType::Int,    3,   14,
    QMetaType::QVariantList,
    QMetaType::QVariantList, QMetaType::Int,   18,
    QMetaType::QVariantList,
    QMetaType::QVariantList, QMetaType::QString,    4,

 // properties: name, type, flags
      20, QMetaType::Int, 0x00495001,

 // properties: notify_signal_id
       1,

       0        // eod
};

void AlarmService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<AlarmService *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->newAlarm((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3]))); break;
        case 1: _t->alarmCountChanged(); break;
        case 2: { int _r = _t->reportAlarm((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3])),(*reinterpret_cast< const QString(*)>(_a[4])),(*reinterpret_cast< const QString(*)>(_a[5])),(*reinterpret_cast< const QString(*)>(_a[6])));
            if (_a[0]) *reinterpret_cast< int*>(_a[0]) = std::move(_r); }  break;
        case 3: { bool _r = _t->handleAlarm((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 4: { bool _r = _t->handleAlarm((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 5: { QVariantList _r = _t->getTodayAlarms();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 6: { QVariantList _r = _t->getRecentAlarms((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 7: { QVariantList _r = _t->getRecentAlarms();
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 8: { QVariantList _r = _t->getAlarmsByType((*reinterpret_cast< const QString(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantList*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (AlarmService::*)(int , const QString & , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AlarmService::newAlarm)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (AlarmService::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AlarmService::alarmCountChanged)) {
                *result = 1;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<AlarmService *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< int*>(_v) = _t->todayAlarmCount(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject AlarmService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_AlarmService.data,
    qt_meta_data_AlarmService,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *AlarmService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AlarmService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_AlarmService.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int AlarmService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 9;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 1;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 1;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void AlarmService::newAlarm(int _t1, const QString & _t2, double _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void AlarmService::alarmCountChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
