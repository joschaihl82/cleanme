/****************************************************************************
** Meta object code from reading C++ file 'scantab.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/scantab.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'scantab.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_scanTab_t {
    QByteArrayData data[18];
    char stringdata0[376];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_scanTab_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_scanTab_t qt_meta_stringdata_scanTab = {
    {
QT_MOC_LITERAL(0, 0, 7), // "scanTab"
QT_MOC_LITERAL(1, 8, 18), // "triggerScanRequest"
QT_MOC_LITERAL(2, 27, 0), // ""
QT_MOC_LITERAL(3, 28, 9), // "abortScan"
QT_MOC_LITERAL(4, 38, 22), // "requestDropZoneVisible"
QT_MOC_LITERAL(5, 61, 22), // "slot_scanButtonClicked"
QT_MOC_LITERAL(6, 84, 26), // "slot_homePathButtonClicked"
QT_MOC_LITERAL(7, 111, 26), // "slot_basePathButtonClicked"
QT_MOC_LITERAL(8, 138, 21), // "slot_updateDeviceList"
QT_MOC_LITERAL(9, 160, 26), // "slot_whoamiProcessFinished"
QT_MOC_LITERAL(10, 187, 24), // "slot_deviceButtonClicked"
QT_MOC_LITERAL(11, 212, 11), // "buttonIndex"
QT_MOC_LITERAL(12, 224, 32), // "slot_recursivScanCheckBoxClicked"
QT_MOC_LITERAL(13, 257, 30), // "slot_virusFoundComboBoxChanged"
QT_MOC_LITERAL(14, 288, 14), // "slot_abortScan"
QT_MOC_LITERAL(15, 303, 15), // "slot_enableForm"
QT_MOC_LITERAL(16, 319, 27), // "slot_requestDropZoneVisible"
QT_MOC_LITERAL(17, 347, 28) // "slot_dirtreeSelectionChanged"

    },
    "scanTab\0triggerScanRequest\0\0abortScan\0"
    "requestDropZoneVisible\0slot_scanButtonClicked\0"
    "slot_homePathButtonClicked\0"
    "slot_basePathButtonClicked\0"
    "slot_updateDeviceList\0slot_whoamiProcessFinished\0"
    "slot_deviceButtonClicked\0buttonIndex\0"
    "slot_recursivScanCheckBoxClicked\0"
    "slot_virusFoundComboBoxChanged\0"
    "slot_abortScan\0slot_enableForm\0"
    "slot_requestDropZoneVisible\0"
    "slot_dirtreeSelectionChanged"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_scanTab[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      15,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   89,    2, 0x06 /* Public */,
       3,    0,   92,    2, 0x06 /* Public */,
       4,    0,   93,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    0,   94,    2, 0x08 /* Private */,
       6,    0,   95,    2, 0x08 /* Private */,
       7,    0,   96,    2, 0x08 /* Private */,
       8,    0,   97,    2, 0x08 /* Private */,
       9,    0,   98,    2, 0x08 /* Private */,
      10,    1,   99,    2, 0x08 /* Private */,
      12,    0,  102,    2, 0x08 /* Private */,
      13,    0,  103,    2, 0x08 /* Private */,
      14,    0,  104,    2, 0x08 /* Private */,
      15,    1,  105,    2, 0x08 /* Private */,
      16,    0,  108,    2, 0x08 /* Private */,
      17,    0,  109,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QStringList,    2,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,   11,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    2,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void scanTab::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<scanTab *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->triggerScanRequest((*reinterpret_cast< QStringList(*)>(_a[1]))); break;
        case 1: _t->abortScan(); break;
        case 2: _t->requestDropZoneVisible(); break;
        case 3: _t->slot_scanButtonClicked(); break;
        case 4: _t->slot_homePathButtonClicked(); break;
        case 5: _t->slot_basePathButtonClicked(); break;
        case 6: _t->slot_updateDeviceList(); break;
        case 7: _t->slot_whoamiProcessFinished(); break;
        case 8: _t->slot_deviceButtonClicked((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 9: _t->slot_recursivScanCheckBoxClicked(); break;
        case 10: _t->slot_virusFoundComboBoxChanged(); break;
        case 11: _t->slot_abortScan(); break;
        case 12: _t->slot_enableForm((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 13: _t->slot_requestDropZoneVisible(); break;
        case 14: _t->slot_dirtreeSelectionChanged(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (scanTab::*)(QStringList );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scanTab::triggerScanRequest)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (scanTab::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scanTab::abortScan)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (scanTab::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scanTab::requestDropZoneVisible)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject scanTab::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_scanTab.data,
    qt_meta_data_scanTab,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *scanTab::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *scanTab::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_scanTab.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int scanTab::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 15)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 15;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 15)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 15;
    }
    return _id;
}

// SIGNAL 0
void scanTab::triggerScanRequest(QStringList _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void scanTab::abortScan()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void scanTab::requestDropZoneVisible()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
