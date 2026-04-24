// main.cpp
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QWebEnginePage>
#include <QUrl>
#include <QTimer>
#include <QDebug>
#include <QWebEngineSettings>
#include <QJsonDocument>
#include <QJsonValue>

class copilot_remote_app : public QMainWindow
{
    Q_OBJECT

public:
    explicit copilot_remote_app(QWidget *parent = nullptr) : QMainWindow(parent),
        output_text_(nullptr),
        input_line_(nullptr),
        send_button_(nullptr),
        headless_page_(nullptr),
        update_timer_(nullptr)
    {
        // window setup
        QWidget *central_widget = new QWidget(this);
        setCentralWidget(central_widget);

        QVBoxLayout *main_layout = new QVBoxLayout(central_widget);
        setFixedSize(800, 600);
        setWindowTitle(tr("Copilot remote control (headless)"));

        // 1. text output area (top)
        output_text_ = new QTextEdit(this);
        output_text_->setReadOnly(true);
        output_text_->setPlaceholderText(tr("Chat output will appear here after loading copilot.microsoft.com..."));
        main_layout->addWidget(output_text_);

        // 2. text input and send button (bottom)
        QHBoxLayout *input_layout = new QHBoxLayout();
        input_line_ = new QLineEdit(this);
        send_button_ = new QPushButton(tr("Send"), this);
        send_button_->setEnabled(false); // disable until page is loaded

        input_layout->addWidget(input_line_);
        input_layout->addWidget(send_button_);
        main_layout->addLayout(input_layout);

        // 3. set up the invisible/headless browser (QWebEnginePage without a view)
        headless_page_ = new QWebEnginePage(this);
        headless_page_->settings()->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
        headless_page_->setUrl(QUrl("https://copilot.microsoft.com"));

        // 4. connect signals and slots
        connect(headless_page_, &QWebEnginePage::loadFinished, this, [this](bool ok) {
            if (ok) {
                output_text_->setPlaceholderText(tr("Page loaded. Enter your message and press Send."));
                send_button_->setEnabled(true);
                qDebug() << "Copilot page finished loading.";

                // start timer to periodically check for new chat output
                if (!update_timer_) {
                    update_timer_ = new QTimer(this);
                    connect(update_timer_, &QTimer::timeout, this, &copilot_remote_app::extract_chat_output);
                    update_timer_->start(1000); // polling every 1 second
                }
            } else {
                output_text_->setPlaceholderText(tr("Error loading copilot.microsoft.com. It might block headless access."));
            }
        });

        // send message on button click or enter key press
        connect(send_button_, &QPushButton::clicked, this, &copilot_remote_app::send_message);
        connect(input_line_, &QLineEdit::returnPressed, this, &copilot_remote_app::send_message);
    }

private slots:
    void send_message()
    {
        QString message = input_line_->text().trimmed();
        if (message.isEmpty()) {
            return;
        }

        // Safely encode the message as a JSON string to avoid JS injection issues
        QJsonValue jsonValue(message);
        QString jsMessage = QJsonDocument::fromVariant(jsonValue.toVariant()).toJson(QJsonDocument::Compact);
        // jsMessage is a quoted JSON string like: "Hello \"there\""

        // JavaScript command to control the remote page
        QString js_command = QString(R"JS(
            (function() {
                try {
                    var msg = %1; // JSON string
                    // find input area and send button (selectors may need adjustment)
                    var input_area = document.getElementById('userInput') || document.querySelector('textarea, input[type=text]');
                    var send_button = document.querySelector('button[data-testid=\"send-button\"]') || document.querySelector('button[type=submit]');

                    if (input_area) {
                        // 1. insert the text
                        input_area.focus();
                        input_area.value = msg.slice(1, -1); // remove surrounding quotes from JSON string

                        // 2. dispatch input events to trigger framework handlers
                        ['input', 'change', 'keyup'].forEach(function(event_name) {
                            var ev;
                            try {
                                ev = new Event(event_name, {bubbles: true});
                            } catch (e) {
                                ev = document.createEvent('Event');
                                ev.initEvent(event_name, true, false);
                            }
                            if (input_area.dispatchEvent) {
                                input_area.dispatchEvent(ev);
                            } else if (input_area.fireEvent) {
                                input_area.fireEvent('on' + event_name, ev);
                            }
                        });

                        // 3. click the send button if found
                        if (send_button) {
                            send_button.click();
                            return true;
                        } else {
                            console.error('send button selector failed. please check the selector.');
                            return false;
                        }
                    } else {
                        console.error('input area not found.');
                        return false;
                    }
                } catch (err) {
                    console.error('exception in injected script:', err);
                    return false;
                }
            })();
        )JS").arg(jsMessage);

        headless_page_->runJavaScript(js_command, [this](const QVariant &result) {
            qDebug() << "message sent. js result:" << result;
            input_line_->clear(); // clear local input after command execution
        });
    }

    void extract_chat_output()
    {
        // JavaScript to extract the content of the main chat container
        const QString js_extract = QString(R"JS(
            (function() {
                try {
                    var chat_view = document.querySelector('div[data-testid=\"chat-view\"]') || document.querySelector('[role=\"main\"]');
                    if (chat_view) {
                        return chat_view.innerHTML;
                    }
                    return null;
                } catch (e) {
                    console.error('extract error', e);
                    return null;
                }
            })();
        )JS");

        headless_page_->runJavaScript(js_extract, [this](const QVariant &result) {
            if (result.isValid() && !result.isNull()) {
                QString html = result.toString();
                if (!html.isEmpty()) {
                    // update the local text output with the remote chat html
                    output_text_->setHtml(html);
                }
            }
        });
    }

private:
    QTextEdit *output_text_;
    QLineEdit *input_line_;
    QPushButton *send_button_;
    QWebEnginePage *headless_page_;
    QTimer *update_timer_;
};

#include "main.moc"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    copilot_remote_app window;
    window.show();

    return app.exec();
}
