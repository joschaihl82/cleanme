/********************************************************************************
** Form generated from reading UI file 'editorpage.ui'
**
** Created by: Qt User Interface Compiler version 5.15.17
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_EDITORPAGE_H
#define UI_EDITORPAGE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "codeeditor.h"

QT_BEGIN_NAMESPACE

class Ui_EditorPage
{
public:
    QVBoxLayout *verticalLayout;
    QSplitter *splitter;
    CodeEditor *plainTextEdit;
    QListWidget *listWidget;
    QGridLayout *gridLayout;

    void setupUi(QWidget *EditorPage)
    {
        if (EditorPage->objectName().isEmpty())
            EditorPage->setObjectName(QString::fromUtf8("EditorPage"));
        EditorPage->resize(640, 300);
        QSizePolicy sizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(EditorPage->sizePolicy().hasHeightForWidth());
        EditorPage->setSizePolicy(sizePolicy);
        EditorPage->setMinimumSize(QSize(640, 0));
        verticalLayout = new QVBoxLayout(EditorPage);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        splitter = new QSplitter(EditorPage);
        splitter->setObjectName(QString::fromUtf8("splitter"));
        QSizePolicy sizePolicy1(QSizePolicy::Expanding, QSizePolicy::Expanding);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(splitter->sizePolicy().hasHeightForWidth());
        splitter->setSizePolicy(sizePolicy1);
        splitter->setOrientation(Qt::Vertical);
        plainTextEdit = new CodeEditor(splitter);
        plainTextEdit->setObjectName(QString::fromUtf8("plainTextEdit"));
        QFont font;
        font.setFamily(QString::fromUtf8("Courier New"));
        font.setKerning(false);
        plainTextEdit->setFont(font);
        splitter->addWidget(plainTextEdit);
        listWidget = new QListWidget(splitter);
        listWidget->setObjectName(QString::fromUtf8("listWidget"));
        QFont font1;
        font1.setFamily(QString::fromUtf8("Courier New"));
        listWidget->setFont(font1);
        splitter->addWidget(listWidget);

        verticalLayout->addWidget(splitter);

        gridLayout = new QGridLayout();
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));

        verticalLayout->addLayout(gridLayout);


        retranslateUi(EditorPage);

        QMetaObject::connectSlotsByName(EditorPage);
    } // setupUi

    void retranslateUi(QWidget *EditorPage)
    {
        EditorPage->setWindowTitle(QCoreApplication::translate("EditorPage", "Form", nullptr));
    } // retranslateUi

};

namespace Ui {
    class EditorPage: public Ui_EditorPage {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_EDITORPAGE_H
