/********************************************************************************
** Form generated from reading UI file 'channelsettings.ui'
**
** Created by: Qt User Interface Compiler version 5.15.17
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CHANNELSETTINGS_H
#define UI_CHANNELSETTINGS_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_ChannelSettings
{
public:
    QVBoxLayout *verticalLayout;
    QHBoxLayout *channelLayout;
    QLabel *channelName;
    QSpacerItem *horizontalSpacer;
    QHBoxLayout *inputLayout;
    QLabel *inputLabel;
    QComboBox *inputBox;
    QHBoxLayout *filterLayout;
    QLabel *filterLabel;
    QComboBox *filterBox;
    QHBoxLayout *wrapLayout;
    QLabel *wrapLabel;
    QComboBox *wrapBox;

    void setupUi(QWidget *ChannelSettings)
    {
        if (ChannelSettings->objectName().isEmpty())
            ChannelSettings->setObjectName(QString::fromUtf8("ChannelSettings"));
        ChannelSettings->resize(400, 300);
        verticalLayout = new QVBoxLayout(ChannelSettings);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        channelLayout = new QHBoxLayout();
        channelLayout->setObjectName(QString::fromUtf8("channelLayout"));
        channelName = new QLabel(ChannelSettings);
        channelName->setObjectName(QString::fromUtf8("channelName"));

        channelLayout->addWidget(channelName);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        channelLayout->addItem(horizontalSpacer);


        verticalLayout->addLayout(channelLayout);

        inputLayout = new QHBoxLayout();
        inputLayout->setObjectName(QString::fromUtf8("inputLayout"));
        inputLabel = new QLabel(ChannelSettings);
        inputLabel->setObjectName(QString::fromUtf8("inputLabel"));

        inputLayout->addWidget(inputLabel);

        inputBox = new QComboBox(ChannelSettings);
        inputBox->setObjectName(QString::fromUtf8("inputBox"));

        inputLayout->addWidget(inputBox);


        verticalLayout->addLayout(inputLayout);

        filterLayout = new QHBoxLayout();
        filterLayout->setObjectName(QString::fromUtf8("filterLayout"));
        filterLabel = new QLabel(ChannelSettings);
        filterLabel->setObjectName(QString::fromUtf8("filterLabel"));

        filterLayout->addWidget(filterLabel);

        filterBox = new QComboBox(ChannelSettings);
        filterBox->setObjectName(QString::fromUtf8("filterBox"));

        filterLayout->addWidget(filterBox);


        verticalLayout->addLayout(filterLayout);

        wrapLayout = new QHBoxLayout();
        wrapLayout->setObjectName(QString::fromUtf8("wrapLayout"));
        wrapLabel = new QLabel(ChannelSettings);
        wrapLabel->setObjectName(QString::fromUtf8("wrapLabel"));

        wrapLayout->addWidget(wrapLabel);

        wrapBox = new QComboBox(ChannelSettings);
        wrapBox->setObjectName(QString::fromUtf8("wrapBox"));

        wrapLayout->addWidget(wrapBox);


        verticalLayout->addLayout(wrapLayout);


        retranslateUi(ChannelSettings);

        QMetaObject::connectSlotsByName(ChannelSettings);
    } // setupUi

    void retranslateUi(QWidget *ChannelSettings)
    {
        ChannelSettings->setWindowTitle(QCoreApplication::translate("ChannelSettings", "Form", nullptr));
        channelName->setText(QCoreApplication::translate("ChannelSettings", "Channel name", nullptr));
        inputLabel->setText(QCoreApplication::translate("ChannelSettings", "Input", nullptr));
        filterLabel->setText(QCoreApplication::translate("ChannelSettings", "Filter", nullptr));
        wrapLabel->setText(QCoreApplication::translate("ChannelSettings", "Wrap", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ChannelSettings: public Ui_ChannelSettings {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CHANNELSETTINGS_H
