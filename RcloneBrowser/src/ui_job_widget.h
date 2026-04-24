/********************************************************************************
** Form generated from reading UI file 'job_widget.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_JOB_WIDGET_H
#define UI_JOB_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_JobWidget
{
public:
    QVBoxLayout *verticalLayout;
    QWidget *widget;
    QHBoxLayout *horizontalLayout;
    QToolButton *showDetails;
    QLabel *info;
    QToolButton *copy;
    QToolButton *cancel;
    QWidget *details;
    QGridLayout *gridLayout_2;
    QSpacerItem *horizontalSpacer;
    QLabel *label_4a;
    QLineEdit *totalsize;
    QLabel *label_4;
    QLineEdit *eta;
    QLabel *label_7;
    QLineEdit *errors;
    QLabel *label_8;
    QLineEdit *checks;
    QLabel *label_6;
    QLineEdit *size;
    QLineEdit *dest;
    QLabel *label_5;
    QLineEdit *source;
    QToolButton *showOutput;
    QLabel *label_2;
    QLabel *label_9;
    QPlainTextEdit *output;
    QLineEdit *elapsed;
    QLabel *label_3;
    QLabel *label;
    QLineEdit *bandwidth;
    QLineEdit *transferred;
    QFormLayout *progress;

    void setupUi(QWidget *JobWidget)
    {
        if (JobWidget->objectName().isEmpty())
            JobWidget->setObjectName(QString::fromUtf8("JobWidget"));
        JobWidget->resize(966, 449);
        verticalLayout = new QVBoxLayout(JobWidget);
        verticalLayout->setSpacing(0);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        widget = new QWidget(JobWidget);
        widget->setObjectName(QString::fromUtf8("widget"));
        horizontalLayout = new QHBoxLayout(widget);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        showDetails = new QToolButton(widget);
        showDetails->setObjectName(QString::fromUtf8("showDetails"));
        showDetails->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));
        showDetails->setCheckable(true);
        showDetails->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        showDetails->setArrowType(Qt::RightArrow);

        horizontalLayout->addWidget(showDetails);

        info = new QLabel(widget);
        info->setObjectName(QString::fromUtf8("info"));

        horizontalLayout->addWidget(info);

        copy = new QToolButton(widget);
        copy->setObjectName(QString::fromUtf8("copy"));
        copy->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));

        horizontalLayout->addWidget(copy);

        cancel = new QToolButton(widget);
        cancel->setObjectName(QString::fromUtf8("cancel"));
        cancel->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));

        horizontalLayout->addWidget(cancel);


        verticalLayout->addWidget(widget);

        details = new QWidget(JobWidget);
        details->setObjectName(QString::fromUtf8("details"));
        gridLayout_2 = new QGridLayout(details);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        gridLayout_2->setContentsMargins(0, -1, 0, 0);
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer, 2, 7, 2, 1);

        label_4a = new QLabel(details);
        label_4a->setObjectName(QString::fromUtf8("label_4a"));

        gridLayout_2->addWidget(label_4a, 3, 0, 1, 1);

        totalsize = new QLineEdit(details);
        totalsize->setObjectName(QString::fromUtf8("totalsize"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(totalsize->sizePolicy().hasHeightForWidth());
        totalsize->setSizePolicy(sizePolicy);
        totalsize->setMinimumSize(QSize(140, 0));
        totalsize->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        totalsize->setReadOnly(true);

        gridLayout_2->addWidget(totalsize, 3, 1, 1, 1);

        label_4 = new QLabel(details);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout_2->addWidget(label_4, 3, 2, 1, 1);

        eta = new QLineEdit(details);
        eta->setObjectName(QString::fromUtf8("eta"));
        sizePolicy.setHeightForWidth(eta->sizePolicy().hasHeightForWidth());
        eta->setSizePolicy(sizePolicy);
        eta->setMinimumSize(QSize(140, 0));
        eta->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        eta->setReadOnly(true);

        gridLayout_2->addWidget(eta, 3, 3, 1, 1);

        label_7 = new QLabel(details);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout_2->addWidget(label_7, 3, 4, 1, 1);

        errors = new QLineEdit(details);
        errors->setObjectName(QString::fromUtf8("errors"));
        sizePolicy.setHeightForWidth(errors->sizePolicy().hasHeightForWidth());
        errors->setSizePolicy(sizePolicy);
        errors->setMinimumSize(QSize(140, 0));
        errors->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        errors->setReadOnly(true);

        gridLayout_2->addWidget(errors, 3, 5, 1, 1);

        label_8 = new QLabel(details);
        label_8->setObjectName(QString::fromUtf8("label_8"));

        gridLayout_2->addWidget(label_8, 3, 6, 1, 1);

        checks = new QLineEdit(details);
        checks->setObjectName(QString::fromUtf8("checks"));
        sizePolicy.setHeightForWidth(checks->sizePolicy().hasHeightForWidth());
        checks->setSizePolicy(sizePolicy);
        checks->setMinimumSize(QSize(200, 0));
        checks->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        checks->setReadOnly(true);

        gridLayout_2->addWidget(checks, 3, 7, 1, 1);

        label_6 = new QLabel(details);
        label_6->setObjectName(QString::fromUtf8("label_6"));

        gridLayout_2->addWidget(label_6, 2, 2, 1, 1);

        size = new QLineEdit(details);
        size->setObjectName(QString::fromUtf8("size"));
        sizePolicy.setHeightForWidth(size->sizePolicy().hasHeightForWidth());
        size->setSizePolicy(sizePolicy);
        size->setMinimumSize(QSize(140, 0));
        size->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        size->setReadOnly(true);

        gridLayout_2->addWidget(size, 2, 1, 1, 1);

        dest = new QLineEdit(details);
        dest->setObjectName(QString::fromUtf8("dest"));
        dest->setReadOnly(true);

        gridLayout_2->addWidget(dest, 1, 1, 1, 7);

        label_5 = new QLabel(details);
        label_5->setObjectName(QString::fromUtf8("label_5"));
        QSizePolicy sizePolicy1(QSizePolicy::Fixed, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(label_5->sizePolicy().hasHeightForWidth());
        label_5->setSizePolicy(sizePolicy1);

        gridLayout_2->addWidget(label_5, 2, 0, 1, 1);

        source = new QLineEdit(details);
        source->setObjectName(QString::fromUtf8("source"));
        source->setReadOnly(true);

        gridLayout_2->addWidget(source, 0, 1, 1, 7);

        showOutput = new QToolButton(details);
        showOutput->setObjectName(QString::fromUtf8("showOutput"));
        showOutput->setStyleSheet(QString::fromUtf8("QToolButton { border: 0 }"));
        showOutput->setCheckable(true);
        showOutput->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        showOutput->setArrowType(Qt::RightArrow);

        gridLayout_2->addWidget(showOutput, 5, 0, 1, 2);

        label_2 = new QLabel(details);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout_2->addWidget(label_2, 2, 4, 1, 1);

        label_9 = new QLabel(details);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout_2->addWidget(label_9, 2, 6, 1, 1);

        output = new QPlainTextEdit(details);
        output->setObjectName(QString::fromUtf8("output"));
        output->setLineWrapMode(QPlainTextEdit::NoWrap);
        output->setReadOnly(true);

        gridLayout_2->addWidget(output, 6, 0, 1, 8);

        elapsed = new QLineEdit(details);
        elapsed->setObjectName(QString::fromUtf8("elapsed"));
        sizePolicy.setHeightForWidth(elapsed->sizePolicy().hasHeightForWidth());
        elapsed->setSizePolicy(sizePolicy);
        elapsed->setMinimumSize(QSize(140, 0));
        elapsed->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        elapsed->setReadOnly(true);

        gridLayout_2->addWidget(elapsed, 2, 3, 1, 1);

        label_3 = new QLabel(details);
        label_3->setObjectName(QString::fromUtf8("label_3"));
        sizePolicy1.setHeightForWidth(label_3->sizePolicy().hasHeightForWidth());
        label_3->setSizePolicy(sizePolicy1);

        gridLayout_2->addWidget(label_3, 0, 0, 1, 1);

        label = new QLabel(details);
        label->setObjectName(QString::fromUtf8("label"));
        sizePolicy1.setHeightForWidth(label->sizePolicy().hasHeightForWidth());
        label->setSizePolicy(sizePolicy1);

        gridLayout_2->addWidget(label, 1, 0, 1, 1);

        bandwidth = new QLineEdit(details);
        bandwidth->setObjectName(QString::fromUtf8("bandwidth"));
        sizePolicy.setHeightForWidth(bandwidth->sizePolicy().hasHeightForWidth());
        bandwidth->setSizePolicy(sizePolicy);
        bandwidth->setMinimumSize(QSize(140, 0));
        bandwidth->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        bandwidth->setReadOnly(true);

        gridLayout_2->addWidget(bandwidth, 2, 5, 1, 1);

        transferred = new QLineEdit(details);
        transferred->setObjectName(QString::fromUtf8("transferred"));
        sizePolicy.setHeightForWidth(transferred->sizePolicy().hasHeightForWidth());
        transferred->setSizePolicy(sizePolicy);
        transferred->setMinimumSize(QSize(200, 0));
        transferred->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        transferred->setReadOnly(true);

        gridLayout_2->addWidget(transferred, 2, 7, 1, 1);

        progress = new QFormLayout();
        progress->setObjectName(QString::fromUtf8("progress"));
        progress->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
        progress->setFormAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignTop);

        gridLayout_2->addLayout(progress, 4, 0, 1, 8);


        verticalLayout->addWidget(details);

#if QT_CONFIG(shortcut)
        label_4a->setBuddy(totalsize);
        label_4->setBuddy(eta);
        label_7->setBuddy(errors);
        label_8->setBuddy(checks);
        label_6->setBuddy(elapsed);
        label_5->setBuddy(size);
        label_2->setBuddy(bandwidth);
        label_9->setBuddy(transferred);
        label_3->setBuddy(source);
        label->setBuddy(dest);
#endif // QT_CONFIG(shortcut)
        QWidget::setTabOrder(showDetails, cancel);
        QWidget::setTabOrder(cancel, source);
        QWidget::setTabOrder(source, dest);
        QWidget::setTabOrder(dest, size);
        QWidget::setTabOrder(size, elapsed);
        QWidget::setTabOrder(elapsed, bandwidth);
        QWidget::setTabOrder(bandwidth, showOutput);
        QWidget::setTabOrder(showOutput, output);

        retranslateUi(JobWidget);

        QMetaObject::connectSlotsByName(JobWidget);
    } // setupUi

    void retranslateUi(QWidget *JobWidget)
    {
        JobWidget->setWindowTitle(QCoreApplication::translate("JobWidget", "Form", nullptr));
#if QT_CONFIG(tooltip)
        copy->setToolTip(QCoreApplication::translate("JobWidget", "Copy command to clipboard", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(tooltip)
        cancel->setToolTip(QCoreApplication::translate("JobWidget", "Cancel", nullptr));
#endif // QT_CONFIG(tooltip)
        label_4a->setText(QCoreApplication::translate("JobWidget", "Total size:", nullptr));
        label_4->setText(QCoreApplication::translate("JobWidget", "Remaining time:", nullptr));
        label_7->setText(QCoreApplication::translate("JobWidget", "Errors:", nullptr));
        label_8->setText(QCoreApplication::translate("JobWidget", "Checks:", nullptr));
        label_6->setText(QCoreApplication::translate("JobWidget", "Elapsed time:", nullptr));
        label_5->setText(QCoreApplication::translate("JobWidget", "Size:", nullptr));
        showOutput->setText(QCoreApplication::translate("JobWidget", "Show Output", nullptr));
        label_2->setText(QCoreApplication::translate("JobWidget", "Bandwidth:", nullptr));
        label_9->setText(QCoreApplication::translate("JobWidget", "Transfers:", nullptr));
        label_3->setText(QCoreApplication::translate("JobWidget", "Source:", nullptr));
        label->setText(QCoreApplication::translate("JobWidget", "Destination:", nullptr));
    } // retranslateUi

};

namespace Ui {
    class JobWidget: public Ui_JobWidget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_JOB_WIDGET_H
