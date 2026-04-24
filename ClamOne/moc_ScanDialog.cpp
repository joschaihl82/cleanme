/****************************************************************************
** Meta object code from reading C++ file 'ScanDialog.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "ScanDialog.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ScanDialog.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_ScanDialog_t {
    QByteArrayData data[31];
    char stringdata0[558];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_ScanDialog_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_ScanDialog_t qt_meta_stringdata_ScanDialog = {
    {
QT_MOC_LITERAL(0, 0, 10), // "ScanDialog"
QT_MOC_LITERAL(1, 11, 18), // "parseClamdscanLine"
QT_MOC_LITERAL(2, 30, 0), // ""
QT_MOC_LITERAL(3, 31, 4), // "line"
QT_MOC_LITERAL(4, 36, 13), // "setScanActive"
QT_MOC_LITERAL(5, 50, 5), // "state"
QT_MOC_LITERAL(6, 56, 15), // "initScanProcess"
QT_MOC_LITERAL(7, 72, 22), // "listWidgetToStringList"
QT_MOC_LITERAL(8, 95, 14), // "remoteProcKill"
QT_MOC_LITERAL(9, 110, 31), // "on_pushButtonErrorClose_clicked"
QT_MOC_LITERAL(10, 142, 31), // "on_pushButtonQuickClose_clicked"
QT_MOC_LITERAL(11, 174, 30), // "on_pushButtonDeepClose_clicked"
QT_MOC_LITERAL(12, 205, 30), // "on_pushButtonQuickScan_clicked"
QT_MOC_LITERAL(13, 236, 29), // "on_pushButtonDeepScan_clicked"
QT_MOC_LITERAL(14, 266, 29), // "on_pushButtonAddFiles_clicked"
QT_MOC_LITERAL(15, 296, 27), // "on_pushButtonAddDir_clicked"
QT_MOC_LITERAL(16, 324, 33), // "on_pushButtonRunningAbort_cli..."
QT_MOC_LITERAL(17, 358, 33), // "on_pushButtonRunningClose_cli..."
QT_MOC_LITERAL(18, 392, 17), // "removeQuickItemAt"
QT_MOC_LITERAL(19, 410, 4), // "link"
QT_MOC_LITERAL(20, 415, 16), // "removeDeepItemAt"
QT_MOC_LITERAL(21, 432, 11), // "addNextItem"
QT_MOC_LITERAL(22, 444, 4), // "name"
QT_MOC_LITERAL(23, 449, 21), // "ClamOneScanStackOrder"
QT_MOC_LITERAL(24, 471, 4), // "type"
QT_MOC_LITERAL(25, 476, 16), // "processReadyRead"
QT_MOC_LITERAL(26, 493, 6), // "buffer"
QT_MOC_LITERAL(27, 500, 15), // "processFinished"
QT_MOC_LITERAL(28, 516, 23), // "initializeFreelanceScan"
QT_MOC_LITERAL(29, 540, 6), // "active"
QT_MOC_LITERAL(30, 547, 10) // "stringlist"

    },
    "ScanDialog\0parseClamdscanLine\0\0line\0"
    "setScanActive\0state\0initScanProcess\0"
    "listWidgetToStringList\0remoteProcKill\0"
    "on_pushButtonErrorClose_clicked\0"
    "on_pushButtonQuickClose_clicked\0"
    "on_pushButtonDeepClose_clicked\0"
    "on_pushButtonQuickScan_clicked\0"
    "on_pushButtonDeepScan_clicked\0"
    "on_pushButtonAddFiles_clicked\0"
    "on_pushButtonAddDir_clicked\0"
    "on_pushButtonRunningAbort_clicked\0"
    "on_pushButtonRunningClose_clicked\0"
    "removeQuickItemAt\0link\0removeDeepItemAt\0"
    "addNextItem\0name\0ClamOneScanStackOrder\0"
    "type\0processReadyRead\0buffer\0"
    "processFinished\0initializeFreelanceScan\0"
    "active\0stringlist"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_ScanDialog[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      19,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  109,    2, 0x06 /* Public */,
       4,    1,  112,    2, 0x06 /* Public */,
       6,    1,  115,    2, 0x06 /* Public */,
       8,    0,  118,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       9,    0,  119,    2, 0x08 /* Private */,
      10,    0,  120,    2, 0x08 /* Private */,
      11,    0,  121,    2, 0x08 /* Private */,
      12,    0,  122,    2, 0x08 /* Private */,
      13,    0,  123,    2, 0x08 /* Private */,
      14,    0,  124,    2, 0x08 /* Private */,
      15,    0,  125,    2, 0x08 /* Private */,
      16,    0,  126,    2, 0x08 /* Private */,
      17,    0,  127,    2, 0x08 /* Private */,
      18,    1,  128,    2, 0x08 /* Private */,
      20,    1,  131,    2, 0x08 /* Private */,
      21,    2,  134,    2, 0x08 /* Private */,
      25,    1,  139,    2, 0x0a /* Public */,
      27,    0,  142,    2, 0x0a /* Public */,
      28,    2,  143,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QByteArray,    3,
    QMetaType::Void, QMetaType::Bool,    5,
    QMetaType::Void, QMetaType::QStringList,    7,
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
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString, 0x80000000 | 23,   22,   24,
    QMetaType::Void, QMetaType::QByteArray,   26,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool, QMetaType::QStringList,   29,   30,

       0        // eod
};

void ScanDialog::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<ScanDialog *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->parseClamdscanLine((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 1: _t->setScanActive((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->initScanProcess((*reinterpret_cast< QStringList(*)>(_a[1]))); break;
        case 3: _t->remoteProcKill(); break;
        case 4: _t->on_pushButtonErrorClose_clicked(); break;
        case 5: _t->on_pushButtonQuickClose_clicked(); break;
        case 6: _t->on_pushButtonDeepClose_clicked(); break;
        case 7: _t->on_pushButtonQuickScan_clicked(); break;
        case 8: _t->on_pushButtonDeepScan_clicked(); break;
        case 9: _t->on_pushButtonAddFiles_clicked(); break;
        case 10: _t->on_pushButtonAddDir_clicked(); break;
        case 11: _t->on_pushButtonRunningAbort_clicked(); break;
        case 12: _t->on_pushButtonRunningClose_clicked(); break;
        case 13: _t->removeQuickItemAt((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 14: _t->removeDeepItemAt((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 15: _t->addNextItem((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< ClamOneScanStackOrder(*)>(_a[2]))); break;
        case 16: _t->processReadyRead((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 17: _t->processFinished(); break;
        case 18: _t->initializeFreelanceScan((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< QStringList(*)>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (ScanDialog::*)(QByteArray );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ScanDialog::parseClamdscanLine)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (ScanDialog::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ScanDialog::setScanActive)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (ScanDialog::*)(QStringList );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ScanDialog::initScanProcess)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (ScanDialog::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&ScanDialog::remoteProcKill)) {
                *result = 3;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject ScanDialog::staticMetaObject = { {
    QMetaObject::SuperData::link<QDialog::staticMetaObject>(),
    qt_meta_stringdata_ScanDialog.data,
    qt_meta_data_ScanDialog,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *ScanDialog::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ScanDialog::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ScanDialog.stringdata0))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int ScanDialog::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 19)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 19;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 19)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 19;
    }
    return _id;
}

// SIGNAL 0
void ScanDialog::parseClamdscanLine(QByteArray _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void ScanDialog::setScanActive(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void ScanDialog::initScanProcess(QStringList _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void ScanDialog::remoteProcKill()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
