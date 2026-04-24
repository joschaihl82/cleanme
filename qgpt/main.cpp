// chat.cpp
// Qt5 GUI wrapper around the llama C API example you provided.
// Build with: qmake or CMake (notes below). Link against Qt5 and your llama library.

#include <QApplication>
#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QThread>
#include <QMutex>
#include <QMetaObject>
#include <QSpinBox>
#include <QMessageBox>

#include <atomic>
#include <memory>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>

extern "C" {
#include "llama.h"
}

// Worker runs llama model operations on a background thread.
class LlamaWorker : public QObject {
    Q_OBJECT
public:
    LlamaWorker() : model(nullptr), ctx(nullptr), smpl(nullptr), initialized(false) {}
    ~LlamaWorker() {
        cleanup();
    }

public slots:
    // Initialize model (called from GUI thread, executed in worker thread)
    void initModel(const QString & modelPath, int n_ctx, int ngl) {
        cleanup();

        // only print errors
        llama_log_set([](enum ggml_log_level level, const char * text, void * /* user_data */) {
            if (level >= GGML_LOG_LEVEL_ERROR) {
                fprintf(stderr, "%s", text);
            }
        }, nullptr);

        ggml_backend_load_all();

        llama_model_params model_params = llama_model_default_params();
        model_params.n_gpu_layers = ngl;

        std::string path = modelPath.toStdString();
        model = llama_model_load_from_file(path.c_str(), model_params);
        if (!model) {
            emit errorOccured(QStringLiteral("Unable to load model: %1").arg(modelPath));
            return;
        }

        const llama_vocab * vocab = llama_model_get_vocab(model);

        llama_context_params ctx_params = llama_context_default_params();
        ctx_params.n_ctx = n_ctx;
        ctx_params.n_batch = n_ctx;

        ctx = llama_init_from_model(model, ctx_params);
        if (!ctx) {
            emit errorOccured(QStringLiteral("Failed to create llama_context"));
            return;
        }

        smpl = llama_sampler_chain_init(llama_sampler_chain_default_params());
        llama_sampler_chain_add(smpl, llama_sampler_init_min_p(0.05f, 1));
        llama_sampler_chain_add(smpl, llama_sampler_init_temp(0.8f));
        llama_sampler_chain_add(smpl, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));

        vocabPtr = vocab;
        initialized = true;
        emit initializedChanged(true);
        emit appendText(QStringLiteral("[model loaded]\n"));
    }

    // Generate text for a prompt (called from GUI thread, executed in worker thread)
    void generatePrompt(const QString & promptQ) {
        if (!initialized) {
            emit errorOccured(QStringLiteral("Model not initialized"));
            return;
        }
        std::string prompt = promptQ.toStdString();

        // Helper: tokenize prompt
        const bool is_first = llama_memory_seq_pos_max(llama_get_memory(ctx), 0) == -1;
        const int n_prompt_tokens = -llama_tokenize(vocabPtr, prompt.c_str(), prompt.size(), NULL, 0, is_first, true);
        if (n_prompt_tokens <= 0) {
            emit errorOccured(QStringLiteral("Failed to tokenize prompt"));
            return;
        }
        std::vector<llama_token> prompt_tokens(n_prompt_tokens);
        if (llama_tokenize(vocabPtr, prompt.c_str(), prompt.size(), prompt_tokens.data(), prompt_tokens.size(), is_first, true) < 0) {
            emit errorOccured(QStringLiteral("Failed to tokenize prompt (2)"));
            return;
        }

        // Prepare batch
        llama_batch batch = llama_batch_get_one(prompt_tokens.data(), prompt_tokens.size());
        llama_token new_token_id;

        // We'll accumulate response and emit partial updates
        std::string response;

        while (true) {
            int n_ctx_total = llama_n_ctx(ctx);
            int n_ctx_used = llama_memory_seq_pos_max(llama_get_memory(ctx), 0) + 1;
            if (n_ctx_used + batch.n_tokens > n_ctx_total) {
                emit errorOccured(QStringLiteral("Context size exceeded"));
                break;
            }

            int ret = llama_decode(ctx, batch);
            if (ret != 0) {
                emit errorOccured(QStringLiteral("Failed to decode"));
                break;
            }

            new_token_id = llama_sampler_sample(smpl, ctx, -1);

            if (llama_vocab_is_eog(vocabPtr, new_token_id)) {
                break;
            }

            char buf[256];
            int n = llama_token_to_piece(vocabPtr, new_token_id, buf, sizeof(buf), 0, true);
            if (n < 0) {
                emit errorOccured(QStringLiteral("Failed to convert token to piece"));
                break;
            }
            std::string piece(buf, n);
            response += piece;

            // Emit partial text to GUI (thread-safe via signal)
            emit appendText(QString::fromStdString(piece));

            // Next batch
            batch = llama_batch_get_one(&new_token_id, 1);
        }

        // Add final newline and signal completion
        emit appendText(QStringLiteral("\n"));
        // Save assistant message into internal chat memory using llama chat template
        // For simplicity we don't maintain full message vector here; the original example used templates.
        emit generationFinished(QString::fromStdString(response));
    }

signals:
    void appendText(const QString & text);
    void errorOccured(const QString & message);
    void initializedChanged(bool ok);
    void generationFinished(const QString & response);

private:
    void cleanup() {
        if (smpl) {
            llama_sampler_free(smpl);
            smpl = nullptr;
        }
        if (ctx) {
            llama_free(ctx);
            ctx = nullptr;
        }
        if (model) {
            llama_model_free(model);
            model = nullptr;
        }
        initialized = false;
    }

    llama_model * model;
    llama_context * ctx;
    llama_sampler * smpl;
    const llama_vocab * vocabPtr;
    bool initialized;
};

// GUI application
class ChatWindow : public QWidget {
    Q_OBJECT
public:
    ChatWindow(QWidget * parent = nullptr) : QWidget(parent) {
        setWindowTitle("Llama Chat (Qt5)");
        resize(800, 600);

        QVBoxLayout * mainLayout = new QVBoxLayout(this);

        // Top controls
        QHBoxLayout * topLayout = new QHBoxLayout();
        modelLabel = new QLabel("Model: <none>");
        QPushButton * btnOpen = new QPushButton("Open Model");
        topLayout->addWidget(modelLabel);
        topLayout->addWidget(btnOpen);

        topLayout->addWidget(new QLabel("Context"));
        ctxSpin = new QSpinBox();
        ctxSpin->setRange(256, 65536);
        ctxSpin->setValue(2048);
        topLayout->addWidget(ctxSpin);

        topLayout->addWidget(new QLabel("GPU layers"));
        nglSpin = new QSpinBox();
        nglSpin->setRange(0, 4096);
        nglSpin->setValue(99);
        topLayout->addWidget(nglSpin);

        QPushButton * btnLoad = new QPushButton("Load");
        topLayout->addWidget(btnLoad);

        mainLayout->addLayout(topLayout);

        // Chat display
        chatView = new QTextEdit();
        chatView->setReadOnly(true);
        mainLayout->addWidget(chatView);

        // Input area
        QHBoxLayout * inputLayout = new QHBoxLayout();
        inputEdit = new QLineEdit();
        QPushButton * sendBtn = new QPushButton("Send");
        inputLayout->addWidget(inputEdit);
        inputLayout->addWidget(sendBtn);
        mainLayout->addLayout(inputLayout);

        // Worker thread
        worker = new LlamaWorker();
        workerThread = new QThread(this);
        worker->moveToThread(workerThread);
        connect(workerThread, &QThread::finished, worker, &QObject::deleteLater);
        workerThread->start();

        // Wire up signals/slots
        connect(btnOpen, &QPushButton::clicked, this, &ChatWindow::onOpenModel);
        connect(btnLoad, &QPushButton::clicked, this, &ChatWindow::onLoadModel);
        connect(sendBtn, &QPushButton::clicked, this, &ChatWindow::onSend);
        connect(inputEdit, &QLineEdit::returnPressed, this, &ChatWindow::onSend);

        connect(worker, &LlamaWorker::appendText, this, &ChatWindow::appendText);
        connect(worker, &LlamaWorker::errorOccured, this, &ChatWindow::onWorkerError);
        connect(worker, &LlamaWorker::initializedChanged, this, &ChatWindow::onInitializedChanged);
        connect(worker, &LlamaWorker::generationFinished, this, &ChatWindow::onGenerationFinished);

        modelPath.clear();
        sendBtn->setEnabled(false);
        btnLoad->setEnabled(true);
    }

    ~ChatWindow() override {
        workerThread->quit();
        workerThread->wait();
    }

private slots:
    void onOpenModel() {
        QString file = QFileDialog::getOpenFileName(this, "Open model file", QString(), "Model files (*.gguf *.bin);;All files (*)");
        if (!file.isEmpty()) {
            modelPath = file;
            modelLabel->setText(QStringLiteral("Model: %1").arg(file));
        }
    }

    void onLoadModel() {
        if (modelPath.isEmpty()) {
            QMessageBox::warning(this, "No model", "Please select a model file first.");
            return;
        }
        chatView->append("[loading model...]");
        // Call worker->initModel on worker thread
        QMetaObject::invokeMethod(worker, "initModel", Qt::QueuedConnection,
                                  Q_ARG(QString, modelPath),
                                  Q_ARG(int, ctxSpin->value()),
                                  Q_ARG(int, nglSpin->value()));
    }

    void onSend() {
        QString prompt = inputEdit->text().trimmed();
        if (prompt.isEmpty()) return;
        // Display user message
        chatView->append(QStringLiteral("<b>User:</b> %1").arg(prompt));
        inputEdit->clear();

        // Call worker->generatePrompt on worker thread
        QMetaObject::invokeMethod(worker, "generatePrompt", Qt::QueuedConnection,
                                  Q_ARG(QString, prompt));
    }

    void appendText(const QString & text) {
        // Append generated text as assistant streaming output
        // We avoid adding a new line for each small chunk; just append raw text.
        chatView->moveCursor(QTextCursor::End);
        chatView->insertPlainText(text);
        chatView->moveCursor(QTextCursor::End);
    }

    void onWorkerError(const QString & msg) {
        chatView->append(QStringLiteral("\n[error] %1\n").arg(msg));
    }

    void onInitializedChanged(bool ok) {
        if (ok) {
            chatView->append("[model initialized]");
        } else {
            chatView->append("[model not initialized]");
        }
    }

    void onGenerationFinished(const QString & response) {
        // Add assistant message header and keep the streamed text already appended
        chatView->append(QStringLiteral("\n<b>Assistant finished.</b>\n"));
    }

private:
    QLabel * modelLabel;
    QTextEdit * chatView;
    QLineEdit * inputEdit;
    QSpinBox * ctxSpin;
    QSpinBox * nglSpin;

    QString modelPath;

    LlamaWorker * worker;
    QThread * workerThread;
};

#include "main.moc"

int main(int argc, char ** argv) {
    QApplication app(argc, argv);

    ChatWindow w;
    w.show();

    return app.exec();
}

#include <QObject>
