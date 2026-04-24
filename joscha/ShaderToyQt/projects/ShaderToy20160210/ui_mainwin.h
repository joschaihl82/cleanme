/********************************************************************************
** Form generated from reading UI file 'mainwin.ui'
**
** Created by: Qt User Interface Compiler version 5.15.17
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWIN_H
#define UI_MAINWIN_H

#include <QtCore/QLocale>
#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLCDNumber>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QWidget>
#include "oglwgt.h"

QT_BEGIN_NAMESPACE

class Ui_MainWin
{
public:
    QGridLayout *gridLayout_2;
    QPushButton *pushButton;
    OGLWgt *widget;
    QGridLayout *gridLayout;
    QLCDNumber *lcdNumber;
    QPushButton *pushButton_3;
    QPushButton *pushButton_2;
    QPlainTextEdit *plainTextEdit;

    void setupUi(QWidget *MainWin)
    {
        if (MainWin->objectName().isEmpty())
            MainWin->setObjectName(QString::fromUtf8("MainWin"));
        MainWin->resize(1060, 463);
        gridLayout_2 = new QGridLayout(MainWin);
        gridLayout_2->setSpacing(6);
        gridLayout_2->setContentsMargins(11, 11, 11, 11);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        pushButton = new QPushButton(MainWin);
        pushButton->setObjectName(QString::fromUtf8("pushButton"));

        gridLayout_2->addWidget(pushButton, 3, 0, 1, 1);

        widget = new OGLWgt(MainWin);
        widget->setObjectName(QString::fromUtf8("widget"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(widget->sizePolicy().hasHeightForWidth());
        widget->setSizePolicy(sizePolicy);
        widget->setMinimumSize(QSize(640, 400));
        widget->setMaximumSize(QSize(640, 400));
        widget->setBaseSize(QSize(640, 400));
        gridLayout = new QGridLayout(widget);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));

        gridLayout_2->addWidget(widget, 0, 0, 1, 4);

        lcdNumber = new QLCDNumber(MainWin);
        lcdNumber->setObjectName(QString::fromUtf8("lcdNumber"));

        gridLayout_2->addWidget(lcdNumber, 3, 1, 1, 1);

        pushButton_3 = new QPushButton(MainWin);
        pushButton_3->setObjectName(QString::fromUtf8("pushButton_3"));

        gridLayout_2->addWidget(pushButton_3, 3, 2, 1, 1);

        pushButton_2 = new QPushButton(MainWin);
        pushButton_2->setObjectName(QString::fromUtf8("pushButton_2"));

        gridLayout_2->addWidget(pushButton_2, 3, 3, 1, 1);

        plainTextEdit = new QPlainTextEdit(MainWin);
        plainTextEdit->setObjectName(QString::fromUtf8("plainTextEdit"));
        QFont font;
        font.setFamily(QString::fromUtf8("DejaVu Sans Mono"));
        plainTextEdit->setFont(font);
        plainTextEdit->setLocale(QLocale(QLocale::English, QLocale::UnitedStates));
        plainTextEdit->setFrameShadow(QFrame::Sunken);
        plainTextEdit->setTabStopWidth(20);

        gridLayout_2->addWidget(plainTextEdit, 0, 5, 4, 1);


        retranslateUi(MainWin);

        QMetaObject::connectSlotsByName(MainWin);
    } // setupUi

    void retranslateUi(QWidget *MainWin)
    {
        MainWin->setWindowTitle(QCoreApplication::translate("MainWin", "ShaderToy", nullptr));
        pushButton->setText(QCoreApplication::translate("MainWin", "anim", nullptr));
        pushButton_3->setText(QCoreApplication::translate("MainWin", "full screen", nullptr));
        pushButton_2->setText(QCoreApplication::translate("MainWin", "save", nullptr));
        plainTextEdit->setPlainText(QCoreApplication::translate("MainWin", "void \n"
"	mainFrame( in vec4 p_col, in vec2 p_xy ) {\n"
"\n"
"	vec2\n"
"		xy = ( p_xy / iResolution.xy - .5 ) * vec2( iResolution.x, iResolution.y, 1. );\n"
"\n"
"	p_col = vec4( .5 + p_xy, 0., sin( iGlobalTime ), 1. );\n"
"}", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWin: public Ui_MainWin {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWIN_H
