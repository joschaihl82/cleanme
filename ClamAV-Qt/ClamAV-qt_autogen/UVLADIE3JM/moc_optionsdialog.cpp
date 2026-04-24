/****************************************************************************
** Meta object code from reading C++ file 'optionsdialog.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/optionsdialog.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'optionsdialog.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_optionsDialog_t {
    QByteArrayData data[14];
    char stringdata0[321];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_optionsDialog_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_optionsDialog_t qt_meta_stringdata_optionsDialog = {
    {
QT_MOC_LITERAL(0, 0, 13), // "optionsDialog"
QT_MOC_LITERAL(1, 14, 24), // "dataBaseDirectoryChanged"
QT_MOC_LITERAL(2, 39, 0), // ""
QT_MOC_LITERAL(3, 40, 21), // "slot_addButtonClicked"
QT_MOC_LITERAL(4, 62, 24), // "slot_removeButtonClicked"
QT_MOC_LITERAL(5, 87, 27), // "slot_selectLVDButtonClicked"
QT_MOC_LITERAL(6, 115, 28), // "slot_selectSRTFButtonClicked"
QT_MOC_LITERAL(7, 144, 26), // "slot_selectMDButtonClicked"
QT_MOC_LITERAL(8, 171, 26), // "slot_selectCDButtonClicked"
QT_MOC_LITERAL(9, 198, 26), // "slot_selectTDButtonClicked"
QT_MOC_LITERAL(10, 225, 27), // "slot_selectSFFButtonClicked"
QT_MOC_LITERAL(11, 253, 16), // "writeDirectories"
QT_MOC_LITERAL(12, 270, 22), // "slot_updateDirectories"
QT_MOC_LITERAL(13, 293, 27) // "slot_logViewerButtonClicked"

    },
    "optionsDialog\0dataBaseDirectoryChanged\0"
    "\0slot_addButtonClicked\0slot_removeButtonClicked\0"
    "slot_selectLVDButtonClicked\0"
    "slot_selectSRTFButtonClicked\0"
    "slot_selectMDButtonClicked\0"
    "slot_selectCDButtonClicked\0"
    "slot_selectTDButtonClicked\0"
    "slot_selectSFFButtonClicked\0"
    "writeDirectories\0slot_updateDirectories\0"
    "slot_logViewerButtonClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_optionsDialog[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      12,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,   74,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       3,    0,   75,    2, 0x08 /* Private */,
       4,    0,   76,    2, 0x08 /* Private */,
       5,    0,   77,    2, 0x08 /* Private */,
       6,    0,   78,    2, 0x08 /* Private */,
       7,    0,   79,    2, 0x08 /* Private */,
       8,    0,   80,    2, 0x08 /* Private */,
       9,    0,   81,    2, 0x08 /* Private */,
      10,    0,   82,    2, 0x08 /* Private */,
      11,    0,   83,    2, 0x08 /* Private */,
      12,    0,   84,    2, 0x08 /* Private */,
      13,    0,   85,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void optionsDialog::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<optionsDialog *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->dataBaseDirectoryChanged(); break;
        case 1: _t->slot_addButtonClicked(); break;
        case 2: _t->slot_removeButtonClicked(); break;
        case 3: _t->slot_selectLVDButtonClicked(); break;
        case 4: _t->slot_selectSRTFButtonClicked(); break;
        case 5: _t->slot_selectMDButtonClicked(); break;
        case 6: _t->slot_selectCDButtonClicked(); break;
        case 7: _t->slot_selectTDButtonClicked(); break;
        case 8: _t->slot_selectSFFButtonClicked(); break;
        case 9: _t->writeDirectories(); break;
        case 10: _t->slot_updateDirectories(); break;
        case 11: _t->slot_logViewerButtonClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (optionsDialog::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&optionsDialog::dataBaseDirectoryChanged)) {
                *result = 0;
                return;
            }
        }
    }
    (void)_a;
}

QT_INIT_METAOBJECT const QMetaObject optionsDialog::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_optionsDialog.data,
    qt_meta_data_optionsDialog,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *optionsDialog::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *optionsDialog::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_optionsDialog.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int optionsDialog::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void optionsDialog::dataBaseDirectoryChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
