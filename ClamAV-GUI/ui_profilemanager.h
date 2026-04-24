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
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ProfileManager
{
public:
    QGridLayout *gridLayout_3;
    QSpacerItem *verticalSpacer_3;
    QSpacerItem *horizontalSpacer_2;
    QFrame *scanningOptionsFrame;
    QGridLayout *gridLayout;
    QScrollArea *scrollArea;
    QWidget *scrollAreaWidgetContents;
    QVBoxLayout *verticalLayout;
    QLabel *optionsListLabel;
    QLabel *optionsLabel;
    QSpacerItem *verticalSpacer;
    QFrame *logFileFrame;
    QGridLayout *gridLayout_4;
    QLabel *filenameTextLabel;
    QLabel *filenameLabel;
    QPushButton *pushButton;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QLabel *profileLabel;
    QComboBox *profileComboBox;
    QSpacerItem *horizontalSpacer;
    QFrame *scanningTargetsFrame;
    QGridLayout *gridLayout_2;
    QLabel *targetsLabel;
    QScrollArea *scrollArea_2;
    QWidget *scrollAreaWidgetContents_2;
    QVBoxLayout *verticalLayout_2;
    QLabel *targetsListLabel;
    QSpacerItem *verticalSpacer_2;
    QPushButton *editProfileButton;
    QPushButton *addProfileButton;

    void setupUi(QWidget *ProfileManager)
    {
        if (ProfileManager->objectName().isEmpty())
            ProfileManager->setObjectName(QString::fromUtf8("ProfileManager"));
        ProfileManager->resize(701, 524);
        gridLayout_3 = new QGridLayout(ProfileManager);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        verticalSpacer_3 = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_3->addItem(verticalSpacer_3, 5, 1, 1, 1);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_3->addItem(horizontalSpacer_2, 8, 3, 1, 5);

        scanningOptionsFrame = new QFrame(ProfileManager);
        scanningOptionsFrame->setObjectName(QString::fromUtf8("scanningOptionsFrame"));
        scanningOptionsFrame->setMinimumSize(QSize(0, 0));
        scanningOptionsFrame->setFrameShape(QFrame::WinPanel);
        scanningOptionsFrame->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(scanningOptionsFrame);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        scrollArea = new QScrollArea(scanningOptionsFrame);
        scrollArea->setObjectName(QString::fromUtf8("scrollArea"));
        scrollArea->setFrameShape(QFrame::NoFrame);
        scrollArea->setWidgetResizable(true);
        scrollAreaWidgetContents = new QWidget();
        scrollAreaWidgetContents->setObjectName(QString::fromUtf8("scrollAreaWidgetContents"));
        scrollAreaWidgetContents->setGeometry(QRect(0, 0, 575, 139));
        verticalLayout = new QVBoxLayout(scrollAreaWidgetContents);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        optionsListLabel = new QLabel(scrollAreaWidgetContents);
        optionsListLabel->setObjectName(QString::fromUtf8("optionsListLabel"));
        QSizePolicy sizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(optionsListLabel->sizePolicy().hasHeightForWidth());
        optionsListLabel->setSizePolicy(sizePolicy);
        optionsListLabel->setFrameShape(QFrame::NoFrame);
        optionsListLabel->setFrameShadow(QFrame::Sunken);
        optionsListLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        verticalLayout->addWidget(optionsListLabel);

        scrollArea->setWidget(scrollAreaWidgetContents);

        gridLayout->addWidget(scrollArea, 0, 1, 2, 1);

        optionsLabel = new QLabel(scanningOptionsFrame);
        optionsLabel->setObjectName(QString::fromUtf8("optionsLabel"));
        QSizePolicy sizePolicy1(QSizePolicy::Minimum, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(optionsLabel->sizePolicy().hasHeightForWidth());
        optionsLabel->setSizePolicy(sizePolicy1);
        optionsLabel->setMinimumSize(QSize(80, 0));
        optionsLabel->setMaximumSize(QSize(100, 16777215));
        optionsLabel->setStyleSheet(QString::fromUtf8("background:#404040;color:white;padding:5px;border-radius:5px;"));
        optionsLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        gridLayout->addWidget(optionsLabel, 0, 0, 1, 1);

        verticalSpacer = new QSpacerItem(20, 98, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout->addItem(verticalSpacer, 1, 0, 1, 1);


        gridLayout_3->addWidget(scanningOptionsFrame, 3, 1, 1, 8);

        logFileFrame = new QFrame(ProfileManager);
        logFileFrame->setObjectName(QString::fromUtf8("logFileFrame"));
        logFileFrame->setFrameShape(QFrame::WinPanel);
        logFileFrame->setFrameShadow(QFrame::Raised);
        gridLayout_4 = new QGridLayout(logFileFrame);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        filenameTextLabel = new QLabel(logFileFrame);
        filenameTextLabel->setObjectName(QString::fromUtf8("filenameTextLabel"));
        sizePolicy.setHeightForWidth(filenameTextLabel->sizePolicy().hasHeightForWidth());
        filenameTextLabel->setSizePolicy(sizePolicy);
        filenameTextLabel->setFrameShape(QFrame::NoFrame);
        filenameTextLabel->setFrameShadow(QFrame::Sunken);

        gridLayout_4->addWidget(filenameTextLabel, 0, 1, 1, 1);

        filenameLabel = new QLabel(logFileFrame);
        filenameLabel->setObjectName(QString::fromUtf8("filenameLabel"));
        sizePolicy1.setHeightForWidth(filenameLabel->sizePolicy().hasHeightForWidth());
        filenameLabel->setSizePolicy(sizePolicy1);
        filenameLabel->setMinimumSize(QSize(80, 0));
        filenameLabel->setMaximumSize(QSize(16777215, 16777215));
        filenameLabel->setStyleSheet(QString::fromUtf8("background:#404040;color:white;padding:3px;border-radius:3px;"));

        gridLayout_4->addWidget(filenameLabel, 0, 0, 1, 1);


        gridLayout_3->addWidget(logFileFrame, 4, 1, 1, 8);

        pushButton = new QPushButton(ProfileManager);
        pushButton->setObjectName(QString::fromUtf8("pushButton"));
        pushButton->setMinimumSize(QSize(140, 0));
        pushButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/delete_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        pushButton->setIcon(icon);
        pushButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(pushButton, 8, 8, 1, 1);

        frame = new QFrame(ProfileManager);
        frame->setObjectName(QString::fromUtf8("frame"));
        frame->setFrameShape(QFrame::WinPanel);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        profileLabel = new QLabel(frame);
        profileLabel->setObjectName(QString::fromUtf8("profileLabel"));

        horizontalLayout->addWidget(profileLabel);

        profileComboBox = new QComboBox(frame);
        profileComboBox->setObjectName(QString::fromUtf8("profileComboBox"));
        QSizePolicy sizePolicy2(QSizePolicy::Minimum, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(profileComboBox->sizePolicy().hasHeightForWidth());
        profileComboBox->setSizePolicy(sizePolicy2);

        horizontalLayout->addWidget(profileComboBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        gridLayout_3->addWidget(frame, 0, 1, 1, 8);

        scanningTargetsFrame = new QFrame(ProfileManager);
        scanningTargetsFrame->setObjectName(QString::fromUtf8("scanningTargetsFrame"));
        scanningTargetsFrame->setMinimumSize(QSize(0, 0));
        scanningTargetsFrame->setFrameShape(QFrame::WinPanel);
        scanningTargetsFrame->setFrameShadow(QFrame::Raised);
        gridLayout_2 = new QGridLayout(scanningTargetsFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        targetsLabel = new QLabel(scanningTargetsFrame);
        targetsLabel->setObjectName(QString::fromUtf8("targetsLabel"));
        sizePolicy1.setHeightForWidth(targetsLabel->sizePolicy().hasHeightForWidth());
        targetsLabel->setSizePolicy(sizePolicy1);
        targetsLabel->setMinimumSize(QSize(80, 0));
        targetsLabel->setMaximumSize(QSize(100, 16777215));
        targetsLabel->setStyleSheet(QString::fromUtf8("background:#404040;color:white;padding:5px;border-radius:5px;"));
        targetsLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        gridLayout_2->addWidget(targetsLabel, 0, 0, 1, 1);

        scrollArea_2 = new QScrollArea(scanningTargetsFrame);
        scrollArea_2->setObjectName(QString::fromUtf8("scrollArea_2"));
        scrollArea_2->setFrameShape(QFrame::NoFrame);
        scrollArea_2->setWidgetResizable(true);
        scrollAreaWidgetContents_2 = new QWidget();
        scrollAreaWidgetContents_2->setObjectName(QString::fromUtf8("scrollAreaWidgetContents_2"));
        scrollAreaWidgetContents_2->setGeometry(QRect(0, 0, 575, 79));
        verticalLayout_2 = new QVBoxLayout(scrollAreaWidgetContents_2);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        targetsListLabel = new QLabel(scrollAreaWidgetContents_2);
        targetsListLabel->setObjectName(QString::fromUtf8("targetsListLabel"));
        sizePolicy.setHeightForWidth(targetsListLabel->sizePolicy().hasHeightForWidth());
        targetsListLabel->setSizePolicy(sizePolicy);
        targetsListLabel->setFrameShape(QFrame::NoFrame);
        targetsListLabel->setFrameShadow(QFrame::Sunken);
        targetsListLabel->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        verticalLayout_2->addWidget(targetsListLabel);

        scrollArea_2->setWidget(scrollAreaWidgetContents_2);

        gridLayout_2->addWidget(scrollArea_2, 0, 1, 2, 1);

        verticalSpacer_2 = new QSpacerItem(20, 38, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout_2->addItem(verticalSpacer_2, 1, 0, 1, 1);


        gridLayout_3->addWidget(scanningTargetsFrame, 2, 1, 1, 8);

        editProfileButton = new QPushButton(ProfileManager);
        editProfileButton->setObjectName(QString::fromUtf8("editProfileButton"));
        editProfileButton->setMinimumSize(QSize(140, 0));
        editProfileButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/icons/icons/edit_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        editProfileButton->setIcon(icon1);
        editProfileButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(editProfileButton, 8, 2, 1, 1);

        addProfileButton = new QPushButton(ProfileManager);
        addProfileButton->setObjectName(QString::fromUtf8("addProfileButton"));
        addProfileButton->setMinimumSize(QSize(140, 0));
        addProfileButton->setMaximumSize(QSize(140, 16777215));
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/icons/icons/add_profile.png"), QSize(), QIcon::Normal, QIcon::Off);
        addProfileButton->setIcon(icon2);
        addProfileButton->setIconSize(QSize(24, 24));

        gridLayout_3->addWidget(addProfileButton, 8, 1, 1, 1);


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
        optionsListLabel->setText(QString());
        optionsLabel->setText(QCoreApplication::translate("ProfileManager", "Options:", nullptr));
        filenameTextLabel->setText(QString());
        filenameLabel->setText(QCoreApplication::translate("ProfileManager", "Log-File:", nullptr));
        pushButton->setText(QCoreApplication::translate("ProfileManager", "erase Profile", nullptr));
        profileLabel->setText(QCoreApplication::translate("ProfileManager", "Profile:", nullptr));
        targetsLabel->setText(QCoreApplication::translate("ProfileManager", "Targets:", nullptr));
        targetsListLabel->setText(QString());
        editProfileButton->setText(QCoreApplication::translate("ProfileManager", "edit Profile", nullptr));
        addProfileButton->setText(QCoreApplication::translate("ProfileManager", "add Profile", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ProfileManager: public Ui_ProfileManager {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROFILEMANAGER_H
