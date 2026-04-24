/****************************************************************************
** Meta object code from reading C++ file 'TaskPresentationModel.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Imap/Model/TaskPresentationModel.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'TaskPresentationModel.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel_t {
    QByteArrayData data[12];
    char stringdata0[183];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel_t qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel = {
    {
QT_MOC_LITERAL(0, 0, 36), // "Imap::Mailbox::TaskPresentati..."
QT_MOC_LITERAL(1, 37, 17), // "slotTaskDestroyed"
QT_MOC_LITERAL(2, 55, 0), // ""
QT_MOC_LITERAL(3, 56, 14), // "ImapTask*const"
QT_MOC_LITERAL(4, 71, 4), // "task"
QT_MOC_LITERAL(5, 76, 21), // "slotTaskGotReparented"
QT_MOC_LITERAL(6, 98, 23), // "slotTaskMighHaveChanged"
QT_MOC_LITERAL(7, 122, 9), // "ImapTask*"
QT_MOC_LITERAL(8, 132, 17), // "slotParserCreated"
QT_MOC_LITERAL(9, 150, 7), // "Parser*"
QT_MOC_LITERAL(10, 158, 6), // "parser"
QT_MOC_LITERAL(11, 165, 17) // "slotParserDeleted"

    },
    "Imap::Mailbox::TaskPresentationModel\0"
    "slotTaskDestroyed\0\0ImapTask*const\0"
    "task\0slotTaskGotReparented\0"
    "slotTaskMighHaveChanged\0ImapTask*\0"
    "slotParserCreated\0Parser*\0parser\0"
    "slotParserDeleted"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__Mailbox__TaskPresentationModel[] = {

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
       6,    1,   45,    2, 0x0a /* Public */,
       8,    1,   48,    2, 0x0a /* Public */,
      11,    1,   51,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, 0x80000000 | 7,    4,
    QMetaType::Void, 0x80000000 | 9,   10,
    QMetaType::Void, 0x80000000 | 9,   10,

       0        // eod
};

void Imap::Mailbox::TaskPresentationModel::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<TaskPresentationModel *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->slotTaskDestroyed((*reinterpret_cast< const ImapTask*const(*)>(_a[1]))); break;
        case 1: _t->slotTaskGotReparented((*reinterpret_cast< const ImapTask*const(*)>(_a[1]))); break;
        case 2: _t->slotTaskMighHaveChanged((*reinterpret_cast< ImapTask*(*)>(_a[1]))); break;
        case 3: _t->slotParserCreated((*reinterpret_cast< Parser*(*)>(_a[1]))); break;
        case 4: _t->slotParserDeleted((*reinterpret_cast< Parser*(*)>(_a[1]))); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Imap::Mailbox::TaskPresentationModel::staticMetaObject = { {
    QMetaObject::SuperData::link<QAbstractItemModel::staticMetaObject>(),
    qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel.data,
    qt_meta_data_Imap__Mailbox__TaskPresentationModel,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::Mailbox::TaskPresentationModel::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::Mailbox::TaskPresentationModel::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__Mailbox__TaskPresentationModel.stringdata0))
        return static_cast<void*>(this);
    return QAbstractItemModel::qt_metacast(_clname);
}

int Imap::Mailbox::TaskPresentationModel::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QAbstractItemModel::qt_metacall(_c, _id, _a);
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
