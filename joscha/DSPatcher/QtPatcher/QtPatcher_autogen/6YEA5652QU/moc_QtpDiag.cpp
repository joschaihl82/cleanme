/****************************************************************************
** Meta object code from reading C++ file 'QtpDiag.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.17)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../include/QtpDiag.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'QtpDiag.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.17. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_QtpDiag_t {
    QByteArrayData data[22];
    char stringdata0[208];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_QtpDiag_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_QtpDiag_t qt_meta_stringdata_QtpDiag = {
    {
QT_MOC_LITERAL(0, 0, 7), // "QtpDiag"
QT_MOC_LITERAL(1, 8, 12), // "compInserted"
QT_MOC_LITERAL(2, 21, 0), // ""
QT_MOC_LITERAL(3, 22, 8), // "QtpComp*"
QT_MOC_LITERAL(4, 31, 4), // "comp"
QT_MOC_LITERAL(5, 36, 11), // "compRemoved"
QT_MOC_LITERAL(6, 48, 6), // "compId"
QT_MOC_LITERAL(7, 55, 13), // "wireConnected"
QT_MOC_LITERAL(8, 69, 8), // "fromComp"
QT_MOC_LITERAL(9, 78, 7), // "fromPin"
QT_MOC_LITERAL(10, 86, 6), // "toComp"
QT_MOC_LITERAL(11, 93, 5), // "toPin"
QT_MOC_LITERAL(12, 99, 16), // "wireDisconnected"
QT_MOC_LITERAL(13, 116, 7), // "setMode"
QT_MOC_LITERAL(14, 124, 4), // "Mode"
QT_MOC_LITERAL(15, 129, 4), // "mode"
QT_MOC_LITERAL(16, 134, 11), // "setNextComp"
QT_MOC_LITERAL(17, 146, 17), // "QtpComp::CompInfo"
QT_MOC_LITERAL(18, 164, 8), // "compInfo"
QT_MOC_LITERAL(19, 173, 12), // "bringToFront"
QT_MOC_LITERAL(20, 186, 10), // "sendToBack"
QT_MOC_LITERAL(21, 197, 10) // "deleteItem"

    },
    "QtpDiag\0compInserted\0\0QtpComp*\0comp\0"
    "compRemoved\0compId\0wireConnected\0"
    "fromComp\0fromPin\0toComp\0toPin\0"
    "wireDisconnected\0setMode\0Mode\0mode\0"
    "setNextComp\0QtpComp::CompInfo\0compInfo\0"
    "bringToFront\0sendToBack\0deleteItem"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_QtpDiag[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   59,    2, 0x06 /* Public */,
       5,    1,   62,    2, 0x06 /* Public */,
       7,    4,   65,    2, 0x06 /* Public */,
      12,    2,   74,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      13,    1,   79,    2, 0x0a /* Public */,
      16,    1,   82,    2, 0x0a /* Public */,
      19,    0,   85,    2, 0x0a /* Public */,
      20,    0,   86,    2, 0x0a /* Public */,
      21,    0,   87,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Int, QMetaType::Int,    8,    9,   10,   11,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   10,   11,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 14,   15,
    QMetaType::Void, 0x80000000 | 17,   18,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void QtpDiag::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<QtpDiag *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->compInserted((*reinterpret_cast< QtpComp*(*)>(_a[1]))); break;
        case 1: _t->compRemoved((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 2: _t->wireConnected((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 3: _t->wireDisconnected((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 4: _t->setMode((*reinterpret_cast< Mode(*)>(_a[1]))); break;
        case 5: _t->setNextComp((*reinterpret_cast< const QtpComp::CompInfo(*)>(_a[1]))); break;
        case 6: _t->bringToFront(); break;
        case 7: _t->sendToBack(); break;
        case 8: _t->deleteItem(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (QtpDiag::*)(QtpComp * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&QtpDiag::compInserted)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (QtpDiag::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&QtpDiag::compRemoved)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (QtpDiag::*)(int , int , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&QtpDiag::wireConnected)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (QtpDiag::*)(int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&QtpDiag::wireDisconnected)) {
                *result = 3;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject QtpDiag::staticMetaObject = { {
    QMetaObject::SuperData::link<QGraphicsScene::staticMetaObject>(),
    qt_meta_stringdata_QtpDiag.data,
    qt_meta_data_QtpDiag,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *QtpDiag::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *QtpDiag::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_QtpDiag.stringdata0))
        return static_cast<void*>(this);
    return QGraphicsScene::qt_metacast(_clname);
}

int QtpDiag::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QGraphicsScene::qt_metacall(_c, _id, _a);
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
    return _id;
}

// SIGNAL 0
void QtpDiag::compInserted(QtpComp * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void QtpDiag::compRemoved(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void QtpDiag::wireConnected(int _t1, int _t2, int _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void QtpDiag::wireDisconnected(int _t1, int _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
