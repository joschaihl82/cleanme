// chat.cpp
// Single-file Qt5 (Widgets + WebEngine) example that implements an IRC-like GUI
// and controls an embedded web page via JavaScript.
// Build with qmake/CMake; link Qt5Widgets and Qt5WebEngineWidgets.

#include <QApplication>
#include <QMainWindow>
#include <QListWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QJsonDocument>
#include <QJsonValue>
#include <QDebug>

class MyWebPage : public QWebEnginePage {
    Q_OBJECT
public:
    using QWebEnginePage::QWebEnginePage; // inherit constructors

signals:
    void consoleMessage(QWebEnginePage::JavaScriptConsoleMessageLevel level,
                        const QString &message, int lineNumber, const QString &sourceID);

protected:
    // override protected virtual method and re-emit as a signal
    void javaScriptConsoleMessage(JavaScriptConsoleMessageLevel level,
                                  const QString &message, int lineNumber,
                                  const QString &sourceID) override
    {
        emit consoleMessage(level, message, lineNumber, sourceID);
        // Optionally call base implementation if desired:
        QWebEnginePage::javaScriptConsoleMessage(level, message, lineNumber, sourceID);
    }
};

class ChatWindow : public QMainWindow {
    Q_OBJECT
public:
    ChatWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("IRC-style Gemini Chat (Qt5)");

        // Left: channels/users list
        m_channels = new QListWidget;
        m_channels->addItem("#gemini");
        m_channels->setMaximumWidth(180);

        // Center: chat view and input
        m_chat = new QTextEdit;
        m_chat->setReadOnly(true);
        m_input = new QLineEdit;
        m_send = new QPushButton("Send");

        QWidget *central = new QWidget;
        QHBoxLayout *mainLayout = new QHBoxLayout;
        QVBoxLayout *chatLayout = new QVBoxLayout;
        chatLayout->addWidget(m_chat);

        QHBoxLayout *inputRow = new QHBoxLayout;
        inputRow->addWidget(m_input);
        inputRow->addWidget(m_send);
        chatLayout->addLayout(inputRow);

        mainLayout->addWidget(m_channels);
        mainLayout->addLayout(chatLayout, 1);
        central->setLayout(mainLayout);
        setCentralWidget(central);

        // Hidden/embedded web engine (no separate window)
        m_view = new QWebEngineView(this);

        // Use our custom page subclass
        MyWebPage *myPage = new MyWebPage(this);
        m_view->setPage(myPage);
        m_page = myPage; // store as QWebEnginePage*

        // Optional: use an isolated profile for cookies/storage if desired
        // myPage->setProfile(new QWebEngineProfile("GeminiProfile", this));

        // Connect UI
        connect(m_send, &QPushButton::clicked, this, &ChatWindow::onSendClicked);
        connect(m_input, &QLineEdit::returnPressed, this, &ChatWindow::onSendClicked);

        // Connect our custom console signal
        connect(myPage, &MyWebPage::consoleMessage,
                this, &ChatWindow::onJsConsoleMessage);

        // Load target page (user must handle login/consent manually)
        m_page->load(QUrl("https://gemini.google.com/"));

        // After load, inject a DOM hook to capture replies
        connect(m_page, &QWebEnginePage::loadFinished, this, [this](bool ok){
            if (!ok) {
                appendSystem("Page failed to load.");
                return;
            }
            injectReceiveHook();
            appendSystem("Page loaded and hook injected.");
        });

        // Keep the view hidden (offscreen). If you want to debug, call m_view->show().
        m_view->hide();
    }

private slots:
    void onSendClicked() {
        QString text = m_input->text().trimmed();
        if (text.isEmpty()) return;
        appendUser(text);
        sendToPage(text);
        m_input->clear();
    }

    void onJsConsoleMessage(QWebEnginePage::JavaScriptConsoleMessageLevel level,
                            const QString &message, int lineNumber, const QString &sourceID) {
        Q_UNUSED(level);
        Q_UNUSED(lineNumber);
        Q_UNUSED(sourceID);
        const QString prefix = "GEMINI_REPLY:";
        if (message.startsWith(prefix)) {
            QString payload = message.mid(prefix.length());
            appendRemote(payload);
        } else {
            qDebug() << "JS:" << message;
        }
    }

private:
    QListWidget *m_channels;
    QTextEdit *m_chat;
    QLineEdit *m_input;
    QPushButton *m_send;
    QWebEngineView *m_view;
    QWebEnginePage *m_page;

    void appendUser(const QString &text) {
        m_chat->append(QString("<div style='color:blue'><b>You:</b> %1</div>").arg(escapeHtml(text)));
    }
    void appendRemote(const QString &text) {
        m_chat->append(QString("<div style='color:green'><b>Gemini:</b> %1</div>").arg(escapeHtml(text)));
    }
    void appendSystem(const QString &text) {
        m_chat->append(QString("<div style='color:gray'><i>%1</i></div>").arg(escapeHtml(text)));
    }

    QString escapeHtml(const QString &s) {
        QString out = s;
        out.replace("&", "&amp;");
        out.replace("<", "&lt;");
        out.replace(">", "&gt;");
        out.replace("\"", "&quot;");
        return out;
    }

    void sendToPage(const QString &text) {
        QJsonDocument doc = QJsonDocument::fromVariant(text);
        QString jsText = QString::fromUtf8(doc.toJson(QJsonDocument::Compact));

        QString js = QString(R"(
            (function(){
                try {
                    var payload = %1;
                    var input = document.querySelector('textarea') || document.querySelector('input[type=text]') || document.querySelector('input[role=textbox]');
                    if(!input) {
                        console.log('GEMINI_REPLY:ERROR_NO_INPUT');
                        return;
                    }
                    input.focus();
                    input.value = payload;
                    input.dispatchEvent(new Event('input', {bubbles:true}));
                    input.dispatchEvent(new Event('change', {bubbles:true}));
                    var btn = document.querySelector('button[type=submit]') || document.querySelector('button[aria-label*=\"Send\"]') || document.querySelector('button.send');
                    if(btn) {
                        btn.click();
                        console.log('GEMINI_REPLY:SENT');
                        return;
                    }
                    var form = input.closest('form');
                    if(form) { form.submit(); console.log('GEMINI_REPLY:FORM_SUBMIT'); return; }
                    console.log('GEMINI_REPLY:INPUT_SET_NO_SEND');
                } catch(e) {
                    console.log('GEMINI_REPLY:ERR:'+e.toString());
                }
            })();
        )").arg(jsText);

        m_page->runJavaScript(js);
    }

    void injectReceiveHook() {
        QString hook = R"(
            (function(){
                try {
                    var container = document.querySelector('.response') || document.querySelector('.chat-output') || document.querySelector('.assistant') || document.body;
                    if(!container) {
                        console.log('GEMINI_REPLY:HOOK_NO_CONTAINER');
                        return;
                    }
                    var lastText = '';
                    var observer = new MutationObserver(function(mutations){
                        var text = container.innerText || container.textContent || '';
                        text = text.trim();
                        if(text && text !== lastText) {
                            lastText = text;
                            var out = text.length > 2000 ? text.slice(0,2000) + '...[truncated]' : text;
                            console.log('GEMINI_REPLY:' + out);
                        }
                    });
                    observer.observe(container, {childList:true, subtree:true, characterData:true});
                    console.log('GEMINI_REPLY:HOOKED');
                } catch(e) {
                    console.log('GEMINI_REPLY:HOOK_ERR:'+e.toString());
                }
            })();
        )";
        m_page->runJavaScript(hook);
    }
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName("ExampleOrg");
    QCoreApplication::setApplicationName("GeminiChat");

    ChatWindow w;
    w.resize(900, 600);
    w.show();

    return app.exec();
}

