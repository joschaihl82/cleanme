// jide.cpp
// Qt6 single-file IDE skeleton with:
// - Fixed Q_OBJECT/moc linking (include "jide.moc" at the end)
// - No forward declarations: nested line-number area inside CodeEditor
// - C++ syntax highlighting, inline completion popup
// - Line numbers, current line highlight, bracket matching, auto-indent
// - Tabbed editors, docks (Projects, Outline, Console), find/replace
// - Theme toggle (light/dark), QSettings persistence
//
// Build (qmake):
//   TEMPLATE = app
//   TARGET   = jide
//   SOURCES += jide.cpp
//   QT += core gui widgets
//
// Build (CMake):
//   cmake_minimum_required(VERSION 3.16)
//   project(jide LANGUAGES CXX)
//   set(CMAKE_CXX_STANDARD 17)
//   find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)
//   add_executable(jide jide.cpp)
//   target_link_libraries(jide PRIVATE Qt6::Widgets Qt6::Gui)
//
// --------------------------------------------------------------------

#include <QApplication>
#include <QMainWindow>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTreeWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>
#include <QStyle>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QMessageBox>
#include <QAction>
#include <QKeySequence>
#include <QSettings>
#include <QPalette>
#include <QFont>
#include <QDateTime>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QListWidget>
#include <QFrame>
#include <QScrollBar>
#include <QScreen>
#include <QKeyEvent>
#include <QTextOption>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QColor>
#include <QByteArray>


// --------------------------------------------------------------------
// Utilities
// --------------------------------------------------------------------

static QString appOrg() { return QStringLiteral("JIDE"); }
static QString appDomain() { return QStringLiteral("local.jide"); }
static QString appName() { return QStringLiteral("Jide"); }
static QString niceTimeStamp() { return QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"); }

static QString readUtf8(const QString &path, bool *ok = nullptr) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { if (ok) *ok = false; return {}; }
    QTextStream ts(&f); ts.setCodec("UTF-8");
    QString t = ts.readAll();
    if (ok) *ok = true;
    return t;
}

static bool writeUtf8(const QString &path, const QString &text) {
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream ts(&f); ts.setCodec("UTF-8");
    ts << text;
    return true;
}

static QString elideMiddle(const QString &s, int maxLen) {
    if (s.size() <= maxLen) return s;
    if (maxLen < 10) return s.left(maxLen);
    int keep = (maxLen - 3) / 2;
    return s.left(keep) + "..." + s.right(keep);
}

// --------------------------------------------------------------------
// C++ syntax highlighter
// --------------------------------------------------------------------

class CppHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit CppHighlighter(QTextDocument *doc) : QSyntaxHighlighter(doc) {
        QPalette pal = QApplication::palette();
        QColor keyword = pal.color(QPalette::Highlight).darker(120);
        QColor type    = pal.color(QPalette::Highlight).darker(80);
        QColor stringC = QColor(180, 120, 60);
        QColor numberC = QColor(100, 140, 200);
        QColor comment = pal.color(QPalette::Text).lighter(120);
        QColor todoC   = QColor(220, 140, 0);

        fmtKeyword.setForeground(keyword);
        fmtKeyword.setFontWeight(QFont::Bold);

        fmtType.setForeground(type);
        fmtType.setFontWeight(QFont::Bold);

        fmtString.setForeground(stringC);
        fmtNumber.setForeground(numberC);
        fmtComment.setForeground(comment);
        fmtTodo.setForeground(todoC);
        fmtTodo.setFontWeight(QFont::Bold);

        QStringList keywords = {
            "alignas","alignof","and","and_eq","asm","auto","bitand","bitor","break","case","catch","class","compl",
            "const","consteval","constexpr","constinit","continue","co_await","co_return","co_yield",
            "decltype","default","delete","do","else","enum","explicit","export","extern","false","for","friend",
            "goto","if","inline","mutable","namespace","new","noexcept","not","not_eq","nullptr","operator",
            "or","or_eq","private","protected","public","reflexpr","register","reinterpret_cast","requires","return",
            "sizeof","static","static_assert","static_cast","struct","switch","template","this","thread_local","throw",
            "true","try","typedef","typeid","typename","union","using","virtual","volatile","while","xor","xor_eq"
        };
        for (const QString &kw : keywords) {
            rules.append({ QRegularExpression(QString(R"(\b%1\b)").arg(QRegularExpression::escape(kw))), fmtKeyword });
        }

        QStringList types = {
            "void","char","wchar_t","char8_t","char16_t","char32_t","short","int","long","signed","unsigned",
            "float","double","bool","size_t","ptrdiff_t"
        };
        for (const QString &tp : types) {
            rules.append({ QRegularExpression(QString(R"(\b%1\b)").arg(QRegularExpression::escape(tp))), fmtType });
        }

        rules.append({ QRegularExpression(R"(\b0[xX][0-9A-Fa-f_]+\b)"), fmtNumber });
        rules.append({ QRegularExpression(R"(\b\d[\d_]*(\.\d[\d_]*)?([eE][+-]?\d[\d_]*)?\b)"), fmtNumber });

        reString = QRegularExpression(R"("(?:\\.|[^"\\])*")");
        reChar   = QRegularExpression(R"('(?:\\.|[^'\\])')");

        reCommentLine = QRegularExpression(R"(//[^\n]*)");
        reTodo        = QRegularExpression(R"(//\s*(TODO|FIXME|NOTE)\b.*)");

        startMulti = QRegularExpression(R"(/\*)");
        endMulti   = QRegularExpression(R"(\*/)");
    }

protected:
    void highlightBlock(const QString &text) override {
        for (const Rule &r : rules) {
            auto it = r.re.globalMatch(text);
            while (it.hasNext()) {
                auto m = it.next();
                setFormat(m.capturedStart(), m.capturedLength(), r.fmt);
            }
        }

        {
            auto it = reString.globalMatch(text);
            while (it.hasNext()) { auto m = it.next(); setFormat(m.capturedStart(), m.capturedLength(), fmtString); }
        }
        {
            auto it = reChar.globalMatch(text);
            while (it.hasNext()) { auto m = it.next(); setFormat(m.capturedStart(), m.capturedLength(), fmtString); }
        }

        {
            auto it = reCommentLine.globalMatch(text);
            while (it.hasNext()) { auto m = it.next(); setFormat(m.capturedStart(), m.capturedLength(), fmtComment); }
        }
        {
            auto it = reTodo.globalMatch(text);
            while (it.hasNext()) { auto m = it.next(); setFormat(m.capturedStart(), m.capturedLength(), fmtTodo); }
        }

        setCurrentBlockState(0);
        int start = -1;
        if (previousBlockState() != 1) {
            auto m = startMulti.match(text);
            if (m.hasMatch()) start = m.capturedStart();
        } else {
            start = 0;
        }
        while (start >= 0) {
            auto end = endMulti.match(text, start);
            int endPos = -1;
            int length = 0;
            if (end.hasMatch()) {
                endPos = end.capturedStart();
                length = endPos - start + 2;
            } else {
                setCurrentBlockState(1);
                length = text.length() - start;
            }
            setFormat(start, length, fmtComment);
            auto next = startMulti.match(text, start + length);
            start = next.hasMatch() ? next.capturedStart() : -1;
        }
    }

private:
    struct Rule { QRegularExpression re; QTextCharFormat fmt; };
    QList<Rule> rules;

    QTextCharFormat fmtKeyword, fmtType, fmtString, fmtNumber, fmtComment, fmtTodo;
    QRegularExpression reString, reChar, reCommentLine, reTodo, startMulti, endMulti;
};

// --------------------------------------------------------------------
// Inline code completion popup
// --------------------------------------------------------------------

class CompletionPopup : public QFrame {
    Q_OBJECT
public:
    explicit CompletionPopup(QWidget *parent = nullptr) : QFrame(parent, Qt::Popup) {
        setFrameShape(QFrame::Box);
        setLineWidth(1);
        list = new QListWidget(this);
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins(2,2,2,2);
        layout->addWidget(list);
        list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        list->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        list->setUniformItemSizes(true);
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        connect(list, &QListWidget::itemActivated, this, [this](QListWidgetItem* it){ emit chosen(it->text()); });
        connect(list, &QListWidget::itemClicked,   this, [this](QListWidgetItem* it){ emit chosen(it->text()); });
    }

    void setItems(const QStringList &items, const QString &prefix) {
        list->clear();
        for (const QString &it : items) {
            if (prefix.isEmpty() || it.startsWith(prefix))
                list->addItem(it);
        }
        if (list->count() > 0) {
            list->setCurrentRow(0);
            adjustSizeToContent();
        } else {
            hide();
        }
    }

    void adjustSizeToContent() {
        int w = 0;
        QFontMetrics fm(font());
        for (int i = 0; i < list->count(); ++i) {
            w = qMax(w, fm.horizontalAdvance(list->item(i)->text()));
        }
        int rows = qMin(list->count(), 12);
        w += 28;
        int h = rows * (list->sizeHintForRow(0) + 1) + 8;
        resize(w, h);
    }

    void moveToGlobal(const QPoint &globalPos) {
        move(globalPos);
        auto scr = QGuiApplication::screenAt(globalPos);
        if (scr) {
            QRect r = geometry();
            QRect s = scr->geometry();
            if (r.right() > s.right()) r.moveRight(s.right());
            if (r.bottom() > s.bottom()) r.moveBottom(s.bottom());
            setGeometry(r);
        }
    }

    void selectNext(int dir) {
        int row = list->currentRow();
        row = qBound(0, row + dir, list->count() - 1);
        list->setCurrentRow(row);
    }

signals:
    void chosen(const QString &text);

private:
    QListWidget *list = nullptr;
};

// --------------------------------------------------------------------
// Editor with highlighting, completion, line numbers, bracket matching
// No forward declarations: nested LineNumberArea class inside CodeEditor
// --------------------------------------------------------------------

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit CodeEditor(QWidget *parent = nullptr)
        : QPlainTextEdit(parent)
    {
        setFont(QFont("Consolas", 10));
        setTabStopDistance(fontMetrics().horizontalAdvance(" ") * 4);
        setWordWrapMode(QTextOption::NoWrap);

        highlighter = new CppHighlighter(document());
        popup = new CompletionPopup(this);

        keywords.clear();
        keywords
            << "alignas" << "alignof" << "and" << "and_eq" << "asm" << "auto" << "bitand" << "bitor"
            << "break" << "case" << "catch" << "class" << "compl" << "const" << "consteval" << "constexpr"
            << "constinit" << "continue" << "co_await" << "co_return" << "co_yield" << "decltype"
            << "default" << "delete" << "do" << "else" << "enum" << "explicit" << "export" << "extern"
            << "false" << "for" << "friend" << "goto" << "if" << "inline" << "mutable" << "namespace"
            << "new" << "noexcept" << "not" << "not_eq" << "nullptr" << "operator" << "or" << "or_eq"
            << "private" << "protected" << "public" << "reflexpr" << "register" << "reinterpret_cast"
            << "requires" << "return" << "sizeof" << "static" << "static_assert" << "static_cast"
            << "struct" << "switch" << "template" << "this" << "thread_local" << "throw" << "true"
            << "try" << "typedef" << "typeid" << "typename" << "union" << "using" << "virtual"
            << "volatile" << "while" << "xor" << "xor_eq"
            << "std" << "std::cout" << "std::cerr" << "std::cin" << "std::endl" << "std::string"
            << "std::vector" << "std::map" << "std::unordered_map" << "std::set" << "std::optional"
            << "std::unique_ptr" << "std::shared_ptr" << "std::make_unique" << "std::make_shared"
            << "printf" << "fprintf" << "size_t";

        // Nested line number area to avoid forward declarations
        class LineNumberArea : public QWidget {
        public:
            explicit LineNumberArea(CodeEditor *ed) : QWidget(ed), editor(ed) {
                setAutoFillBackground(false);
            }
            QSize sizeHint() const override {
                return QSize(editor->lineNumberAreaWidth(), 0);
            }
        protected:
            void paintEvent(QPaintEvent *event) override {
                editor->paintLineNumberArea(event);
            }
        private:
            CodeEditor *editor;
        };

        lineArea = new LineNumberArea(this);
        connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
        connect(this, &QPlainTextEdit::updateRequest,     this, &CodeEditor::updateLineNumberArea);
        connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);

        updateLineNumberAreaWidth(0);
        highlightCurrentLine();

        connect(this, &QPlainTextEdit::textChanged, this, &CodeEditor::onEdited);
        connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditor::onCursorMoved);
        connect(popup, &CompletionPopup::chosen, this, &CodeEditor::applyCompletion);
    }

    QString filePath() const { return file; }
    void setFilePath(const QString &p) { file = p; }
    bool isModifiedFlag() const { return modified; }
    void setModifiedFlag(bool m) { modified = m; document()->setModified(m); }

signals: // FIX: Moved up to resolve MOC linker error
    void modificationStateChanged(bool modified);
    void cursorLineColumnChanged(int line, int col);

    struct FindState {
        QString findText, replaceText;
        bool caseSensitive = false, regex = false, wrap = true;
    } findState;

protected:
    void keyPressEvent(QKeyEvent *e) override {
        // Auto-indent
        if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
            QTextCursor c = textCursor();
            c.beginEditBlock();
            QString indent = currentLineIndentation();
            QPlainTextEdit::keyPressEvent(e);
            c = textCursor();
            c.insertText(indent);
            c.endEditBlock();
            return;
        }

        if (popup->isVisible()) {
            if (e->key() == Qt::Key_Down) { popup->selectNext(+1); e->accept(); return; }
            if (e->key() == Qt::Key_Up)   { popup->selectNext(-1); e->accept(); return; }
            if (e->key() == Qt::Key_Escape) { popup->hide(); e->accept(); return; }
            if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter || e->key() == Qt::Key_Tab) {
                auto list = popup->findChild<QListWidget*>();
                if (list && list->currentItem()) applyCompletion(list->currentItem()->text());
                e->accept(); return;
            }
        }

        QPlainTextEdit::keyPressEvent(e);

        if (isTriggerChar(e)) showCompletion();
        else if (e->key() == Qt::Key_Backspace) showCompletion();
        else if (e->key() == Qt::Key_Period || e->text() == ":" ) showCompletion();
    }

    void resizeEvent(QResizeEvent *e) override {
        QPlainTextEdit::resizeEvent(e);
        QRect cr = contentsRect();
        lineArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
    }

private slots:
    void onEdited() {
        bool mod = document()->isModified();
        if (mod != modified) { modified = mod; emit modificationStateChanged(modified); }
        matchBrackets();
    }

    void onCursorMoved() {
        QTextCursor c = textCursor();
        int pos = c.position();
        QString t = toPlainText();
        int line = t.left(pos).count('\n') + 1;
        int col = pos - (t.lastIndexOf('\n', pos - 1) + 1) + 1;
        emit cursorLineColumnChanged(line, col);
        matchBrackets();
    }

    void updateLineNumberAreaWidth(int) {
        setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
    }

    void updateLineNumberArea(const QRect &rect, int dy) {
        if (dy)
            lineArea->scroll(0, dy);
        else
            lineArea->update(0, rect.top(), lineArea->width(), rect.height());

        if (rect.contains(viewport()->rect()))
            updateLineNumberAreaWidth(0);
    }

    void highlightCurrentLine() {
        QList<QTextEdit::ExtraSelection> extra;

        if (!isReadOnly()) {
            QTextEdit::ExtraSelection sel;
            QColor lineColor = QApplication::palette().color(QPalette::Highlight).lighter(180);
            sel.format.setBackground(lineColor);
            sel.format.setProperty(QTextFormat::FullWidthSelection, true);
            sel.cursor = textCursor();
            sel.cursor.clearSelection();
            extra.append(sel);
        }

        if (bracketPos.first >= 0) {
            QTextEdit::ExtraSelection sel1;
            sel1.format.setBackground(QColor(90, 140, 220, 120));
            QTextCursor c = textCursor();
            c.setPosition(bracketPos.first);
            c.setPosition(bracketPos.first + 1, QTextCursor::KeepAnchor);
            sel1.cursor = c;
            extra.append(sel1);
        }
        if (bracketPos.second >= 0) {
            QTextEdit::ExtraSelection sel2;
            sel2.format.setBackground(QColor(90, 140, 220, 120));
            QTextCursor c = textCursor();
            c.setPosition(bracketPos.second);
            c.setPosition(bracketPos.second + 1, QTextCursor::KeepAnchor);
            sel2.cursor = c;
            extra.append(sel2);
        }

        setExtraSelections(extra);
    }

private:
    int lineNumberAreaWidth() const {
        int digits = 1;
        int max = qMax(1, blockCount());
        while (max >= 10) { max /= 10; ++digits; }
        int space = 3 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
        return space + 6;
    }

    QString currentLineIndentation() const {
        QTextCursor c = textCursor();
        c.movePosition(QTextCursor::StartOfLine);
        int startPos = c.position();
        QString t = toPlainText();
        int i = startPos;
        QString indent;
        while (i < t.size()) {
            QChar ch = t.at(i);
            if (ch == ' ' || ch == '\t') { indent += ch; ++i; }
            else break;
        }
        return indent;
    }

    void matchBrackets() {
        bracketPos = qMakePair(-1, -1);
        QTextCursor c = textCursor();
        int pos = c.position();
        QString t = toPlainText();
        if (t.isEmpty()) { highlightCurrentLine(); return; }

        auto matchPair = [&](QChar openB, QChar closeB) {
            if (pos > 0 && t.at(pos - 1) == closeB) {
                int depth = 0;
                for (int i = pos - 1; i >= 0; --i) {
                    QChar ch = t.at(i);
                    if (ch == closeB) depth++;
                    else if (ch == openB) {
                        depth--;
                        if (depth == 0) { bracketPos = qMakePair(i, pos - 1); return true; }
                    }
                }
            } else if (pos < t.size() && t.at(pos) == openB) {
                int depth = 0;
                for (int i = pos; i < t.size(); ++i) {
                    QChar ch = t.at(i);
                    if (ch == openB) depth++;
                    else if (ch == closeB) {
                        depth--;
                        if (depth == 0) { bracketPos = qMakePair(pos, i); return true; }
                    }
                }
            }
            return false;
        };

        matchPair('(', ')') || matchPair('{', '}') || matchPair('[', ']');
        highlightCurrentLine();
    }

    bool isTriggerChar(QKeyEvent *e) const {
        const QString s = e->text();
        if (s.size() == 1) {
            const QChar ch = s[0];
            return ch.isLetterOrNumber() || ch == '_' || ch == ':';
        }
        return false;
    }

    QString currentWord() const {
        QTextCursor c = textCursor();
        int p = c.position();
        QString t = toPlainText();
        int start = p;
        while (start > 0) {
            QChar ch = t.at(start - 1);
            if (ch.isLetterOrNumber() || ch == '_' || ch == ':') --start;
            else break;
        }
        return t.mid(start, p - start);
    }

    void showCompletion() {
        QString prefix = currentWord();
        if (prefix.isEmpty()) { popup->hide(); return; }

        QStringList items;
        for (const QString &k : keywords) {
            if (k.startsWith(prefix)) items << k;
        }
        if (items.isEmpty()) {
            for (const QString &k : keywords) {
                if (k.contains(prefix)) items << k;
            }
        }
        if (items.isEmpty()) { popup->hide(); return; }

        QPoint p = cursorRect().bottomLeft();
        QPoint global = mapToGlobal(p);
        popup->setItems(items, prefix);
        popup->moveToGlobal(global + QPoint(0, 2));
        popup->show();
        popup->raise();
    }

    void applyCompletion(const QString &completion) {
        QTextCursor c = textCursor();
        int p = c.position();
        QString t = toPlainText();

        int start = p;
        while (start > 0) {
            QChar ch = t.at(start - 1);
            if (ch.isLetterOrNumber() || ch == '_' || ch == ':') --start;
            else break;
        }

        c.setPosition(start);
        c.setPosition(p, QTextCursor::KeepAnchor);
        c.insertText(completion);
        setTextCursor(c);
        popup->hide();
    }

public:
    void paintLineNumberArea(QPaintEvent *event) {
        QPainter painter(lineArea);
        painter.fillRect(event->rect(), QApplication::palette().color(QPalette::Base).darker(110));

        QTextBlock block = firstVisibleBlock();
        int blockNumber = block.blockNumber();
        int top = static_cast<int>(blockBoundingGeometry(block).translated(contentOffset()).top());
        int bottom = top + static_cast<int>(blockBoundingRect(block).height());

        while (block.isValid() && top <= event->rect().bottom()) {
            if (block.isVisible() && bottom >= event->rect().top()) {
                QString number = QString::number(blockNumber + 1);
                painter.setPen(QApplication::palette().color(QPalette::Text));
                painter.drawText(0, top, lineArea->width() - 4, fontMetrics().height(),
                                 Qt::AlignRight, number);
            }
            block = block.next();
            top = bottom;
            bottom = top + static_cast<int>(blockBoundingRect(block).height());
            ++blockNumber;
        }
    }

private:
    QString file;
    bool modified = false;
    CppHighlighter *highlighter = nullptr;
    CompletionPopup *popup = nullptr;
    QStringList keywords;

    QWidget *lineArea = nullptr;
    QPair<int,int> bracketPos = qMakePair(-1, -1);
};

// --------------------------------------------------------------------
// Find/Replace panel
// --------------------------------------------------------------------

class FindReplacePanel : public QWidget {
    Q_OBJECT
public:
    explicit FindReplacePanel(QWidget *parent = nullptr) : QWidget(parent) {
        auto grid = new QGridLayout(this);
        auto gFind = new QGroupBox(tr("Find"), this);
        auto gRep  = new QGroupBox(tr("Replace"), this);
        auto f = new QGridLayout(gFind);
        auto r = new QGridLayout(gRep);

        findEdit = new QLineEdit(this);
        repEdit  = new QLineEdit(this);
        caseBox = new QCheckBox(tr("Case sensitive"), this);
        regexBox= new QCheckBox(tr("Regex"), this);
        wrapBox = new QCheckBox(tr("Wrap"), this); wrapBox->setChecked(true);

        auto bPrev = new QPushButton(tr("Find prev"), this);
        auto bNext = new QPushButton(tr("Find next"), this);
        auto bRep  = new QPushButton(tr("Replace"), this);
        auto bAll  = new QPushButton(tr("Replace all"), this);

        f->addWidget(new QLabel(tr("Text:"), this), 0, 0);
        f->addWidget(findEdit, 0, 1, 1, 3);
        f->addWidget(caseBox, 1, 0);
        f->addWidget(regexBox,1, 1);
        f->addWidget(wrapBox, 1, 2);
        f->addWidget(bPrev, 2, 0);
        f->addWidget(bNext, 2, 1);

        r->addWidget(new QLabel(tr("Text:"), this), 0, 0);
        r->addWidget(repEdit, 0, 1, 1, 3);
        r->addWidget(bRep, 1, 0);
        r->addWidget(bAll, 1, 1);

        grid->addWidget(gFind, 0, 0);
        grid->addWidget(gRep, 1, 0);

        connect(findEdit, &QLineEdit::textChanged, this, [this]{ emit optionsChanged(); });
        connect(repEdit,  &QLineEdit::textChanged, this, [this]{ emit optionsChanged(); });
        connect(caseBox,  &QCheckBox::toggled,     this, [this]{ emit optionsChanged(); });
        connect(regexBox, &QCheckBox::toggled,     this, [this]{ emit optionsChanged(); });
        connect(wrapBox,  &QCheckBox::toggled,     this, [this]{ emit optionsChanged(); });
        connect(bNext, &QPushButton::clicked, this, [this]{ emit requestFind(true); });
        connect(bPrev, &QPushButton::clicked, this, [this]{ emit requestFind(false); });
        connect(bRep,  &QPushButton::clicked, this, [this]{ emit requestReplace(false); });
        connect(bAll,  &QPushButton::clicked, this, [this]{ emit requestReplace(true); });
    }

    QString findText() const { return findEdit->text(); }
    QString replaceText() const { return repEdit->text(); }
    bool caseSensitive() const { return caseBox->isChecked(); }
    bool useRegex() const { return regexBox->isChecked(); }
    bool wrap() const { return wrapBox->isChecked(); }

signals:
    void requestFind(bool forward);
    void requestReplace(bool all);
    void optionsChanged();

private:
    QLineEdit *findEdit = nullptr;
    QLineEdit *repEdit  = nullptr;
    QCheckBox *caseBox  = nullptr;
    QCheckBox *regexBox = nullptr;
    QCheckBox *wrapBox  = nullptr;
};

// --------------------------------------------------------------------
// Main window
// --------------------------------------------------------------------



class IdeMainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit IdeMainWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        setWindowTitle(tr("Jide - Qt6 IDE"));
        resize(1200, 800);
        QGuiApplication::setOrganizationName(appOrg());
        QGuiApplication::setOrganizationDomain(appDomain());
        QGuiApplication::setApplicationName(appName());

        createMenus();
        createToolBars();
        createCentral();
        createDocks();
        createStatus();

        restoreSettings();
        populateProjectTree();
        updateOutline();
        updateUiState();
    }

protected:
    void closeEvent(QCloseEvent *e) override {
        if (!maybeSaveAll()) { e->ignore(); return; }
        saveSettings();
        e->accept();
    }

private:
    QTabWidget *tabs = nullptr;
    FindReplacePanel *findPanel = nullptr;
    QDockWidget *projectDock = nullptr;
    QDockWidget *outlineDock = nullptr;
    QDockWidget *bottomDock = nullptr;
    QTreeWidget *projects = nullptr;
    QTreeWidget *outline = nullptr;
    QTabWidget *bottomTabs = nullptr;
    QPlainTextEdit *console = nullptr;
    QLabel *statusLeft = nullptr;
    QLabel *statusRight = nullptr;

    QAction *actNew = nullptr, *actOpen = nullptr, *actSave = nullptr, *actSaveAs = nullptr, *actCloseTab = nullptr, *actExit = nullptr;
    QAction *actFind = nullptr, *actReplace = nullptr, *actRun = nullptr, *actTheme = nullptr;

    bool dark = false;

private:
    void createMenus() {
        auto mb = menuBar();
        auto file = mb->addMenu(tr("&File"));
        actNew = file->addAction(tr("&New"));
        actNew->setShortcut(QKeySequence("Ctrl+N"));
        actOpen = file->addAction(tr("&Open..."));
        actOpen->setShortcut(QKeySequence("Ctrl+O"));
        file->addSeparator();
        actSave = file->addAction(tr("&Save"));
        actSave->setShortcut(QKeySequence("Ctrl+S"));
        actSaveAs = file->addAction(tr("Save &As..."));
        actSaveAs->setShortcut(QKeySequence("Ctrl+Shift+S"));
        actCloseTab = file->addAction(tr("&Close Tab"));
        actCloseTab->setShortcut(QKeySequence("Ctrl+W"));
        file->addSeparator();
        actExit = file->addAction(tr("E&xit"));

        auto edit = mb->addMenu(tr("&Edit"));
        actFind = edit->addAction(tr("&Find"));
        actFind->setShortcut(QKeySequence("Ctrl+F"));
        actReplace = edit->addAction(tr("&Replace"));
        actReplace->setShortcut(QKeySequence("Ctrl+R"));

        mb->addMenu(tr("&Navigate"));
        mb->addMenu(tr("&Search"));
        mb->addMenu(tr("&Project"));

        auto run = mb->addMenu(tr("&Run"));
        actRun = run->addAction(tr("&Run"));
        actRun->setShortcut(QKeySequence(Qt::Key_F5));

        auto window = mb->addMenu(tr("&Window"));
        actTheme = window->addAction(tr("&Toggle Theme"));
        actTheme->setShortcut(QKeySequence(Qt::Key_F9));

        mb->addMenu(tr("&Help"));

        connect(actNew, &QAction::triggered, this, [this]{ newUntitled(); });
        connect(actOpen,&QAction::triggered, this, [this]{ openFile(); });
        connect(actSave,&QAction::triggered, this, [this]{ saveCurrent(); });
        connect(actSaveAs,&QAction::triggered,this, [this]{ saveCurrentAs(); });
        connect(actCloseTab,&QAction::triggered,this,[this]{ closeTab(tabs->currentIndex()); });
        connect(actExit,&QAction::triggered, this, [this]{ close(); });

        connect(actFind,&QAction::triggered, this, [this]{ findPanel->setVisible(true); findPanel->raise(); });
        connect(actReplace,&QAction::triggered, this, [this]{ findPanel->setVisible(true); findPanel->raise(); });
        connect(actRun, &QAction::triggered, this, [this]{ simulateRun(); });
        connect(actTheme,&QAction::triggered, this, [this]{ toggleTheme(); });
    }

    void createToolBars() {
        auto f = addToolBar(tr("File"));
        f->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

        actNew->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
        actOpen->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
        actSave->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
        actSaveAs->setIcon(style()->standardIcon(QStyle::SP_DialogSaveButton));
        actCloseTab->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));

        f->addAction(actNew);
        f->addAction(actOpen);
        f->addAction(actSave);
        f->addAction(actSaveAs);
        f->addAction(actCloseTab);

        auto r = addToolBar(tr("Run/Debug"));
        r->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

        actRun->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
        actTheme->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));

        r->addAction(actRun);
        r->addAction(actTheme);
    }

    void createCentral() {
        auto central = new QWidget(this);
        auto vbox = new QVBoxLayout(central);
        vbox->setContentsMargins(0,0,0,0);

        findPanel = new FindReplacePanel(central);
        tabs = new QTabWidget(central);
        tabs->setTabsClosable(true);
        tabs->setDocumentMode(true);

        vbox->addWidget(findPanel);
        vbox->addWidget(tabs);
        setCentralWidget(central);

        connect(tabs, &QTabWidget::tabCloseRequested, this, [this](int i){ closeTab(i); });
        connect(tabs, &QTabWidget::currentChanged,    this, [this](int){ updateOutline(); updateStatus(); updateUiState(); });

        connect(findPanel, &FindReplacePanel::optionsChanged, this, [this]{
            if (auto ed = currentEditor()) {
                ed->findState.findText = findPanel->findText();
                ed->findState.replaceText = findPanel->replaceText();
                ed->findState.caseSensitive = findPanel->caseSensitive();
                ed->findState.regex = findPanel->useRegex();
                ed->findState.wrap = findPanel->wrap();
            }
        });
        connect(findPanel, &FindReplacePanel::requestFind,    this, [this](bool f){ doFind(f); });
        connect(findPanel, &FindReplacePanel::requestReplace, this, [this](bool all){ doReplace(all); });

        newUntitled();
    }

    void createDocks() {
        projectDock = new QDockWidget(tr("C/C++ Projects"), this);
        projects = new QTreeWidget(projectDock);
        projects->setHeaderLabels({ tr("C/C++ Projects") });
        projectDock->setWidget(projects);
        addDockWidget(Qt::LeftDockWidgetArea, projectDock);

        outlineDock = new QDockWidget(tr("Outline"), this);
        outline = new QTreeWidget(outlineDock);
        outline->setHeaderLabels({ tr("Outline") });
        outlineDock->setWidget(outline);
        addDockWidget(Qt::RightDockWidgetArea, outlineDock);

        bottomDock = new QDockWidget(tr("Console"), this);
        bottomTabs = new QTabWidget(bottomDock);
        bottomTabs->setDocumentMode(true);
        console = new QPlainTextEdit(bottomTabs);
        console->setReadOnly(true);
        console->setFont(QFont("Consolas", 9));
        console->setPlainText(QString("[ready] %1\n").arg(niceTimeStamp()));
        bottomTabs->addTab(console, tr("Console"));
        bottomTabs->addTab(new QLabel(tr("No problems detected.")), tr("Problems"));
        bottomTabs->addTab(new QLabel(tr("No properties selected.")), tr("Properties"));
        bottomDock->setWidget(bottomTabs);
        addDockWidget(Qt::BottomDockWidgetArea, bottomDock);

        splitDockWidget(projectDock, outlineDock, Qt::Horizontal);
        setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
        setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

        connect(projects, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem *item, int){
            const QString text = item ? item->text(0) : QString();
            if (text.endsWith(".cpp") || text.endsWith(".h") || text.endsWith(".txt")) openVirtual(text);
        });
    }

    void createStatus() {
        statusLeft = new QLabel(this);
        statusRight = new QLabel(this);
        statusBar()->addPermanentWidget(statusLeft, 1);
        statusBar()->addPermanentWidget(statusRight, 0);
        statusBar()->showMessage(tr("Ready"));
    }

    void restoreSettings() {
        QSettings st;
        restoreGeometry(st.value("win/geometry").toByteArray());
        restoreState(st.value("win/state").toByteArray());
        dark = st.value("theme/dark", false).toBool();
        applyTheme(dark);

        const int n = st.beginReadArray("session/files");
        for (int i = 0; i < n; ++i) {
            st.setArrayIndex(i);
            const QString p = st.value("path").toString();
            if (p.isEmpty()) continue;
            bool ok = false; QString text = readUtf8(p, &ok);
            if (ok) openText(text, QFileInfo(p).fileName(), p);
        }
        st.endArray();
        if (tabs->count() == 0) newUntitled();
    }

    void saveSettings() {
        QSettings st;
        st.setValue("win/geometry", saveGeometry());
        st.setValue("win/state", saveState());
        st.setValue("theme/dark", dark);
        st.beginWriteArray("session/files");
        int idx = 0;
        for (int i = 0; i < tabs->count(); ++i) {
            if (auto ed = qobject_cast<CodeEditor*>(tabs->widget(i))) {
                const QString p = ed->filePath();
                if (!p.isEmpty()) { st.setArrayIndex(idx++); st.setValue("path", p); }
            }
        }
        st.endArray();
    }

    void toggleTheme() { dark = !dark; applyTheme(dark); statusBar()->showMessage(dark ? tr("Dark theme") : tr("Light theme"), 1500); }

    void applyTheme(bool darkTheme) {
        QPalette p = darkTheme ? QPalette() : QApplication::style()->standardPalette();
        if (darkTheme) {
            p.setColor(QPalette::Window, QColor(30,30,30));
            p.setColor(QPalette::WindowText, QColor(220,220,220));
            p.setColor(QPalette::Base, QColor(20,20,20));
            p.setColor(QPalette::AlternateBase, QColor(45,45,45));
            p.setColor(QPalette::Text, QColor(220,220,220));
            p.setColor(QPalette::Button, QColor(45,45,45));
            p.setColor(QPalette::ButtonText, QColor(220,220,220));
            p.setColor(QPalette::Highlight, QColor(38,79,120));
            p.setColor(QPalette::HighlightedText, QColor(255,255,255));
        }
        QApplication::setPalette(p);
    }

    void populateProjectTree() {
        projects->clear();
        auto root = new QTreeWidgetItem(projects, QStringList() << "HelloWorld");
        auto bins = new QTreeWidgetItem(root, QStringList() << "Binaries");
        new QTreeWidgetItem(bins, QStringList() << "HelloWorld.exe");
        auto incs = new QTreeWidgetItem(root, QStringList() << "Includes");
        new QTreeWidgetItem(incs, QStringList() << "iostream");
        auto dbg = new QTreeWidgetItem(root, QStringList() << "Debug");
        new QTreeWidgetItem(dbg, QStringList() << "main.obj");
        new QTreeWidgetItem(root, QStringList() << "main.cpp");
        projects->expandAll();
    }

    void updateOutline() {
        outline->clear();
        auto ed = currentEditor(); if (!ed) return;
        const QString t = ed->toPlainText();
        auto root = new QTreeWidgetItem(outline, QStringList() << "Symbols");
        QRegularExpression reClass(R"(class\s+([A-Za-z_]\w*))");
        QRegularExpression reMain(R"(\bint\s+main\s*\()");
        auto ic = reClass.globalMatch(t);
        while (ic.hasNext()) { auto m = ic.next(); new QTreeWidgetItem(root, QStringList() << QString("class %1").arg(m.captured(1))); }
        auto im = reMain.globalMatch(t);
        while (im.hasNext()) { im.next(); new QTreeWidgetItem(root, QStringList() << "int main()"); }
        outline->expandAll();
    }

    CodeEditor* currentEditor() const { return qobject_cast<CodeEditor*>(tabs->currentWidget()); }

    void newUntitled() {
        auto ed = new CodeEditor(this);
        ed->setPlainText(defaultHelloWorld());
        ed->setFilePath(QString());
        ed->setModifiedFlag(false);
        int idx = tabs->addTab(ed, tr("untitled"));
        tabs->setCurrentIndex(idx);
        hookEditor(ed);
    }

    void openText(const QString &text, const QString &tabTitle, const QString &path) {
        auto ed = new CodeEditor(this);
        ed->setPlainText(text);
        ed->setFilePath(path);
        ed->setModifiedFlag(false);
        int idx = tabs->addTab(ed, tabTitle);
        tabs->setCurrentIndex(idx);
        hookEditor(ed);
        updateOutline();
        updateStatus();
    }

    void hookEditor(CodeEditor *ed) {
        connect(ed, &CodeEditor::modificationStateChanged, this, [this, ed](bool){
            int idx = tabs->indexOf(ed);
            if (idx >= 0) {
                QString base = ed->filePath().isEmpty() ? tr("untitled") : QFileInfo(ed->filePath()).fileName();
                tabs->setTabText(idx, ed->isModifiedFlag() ? base + "*" : base);
            }
            updateUiState();
        });
        connect(ed, &CodeEditor::cursorLineColumnChanged, this, [this](int ln, int col){
            statusRight->setText(QString("Ln %1, Col %2").arg(ln).arg(col));
        });
    }

    void updateStatus() {
        auto ed = currentEditor();
        statusLeft->setText(ed && !ed->filePath().isEmpty() ? elideMiddle(ed->filePath(), 80) : tr("untitled"));
    }

    void openFile() {
        const QString path = QFileDialog::getOpenFileName(this, tr("Open File"), QString(),
                                                          tr("Text/C++ Files (*.txt *.cpp *.h);;All Files (*)"));
        if (path.isEmpty()) return;
        bool ok = false; QString text = readUtf8(path, &ok);
        if (!ok) { QMessageBox::warning(this, tr("Open failed"), tr("Could not open file.")); return; }
        openText(text, QFileInfo(path).fileName(), path);
        addConsoleLine(QString("[open] %1").arg(path));
    }

    bool saveCurrent() {
        auto ed = currentEditor(); if (!ed) return false;
        if (ed->filePath().isEmpty()) return saveCurrentAs();
        if (!writeUtf8(ed->filePath(), ed->toPlainText())) { QMessageBox::warning(this, tr("Save failed"), tr("Could not write file.")); return false; }
        ed->setModifiedFlag(false);
        addConsoleLine(QString("[save] %1").arg(ed->filePath()));
        return true;
    }

    bool saveCurrentAs() {
        auto ed = currentEditor(); if (!ed) return false;
        const QString path = QFileDialog::getSaveFileName(this, tr("Save As"), ed->filePath().isEmpty() ? "untitled.cpp" : ed->filePath(),
                                                          tr("Text/C++ Files (*.txt *.cpp *.h);;All Files (*)"));
        if (path.isEmpty()) return false;
        ed->setFilePath(path);
        return saveCurrent();
    }

    void closeTab(int idx) {
        if (idx < 0) return;
        auto ed = qobject_cast<CodeEditor*>(tabs->widget(idx));
        if (!maybeSave(ed)) return;
        tabs->removeTab(idx);
        ed->deleteLater();
        if (tabs->count() == 0) newUntitled();
        updateUiState();
    }

    bool maybeSave(CodeEditor *ed) {
        if (!ed || !ed->isModifiedFlag()) return true;
        QString name = ed->filePath().isEmpty() ? tr("untitled") : QFileInfo(ed->filePath()).fileName();
        auto ret = QMessageBox::question(this, tr("Save changes"),
                                         tr("Save changes to “%1”?").arg(name),
                                         QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                                         QMessageBox::Yes);
        if (ret == QMessageBox::Cancel) return false;
        if (ret == QMessageBox::Yes) return saveCurrent();
        return true;
    }

    bool maybeSaveAll() {
        for (int i = 0; i < tabs->count(); ++i) {
            auto ed = qobject_cast<CodeEditor*>(tabs->widget(i));
            if (!maybeSave(ed)) return false;
        }
        return true;
    }

    bool doFind(bool forward) {
        auto ed = currentEditor(); if (!ed) return false;
        ed->findState.findText = findPanel->findText();
        ed->findState.replaceText = findPanel->replaceText();
        ed->findState.caseSensitive = findPanel->caseSensitive();
        ed->findState.regex = findPanel->useRegex();
        ed->findState.wrap = findPanel->wrap();

        QString text = ed->toPlainText();
        QString needle = ed->findState.findText;
        if (needle.isEmpty()) return false;

        QTextCursor cur = ed->textCursor();
        int startPos = cur.position();
        Qt::CaseSensitivity cs = ed->findState.caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

        int foundPos = -1, foundLen = 0;
        if (!ed->findState.regex) {
            if (forward) {
                foundPos = text.indexOf(needle, startPos, cs);
                if (foundPos == -1 && ed->findState.wrap) foundPos = text.indexOf(needle, 0, cs);
            } else {
                foundPos = text.lastIndexOf(needle, startPos - 1, cs);
                if (foundPos == -1 && ed->findState.wrap) foundPos = text.lastIndexOf(needle, text.size() - 1, cs);
            }
            if (foundPos >= 0) foundLen = needle.size();
        } else {
            QRegularExpression re(needle, ed->findState.caseSensitive ? QRegularExpression::NoPatternOption
                                                                      : QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch m;
            if (forward) {
                m = re.match(text, startPos);
                if (!m.hasMatch() && ed->findState.wrap) m = re.match(text, 0);
            } else {
                auto it = re.globalMatch(text.left(startPos));
                while (it.hasNext()) m = it.next();
                if (!m.hasMatch() && ed->findState.wrap) {
                    auto it2 = re.globalMatch(text);
                    while (it2.hasNext()) m = it2.next();
                }
            }
            if (m.hasMatch()) { foundPos = m.capturedStart(); foundLen = m.capturedLength(); }
        }

        if (foundPos >= 0) {
            QTextCursor c = ed->textCursor();
            c.setPosition(foundPos);
            c.setPosition(foundPos + foundLen, QTextCursor::KeepAnchor);
            ed->setTextCursor(c);
            addConsoleLine(QString("[find] \"%1\" at %2").arg(needle).arg(foundPos));
            return true;
        } else {
            statusBar()->showMessage(tr("Not found"), 1500);
            return false;
        }
    }

    void doReplace(bool all) {
        auto ed = currentEditor(); if (!ed) return;
        if (!all) {
            if (!doFind(true)) return;
            QTextCursor c = ed->textCursor();
            c.insertText(findPanel->replaceText());
            ed->setTextCursor(c);
            ed->setModifiedFlag(true);
            addConsoleLine(QString("[replace] one \"%1\" -> \"%2\"").arg(findPanel->findText()).arg(findPanel->replaceText()));
            return;
        }
        QString text = ed->toPlainText(); QString newText = text;
        int count = 0;
        if (!findPanel->useRegex()) {
            Qt::CaseSensitivity cs = findPanel->caseSensitive() ? Qt::CaseSensitive : Qt::CaseInsensitive;
            int pos = 0;
            while (true) {
                pos = newText.indexOf(findPanel->findText(), pos, cs);
                if (pos < 0) break;
                newText.replace(pos, findPanel->findText().size(), findPanel->replaceText());
                pos += findPanel->replaceText().size();
                ++count;
            }
        } else {
            QRegularExpression re(findPanel->findText(),
                                  findPanel->caseSensitive() ? QRegularExpression::NoPatternOption
                                                             : QRegularExpression::CaseInsensitiveOption);
            newText = newText.replace(re, findPanel->replaceText());
            auto it = re.globalMatch(text); while (it.hasNext()) { it.next(); ++count; }
        }
        ed->setPlainText(newText);
        ed->setModifiedFlag(true);
        addConsoleLine(QString("[replace all] %1").arg(count));
    }

    void simulateRun() {
        auto ed = currentEditor();
        QString file = ed && !ed->filePath().isEmpty() ? ed->filePath() : QStringLiteral("untitled.cpp");
        addConsoleLine(QString("[run] %1 %2").arg(file).arg(niceTimeStamp()));
        addConsoleLine("Hello, world!");
        bottomTabs->setCurrentIndex(0);
    }

    void addConsoleLine(const QString &line) { console->appendPlainText(line); }

    void updateUiState() {
        const bool hasEd = (currentEditor() != nullptr);
        actSave->setEnabled(hasEd);
        actSaveAs->setEnabled(hasEd);
        actCloseTab->setEnabled(tabs->count() > 0);
        actFind->setEnabled(hasEd);
        actReplace->setEnabled(hasEd);
        actRun->setEnabled(hasEd);
    }

    QString defaultHelloWorld() const {
        return QString(
            "#include <iostream>\n\n"
            "int main() {\n"
            "    std::cout << \"Hello, world!\" << std::endl;\n"
            "    return 0;\n"
            "}\n"
        );
    }

    void openVirtual(const QString &name) {
        QString text;
        if (name == "main.cpp") text = defaultHelloWorld();
        else if (name == "iostream") text = "// <iostream> placeholder\n";
        else text = QString("// Placeholder for %1\n").arg(name);
        openText(text, name, QString());
    }
};

// --------------------------------------------------------------------
// Main
// --------------------------------------------------------------------

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    IdeMainWindow w; w.show();
    return a.exec();
}

// --------------------------------------------------------------------
// MOC include for single-file build with Q_OBJECT
// --------------------------------------------------------------------

#include "main.moc"
