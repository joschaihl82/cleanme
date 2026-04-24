/****************************************************************************
** Meta object code from reading C++ file 'IODeviceSocket.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Streams/IODeviceSocket.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'IODeviceSocket.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Imap__IODeviceSocket_t {
    QByteArrayData data[6];
    char stringdata0[80];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__IODeviceSocket_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__IODeviceSocket_t qt_meta_stringdata_Imap__IODeviceSocket = {
    {
QT_MOC_LITERAL(0, 0, 20), // "Imap::IODeviceSocket"
QT_MOC_LITERAL(1, 21, 18), // "handleStateChanged"
QT_MOC_LITERAL(2, 40, 0), // ""
QT_MOC_LITERAL(3, 41, 12), // "delayedStart"
QT_MOC_LITERAL(4, 54, 15), // "handleReadyRead"
QT_MOC_LITERAL(5, 70, 9) // "emitError"

    },
    "Imap::IODeviceSocket\0handleStateChanged\0"
    "\0delayedStart\0handleReadyRead\0emitError"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__IODeviceSocket[] = {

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
       1,    0,   34,    2, 0x08 /* Private */,
       3,    0,   35,    2, 0x08 /* Private */,
       4,    0,   36,    2, 0x08 /* Private */,
       5,    0,   37,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void Imap::IODeviceSocket::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<IODeviceSocket *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->handleStateChanged(); break;
        case 1: _t->delayedStart(); break;
        case 2: _t->handleReadyRead(); break;
        case 3: _t->emitError(); break;
        default: ;
        }
    }
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject Imap::IODeviceSocket::staticMetaObject = { {
    QMetaObject::SuperData::link<Socket::staticMetaObject>(),
    qt_meta_stringdata_Imap__IODeviceSocket.data,
    qt_meta_data_Imap__IODeviceSocket,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::IODeviceSocket::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::IODeviceSocket::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__IODeviceSocket.stringdata0))
        return static_cast<void*>(this);
    return Socket::qt_metacast(_clname);
}

int Imap::IODeviceSocket::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = Socket::qt_metacall(_c, _id, _a);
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
struct qt_meta_stringdata_Imap__ProcessSocket_t {
    QByteArrayData data[6];
    char stringdata0[95];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__ProcessSocket_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__ProcessSocket_t qt_meta_stringdata_Imap__ProcessSocket = {
    {
QT_MOC_LITERAL(0, 0, 19), // "Imap::ProcessSocket"
QT_MOC_LITERAL(1, 20, 18), // "handleStateChanged"
QT_MOC_LITERAL(2, 39, 0), // ""
QT_MOC_LITERAL(3, 40, 18), // "handleProcessError"
QT_MOC_LITERAL(4, 59, 22), // "QProcess::ProcessError"
QT_MOC_LITERAL(5, 82, 12) // "delayedStart"

    },
    "Imap::ProcessSocket\0handleStateChanged\0"
    "\0handleProcessError\0QProcess::ProcessError\0"
    "delayedStart"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__ProcessSocket[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   29,    2, 0x08 /* Private */,
       3,    1,   30,    2, 0x08 /* Private */,
       5,    0,   33,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 4,    2,
    QMetaType::Void,

       0        // eod
};

void Imap::ProcessSocket::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ProcessSocket *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->handleStateChanged(); break;
        case 1: _t->handleProcessError((*reinterpret_cast< QProcess::ProcessError(*)>(_a[1]))); break;
        case 2: _t->delayedStart(); break;
        default: ;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Imap::ProcessSocket::staticMetaObject = { {
    QMetaObject::SuperData::link<IODeviceSocket::staticMetaObject>(),
    qt_meta_stringdata_Imap__ProcessSocket.data,
    qt_meta_data_Imap__ProcessSocket,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::ProcessSocket::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::ProcessSocket::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__ProcessSocket.stringdata0))
        return static_cast<void*>(this);
    return IODeviceSocket::qt_metacast(_clname);
}

int Imap::ProcessSocket::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = IODeviceSocket::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 3;
    }
    return _id;
}
struct qt_meta_stringdata_Imap__SslTlsSocket_t {
    QByteArrayData data[6];
    char stringdata0[99];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__SslTlsSocket_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__SslTlsSocket_t qt_meta_stringdata_Imap__SslTlsSocket = {
    {
QT_MOC_LITERAL(0, 0, 18), // "Imap::SslTlsSocket"
QT_MOC_LITERAL(1, 19, 18), // "handleStateChanged"
QT_MOC_LITERAL(2, 38, 0), // ""
QT_MOC_LITERAL(3, 39, 17), // "handleSocketError"
QT_MOC_LITERAL(4, 57, 28), // "QAbstractSocket::SocketError"
QT_MOC_LITERAL(5, 86, 12) // "delayedStart"

    },
    "Imap::SslTlsSocket\0handleStateChanged\0"
    "\0handleSocketError\0QAbstractSocket::SocketError\0"
    "delayedStart"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__SslTlsSocket[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // slots: name, argc, parameters, tag, flags
       1,    0,   29,    2, 0x08 /* Private */,
       3,    1,   30,    2, 0x08 /* Private */,
       5,    0,   33,    2, 0x08 /* Private */,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 4,    2,
    QMetaType::Void,

       0        // eod
};

void Imap::SslTlsSocket::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<SslTlsSocket *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->handleStateChanged(); break;
        case 1: _t->handleSocketError((*reinterpret_cast< QAbstractSocket::SocketError(*)>(_a[1]))); break;
        case 2: _t->delayedStart(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 1:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QAbstractSocket::SocketError >(); break;
            }
            break;
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Imap::SslTlsSocket::staticMetaObject = { {
    QMetaObject::SuperData::link<IODeviceSocket::staticMetaObject>(),
    qt_meta_stringdata_Imap__SslTlsSocket.data,
    qt_meta_data_Imap__SslTlsSocket,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::SslTlsSocket::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::SslTlsSocket::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__SslTlsSocket.stringdata0))
        return static_cast<void*>(this);
    return IODeviceSocket::qt_metacast(_clname);
}

int Imap::SslTlsSocket::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = IODeviceSocket::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    }
    return _id;
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
