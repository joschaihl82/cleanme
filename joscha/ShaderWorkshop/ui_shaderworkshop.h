/********************************************************************************
** Form generated from reading UI file 'shaderworkshop.ui'
**
** Created by: Qt User Interface Compiler version 5.15.17
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SHADERWORKSHOP_H
#define UI_SHADERWORKSHOP_H

#include <QtCore/QVariant>
#include <QtWidgets/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "renderer.h"

QT_BEGIN_NAMESPACE

class Ui_ShaderWorkshop
{
public:
    QAction *actionRecompile_Shader;
    QAction *actionOpen;
    QAction *actionSave;
    QAction *actionAbout;
    QGridLayout *gridLayout;
    QSplitter *splitter;
    Renderer *openGLWidget;
    QWidget *layoutWidget;
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout;
    QComboBox *comboBox;
    QSpacerItem *horizontalSpacer;
    QTabWidget *tabWidget;

    void setupUi(QWidget *ShaderWorkshop)
    {
        if (ShaderWorkshop->objectName().isEmpty())
            ShaderWorkshop->setObjectName(QString::fromUtf8("ShaderWorkshop"));
        ShaderWorkshop->resize(1280, 800);
        actionRecompile_Shader = new QAction(ShaderWorkshop);
        actionRecompile_Shader->setObjectName(QString::fromUtf8("actionRecompile_Shader"));
        actionOpen = new QAction(ShaderWorkshop);
        actionOpen->setObjectName(QString::fromUtf8("actionOpen"));
        actionSave = new QAction(ShaderWorkshop);
        actionSave->setObjectName(QString::fromUtf8("actionSave"));
        actionAbout = new QAction(ShaderWorkshop);
        actionAbout->setObjectName(QString::fromUtf8("actionAbout"));
        gridLayout = new QGridLayout(ShaderWorkshop);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        splitter = new QSplitter(ShaderWorkshop);
        splitter->setObjectName(QString::fromUtf8("splitter"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(splitter->sizePolicy().hasHeightForWidth());
        splitter->setSizePolicy(sizePolicy);
        splitter->setMidLineWidth(4);
        splitter->setOrientation(Qt::Horizontal);
        openGLWidget = new Renderer(splitter);
        openGLWidget->setObjectName(QString::fromUtf8("openGLWidget"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(1);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(openGLWidget->sizePolicy().hasHeightForWidth());
        openGLWidget->setSizePolicy(sizePolicy1);
        splitter->addWidget(openGLWidget);
        layoutWidget = new QWidget(splitter);
        layoutWidget->setObjectName(QString::fromUtf8("layoutWidget"));
        verticalLayout = new QVBoxLayout(layoutWidget);
        verticalLayout->setSpacing(6);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setSizeConstraint(QLayout::SetNoConstraint);
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(6);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        comboBox = new QComboBox(layoutWidget);
        comboBox->setObjectName(QString::fromUtf8("comboBox"));
        QSizePolicy sizePolicy2(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(comboBox->sizePolicy().hasHeightForWidth());
        comboBox->setSizePolicy(sizePolicy2);

        horizontalLayout->addWidget(comboBox);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        verticalLayout->addLayout(horizontalLayout);

        tabWidget = new QTabWidget(layoutWidget);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        QSizePolicy sizePolicy3(QSizePolicy::MinimumExpanding, QSizePolicy::MinimumExpanding);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(1);
        sizePolicy3.setHeightForWidth(tabWidget->sizePolicy().hasHeightForWidth());
        tabWidget->setSizePolicy(sizePolicy3);

        verticalLayout->addWidget(tabWidget);

        splitter->addWidget(layoutWidget);

        gridLayout->addWidget(splitter, 0, 0, 1, 1);


        retranslateUi(ShaderWorkshop);

        QMetaObject::connectSlotsByName(ShaderWorkshop);
    } // setupUi

    void retranslateUi(QWidget *ShaderWorkshop)
    {
        ShaderWorkshop->setWindowTitle(QCoreApplication::translate("ShaderWorkshop", "ShaderWorkshop", nullptr));
        actionRecompile_Shader->setText(QCoreApplication::translate("ShaderWorkshop", "Recompile Shader", nullptr));
#if QT_CONFIG(tooltip)
        actionRecompile_Shader->setToolTip(QCoreApplication::translate("ShaderWorkshop", "Recompile shader on currently active page", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionRecompile_Shader->setShortcut(QCoreApplication::translate("ShaderWorkshop", "Ctrl+R", nullptr));
#endif // QT_CONFIG(shortcut)
        actionOpen->setText(QCoreApplication::translate("ShaderWorkshop", "Open Shader...", nullptr));
#if QT_CONFIG(tooltip)
        actionOpen->setToolTip(QCoreApplication::translate("ShaderWorkshop", "Open GLSL Fragment Shader", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionOpen->setShortcut(QCoreApplication::translate("ShaderWorkshop", "Ctrl+O", nullptr));
#endif // QT_CONFIG(shortcut)
        actionSave->setText(QCoreApplication::translate("ShaderWorkshop", "Save Shader...", nullptr));
#if QT_CONFIG(tooltip)
        actionSave->setToolTip(QCoreApplication::translate("ShaderWorkshop", "Save current active page shader", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionSave->setShortcut(QCoreApplication::translate("ShaderWorkshop", "Ctrl+S", nullptr));
#endif // QT_CONFIG(shortcut)
        actionAbout->setText(QCoreApplication::translate("ShaderWorkshop", "About", nullptr));
#if QT_CONFIG(tooltip)
        actionAbout->setToolTip(QCoreApplication::translate("ShaderWorkshop", "Show application info", nullptr));
#endif // QT_CONFIG(tooltip)
    } // retranslateUi

};

namespace Ui {
    class ShaderWorkshop: public Ui_ShaderWorkshop {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SHADERWORKSHOP_H
