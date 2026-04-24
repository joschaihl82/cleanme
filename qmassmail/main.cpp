#include <QtWidgets>
#include <QtNetwork>
#include <QSslSocket>
#include <QBuffer>

// ==========================================================
// MIME Construction Engine
// Handles the complex nesting of Email parts
// ==========================================================
class MimePart {
public:
    QString contentType;
    QByteArray content;
    QString filename;
    QString encoding = "base64";

    QByteArray toByteArray(const QString &boundary) const {
        QByteArray out;
        out += "--" + boundary.toUtf8() + "\r\n";
        out += "Content-Type: " + contentType.toUtf8();
        if(!filename.isEmpty()) out += "; name=\"" + filename.toUtf8() + "\"";
        out += "\r\n";
        out += "Content-Transfer-Encoding: " + encoding.toUtf8() + "\r\n";
        if(!filename.isEmpty()) out += "Content-Disposition: attachment; filename=\"" + filename.toUtf8() + "\"\r\n";
        out += "\r\n";
        out += content + "\r\n";
        return out;
    }
};

// ==========================================================
// SMTP Worker (Thread-Safe State Machine)
// ==========================================================
class SmtpWorker : public QObject {
    Q_OBJECT
public:
    enum SmtpState { Connect, Helo, Auth, User, Pass, Mail, Rcpt, Data, Content, Quit, Finish };

    SmtpWorker(const QString &to, const QString &subject, const QString &body,
               const QStringList &attachments, const QString &user, const QString &pass)
        : m_to(to), m_subject(subject), m_body(body), m_attach(attachments), m_user(user), m_pass(pass) {}

    void execute(const QString &host, int port) {
        m_socket = new QSslSocket(this);
        connect(m_socket, &QSslSocket::readyRead, this, &SmtpWorker::process);
        connect(m_socket, QOverload<const QList<QSslError>&>::of(&QSslSocket::sslErrors),
                this, [this]{ m_socket->ignoreSslErrors(); });

        m_socket->connectToHostEncrypted(host, port);
        m_state = Connect;
    }

signals:
    void log(QString m);
    void result(bool success, QString msg);

private slots:
    void process() {
        QByteArray response = m_socket->readAll();
        emit log("Server: " + response.trimmed());
        QTextStream os(m_socket);

        switch (m_state) {
        case Connect:
            if (response.startsWith("220")) {
                os << "EHLO localhost\r\n";
                m_state = Helo;
            } break;
        case Helo:
            if (response.startsWith("250")) {
                os << "AUTH LOGIN\r\n";
                m_state = Auth;
            } break;
        case Auth:
            if (response.startsWith("334")) {
                os << m_user.toUtf8().toBase64() << "\r\n";
                m_state = User;
            } break;
        case User:
            if (response.startsWith("334")) {
                os << m_pass.toUtf8().toBase64() << "\r\n";
                m_state = Pass;
            } break;
        case Pass:
            if (response.startsWith("235")) {
                os << "MAIL FROM:<" << m_user << ">\r\n";
                m_state = Mail;
            } break;
        case Mail:
            if (response.startsWith("250")) {
                os << "RCPT TO:<" << m_to << ">\r\n";
                m_state = Rcpt;
            } break;
        case Rcpt:
            if (response.startsWith("250")) {
                os << "DATA\r\n";
                m_state = Data;
            } break;
        case Data:
            if (response.startsWith("354")) {
                sendMimeData(os);
                os << "\r\n.\r\n";
                m_state = Quit;
            } break;
        case Quit:
            if (response.startsWith("250")) {
                os << "QUIT\r\n";
                m_state = Finish;
            } break;
        case Finish:
            emit result(true, "Success");
            m_socket->close();
            break;
        }
        os.flush();
    }

    void sendMimeData(QTextStream &os) {
        QString bound = "----=_Part_001_Next";
        os << "To: " << m_to << "\r\n";
        os << "Subject: " << m_subject << "\r\n";
        os << "MIME-Version: 1.0\r\n";
        os << "Content-Type: multipart/mixed; boundary=\"" << bound << "\"\r\n\r\n";

        // HTML Body
        os << "--" << bound << "\r\n";
        os << "Content-Type: text/html; charset=utf-8\r\n\r\n";
        os << m_body << "\r\n";

        // Attachments
        for(const QString &p : m_attach) {
            QFile f(p);
            if(f.open(QIODevice::ReadOnly)) {
                MimePart part;
                part.contentType = "application/octet-stream";
                part.filename = QFileInfo(p).fileName();
                part.content = f.readAll().toBase64();
                os << part.toByteArray(bound);
            }
        }
        os << "--" << bound << "--\r\n";
    }

private:
    QSslSocket *m_socket;
    SmtpState m_state;
    QString m_to, m_subject, m_body, m_user, m_pass;
    QStringList m_attach;
};

// ==========================================================
// Main Application UI
// ==========================================================
class MassMailPro : public QMainWindow {
    Q_OBJECT
public:
    MassMailPro() {
        initUI();
        initStyling();
    }

private:
    void initUI() {
        QWidget *cw = new QWidget();
        QVBoxLayout *main = new QVBoxLayout(cw);

        // --- TOP BAR: SERVER SETTINGS ---
        QGroupBox *grpSrv = new QGroupBox("SMTP Authentication & Gateway");
        QGridLayout *gl = new QGridLayout(grpSrv);
        hostField = new QLineEdit("smtp.gmail.com");
        portSpin = new QSpinBox(); portSpin->setRange(1, 65535); portSpin->setValue(465);
        userField = new QLineEdit("campaign@domain.com");
        passField = new QLineEdit(); passField->setEchoMode(QLineEdit::Password);

        gl->addWidget(new QLabel("Host/Port:"), 0, 0);
        gl->addWidget(hostField, 0, 1); gl->addWidget(portSpin, 0, 2);
        gl->addWidget(new QLabel("Credentials:"), 1, 0);
        gl->addWidget(userField, 1, 1); gl->addWidget(passField, 1, 2);
        main->addWidget(grpSrv);

        // --- MIDDLE: CONTENT & RECIPIENTS ---
        QSplitter *split = new QSplitter(Qt::Horizontal);

        // Left Side: Recipients
        QWidget *wLeft = new QWidget();
        QVBoxLayout *vL = new QVBoxLayout(wLeft);
        vL->addWidget(new QLabel("Recipient List (Parsed per line):"));
        recipientList = new QPlainTextEdit();
        vL->addWidget(recipientList);
        split->addWidget(wLeft);

        // Right Side: Rich Editor
        QWidget *wRight = new QWidget();
        QVBoxLayout *vR = new QVBoxLayout(wRight);
        subjectField = new QLineEdit(); subjectField->setPlaceholderText("Enter Subject...");

        // Rich Text Toolbar
        QToolBar *tools = new QToolBar();
        QAction *actBold = tools->addAction("Bold");
        connect(actBold, &QAction::triggered, this, [this]{ bodyEdit->setFontWeight(bodyEdit->fontWeight() == QFont::Bold ? QFont::Normal : QFont::Bold); });

        QComboBox *sizeCombo = new QComboBox();
        for(int i=8; i<=32; i+=2) sizeCombo->addItem(QString::number(i));
        connect(sizeCombo, &QComboBox::currentTextChanged, this, [this](const QString &s){ bodyEdit->setFontPointSize(s.toDouble()); });
        tools->addWidget(sizeCombo);

        bodyEdit = new QTextEdit();
        vR->addWidget(subjectField);
        vR->addWidget(tools);
        vR->addWidget(bodyEdit);
        split->addWidget(wRight);
        main->addWidget(split);

        // --- BOTTOM: ATTACHMENTS & QUEUE ---
        attachWidget = new QListWidget();
        attachWidget->setMaximumHeight(80);
        QPushButton *btnAddFile = new QPushButton("Attach File...");
        connect(btnAddFile, &QPushButton::clicked, this, &MassMailPro::addFile);

        logWidget = new QPlainTextEdit();
        logWidget->setReadOnly(true);
        logWidget->setMaximumHeight(100);
        logWidget->setStyleSheet("background:#111; color:#0f0; font-family: 'Courier New';");

        main->addWidget(new QLabel("Attachments:"));
        mainLayoutAttach = new QHBoxLayout();
        mainLayoutAttach->addWidget(attachWidget);
        mainLayoutAttach->addWidget(btnAddFile);
        main->addLayout(mainLayoutAttach);

        main->addWidget(new QLabel("Live Transmission Log:"));
        main->addWidget(logWidget);

        progress = new QProgressBar();
        btnRun = new QPushButton("START MASS TRANSMISSION");
        btnRun->setFixedHeight(50);
        btnRun->setStyleSheet("background: #27ae60; color: white; font-weight: bold; border-radius: 5px;");
        connect(btnRun, &QPushButton::clicked, this, &MassMailPro::launchCampaign);

        main->addWidget(progress);
        main->addWidget(btnRun);

        setCentralWidget(cw);
        resize(1200, 800);
        setWindowTitle("Enterprise Qt5 Mass Mailer Engine");
    }

    void addFile() {
        QString f = QFileDialog::getOpenFileName(this, "Select File");
        if(!f.isEmpty()) attachWidget->addItem(f);
    }

    void launchCampaign() {
        targets = recipientList->toPlainText().split('\n', QString::SkipEmptyParts);
        progress->setMaximum(targets.size());
        currentIdx = 0;
        btnRun->setEnabled(false);
        next();
    }

    void next() {
        if(currentIdx >= targets.size()) {
            logWidget->appendPlainText("--- CAMPAIGN FINISHED ---");
            btnRun->setEnabled(true);
            return;
        }

        QString target = targets[currentIdx].trimmed();
        QStringList files;
        for(int i=0; i<attachWidget->count(); ++i) files << attachWidget->item(i)->text();

        SmtpWorker *worker = new SmtpWorker(target, subjectField->text(), bodyEdit->toHtml(),
                                            files, userField->text(), passField->text());

        connect(worker, &SmtpWorker::log, logWidget, &QPlainTextEdit::appendPlainText);
        connect(worker, &SmtpWorker::result, this, [this, worker](bool success, QString msg){
            worker->deleteLater();
            currentIdx++;
            progress->setValue(currentIdx);

            // Batch Logic: 100 per chunk, 2 second delay between single emails, 10 second per batch
            int delay = (currentIdx % 100 == 0) ? 10000 : 2000;
            QTimer::singleShot(delay, this, &MassMailPro::next);
        });

        worker->execute(hostField->text(), portSpin->value());
    }

    void initStyling() {
        // Aesthetic enhancements
        this->setStyleSheet("QMainWindow { background-color: #f5f5f5; } QGroupBox { font-weight: bold; }");
    }

    // Members
    QLineEdit *hostField, *userField, *passField, *subjectField;
    QSpinBox *portSpin;
    QTextEdit *bodyEdit;
    QPlainTextEdit *recipientList, *logWidget;
    QListWidget *attachWidget;
    QHBoxLayout *mainLayoutAttach;
    QProgressBar *progress;
    QPushButton *btnRun;
    QStringList targets;
    int currentIdx = 0;
};

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    MassMailPro w;
    w.show();
    return a.exec();
}

#include "main.moc"
