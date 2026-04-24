// main.cpp
#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QThread>
#include <QString>
#include <QProgressBar>
#include <QLabel>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QDialog>
#include <QFormLayout>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QSettings>
#include <QStatusBar>
#include <QScrollBar>
#include <QDateTime>
#include <QDebug>
#include <QMessageBox>
#include <QTextCursor>
#include <QMetaObject>
#include <ctime>

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <map>
#include <random>
#include <deque>

// include necessary headers from the original project
#include "ggml.h"
#include "utils.h"

// --- llama structures (adapted) ---
struct llama_hparams {
    int32_t n_vocab = 32000;
    int32_t n_ctx = 512;
    int32_t n_embd = 4096;
    int32_t n_mult = 256;
    int32_t n_head = 32;
    int32_t n_layer = 32;
    int32_t n_rot = 64;
    int32_t f16 = 1;
};

struct llama_layer {
    struct ggml_tensor *attention_norm = nullptr;
    struct ggml_tensor *wq = nullptr;
    struct ggml_tensor *wk = nullptr;
    struct ggml_tensor *wv = nullptr;
    struct ggml_tensor *wo = nullptr;
    struct ggml_tensor *ffn_norm = nullptr;
    struct ggml_tensor *w1 = nullptr;
    struct ggml_tensor *w2 = nullptr;
    struct ggml_tensor *w3 = nullptr;
};

struct llama_model {
    llama_hparams hparams;
    struct ggml_tensor *tok_embeddings = nullptr;
    struct ggml_tensor *norm = nullptr;
    struct ggml_tensor *output = nullptr;
    std::vector<llama_layer> layers;
    struct ggml_tensor *memory_k = nullptr;
    struct ggml_tensor *memory_v = nullptr;
    struct ggml_context *ctx = nullptr;
    std::map<std::string, struct ggml_tensor *> tensors;
    gpt_vocab vocab;
};

// --- llama function prototypes (to be linked from llama.cpp / utils.cpp) ---
bool llama_model_load(const std::string &fname, llama_model &model, gpt_vocab &vocab, int n_ctx, ggml_type memory_type);
bool llama_eval(llama_model *model, const std::vector<gpt_vocab::id> &tokens, int n_past, int n_threads);
gpt_vocab::id llama_sample_top_p_top_k(const gpt_vocab &vocab, const float *logits, std::deque<gpt_vocab::id> &last_n_tokens, double repeat_penalty, int top_k, double top_p, double temp, std::mt19937 &rng);
std::vector<gpt_vocab::id> llama_tokenize(const gpt_vocab &vocab, const std::string &text, bool bos);

// --- wrappers / utilities ---
llama_model *llama_init_from_file(const char *fname, gpt_params &params) {
    llama_model *model = new llama_model();
    if (!llama_model_load(fname, *model, model->vocab, params.n_ctx, params.memory_f16 ? GGML_TYPE_F16 : GGML_TYPE_F32)) {
        delete model;
        return nullptr;
    }
    if (params.seed == 0) {
        params.seed = static_cast<int32_t>(time(nullptr));
    }
    return model;
}

void llama_free(llama_model *model) {
    if (!model) return;
    if (model->ctx) {
        ggml_free(model->ctx);
        model->ctx = nullptr;
    }
    delete model;
}

std::string get_default_model_path() {
    gpt_params default_params;
    return default_params.model;
}

// --- constants & defaults ---
const QString settings_key_temp = QStringLiteral("gen_temp");
const QString settings_key_topk = QStringLiteral("gen_topk");
const QString settings_key_topp = QStringLiteral("gen_topp");
const QString settings_key_threads = QStringLiteral("sys_threads");

// --- worker class ---
class llmworker : public QObject {
    Q_OBJECT

public:
    explicit llmworker(const gpt_params &params, QObject *parent = nullptr)
        : QObject(parent), m_params(params)
    {
        m_stop_flag.store(false);
        if (m_params.seed == 0) {
            m_rng.seed(static_cast<unsigned int>(time(nullptr)));
        } else {
            m_rng.seed(static_cast<unsigned int>(m_params.seed));
        }
    }

    ~llmworker() override {
        llama_free(m_model);
        m_model = nullptr;
    }

    void update_params(const gpt_params& new_params) {
        m_params.temp = new_params.temp;
        m_params.top_k = new_params.top_k;
        m_params.top_p = new_params.top_p;
        m_params.repeat_penalty = new_params.repeat_penalty;
        m_params.n_threads = new_params.n_threads;
        m_params.n_predict = new_params.n_predict;
        m_params.repeat_last_n = new_params.repeat_last_n;
    }

public slots:
    void load_model() {
        emit log_message(QString::fromStdString("attempting to load model from: " + m_params.model));
        try {
            m_model = llama_init_from_file(m_params.model.c_str(), m_params);
            if (!m_model) {
                emit error_occurred(QStringLiteral("failed to initialize llama_model. file might be missing or corrupt."));
                return;
            }
            emit log_message(QStringLiteral("model loaded successfully."));
            emit model_loaded();
        } catch (const std::exception& e) {
            emit error_occurred(QString::fromStdString(std::string("exception during load: ") + e.what()));
        } catch (...) {
            emit error_occurred(QStringLiteral("unknown exception during model load."));
        }
    }

    void generate(const QString &prompt_text) {
        if (!m_model) {
            emit error_occurred(QStringLiteral("model not loaded!"));
            return;
        }

        m_stop_flag.store(false);
        std::string prompt = prompt_text.toStdString();

        std::vector<gpt_vocab::id> embd_inp = ::llama_tokenize(m_model->vocab, prompt, true);

        int n_ctx = m_model->hparams.n_ctx;
        if (static_cast<int>(embd_inp.size()) > n_ctx - 4) {
            emit error_occurred(QStringLiteral("prompt is too long. max context exceeded."));
            return;
        }

        int n_predict = std::min(m_params.n_predict, n_ctx - static_cast<int>(embd_inp.size()));

        std::vector<gpt_vocab::id> embd = embd_inp;
        int n_past = 0;

        emit generation_started();

        for (int i = 0; i < n_predict; ++i) {
            if (m_stop_flag.load()) break;

            if (!llama_eval(m_model, embd, n_past, m_params.n_threads)) {
                emit error_occurred(QStringLiteral("failed to evaluate transformer (llama_eval failed)."));
                break;
            }

            n_past += static_cast<int>(embd.size());
            embd.clear();

            // get logits pointer from model->output (assumes float)
            float *logits_data = nullptr;
            if (m_model->output && m_model->output->data) {
                logits_data = reinterpret_cast<float *>(m_model->output->data);
            } else {
                emit error_occurred(QStringLiteral("model output tensor missing."));
                break;
            }

            gpt_vocab::id id = 0;
            id = llama_sample_top_p_top_k(
                m_model->vocab,
                logits_data,
                m_last_n_tokens,
                m_params.repeat_penalty,
                m_params.top_k,
                m_params.top_p,
                m_params.temp,
                m_rng
                );

            // maintain last-n tokens buffer
            m_last_n_tokens.push_back(id);
            while (static_cast<int>(m_last_n_tokens.size()) > m_params.repeat_last_n) {
                m_last_n_tokens.pop_front();
            }

            // check for eos (commonly 2 in many tokenizers, but depends on vocab)
            if (id == 2) {
                break;
            }

            embd.push_back(id);

            // convert id to string and emit token
            auto it = m_model->vocab.id_to_token.find(id);
            if (it != m_model->vocab.id_to_token.end()) {
                const std::string &token_str = it->second;
                emit token_generated(QString::fromStdString(token_str));
            } else {
                // fallback: emit a placeholder or nothing
                // emit token_generated(QStringLiteral("<unk>"));
            }
        }

        emit generation_finished();
    }

    void stop() {
        m_stop_flag.store(true);
    }

signals:
    void model_loaded();
    void generation_started();
    void token_generated(const QString &token);
    void generation_finished();
    void error_occurred(const QString &error_msg);
    void log_message(const QString &msg);

private:
    gpt_params m_params;
    llama_model* m_model = nullptr;
    std::atomic<bool> m_stop_flag;
    std::mt19937 m_rng;
    std::deque<gpt_vocab::id> m_last_n_tokens;
};

// --- settings dialog ---
class settingsdialog : public QDialog {
    Q_OBJECT

public:
    explicit settingsdialog(const gpt_params &current, QWidget *parent = nullptr)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("generation parameters"));
        setup_ui(current);
    }

    gpt_params get_params() const { return m_result; }

private:
    void setup_ui(const gpt_params& current) {
        m_result = current;
        QFormLayout *layout = new QFormLayout(this);

        // temperature
        QDoubleSpinBox *sb_temp = new QDoubleSpinBox(this);
        sb_temp->setRange(0.0, 2.0);
        sb_temp->setSingleStep(0.1);
        sb_temp->setValue(current.temp);
        connect(sb_temp, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                [this](double v){ m_result.temp = static_cast<float>(v); });
        layout->addRow(QStringLiteral("temperature:"), sb_temp);

        // top k
        QSpinBox *sb_topk = new QSpinBox(this);
        sb_topk->setRange(1, 1000);
        sb_topk->setValue(current.top_k);
        connect(sb_topk, QOverload<int>::of(&QSpinBox::valueChanged),
                [this](int v){ m_result.top_k = v; });
        layout->addRow(QStringLiteral("top k:"), sb_topk);

        // top p
        QDoubleSpinBox *sb_topp = new QDoubleSpinBox(this);
        sb_topp->setRange(0.0, 1.0);
        sb_topp->setSingleStep(0.05);
        sb_topp->setValue(current.top_p);
        connect(sb_topp, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                [this](double v){ m_result.top_p = static_cast<float>(v); });
        layout->addRow(QStringLiteral("top p:"), sb_topp);

        // threads
        QSpinBox *sb_threads = new QSpinBox(this);
        sb_threads->setRange(1, 32);
        sb_threads->setValue(current.n_threads);
        connect(sb_threads, QOverload<int>::of(&QSpinBox::valueChanged),
                [this](int v){ m_result.n_threads = v; });
        layout->addRow(QStringLiteral("threads:"), sb_threads);

        // predict tokens
        QSpinBox *sb_predict = new QSpinBox(this);
        sb_predict->setRange(1, 2048);
        sb_predict->setValue(current.n_predict);
        connect(sb_predict, QOverload<int>::of(&QSpinBox::valueChanged),
                [this](int v){ m_result.n_predict = v; });
        layout->addRow(QStringLiteral("n predict:"), sb_predict);

        // repeat_last_n
        QSpinBox *sb_repeat = new QSpinBox(this);
        sb_repeat->setRange(1, 1024);
        sb_repeat->setValue(current.repeat_last_n);
        connect(sb_repeat, QOverload<int>::of(&QSpinBox::valueChanged),
                [this](int v){ m_result.repeat_last_n = v; });
        layout->addRow(QStringLiteral("repeat last n:"), sb_repeat);

        // buttons
        QPushButton *btn_ok = new QPushButton(QStringLiteral("OK"), this);
        connect(btn_ok, &QPushButton::clicked, this, &QDialog::accept);
        layout->addWidget(btn_ok);
    }

    gpt_params m_result;
};

// --- main window ---
class mainwindow : public QMainWindow {
    Q_OBJECT

public:
    explicit mainwindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
    {
        load_settings();
        setup_ui();
        setup_thread();
    }

    ~mainwindow() override {
        stop_worker();
        save_settings();
    }

private slots:
    void on_send_clicked() {
        QString input = m_input_edit->text().trimmed();
        if (input.isEmpty()) return;

        append_message("user", input);
        m_input_edit->clear();
        m_send_btn->setEnabled(false);
        m_stop_btn->setEnabled(true);
        m_status_bar->showMessage(QStringLiteral("generating..."));
        m_progress->setRange(0, 0); // indeterminate

        // queued invoke to worker in its thread
        QMetaObject::invokeMethod(m_worker, "generate", Qt::QueuedConnection, Q_ARG(QString, input));
    }

    void on_stop_clicked() {
        m_status_bar->showMessage(QStringLiteral("stopping..."));
        if (m_worker) {
            QMetaObject::invokeMethod(m_worker, "stop", Qt::QueuedConnection);
        }
    }

    void on_settings_clicked() {
        settingsdialog dlg(m_current_params, this);
        if (dlg.exec() == QDialog::Accepted) {
            m_current_params = dlg.get_params();
            if (m_worker) {
                // update worker params in a thread-safe way
                QMetaObject::invokeMethod(this, [this](){
                        if (m_worker) m_worker->update_params(m_current_params);
                    }, Qt::QueuedConnection);
            }
            m_status_bar->showMessage(QStringLiteral("settings updated."), 3000);
        }
    }

    void on_token_generated(const QString &token) {
        m_chat_view->moveCursor(QTextCursor::End);
        m_chat_view->insertPlainText(token);
        m_chat_view->verticalScrollBar()->setValue(m_chat_view->verticalScrollBar()->maximum());
    }

    void on_generation_finished() {
        m_send_btn->setEnabled(true);
        m_stop_btn->setEnabled(false);
        m_progress->setRange(0, 100);
        m_progress->setValue(100);
        m_status_bar->showMessage(QStringLiteral("ready."));
        m_chat_view->append(QString());
    }

    void on_model_loaded() {
        m_status_bar->showMessage(QStringLiteral("model loaded. ready to chat."));
        m_input_edit->setEnabled(true);
        m_send_btn->setEnabled(true);
        m_loading_label->hide();
    }

    void on_worker_log(const QString &msg) {
        qDebug() << "[worker]" << msg;
        m_status_bar->showMessage(msg, 3000);
    }

    void on_worker_error(const QString &err) {
        QMessageBox::critical(this, QStringLiteral("llm error"), err);
        on_generation_finished();
    }

private:
    void setup_ui() {
        QWidget *central = new QWidget(this);
        setCentralWidget(central);
        QVBoxLayout *main_layout = new QVBoxLayout(central);

        // menu bar
        QMenuBar *menu_bar = menuBar();
        QMenu *file_menu = menu_bar->addMenu(QStringLiteral("File"));
        QAction *exit_act = file_menu->addAction(QStringLiteral("Exit"));
        connect(exit_act, &QAction::triggered, this, &QMainWindow::close);

        QMenu *opts_menu = menu_bar->addMenu(QStringLiteral("Options"));
        QAction *settings_act = opts_menu->addAction(QStringLiteral("Generation settings..."));
        connect(settings_act, &QAction::triggered, this, &mainwindow::on_settings_clicked);

        // chat view
        m_chat_view = new QTextBrowser(this);
        m_chat_view->setOpenExternalLinks(false);
        m_chat_view->setStyleSheet("font-size: 14px; padding: 10px;");
        main_layout->addWidget(m_chat_view);

        // loading indicator
        m_loading_label = new QLabel(QStringLiteral("loading model... please wait."), this);
        m_loading_label->setAlignment(Qt::AlignCenter);
        m_loading_label->setStyleSheet("font-weight: bold; color: blue; font-size: 16px;");
        main_layout->addWidget(m_loading_label);

        // input area
        QHBoxLayout *input_layout = new QHBoxLayout();
        m_input_edit = new QLineEdit(this);
        m_input_edit->setPlaceholderText(QStringLiteral("type your message here..."));
        m_input_edit->setEnabled(false);
        connect(m_input_edit, &QLineEdit::returnPressed, this, &mainwindow::on_send_clicked);

        m_send_btn = new QPushButton(QStringLiteral("Send"), this);
        m_send_btn->setEnabled(false);
        connect(m_send_btn, &QPushButton::clicked, this, &mainwindow::on_send_clicked);

        m_stop_btn = new QPushButton(QStringLiteral("Stop"), this);
        m_stop_btn->setEnabled(false);
        connect(m_stop_btn, &QPushButton::clicked, this, &mainwindow::on_stop_clicked);

        input_layout->addWidget(m_input_edit);
        input_layout->addWidget(m_send_btn);
        input_layout->addWidget(m_stop_btn);
        main_layout->addLayout(input_layout);

        // status bar
        m_status_bar = statusBar();
        m_progress = new QProgressBar(this);
        m_progress->setMaximumWidth(200);
        m_status_bar->addPermanentWidget(m_progress);

        resize(900, 700);
        setWindowTitle(QStringLiteral("alpaca qt5 interface - advanced"));
    }

    void setup_thread() {
        m_worker_thread = new QThread(this);

        // create worker without parent so it can be moved to the thread
        m_worker = new llmworker(m_current_params);
        m_worker->moveToThread(m_worker_thread);

        // signals
        connect(m_worker_thread, &QThread::started, m_worker, &llmworker::load_model);
        connect(m_worker, &llmworker::model_loaded, this, &mainwindow::on_model_loaded);
        connect(m_worker, &llmworker::token_generated, this, &mainwindow::on_token_generated);
        connect(m_worker, &llmworker::generation_finished, this, &mainwindow::on_generation_finished);
        connect(m_worker, &llmworker::log_message, this, &mainwindow::on_worker_log);
        connect(m_worker, &llmworker::error_occurred, this, &mainwindow::on_worker_error);

        // cleanup
        connect(m_worker_thread, &QThread::finished, m_worker, &QObject::deleteLater);

        m_worker_thread->start();
    }

    void stop_worker() {
        if (m_worker_thread && m_worker_thread->isRunning()) {
            if (m_worker) {
                QMetaObject::invokeMethod(m_worker, "stop", Qt::QueuedConnection);
            }
            m_worker_thread->quit();
            m_worker_thread->wait(2000);
        }
    }

    void load_settings() {
        QSettings s(QStringLiteral("ggml_gui"), QStringLiteral("alpacaconfig"));
        m_current_params.model = get_default_model_path();

        m_current_params.temp = s.value(settings_key_temp, 0.8).toFloat();
        m_current_params.top_k = s.value(settings_key_topk, 40).toInt();
        m_current_params.top_p = s.value(settings_key_topp, 0.95).toFloat();
        m_current_params.n_threads = s.value(settings_key_threads, 4).toInt();
    }

    void save_settings() {
        QSettings s(QStringLiteral("ggml_gui"), QStringLiteral("alpacaconfig"));
        s.setValue(settings_key_temp, m_current_params.temp);
        s.setValue(settings_key_topk, m_current_params.top_k);
        s.setValue(settings_key_topp, m_current_params.top_p);
        s.setValue(settings_key_threads, m_current_params.n_threads);
    }

    void append_message(const QString &sender, const QString &msg) {
        QString time = QDateTime::currentDateTime().toString("hh:mm:ss");
        QString color = (sender == "user") ? QStringLiteral("#204a87") : QStringLiteral("#ce5c00");
        QString html = QString("<div><b style='color:%1'>[%2] %3:</b> <br>%4</div><br>")
                           .arg(color, time, sender, msg.toHtmlEscaped());
        m_chat_view->append(html);

        if (sender == "user") {
            QString ai_prep = QString("<div><b style='color:#ce5c00'>[%1] ai:</b> </div>")
                                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"));
            m_chat_view->append(ai_prep);
        }
    }

    // UI pointers
    QTextBrowser *m_chat_view = nullptr;
    QLineEdit *m_input_edit = nullptr;
    QPushButton *m_send_btn = nullptr;
    QPushButton *m_stop_btn = nullptr;
    QLabel *m_loading_label = nullptr;
    QProgressBar *m_progress = nullptr;
    QStatusBar *m_status_bar = nullptr;

    // logic pointers
    QThread *m_worker_thread = nullptr;
    llmworker *m_worker = nullptr;
    gpt_params m_current_params;
};

int main(int argc, char *argv[]) {
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication app(argc, argv);

    app.setStyle(QStringLiteral("fusion"));

    mainwindow w;
    w.show();

    return app.exec();
}

#include "main.moc"
