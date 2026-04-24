/****************************************************************************
** Meta object code from reading C++ file 'schedulescanobject.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/schedulescanobject.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'schedulescanobject.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_scheduleScanObject_t {
    QByteArrayData data[15];
    char stringdata0[320];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_scheduleScanObject_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_scheduleScanObject_t qt_meta_stringdata_scheduleScanObject = {
    {
QT_MOC_LITERAL(0, 0, 18), // "scheduleScanObject"
QT_MOC_LITERAL(1, 19, 16), // "sendStatusReport"
QT_MOC_LITERAL(2, 36, 0), // ""
QT_MOC_LITERAL(3, 37, 19), // "scanProcessFinished"
QT_MOC_LITERAL(4, 57, 12), // "closeRequest"
QT_MOC_LITERAL(5, 70, 8), // "QWidget*"
QT_MOC_LITERAL(6, 79, 22), // "slot_stopButtonClicked"
QT_MOC_LITERAL(7, 102, 23), // "slot_closeButtonClicked"
QT_MOC_LITERAL(8, 126, 28), // "slot_scanProcessHasStdOutput"
QT_MOC_LITERAL(9, 155, 28), // "slot_scanProcessHasErrOutput"
QT_MOC_LITERAL(10, 184, 24), // "slot_scanProcessFinished"
QT_MOC_LITERAL(11, 209, 20), // "QProcess::ExitStatus"
QT_MOC_LITERAL(12, 230, 28), // "slot_closeWindowTimerTimeout"
QT_MOC_LITERAL(13, 259, 28), // "slot_totalErrorButtonClicked"
QT_MOC_LITERAL(14, 288, 31) // "slot_infectedFilesButtonClicked"

    },
    "scheduleScanObject\0sendStatusReport\0"
    "\0scanProcessFinished\0closeRequest\0"
    "QWidget*\0slot_stopButtonClicked\0"
    "slot_closeButtonClicked\0"
    "slot_scanProcessHasStdOutput\0"
    "slot_scanProcessHasErrOutput\0"
    "slot_scanProcessFinished\0QProcess::ExitStatus\0"
    "slot_closeWindowTimerTimeout\0"
    "slot_totalErrorButtonClicked\0"
    "slot_infectedFilesButtonClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_scheduleScanObject[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      11,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   69,    2, 0x06 /* Public */,
       3,    0,   76,    2, 0x06 /* Public */,
       4,    1,   77,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       6,    0,   80,    2, 0x08 /* Private */,
       7,    0,   81,    2, 0x08 /* Private */,
       8,    0,   82,    2, 0x08 /* Private */,
       9,    0,   83,    2, 0x08 /* Private */,
      10,    2,   84,    2, 0x08 /* Private */,
      12,    0,   89,    2, 0x08 /* Private */,
      13,    0,   90,    2, 0x08 /* Private */,
      14,    0,   91,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::QString,    2,    2,    2,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 5,    2,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 11,    2,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void scheduleScanObject::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<scheduleScanObject *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->sendStatusReport((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        case 1: _t->scanProcessFinished(); break;
        case 2: _t->closeRequest((*reinterpret_cast< QWidget*(*)>(_a[1]))); break;
        case 3: _t->slot_stopButtonClicked(); break;
        case 4: _t->slot_closeButtonClicked(); break;
        case 5: _t->slot_scanProcessHasStdOutput(); break;
        case 6: _t->slot_scanProcessHasErrOutput(); break;
        case 7: _t->slot_scanProcessFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QProcess::ExitStatus(*)>(_a[2]))); break;
        case 8: _t->slot_closeWindowTimerTimeout(); break;
        case 9: _t->slot_totalErrorButtonClicked(); break;
        case 10: _t->slot_infectedFilesButtonClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 2:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QWidget* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (scheduleScanObject::*)(int , QString , QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scheduleScanObject::sendStatusReport)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (scheduleScanObject::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scheduleScanObject::scanProcessFinished)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (scheduleScanObject::*)(QWidget * );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scheduleScanObject::closeRequest)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject scheduleScanObject::staticMetaObject = { {
    QMetaObject::SuperData::link<QDialog::staticMetaObject>(),
    qt_meta_stringdata_scheduleScanObject.data,
    qt_meta_data_scheduleScanObject,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *scheduleScanObject::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *scheduleScanObject::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_scheduleScanObject.stringdata0))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int scheduleScanObject::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void scheduleScanObject::sendStatusReport(int _t1, QString _t2, QString _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void scheduleScanObject::scanProcessFinished()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void scheduleScanObject::closeRequest(QWidget * _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
