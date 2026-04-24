/****************************************************************************
** Meta object code from reading C++ file 'clamav_gui.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/clamav_gui.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'clamav_gui.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_clamav_gui_t {
    QByteArrayData data[25];
    char stringdata0[553];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_clamav_gui_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_clamav_gui_t qt_meta_stringdata_clamav_gui = {
    {
QT_MOC_LITERAL(0, 0, 10), // "clamav_gui"
QT_MOC_LITERAL(1, 11, 25), // "showHideDropZoneTriggered"
QT_MOC_LITERAL(2, 37, 0), // ""
QT_MOC_LITERAL(3, 38, 14), // "setScannerForm"
QT_MOC_LITERAL(4, 53, 15), // "scanJobFinished"
QT_MOC_LITERAL(5, 69, 23), // "slot_setMainWindowState"
QT_MOC_LITERAL(6, 93, 38), // "slot_actionShowHideMainWindow..."
QT_MOC_LITERAL(7, 132, 28), // "slot_systemTrayIconActivated"
QT_MOC_LITERAL(8, 161, 33), // "QSystemTrayIcon::ActivationRe..."
QT_MOC_LITERAL(9, 195, 36), // "slot_actionShowHideDropZoneTr..."
QT_MOC_LITERAL(10, 232, 15), // "slot_hideWindow"
QT_MOC_LITERAL(11, 248, 16), // "slot_scanRequest"
QT_MOC_LITERAL(12, 265, 24), // "slot_mainWinTimerTimeout"
QT_MOC_LITERAL(13, 290, 28), // "slot_scanProcessHasStdOutput"
QT_MOC_LITERAL(14, 319, 28), // "slot_scanProcessHasErrOutput"
QT_MOC_LITERAL(15, 348, 24), // "slot_scanProcessFinished"
QT_MOC_LITERAL(16, 373, 20), // "QProcess::ExitStatus"
QT_MOC_LITERAL(17, 394, 14), // "slot_abortScan"
QT_MOC_LITERAL(18, 409, 17), // "slot_showDropZone"
QT_MOC_LITERAL(19, 427, 19), // "slot_receiveScanJob"
QT_MOC_LITERAL(20, 447, 30), // "slot_setTrayIconBalloonMessage"
QT_MOC_LITERAL(21, 478, 17), // "slot_closeRequest"
QT_MOC_LITERAL(22, 496, 8), // "QWidget*"
QT_MOC_LITERAL(23, 505, 21), // "slot_logoTimerTimeout"
QT_MOC_LITERAL(24, 527, 25) // "slot_showLogoTimerTimeout"

    },
    "clamav_gui\0showHideDropZoneTriggered\0"
    "\0setScannerForm\0scanJobFinished\0"
    "slot_setMainWindowState\0"
    "slot_actionShowHideMainWindowTriggered\0"
    "slot_systemTrayIconActivated\0"
    "QSystemTrayIcon::ActivationReason\0"
    "slot_actionShowHideDropZoneTriggered\0"
    "slot_hideWindow\0slot_scanRequest\0"
    "slot_mainWinTimerTimeout\0"
    "slot_scanProcessHasStdOutput\0"
    "slot_scanProcessHasErrOutput\0"
    "slot_scanProcessFinished\0QProcess::ExitStatus\0"
    "slot_abortScan\0slot_showDropZone\0"
    "slot_receiveScanJob\0slot_setTrayIconBalloonMessage\0"
    "slot_closeRequest\0QWidget*\0"
    "slot_logoTimerTimeout\0slot_showLogoTimerTimeout"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_clamav_gui[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      20,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    0,  114,    2, 0x06 /* Public */,
       3,    1,  115,    2, 0x06 /* Public */,
       4,    0,  118,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    1,  119,    2, 0x08 /* Private */,
       6,    0,  122,    2, 0x08 /* Private */,
       7,    1,  123,    2, 0x08 /* Private */,
       9,    0,  126,    2, 0x08 /* Private */,
      10,    0,  127,    2, 0x08 /* Private */,
      11,    1,  128,    2, 0x08 /* Private */,
      12,    0,  131,    2, 0x08 /* Private */,
      13,    0,  132,    2, 0x08 /* Private */,
      14,    0,  133,    2, 0x08 /* Private */,
      15,    2,  134,    2, 0x08 /* Private */,
      17,    0,  139,    2, 0x08 /* Private */,
      18,    0,  140,    2, 0x08 /* Private */,
      19,    2,  141,    2, 0x08 /* Private */,
      20,    3,  146,    2, 0x08 /* Private */,
      21,    1,  153,    2, 0x08 /* Private */,
      23,    0,  156,    2, 0x08 /* Private */,
      24,    0,  157,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,    2,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void, QMetaType::Bool,    2,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 8,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QStringList,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 16,    2,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString, QMetaType::QStringList,    2,    2,
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::QString,    2,    2,    2,
    QMetaType::Void, 0x80000000 | 22,    2,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void clamav_gui::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<clamav_gui *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->showHideDropZoneTriggered(); break;
        case 1: _t->setScannerForm((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 2: _t->scanJobFinished(); break;
        case 3: _t->slot_setMainWindowState((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 4: _t->slot_actionShowHideMainWindowTriggered(); break;
        case 5: _t->slot_systemTrayIconActivated((*reinterpret_cast< QSystemTrayIcon::ActivationReason(*)>(_a[1]))); break;
        case 6: _t->slot_actionShowHideDropZoneTriggered(); break;
        case 7: _t->slot_hideWindow(); break;
        case 8: _t->slot_scanRequest((*reinterpret_cast< QStringList(*)>(_a[1]))); break;
        case 9: _t->slot_mainWinTimerTimeout(); break;
        case 10: _t->slot_scanProcessHasStdOutput(); break;
        case 11: _t->slot_scanProcessHasErrOutput(); break;
        case 12: _t->slot_scanProcessFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QProcess::ExitStatus(*)>(_a[2]))); break;
        case 13: _t->slot_abortScan(); break;
        case 14: _t->slot_showDropZone(); break;
        case 15: _t->slot_receiveScanJob((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QStringList(*)>(_a[2]))); break;
        case 16: _t->slot_setTrayIconBalloonMessage((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        case 17: _t->slot_closeRequest((*reinterpret_cast< QWidget*(*)>(_a[1]))); break;
        case 18: _t->slot_logoTimerTimeout(); break;
        case 19: _t->slot_showLogoTimerTimeout(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 17:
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
            using _t = void (clamav_gui::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&clamav_gui::showHideDropZoneTriggered)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (clamav_gui::*)(bool );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&clamav_gui::setScannerForm)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (clamav_gui::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&clamav_gui::scanJobFinished)) {
                *result = 2;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject clamav_gui::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_clamav_gui.data,
    qt_meta_data_clamav_gui,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *clamav_gui::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *clamav_gui::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_clamav_gui.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int clamav_gui::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 20)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 20;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 20)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 20;
    }
    return _id;
}

// SIGNAL 0
void clamav_gui::showHideDropZoneTriggered()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void clamav_gui::setScannerForm(bool _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void clamav_gui::scanJobFinished()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
