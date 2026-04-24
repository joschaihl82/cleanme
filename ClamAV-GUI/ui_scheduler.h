/********************************************************************************
** Form generated from reading UI file 'scheduler.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SCHEDULER_H
#define UI_SCHEDULER_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QTimeEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_scheduler
{
public:
    QGridLayout *gridLayout;
    QGroupBox *groupBox;
    QGridLayout *gridLayout_2;
    QTabWidget *tabWidget;
    QWidget *dailyTab;
    QGridLayout *gridLayout_3;
    QLabel *dailyScanWithLabel;
    QLabel *dailyProfileLabel;
    QLabel *dailyAtLabel;
    QTimeEdit *dailyTimeEdit;
    QLabel *dailyAClockLabel;
    QPushButton *dailyAddScanJobButton;
    QLabel *dailyInfoLabel;
    QWidget *weeklyTab;
    QGridLayout *gridLayout_4;
    QLabel *weeklyScanWithLabel;
    QLabel *weeklyProfileLabel;
    QLabel *weeklyEveryLabel;
    QComboBox *weeklyDayOfWeekComboBox;
    QLabel *weeklyAtLabel;
    QTimeEdit *weeklyTimeEdit;
    QLabel *weeklyAClockLabel;
    QPushButton *weeklyAddScanJobButton;
    QLabel *weeklyInfoLabel;
    QWidget *monthlyTab;
    QGridLayout *gridLayout_5;
    QLabel *monthlyScanWithLabel;
    QLabel *monthlyProfileLable;
    QLabel *monthlyEveryLabel;
    QSpinBox *monthlyDaySpinBox;
    QLabel *monthlyAtLabel;
    QTimeEdit *monthlyTimeEdit;
    QLabel *monthlyAClockLabel;
    QPushButton *monthlyAddScanJobButton;
    QLabel *monthlyInfoLabel;
    QTableWidget *scanJobTableWidget;
    QFrame *profileInfoFrame;
    QGridLayout *gridLayout_8;
    QLabel *profileInfoHeaderLabel;
    QHBoxLayout *horizontalLayout;
    QLabel *profileLabel;
    QComboBox *profileComboBox;
    QFrame *frame;
    QHBoxLayout *horizontalLayout_4;
    QHBoxLayout *horizontalLayout_2;
    QLabel *targetLabel;
    QLabel *targetInfoLabel;
    QFrame *frame_2;
    QGridLayout *gridLayout_6;
    QHBoxLayout *horizontalLayout_3;
    QLabel *optionsLabel;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout;
    QLabel *optionsInfoLabel;
    QFrame *frame_3;
    QGridLayout *gridLayout_7;
    QLabel *logFileLabel;
    QSpacerItem *verticalSpacer;

    void setupUi(QWidget *scheduler)
    {
        if (scheduler->objectName().isEmpty())
            scheduler->setObjectName(QString::fromUtf8("scheduler"));
        scheduler->resize(1095, 476);
        gridLayout = new QGridLayout(scheduler);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        groupBox = new QGroupBox(scheduler);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        gridLayout_2 = new QGridLayout(groupBox);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        tabWidget = new QTabWidget(groupBox);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabWidget->setTabPosition(QTabWidget::North);
        tabWidget->setTabShape(QTabWidget::Rounded);
        tabWidget->setIconSize(QSize(22, 22));
        tabWidget->setElideMode(Qt::ElideRight);
        dailyTab = new QWidget();
        dailyTab->setObjectName(QString::fromUtf8("dailyTab"));
        gridLayout_3 = new QGridLayout(dailyTab);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        dailyScanWithLabel = new QLabel(dailyTab);
        dailyScanWithLabel->setObjectName(QString::fromUtf8("dailyScanWithLabel"));

        gridLayout_3->addWidget(dailyScanWithLabel, 1, 0, 1, 1);

        dailyProfileLabel = new QLabel(dailyTab);
        dailyProfileLabel->setObjectName(QString::fromUtf8("dailyProfileLabel"));
        dailyProfileLabel->setFrameShape(QFrame::Panel);
        dailyProfileLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_3->addWidget(dailyProfileLabel, 1, 1, 1, 1);

        dailyAtLabel = new QLabel(dailyTab);
        dailyAtLabel->setObjectName(QString::fromUtf8("dailyAtLabel"));

        gridLayout_3->addWidget(dailyAtLabel, 1, 2, 1, 1);

        dailyTimeEdit = new QTimeEdit(dailyTab);
        dailyTimeEdit->setObjectName(QString::fromUtf8("dailyTimeEdit"));

        gridLayout_3->addWidget(dailyTimeEdit, 1, 3, 1, 1);

        dailyAClockLabel = new QLabel(dailyTab);
        dailyAClockLabel->setObjectName(QString::fromUtf8("dailyAClockLabel"));

        gridLayout_3->addWidget(dailyAClockLabel, 1, 4, 1, 1);

        dailyAddScanJobButton = new QPushButton(dailyTab);
        dailyAddScanJobButton->setObjectName(QString::fromUtf8("dailyAddScanJobButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/scheduleAddButton.png"), QSize(), QIcon::Normal, QIcon::Off);
        dailyAddScanJobButton->setIcon(icon);
        dailyAddScanJobButton->setIconSize(QSize(22, 22));

        gridLayout_3->addWidget(dailyAddScanJobButton, 1, 5, 1, 1);

        dailyInfoLabel = new QLabel(dailyTab);
        dailyInfoLabel->setObjectName(QString::fromUtf8("dailyInfoLabel"));
        dailyInfoLabel->setStyleSheet(QString::fromUtf8("padding:5px"));
        dailyInfoLabel->setFrameShape(QFrame::WinPanel);
        dailyInfoLabel->setFrameShadow(QFrame::Raised);
        dailyInfoLabel->setWordWrap(true);

        gridLayout_3->addWidget(dailyInfoLabel, 0, 0, 1, 6);

        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/daily.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(dailyTab, icon1, QString());
        weeklyTab = new QWidget();
        weeklyTab->setObjectName(QString::fromUtf8("weeklyTab"));
        gridLayout_4 = new QGridLayout(weeklyTab);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        weeklyScanWithLabel = new QLabel(weeklyTab);
        weeklyScanWithLabel->setObjectName(QString::fromUtf8("weeklyScanWithLabel"));

        gridLayout_4->addWidget(weeklyScanWithLabel, 1, 0, 1, 1);

        weeklyProfileLabel = new QLabel(weeklyTab);
        weeklyProfileLabel->setObjectName(QString::fromUtf8("weeklyProfileLabel"));
        weeklyProfileLabel->setFrameShape(QFrame::Panel);
        weeklyProfileLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_4->addWidget(weeklyProfileLabel, 1, 1, 1, 1);

        weeklyEveryLabel = new QLabel(weeklyTab);
        weeklyEveryLabel->setObjectName(QString::fromUtf8("weeklyEveryLabel"));

        gridLayout_4->addWidget(weeklyEveryLabel, 1, 2, 1, 1);

        weeklyDayOfWeekComboBox = new QComboBox(weeklyTab);
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->addItem(QString());
        weeklyDayOfWeekComboBox->setObjectName(QString::fromUtf8("weeklyDayOfWeekComboBox"));

        gridLayout_4->addWidget(weeklyDayOfWeekComboBox, 1, 3, 1, 1);

        weeklyAtLabel = new QLabel(weeklyTab);
        weeklyAtLabel->setObjectName(QString::fromUtf8("weeklyAtLabel"));

        gridLayout_4->addWidget(weeklyAtLabel, 1, 4, 1, 1);

        weeklyTimeEdit = new QTimeEdit(weeklyTab);
        weeklyTimeEdit->setObjectName(QString::fromUtf8("weeklyTimeEdit"));

        gridLayout_4->addWidget(weeklyTimeEdit, 1, 5, 1, 1);

        weeklyAClockLabel = new QLabel(weeklyTab);
        weeklyAClockLabel->setObjectName(QString::fromUtf8("weeklyAClockLabel"));

        gridLayout_4->addWidget(weeklyAClockLabel, 1, 6, 1, 1);

        weeklyAddScanJobButton = new QPushButton(weeklyTab);
        weeklyAddScanJobButton->setObjectName(QString::fromUtf8("weeklyAddScanJobButton"));
        weeklyAddScanJobButton->setIcon(icon);
        weeklyAddScanJobButton->setIconSize(QSize(22, 22));

        gridLayout_4->addWidget(weeklyAddScanJobButton, 1, 7, 1, 1);

        weeklyInfoLabel = new QLabel(weeklyTab);
        weeklyInfoLabel->setObjectName(QString::fromUtf8("weeklyInfoLabel"));
        weeklyInfoLabel->setStyleSheet(QString::fromUtf8("padding:5px"));
        weeklyInfoLabel->setFrameShape(QFrame::WinPanel);
        weeklyInfoLabel->setFrameShadow(QFrame::Raised);
        weeklyInfoLabel->setWordWrap(true);

        gridLayout_4->addWidget(weeklyInfoLabel, 0, 0, 1, 8);

        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/weekly.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(weeklyTab, icon2, QString());
        monthlyTab = new QWidget();
        monthlyTab->setObjectName(QString::fromUtf8("monthlyTab"));
        gridLayout_5 = new QGridLayout(monthlyTab);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        monthlyScanWithLabel = new QLabel(monthlyTab);
        monthlyScanWithLabel->setObjectName(QString::fromUtf8("monthlyScanWithLabel"));

        gridLayout_5->addWidget(monthlyScanWithLabel, 1, 0, 1, 1);

        monthlyProfileLable = new QLabel(monthlyTab);
        monthlyProfileLable->setObjectName(QString::fromUtf8("monthlyProfileLable"));
        monthlyProfileLable->setFrameShape(QFrame::Panel);
        monthlyProfileLable->setFrameShadow(QFrame::Sunken);

        gridLayout_5->addWidget(monthlyProfileLable, 1, 1, 1, 1);

        monthlyEveryLabel = new QLabel(monthlyTab);
        monthlyEveryLabel->setObjectName(QString::fromUtf8("monthlyEveryLabel"));

        gridLayout_5->addWidget(monthlyEveryLabel, 1, 2, 1, 1);

        monthlyDaySpinBox = new QSpinBox(monthlyTab);
        monthlyDaySpinBox->setObjectName(QString::fromUtf8("monthlyDaySpinBox"));
        monthlyDaySpinBox->setMinimum(1);
        monthlyDaySpinBox->setMaximum(28);

        gridLayout_5->addWidget(monthlyDaySpinBox, 1, 3, 1, 1);

        monthlyAtLabel = new QLabel(monthlyTab);
        monthlyAtLabel->setObjectName(QString::fromUtf8("monthlyAtLabel"));

        gridLayout_5->addWidget(monthlyAtLabel, 1, 4, 1, 1);

        monthlyTimeEdit = new QTimeEdit(monthlyTab);
        monthlyTimeEdit->setObjectName(QString::fromUtf8("monthlyTimeEdit"));

        gridLayout_5->addWidget(monthlyTimeEdit, 1, 5, 1, 1);

        monthlyAClockLabel = new QLabel(monthlyTab);
        monthlyAClockLabel->setObjectName(QString::fromUtf8("monthlyAClockLabel"));

        gridLayout_5->addWidget(monthlyAClockLabel, 1, 6, 1, 1);

        monthlyAddScanJobButton = new QPushButton(monthlyTab);
        monthlyAddScanJobButton->setObjectName(QString::fromUtf8("monthlyAddScanJobButton"));
        monthlyAddScanJobButton->setIcon(icon);
        monthlyAddScanJobButton->setIconSize(QSize(22, 22));

        gridLayout_5->addWidget(monthlyAddScanJobButton, 1, 7, 1, 1);

        monthlyInfoLabel = new QLabel(monthlyTab);
        monthlyInfoLabel->setObjectName(QString::fromUtf8("monthlyInfoLabel"));
        monthlyInfoLabel->setStyleSheet(QString::fromUtf8("padding:5px"));
        monthlyInfoLabel->setFrameShape(QFrame::WinPanel);
        monthlyInfoLabel->setFrameShadow(QFrame::Raised);
        monthlyInfoLabel->setWordWrap(true);

        gridLayout_5->addWidget(monthlyInfoLabel, 0, 0, 1, 8);

        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/icons/icons/monthly.png"), QSize(), QIcon::Normal, QIcon::Off);
        tabWidget->addTab(monthlyTab, icon3, QString());

        gridLayout_2->addWidget(tabWidget, 1, 0, 1, 1);

        scanJobTableWidget = new QTableWidget(groupBox);
        if (scanJobTableWidget->columnCount() < 8)
            scanJobTableWidget->setColumnCount(8);
        scanJobTableWidget->setObjectName(QString::fromUtf8("scanJobTableWidget"));
        scanJobTableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
        scanJobTableWidget->setProperty("showDropIndicator", QVariant(false));
        scanJobTableWidget->setWordWrap(false);
        scanJobTableWidget->setColumnCount(8);
        scanJobTableWidget->horizontalHeader()->setCascadingSectionResizes(true);
        scanJobTableWidget->horizontalHeader()->setProperty("showSortIndicator", QVariant(true));
        scanJobTableWidget->horizontalHeader()->setStretchLastSection(true);
        scanJobTableWidget->verticalHeader()->setVisible(false);
        scanJobTableWidget->verticalHeader()->setStretchLastSection(false);

        gridLayout_2->addWidget(scanJobTableWidget, 0, 0, 1, 2);

        profileInfoFrame = new QFrame(groupBox);
        profileInfoFrame->setObjectName(QString::fromUtf8("profileInfoFrame"));
        profileInfoFrame->setMinimumSize(QSize(400, 0));
        profileInfoFrame->setFrameShape(QFrame::WinPanel);
        profileInfoFrame->setFrameShadow(QFrame::Raised);
        gridLayout_8 = new QGridLayout(profileInfoFrame);
        gridLayout_8->setObjectName(QString::fromUtf8("gridLayout_8"));
        profileInfoHeaderLabel = new QLabel(profileInfoFrame);
        profileInfoHeaderLabel->setObjectName(QString::fromUtf8("profileInfoHeaderLabel"));
        profileInfoHeaderLabel->setStyleSheet(QString::fromUtf8("padding:5px;"));
        profileInfoHeaderLabel->setFrameShape(QFrame::WinPanel);
        profileInfoHeaderLabel->setFrameShadow(QFrame::Raised);

        gridLayout_8->addWidget(profileInfoHeaderLabel, 0, 0, 1, 1);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        profileLabel = new QLabel(profileInfoFrame);
        profileLabel->setObjectName(QString::fromUtf8("profileLabel"));

        horizontalLayout->addWidget(profileLabel);

        profileComboBox = new QComboBox(profileInfoFrame);
        profileComboBox->setObjectName(QString::fromUtf8("profileComboBox"));

        horizontalLayout->addWidget(profileComboBox);


        gridLayout_8->addLayout(horizontalLayout, 1, 0, 1, 1);

        frame = new QFrame(profileInfoFrame);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::StyledPanel);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout_4 = new QHBoxLayout(frame);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        targetLabel = new QLabel(frame);
        targetLabel->setObjectName(QString::fromUtf8("targetLabel"));
        targetLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        horizontalLayout_2->addWidget(targetLabel);

        targetInfoLabel = new QLabel(frame);
        targetInfoLabel->setObjectName(QString::fromUtf8("targetInfoLabel"));
        targetInfoLabel->setStyleSheet(QString::fromUtf8(""));
        targetInfoLabel->setFrameShape(QFrame::NoFrame);
        targetInfoLabel->setFrameShadow(QFrame::Plain);
        targetInfoLabel->setScaledContents(true);
        targetInfoLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);
        targetInfoLabel->setWordWrap(true);

        horizontalLayout_2->addWidget(targetInfoLabel);


        horizontalLayout_4->addLayout(horizontalLayout_2);


        gridLayout_8->addWidget(frame, 2, 0, 1, 1);

        frame_2 = new QFrame(profileInfoFrame);
        frame_2->setObjectName(QString::fromUtf8("frame_2"));
        frame_2->setFrameShape(QFrame::StyledPanel);
        frame_2->setFrameShadow(QFrame::Raised);
        gridLayout_6 = new QGridLayout(frame_2);
        gridLayout_6->setObjectName(QString::fromUtf8("gridLayout_6"));
        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        optionsLabel = new QLabel(frame_2);
        optionsLabel->setObjectName(QString::fromUtf8("optionsLabel"));
        optionsLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        horizontalLayout_3->addWidget(optionsLabel);


        gridLayout_6->addLayout(horizontalLayout_3, 0, 0, 1, 1);

        scrollArea = new QScrollArea(frame_2);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        QSizePolicy sizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(scrollArea->sizePolicy().hasHeightForWidth());
        scrollArea->setSizePolicy(sizePolicy);
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 176, 68));
        verticalLayout = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        optionsInfoLabel = new QLabel(scrollAreaWidgetContents);
        optionsInfoLabel->setObjectName(QString::fromUtf8("optionsInfoLabel"));
        optionsInfoLabel->setFrameShape(QFrame::NoFrame);
        optionsInfoLabel->setFrameShadow(QFrame::Plain);
        optionsInfoLabel->setScaledContents(true);
        optionsInfoLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);
        optionsInfoLabel->setWordWrap(true);

        verticalLayout->addWidget(optionsInfoLabel);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout_6->addWidget(scrollArea, 0, 1, 1, 1);


        gridLayout_8->addWidget(frame_2, 3, 0, 1, 1);

        frame_3 = new QFrame(profileInfoFrame);
        frame_3->setObjectName(QString::fromUtf8("frame_3"));
        frame_3->setFrameShape(QFrame::StyledPanel);
        frame_3->setFrameShadow(QFrame::Raised);
        gridLayout_7 = new QGridLayout(frame_3);
        gridLayout_7->setObjectName(QString::fromUtf8("gridLayout_7"));
        logFileLabel = new QLabel(frame_3);
        logFileLabel->setObjectName(QString::fromUtf8("logFileLabel"));

        gridLayout_7->addWidget(logFileLabel, 0, 0, 1, 1);


        gridLayout_8->addWidget(frame_3, 4, 0, 1, 1);

        verticalSpacer = new QSpacerItem(20, 34, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_8->addItem(verticalSpacer, 5, 0, 1, 1);


        gridLayout_2->addWidget(profileInfoFrame, 1, 1, 1, 1);


        gridLayout->addWidget(groupBox, 0, 0, 1, 1);


        retranslateUi(scheduler);
        QObject::connect(monthlyAddScanJobButton, SIGNAL(clicked()), scheduler, SLOT(slot_addMonthlyScanJobButtonClicked()));
        QObject::connect(weeklyAddScanJobButton, SIGNAL(clicked()), scheduler, SLOT(slot_addWeeklyScanJobButtonClicked()));
        QObject::connect(dailyAddScanJobButton, SIGNAL(clicked()), scheduler, SLOT(slot_addDailyScanJobButtonClicked()));
        QObject::connect(profileComboBox, SIGNAL(activated(int)), scheduler, SLOT(slot_profileSelectionChanged()));

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(scheduler);
    } // setupUi

    void retranslateUi(QWidget *scheduler)
    {
        scheduler->setWindowTitle(QCoreApplication::translate("scheduler", "Form", nullptr));
        groupBox->setTitle(QCoreApplication::translate("scheduler", "Scan-Jobs", nullptr));
        dailyScanWithLabel->setText(QCoreApplication::translate("scheduler", "Scan with Profile", nullptr));
        dailyProfileLabel->setText(QCoreApplication::translate("scheduler", "-------------------", nullptr));
        dailyAtLabel->setText(QCoreApplication::translate("scheduler", "every day at", nullptr));
        dailyTimeEdit->setDisplayFormat(QCoreApplication::translate("scheduler", "hh:mm", nullptr));
        dailyAClockLabel->setText(QCoreApplication::translate("scheduler", "hours.", nullptr));
        dailyAddScanJobButton->setText(QCoreApplication::translate("scheduler", "add Scan-Job", nullptr));
        dailyInfoLabel->setText(QCoreApplication::translate("scheduler", "Create a profile in the Scan - Section and use it here for a timed scan-run. Keep in mind, that only profiles containing selected folder can be uses as a scanning profile for the scheduler. Profiles active in the scheduler can not be changed or removed.", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(dailyTab), QCoreApplication::translate("scheduler", "Daily Scan-Job", nullptr));
        weeklyScanWithLabel->setText(QCoreApplication::translate("scheduler", "Scan with Profile", nullptr));
        weeklyProfileLabel->setText(QCoreApplication::translate("scheduler", "-------------------", nullptr));
        weeklyEveryLabel->setText(QCoreApplication::translate("scheduler", "every", nullptr));
        weeklyDayOfWeekComboBox->setItemText(0, QCoreApplication::translate("scheduler", "Monday", nullptr));
        weeklyDayOfWeekComboBox->setItemText(1, QCoreApplication::translate("scheduler", "Tuesday", nullptr));
        weeklyDayOfWeekComboBox->setItemText(2, QCoreApplication::translate("scheduler", "Wednesday", nullptr));
        weeklyDayOfWeekComboBox->setItemText(3, QCoreApplication::translate("scheduler", "Thursdas", nullptr));
        weeklyDayOfWeekComboBox->setItemText(4, QCoreApplication::translate("scheduler", "Friday", nullptr));
        weeklyDayOfWeekComboBox->setItemText(5, QCoreApplication::translate("scheduler", "Saturday", nullptr));
        weeklyDayOfWeekComboBox->setItemText(6, QCoreApplication::translate("scheduler", "Sunday", nullptr));

        weeklyAtLabel->setText(QCoreApplication::translate("scheduler", "at", nullptr));
        weeklyTimeEdit->setDisplayFormat(QCoreApplication::translate("scheduler", "hh:mm", nullptr));
        weeklyAClockLabel->setText(QCoreApplication::translate("scheduler", "hours.", nullptr));
        weeklyAddScanJobButton->setText(QCoreApplication::translate("scheduler", "add Scan-Job", nullptr));
        weeklyInfoLabel->setText(QCoreApplication::translate("scheduler", "Create a profile in the Scan - Section and use it here for a timed scan-run. Keep in mind, that only profiles containing selected folder can be uses as a scanning profile for the scheduler. Profiles active in the scheduler can not be changed or removed.", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(weeklyTab), QCoreApplication::translate("scheduler", "Weekly Scan-Job", nullptr));
        monthlyScanWithLabel->setText(QCoreApplication::translate("scheduler", "Scan with Profile", nullptr));
        monthlyProfileLable->setText(QCoreApplication::translate("scheduler", "-------------------", nullptr));
        monthlyEveryLabel->setText(QCoreApplication::translate("scheduler", "at the", nullptr));
        monthlyAtLabel->setText(QCoreApplication::translate("scheduler", "day at", nullptr));
        monthlyTimeEdit->setDisplayFormat(QCoreApplication::translate("scheduler", "hh:mm", nullptr));
        monthlyAClockLabel->setText(QCoreApplication::translate("scheduler", "hours.", nullptr));
        monthlyAddScanJobButton->setText(QCoreApplication::translate("scheduler", "add Scan-Job", nullptr));
        monthlyInfoLabel->setText(QCoreApplication::translate("scheduler", "Create a profile in the Scan - Section and use it here for a timed scan-run. Keep in mind, that only profiles containing selected folder can be uses as a scanning profile for the scheduler. Profiles active in the scheduler can not be changed or removed.", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(monthlyTab), QCoreApplication::translate("scheduler", "Monthly Scan-Job", nullptr));
        profileInfoHeaderLabel->setText(QCoreApplication::translate("scheduler", "Available Profiles and Profile Information", nullptr));
        profileLabel->setText(QCoreApplication::translate("scheduler", "Select Profile", nullptr));
        targetLabel->setText(QCoreApplication::translate("scheduler", "Target(s)", nullptr));
        targetInfoLabel->setText(QString());
        optionsLabel->setText(QCoreApplication::translate("scheduler", "Options", nullptr));
        optionsInfoLabel->setText(QString());
        logFileLabel->setText(QCoreApplication::translate("scheduler", "Log-File : ", nullptr));
    } // retranslateUi

};

namespace Ui {
    class scheduler: public Ui_scheduler {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SCHEDULER_H
