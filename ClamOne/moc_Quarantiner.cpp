/****************************************************************************
** Meta object code from reading C++ file 'Quarantiner.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "Quarantiner.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'Quarantiner.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Quarantiner_t {
    QByteArrayData data[16];
    char stringdata0[173];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Quarantiner_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Quarantiner_t qt_meta_stringdata_Quarantiner = {
    {
QT_MOC_LITERAL(0, 0, 11), // "Quarantiner"
QT_MOC_LITERAL(1, 12, 8), // "finished"
QT_MOC_LITERAL(2, 21, 0), // ""
QT_MOC_LITERAL(3, 22, 5), // "error"
QT_MOC_LITERAL(4, 28, 3), // "err"
QT_MOC_LITERAL(5, 32, 18), // "updateDbQuarantine"
QT_MOC_LITERAL(6, 51, 15), // "quarantine_name"
QT_MOC_LITERAL(7, 67, 9), // "timestamp"
QT_MOC_LITERAL(8, 77, 9), // "file_size"
QT_MOC_LITERAL(9, 87, 9), // "file_name"
QT_MOC_LITERAL(10, 97, 8), // "verified"
QT_MOC_LITERAL(11, 106, 6), // "remove"
QT_MOC_LITERAL(12, 113, 14), // "crypt_filename"
QT_MOC_LITERAL(13, 128, 14), // "plain_filename"
QT_MOC_LITERAL(14, 143, 21), // "updateQuaramtineCount"
QT_MOC_LITERAL(15, 165, 7) // "process"

    },
    "Quarantiner\0finished\0\0error\0err\0"
    "updateDbQuarantine\0quarantine_name\0"
    "timestamp\0file_size\0file_name\0verified\0"
    "remove\0crypt_filename\0plain_filename\0"
    "updateQuaramtineCount\0process"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Quarantiner[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   44,    2, 0x06 /* Public */,
       3,    1,   45,    2, 0x06 /* Public */,
       5,    5,   48,    2, 0x06 /* Public */,
      11,    2,   59,    2, 0x06 /* Public */,
      14,    1,   64,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      15,    0,   67,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    4,
    QMetaType::Void, QMetaType::QByteArray, QMetaType::UInt, QMetaType::ULongLong, QMetaType::QByteArray, QMetaType::UChar,    6,    7,    8,    9,   10,
    QMetaType::Void, QMetaType::QByteArray, QMetaType::QByteArray,   12,   13,
    QMetaType::Void, QMetaType::UInt,    7,

 // slots: parameters
    QMetaType::Void,

       0        // eod
};

void Quarantiner::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<Quarantiner *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->finished(); break;
        case 1: _t->error((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 2: _t->updateDbQuarantine((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< quint32(*)>(_a[2])),(*reinterpret_cast< quint64(*)>(_a[3])),(*reinterpret_cast< QByteArray(*)>(_a[4])),(*reinterpret_cast< quint8(*)>(_a[5]))); break;
        case 3: _t->remove((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< QByteArray(*)>(_a[2]))); break;
        case 4: _t->updateQuaramtineCount((*reinterpret_cast< quint32(*)>(_a[1]))); break;
        case 5: _t->process(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (Quarantiner::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Quarantiner::finished)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (Quarantiner::*)(QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Quarantiner::error)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (Quarantiner::*)(QByteArray , quint32 , quint64 , QByteArray , quint8 );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Quarantiner::updateDbQuarantine)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (Quarantiner::*)(QByteArray , QByteArray );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Quarantiner::remove)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (Quarantiner::*)(quint32 );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Quarantiner::updateQuaramtineCount)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject Quarantiner::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_Quarantiner.data,
    qt_meta_data_Quarantiner,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Quarantiner::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Quarantiner::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Quarantiner.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int Quarantiner::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 6)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 6;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 6)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 6;
    }
    return _id;
}

// SIGNAL 0
void Quarantiner::finished()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void Quarantiner::error(QString _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void Quarantiner::updateDbQuarantine(QByteArray _t1, quint32 _t2, quint64 _t3, QByteArray _t4, quint8 _t5)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t5))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void Quarantiner::remove(QByteArray _t1, QByteArray _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void Quarantiner::updateQuaramtineCount(quint32 _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
