/****************************************************************************
** Meta object code from reading C++ file 'scheduler.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "src/scheduler.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'scheduler.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_scheduler_t {
    QByteArrayData data[17];
    char stringdata0[338];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_scheduler_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_scheduler_t qt_meta_stringdata_scheduler = {
    {
QT_MOC_LITERAL(0, 0, 9), // "scheduler"
QT_MOC_LITERAL(1, 10, 14), // "triggerScanJob"
QT_MOC_LITERAL(2, 25, 0), // ""
QT_MOC_LITERAL(3, 26, 4), // "name"
QT_MOC_LITERAL(4, 31, 10), // "parameters"
QT_MOC_LITERAL(5, 42, 10), // "logChanged"
QT_MOC_LITERAL(6, 53, 33), // "slot_addDailyScanJobButtonCli..."
QT_MOC_LITERAL(7, 87, 34), // "slot_addWeeklyScanJobButtonCl..."
QT_MOC_LITERAL(8, 122, 35), // "slot_addMonthlyScanJobButtonC..."
QT_MOC_LITERAL(9, 158, 19), // "slot_updateProfiles"
QT_MOC_LITERAL(10, 178, 22), // "slot_scanButtonClicked"
QT_MOC_LITERAL(11, 201, 24), // "slot_removeButtonClicked"
QT_MOC_LITERAL(12, 226, 21), // "slot_logButtonClicked"
QT_MOC_LITERAL(13, 248, 22), // "slot_checkTimerTimeout"
QT_MOC_LITERAL(14, 271, 28), // "slot_profileSelectionChanged"
QT_MOC_LITERAL(15, 300, 15), // "slot_logChanged"
QT_MOC_LITERAL(16, 316, 21) // "slot_disableScheduler"

    },
    "scheduler\0triggerScanJob\0\0name\0"
    "parameters\0logChanged\0"
    "slot_addDailyScanJobButtonClicked\0"
    "slot_addWeeklyScanJobButtonClicked\0"
    "slot_addMonthlyScanJobButtonClicked\0"
    "slot_updateProfiles\0slot_scanButtonClicked\0"
    "slot_removeButtonClicked\0slot_logButtonClicked\0"
    "slot_checkTimerTimeout\0"
    "slot_profileSelectionChanged\0"
    "slot_logChanged\0slot_disableScheduler"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_scheduler[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      13,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       2,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,   79,    2, 0x06 /* Public */,
       5,    0,   84,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       6,    0,   85,    2, 0x08 /* Private */,
       7,    0,   86,    2, 0x08 /* Private */,
       8,    0,   87,    2, 0x08 /* Private */,
       9,    0,   88,    2, 0x08 /* Private */,
      10,    1,   89,    2, 0x08 /* Private */,
      11,    1,   92,    2, 0x08 /* Private */,
      12,    1,   95,    2, 0x08 /* Private */,
      13,    0,   98,    2, 0x08 /* Private */,
      14,    0,   99,    2, 0x08 /* Private */,
      15,    0,  100,    2, 0x08 /* Private */,
      16,    0,  101,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QStringList,    3,    4,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void scheduler::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<scheduler *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->triggerScanJob((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QStringList(*)>(_a[2]))); break;
        case 1: _t->logChanged(); break;
        case 2: _t->slot_addDailyScanJobButtonClicked(); break;
        case 3: _t->slot_addWeeklyScanJobButtonClicked(); break;
        case 4: _t->slot_addMonthlyScanJobButtonClicked(); break;
        case 5: _t->slot_updateProfiles(); break;
        case 6: _t->slot_scanButtonClicked((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 7: _t->slot_removeButtonClicked((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 8: _t->slot_logButtonClicked((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 9: _t->slot_checkTimerTimeout(); break;
        case 10: _t->slot_profileSelectionChanged(); break;
        case 11: _t->slot_logChanged(); break;
        case 12: _t->slot_disableScheduler(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (scheduler::*)(QString , QStringList );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scheduler::triggerScanJob)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (scheduler::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&scheduler::logChanged)) {
                *result = 1;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject scheduler::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_scheduler.data,
    qt_meta_data_scheduler,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *scheduler::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *scheduler::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_scheduler.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int scheduler::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 13)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 13;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 13)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 13;
    }
    return _id;
}

// SIGNAL 0
void scheduler::triggerScanJob(QString _t1, QStringList _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void scheduler::logChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
