/****************************************************************************
** Meta object code from reading C++ file 'DsprController.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.17)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../include/DsprController.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DsprController.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.17. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_DSPatch__DSPatcher__DsprController_t {
    QByteArrayData data[14];
    char stringdata0[159];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_DSPatch__DSPatcher__DsprController_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_DSPatch__DSPatcher__DsprController_t qt_meta_stringdata_DSPatch__DSPatcher__DsprController = {
    {
QT_MOC_LITERAL(0, 0, 34), // "DSPatch::DSPatcher::DsprContr..."
QT_MOC_LITERAL(1, 35, 12), // "compInserted"
QT_MOC_LITERAL(2, 48, 0), // ""
QT_MOC_LITERAL(3, 49, 8), // "QtpComp*"
QT_MOC_LITERAL(4, 58, 7), // "qtpComp"
QT_MOC_LITERAL(5, 66, 11), // "compRemoved"
QT_MOC_LITERAL(6, 78, 6), // "compId"
QT_MOC_LITERAL(7, 85, 13), // "wireConnected"
QT_MOC_LITERAL(8, 99, 8), // "fromComp"
QT_MOC_LITERAL(9, 108, 7), // "fromPin"
QT_MOC_LITERAL(10, 116, 6), // "toComp"
QT_MOC_LITERAL(11, 123, 5), // "toPin"
QT_MOC_LITERAL(12, 129, 16), // "wireDisconnected"
QT_MOC_LITERAL(13, 146, 12) // "_loadPlugins"

    },
    "DSPatch::DSPatcher::DsprController\0"
    "compInserted\0\0QtpComp*\0qtpComp\0"
    "compRemoved\0compId\0wireConnected\0"
    "fromComp\0fromPin\0toComp\0toPin\0"
    "wireDisconnected\0_loadPlugins"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_DSPatch__DSPatcher__DsprController[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       5,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    1,   39,    2, 0x0a /* Public */,
       5,    1,   42,    2, 0x0a /* Public */,
       7,    4,   45,    2, 0x0a /* Public */,
      12,    2,   54,    2, 0x0a /* Public */,
      13,    0,   59,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::Int,    6,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Int, QMetaType::Int,    8,    9,   10,   11,
    QMetaType::Void, QMetaType::Int, QMetaType::Int,   10,   11,
    QMetaType::Void,

       0        // eod
};

void DSPatch::DSPatcher::DsprController::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<DsprController *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->compInserted((*reinterpret_cast< QtpComp*(*)>(_a[1]))); break;
        case 1: _t->compRemoved((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 2: _t->wireConnected((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3])),(*reinterpret_cast< int(*)>(_a[4]))); break;
        case 3: _t->wireDisconnected((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2]))); break;
        case 4: _t->_loadPlugins(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject DSPatch::DSPatcher::DsprController::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_DSPatch__DSPatcher__DsprController.data,
    qt_meta_data_DSPatch__DSPatcher__DsprController,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *DSPatch::DSPatcher::DsprController::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DSPatch::DSPatcher::DsprController::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_DSPatch__DSPatcher__DsprController.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int DSPatch::DSPatcher::DsprController::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 5;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
