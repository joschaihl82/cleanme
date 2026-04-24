/****************************************************************************
** Meta object code from reading C++ file 'FileLogger.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Common/FileLogger.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'FileLogger.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Common__FileLogger_t {
    QByteArrayData data[12];
    char stringdata0[142];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Common__FileLogger_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Common__FileLogger_t qt_meta_stringdata_Common__FileLogger = {
    {
QT_MOC_LITERAL(0, 0, 18), // "Common::FileLogger"
QT_MOC_LITERAL(1, 19, 14), // "slotImapLogged"
QT_MOC_LITERAL(2, 34, 0), // ""
QT_MOC_LITERAL(3, 35, 6), // "parser"
QT_MOC_LITERAL(4, 42, 18), // "Common::LogMessage"
QT_MOC_LITERAL(5, 61, 7), // "message"
QT_MOC_LITERAL(6, 69, 14), // "setFileLogging"
QT_MOC_LITERAL(7, 84, 7), // "enabled"
QT_MOC_LITERAL(8, 92, 8), // "fileName"
QT_MOC_LITERAL(9, 101, 17), // "setConsoleLogging"
QT_MOC_LITERAL(10, 119, 12), // "setAutoFlush"
QT_MOC_LITERAL(11, 132, 9) // "autoFlush"

    },
    "Common::FileLogger\0slotImapLogged\0\0"
    "parser\0Common::LogMessage\0message\0"
    "setFileLogging\0enabled\0fileName\0"
    "setConsoleLogging\0setAutoFlush\0autoFlush"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Common__FileLogger[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       4,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    2,   34,    2, 0x0a /* Public */,
       6,    2,   39,    2, 0x0a /* Public */,
       9,    1,   44,    2, 0x0a /* Public */,
      10,    1,   47,    2, 0x0a /* Public */,

 // slots: parameters
    QMetaType::Void, QMetaType::UInt, 0x80000000 | 4,    3,    5,
    QMetaType::Void, QMetaType::Bool, QMetaType::QString,    7,    8,
    QMetaType::Void, QMetaType::Bool,    7,
    QMetaType::Void, QMetaType::Bool,   11,

       0        // eod
};

void Common::FileLogger::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<FileLogger *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->slotImapLogged((*reinterpret_cast< uint(*)>(_a[1])),(*reinterpret_cast< Common::LogMessage(*)>(_a[2]))); break;
        case 1: _t->setFileLogging((*reinterpret_cast< const bool(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 2: _t->setConsoleLogging((*reinterpret_cast< const bool(*)>(_a[1]))); break;
        case 3: _t->setAutoFlush((*reinterpret_cast< const bool(*)>(_a[1]))); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Common::FileLogger::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_Common__FileLogger.data,
    qt_meta_data_Common__FileLogger,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Common::FileLogger::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Common::FileLogger::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Common__FileLogger.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Common::FileLogger::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 4)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 4)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 4;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
