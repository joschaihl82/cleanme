/****************************************************************************
** Meta object code from reading C++ file 'freshclamsetter.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "src/freshclamsetter.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'freshclamsetter.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_freshclamsetter_t {
    QByteArrayData data[44];
    char stringdata0[1066];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_freshclamsetter_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_freshclamsetter_t qt_meta_stringdata_freshclamsetter = {
    {
QT_MOC_LITERAL(0, 0, 15), // "freshclamsetter"
QT_MOC_LITERAL(1, 16, 16), // "setBallonMessage"
QT_MOC_LITERAL(2, 33, 0), // ""
QT_MOC_LITERAL(3, 34, 20), // "disableUpdateButtons"
QT_MOC_LITERAL(4, 55, 11), // "reportError"
QT_MOC_LITERAL(5, 67, 14), // "updateDatabase"
QT_MOC_LITERAL(6, 82, 16), // "freshclamStarted"
QT_MOC_LITERAL(7, 99, 19), // "systemStatusChanged"
QT_MOC_LITERAL(8, 119, 15), // "quitApplication"
QT_MOC_LITERAL(9, 135, 27), // "slot_updateNowButtonClicked"
QT_MOC_LITERAL(10, 163, 33), // "slot_startStopDeamonButtonCli..."
QT_MOC_LITERAL(11, 197, 20), // "slot_updaterFinished"
QT_MOC_LITERAL(12, 218, 31), // "slot_fileSystemWatcherTriggered"
QT_MOC_LITERAL(13, 250, 28), // "slot_logFileWatcherTriggered"
QT_MOC_LITERAL(14, 279, 31), // "slot_updateFileWatcherTriggered"
QT_MOC_LITERAL(15, 311, 26), // "slot_clearLogButtonClicked"
QT_MOC_LITERAL(16, 338, 32), // "slot_clearDeamonLogButtonClicked"
QT_MOC_LITERAL(17, 371, 21), // "slot_updaterHasOutput"
QT_MOC_LITERAL(18, 393, 31), // "slot_startDeamonProcessFinished"
QT_MOC_LITERAL(19, 425, 8), // "exitCode"
QT_MOC_LITERAL(20, 434, 20), // "QProcess::ExitStatus"
QT_MOC_LITERAL(21, 455, 10), // "exitStatus"
QT_MOC_LITERAL(22, 466, 23), // "slot_ps_processFinished"
QT_MOC_LITERAL(23, 490, 2), // "rc"
QT_MOC_LITERAL(24, 493, 25), // "slot_disableUpdateButtons"
QT_MOC_LITERAL(25, 519, 27), // "slot_startDelayTimerExpired"
QT_MOC_LITERAL(26, 547, 29), // "slot_runasrootCheckBoxChanged"
QT_MOC_LITERAL(27, 577, 27), // "slot_writeFreshclamSettings"
QT_MOC_LITERAL(28, 605, 18), // "slot_dbPathChanged"
QT_MOC_LITERAL(29, 624, 6), // "dbPath"
QT_MOC_LITERAL(30, 631, 29), // "slot_getDBUserProcessFinished"
QT_MOC_LITERAL(31, 661, 31), // "slot_pidFileSelectButtonClicked"
QT_MOC_LITERAL(32, 693, 37), // "slot_freshclamLocationProcess..."
QT_MOC_LITERAL(33, 731, 38), // "slot_freshclamLocationProcess..."
QT_MOC_LITERAL(34, 770, 36), // "slot_clamscanLocationProcessF..."
QT_MOC_LITERAL(35, 807, 37), // "slot_clamscanLocationProcessH..."
QT_MOC_LITERAL(36, 845, 35), // "slot_setFreshclamsettingsFram..."
QT_MOC_LITERAL(37, 881, 5), // "state"
QT_MOC_LITERAL(38, 887, 20), // "slot_autoStartDaemon"
QT_MOC_LITERAL(39, 908, 33), // "slot_onUpdateExecuteButtonCli..."
QT_MOC_LITERAL(40, 942, 32), // "slot_onErrorExecuteButtonClicked"
QT_MOC_LITERAL(41, 975, 35), // "slot_onOutdatedExecuteButtonC..."
QT_MOC_LITERAL(42, 1011, 26), // "slot_processWatcherExpired"
QT_MOC_LITERAL(43, 1038, 27) // "slot_add_remove_highlighter"

    },
    "freshclamsetter\0setBallonMessage\0\0"
    "disableUpdateButtons\0reportError\0"
    "updateDatabase\0freshclamStarted\0"
    "systemStatusChanged\0quitApplication\0"
    "slot_updateNowButtonClicked\0"
    "slot_startStopDeamonButtonClicked\0"
    "slot_updaterFinished\0"
    "slot_fileSystemWatcherTriggered\0"
    "slot_logFileWatcherTriggered\0"
    "slot_updateFileWatcherTriggered\0"
    "slot_clearLogButtonClicked\0"
    "slot_clearDeamonLogButtonClicked\0"
    "slot_updaterHasOutput\0"
    "slot_startDeamonProcessFinished\0"
    "exitCode\0QProcess::ExitStatus\0exitStatus\0"
    "slot_ps_processFinished\0rc\0"
    "slot_disableUpdateButtons\0"
    "slot_startDelayTimerExpired\0"
    "slot_runasrootCheckBoxChanged\0"
    "slot_writeFreshclamSettings\0"
    "slot_dbPathChanged\0dbPath\0"
    "slot_getDBUserProcessFinished\0"
    "slot_pidFileSelectButtonClicked\0"
    "slot_freshclamLocationProcessFinished\0"
    "slot_freshclamLocationProcessHasOutput\0"
    "slot_clamscanLocationProcessFinished\0"
    "slot_clamscanLocationProcessHasOutput\0"
    "slot_setFreshclamsettingsFrameState\0"
    "state\0slot_autoStartDaemon\0"
    "slot_onUpdateExecuteButtonClicked\0"
    "slot_onErrorExecuteButtonClicked\0"
    "slot_onOutdatedExecuteButtonClicked\0"
    "slot_processWatcherExpired\0"
    "slot_add_remove_highlighter"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_freshclamsetter[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      36,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       7,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,  194,    2, 0x06 /* Public */,
       3,    0,  201,    2, 0x06 /* Public */,
       4,    0,  202,    2, 0x06 /* Public */,
       5,    0,  203,    2, 0x06 /* Public */,
       6,    0,  204,    2, 0x06 /* Public */,
       7,    0,  205,    2, 0x06 /* Public */,
       8,    0,  206,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       9,    0,  207,    2, 0x08 /* Private */,
      10,    0,  208,    2, 0x08 /* Private */,
      11,    1,  209,    2, 0x08 /* Private */,
      12,    0,  212,    2, 0x08 /* Private */,
      13,    0,  213,    2, 0x08 /* Private */,
      14,    0,  214,    2, 0x08 /* Private */,
      15,    0,  215,    2, 0x08 /* Private */,
      16,    0,  216,    2, 0x08 /* Private */,
      17,    0,  217,    2, 0x08 /* Private */,
      18,    2,  218,    2, 0x08 /* Private */,
      22,    1,  223,    2, 0x08 /* Private */,
      24,    0,  226,    2, 0x08 /* Private */,
      25,    0,  227,    2, 0x08 /* Private */,
      26,    0,  228,    2, 0x08 /* Private */,
      27,    0,  229,    2, 0x08 /* Private */,
      28,    1,  230,    2, 0x08 /* Private */,
      30,    0,  233,    2, 0x08 /* Private */,
      31,    0,  234,    2, 0x08 /* Private */,
      32,    0,  235,    2, 0x08 /* Private */,
      33,    0,  236,    2, 0x08 /* Private */,
      34,    0,  237,    2, 0x08 /* Private */,
      35,    0,  238,    2, 0x08 /* Private */,
      36,    1,  239,    2, 0x08 /* Private */,
      38,    0,  242,    2, 0x08 /* Private */,
      39,    0,  243,    2, 0x08 /* Private */,
      40,    0,  244,    2, 0x08 /* Private */,
      41,    0,  245,    2, 0x08 /* Private */,
      42,    0,  246,    2, 0x08 /* Private */,
      43,    1,  247,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, QMetaType::Int, QMetaType::QString, QMetaType::QString,    2,    2,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int,    2,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Int, 0x80000000 | 20,   19,   21,
    QMetaType::Void, QMetaType::Int,   23,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   29,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   37,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   37,

       0        // eod
};

void freshclamsetter::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<freshclamsetter *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->setBallonMessage((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        case 1: _t->disableUpdateButtons(); break;
        case 2: _t->reportError(); break;
        case 3: _t->updateDatabase(); break;
        case 4: _t->freshclamStarted(); break;
        case 5: _t->systemStatusChanged(); break;
        case 6: _t->quitApplication(); break;
        case 7: _t->slot_updateNowButtonClicked(); break;
        case 8: _t->slot_startStopDeamonButtonClicked(); break;
        case 9: _t->slot_updaterFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 10: _t->slot_fileSystemWatcherTriggered(); break;
        case 11: _t->slot_logFileWatcherTriggered(); break;
        case 12: _t->slot_updateFileWatcherTriggered(); break;
        case 13: _t->slot_clearLogButtonClicked(); break;
        case 14: _t->slot_clearDeamonLogButtonClicked(); break;
        case 15: _t->slot_updaterHasOutput(); break;
        case 16: _t->slot_startDeamonProcessFinished((*reinterpret_cast< int(*)>(_a[1])),(*reinterpret_cast< QProcess::ExitStatus(*)>(_a[2]))); break;
        case 17: _t->slot_ps_processFinished((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 18: _t->slot_disableUpdateButtons(); break;
        case 19: _t->slot_startDelayTimerExpired(); break;
        case 20: _t->slot_runasrootCheckBoxChanged(); break;
        case 21: _t->slot_writeFreshclamSettings(); break;
        case 22: _t->slot_dbPathChanged((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 23: _t->slot_getDBUserProcessFinished(); break;
        case 24: _t->slot_pidFileSelectButtonClicked(); break;
        case 25: _t->slot_freshclamLocationProcessFinished(); break;
        case 26: _t->slot_freshclamLocationProcessHasOutput(); break;
        case 27: _t->slot_clamscanLocationProcessFinished(); break;
        case 28: _t->slot_clamscanLocationProcessHasOutput(); break;
        case 29: _t->slot_setFreshclamsettingsFrameState((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 30: _t->slot_autoStartDaemon(); break;
        case 31: _t->slot_onUpdateExecuteButtonClicked(); break;
        case 32: _t->slot_onErrorExecuteButtonClicked(); break;
        case 33: _t->slot_onOutdatedExecuteButtonClicked(); break;
        case 34: _t->slot_processWatcherExpired(); break;
        case 35: _t->slot_add_remove_highlighter((*reinterpret_cast< bool(*)>(_a[1]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (freshclamsetter::*)(int , QString , QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::setBallonMessage)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::disableUpdateButtons)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::reportError)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::updateDatabase)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::freshclamStarted)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::systemStatusChanged)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (freshclamsetter::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&freshclamsetter::quitApplication)) {
                *result = 6;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject freshclamsetter::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_meta_stringdata_freshclamsetter.data,
    qt_meta_data_freshclamsetter,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *freshclamsetter::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *freshclamsetter::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_freshclamsetter.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int freshclamsetter::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 36)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 36;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 36)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 36;
    }
    return _id;
}

// SIGNAL 0
void freshclamsetter::setBallonMessage(int _t1, QString _t2, QString _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void freshclamsetter::disableUpdateButtons()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void freshclamsetter::reportError()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void freshclamsetter::updateDatabase()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void freshclamsetter::freshclamStarted()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void freshclamsetter::systemStatusChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void freshclamsetter::quitApplication()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
