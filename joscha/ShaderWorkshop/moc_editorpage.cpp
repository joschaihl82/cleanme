/****************************************************************************
** Meta object code from reading C++ file 'editorpage.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.17)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "editorpage.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'editorpage.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.17. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_EditorPage_t {
    QByteArrayData data[16];
    char stringdata0[241];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_EditorPage_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_EditorPage_t qt_meta_stringdata_EditorPage = {
    {
QT_MOC_LITERAL(0, 0, 10), // "EditorPage"
QT_MOC_LITERAL(1, 11, 19), // "channelInputChanged"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 9), // "pageIndex"
QT_MOC_LITERAL(4, 42, 13), // "channelNumber"
QT_MOC_LITERAL(5, 56, 12), // "newPageIndex"
QT_MOC_LITERAL(6, 69, 23), // "channelFilteringChanged"
QT_MOC_LITERAL(7, 93, 5), // "GLint"
QT_MOC_LITERAL(8, 99, 5), // "value"
QT_MOC_LITERAL(9, 105, 18), // "channelWrapChanged"
QT_MOC_LITERAL(10, 124, 18), // "logMessageSelected"
QT_MOC_LITERAL(11, 143, 16), // "QListWidgetItem*"
QT_MOC_LITERAL(12, 160, 4), // "item"
QT_MOC_LITERAL(13, 165, 28), // "onChannelInputSettingChanged"
QT_MOC_LITERAL(14, 194, 25), // "onChannelFilteringChanged"
QT_MOC_LITERAL(15, 220, 20) // "onChannelWrapChanged"

    },
    "EditorPage\0channelInputChanged\0\0"
    "pageIndex\0channelNumber\0newPageIndex\0"
    "channelFilteringChanged\0GLint\0value\0"
    "channelWrapChanged\0logMessageSelected\0"
    "QListWidgetItem*\0item\0"
    "onChannelInputSettingChanged\0"
    "onChannelFilteringChanged\0"
    "onChannelWrapChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_EditorPage[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   49,    2, 0x06 /* Public */,
       6,    3,   56,    2, 0x06 /* Public */,
       9,    3,   63,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      10,    1,   70,    2, 0x08 /* Private */,
      13,    1,   73,    2, 0x08 /* Private */,
      14,    1,   76,    2, 0x08 /* Private */,
      15,    1,   79,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::Int, QMetaType::Int,    3,    4,    5,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, 0x80000000 | 7,    3,    4,    8,
    QMetaType::Void, QMetaType::Int, QMetaType::Int, 0x80000000 | 7,    3,    4,    8,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 11,   12,
    QMetaType::Void, QMetaType::Int,    5,
    QMetaType::Void, 0x80000000 | 7,    8,
    QMetaType::Void, 0x80000000 | 7,    8,

       0        // eod
};

void EditorPage::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<EditorPage *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->channelInputChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< int(*)>(_a[3]))); break;
        case 1: _t->channelFilteringChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< GLint(*)>(_a[3]))); break;
        case 2: _t->channelWrapChanged((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< int(*)>(_a[2])),(*reinterpret_cast< GLint(*)>(_a[3]))); break;
        case 3: _t->logMessageSelected((*reinterpret_cast< QListWidgetItem*(*)>(_a[1]))); break;
        case 4: _t->onChannelInputSettingChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 5: _t->onChannelFilteringChanged((*reinterpret_cast< GLint(*)>(_a[1]))); break;
        case 6: _t->onChannelWrapChanged((*reinterpret_cast< GLint(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (EditorPage::*)(int , int , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EditorPage::channelInputChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (EditorPage::*)(int , int , GLint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EditorPage::channelFilteringChanged)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (EditorPage::*)(int , int , GLint );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&EditorPage::channelWrapChanged)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject EditorPage::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_EditorPage.data,
    qt_meta_data_EditorPage,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *EditorPage::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *EditorPage::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_EditorPage.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int EditorPage::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void EditorPage::channelInputChanged(int _t1, int _t2, int _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void EditorPage::channelFilteringChanged(int _t1, int _t2, GLint _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void EditorPage::channelWrapChanged(int _t1, int _t2, GLint _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
