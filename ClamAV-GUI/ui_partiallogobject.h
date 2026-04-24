/********************************************************************************
** Form generated from reading UI file 'partiallogobject.ui'
**
** Created by: Qt User Interface Compiler version 5.15.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PARTIALLOGOBJECT_H
#define UI_PARTIALLOGOBJECT_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_partialLogObject
{
public:
    QVBoxLayout *verticalLayout;
    QFrame *logFrame;
    QGridLayout *gridLayout_2;
    QPlainTextEdit *logPlainText;
    QGridLayout *gridLayout;
    QLineEdit *searchTextLineEdit;
    QPushButton *searchButton;
    QPushButton *clearLineEditButton;
    QHBoxLayout *horizontalLayout;
    QPushButton *engineVersionLabel;
    QPushButton *scannedDirectoriesLabel;
    QPushButton *scannedFilesLabel;
    QPushButton *totalErrorsLabel;
    QPushButton *infectedFilesLabel;

    void setupUi(QWidget *partialLogObject)
    {
        if (partialLogObject->objectName().isEmpty())
            partialLogObject->setObjectName(QString::fromUtf8("partialLogObject"));
        partialLogObject->resize(664, 386);
        verticalLayout = new QVBoxLayout(partialLogObject);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        logFrame = new QFrame(partialLogObject);
        logFrame->setObjectName(QString::fromUtf8("logFrame"));
        logFrame->setFrameShape(QFrame::StyledPanel);
        logFrame->setFrameShadow(QFrame::Raised);
        gridLayout_2 = new QGridLayout(logFrame);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        logPlainText = new QPlainTextEdit(logFrame);
        logPlainText->setObjectName(QString::fromUtf8("logPlainText"));
        logPlainText->setStyleSheet(QString::fromUtf8(""));
        logPlainText->setReadOnly(true);

        gridLayout_2->addWidget(logPlainText, 0, 0, 1, 1);

        gridLayout = new QGridLayout();
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setHorizontalSpacing(0);
        searchTextLineEdit = new QLineEdit(logFrame);
        searchTextLineEdit->setObjectName(QString::fromUtf8("searchTextLineEdit"));

        gridLayout->addWidget(searchTextLineEdit, 0, 0, 1, 1);

        searchButton = new QPushButton(logFrame);
        searchButton->setObjectName(QString::fromUtf8("searchButton"));

        gridLayout->addWidget(searchButton, 0, 2, 1, 1);

        clearLineEditButton = new QPushButton(logFrame);
        clearLineEditButton->setObjectName(QString::fromUtf8("clearLineEditButton"));
        clearLineEditButton->setAutoFillBackground(false);
        clearLineEditButton->setStyleSheet(QString::fromUtf8("background:white"));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/icons/icons/editclear.png"), QSize(), QIcon::Normal, QIcon::Off);
        clearLineEditButton->setIcon(icon);
        clearLineEditButton->setFlat(true);

        gridLayout->addWidget(clearLineEditButton, 0, 1, 1, 1);


        gridLayout_2->addLayout(gridLayout, 1, 0, 1, 1);


        verticalLayout->addWidget(logFrame);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        engineVersionLabel = new QPushButton(partialLogObject);
        engineVersionLabel->setObjectName(QString::fromUtf8("engineVersionLabel"));
        engineVersionLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        engineVersionLabel->setFlat(true);

        horizontalLayout->addWidget(engineVersionLabel);

        scannedDirectoriesLabel = new QPushButton(partialLogObject);
        scannedDirectoriesLabel->setObjectName(QString::fromUtf8("scannedDirectoriesLabel"));
        scannedDirectoriesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        scannedDirectoriesLabel->setFlat(true);

        horizontalLayout->addWidget(scannedDirectoriesLabel);

        scannedFilesLabel = new QPushButton(partialLogObject);
        scannedFilesLabel->setObjectName(QString::fromUtf8("scannedFilesLabel"));
        scannedFilesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        scannedFilesLabel->setFlat(true);

        horizontalLayout->addWidget(scannedFilesLabel);

        totalErrorsLabel = new QPushButton(partialLogObject);
        totalErrorsLabel->setObjectName(QString::fromUtf8("totalErrorsLabel"));
        totalErrorsLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        totalErrorsLabel->setFlat(true);

        horizontalLayout->addWidget(totalErrorsLabel);

        infectedFilesLabel = new QPushButton(partialLogObject);
        infectedFilesLabel->setObjectName(QString::fromUtf8("infectedFilesLabel"));
        infectedFilesLabel->setAutoFillBackground(false);
        infectedFilesLabel->setStyleSheet(QString::fromUtf8("background:#b0b0b0;padding:5px;"));
        infectedFilesLabel->setFlat(true);

        horizontalLayout->addWidget(infectedFilesLabel);


        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(partialLogObject);
        QObject::connect(searchButton, SIGNAL(clicked()), partialLogObject, SLOT(slot_searchButtonClicked()));
        QObject::connect(searchTextLineEdit, SIGNAL(textChanged(QString)), partialLogObject, SLOT(slot_searchLineEditChanged()));
        QObject::connect(searchTextLineEdit, SIGNAL(returnPressed()), partialLogObject, SLOT(slot_searchButtonClicked()));
        QObject::connect(clearLineEditButton, SIGNAL(clicked()), partialLogObject, SLOT(slot_clearLineEditButtonClicked()));
        QObject::connect(totalErrorsLabel, SIGNAL(clicked()), partialLogObject, SLOT(slot_totalErrorButtonClicked()));
        QObject::connect(infectedFilesLabel, SIGNAL(clicked()), partialLogObject, SLOT(slot_infectedFilesButtonClicked()));

        QMetaObject::connectSlotsByName(partialLogObject);
    } // setupUi

    void retranslateUi(QWidget *partialLogObject)
    {
        partialLogObject->setWindowTitle(QCoreApplication::translate("partialLogObject", "Dialog", nullptr));
        searchButton->setText(QCoreApplication::translate("partialLogObject", "search", nullptr));
        clearLineEditButton->setText(QString());
        engineVersionLabel->setText(QCoreApplication::translate("partialLogObject", "Engine Version:", nullptr));
        scannedDirectoriesLabel->setText(QCoreApplication::translate("partialLogObject", "Scanned Directories:", nullptr));
        scannedFilesLabel->setText(QCoreApplication::translate("partialLogObject", "Scanned Files:", nullptr));
#if QT_CONFIG(tooltip)
        totalErrorsLabel->setToolTip(QCoreApplication::translate("partialLogObject", "Click me to get to the error lines!", nullptr));
#endif // QT_CONFIG(tooltip)
        totalErrorsLabel->setText(QCoreApplication::translate("partialLogObject", "Total Errors:", nullptr));
#if QT_CONFIG(tooltip)
        infectedFilesLabel->setToolTip(QCoreApplication::translate("partialLogObject", "Click me to get to the infected files!", nullptr));
#endif // QT_CONFIG(tooltip)
        infectedFilesLabel->setText(QCoreApplication::translate("partialLogObject", "Infected Files: ", nullptr));
    } // retranslateUi

};

namespace Ui {
    class partialLogObject: public Ui_partialLogObject {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PARTIALLOGOBJECT_H
