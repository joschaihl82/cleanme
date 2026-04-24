/****************************************************************************
** Meta object code from reading C++ file 'MainWindow.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.15.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "MainWindow.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'MainWindow.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.15.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_MainWindow_t {
    QByteArrayData data[160];
    char stringdata0[3676];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_MainWindow_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_MainWindow_t qt_meta_stringdata_MainWindow = {
    {
QT_MOC_LITERAL(0, 0, 10), // "MainWindow"
QT_MOC_LITERAL(1, 11, 19), // "detectedThreatFound"
QT_MOC_LITERAL(2, 31, 0), // ""
QT_MOC_LITERAL(3, 32, 3), // "msg"
QT_MOC_LITERAL(4, 36, 8), // "filename"
QT_MOC_LITERAL(5, 45, 19), // "sigProcessReadyRead"
QT_MOC_LITERAL(6, 65, 6), // "buffer"
QT_MOC_LITERAL(7, 72, 23), // "initializeFreelanceScan"
QT_MOC_LITERAL(8, 96, 6), // "active"
QT_MOC_LITERAL(9, 103, 10), // "stringlist"
QT_MOC_LITERAL(10, 114, 21), // "addExclusionClamdconf"
QT_MOC_LITERAL(11, 136, 16), // "exclude_filename"
QT_MOC_LITERAL(12, 153, 13), // "iconActivated"
QT_MOC_LITERAL(13, 167, 33), // "QSystemTrayIcon::ActivationRe..."
QT_MOC_LITERAL(14, 201, 6), // "reason"
QT_MOC_LITERAL(15, 208, 7), // "allHide"
QT_MOC_LITERAL(16, 216, 7), // "allShow"
QT_MOC_LITERAL(17, 224, 10), // "statusShow"
QT_MOC_LITERAL(18, 235, 8), // "scanShow"
QT_MOC_LITERAL(19, 244, 10), // "updateShow"
QT_MOC_LITERAL(20, 255, 11), // "historyShow"
QT_MOC_LITERAL(21, 267, 11), // "aboutLaunch"
QT_MOC_LITERAL(22, 279, 12), // "configLaunch"
QT_MOC_LITERAL(23, 292, 9), // "find_file"
QT_MOC_LITERAL(24, 302, 11), // "QByteArray*"
QT_MOC_LITERAL(25, 314, 8), // "filepath"
QT_MOC_LITERAL(26, 323, 4), // "name"
QT_MOC_LITERAL(27, 328, 34), // "checkCurrentClamavVersionInst..."
QT_MOC_LITERAL(28, 363, 7), // "setupDb"
QT_MOC_LITERAL(29, 371, 18), // "markClamOneStarted"
QT_MOC_LITERAL(30, 390, 18), // "markClamOneStopped"
QT_MOC_LITERAL(31, 409, 18), // "loadScheduleFromDb"
QT_MOC_LITERAL(32, 428, 21), // "markQuarantineNewFile"
QT_MOC_LITERAL(33, 450, 21), // "markQuarantineDeleteQ"
QT_MOC_LITERAL(34, 472, 17), // "markQuarantineUnQ"
QT_MOC_LITERAL(35, 490, 20), // "stackedWidgetChanged"
QT_MOC_LITERAL(36, 511, 5), // "index"
QT_MOC_LITERAL(37, 517, 17), // "addExistingEvents"
QT_MOC_LITERAL(38, 535, 29), // "addExistingEventsParseClamlog"
QT_MOC_LITERAL(39, 565, 6), // "verify"
QT_MOC_LITERAL(40, 572, 31), // "addExistingEventsParseFreshclam"
QT_MOC_LITERAL(41, 604, 18), // "parseClamavLogLine"
QT_MOC_LITERAL(42, 623, 4), // "line"
QT_MOC_LITERAL(43, 628, 7), // "qint64*"
QT_MOC_LITERAL(44, 636, 2), // "ts"
QT_MOC_LITERAL(45, 639, 8), // "QString*"
QT_MOC_LITERAL(46, 648, 5), // "bool*"
QT_MOC_LITERAL(47, 654, 5), // "found"
QT_MOC_LITERAL(48, 660, 18), // "parseClamdscanLine"
QT_MOC_LITERAL(49, 679, 24), // "insertIntoFoundOrGeneral"
QT_MOC_LITERAL(50, 704, 9), // "timestamp"
QT_MOC_LITERAL(51, 714, 7), // "message"
QT_MOC_LITERAL(52, 722, 21), // "parseFreshclamLogLine"
QT_MOC_LITERAL(53, 744, 8), // "QBuffer*"
QT_MOC_LITERAL(54, 753, 7), // "matched"
QT_MOC_LITERAL(55, 761, 34), // "initializeEventsGeneralTableW..."
QT_MOC_LITERAL(56, 796, 4), // "page"
QT_MOC_LITERAL(57, 801, 32), // "initializeEventsFoundTableWidget"
QT_MOC_LITERAL(58, 834, 14), // "reset_position"
QT_MOC_LITERAL(59, 849, 38), // "initializeEventsQuarantinedTa..."
QT_MOC_LITERAL(60, 888, 29), // "initializeMessagesTableWidget"
QT_MOC_LITERAL(61, 918, 33), // "initializeDateTimeLineGraphWi..."
QT_MOC_LITERAL(62, 952, 5), // "state"
QT_MOC_LITERAL(63, 958, 26), // "refreshQuarantineDirectory"
QT_MOC_LITERAL(64, 985, 27), // "updateQuarantineDirectoryUi"
QT_MOC_LITERAL(65, 1013, 4), // "path"
QT_MOC_LITERAL(66, 1018, 18), // "updateDbQuarantine"
QT_MOC_LITERAL(67, 1037, 15), // "quarantine_name"
QT_MOC_LITERAL(68, 1053, 9), // "file_size"
QT_MOC_LITERAL(69, 1063, 9), // "file_name"
QT_MOC_LITERAL(70, 1073, 8), // "verified"
QT_MOC_LITERAL(71, 1082, 21), // "updateQuaramtineCount"
QT_MOC_LITERAL(72, 1104, 22), // "detectedThreatListener"
QT_MOC_LITERAL(73, 1127, 20), // "setEnabledQuarantine"
QT_MOC_LITERAL(74, 1148, 15), // "setEnabledSnort"
QT_MOC_LITERAL(75, 1164, 20), // "updateGraphsComboBox"
QT_MOC_LITERAL(76, 1185, 18), // "setEnabledOnAccess"
QT_MOC_LITERAL(77, 1204, 15), // "refreshOinkcode"
QT_MOC_LITERAL(78, 1220, 17), // "getEntriesPerPage"
QT_MOC_LITERAL(79, 1238, 13), // "setScanActive"
QT_MOC_LITERAL(80, 1252, 15), // "initScanProcess"
QT_MOC_LITERAL(81, 1268, 22), // "listWidgetToStringList"
QT_MOC_LITERAL(82, 1291, 16), // "processReadyRead"
QT_MOC_LITERAL(83, 1308, 8), // "queue_up"
QT_MOC_LITERAL(84, 1317, 20), // "removeScheduleItemAt"
QT_MOC_LITERAL(85, 1338, 4), // "link"
QT_MOC_LITERAL(86, 1343, 26), // "ListerQuarantineYesClicked"
QT_MOC_LITERAL(87, 1370, 25), // "ListerQuarantineNoClicked"
QT_MOC_LITERAL(88, 1396, 35), // "on_labelScanQuickScan_linkAct..."
QT_MOC_LITERAL(89, 1432, 34), // "on_labelScanDeepScan_linkActi..."
QT_MOC_LITERAL(90, 1467, 43), // "on_labelUpdateClickUpdateDefs..."
QT_MOC_LITERAL(91, 1511, 38), // "on_labelSetupAccessPrefs_link..."
QT_MOC_LITERAL(92, 1550, 42), // "on_labelNumBlockedAttacksVal_..."
QT_MOC_LITERAL(93, 1593, 39), // "on_labelHelpTitleSubtitle_lin..."
QT_MOC_LITERAL(94, 1633, 41), // "on_pushButtonEventGeneralPage..."
QT_MOC_LITERAL(95, 1675, 44), // "on_pushButtonEventGeneralPage..."
QT_MOC_LITERAL(96, 1720, 45), // "on_pushButtonEventGeneralPage..."
QT_MOC_LITERAL(97, 1766, 40), // "on_pushButtonEventGeneralPage..."
QT_MOC_LITERAL(98, 1807, 39), // "on_pushButtonEventFoundPageBa..."
QT_MOC_LITERAL(99, 1847, 42), // "on_pushButtonEventFoundPageFo..."
QT_MOC_LITERAL(100, 1890, 43), // "on_pushButtonEventFoundPageBe..."
QT_MOC_LITERAL(101, 1934, 38), // "on_pushButtonEventFoundPageEn..."
QT_MOC_LITERAL(102, 1973, 45), // "on_pushButtonEventQuarantined..."
QT_MOC_LITERAL(103, 2019, 48), // "on_pushButtonEventQuarantined..."
QT_MOC_LITERAL(104, 2068, 49), // "on_pushButtonEventQuarantined..."
QT_MOC_LITERAL(105, 2118, 44), // "on_pushButtonEventQuarantined..."
QT_MOC_LITERAL(106, 2163, 37), // "on_pushButtonMessagesPageBack..."
QT_MOC_LITERAL(107, 2201, 40), // "on_pushButtonMessagesPageForw..."
QT_MOC_LITERAL(108, 2242, 41), // "on_pushButtonMessagesPageBegi..."
QT_MOC_LITERAL(109, 2284, 36), // "on_pushButtonMessagesPageEnd_..."
QT_MOC_LITERAL(110, 2321, 37), // "on_pushButtonQuarantineDelete..."
QT_MOC_LITERAL(111, 2359, 43), // "on_pushButtonQuarantineUnQuar..."
QT_MOC_LITERAL(112, 2403, 29), // "on_pushButtonSchedule_clicked"
QT_MOC_LITERAL(113, 2433, 44), // "on_pushButtonGraphsFileScansX..."
QT_MOC_LITERAL(114, 2478, 46), // "on_pushButtonGraphsFileScansX..."
QT_MOC_LITERAL(115, 2525, 44), // "on_pushButtonGraphsFileScansX..."
QT_MOC_LITERAL(116, 2570, 46), // "on_pushButtonGraphsFileScansX..."
QT_MOC_LITERAL(117, 2617, 46), // "on_pushButtonGraphsFileScansR..."
QT_MOC_LITERAL(118, 2664, 44), // "on_pushButtonGraphsFileFoundX..."
QT_MOC_LITERAL(119, 2709, 46), // "on_pushButtonGraphsFileFoundX..."
QT_MOC_LITERAL(120, 2756, 44), // "on_pushButtonGraphsFileFoundX..."
QT_MOC_LITERAL(121, 2801, 46), // "on_pushButtonGraphsFileFoundX..."
QT_MOC_LITERAL(122, 2848, 46), // "on_pushButtonGraphsFileFoundR..."
QT_MOC_LITERAL(123, 2895, 49), // "on_pushButtonGraphsFileQuaran..."
QT_MOC_LITERAL(124, 2945, 51), // "on_pushButtonGraphsFileQuaran..."
QT_MOC_LITERAL(125, 2997, 49), // "on_pushButtonGraphsFileQuaran..."
QT_MOC_LITERAL(126, 3047, 51), // "on_pushButtonGraphsFileQuaran..."
QT_MOC_LITERAL(127, 3099, 51), // "on_pushButtonGraphsFileQuaran..."
QT_MOC_LITERAL(128, 3151, 46), // "on_pushButtonGraphsSnortEvent..."
QT_MOC_LITERAL(129, 3198, 48), // "on_pushButtonGraphsSnortEvent..."
QT_MOC_LITERAL(130, 3247, 46), // "on_pushButtonGraphsSnortEvent..."
QT_MOC_LITERAL(131, 3294, 48), // "on_pushButtonGraphsSnortEvent..."
QT_MOC_LITERAL(132, 3343, 48), // "on_pushButtonGraphsSnortEvent..."
QT_MOC_LITERAL(133, 3392, 9), // "timerSlot"
QT_MOC_LITERAL(134, 3402, 12), // "timerSlotTmp"
QT_MOC_LITERAL(135, 3415, 16), // "ckScheduledScans"
QT_MOC_LITERAL(136, 3432, 20), // "ckScheduledScanMatch"
QT_MOC_LITERAL(137, 3453, 8), // "time_val"
QT_MOC_LITERAL(138, 3462, 3), // "ok1"
QT_MOC_LITERAL(139, 3466, 4), // "num1"
QT_MOC_LITERAL(140, 3471, 3), // "ok2"
QT_MOC_LITERAL(141, 3475, 4), // "num2"
QT_MOC_LITERAL(142, 3480, 3), // "ok3"
QT_MOC_LITERAL(143, 3484, 4), // "num3"
QT_MOC_LITERAL(144, 3489, 10), // "actionExit"
QT_MOC_LITERAL(145, 3500, 14), // "statusSetError"
QT_MOC_LITERAL(146, 3515, 13), // "statusSetWarn"
QT_MOC_LITERAL(147, 3529, 16), // "statusSetCaution"
QT_MOC_LITERAL(148, 3546, 11), // "statusSetOk"
QT_MOC_LITERAL(149, 3558, 13), // "statusSetGrey"
QT_MOC_LITERAL(150, 3572, 14), // "updateSetError"
QT_MOC_LITERAL(151, 3587, 13), // "updateSetWarn"
QT_MOC_LITERAL(152, 3601, 11), // "updateSetOk"
QT_MOC_LITERAL(153, 3613, 13), // "updateSetGrey"
QT_MOC_LITERAL(154, 3627, 8), // "setValDB"
QT_MOC_LITERAL(155, 3636, 3), // "key"
QT_MOC_LITERAL(156, 3640, 3), // "val"
QT_MOC_LITERAL(157, 3644, 11), // "aboutToQuit"
QT_MOC_LITERAL(158, 3656, 8), // "procKill"
QT_MOC_LITERAL(159, 3665, 10) // "threadKill"

    },
    "MainWindow\0detectedThreatFound\0\0msg\0"
    "filename\0sigProcessReadyRead\0buffer\0"
    "initializeFreelanceScan\0active\0"
    "stringlist\0addExclusionClamdconf\0"
    "exclude_filename\0iconActivated\0"
    "QSystemTrayIcon::ActivationReason\0"
    "reason\0allHide\0allShow\0statusShow\0"
    "scanShow\0updateShow\0historyShow\0"
    "aboutLaunch\0configLaunch\0find_file\0"
    "QByteArray*\0filepath\0name\0"
    "checkCurrentClamavVersionInstalled\0"
    "setupDb\0markClamOneStarted\0"
    "markClamOneStopped\0loadScheduleFromDb\0"
    "markQuarantineNewFile\0markQuarantineDeleteQ\0"
    "markQuarantineUnQ\0stackedWidgetChanged\0"
    "index\0addExistingEvents\0"
    "addExistingEventsParseClamlog\0verify\0"
    "addExistingEventsParseFreshclam\0"
    "parseClamavLogLine\0line\0qint64*\0ts\0"
    "QString*\0bool*\0found\0parseClamdscanLine\0"
    "insertIntoFoundOrGeneral\0timestamp\0"
    "message\0parseFreshclamLogLine\0QBuffer*\0"
    "matched\0initializeEventsGeneralTableWidget\0"
    "page\0initializeEventsFoundTableWidget\0"
    "reset_position\0initializeEventsQuarantinedTableWidget\0"
    "initializeMessagesTableWidget\0"
    "initializeDateTimeLineGraphWidget\0"
    "state\0refreshQuarantineDirectory\0"
    "updateQuarantineDirectoryUi\0path\0"
    "updateDbQuarantine\0quarantine_name\0"
    "file_size\0file_name\0verified\0"
    "updateQuaramtineCount\0detectedThreatListener\0"
    "setEnabledQuarantine\0setEnabledSnort\0"
    "updateGraphsComboBox\0setEnabledOnAccess\0"
    "refreshOinkcode\0getEntriesPerPage\0"
    "setScanActive\0initScanProcess\0"
    "listWidgetToStringList\0processReadyRead\0"
    "queue_up\0removeScheduleItemAt\0link\0"
    "ListerQuarantineYesClicked\0"
    "ListerQuarantineNoClicked\0"
    "on_labelScanQuickScan_linkActivated\0"
    "on_labelScanDeepScan_linkActivated\0"
    "on_labelUpdateClickUpdateDefs_linkActivated\0"
    "on_labelSetupAccessPrefs_linkActivated\0"
    "on_labelNumBlockedAttacksVal_linkActivated\0"
    "on_labelHelpTitleSubtitle_linkActivated\0"
    "on_pushButtonEventGeneralPageBack_clicked\0"
    "on_pushButtonEventGeneralPageForward_clicked\0"
    "on_pushButtonEventGeneralPageBegining_clicked\0"
    "on_pushButtonEventGeneralPageEnd_clicked\0"
    "on_pushButtonEventFoundPageBack_clicked\0"
    "on_pushButtonEventFoundPageForward_clicked\0"
    "on_pushButtonEventFoundPageBegining_clicked\0"
    "on_pushButtonEventFoundPageEnd_clicked\0"
    "on_pushButtonEventQuarantinedPageBack_clicked\0"
    "on_pushButtonEventQuarantinedPageForward_clicked\0"
    "on_pushButtonEventQuarantinedPageBegining_clicked\0"
    "on_pushButtonEventQuarantinedPageEnd_clicked\0"
    "on_pushButtonMessagesPageBack_clicked\0"
    "on_pushButtonMessagesPageForward_clicked\0"
    "on_pushButtonMessagesPageBegining_clicked\0"
    "on_pushButtonMessagesPageEnd_clicked\0"
    "on_pushButtonQuarantineDelete_clicked\0"
    "on_pushButtonQuarantineUnQuarantine_clicked\0"
    "on_pushButtonSchedule_clicked\0"
    "on_pushButtonGraphsFileScansXscaleup_clicked\0"
    "on_pushButtonGraphsFileScansXscaledown_clicked\0"
    "on_pushButtonGraphsFileScansXshiftup_clicked\0"
    "on_pushButtonGraphsFileScansXshiftdown_clicked\0"
    "on_pushButtonGraphsFileScansResetGraph_clicked\0"
    "on_pushButtonGraphsFileFoundXscaleup_clicked\0"
    "on_pushButtonGraphsFileFoundXscaledown_clicked\0"
    "on_pushButtonGraphsFileFoundXshiftup_clicked\0"
    "on_pushButtonGraphsFileFoundXshiftdown_clicked\0"
    "on_pushButtonGraphsFileFoundResetGraph_clicked\0"
    "on_pushButtonGraphsFileQuarantineXscaleup_clicked\0"
    "on_pushButtonGraphsFileQuarantineXscaledown_clicked\0"
    "on_pushButtonGraphsFileQuarantineXshiftup_clicked\0"
    "on_pushButtonGraphsFileQuarantineXshiftdown_clicked\0"
    "on_pushButtonGraphsFileQuarantineResetGraph_clicked\0"
    "on_pushButtonGraphsSnortEventsXscaleup_clicked\0"
    "on_pushButtonGraphsSnortEventsXscaledown_clicked\0"
    "on_pushButtonGraphsSnortEventsXshiftup_clicked\0"
    "on_pushButtonGraphsSnortEventsXshiftdown_clicked\0"
    "on_pushButtonGraphsSnortEventsResetGraph_clicked\0"
    "timerSlot\0timerSlotTmp\0ckScheduledScans\0"
    "ckScheduledScanMatch\0time_val\0ok1\0"
    "num1\0ok2\0num2\0ok3\0num3\0actionExit\0"
    "statusSetError\0statusSetWarn\0"
    "statusSetCaution\0statusSetOk\0statusSetGrey\0"
    "updateSetError\0updateSetWarn\0updateSetOk\0"
    "updateSetGrey\0setValDB\0key\0val\0"
    "aboutToQuit\0procKill\0threadKill"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_MainWindow[] = {

 // content:
       8,       // revision
       0,       // classname
       0,    0, // classinfo
     118,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       5,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    2,  604,    2, 0x06 /* Public */,
       1,    1,  609,    2, 0x26 /* Public | MethodCloned */,
       5,    1,  612,    2, 0x06 /* Public */,
       7,    2,  615,    2, 0x06 /* Public */,
      10,    1,  620,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
      12,    1,  623,    2, 0x08 /* Private */,
      15,    0,  626,    2, 0x08 /* Private */,
      16,    0,  627,    2, 0x08 /* Private */,
      17,    0,  628,    2, 0x08 /* Private */,
      18,    0,  629,    2, 0x08 /* Private */,
      19,    0,  630,    2, 0x08 /* Private */,
      20,    0,  631,    2, 0x08 /* Private */,
      21,    0,  632,    2, 0x08 /* Private */,
      22,    0,  633,    2, 0x08 /* Private */,
      23,    2,  634,    2, 0x08 /* Private */,
      27,    0,  639,    2, 0x08 /* Private */,
      28,    0,  640,    2, 0x08 /* Private */,
      29,    0,  641,    2, 0x08 /* Private */,
      30,    0,  642,    2, 0x08 /* Private */,
      31,    0,  643,    2, 0x08 /* Private */,
      32,    1,  644,    2, 0x08 /* Private */,
      33,    1,  647,    2, 0x08 /* Private */,
      34,    1,  650,    2, 0x08 /* Private */,
      35,    1,  653,    2, 0x08 /* Private */,
      37,    0,  656,    2, 0x08 /* Private */,
      38,    3,  657,    2, 0x08 /* Private */,
      40,    2,  664,    2, 0x08 /* Private */,
      41,    4,  669,    2, 0x08 /* Private */,
      48,    1,  678,    2, 0x08 /* Private */,
      49,    4,  681,    2, 0x08 /* Private */,
      52,    5,  690,    2, 0x08 /* Private */,
      55,    1,  701,    2, 0x08 /* Private */,
      57,    2,  704,    2, 0x08 /* Private */,
      57,    1,  709,    2, 0x28 /* Private | MethodCloned */,
      59,    1,  712,    2, 0x08 /* Private */,
      60,    1,  715,    2, 0x08 /* Private */,
      61,    1,  718,    2, 0x08 /* Private */,
      63,    0,  721,    2, 0x08 /* Private */,
      64,    1,  722,    2, 0x08 /* Private */,
      66,    5,  725,    2, 0x08 /* Private */,
      71,    1,  736,    2, 0x08 /* Private */,
      72,    2,  739,    2, 0x08 /* Private */,
      73,    1,  744,    2, 0x08 /* Private */,
      74,    1,  747,    2, 0x08 /* Private */,
      75,    0,  750,    2, 0x08 /* Private */,
      76,    1,  751,    2, 0x08 /* Private */,
      77,    0,  754,    2, 0x08 /* Private */,
      78,    0,  755,    2, 0x08 /* Private */,
      79,    1,  756,    2, 0x08 /* Private */,
      80,    1,  759,    2, 0x08 /* Private */,
      82,    0,  762,    2, 0x08 /* Private */,
      83,    0,  763,    2, 0x08 /* Private */,
      84,    1,  764,    2, 0x08 /* Private */,
      86,    0,  767,    2, 0x08 /* Private */,
      87,    0,  768,    2, 0x08 /* Private */,
      88,    1,  769,    2, 0x08 /* Private */,
      89,    1,  772,    2, 0x08 /* Private */,
      90,    1,  775,    2, 0x08 /* Private */,
      91,    1,  778,    2, 0x08 /* Private */,
      92,    1,  781,    2, 0x08 /* Private */,
      93,    1,  784,    2, 0x08 /* Private */,
      94,    0,  787,    2, 0x08 /* Private */,
      95,    0,  788,    2, 0x08 /* Private */,
      96,    0,  789,    2, 0x08 /* Private */,
      97,    0,  790,    2, 0x08 /* Private */,
      98,    0,  791,    2, 0x08 /* Private */,
      99,    0,  792,    2, 0x08 /* Private */,
     100,    0,  793,    2, 0x08 /* Private */,
     101,    0,  794,    2, 0x08 /* Private */,
     102,    0,  795,    2, 0x08 /* Private */,
     103,    0,  796,    2, 0x08 /* Private */,
     104,    0,  797,    2, 0x08 /* Private */,
     105,    0,  798,    2, 0x08 /* Private */,
     106,    0,  799,    2, 0x08 /* Private */,
     107,    0,  800,    2, 0x08 /* Private */,
     108,    0,  801,    2, 0x08 /* Private */,
     109,    0,  802,    2, 0x08 /* Private */,
     110,    0,  803,    2, 0x08 /* Private */,
     111,    0,  804,    2, 0x08 /* Private */,
     112,    0,  805,    2, 0x08 /* Private */,
     113,    0,  806,    2, 0x08 /* Private */,
     114,    0,  807,    2, 0x08 /* Private */,
     115,    0,  808,    2, 0x08 /* Private */,
     116,    0,  809,    2, 0x08 /* Private */,
     117,    0,  810,    2, 0x08 /* Private */,
     118,    0,  811,    2, 0x08 /* Private */,
     119,    0,  812,    2, 0x08 /* Private */,
     120,    0,  813,    2, 0x08 /* Private */,
     121,    0,  814,    2, 0x08 /* Private */,
     122,    0,  815,    2, 0x08 /* Private */,
     123,    0,  816,    2, 0x08 /* Private */,
     124,    0,  817,    2, 0x08 /* Private */,
     125,    0,  818,    2, 0x08 /* Private */,
     126,    0,  819,    2, 0x08 /* Private */,
     127,    0,  820,    2, 0x08 /* Private */,
     128,    0,  821,    2, 0x08 /* Private */,
     129,    0,  822,    2, 0x08 /* Private */,
     130,    0,  823,    2, 0x08 /* Private */,
     131,    0,  824,    2, 0x08 /* Private */,
     132,    0,  825,    2, 0x08 /* Private */,
     133,    0,  826,    2, 0x08 /* Private */,
     134,    0,  827,    2, 0x08 /* Private */,
     135,    0,  828,    2, 0x08 /* Private */,
     136,    7,  829,    2, 0x08 /* Private */,
     144,    0,  844,    2, 0x08 /* Private */,
     145,    0,  845,    2, 0x08 /* Private */,
     146,    0,  846,    2, 0x08 /* Private */,
     147,    0,  847,    2, 0x08 /* Private */,
     148,    0,  848,    2, 0x08 /* Private */,
     149,    0,  849,    2, 0x08 /* Private */,
     150,    0,  850,    2, 0x08 /* Private */,
     151,    0,  851,    2, 0x08 /* Private */,
     152,    0,  852,    2, 0x08 /* Private */,
     153,    0,  853,    2, 0x08 /* Private */,
     154,    2,  854,    2, 0x0a /* Public */,
     157,    0,  859,    2, 0x0a /* Public */,
     158,    0,  860,    2, 0x0a /* Public */,
     159,    0,  861,    2, 0x0a /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::QString,    3,
    QMetaType::Void, QMetaType::QByteArray,    6,
    QMetaType::Void, QMetaType::Bool, QMetaType::QStringList,    8,    9,
    QMetaType::Void, QMetaType::QByteArray,   11,

 // slots: parameters
    QMetaType::Void, 0x80000000 | 13,   14,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Bool, 0x80000000 | 24, QMetaType::QString,   25,   26,
    QMetaType::UInt,
    QMetaType::Bool,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QByteArray,    4,
    QMetaType::Void, QMetaType::QByteArray,    4,
    QMetaType::Void, QMetaType::QByteArray,    4,
    QMetaType::Void, QMetaType::Int,   36,
    QMetaType::Bool,
    QMetaType::Bool, QMetaType::QString, QMetaType::Bool, QMetaType::Bool,    4,   39,    8,
    QMetaType::Bool, QMetaType::QString, QMetaType::Bool,    4,   39,
    QMetaType::Bool, QMetaType::QByteArray, 0x80000000 | 43, 0x80000000 | 45, 0x80000000 | 46,   42,   44,    3,   47,
    QMetaType::Void, QMetaType::QByteArray,   42,
    QMetaType::Void, QMetaType::LongLong, QMetaType::QString, QMetaType::Bool, QMetaType::Bool,   50,   51,   47,    8,
    QMetaType::Bool, QMetaType::QByteArray, 0x80000000 | 53, 0x80000000 | 43, 0x80000000 | 45, 0x80000000 | 46,   42,    6,   44,    3,   54,
    QMetaType::LongLong, QMetaType::LongLong,   56,
    QMetaType::LongLong, QMetaType::LongLong, QMetaType::Bool,   56,   58,
    QMetaType::LongLong, QMetaType::LongLong,   56,
    QMetaType::LongLong, QMetaType::LongLong,   56,
    QMetaType::LongLong, QMetaType::LongLong,   56,
    QMetaType::Void, QMetaType::Int,   62,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   65,
    QMetaType::Void, QMetaType::QByteArray, QMetaType::UInt, QMetaType::ULongLong, QMetaType::QByteArray, QMetaType::UChar,   67,   50,   68,   69,   70,
    QMetaType::Void, QMetaType::UInt,   50,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,    3,    4,
    QMetaType::Void, QMetaType::Bool,   62,
    QMetaType::Void, QMetaType::Bool,   62,
    QMetaType::Void,
    QMetaType::Void, QMetaType::Bool,   62,
    QMetaType::Void,
    QMetaType::ULongLong,
    QMetaType::Void, QMetaType::Bool,   62,
    QMetaType::Void, QMetaType::QStringList,   81,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void, QMetaType::QString,   85,
    QMetaType::Void, QMetaType::QString,   85,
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
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Bool, QMetaType::Int, QMetaType::Bool, QMetaType::Int, QMetaType::Bool, QMetaType::Int, QMetaType::Bool, QMetaType::Int,  137,  138,  139,  140,  141,  142,  143,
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
    QMetaType::Void, QMetaType::QString, QMetaType::QString,  155,  156,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void MainWindow::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<MainWindow *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->detectedThreatFound((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 1: _t->detectedThreatFound((*reinterpret_cast< QString(*)>(_a[1]))); break;
        case 2: _t->sigProcessReadyRead((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 3: _t->initializeFreelanceScan((*reinterpret_cast< bool(*)>(_a[1])),(*reinterpret_cast< QStringList(*)>(_a[2]))); break;
        case 4: _t->addExclusionClamdconf((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 5: _t->iconActivated((*reinterpret_cast< QSystemTrayIcon::ActivationReason(*)>(_a[1]))); break;
        case 6: _t->allHide(); break;
        case 7: _t->allShow(); break;
        case 8: _t->statusShow(); break;
        case 9: _t->scanShow(); break;
        case 10: _t->updateShow(); break;
        case 11: _t->historyShow(); break;
        case 12: _t->aboutLaunch(); break;
        case 13: _t->configLaunch(); break;
        case 14: { bool _r = _t->find_file((*reinterpret_cast< QByteArray*(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 15: { quint32 _r = _t->checkCurrentClamavVersionInstalled();
            if (_a[0]) *reinterpret_cast< quint32*>(_a[0]) = std::move(_r); }  break;
        case 16: { bool _r = _t->setupDb();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 17: _t->markClamOneStarted(); break;
        case 18: _t->markClamOneStopped(); break;
        case 19: _t->loadScheduleFromDb(); break;
        case 20: _t->markQuarantineNewFile((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 21: _t->markQuarantineDeleteQ((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 22: _t->markQuarantineUnQ((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 23: _t->stackedWidgetChanged((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 24: { bool _r = _t->addExistingEvents();
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 25: { bool _r = _t->addExistingEventsParseClamlog((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 26: { bool _r = _t->addExistingEventsParseFreshclam((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 27: { bool _r = _t->parseClamavLogLine((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< qint64*(*)>(_a[2])),(*reinterpret_cast< QString*(*)>(_a[3])),(*reinterpret_cast< bool*(*)>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 28: _t->parseClamdscanLine((*reinterpret_cast< QByteArray(*)>(_a[1]))); break;
        case 29: _t->insertIntoFoundOrGeneral((*reinterpret_cast< qint64(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2])),(*reinterpret_cast< bool(*)>(_a[3])),(*reinterpret_cast< bool(*)>(_a[4]))); break;
        case 30: { bool _r = _t->parseFreshclamLogLine((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< QBuffer*(*)>(_a[2])),(*reinterpret_cast< qint64*(*)>(_a[3])),(*reinterpret_cast< QString*(*)>(_a[4])),(*reinterpret_cast< bool*(*)>(_a[5])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 31: { qint64 _r = _t->initializeEventsGeneralTableWidget((*reinterpret_cast< qint64(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< qint64*>(_a[0]) = std::move(_r); }  break;
        case 32: { qint64 _r = _t->initializeEventsFoundTableWidget((*reinterpret_cast< qint64(*)>(_a[1])),(*reinterpret_cast< bool(*)>(_a[2])));
            if (_a[0]) *reinterpret_cast< qint64*>(_a[0]) = std::move(_r); }  break;
        case 33: { qint64 _r = _t->initializeEventsFoundTableWidget((*reinterpret_cast< qint64(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< qint64*>(_a[0]) = std::move(_r); }  break;
        case 34: { qint64 _r = _t->initializeEventsQuarantinedTableWidget((*reinterpret_cast< qint64(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< qint64*>(_a[0]) = std::move(_r); }  break;
        case 35: { qint64 _r = _t->initializeMessagesTableWidget((*reinterpret_cast< qint64(*)>(_a[1])));
            if (_a[0]) *reinterpret_cast< qint64*>(_a[0]) = std::move(_r); }  break;
        case 36: _t->initializeDateTimeLineGraphWidget((*reinterpret_cast< int(*)>(_a[1]))); break;
        case 37: _t->refreshQuarantineDirectory(); break;
        case 38: _t->updateQuarantineDirectoryUi((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 39: _t->updateDbQuarantine((*reinterpret_cast< QByteArray(*)>(_a[1])),(*reinterpret_cast< quint32(*)>(_a[2])),(*reinterpret_cast< quint64(*)>(_a[3])),(*reinterpret_cast< QByteArray(*)>(_a[4])),(*reinterpret_cast< quint8(*)>(_a[5]))); break;
        case 40: _t->updateQuaramtineCount((*reinterpret_cast< quint32(*)>(_a[1]))); break;
        case 41: _t->detectedThreatListener((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 42: _t->setEnabledQuarantine((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 43: _t->setEnabledSnort((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 44: _t->updateGraphsComboBox(); break;
        case 45: _t->setEnabledOnAccess((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 46: _t->refreshOinkcode(); break;
        case 47: { quint64 _r = _t->getEntriesPerPage();
            if (_a[0]) *reinterpret_cast< quint64*>(_a[0]) = std::move(_r); }  break;
        case 48: _t->setScanActive((*reinterpret_cast< bool(*)>(_a[1]))); break;
        case 49: _t->initScanProcess((*reinterpret_cast< QStringList(*)>(_a[1]))); break;
        case 50: _t->processReadyRead(); break;
        case 51: _t->queue_up(); break;
        case 52: _t->removeScheduleItemAt((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 53: _t->ListerQuarantineYesClicked(); break;
        case 54: _t->ListerQuarantineNoClicked(); break;
        case 55: _t->on_labelScanQuickScan_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 56: _t->on_labelScanDeepScan_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 57: _t->on_labelUpdateClickUpdateDefs_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 58: _t->on_labelSetupAccessPrefs_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 59: _t->on_labelNumBlockedAttacksVal_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 60: _t->on_labelHelpTitleSubtitle_linkActivated((*reinterpret_cast< const QString(*)>(_a[1]))); break;
        case 61: _t->on_pushButtonEventGeneralPageBack_clicked(); break;
        case 62: _t->on_pushButtonEventGeneralPageForward_clicked(); break;
        case 63: _t->on_pushButtonEventGeneralPageBegining_clicked(); break;
        case 64: _t->on_pushButtonEventGeneralPageEnd_clicked(); break;
        case 65: _t->on_pushButtonEventFoundPageBack_clicked(); break;
        case 66: _t->on_pushButtonEventFoundPageForward_clicked(); break;
        case 67: _t->on_pushButtonEventFoundPageBegining_clicked(); break;
        case 68: _t->on_pushButtonEventFoundPageEnd_clicked(); break;
        case 69: _t->on_pushButtonEventQuarantinedPageBack_clicked(); break;
        case 70: _t->on_pushButtonEventQuarantinedPageForward_clicked(); break;
        case 71: _t->on_pushButtonEventQuarantinedPageBegining_clicked(); break;
        case 72: _t->on_pushButtonEventQuarantinedPageEnd_clicked(); break;
        case 73: _t->on_pushButtonMessagesPageBack_clicked(); break;
        case 74: _t->on_pushButtonMessagesPageForward_clicked(); break;
        case 75: _t->on_pushButtonMessagesPageBegining_clicked(); break;
        case 76: _t->on_pushButtonMessagesPageEnd_clicked(); break;
        case 77: _t->on_pushButtonQuarantineDelete_clicked(); break;
        case 78: _t->on_pushButtonQuarantineUnQuarantine_clicked(); break;
        case 79: _t->on_pushButtonSchedule_clicked(); break;
        case 80: _t->on_pushButtonGraphsFileScansXscaleup_clicked(); break;
        case 81: _t->on_pushButtonGraphsFileScansXscaledown_clicked(); break;
        case 82: _t->on_pushButtonGraphsFileScansXshiftup_clicked(); break;
        case 83: _t->on_pushButtonGraphsFileScansXshiftdown_clicked(); break;
        case 84: _t->on_pushButtonGraphsFileScansResetGraph_clicked(); break;
        case 85: _t->on_pushButtonGraphsFileFoundXscaleup_clicked(); break;
        case 86: _t->on_pushButtonGraphsFileFoundXscaledown_clicked(); break;
        case 87: _t->on_pushButtonGraphsFileFoundXshiftup_clicked(); break;
        case 88: _t->on_pushButtonGraphsFileFoundXshiftdown_clicked(); break;
        case 89: _t->on_pushButtonGraphsFileFoundResetGraph_clicked(); break;
        case 90: _t->on_pushButtonGraphsFileQuarantineXscaleup_clicked(); break;
        case 91: _t->on_pushButtonGraphsFileQuarantineXscaledown_clicked(); break;
        case 92: _t->on_pushButtonGraphsFileQuarantineXshiftup_clicked(); break;
        case 93: _t->on_pushButtonGraphsFileQuarantineXshiftdown_clicked(); break;
        case 94: _t->on_pushButtonGraphsFileQuarantineResetGraph_clicked(); break;
        case 95: _t->on_pushButtonGraphsSnortEventsXscaleup_clicked(); break;
        case 96: _t->on_pushButtonGraphsSnortEventsXscaledown_clicked(); break;
        case 97: _t->on_pushButtonGraphsSnortEventsXshiftup_clicked(); break;
        case 98: _t->on_pushButtonGraphsSnortEventsXshiftdown_clicked(); break;
        case 99: _t->on_pushButtonGraphsSnortEventsResetGraph_clicked(); break;
        case 100: _t->timerSlot(); break;
        case 101: _t->timerSlotTmp(); break;
        case 102: _t->ckScheduledScans(); break;
        case 103: { bool _r = _t->ckScheduledScanMatch((*reinterpret_cast< const int(*)>(_a[1])),(*reinterpret_cast< const bool(*)>(_a[2])),(*reinterpret_cast< const int(*)>(_a[3])),(*reinterpret_cast< const bool(*)>(_a[4])),(*reinterpret_cast< const int(*)>(_a[5])),(*reinterpret_cast< const bool(*)>(_a[6])),(*reinterpret_cast< const int(*)>(_a[7])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 104: _t->actionExit(); break;
        case 105: _t->statusSetError(); break;
        case 106: _t->statusSetWarn(); break;
        case 107: _t->statusSetCaution(); break;
        case 108: _t->statusSetOk(); break;
        case 109: _t->statusSetGrey(); break;
        case 110: _t->updateSetError(); break;
        case 111: _t->updateSetWarn(); break;
        case 112: _t->updateSetOk(); break;
        case 113: _t->updateSetGrey(); break;
        case 114: _t->setValDB((*reinterpret_cast< QString(*)>(_a[1])),(*reinterpret_cast< QString(*)>(_a[2]))); break;
        case 115: _t->aboutToQuit(); break;
        case 116: _t->procKill(); break;
        case 117: _t->threadKill(); break;
        default: ;
        }
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 30:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<int*>(_a[0]) = -1; break;
            case 1:
                *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QBuffer* >(); break;
            }
            break;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (MainWindow::*)(QString , QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::detectedThreatFound)) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (MainWindow::*)(QByteArray );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::sigProcessReadyRead)) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (MainWindow::*)(bool , QStringList );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::initializeFreelanceScan)) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (MainWindow::*)(QByteArray );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&MainWindow::addExclusionClamdconf)) {
                *result = 4;
                return;
            }
        }
    }
}

QT_INIT_METAOBJECT const QMetaObject MainWindow::staticMetaObject = { {
    QMetaObject::SuperData::link<QMainWindow::staticMetaObject>(),
    qt_meta_stringdata_MainWindow.data,
    qt_meta_data_MainWindow,
    qt_static_metacall,
    nullptr,
    nullptr
} };


const QMetaObject *MainWindow::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *MainWindow::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_MainWindow.stringdata0))
        return static_cast<void*>(this);
    return QMainWindow::qt_metacast(_clname);
}

int MainWindow::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QMainWindow::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 118)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 118;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 118)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 118;
    }
    return _id;
}

// SIGNAL 0
void MainWindow::detectedThreatFound(QString _t1, QString _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 2
void MainWindow::sigProcessReadyRead(QByteArray _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void MainWindow::initializeFreelanceScan(bool _t1, QStringList _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void MainWindow::addExclusionClamdconf(QByteArray _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
