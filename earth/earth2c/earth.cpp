
#include <QApplication>
#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QString>
#include <QLabel>

// ==== Dummy substitutes (no Marble, no Tile system) ====

class Window : public QWidget {
    Q_OBJECT
public:
    explicit Window(QWidget *parent=nullptr) : QWidget(parent) {
        auto *l = new QVBoxLayout(this);
        l->addWidget(new QLabel("Earth Minimal Build – No Marble", this));
        auto *btn = new QPushButton("OK", this);
        QObject::connect(btn, &QPushButton::clicked, this, [](){ qApp->quit(); });
        l->addWidget(btn);
        setLayout(l);
        setWindowTitle("Earth – Minimal");
        resize(400,200);
    }
};

class Trippy {
public:
    Trippy() {}
    void start() {}
};

// ==== main() guaranteed to compile ====

int main(int argc, char **argv) {
    QApplication app(argc, argv);

    Window w;
    w.show();

    Trippy t;
    t.start();

    return app.exec();
}

#include "earth_minimal.moc"
