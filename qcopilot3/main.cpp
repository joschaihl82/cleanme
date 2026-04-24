// main.cpp
#include <QApplication>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QVariant>

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("Copilot Extract + Inject (match full send-button classes)");
    QVBoxLayout* mainLayout = new QVBoxLayout(&window);

    // Visible HTML view at top
    QWebEngineView* visibleView = new QWebEngineView;
    visibleView->setMinimumHeight(360);
    mainLayout->addWidget(visibleView);

    // Input row: text input and Send button
    QHBoxLayout* inputRow = new QHBoxLayout;
    QLineEdit* input = new QLineEdit;
    input->setPlaceholderText("Type message...");
    QPushButton* sendBtn = new QPushButton("Send");
    inputRow->addWidget(input);
    inputRow->addWidget(sendBtn);
    mainLayout->addLayout(inputRow);

    // Headless page to fetch and extract the div
    QWebEngineProfile* profile = new QWebEngineProfile(&window);
    QWebEnginePage* headlessPage = new QWebEnginePage(profile, &window);

    QObject::connect(headlessPage, &QWebEnginePage::loadFinished, [&](bool ok){
        if (!ok) {
            visibleView->setHtml("<p><b>Error loading remote page</b></p>");
            return;
        }

        // Extract the target container's outerHTML
        QString jsExtract = R"(
            (function(){
                const sel = '.order-1.flex.w-full.flex-col.gap-2.sm\\:top-0.sm\\:h-full.sm\\:justify-center';
                const el = document.querySelector(sel);
                return el ? el.outerHTML : null;
            })();
        )";

        headlessPage->runJavaScript(jsExtract, [visibleView](const QVariant &result){
            if (!result.isValid() || result.isNull()) {
                visibleView->setHtml("<p><b>Target element not found</b></p>");
            } else {
                QString html = QString(
                                   "<!doctype html>"
                                   "<html><head><meta charset='utf-8'>"
                                   "<style>body{font-family:system-ui,Segoe UI,Roboto,Arial; padding:8px;}</style>"
                                   "</head><body>%1</body></html>"
                                   ).arg(result.toString());
                visibleView->setHtml(html);
            }
        });
    });

    headlessPage->load(QUrl("https://copilot.microsoft.com"));

    // Full class list for the remote "send" button (as provided)
    const QString sendButtonClassString = QStringLiteral(
        "relative flex items-center text-foreground-250 fill-foreground-250 "
        "active:text-foreground-350 active:fill-foreground-350 "
        "dark:text-foreground-750 dark:fill-foreground-750 "
        "dark:active:text-foreground-650 dark:active:fill-foreground-650 "
        "shadow-sm bg-background-800 safe-hover:bg-black active:bg-background-750 "
        "dark:bg-muted-400 dark:safe-hover:bg-muted-450 dark:active:bg-muted-400/80 "
        "text-sm justify-center size-9 after:rounded-xl after:absolute after:inset-0 "
        "after:pointer-events-none after:border after:border-transparent "
        "after:contrast-more:border-2 outline-2 outline-offset-1 focus-visible:z-[1] "
        "focus-visible:outline focus-visible:outline-stroke-900 rounded-2xl"
        );

    // When Send is clicked locally: inject text into textarea#userInput and click remote send button
    QObject::connect(sendBtn, &QPushButton::clicked, [=]() {
        QString text = input->text();
        // Escape backslashes and single quotes for JS string literal
        QString escaped = text;
        escaped.replace("\\", "\\\\");
        escaped.replace("'", "\\'");

        // Build JS that:
        // 1) sets textarea#userInput value and dispatches input/change events
        // 2) finds a button element whose classList contains ALL tokens from sendButtonClassString
        // 3) clicks that button
        QString js = QString(R"(
            (function(){
                // 1) set textarea value
                const ta = document.getElementById('userInput') || document.querySelector('textarea#userInput, textarea[name=\"userInput\"], input#userInput');
                if (ta) {
                    ta.focus && ta.focus();
                    ta.value = '%1';
                    ta.dispatchEvent(new Event('input', {bubbles:true}));
                    ta.dispatchEvent(new Event('change', {bubbles:true}));
                    // For frameworks that use input event listeners
                    ta.dispatchEvent(new Event('input', {bubbles:true, cancelable:true}));
                }

                // 2) find the send button by matching all classes
                const classString = '%2';
                const required = classString.split(/\\s+/).filter(Boolean);

                // Search candidate elements (buttons and elements with role=button)
                const candidates = Array.from(document.querySelectorAll('button, [role=\"button\"], div, span'));
                function matchesAllClasses(el) {
                    if (!el.classList || el.classList.length === 0) return false;
                    for (let i=0;i<required.length;i++){
                        const cls = required[i];
                        // classList.contains works with exact class names (including colons/slashes)
                        if (!el.classList.contains(cls)) return false;
                    }
                    return true;
                }

                let found = null;
                for (let el of candidates) {
                    if (matchesAllClasses(el)) { found = el; break; }
                }

                // If not found, try a relaxed match: element contains the first 3 tokens (fallback)
                if (!found) {
                    const firstTokens = required.slice(0, 3);
                    for (let el of candidates) {
                        let ok = true;
                        for (let t of firstTokens) {
                            if (!el.classList.contains(t)) { ok = false; break; }
                        }
                        if (ok) { found = el; break; }
                    }
                }

                if (found) {
                    // dispatch pointer/mouse events to better simulate a real click
                    try {
                        found.dispatchEvent(new MouseEvent('pointerdown', {bubbles:true}));
                        found.dispatchEvent(new MouseEvent('pointerup', {bubbles:true}));
                        found.click();
                    } catch(e) {
                        try { found.click(); } catch(e2) {}
                    }
                    return 'CLICKED';
                } else {
                    return 'NOT_FOUND';
                }
            })();
        )").arg(escaped, sendButtonClassString);

        visibleView->page()->runJavaScript(js, [visibleView](const QVariant &result){
            if (result.isValid()) {
                QString r = result.toString();
                if (r == "NOT_FOUND") {
                    // show a small red note in the visible view if button not found
                    QString noteJs = R"(
                        (function(){
                            const n = document.createElement('div');
                            n.style.color = 'red';
                            n.style.marginTop = '8px';
                            n.textContent = 'Send button with the full class set was not found in the extracted fragment.';
                            document.body.appendChild(n);
                        })();
                    )";
                    visibleView->page()->runJavaScript(noteJs);
                }
            }
        });
    });

    window.resize(1000, 700);
    window.show();
    return app.exec();
}
