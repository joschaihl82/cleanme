/********************************************************************************
** Form generated from reading UI file 'remote_widget.ui'
**
** Created by: Qt User Interface Compiler version 5.15.18
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_REMOTE_WIDGET_H
#define UI_REMOTE_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSplitter>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QTreeView>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_RemoteWidget
{
public:
    QAction *refresh;
    QAction *mount;
    QAction *stream;
    QAction *mkdir;
    QAction *rename;
    QAction *purge;
    QAction *upload;
    QAction *download;
    QAction *getSize;
    QAction *getTree;
    QAction *export_;
    QAction *move;
    QAction *shared;
    QAction *link;
    QHBoxLayout *horizontalLayout;
    QSplitter *splitter;
    QWidget *layout;
    QVBoxLayout *verticalLayout;
    QWidget *buttons;
    QHBoxLayout *horizontalLayout_2;
    QToolButton *buttonRefresh;
    QToolButton *buttonMkdir;
    QToolButton *buttonRename;
    QToolButton *buttonMove;
    QToolButton *buttonPurge;
    QToolButton *buttonMount;
    QToolButton *buttonStream;
    QToolButton *buttonUpload;
    QToolButton *buttonDownload;
    QToolButton *buttonSize;
    QToolButton *buttonTree;
    QToolButton *buttonLink;
    QToolButton *buttonExport;
    QSpacerItem *horizontalSpacer;
    QCheckBox *checkBoxShared;
    QSpacerItem *spacer;
    QLineEdit *path;
    QTreeView *tree;

    void setupUi(QWidget *RemoteWidget)
    {
        if (RemoteWidget->objectName().isEmpty())
            RemoteWidget->setObjectName(QString::fromUtf8("RemoteWidget"));
        RemoteWidget->resize(912, 552);
        refresh = new QAction(RemoteWidget);
        refresh->setObjectName(QString::fromUtf8("refresh"));
        mount = new QAction(RemoteWidget);
        mount->setObjectName(QString::fromUtf8("mount"));
        stream = new QAction(RemoteWidget);
        stream->setObjectName(QString::fromUtf8("stream"));
        mkdir = new QAction(RemoteWidget);
        mkdir->setObjectName(QString::fromUtf8("mkdir"));
        rename = new QAction(RemoteWidget);
        rename->setObjectName(QString::fromUtf8("rename"));
        purge = new QAction(RemoteWidget);
        purge->setObjectName(QString::fromUtf8("purge"));
        upload = new QAction(RemoteWidget);
        upload->setObjectName(QString::fromUtf8("upload"));
        download = new QAction(RemoteWidget);
        download->setObjectName(QString::fromUtf8("download"));
        getSize = new QAction(RemoteWidget);
        getSize->setObjectName(QString::fromUtf8("getSize"));
        getTree = new QAction(RemoteWidget);
        getTree->setObjectName(QString::fromUtf8("getTree"));
        export_ = new QAction(RemoteWidget);
        export_->setObjectName(QString::fromUtf8("export_"));
        move = new QAction(RemoteWidget);
        move->setObjectName(QString::fromUtf8("move"));
        shared = new QAction(RemoteWidget);
        shared->setObjectName(QString::fromUtf8("shared"));
        link = new QAction(RemoteWidget);
        link->setObjectName(QString::fromUtf8("link"));
        horizontalLayout = new QHBoxLayout(RemoteWidget);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        splitter = new QSplitter(RemoteWidget);
        splitter->setObjectName(QString::fromUtf8("splitter"));
        splitter->setOrientation(Qt::Horizontal);
        splitter->setChildrenCollapsible(false);
        layout = new QWidget(splitter);
        layout->setObjectName(QString::fromUtf8("layout"));
        verticalLayout = new QVBoxLayout(layout);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        buttons = new QWidget(layout);
        buttons->setObjectName(QString::fromUtf8("buttons"));
        horizontalLayout_2 = new QHBoxLayout(buttons);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(0, 0, 0, 0);
        buttonRefresh = new QToolButton(buttons);
        buttonRefresh->setObjectName(QString::fromUtf8("buttonRefresh"));
        buttonRefresh->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonRefresh);

        buttonMkdir = new QToolButton(buttons);
        buttonMkdir->setObjectName(QString::fromUtf8("buttonMkdir"));
        buttonMkdir->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonMkdir);

        buttonRename = new QToolButton(buttons);
        buttonRename->setObjectName(QString::fromUtf8("buttonRename"));
        buttonRename->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonRename);

        buttonMove = new QToolButton(buttons);
        buttonMove->setObjectName(QString::fromUtf8("buttonMove"));
        buttonMove->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonMove);

        buttonPurge = new QToolButton(buttons);
        buttonPurge->setObjectName(QString::fromUtf8("buttonPurge"));
        buttonPurge->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonPurge);

        buttonMount = new QToolButton(buttons);
        buttonMount->setObjectName(QString::fromUtf8("buttonMount"));
        buttonMount->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonMount);

        buttonStream = new QToolButton(buttons);
        buttonStream->setObjectName(QString::fromUtf8("buttonStream"));
        buttonStream->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonStream);

        buttonUpload = new QToolButton(buttons);
        buttonUpload->setObjectName(QString::fromUtf8("buttonUpload"));
        buttonUpload->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonUpload);

        buttonDownload = new QToolButton(buttons);
        buttonDownload->setObjectName(QString::fromUtf8("buttonDownload"));
        buttonDownload->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonDownload);

        buttonSize = new QToolButton(buttons);
        buttonSize->setObjectName(QString::fromUtf8("buttonSize"));
        buttonSize->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonSize);

        buttonTree = new QToolButton(buttons);
        buttonTree->setObjectName(QString::fromUtf8("buttonTree"));
        buttonTree->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonTree);

        buttonLink = new QToolButton(buttons);
        buttonLink->setObjectName(QString::fromUtf8("buttonLink"));
        buttonLink->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonLink);

        buttonExport = new QToolButton(buttons);
        buttonExport->setObjectName(QString::fromUtf8("buttonExport"));
        buttonExport->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

        horizontalLayout_2->addWidget(buttonExport);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer);

        checkBoxShared = new QCheckBox(buttons);
        checkBoxShared->setObjectName(QString::fromUtf8("checkBoxShared"));

        horizontalLayout_2->addWidget(checkBoxShared);

        spacer = new QSpacerItem(10, 20, QSizePolicy::Minimum, QSizePolicy::Minimum);

        horizontalLayout_2->addItem(spacer);


        verticalLayout->addWidget(buttons);

        path = new QLineEdit(layout);
        path->setObjectName(QString::fromUtf8("path"));
        path->setReadOnly(true);

        verticalLayout->addWidget(path);

        tree = new QTreeView(layout);
        tree->setObjectName(QString::fromUtf8("tree"));
        tree->setContextMenuPolicy(Qt::CustomContextMenu);
        tree->setAcceptDrops(true);
        tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tree->setDragDropOverwriteMode(true);
        tree->setDefaultDropAction(Qt::CopyAction);
        tree->setSelectionMode(QAbstractItemView::SingleSelection);
        tree->setSelectionBehavior(QAbstractItemView::SelectRows);
        tree->setUniformRowHeights(true);
        tree->setSortingEnabled(true);
        tree->header()->setStretchLastSection(false);

        verticalLayout->addWidget(tree);

        splitter->addWidget(layout);

        horizontalLayout->addWidget(splitter);

        QWidget::setTabOrder(buttonRefresh, buttonMkdir);
        QWidget::setTabOrder(buttonMkdir, buttonRename);
        QWidget::setTabOrder(buttonRename, buttonPurge);
        QWidget::setTabOrder(buttonPurge, buttonMount);
        QWidget::setTabOrder(buttonMount, buttonStream);
        QWidget::setTabOrder(buttonStream, buttonUpload);
        QWidget::setTabOrder(buttonUpload, buttonDownload);
        QWidget::setTabOrder(buttonDownload, buttonSize);
        QWidget::setTabOrder(buttonSize, buttonTree);
        QWidget::setTabOrder(buttonTree, path);
        QWidget::setTabOrder(path, tree);

        retranslateUi(RemoteWidget);

        QMetaObject::connectSlotsByName(RemoteWidget);
    } // setupUi

    void retranslateUi(QWidget *RemoteWidget)
    {
        RemoteWidget->setWindowTitle(QCoreApplication::translate("RemoteWidget", "Form", nullptr));
        refresh->setText(QCoreApplication::translate("RemoteWidget", "&Refresh", nullptr));
#if QT_CONFIG(shortcut)
        refresh->setShortcut(QCoreApplication::translate("RemoteWidget", "F5", nullptr));
#endif // QT_CONFIG(shortcut)
        mount->setText(QCoreApplication::translate("RemoteWidget", "&Mount", nullptr));
#if QT_CONFIG(tooltip)
        mount->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone mount", nullptr));
#endif // QT_CONFIG(tooltip)
        stream->setText(QCoreApplication::translate("RemoteWidget", "&Stream", nullptr));
        mkdir->setText(QCoreApplication::translate("RemoteWidget", "&New Folder", nullptr));
#if QT_CONFIG(tooltip)
        mkdir->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone mkdir", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        mkdir->setShortcut(QCoreApplication::translate("RemoteWidget", "F7", nullptr));
#endif // QT_CONFIG(shortcut)
        rename->setText(QCoreApplication::translate("RemoteWidget", "R&ename", nullptr));
#if QT_CONFIG(tooltip)
        rename->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone moveto", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        rename->setShortcut(QCoreApplication::translate("RemoteWidget", "F2", nullptr));
#endif // QT_CONFIG(shortcut)
        purge->setText(QCoreApplication::translate("RemoteWidget", "De&lete", nullptr));
#if QT_CONFIG(tooltip)
        purge->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone purge|delete", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        purge->setShortcut(QCoreApplication::translate("RemoteWidget", "Del", nullptr));
#endif // QT_CONFIG(shortcut)
        upload->setText(QCoreApplication::translate("RemoteWidget", "&Upload", nullptr));
        download->setText(QCoreApplication::translate("RemoteWidget", "&Download", nullptr));
        getSize->setText(QCoreApplication::translate("RemoteWidget", "&Get Size", nullptr));
#if QT_CONFIG(tooltip)
        getSize->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone size", nullptr));
#endif // QT_CONFIG(tooltip)
        getTree->setText(QCoreApplication::translate("RemoteWidget", "DirTree", nullptr));
#if QT_CONFIG(tooltip)
        getTree->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone tree", nullptr));
#endif // QT_CONFIG(tooltip)
        export_->setText(QCoreApplication::translate("RemoteWidget", "E&xport", nullptr));
#if QT_CONFIG(tooltip)
        export_->setToolTip(QCoreApplication::translate("RemoteWidget", "Export files list", nullptr));
#endif // QT_CONFIG(tooltip)
        move->setText(QCoreApplication::translate("RemoteWidget", "M&ove", nullptr));
#if QT_CONFIG(tooltip)
        move->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone move", nullptr));
#endif // QT_CONFIG(tooltip)
        shared->setText(QCoreApplication::translate("RemoteWidget", "Shared", nullptr));
        link->setText(QCoreApplication::translate("RemoteWidget", "Public Link", nullptr));
#if QT_CONFIG(tooltip)
        link->setToolTip(QCoreApplication::translate("RemoteWidget", "rclone link", nullptr));
#endif // QT_CONFIG(tooltip)
        buttonRefresh->setText(QCoreApplication::translate("RemoteWidget", "&Refresh", nullptr));
        buttonMkdir->setText(QCoreApplication::translate("RemoteWidget", "&New Folder", nullptr));
        buttonRename->setText(QCoreApplication::translate("RemoteWidget", "R&ename", nullptr));
        buttonMove->setText(QCoreApplication::translate("RemoteWidget", "M&ove", nullptr));
        buttonPurge->setText(QCoreApplication::translate("RemoteWidget", "De&lete", nullptr));
        buttonMount->setText(QCoreApplication::translate("RemoteWidget", "&Mount", nullptr));
        buttonStream->setText(QCoreApplication::translate("RemoteWidget", "&Stream", nullptr));
        buttonUpload->setText(QCoreApplication::translate("RemoteWidget", "&Upload...", nullptr));
        buttonDownload->setText(QCoreApplication::translate("RemoteWidget", "&Download...", nullptr));
        buttonSize->setText(QCoreApplication::translate("RemoteWidget", "&Get Size...", nullptr));
        buttonTree->setText(QCoreApplication::translate("RemoteWidget", "&Tree", nullptr));
        buttonLink->setText(QCoreApplication::translate("RemoteWidget", "&Link", nullptr));
        buttonExport->setText(QCoreApplication::translate("RemoteWidget", "E&xport...", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxShared->setToolTip(QCoreApplication::translate("RemoteWidget", "Shared with Me (Google Drive)", nullptr));
#endif // QT_CONFIG(tooltip)
        checkBoxShared->setText(QCoreApplication::translate("RemoteWidget", "Shared", nullptr));
    } // retranslateUi

};

namespace Ui {
    class RemoteWidget: public Ui_RemoteWidget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_REMOTE_WIDGET_H
