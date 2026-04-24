/****************************************************************************
** Meta object code from reading C++ file 'ListerQuarantine.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ListerQuarantine.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ListerQuarantine.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_ListerQuarantine_t {
    QByteArrayData data[14];
    char stringdata0[220];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ListerQuarantine_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ListerQuarantine_t qt_meta_stringdata_ListerQuarantine = {
    {
QT_MOC_LITERAL(0, 0, 16), // "ListerQuarantine"
QT_MOC_LITERAL(1, 17, 10), // "yesClicked"
QT_MOC_LITERAL(2, 28, 0), // ""
QT_MOC_LITERAL(3, 29, 9), // "noClicked"
QT_MOC_LITERAL(4, 39, 17), // "refreshEventFound"
QT_MOC_LITERAL(5, 57, 4), // "page"
QT_MOC_LITERAL(6, 62, 14), // "reset_position"
QT_MOC_LITERAL(7, 77, 24), // "on_pushButtonYes_clicked"
QT_MOC_LITERAL(8, 102, 23), // "on_pushButtonNo_clicked"
QT_MOC_LITERAL(9, 126, 27), // "on_pushButtonYesAll_clicked"
QT_MOC_LITERAL(10, 154, 26), // "on_pushButtonNoAll_clicked"
QT_MOC_LITERAL(11, 181, 8), // "add_file"
QT_MOC_LITERAL(12, 190, 14), // "crypt_filename"
QT_MOC_LITERAL(13, 205, 14) // "plain_filename"

    },
    "ListerQuarantine\0yesClicked\0\0noClicked\0"
    "refreshEventFound\0page\0reset_position\0"
    "on_pushButtonYes_clicked\0"
    "on_pushButtonNo_clicked\0"
    "on_pushButtonYesAll_clicked\0"
    "on_pushButtonNoAll_clicked\0add_file\0"
    "crypt_filename\0plain_filename"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ListerQuarantine[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       8,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   54,    2, 0x06 /* Public */,
       3,    0,   55,    2, 0x06 /* Public */,
       4,    2,   56,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       7,    0,   61,    2, 0x08 /* Private */,
       8,    0,   62,    2, 0x08 /* Private */,
       9,    0,   63,    2, 0x08 /* Private */,
      10,    0,   64,    2, 0x08 /* Private */,
      11,    2,   65,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::LongLong, QMetaType::Bool,    5,    6,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray, QMetaType::QByteArray,   12,   13,

       0        // eod
};

void ListerQuarantine::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ListerQuarantine *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->yesClicked(); break;
        case 1: _t->noClicked(); break;
        case 2: _t->refreshEventFound((*reinterpret_cast< qint64(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2]))); break;
        case 3: _t->on_pushButtonYes_clicked(); break;
        case 4: _t->on_pushButtonNo_clicked(); break;
        case 5: _t->on_pushButtonYesAll_clicked(); break;
        case 6: _t->on_pushButtonNoAll_clicked(); break;
        case 7: _t->add_file((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< QByteArray(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (ListerQuarantine::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ListerQuarantine::yesClicked)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (ListerQuarantine::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ListerQuarantine::noClicked)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (ListerQuarantine::*)(qint64 , bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ListerQuarantine::refreshEventFound)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject ListerQuarantine::staticMetaObject = { {
    QMetaObject::SuperData::link<QDialog::staticMetaObject>(),
    qt_meta_stringdata_ListerQuarantine.data,
    qt_meta_data_ListerQuarantine,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ListerQuarantine::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ListerQuarantine::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ListerQuarantine.stringdata0))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int ListerQuarantine::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 8)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 8)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 8;
    }
    return _id;
}

// SIGNAL 0
void ListerQuarantine::yesClicked()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void ListerQuarantine::noClicked()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void ListerQuarantine::refreshEventFound(qint64 _t1, bool _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
