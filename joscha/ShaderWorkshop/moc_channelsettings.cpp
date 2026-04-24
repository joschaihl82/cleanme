/****************************************************************************
** Meta object code from reading C++ file 'channelsettings.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.17)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "channelsettings.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'channelsettings.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.17. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_ChannelSettings_t {
    QByteArrayData data[12];
    char stringdata0[150];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ChannelSettings_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ChannelSettings_t qt_meta_stringdata_ChannelSettings = {
    {
QT_MOC_LITERAL(0, 0, 15), // "ChannelSettings"
QT_MOC_LITERAL(1, 16, 19), // "channelInputChanged"
QT_MOC_LITERAL(2, 36, 0), // ""
QT_MOC_LITERAL(3, 37, 9), // "pageIndex"
QT_MOC_LITERAL(4, 47, 23), // "channelFilteringChanged"
QT_MOC_LITERAL(5, 71, 5), // "GLint"
QT_MOC_LITERAL(6, 77, 5), // "value"
QT_MOC_LITERAL(7, 83, 18), // "channelWrapChanged"
QT_MOC_LITERAL(8, 102, 12), // "inputChanged"
QT_MOC_LITERAL(9, 115, 5), // "index"
QT_MOC_LITERAL(10, 121, 16), // "filteringChanged"
QT_MOC_LITERAL(11, 138, 11) // "wrapChanged"

    },
    "ChannelSettings\0channelInputChanged\0"
    "\0pageIndex\0channelFilteringChanged\0"
    "GLint\0value\0channelWrapChanged\0"
    "inputChanged\0index\0filteringChanged\0"
    "wrapChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ChannelSettings[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       6,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   44,    2, 0x06 /* Public */,
       4,    1,   47,    2, 0x06 /* Public */,
       7,    1,   50,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       8,    1,   53,    2, 0x08 /* Private */,
      10,    1,   56,    2, 0x08 /* Private */,
      11,    1,   59,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int,    3,
    QMetaType::Void, 0x80000000 | 5,    6,
    QMetaType::Void, 0x80000000 | 5,    6,

 // slots: parameters
    QMetaType::Void, QMetaType::Int,    9,
    QMetaType::Void, QMetaType::Int,    9,
    QMetaType::Void, QMetaType::Int,    9,

       0        // eod
};

void ChannelSettings::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ChannelSettings *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->channelInputChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 1: _t->channelFilteringChanged((*reinterpret_cast< GLint(*)>(_a[1]))); break;
        case 2: _t->channelWrapChanged((*reinterpret_cast< GLint(*)>(_a[1]))); break;
        case 3: _t->inputChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 4: _t->filteringChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->wrapChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (ChannelSettings::*)(int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ChannelSettings::channelInputChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (ChannelSettings::*)(GLint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ChannelSettings::channelFilteringChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (ChannelSettings::*)(GLint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ChannelSettings::channelWrapChanged)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject ChannelSettings::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_ChannelSettings.data,
    qt_meta_data_ChannelSettings,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ChannelSettings::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ChannelSettings::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ChannelSettings.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int ChannelSettings::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
void ChannelSettings::channelInputChanged(int _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void ChannelSettings::channelFilteringChanged(GLint _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void ChannelSettings::channelWrapChanged(GLint _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
