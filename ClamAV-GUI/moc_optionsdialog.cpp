/****************************************************************************
** Meta object code from reading C++ file 'optionsdialog.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "src/optionsdialog.h"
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
    QByteArrayData data[19];
    char stringdata0[411];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_optionsDialog_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_optionsDialog_t qt_meta_stringdata_optionsDialog = {
    {
QT_MOC_LITERAL(0, 0, 13), // "optionsDialog"
QT_MOC_LITERAL(1, 14, 19), // "databasePathChanged"
QT_MOC_LITERAL(2, 34, 0), // ""
QT_MOC_LITERAL(3, 35, 4), // "path"
QT_MOC_LITERAL(4, 40, 14), // "updateDatabase"
QT_MOC_LITERAL(5, 55, 15), // "updateClamdConf"
QT_MOC_LITERAL(6, 71, 19), // "systemStatusChanged"
QT_MOC_LITERAL(7, 91, 27), // "slot_selectLVDButtonClicked"
QT_MOC_LITERAL(8, 119, 28), // "slot_selectSRTFButtonClicked"
QT_MOC_LITERAL(9, 148, 26), // "slot_selectMDButtonClicked"
QT_MOC_LITERAL(10, 175, 26), // "slot_selectCDButtonClicked"
QT_MOC_LITERAL(11, 202, 26), // "slot_selectTDButtonClicked"
QT_MOC_LITERAL(12, 229, 27), // "slot_selectSFFButtonClicked"
QT_MOC_LITERAL(13, 257, 16), // "writeDirectories"
QT_MOC_LITERAL(14, 274, 22), // "slot_updateDirectories"
QT_MOC_LITERAL(15, 297, 27), // "slot_logViewerButtonClicked"
QT_MOC_LITERAL(16, 325, 32), // "slot_getClamscanProcessHasOutput"
QT_MOC_LITERAL(17, 358, 31), // "slot_getClamscanProcessFinished"
QT_MOC_LITERAL(18, 390, 20) // "slot_updateClamdConf"

    },
    "optionsDialog\0databasePathChanged\0\0"
    "path\0updateDatabase\0updateClamdConf\0"
    "systemStatusChanged\0slot_selectLVDButtonClicked\0"
    "slot_selectSRTFButtonClicked\0"
    "slot_selectMDButtonClicked\0"
    "slot_selectCDButtonClicked\0"
    "slot_selectTDButtonClicked\0"
    "slot_selectSFFButtonClicked\0"
    "writeDirectories\0slot_updateDirectories\0"
    "slot_logViewerButtonClicked\0"
    "slot_getClamscanProcessHasOutput\0"
    "slot_getClamscanProcessFinished\0"
    "slot_updateClamdConf"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_optionsDialog[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      16,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   94,    2, 0x06 /* Public */,
       4,    0,   97,    2, 0x06 /* Public */,
       5,    0,   98,    2, 0x06 /* Public */,
       6,    0,   99,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       7,    0,  100,    2, 0x08 /* Private */,
       8,    0,  101,    2, 0x08 /* Private */,
       9,    0,  102,    2, 0x08 /* Private */,
      10,    0,  103,    2, 0x08 /* Private */,
      11,    0,  104,    2, 0x08 /* Private */,
      12,    0,  105,    2, 0x08 /* Private */,
      13,    0,  106,    2, 0x08 /* Private */,
      14,    0,  107,    2, 0x08 /* Private */,
      15,    0,  108,    2, 0x08 /* Private */,
      16,    0,  109,    2, 0x08 /* Private */,
      17,    0,  110,    2, 0x08 /* Private */,
      18,    0,  111,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void,
    QMetaType::Void,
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
    QMetaType::Void,

       0        // eod
};

void optionsDialog::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<optionsDialog *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->databasePathChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 1: _t->updateDatabase(); break;
        case 2: _t->updateClamdConf(); break;
        case 3: _t->systemStatusChanged(); break;
        case 4: _t->slot_selectLVDButtonClicked(); break;
        case 5: _t->slot_selectSRTFButtonClicked(); break;
        case 6: _t->slot_selectMDButtonClicked(); break;
        case 7: _t->slot_selectCDButtonClicked(); break;
        case 8: _t->slot_selectTDButtonClicked(); break;
        case 9: _t->slot_selectSFFButtonClicked(); break;
        case 10: _t->writeDirectories(); break;
        case 11: _t->slot_updateDirectories(); break;
        case 12: _t->slot_logViewerButtonClicked(); break;
        case 13: _t->slot_getClamscanProcessHasOutput(); break;
        case 14: _t->slot_getClamscanProcessFinished(); break;
        case 15: _t->slot_updateClamdConf(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (optionsDialog::*)(QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&optionsDialog::databasePathChanged)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (optionsDialog::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&optionsDialog::updateDatabase)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (optionsDialog::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&optionsDialog::updateClamdConf)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (optionsDialog::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&optionsDialog::systemStatusChanged)) {
                *result = 3;
                return;
            }
        }
    }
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
        if (_id < 16)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 16;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 16)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 16;
    }
    return _id;
}

// SIGNAL 0
void optionsDialog::databasePathChanged(QString _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void optionsDialog::updateDatabase()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void optionsDialog::updateClamdConf()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void optionsDialog::systemStatusChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
