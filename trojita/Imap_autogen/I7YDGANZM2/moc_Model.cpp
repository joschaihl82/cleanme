/****************************************************************************
** Meta object code from reading C++ file 'Model.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../src/Imap/Model/Model.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#include <QtCore/QList>
#include <QtCore/QVector>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'Model.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_Imap__Mailbox__Model_t {
    QByteArrayData data[74];
    char stringdata0[1229];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_Imap__Mailbox__Model_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_Imap__Mailbox__Model_t qt_meta_stringdata_Imap__Mailbox__Model = {
    {
QT_MOC_LITERAL(0, 0, 20), // "Imap::Mailbox::Model"
QT_MOC_LITERAL(1, 21, 13), // "alertReceived"
QT_MOC_LITERAL(2, 35, 0), // ""
QT_MOC_LITERAL(3, 36, 7), // "message"
QT_MOC_LITERAL(4, 44, 20), // "networkPolicyOffline"
QT_MOC_LITERAL(5, 65, 22), // "networkPolicyExpensive"
QT_MOC_LITERAL(6, 88, 19), // "networkPolicyOnline"
QT_MOC_LITERAL(7, 108, 20), // "networkPolicyChanged"
QT_MOC_LITERAL(8, 129, 15), // "connectionError"
QT_MOC_LITERAL(9, 145, 13), // "authRequested"
QT_MOC_LITERAL(10, 159, 17), // "authAttemptFailed"
QT_MOC_LITERAL(11, 177, 16), // "needsSslDecision"
QT_MOC_LITERAL(12, 194, 22), // "QList<QSslCertificate>"
QT_MOC_LITERAL(13, 217, 12), // "certificates"
QT_MOC_LITERAL(14, 230, 16), // "QList<QSslError>"
QT_MOC_LITERAL(15, 247, 9), // "sslErrors"
QT_MOC_LITERAL(16, 257, 23), // "requireStartTlsInFuture"
QT_MOC_LITERAL(17, 281, 27), // "messageCountPossiblyChanged"
QT_MOC_LITERAL(18, 309, 11), // "QModelIndex"
QT_MOC_LITERAL(19, 321, 7), // "mailbox"
QT_MOC_LITERAL(20, 329, 23), // "mailboxCreationSucceded"
QT_MOC_LITERAL(21, 353, 21), // "mailboxCreationFailed"
QT_MOC_LITERAL(22, 375, 23), // "mailboxDeletionSucceded"
QT_MOC_LITERAL(23, 399, 21), // "mailboxDeletionFailed"
QT_MOC_LITERAL(24, 421, 22), // "connectionStateChanged"
QT_MOC_LITERAL(25, 444, 6), // "parser"
QT_MOC_LITERAL(26, 451, 21), // "Imap::ConnectionState"
QT_MOC_LITERAL(27, 473, 5), // "state"
QT_MOC_LITERAL(28, 479, 19), // "logParserFatalError"
QT_MOC_LITERAL(29, 499, 14), // "exceptionClass"
QT_MOC_LITERAL(30, 514, 4), // "line"
QT_MOC_LITERAL(31, 519, 8), // "position"
QT_MOC_LITERAL(32, 528, 22), // "mailboxSyncingProgress"
QT_MOC_LITERAL(33, 551, 37), // "Imap::Mailbox::MailboxSyncing..."
QT_MOC_LITERAL(34, 589, 25), // "mailboxFirstUnseenMessage"
QT_MOC_LITERAL(35, 615, 8), // "maillbox"
QT_MOC_LITERAL(36, 624, 18), // "threadingAvailable"
QT_MOC_LITERAL(37, 643, 9), // "algorithm"
QT_MOC_LITERAL(38, 653, 14), // "searchCriteria"
QT_MOC_LITERAL(39, 668, 39), // "QVector<Imap::Responses::Thre..."
QT_MOC_LITERAL(40, 708, 7), // "mapping"
QT_MOC_LITERAL(41, 716, 15), // "threadingFailed"
QT_MOC_LITERAL(42, 732, 19), // "capabilitiesUpdated"
QT_MOC_LITERAL(43, 752, 12), // "capabilities"
QT_MOC_LITERAL(44, 765, 6), // "logged"
QT_MOC_LITERAL(45, 772, 8), // "parserId"
QT_MOC_LITERAL(46, 781, 18), // "Common::LogMessage"
QT_MOC_LITERAL(47, 800, 17), // "reloadMailboxList"
QT_MOC_LITERAL(48, 818, 17), // "setNetworkOffline"
QT_MOC_LITERAL(49, 836, 19), // "setNetworkExpensive"
QT_MOC_LITERAL(50, 856, 16), // "setNetworkOnline"
QT_MOC_LITERAL(51, 873, 15), // "switchToMailbox"
QT_MOC_LITERAL(52, 889, 4), // "mbox"
QT_MOC_LITERAL(53, 894, 9), // "taskModel"
QT_MOC_LITERAL(54, 904, 19), // "QAbstractItemModel*"
QT_MOC_LITERAL(55, 924, 12), // "setSslPolicy"
QT_MOC_LITERAL(56, 937, 8), // "sslChain"
QT_MOC_LITERAL(57, 946, 7), // "proceed"
QT_MOC_LITERAL(58, 954, 26), // "invalidateAllMessageCounts"
QT_MOC_LITERAL(59, 981, 24), // "handleSocketStateChanged"
QT_MOC_LITERAL(60, 1006, 13), // "Imap::Parser*"
QT_MOC_LITERAL(61, 1020, 22), // "slotParserLineReceived"
QT_MOC_LITERAL(62, 1043, 18), // "slotParserLineSent"
QT_MOC_LITERAL(63, 1062, 16), // "slotTasksChanged"
QT_MOC_LITERAL(64, 1079, 13), // "slotTaskDying"
QT_MOC_LITERAL(65, 1093, 3), // "obj"
QT_MOC_LITERAL(66, 1097, 36), // "slotNetworkConnectivityStatus..."
QT_MOC_LITERAL(67, 1134, 6), // "online"
QT_MOC_LITERAL(68, 1141, 16), // "responseReceived"
QT_MOC_LITERAL(69, 1158, 13), // "runReadyTasks"
QT_MOC_LITERAL(70, 1172, 8), // "imapUser"
QT_MOC_LITERAL(71, 1181, 12), // "imapPassword"
QT_MOC_LITERAL(72, 1194, 18), // "isNetworkAvailable"
QT_MOC_LITERAL(73, 1213, 15) // "isNetworkOnline"

    },
    "Imap::Mailbox::Model\0alertReceived\0\0"
    "message\0networkPolicyOffline\0"
    "networkPolicyExpensive\0networkPolicyOnline\0"
    "networkPolicyChanged\0connectionError\0"
    "authRequested\0authAttemptFailed\0"
    "needsSslDecision\0QList<QSslCertificate>\0"
    "certificates\0QList<QSslError>\0sslErrors\0"
    "requireStartTlsInFuture\0"
    "messageCountPossiblyChanged\0QModelIndex\0"
    "mailbox\0mailboxCreationSucceded\0"
    "mailboxCreationFailed\0mailboxDeletionSucceded\0"
    "mailboxDeletionFailed\0connectionStateChanged\0"
    "parser\0Imap::ConnectionState\0state\0"
    "logParserFatalError\0exceptionClass\0"
    "line\0position\0mailboxSyncingProgress\0"
    "Imap::Mailbox::MailboxSyncingProgress\0"
    "mailboxFirstUnseenMessage\0maillbox\0"
    "threadingAvailable\0algorithm\0"
    "searchCriteria\0QVector<Imap::Responses::ThreadingNode>\0"
    "mapping\0threadingFailed\0capabilitiesUpdated\0"
    "capabilities\0logged\0parserId\0"
    "Common::LogMessage\0reloadMailboxList\0"
    "setNetworkOffline\0setNetworkExpensive\0"
    "setNetworkOnline\0switchToMailbox\0mbox\0"
    "taskModel\0QAbstractItemModel*\0"
    "setSslPolicy\0sslChain\0proceed\0"
    "invalidateAllMessageCounts\0"
    "handleSocketStateChanged\0Imap::Parser*\0"
    "slotParserLineReceived\0slotParserLineSent\0"
    "slotTasksChanged\0slotTaskDying\0obj\0"
    "slotNetworkConnectivityStatusChanged\0"
    "online\0responseReceived\0runReadyTasks\0"
    "imapUser\0imapPassword\0isNetworkAvailable\0"
    "isNetworkOnline"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_Imap__Mailbox__Model[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
      40,   14, // methods
       4,  346, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
      23,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,  214,    2, 0x06 /* Public */,
       4,    0,  217,    2, 0x06 /* Public */,
       5,    0,  218,    2, 0x06 /* Public */,
       6,    0,  219,    2, 0x06 /* Public */,
       7,    0,  220,    2, 0x06 /* Public */,
       8,    1,  221,    2, 0x06 /* Public */,
       9,    0,  224,    2, 0x06 /* Public */,
      10,    1,  225,    2, 0x06 /* Public */,
      11,    2,  228,    2, 0x06 /* Public */,
      16,    0,  233,    2, 0x06 /* Public */,
      17,    1,  234,    2, 0x06 /* Public */,
      20,    1,  237,    2, 0x06 /* Public */,
      21,    2,  240,    2, 0x06 /* Public */,
      22,    1,  245,    2, 0x06 /* Public */,
      23,    2,  248,    2, 0x06 /* Public */,
      24,    2,  253,    2, 0x06 /* Public */,
      28,    5,  258,    2, 0x06 /* Public */,
      32,    2,  269,    2, 0x06 /* Public */,
      34,    2,  274,    2, 0x06 /* Public */,
      36,    4,  279,    2, 0x06 /* Public */,
      41,    3,  288,    2, 0x06 /* Public */,
      42,    1,  295,    2, 0x06 /* Public */,
      44,    2,  298,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      47,    0,  303,    2, 0x0a /* Public */,
      48,    0,  304,    2, 0x0a /* Public */,
      49,    0,  305,    2, 0x0a /* Public */,
      50,    0,  306,    2, 0x0a /* Public */,
      51,    1,  307,    2, 0x0a /* Public */,
      53,    0,  310,    2, 0x0a /* Public */,
      55,    3,  311,    2, 0x0a /* Public */,
      58,    0,  318,    2, 0x0a /* Public */,
      59,    2,  319,    2, 0x08 /* Private */,
      61,    2,  324,    2, 0x08 /* Private */,
      62,    2,  329,    2, 0x08 /* Private */,
      63,    0,  334,    2, 0x08 /* Private */,
      64,    1,  335,    2, 0x08 /* Private */,
      66,    1,  338,    2, 0x08 /* Private */,
      68,    0,  341,    2, 0x09 /* Protected */,
      68,    1,  342,    2, 0x09 /* Protected */,
      69,    0,  345,    2, 0x09 /* Protected */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, 0x80000000 | 12, 0x80000000 | 14,   13,   15,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 18,   19,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   19,    3,
    QMetaType::Void, QMetaType::QString,   19,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   19,    3,
    QMetaType::Void, QMetaType::QObjectStar, 0x80000000 | 26,   25,   27,
    QMetaType::Void, QMetaType::UInt, QMetaType::QString, QMetaType::QString, QMetaType::QByteArray, QMetaType::Int,   25,   29,    3,   30,   31,
    QMetaType::Void, 0x80000000 | 18, 0x80000000 | 33,   19,   27,
    QMetaType::Void, 0x80000000 | 18, 0x80000000 | 18,   35,    3,
    QMetaType::Void, 0x80000000 | 18, QMetaType::QByteArray, QMetaType::QStringList, 0x80000000 | 39,   19,   37,   38,   40,
    QMetaType::Void, 0x80000000 | 18, QMetaType::QByteArray, QMetaType::QStringList,   19,   37,   38,
    QMetaType::Void, QMetaType::QStringList,   43,
    QMetaType::Void, QMetaType::UInt, 0x80000000 | 46,   45,    3,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 18,   52,
    0x80000000 | 54,
    QMetaType::Void, 0x80000000 | 12, 0x80000000 | 14, QMetaType::Bool,   56,   15,   57,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 60, 0x80000000 | 26,   25,   27,
    QMetaType::Void, 0x80000000 | 60, QMetaType::QByteArray,   25,   30,
    QMetaType::Void, 0x80000000 | 60, QMetaType::QByteArray,   25,   30,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QObjectStar,   65,
    QMetaType::Void, QMetaType::Bool,   67,
    QMetaType::Void,
    QMetaType::Void, 0x80000000 | 60,   25,
    QMetaType::Void,

 // properties: name, type, flags
      70, QMetaType::QString, 0x00095103,
      71, QMetaType::QString, 0x00095107,
      72, QMetaType::Bool, 0x00495001,
      73, QMetaType::Bool, 0x00495001,

 // properties: notify_signal_id
       0,
       0,
       4,
       4,

       0        // eod
};

void Imap::Mailbox::Model::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<Model *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->alertReceived((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 1: _t->networkPolicyOffline(); break;
        case 2: _t->networkPolicyExpensive(); break;
        case 3: _t->networkPolicyOnline(); break;
        case 4: _t->networkPolicyChanged(); break;
        case 5: _t->connectionError((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 6: _t->authRequested(); break;
        case 7: _t->authAttemptFailed((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 8: _t->needsSslDecision((*reinterpret_cast< const QList<QSslCertificate>(*)>(_a[1])),(*reinterpret_cast< const QList<QSslError>(*)>(_a[2]))); break;
        case 9: _t->requireStartTlsInFuture(); break;
        case 10: _t->messageCountPossiblyChanged((*reinterpret_cast< const QModelIndex(*)>(_a[1]))); break;
        case 11: _t->mailboxCreationSucceded((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 12: _t->mailboxCreationFailed((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 13: _t->mailboxDeletionSucceded((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 14: _t->mailboxDeletionFailed((*reinterpret_cast< const QString(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2]))); break;
        case 15: _t->connectionStateChanged((*reinterpret_cast< QObject*(*)>(_a[1])),(*reinterpret_cast< Imap::ConnectionState(*)>(_a[2]))); break;
        case 16: _t->logParserFatalError((*reinterpret_cast< uint(*)>(_a[1])),(*reinterpret_cast< const QString(*)>(_a[2])),(*reinterpret_cast< const QString(*)>(_a[3])),(*reinterpret_cast< const QByteArray(*)>(_a[4])),(*reinterpret_cast< int(*)>(_a[5]))); break;
        case 17: _t->mailboxSyncingProgress((*reinterpret_cast< const QModelIndex(*)>(_a[1])),(*reinterpret_cast< Imap::Mailbox::MailboxSyncingProgress(*)>(_a[2]))); break;
        case 18: _t->mailboxFirstUnseenMessage((*reinterpret_cast< const QModelIndex(*)>(_a[1])),(*reinterpret_cast< const QModelIndex(*)>(_a[2]))); break;
        case 19: _t->threadingAvailable((*reinterpret_cast< const QModelIndex(*)>(_a[1])),(*reinterpret_cast< const QByteArray(*)>(_a[2])),(*reinterpret_cast< const QStringList(*)>(_a[3])),(*reinterpret_cast< const QVector<Imap::Responses::ThreadingNode>(*)>(_a[4]))); break;
        case 20: _t->threadingFailed((*reinterpret_cast< const QModelIndex(*)>(_a[1])),(*reinterpret_cast< const QByteArray(*)>(_a[2])),(*reinterpret_cast< const QStringList(*)>(_a[3]))); break;
        case 21: _t->capabilitiesUpdated((*reinterpret_cast< const QStringList(*)>(_a[1]))); break;
        case 22: _t->logged((*reinterpret_cast< uint(*)>(_a[1])),(*reinterpret_cast< const Common::LogMessage(*)>(_a[2]))); break;
        case 23: _t->reloadMailboxList(); break;
        case 24: _t->setNetworkOffline(); break;
        case 25: _t->setNetworkExpensive(); break;
        case 26: _t->setNetworkOnline(); break;
        case 27: _t->switchToMailbox((*reinterpret_cast< const QModelIndex(*)>(_a[1]))); break;
        case 28: { QAbstractItemModel* _r = _t->taskModel();
            if (_a[0]) *reinterpret_cast< QAbstractItemModel**>(_a[0]) = std::move(_r); }  break;
        case 29: _t->setSslPolicy((*reinterpret_cast< const QList<QSslCertificate>(*)>(_a[1])),(*reinterpret_cast< const QList<QSslError>(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3]))); break;
        case 30: _t->invalidateAllMessageCounts(); break;
        case 31: _t->handleSocketStateChanged((*reinterpret_cast< Imap::Parser*(*)>(_a[1])),(*reinterpret_cast< Imap::ConnectionState(*)>(_a[2]))); break;
        case 32: _t->slotParserLineReceived((*reinterpret_cast< Imap::Parser*(*)>(_a[1])),(*reinterpret_cast< const QByteArray(*)>(_a[2]))); break;
        case 33: _t->slotParserLineSent((*reinterpret_cast< Imap::Parser*(*)>(_a[1])),(*reinterpret_cast< const QByteArray(*)>(_a[2]))); break;
        case 34: _t->slotTasksChanged(); break;
        case 35: _t->slotTaskDying((*reinterpret_cast< QObject*(*)>(_a[1]))); break;
        case 36: _t->slotNetworkConnectivityStatusChanged((*reinterpret_cast< const bool(*)>(_a[1]))); break;
        case 37: _t->responseReceived(); break;
        case 38: _t->responseReceived((*reinterpret_cast< Imap::Parser*(*)>(_a[1]))); break;
        case 39: _t->runReadyTasks(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 19:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 3:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QVector<Imap::Responses::ThreadingNode> >(); break;
            }
            break;
        case 31:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Imap::Parser* >(); break;
            }
            break;
        case 32:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Imap::Parser* >(); break;
            }
            break;
        case 33:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Imap::Parser* >(); break;
            }
            break;
        case 38:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 0:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< Imap::Parser* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (Model::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::alertReceived)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::networkPolicyOffline)) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::networkPolicyExpensive)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::networkPolicyOnline)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::networkPolicyChanged)) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::connectionError)) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::authRequested)) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::authAttemptFailed)) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QList<QSslCertificate> & , const QList<QSslError> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::needsSslDecision)) {
                *result = 8;
                return;
            }
        }
        {
            using _t = void (Model::*)();
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::requireStartTlsInFuture)) {
                *result = 9;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QModelIndex & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::messageCountPossiblyChanged)) {
                *result = 10;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxCreationSucceded)) {
                *result = 11;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxCreationFailed)) {
                *result = 12;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxDeletionSucceded)) {
                *result = 13;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QString & , const QString & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxDeletionFailed)) {
                *result = 14;
                return;
            }
        }
        {
            using _t = void (Model::*)(QObject * , Imap::ConnectionState );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::connectionStateChanged)) {
                *result = 15;
                return;
            }
        }
        {
            using _t = void (Model::*)(uint , const QString & , const QString & , const QByteArray & , int );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::logParserFatalError)) {
                *result = 16;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QModelIndex & , Imap::Mailbox::MailboxSyncingProgress );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxSyncingProgress)) {
                *result = 17;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QModelIndex & , const QModelIndex & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::mailboxFirstUnseenMessage)) {
                *result = 18;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QModelIndex & , const QByteArray & , const QStringList & , const QVector<Imap::Responses::ThreadingNode> & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::threadingAvailable)) {
                *result = 19;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QModelIndex & , const QByteArray & , const QStringList & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::threadingFailed)) {
                *result = 20;
                return;
            }
        }
        {
            using _t = void (Model::*)(const QStringList & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::capabilitiesUpdated)) {
                *result = 21;
                return;
            }
        }
        {
            using _t = void (Model::*)(uint , const Common::LogMessage & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&Model::logged)) {
                *result = 22;
                return;
            }
        }
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty) {
        auto *_t = static_cast<Model *>(_o);
        (void)_t;
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast< QString*>(_v) = _t->imapUser(); break;
        case 1: *reinterpret_cast< QString*>(_v) = _t->imapPassword(); break;
        case 2: *reinterpret_cast< bool*>(_v) = _t->isNetworkAvailable(); break;
        case 3: *reinterpret_cast< bool*>(_v) = _t->isNetworkOnline(); break;
        default: break;
        }
    } else if (_c == QMetaObject::WriteProperty) {
        auto *_t = static_cast<Model *>(_o);
        (void)_t;
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setImapUser(*reinterpret_cast< QString*>(_v)); break;
        case 1: _t->setImapPassword(*reinterpret_cast< QString*>(_v)); break;
        default: break;
        }
    } else if (_c == QMetaObject::ResetProperty) {
        Model *_t = static_cast<Model *>(_o);
        (void)_t;
        switch (_id) {
        case 1: _t->unsetImapPassword(); break;
        default: break;
        }
    }
#endif // QT_NO_PROPERTIES
}

QT_INIT_METAOBJECT const QMetaObject Imap::Mailbox::Model::staticMetaObject = { {
    QMetaObject::SuperData::link<QAbstractItemModel::staticMetaObject>(),
    qt_meta_stringdata_Imap__Mailbox__Model.data,
    qt_meta_data_Imap__Mailbox__Model,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *Imap::Mailbox::Model::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *Imap::Mailbox::Model::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_Imap__Mailbox__Model.stringdata0))
        return static_cast<void*>(this);
    return QAbstractItemModel::qt_metacast(_clname);
}

int Imap::Mailbox::Model::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QAbstractItemModel::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 40)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 40;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 40)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 40;
    }
#ifndef QT_NO_PROPERTIES
    else if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyDesignable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyScriptable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyStored) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyEditable) {
        _id -= 4;
    } else if (_c == QMetaObject::QueryPropertyUser) {
        _id -= 4;
    }
#endif // QT_NO_PROPERTIES
    return _id;
}

// SIGNAL 0
void Imap::Mailbox::Model::alertReceived(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void Imap::Mailbox::Model::networkPolicyOffline()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void Imap::Mailbox::Model::networkPolicyExpensive()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void Imap::Mailbox::Model::networkPolicyOnline()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void Imap::Mailbox::Model::networkPolicyChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void Imap::Mailbox::Model::connectionError(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void Imap::Mailbox::Model::authRequested()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void Imap::Mailbox::Model::authAttemptFailed(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void Imap::Mailbox::Model::needsSslDecision(const QList<QSslCertificate> & _t1, const QList<QSslError> & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}

// SIGNAL 9
void Imap::Mailbox::Model::requireStartTlsInFuture()
{
    QMetaObject::activate(this, &staticMetaObject, 9, nullptr);
}

// SIGNAL 10
void Imap::Mailbox::Model::messageCountPossiblyChanged(const QModelIndex & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 10, _a);
}

// SIGNAL 11
void Imap::Mailbox::Model::mailboxCreationSucceded(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 11, _a);
}

// SIGNAL 12
void Imap::Mailbox::Model::mailboxCreationFailed(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 12, _a);
}

// SIGNAL 13
void Imap::Mailbox::Model::mailboxDeletionSucceded(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 13, _a);
}

// SIGNAL 14
void Imap::Mailbox::Model::mailboxDeletionFailed(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 14, _a);
}

// SIGNAL 15
void Imap::Mailbox::Model::connectionStateChanged(QObject * _t1, Imap::ConnectionState _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 15, _a);
}

// SIGNAL 16
void Imap::Mailbox::Model::logParserFatalError(uint _t1, const QString & _t2, const QString & _t3, const QByteArray & _t4, int _t5)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t5))) };
    QMetaObject::activate(this, &staticMetaObject, 16, _a);
}

// SIGNAL 17
void Imap::Mailbox::Model::mailboxSyncingProgress(const QModelIndex & _t1, Imap::Mailbox::MailboxSyncingProgress _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 17, _a);
}

// SIGNAL 18
void Imap::Mailbox::Model::mailboxFirstUnseenMessage(const QModelIndex & _t1, const QModelIndex & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 18, _a);
}

// SIGNAL 19
void Imap::Mailbox::Model::threadingAvailable(const QModelIndex & _t1, const QByteArray & _t2, const QStringList & _t3, const QVector<Imap::Responses::ThreadingNode> & _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 19, _a);
}

// SIGNAL 20
void Imap::Mailbox::Model::threadingFailed(const QModelIndex & _t1, const QByteArray & _t2, const QStringList & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 20, _a);
}

// SIGNAL 21
void Imap::Mailbox::Model::capabilitiesUpdated(const QStringList & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 21, _a);
}

// SIGNAL 22
void Imap::Mailbox::Model::logged(uint _t1, const Common::LogMessage & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 22, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
