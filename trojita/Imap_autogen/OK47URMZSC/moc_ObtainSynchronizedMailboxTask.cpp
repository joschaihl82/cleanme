/****************************************************************************
** Meta object code from reading C++ file 'ObtainSynchronizedMailboxTask.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Imap/Tasks/ObtainSynchronizedMailboxTask.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ObtainSynchronizedMailboxTask.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask_t {
    QByteArrayData data[3];
    char stringdata0[68];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask_t qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask = {
    {
QT_MOC_LITERAL(0, 0, 44), // "Imap::Mailbox::ObtainSynchron..."
QT_MOC_LITERAL(1, 45, 21), // "slotUnSelectCompleted"
QT_MOC_LITERAL(2, 67, 0) // ""

    },
    "Imap::Mailbox::ObtainSynchronizedMailboxTask\0"
    "slotUnSelectCompleted\0"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__Mailbox__ObtainSynchronizedMailboxTask[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   19,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void Imap::Mailbox::ObtainSynchronizedMailboxTask::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ObtainSynchronizedMailboxTask *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->slotUnSelectCompleted(); break;
        default: ;
        }
    }
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject Imap::Mailbox::ObtainSynchronizedMailboxTask::staticMetaObject = { {
    QMetaObject::SuperData::link<ImapTask::staticMetaObject>(),
    qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask.data,
    qt_meta_data_Imap__Mailbox__ObtainSynchronizedMailboxTask,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::Mailbox::ObtainSynchronizedMailboxTask::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::Mailbox::ObtainSynchronizedMailboxTask::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__Mailbox__ObtainSynchronizedMailboxTask.stringdata0))
        return static_cast<void*>(this);
    return ImapTask::qt_metacast(_clname);
}

int Imap::Mailbox::ObtainSynchronizedMailboxTask::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = ImapTask::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
