/****************************************************************************
** Meta object code from reading C++ file 'CheckoutService.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.14.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../src/business/CheckoutService.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'CheckoutService.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.14.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_CheckoutService_t {
    QByteArrayData data[35];
    char stringdata0[405];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_CheckoutService_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_CheckoutService_t qt_meta_stringdata_CheckoutService = {
    {
QT_MOC_LITERAL(0, 0, 15), // "CheckoutService"
QT_MOC_LITERAL(1, 16, 13), // "weightChanged"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 6), // "weight"
QT_MOC_LITERAL(4, 38, 12), // "priceChanged"
QT_MOC_LITERAL(5, 51, 5), // "price"
QT_MOC_LITERAL(6, 57, 13), // "amountChanged"
QT_MOC_LITERAL(7, 71, 6), // "amount"
QT_MOC_LITERAL(8, 78, 12), // "goodsChanged"
QT_MOC_LITERAL(9, 91, 17), // "orderStateChanged"
QT_MOC_LITERAL(10, 109, 15), // "checkoutSuccess"
QT_MOC_LITERAL(11, 125, 7), // "orderNo"
QT_MOC_LITERAL(12, 133, 14), // "checkoutFailed"
QT_MOC_LITERAL(13, 148, 6), // "reason"
QT_MOC_LITERAL(14, 155, 12), // "updateWeight"
QT_MOC_LITERAL(15, 168, 12), // "setGoodsById"
QT_MOC_LITERAL(16, 181, 7), // "goodsId"
QT_MOC_LITERAL(17, 189, 17), // "setGoodsByBarcode"
QT_MOC_LITERAL(18, 207, 7), // "barcode"
QT_MOC_LITERAL(19, 215, 14), // "setGoodsByName"
QT_MOC_LITERAL(20, 230, 4), // "name"
QT_MOC_LITERAL(21, 235, 8), // "checkout"
QT_MOC_LITERAL(22, 244, 10), // "operatorId"
QT_MOC_LITERAL(23, 255, 13), // "paymentMethod"
QT_MOC_LITERAL(24, 269, 11), // "cancelOrder"
QT_MOC_LITERAL(25, 281, 5), // "reset"
QT_MOC_LITERAL(26, 287, 13), // "addManualItem"
QT_MOC_LITERAL(27, 301, 9), // "unitPrice"
QT_MOC_LITERAL(28, 311, 13), // "currentWeight"
QT_MOC_LITERAL(29, 325, 12), // "currentPrice"
QT_MOC_LITERAL(30, 338, 11), // "totalAmount"
QT_MOC_LITERAL(31, 350, 16), // "currentGoodsName"
QT_MOC_LITERAL(32, 367, 10), // "goodsImage"
QT_MOC_LITERAL(33, 378, 14), // "hasActiveOrder"
QT_MOC_LITERAL(34, 393, 11) // "orderStatus"

    },
    "CheckoutService\0weightChanged\0\0weight\0"
    "priceChanged\0price\0amountChanged\0"
    "amount\0goodsChanged\0orderStateChanged\0"
    "checkoutSuccess\0orderNo\0checkoutFailed\0"
    "reason\0updateWeight\0setGoodsById\0"
    "goodsId\0setGoodsByBarcode\0barcode\0"
    "setGoodsByName\0name\0checkout\0operatorId\0"
    "paymentMethod\0cancelOrder\0reset\0"
    "addManualItem\0unitPrice\0currentWeight\0"
    "currentPrice\0totalAmount\0currentGoodsName\0"
    "goodsImage\0hasActiveOrder\0orderStatus"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_CheckoutService[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      17,   14, // methods
       8,  148, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   99,    2, 0x06 /* Public */,
       4,    1,  102,    2, 0x06 /* Public */,
       6,    1,  105,    2, 0x06 /* Public */,
       8,    0,  108,    2, 0x06 /* Public */,
       9,    0,  109,    2, 0x06 /* Public */,
      10,    2,  110,    2, 0x06 /* Public */,
      12,    1,  115,    2, 0x06 /* Public */,

 // methods: name, argc, parameters, tag, flags
      14,    1,  118,    2, 0x02 /* Public */,
      15,    1,  121,    2, 0x02 /* Public */,
      17,    1,  124,    2, 0x02 /* Public */,
      19,    1,  127,    2, 0x02 /* Public */,
      21,    2,  130,    2, 0x02 /* Public */,
      21,    1,  135,    2, 0x22 /* Public | MethodCloned */,
      21,    0,  138,    2, 0x22 /* Public | MethodCloned */,
      24,    0,  139,    2, 0x02 /* Public */,
      25,    0,  140,    2, 0x02 /* Public */,
      26,    3,  141,    2, 0x02 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::Double,    3,
    QMetaType::Void, QMetaType::Double,    5,
    QMetaType::Void, QMetaType::Double,    7,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::Double,   11,    7,
    QMetaType::Void, QMetaType::QString,   13,

 // methods: parameters
    QMetaType::Void, QMetaType::Double,    3,
    QMetaType::Void, QMetaType::Int,   16,
    QMetaType::Void, QMetaType::QString,   18,
    QMetaType::Void, QMetaType::QString,   20,
    QMetaType::Bool, QMetaType::Int, QMetaType::QString,   22,   23,
    QMetaType::Bool, QMetaType::Int,   22,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::Double, QMetaType::Double,   20,    3,   27,

 // properties: name, type, flags
      28, QMetaType::Double, 0x00495001,
      29, QMetaType::Double, 0x00495001,
      30, QMetaType::Double, 0x00495001,
      31, QMetaType::QString, 0x00495001,
      27, QMetaType::Double, 0x00495001,
      32, QMetaType::QString, 0x00495001,
      33, QMetaType::Bool, 0x00495001,
      34, QMetaType::QString, 0x00495001,

 // properties: notify_signal_id
       0,
       1,
       2,
       3,
       3,
       3,
       4,
       4,

       0        // eod
};

void CheckoutService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<CheckoutService *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->weightChanged((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 1: _t->priceChanged((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 2: _t->amountChanged((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 3: _t->goodsChanged(); break;
        case 4: _t->orderStateChanged(); break;
        case 5: _t->checkoutSuccess((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2]))); break;
        case 6: _t->checkoutFailed((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 7: _t->updateWeight((*reinterpret_cast< double(*)>(_a[1]))); break;
        case 8: _t->setGoodsById((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 9: _t->setGoodsByBarcode((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 10: _t->setGoodsByName((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 11: { bool _r = _t->checkout((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: { bool _r = _t->checkout((*reinterpret_cast< int(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 13: { bool _r = _t->checkout();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 14: _t->cancelOrder(); break;
        case 15: _t->reset(); break;
        case 16: _t->addManualItem((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< double(*)>(_a[2])),(*reinterpret_cast< double(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (CheckoutService::*)(double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::weightChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)(double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::priceChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)(double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::amountChanged)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::goodsChanged)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::orderStateChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)(const QString & , double );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::checkoutSuccess)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (CheckoutService::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&CheckoutService::checkoutFailed)) {
                *result = 6;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<CheckoutService *>(_o);
        Q_UNUSED(_t)
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< double*>(_v) = _t->currentWeight(); break;
        case 1: *reinterpret_cast< double*>(_v) = _t->currentPrice(); break;
        case 2: *reinterpret_cast< double*>(_v) = _t->totalAmount(); break;
        case 3: *reinterpret_cast< QString*>(_v) = _t->currentGoodsName(); break;
        case 4: *reinterpret_cast< double*>(_v) = _t->unitPrice(); break;
        case 5: *reinterpret_cast< QString*>(_v) = _t->goodsImage(); break;
        case 6: *reinterpret_cast< bool*>(_v) = _t->hasActiveOrder(); break;
        case 7: *reinterpret_cast< QString*>(_v) = _t->orderStatus(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
    } else if (_c == QMetaObject::ResetProperty) {
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject CheckoutService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_CheckoutService.data,
    qt_meta_data_CheckoutService,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *CheckoutService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CheckoutService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_CheckoutService.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int CheckoutService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 17)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 17;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 17)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 17;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 8;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 8;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 8;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 8;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 8;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void CheckoutService::weightChanged(double _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void CheckoutService::priceChanged(double _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void CheckoutService::amountChanged(double _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void CheckoutService::goodsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void CheckoutService::orderStateChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void CheckoutService::checkoutSuccess(const QString & _t1, double _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void CheckoutService::checkoutFailed(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
