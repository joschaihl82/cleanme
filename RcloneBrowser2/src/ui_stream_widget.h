/********************************************************************************
** Form generated from reading UI file 'stream_widget.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_STREAM_WIDGET_H
#define UI_STREAM_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_StreamWidget
{
public:
    QVBoxLayout *verticalLayout;
    QWidget *widget;
    QHBoxLayout *horizontalLayout;
    QToolButton *showDetails;
    QLabel *info;
    QToolButton *cancel;
    QWidget *details;
    QGridLayout *gridLayout_2;
    QLineEdit *stream;
    QLineEdit *remote;
    QToolButton *showOutput;
    QPlainTextEdit *output;
    QLabel *label_2;
    QLabel *label_1;

    void setupUi(QWidget *StreamWidget)
    {
        if (StreamWidget->objectName().isEmpty())
            StreamWidget->setObjectName(QString::fromUtf8("StreamWidget"));
        StreamWidget->resize(654, 280);
        verticalLayout = new QVBoxLayout(StreamWidget);
        verticalLayout->setSpacing(0);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        widget = new QWidget(StreamWidget);
        widget->setObjectName(QString::fromUtf8("widget"));
        horizontalLayout = new QHBoxLayout(widget);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        showDetails = new QToolButton(widget);
        showDetails->setObjectName(QString::fromUtf8("showDetails"));
        showDetails->setCheckable(true);
        showDetails->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        showDetails->setArrowType(Qt::RightArrow);

        horizontalLayout->addWidget(showDetails);

        info = new QLabel(widget);
        info->setObjectName(QString::fromUtf8("info"));

        horizontalLayout->addWidget(info);

        cancel = new QToolButton(widget);
        cancel->setObjectName(QString::fromUtf8("cancel"));
        cancel->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));

        horizontalLayout->addWidget(cancel);


        verticalLayout->addWidget(widget);

        details = new QWidget(StreamWidget);
        details->setObjectName(QString::fromUtf8("details"));
        gridLayout_2 = new QGridLayout(details);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        gridLayout_2->setContentsMargins(0, -1, 0, 0);
        stream = new QLineEdit(details);
        stream->setObjectName(QString::fromUtf8("stream"));
        stream->setReadOnly(true);

        gridLayout_2->addWidget(stream, 1, 1, 1, 2);

        remote = new QLineEdit(details);
        remote->setObjectName(QString::fromUtf8("remote"));
        remote->setReadOnly(true);

        gridLayout_2->addWidget(remote, 0, 1, 1, 2);

        showOutput = new QToolButton(details);
        showOutput->setObjectName(QString::fromUtf8("showOutput"));
        showOutput->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));
        showOutput->setCheckable(true);
        showOutput->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        showOutput->setArrowType(Qt::RightArrow);

        gridLayout_2->addWidget(showOutput, 2, 0, 1, 2);

        output = new QPlainTextEdit(details);
        output->setObjectName(QString::fromUtf8("output"));
        output->setLineWrapMode(QPlainTextEdit::NoWrap);
        output->setReadOnly(true);

        gridLayout_2->addWidget(output, 3, 0, 1, 3);

        label_2 = new QLabel(details);
        label_2->setObjectName(QString::fromUtf8("label_2"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(label_2->sizePolicy().hasHeightForWidth());
        label_2->setSizePolicy(sizePolicy);

        gridLayout_2->addWidget(label_2, 1, 0, 1, 1);

        label_1 = new QLabel(details);
        label_1->setObjectName(QString::fromUtf8("label_1"));
        sizePolicy.setHeightForWidth(label_1->sizePolicy().hasHeightForWidth());
        label_1->setSizePolicy(sizePolicy);

        gridLayout_2->addWidget(label_1, 0, 0, 1, 1);


        verticalLayout->addWidget(details);

#if QT_CONFIG(shortcut)
        label_2->setBuddy(stream);
        label_1->setBuddy(remote);
#endif // QT_CONFIG(shortcut)
        QWidget::setTabOrder(showDetails, cancel);
        QWidget::setTabOrder(cancel, remote);
        QWidget::setTabOrder(remote, stream);
        QWidget::setTabOrder(stream, showOutput);
        QWidget::setTabOrder(showOutput, output);

        retranslateUi(StreamWidget);

        QMetaObject::connectSlotsByName(StreamWidget);
    } // setupUi

    void retranslateUi(QWidget *StreamWidget)
    {
        StreamWidget->setWindowTitle(QCoreApplication::translate("StreamWidget", "Form", nullptr));
#if QT_CONFIG(tooltip)
        cancel->setToolTip(QCoreApplication::translate("StreamWidget", "Stop", nullptr));
#endif // QT_CONFIG(tooltip)
        cancel->setText(QString());
        showOutput->setText(QCoreApplication::translate("StreamWidget", "Show Output", nullptr));
        label_2->setText(QCoreApplication::translate("StreamWidget", "Folder:", nullptr));
        label_1->setText(QCoreApplication::translate("StreamWidget", "Remote:", nullptr));
    } // retranslateUi

};

namespace Ui {
    class StreamWidget: public Ui_StreamWidget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_STREAM_WIDGET_H
