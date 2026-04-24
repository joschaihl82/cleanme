// main.cpp - Qt controller without injecting any JavaScript
// Build: qmake project must include: QT += widgets webenginewidgets webchannel
// Ensure qmake/moc runs; file ends with #include "main.moc"

#include <QApplication>
#include <QMainWindow>
#include <QToolBar>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QLabel>
#include <QStatusBar>
#include <QUrl>
#include <QClipboard>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QRegularExpression>
#include <functional>
#include <QJsonDocument>

    class WebController : public QObject {
    Q_OBJECT
public:
    explicit WebController(QWebEngineView* view, QObject* parent = nullptr)
        : QObject(parent),
        m_view(view),
        m_pollAttempts(0),
        m_maxPollAttempts(20),
        m_pollIntervalMs(1000),
        m_backoffFactor(1)
    {
        if (m_view && m_view->page()) {
            connect(m_view->page(), &QWebEnginePage::loadFinished, this, &WebController::onLoadFinished);
        }
        connect(&m_pollTimer, &QTimer::timeout, this, &WebController::onPollTimeout);
    }

    void loadUrl(const QUrl& url){
        emit logMessage(QStringLiteral("Loading %1").arg(url.toString()));
        if(m_view) m_view->load(url);
    }

    // Set text by clipboard + synthetic paste + Enter
    void setInputAndSend(const QString& text){
        if(!m_view || !m_view->page()){
            emit errorOccurred("No page available");
            return;
        }

        // Put text on clipboard
        QClipboard *cb = QGuiApplication::clipboard();
        const QString prev = cb->text();
        cb->setText(text);

        // Focus the view and simulate paste + Enter
        m_view->setFocus();
        // Give focus a moment
        QTimer::singleShot(120, this, [this, prev](){
        // Simulate Ctrl+V (or Meta on macOS)
#ifdef Q_OS_MAC
            Qt::KeyboardModifiers pasteMod = Qt::MetaModifier;
#else
                Qt::KeyboardModifiers pasteMod = Qt::ControlModifier;
#endif \
    // Paste
            QKeyEvent pressV(QEvent::KeyPress, Qt::Key_V, pasteMod);
            QGuiApplication::sendEvent(m_view, &pressV);
            QKeyEvent releaseV(QEvent::KeyRelease, Qt::Key_V, pasteMod);
            QGuiApplication::sendEvent(m_view, &releaseV);

            // Small delay then Enter
            QTimer::singleShot(80, this, [this, prev](){
                QKeyEvent pressEnter(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QGuiApplication::sendEvent(m_view, &pressEnter);
                QKeyEvent releaseEnter(QEvent::KeyRelease, Qt::Key_Return, Qt::NoModifier);
                QGuiApplication::sendEvent(m_view, &releaseEnter);

                // restore clipboard after a short delay
                QTimer::singleShot(200, this, [prev](){
                    QGuiApplication::clipboard()->setText(prev);
                });

                emit logMessage("Simulated paste + Enter");
                startPolling();
            });
        });
    }

    // Discovery by parsing HTML for common input elements
    void runDiscovery(std::function<void(const QVariant&)> cb){
        if(!m_view || !m_view->page()){ if(cb) cb(QVariant()); return; }
        m_view->page()->toHtml([cb](const QString &html){
            QVariantList out;
            // find textarea
            QRegularExpression rx("(?:<textarea[^>]*>)([\\s\\S]*?)(?:</textarea>)", QRegularExpression::CaseInsensitiveOption);
            auto it = rx.globalMatch(html);
            while(it.hasNext()){
                auto m = it.next();
                QVariantMap e;
                e["type"] = "textarea";
                e["sample"] = m.captured(1).left(120);
                out << e;
            }
            // find input type=text
            QRegularExpression rx2("<input[^>]*type\\s*=\\s*['\"]?text['\"]?[^>]*>", QRegularExpression::CaseInsensitiveOption);
            it = rx2.globalMatch(html);
            while(it.hasNext()){
                auto m = it.next();
                QVariantMap e;
                e["type"] = "input_text";
                e["html"] = m.captured(0).left(200);
                out << e;
            }
            // find contenteditable attributes
            QRegularExpression rx3("<([a-z0-9]+)[^>]*contenteditable\\s*=\\s*['\"]?true['\"]?[^>]*>([\\s\\S]*?)</\\1>", QRegularExpression::CaseInsensitiveOption);
            it = rx3.globalMatch(html);
            while(it.hasNext()){
                auto m = it.next();
                QVariantMap e;
                e["type"] = "contenteditable";
                e["tag"] = m.captured(1);
                e["sample"] = m.captured(2).left(120);
                out << e;
            }
            if(cb) cb(QVariant::fromValue(out));
        });
    }

signals:
    void logMessage(const QString&);
    void outputReceived(const QString&);
    void errorOccurred(const QString&);

private slots:
    void onLoadFinished(bool ok){
        if(!ok){
            emit errorOccurred("Page failed to load");
            return;
        }
        emit logMessage("Page loaded");
    }

    void onPollTimeout(){
        m_pollAttempts++;
        if(!m_view || !m_view->page()){
            emit errorOccurred("No page while polling");
            stopPolling();
            return;
        }

        // Use plain text extraction and heuristics to find last large block
        m_view->page()->toPlainText([this](const QString &text){
            // Heuristic: split into lines/paragraphs and pick the last paragraph > 80 chars
            QStringList parts = text.split(QRegularExpression("\\n{1,}"), Qt::SkipEmptyParts);
            for(int i = parts.size()-1; i>=0; --i){
                QString p = parts.at(i).trimmed();
                if(p.length() > 80){
                    m_lastResponse = p;
                    emit outputReceived(QStringLiteral("response_length:%1").arg(p.length()));
                    stopPolling();
                    return;
                }
            }

            if(m_pollAttempts >= m_maxPollAttempts){
                emit errorOccurred(QStringLiteral("No output after %1 attempts").arg(m_maxPollAttempts));
                stopPolling();
            } else {
                m_backoffFactor = qMin(m_backoffFactor * 2, 8);
                int nextInterval = m_pollIntervalMs * m_backoffFactor;
                m_pollTimer.setInterval(nextInterval);
                emit logMessage(QStringLiteral("No output yet, next interval %1ms").arg(nextInterval));
            }
        });
    }

private:
    QWebEngineView* m_view;
    QTimer m_pollTimer;
    int m_pollAttempts;
    int m_maxPollAttempts;
    int m_pollIntervalMs;
    int m_backoffFactor;
    QString m_lastResponse;

    void startPolling(){ m_pollAttempts = 0; m_backoffFactor = 1; m_pollTimer.start(m_pollIntervalMs); }
    void stopPolling(){ if(m_pollTimer.isActive()) m_pollTimer.stop(); }
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(){
        setWindowTitle("Qt Controller - no JS");
        resize(900,420);

        m_view = new QWebEngineView(this);
        m_view->hide();

        m_controller = new WebController(m_view, this);

        QToolBar* tb = addToolBar("Main");
        tb->addWidget(new QLabel("URL"));
        m_url = new QLineEdit(QStringLiteral("https://copilot.microsoft.com"), this);
        tb->addWidget(m_url);
        QPushButton* loadBtn = new QPushButton(QStringLiteral("Load"), this);
        tb->addWidget(loadBtn);
        tb->addSeparator();
        tb->addWidget(new QLabel("Message"));
        m_input = new QLineEdit(this);
        tb->addWidget(m_input);
        QPushButton* sendBtn = new QPushButton(QStringLiteral("Send"), this);
        tb->addWidget(sendBtn);
        QPushButton* discoverBtn = new QPushButton(QStringLiteral("Discover"), this);
        tb->addWidget(discoverBtn);

        QWidget* central = new QWidget(this);
        QVBoxLayout* v = new QVBoxLayout(central);
        m_log = new QPlainTextEdit(this);
        m_log->setReadOnly(true);
        v->addWidget(m_log);
        setCentralWidget(central);

        connect(loadBtn, &QPushButton::clicked, this, [this](){ m_controller->loadUrl(QUrl(m_url->text())); });
        connect(sendBtn, &QPushButton::clicked, this, [this](){ if(!m_input->text().isEmpty()) m_controller->setInputAndSend(m_input->text()); });
        connect(discoverBtn, &QPushButton::clicked, this, [this](){
            m_log->appendPlainText("Running discovery...");
            m_controller->runDiscovery([this](const QVariant &res){
                m_log->appendPlainText("Discovery result:");
                m_log->appendPlainText(QJsonDocument::fromVariant(res).toJson(QJsonDocument::Compact));
            });
        });

        connect(m_controller, &WebController::logMessage, this, [this](const QString& s){ m_log->appendPlainText(s); statusBar()->showMessage(s,3000); });
        connect(m_controller, &WebController::outputReceived, this, [this](const QString& summary){ m_log->appendPlainText(QStringLiteral("[OUTPUT] %1").arg(summary)); statusBar()->showMessage("Output received",4000); });
        connect(m_controller, &WebController::errorOccurred, this, [this](const QString& e){ m_log->appendPlainText(QStringLiteral("[ERROR] %1").arg(e)); statusBar()->showMessage(e,6000); });

        m_controller->loadUrl(QUrl(m_url->text()));
    }

private:
    QWebEngineView* m_view;
    WebController* m_controller;
    QLineEdit* m_url;
    QLineEdit* m_input;
    QPlainTextEdit* m_log;
};

int main(int argc, char** argv){
    qputenv("QTWEBENGINE_REMOTE_DEBUGGING", QByteArray("9222"));
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}

#include "main.moc"
