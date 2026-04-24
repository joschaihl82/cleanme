/********************************************************************************
** Form generated from reading UI file 'profilemanager.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PROFILEMANAGER_H
#define UI_PROFILEMANAGER_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ProfileManager
{
public:
    QGridLayout *gridLayout_3;
    QPushButton *pushButton;
    QFrame *logFileFrame;
    QGridLayout *gridLayout_4;
    QLabel *filenameTextLabel;
    QLabel *filenameLabel;
    QPushButton *addProfileButton;
    QPushButton *editProfileButton;
    QFrame *scanningTargetsFrame;
    QGridLayout *gridLayout;
    QLabel *targetsLabel;
    QLabel *targetsListLabel;
    QSpacerItem *verticalSpacer;
    QSpacerItem *verticalSpacer_3;
    QFrame *scanningOptionsFrame;
    QGridLayout *gridLayout_2;
    QLabel *optionsLabel;
    QLabel *optionsListLabel;
    QSpacerItem *verticalSpacer_2;
    QSpacerItem *horizontalSpacer_2;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QLabel *profileLabel;
    QComboBox *profileComboBox;
    QSpacerItem *horizontalSpacer;

    void setupUi(QWidget *ProfileManager)
    {
        if (ProfileManager->objectName().isEmpty())
            ProfileManager->setObjectName(QString::fromUtf8("ProfileManager"));
        ProfileManager->resize(701, 351);
        gridLayout_3 = new QGridLayout(ProfileManager);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        pushButton = new QPushButton(ProfileManager);
        pushButton->setObjectName(QString::fromUtf8("pushButton"));
        pushButton->setMinimumSize(QSize(140, 0));
        pushButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/delete_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        pushButton->setIcon(icon);
        pushButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(pushButton, 8, 0, 1, 1);

        logFileFrame = new QFrame(ProfileManager);
        logFileFrame->setObjectName(QString::fromUtf8("logFileFrame"));
        logFileFrame->setFrameShape(QFrame::Panel);
        logFileFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_4 = new QGridLayout(logFileFrame);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        filenameTextLabel = new QLabel(logFileFrame);
        filenameTextLabel->setObjectName(QString::fromUtf8("filenameTextLabel"));
        filenameTextLabel->setFrameShape(QFrame::NoFrame);
        filenameTextLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_4->addWidget(filenameTextLabel, 0, 1, 1, 1);

        filenameLabel = new QLabel(logFileFrame);
        filenameLabel->setObjectName(QString::fromUtf8("filenameLabel"));
        filenameLabel->setMaximumSize(QSize(100, 16777215));
        filenameLabel->setStyleSheet(QString::fromUtf8("background:#c0c0c0"));

        gridLayout_4->addWidget(filenameLabel, 0, 0, 1, 1);


        gridLayout_3->addWidget(logFileFrame, 4, 0, 1, 7);

        addProfileButton = new QPushButton(ProfileManager);
        addProfileButton->setObjectName(QString::fromUtf8("addProfileButton"));
        addProfileButton->setMinimumSize(QSize(140, 0));
        addProfileButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/add_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        addProfileButton->setIcon(icon1);
        addProfileButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(addProfileButton, 8, 6, 1, 1);

        editProfileButton = new QPushButton(ProfileManager);
        editProfileButton->setObjectName(QString::fromUtf8("editProfileButton"));
        editProfileButton->setMinimumSize(QSize(140, 0));
        editProfileButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/edit_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        editProfileButton->setIcon(icon2);
        editProfileButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(editProfileButton, 8, 5, 1, 1);

        scanningTargetsFrame = new QFrame(ProfileManager);
        scanningTargetsFrame->setObjectName(QString::fromUtf8("scanningTargetsFrame"));
        scanningTargetsFrame->setMinimumSize(QSize(0, 0));
        scanningTargetsFrame->setFrameShape(QFrame::Panel);
        scanningTargetsFrame->setFrameShadow(QFrame::Sunken);
        gridLayout = new QGridLayout(scanningTargetsFrame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        targetsLabel = new QLabel(scanningTargetsFrame);
        targetsLabel->setObjectName(QString::fromUtf8("targetsLabel"));
        targetsLabel->setMaximumSize(QSize(100, 16777215));
        targetsLabel->setStyleSheet(QString::fromUtf8("background:#c0c0c0"));
        targetsLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        gridLayout->addWidget(targetsLabel, 0, 0, 1, 1);

        targetsListLabel = new QLabel(scanningTargetsFrame);
        targetsListLabel->setObjectName(QString::fromUtf8("targetsListLabel"));
        targetsListLabel->setFrameShape(QFrame::NoFrame);
        targetsListLabel->setFrameShadow(QFrame::Sunken);

        gridLayout->addWidget(targetsListLabel, 0, 1, 1, 1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout->addItem(verticalSpacer, 1, 0, 1, 1);


        gridLayout_3->addWidget(scanningTargetsFrame, 2, 0, 1, 7);

        verticalSpacer_3 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_3->addItem(verticalSpacer_3, 5, 0, 1, 1);

        scanningOptionsFrame = new QFrame(ProfileManager);
        scanningOptionsFrame->setObjectName(QString::fromUtf8("scanningOptionsFrame"));
        scanningOptionsFrame->setMinimumSize(QSize(0, 0));
        scanningOptionsFrame->setFrameShape(QFrame::Panel);
        scanningOptionsFrame->setFrameShadow(QFrame::Sunken);
        gridLayout_2 = new QGridLayout(scanningOptionsFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        optionsLabel = new QLabel(scanningOptionsFrame);
        optionsLabel->setObjectName(QString::fromUtf8("optionsLabel"));
        optionsLabel->setMaximumSize(QSize(100, 16777215));
        optionsLabel->setStyleSheet(QString::fromUtf8("background:#c0c0c0"));
        optionsLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        gridLayout_2->addWidget(optionsLabel, 0, 0, 1, 1);

        optionsListLabel = new QLabel(scanningOptionsFrame);
        optionsListLabel->setObjectName(QString::fromUtf8("optionsListLabel"));
        optionsListLabel->setFrameShape(QFrame::NoFrame);
        optionsListLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_2->addWidget(optionsListLabel, 0, 1, 1, 1);

        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_2->addItem(verticalSpacer_2, 1, 0, 1, 2);


        gridLayout_3->addWidget(scanningOptionsFrame, 3, 0, 1, 7);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_3->addItem(horizontalSpacer_2, 8, 1, 1, 4);

        frame = new QFrame(ProfileManager);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::Panel);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        profileLabel = new QLabel(frame);
        profileLabel->setObjectName(QString::fromUtf8("profileLabel"));

        horizontalLayout->addWidget(profileLabel);

        profileComboBox = new QComboBox(frame);
        profileComboBox->setObjectName(QString::fromUtf8("profileComboBox"));

        horizontalLayout->addWidget(profileComboBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        gridLayout_3->addWidget(frame, 0, 0, 1, 7);


        retranslateUi(ProfileManager);
        QObject::connect(profileComboBox, SIGNAL(activated(int)), ProfileManager, SLOT(slot_readProfileSettings()));
        QObject::connect(pushButton, SIGNAL(clicked()), ProfileManager, SLOT(slot_eraseProfileButtonClicked()));
        QObject::connect(editProfileButton, SIGNAL(clicked()), ProfileManager, SLOT(slot_editProfileButtonClicked()));
        QObject::connect(addProfileButton, SIGNAL(clicked()), ProfileManager, SLOT(slot_addProfileButtonClicked()));

        QMetaObject::connectSlotsByName(ProfileManager);
    } // setupUi

    void retranslateUi(QWidget *ProfileManager)
    {
        ProfileManager->setWindowTitle(QCoreApplication::translate("ProfileManager", "Form", nullptr));
        pushButton->setText(QCoreApplication::translate("ProfileManager", "erase Profile", nullptr));
        filenameTextLabel->setText(QString());
        filenameLabel->setText(QCoreApplication::translate("ProfileManager", "Log-File:", nullptr));
        addProfileButton->setText(QCoreApplication::translate("ProfileManager", "add Profile", nullptr));
        editProfileButton->setText(QCoreApplication::translate("ProfileManager", "edit Profile", nullptr));
        targetsLabel->setText(QCoreApplication::translate("ProfileManager", "Targets:", nullptr));
        targetsListLabel->setText(QString());
        optionsLabel->setText(QCoreApplication::translate("ProfileManager", "Options:", nullptr));
        optionsListLabel->setText(QString());
        profileLabel->setText(QCoreApplication::translate("ProfileManager", "Profile:", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ProfileManager: public Ui_ProfileManager {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROFILEMANAGER_H
