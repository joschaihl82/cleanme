/********************************************************************************
** Form generated from reading UI file 'logviewerobject.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_LOGVIEWEROBJECT_H
#define UI_LOGVIEWEROBJECT_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_logViewerObject
{
public:
    QGridLayout *gridLayout;
    QTabWidget *logTab;
    QPushButton *clearLogButton;
    QFrame *frame;
    QGridLayout *gridLayout_2;
    QComboBox *profileComboBox;
    QLabel *profileLabel;
    QSpacerItem *horizontalSpacer;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *clearAllButton;

    void setupUi(QWidget *logViewerObject)
    {
        if (logViewerObject->objectName().isEmpty())
            logViewerObject->setObjectName(QString::fromUtf8("logViewerObject"));
        logViewerObject->resize(655, 382);
        gridLayout = new QGridLayout(logViewerObject);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        logTab = new QTabWidget(logViewerObject);
        logTab->setObjectName(QString::fromUtf8("logTab"));

        gridLayout->addWidget(logTab, 1, 1, 1, 4);

        clearLogButton = new QPushButton(logViewerObject);
        clearLogButton->setObjectName(QString::fromUtf8("clearLogButton"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/trash-can.png"), QSize(), QIcon::Normal, QIcon::Off);
        clearLogButton->setIcon(icon);
        clearLogButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(clearLogButton, 2, 4, 1, 1);

        frame = new QFrame(logViewerObject);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setStyleSheet(QString::fromUtf8(""));
        frame->setFrameShape(QFrame::WinPanel);
        frame->setFrameShadow(QFrame::Raised);
        gridLayout_2 = new QGridLayout(frame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        profileComboBox = new QComboBox(frame);
        profileComboBox->setObjectName(QString::fromUtf8("profileComboBox"));

        gridLayout_2->addWidget(profileComboBox, 0, 2, 1, 1);

        profileLabel = new QLabel(frame);
        profileLabel->setObjectName(QString::fromUtf8("profileLabel"));

        gridLayout_2->addWidget(profileLabel, 0, 1, 1, 1);


        gridLayout->addWidget(frame, 0, 1, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 2, 1, 3);

        horizontalSpacer_2 = new QSpacerItem(428, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer_2, 2, 2, 1, 2);

        clearAllButton = new QPushButton(logViewerObject);
        clearAllButton->setObjectName(QString::fromUtf8("clearAllButton"));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/clear_all.png"), QSize(), QIcon::Normal, QIcon::Off);
        clearAllButton->setIcon(icon1);
        clearAllButton->setIconSize(QSize(22, 22));

        gridLayout->addWidget(clearAllButton, 2, 1, 1, 1);


        retranslateUi(logViewerObject);
        QObject::connect(profileComboBox, SIGNAL(activated(int)), logViewerObject, SLOT(slot_profileSeclectionChanged()));
        QObject::connect(clearLogButton, SIGNAL(clicked()), logViewerObject, SLOT(slot_clearLogButtonClicked()));
        QObject::connect(clearAllButton, SIGNAL(clicked()), logViewerObject, SLOT(slot_clearAllButtonClicked()));

        logTab->setCurrentIndex(-1);


        QMetaObject::connectSlotsByName(logViewerObject);
    } // setupUi

    void retranslateUi(QWidget *logViewerObject)
    {
        logViewerObject->setWindowTitle(QCoreApplication::translate("logViewerObject", "Form", nullptr));
        clearLogButton->setText(QCoreApplication::translate("logViewerObject", "clear Log", nullptr));
        profileLabel->setText(QCoreApplication::translate("logViewerObject", "Select Profile:", nullptr));
        clearAllButton->setText(QCoreApplication::translate("logViewerObject", "Clear All", nullptr));
    } // retranslateUi

};

namespace Ui {
    class logViewerObject: public Ui_logViewerObject {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_LOGVIEWEROBJECT_H
