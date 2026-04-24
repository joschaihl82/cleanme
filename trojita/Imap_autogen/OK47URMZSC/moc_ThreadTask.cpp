/****************************************************************************
** Meta object code from reading C++ file 'ThreadTask.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Imap/Tasks/ThreadTask.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ThreadTask.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Imap__Mailbox__ThreadTask_t {
    QByteArrayData data[5];
    char stringdata0[111];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__Mailbox__ThreadTask_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__Mailbox__ThreadTask_t qt_meta_stringdata_Imap__Mailbox__ThreadTask = {
    {
QT_MOC_LITERAL(0, 0, 25), // "Imap::Mailbox::ThreadTask"
QT_MOC_LITERAL(1, 26, 29), // "incrementalThreadingAvailable"
QT_MOC_LITERAL(2, 56, 0), // ""
QT_MOC_LITERAL(3, 57, 46), // "Responses::ESearch::Increment..."
QT_MOC_LITERAL(4, 104, 6) // "update"

    },
    "Imap::Mailbox::ThreadTask\0"
    "incrementalThreadingAvailable\0\0"
    "Responses::ESearch::IncrementalThreadingData_t\0"
    "update"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__Mailbox__ThreadTask[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,

       0        // eod
};

void Imap::Mailbox::ThreadTask::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ThreadTask *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->incrementalThreadingAvailable((*reinterpret_cast< const Responses::ESearch::IncrementalThreadingData_t(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (ThreadTask::*)(const Responses::ESearch::IncrementalThreadingData_t & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ThreadTask::incrementalThreadingAvailable)) {
                *result = 0;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Imap::Mailbox::ThreadTask::staticMetaObject = { {
    QMetaObject::SuperData::link<ImapTask::staticMetaObject>(),
    qt_meta_stringdata_Imap__Mailbox__ThreadTask.data,
    qt_meta_data_Imap__Mailbox__ThreadTask,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::Mailbox::ThreadTask::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::Mailbox::ThreadTask::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__Mailbox__ThreadTask.stringdata0))
        return static_cast<void*>(this);
    return ImapTask::qt_metacast(_clname);
}

int Imap::Mailbox::ThreadTask::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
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

// SIGNAL 0
void Imap::Mailbox::ThreadTask::incrementalThreadingAvailable(const Responses::ESearch::IncrementalThreadingData_t & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
