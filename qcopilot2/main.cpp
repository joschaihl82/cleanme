#include <qapplication.h>
#include <qmainwindow.h>
#include <qwebengineview.h>
#include <qwebenginepage.h>
#include <qurl.h>
#include <qpushbutton.h>
#include <qboxlayout.h>
#include <qdebug.h>
#include <qwidget.h>
#include <qlineedit.h>
#include <qtextedit.h>
#include <qvariant.h>

// define xpath selectors in c++
// xpath is more robust than CSS, but requires more complex injection.
// note: these xpath expressions are highly dependent on the copilot page structure!
const qstring input_xpath = "//textarea[contains(@placeholder, 'ask me anything')]";
const qstring send_button_xpath = "//button[@title='send']";
const qstring output_xpath = "//div[@role='log']/div[last()]//*[contains(@aria-label, 'chat message content')]";


class copilotautomationwindow : public qmainwindow {
    q_object

        public:
                 copilotautomationwindow(qwidget *parent = nullptr) : qmainwindow(parent) {
        setwindowtitle("copilot web automation with qt (xpath)");
        setfixedsize(1024, 768);

        qwidget *centralwidget = new qwidget(this);
        setcentralwidget(centralwidget);

        qhboxlayout *mainlayout = new qhboxlayout(centralwidget);

        webview = new qwebengineview(this);
        webview->load(qurl("https://copilot.microsoft.com/"));
        mainlayout->addwidget(webview, 3);

        qwidget *controlpanel = new qwidget(this);
        qvboxlayout *controllayout = new qvboxlayout(controlpanel);
        mainlayout->addwidget(controlpanel, 1);

        inputfield = new qlineedit(this);
        inputfield->setplaceholdertext("enter your prompt here...");
        controllayout->addwidget(inputfield);

        qpushbutton *sendbutton = new qpushbutton("send prompt", this);
        connect(sendbutton, &qpushbutton::clicked, this, &copilotautomationwindow::sendprompt);
        controllayout->addwidget(sendbutton);

        qpushbutton *getoutputbutton = new qpushbutton("get last output", this);
        connect(getoutputbutton, &qpushbutton::clicked, this, &copilotautomationwindow::getoutput);
        controllayout->addwidget(getoutputbutton);

        outputdisplay = new qtextedit(this);
        outputdisplay->setreadonly(true);
        outputdisplay->setplaceholdertext("ai output will appear here...");
        controllayout->addwidget(outputdisplay);

        controllayout->addstretch(1);
    }

private slots:
    void sendprompt() {
        qstring prompt = inputfield->text().trimmed();
        if (prompt.isempty()) {
            qdebug() << "prompt is empty.";
            return;
        }

        // this is the absolute minimum js bridge needed to find an xpath element and interact with it.
        qstring js_injection = qstring(r"(
                                   function xpath_get(path) {
                                       return document.evaluate(path, document, null, xpathresult.first_ordered_node_type, null).singleNodeValue;
                                   }

                                   var input = xpath_get('%1');
                                   var send = xpath_get('%2');

                                   if (input && send) {
                                       // set value
                                       input.value = `%3`;

                                       // dispatch event (cannot be avoided for modern frameworks)
                                       var event = new Event('input', { bubbles: true });
                                       input.dispatchEvent(event);

                                       // click
                                       send.click();
                                       'success';
                                   } else {
                                       'error: elements not found';
                                   }
                                   )").arg(input_xpath, send_button_xpath, prompt.replace('`', '\\`'));

                               webview->page()->runjavascript(js_injection, [this](const qvariant &result) {
                                       if (result.tostring().contains("error")) {
                                           qdebug() << "error sending prompt:" << result.tostring();
                                       } else {
                                           qdebug() << "prompt sent successfully.";
                                       }
                                   });
    }

    void getoutput() {
        // minimal js to find an xpath element and return its innertext
        qstring js_extraction = qstring(r"(
                                    function xpath_get(path) {
                                        return document.evaluate(path, document, null, xpathresult.first_ordered_node_type, null).singleNodeValue;
                                    }

                                    var output = xpath_get('%1');
                                    if (output) {
                                        // return the text content
                                        output.innerText;
                                    } else {
                                        'error: output element not found';
                                    }
                                    )").arg(output_xpath);

                                webview->page()->runjavascript(js_extraction, [this](const qvariant &result) {
                                        qstring output = result.tostring();
                                        if (output.contains("error")) {
                                            outputdisplay->setplaintext("failed to extract output. check console for errors.");
                                            qdebug() << "error extracting output:" << output;
                                        } else {
                                            outputdisplay->setplaintext(output);
                                            qdebug() << "output extracted successfully.";
                                        }
                                    });
    }

private:
    qwebengineview *webview;
    qlineedit *inputfield;
    qtextedit *outputdisplay;
};

// ... main function remains the same ...

int main(int argc, char *argv[]) {
    qapplication a(argc, argv);

    copilotautomationwindow w;
    w.show();

    return a.exec();
}
