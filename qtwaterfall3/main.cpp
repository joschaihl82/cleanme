// main.cpp
#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QImage>
#include <QMutex>
#include <QThread>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QSlider>
#include <QLabel>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QFontMetrics>
#include <complex>
#include <vector>
#include <cmath>
#include <alsa/asoundlib.h>
#include <cstring>

using Complex = std::complex<double>;

// simple iterative FFT (Cooley-Tukey)
static void fft(std::vector<Complex> &a) {
    const size_t n = a.size();
    if (n <= 1) return;
    size_t j = 0;
    for (size_t i = 1; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        double angle = -2.0 * M_PI / double(len);
        Complex wlen(cos(angle), sin(angle));
        for (size_t i = 0; i < n; i += len) {
            Complex w(1);
            for (size_t k = 0; k < len/2; ++k) {
                Complex u = a[i + k];
                Complex v = a[i + k + len/2] * w;
                a[i + k] = u + v;
                a[i + k + len/2] = u - v;
                w *= wlen;
            }
        }
    }
}

// color map blue->green->yellow->red
static QRgb levelToColor(double norm) {
    if (norm < 0) norm = 0;
    if (norm > 1) norm = 1;
    if (norm <= 0.33) {
        double t = norm / 0.33;
        int r = 0;
        int g = int(255 * t);
        int b = int(255 * (1 - t));
        return qRgb(r,g,b);
    } else if (norm <= 0.66) {
        double t = (norm - 0.33) / 0.33;
        int r = int(255 * t);
        int g = 255;
        int b = 0;
        return qRgb(r,g,b);
    } else {
        double t = (norm - 0.66) / 0.34;
        int r = 255;
        int g = int(255 * (1 - t));
        int b = 0;
        return qRgb(r,g,b);
    }
}

// ---------- WaterfallCanvas: zeichnet die Bilddaten; skaliert beim Paint entsprechend zoom
class WaterfallCanvas : public QWidget {
    Q_OBJECT
public:
    WaterfallCanvas(int dataWidth, int dataHeight, QWidget *parent=nullptr)
        : QWidget(parent), dataWidth(dataWidth), dataHeight(dataHeight), zoomFactor(1.0)
    {
        canvas = QImage(dataWidth, dataHeight, QImage::Format_RGB32);
        canvas.fill(Qt::black);
        setMinimumSize(scaledWidth(), scaledHeight());
    }

    void setDBRange(double dbMin_, double dbMax_) { dbMin = dbMin_; dbMax = dbMax_; }
    void setFreqRange(double minF, double maxF) { minFreq = minF; maxFreq = maxF; }

    // efficient pushLine (memmove)
public slots:
    void pushLine(const std::vector<double> &magnitudes) {
        QMutexLocker lock(&mutex);
        if (canvas.isNull()) return;
        int bytesPerLine = canvas.bytesPerLine();
        uchar *bits = canvas.bits();
        if (!bits) return;
        memmove(bits + bytesPerLine, bits, size_t(bytesPerLine) * size_t(dataHeight - 1));
        uint32_t *rowPtr = reinterpret_cast<uint32_t*>(bits);
        int bins = (int)magnitudes.size();
        for (int x = 0; x < dataWidth; ++x) {
            double mag = (x < bins ? magnitudes[x] : 0.0);
            double db = 20.0 * log10(mag + 1e-12);
            double norm = (db - dbMin) / (dbMax - dbMin);
            if (norm < 0) norm = 0;
            if (norm > 1) norm = 1;
            QRgb c = levelToColor(norm);
            rowPtr[x] = static_cast<uint32_t>(c);
        }
        update(); // repaint scaled image
    }

    // carriers for overlay
    void setCarriers(const std::vector<double> &c) { carriers = c; update(); }

    // zoom control
    void setZoom(double z) {
        if (z <= 0.05) z = 0.05;
        if (z > 8.0) z = 8.0;
        zoomFactor = z;
        resize(scaledWidth(), scaledHeight());
        update();
    }
    double zoom() const { return zoomFactor; }

protected:
    void paintEvent(QPaintEvent *ev) override {
        Q_UNUSED(ev);
        QPainter p(this);
        p.fillRect(rect(), Qt::black);

        // paint scaled waterfall at (leftMargin, topMargin) handled by parent; here full widget = canvas area
        QMutexLocker lock(&mutex);
        if (!canvas.isNull()) {
            // draw scaled image to widget area
            QRect target(0, 0, scaledWidth(), scaledHeight());
            p.drawImage(target, canvas);
        }

        // overlay frequency ticks, db ticks and carriers scaled
        p.setPen(Qt::white);
        QFontMetrics fm(p.font());

        // frequency axis bottom (drawn inside this widget at bottom)
        int ticks = 10;
        for (int i = 0; i <= ticks; ++i) {
            double t = double(i)/double(ticks);
            double freq = minFreq + t * (maxFreq - minFreq);
            int x = int(t * scaledWidth());
            p.drawLine(x, scaledHeight()-1, x, scaledHeight()-1 - 6);
            QString label = QString::number(int(freq/1000.0)) + " k";
            int tw = fm.horizontalAdvance(label);
            p.drawText(x - tw/2, scaledHeight()-1 - 6 - 2, label);
        }

        // db axis left (drawn inside this widget)
        int dbTicks = 8;
        for (int i = 0; i <= dbTicks; ++i) {
            double t = double(i)/double(dbTicks);
            double db = dbMax - t * (dbMax - dbMin);
            int y = int(t * scaledHeight());
            p.drawLine(0, y, 6, y);
            QString label = QString::number(int(db));
            p.drawText(8, y + fm.ascent()/2, label);
        }

        // carriers
        p.setPen(QPen(Qt::magenta, 1, Qt::DashLine));
        for (double carrier : carriers) {
            if (carrier < minFreq || carrier > maxFreq) continue;
            double t = (carrier - minFreq) / (maxFreq - minFreq);
            int x = int(t * scaledWidth());
            p.drawLine(x, 0, x, scaledHeight());
            QString lab = QString::number(int(carrier/1000.0)) + "k";
            p.drawText(x + 2, 12, lab);
        }

        // legend (small)
        int lw = 12;
        int lh = scaledHeight();
        int lx = scaledWidth() + 8;
        for (int i = 0; i < lh; ++i) {
            double t = double(i) / double(lh-1);
            double norm = 1.0 - t;
            QRgb c = levelToColor(norm);
            p.setPen(QColor(c));
            p.drawLine(lx, i, lx + lw, i);
        }
    }

    // allow wheel zoom when ctrl pressed
    void wheelEvent(QWheelEvent *ev) override {
        if (ev->modifiers() & Qt::ControlModifier) {
            double delta = ev->angleDelta().y() / 120.0; // steps
            double factor = 1.0 + 0.12 * delta;
            setZoom(zoomFactor * factor);
            emit zoomChanged(zoomFactor);
            ev->accept();
        } else {
            QWidget::wheelEvent(ev);
        }
    }

private:
    int scaledWidth() const { return int(double(dataWidth) * zoomFactor); }
    int scaledHeight() const { return int(double(dataHeight) * zoomFactor); }

private:
    QImage canvas;
    QMutex mutex;
    int dataWidth;
    int dataHeight;
    double zoomFactor;
    double dbMin = -100.0;
    double dbMax = 0.0;
    double minFreq = 1000.0;
    double maxFreq = 96000.0;
    std::vector<double> carriers;

signals:
    void zoomChanged(double z);
};

// ---------- WaterfallWidgetContainer: enthält Canvas + margins/axes, put into QScrollArea
class WaterfallContainer : public QWidget {
    Q_OBJECT
public:
    WaterfallContainer(int dataWidth, int dataHeight, QWidget *parent=nullptr)
        : QWidget(parent)
    {
        canvas = new WaterfallCanvas(dataWidth, dataHeight, this);
        // layout: left margin reserved for y axis labels etc. But here canvas draws its own axes for simplicity.
        auto lay = new QHBoxLayout(this);
        lay->setContentsMargins(0,0,0,0);
        lay->addWidget(canvas);
        setLayout(lay);
    }

    WaterfallCanvas* getCanvas() { return canvas; }

private:
    WaterfallCanvas *canvas;
};

// ---------- ALSA reader thread (as before)
class AlsaReader : public QThread {
    Q_OBJECT
public:
    AlsaReader(int sampleRate, int fftSize, double minFreq, double maxFreq, QObject *parent = nullptr)
        : QThread(parent), sampleRate(sampleRate), fftSize(fftSize), minFreq(minFreq), maxFreq(maxFreq) {}

    void stop() { QMutexLocker lock(&stopMutex); running = false; }

signals:
    void lineReady(const std::vector<double> &magnitudes);

protected:
    void run() override {
        const char *device = "default";
        snd_pcm_t *pcmHandle = nullptr;
        snd_pcm_hw_params_t *params;
        int dir;
        unsigned int rate = unsigned(sampleRate);
        int channels = 1;
        snd_pcm_uframes_t frames = fftSize / 2;

        if (snd_pcm_open(&pcmHandle, device, SND_PCM_STREAM_CAPTURE, 0) < 0) return;

        snd_pcm_hw_params_alloca(&params);
        snd_pcm_hw_params_any(pcmHandle, params);
        snd_pcm_hw_params_set_access(pcmHandle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(pcmHandle, params, SND_PCM_FORMAT_S16_LE);
        snd_pcm_hw_params_set_channels(pcmHandle, params, channels);
        snd_pcm_hw_params_set_rate_near(pcmHandle, params, &rate, 0);
        snd_pcm_hw_params_set_period_size_near(pcmHandle, params, &frames, &dir);

        if (snd_pcm_hw_params(pcmHandle, params) < 0) {
            snd_pcm_close(pcmHandle);
            return;
        }

        std::vector<int16_t> buf(frames * channels);
        std::vector<float> sampleBuf;
        sampleBuf.reserve(fftSize * 2);

        while (true) {
            {
                QMutexLocker lock(&stopMutex);
                if (!running) break;
            }
            int rc = snd_pcm_readi(pcmHandle, buf.data(), frames);
            if (rc == -EPIPE) {
                snd_pcm_prepare(pcmHandle);
                continue;
            } else if (rc < 0) {
                continue;
            }
            for (int i = 0; i < rc * channels; ++i) sampleBuf.push_back(float(buf[i]) / 32768.0f);

            while ((int)sampleBuf.size() >= fftSize) {
                std::vector<Complex> x(fftSize);
                for (int i = 0; i < fftSize; ++i) {
                    double w = 0.5 * (1.0 - cos(2.0*M_PI*i/(fftSize-1)));
                    x[i] = Complex(sampleBuf[i] * w, 0.0);
                }
                fft(x);
                int half = fftSize/2;
                std::vector<double> mag(half);
                for (int i = 0; i < half; ++i) mag[i] = std::abs(x[i]) / double(fftSize);

                double freqRes = double(sampleRate) / double(fftSize);
                int bins = int((maxFreq - minFreq) / 100.0) + 1;
                std::vector<double> mapped(bins, 0.0);
                for (int b = 0; b < bins; ++b) {
                    double f = minFreq + b * 100.0;
                    int idx = int(round(f / freqRes));
                    if (idx >= 0 && idx < half) mapped[b] = mag[idx];
                }
                emit lineReady(mapped);
                int removeCount = fftSize/2;
                sampleBuf.erase(sampleBuf.begin(), sampleBuf.begin() + removeCount);
            }
        }
        snd_pcm_close(pcmHandle);
    }

private:
    int sampleRate;
    int fftSize;
    double minFreq;
    double maxFreq;
    bool running = true;
    QMutex stopMutex;
};

// ---------- Main UI with scrollbar and zoom slider
int main(int argc, char **argv) {
    QApplication app(argc, argv);

    // parameters
    int sampleRate = 192000;
    int fftSize = 2048;
    double minFreq = 1000.0;
    double maxFreq = 96000.0;
    double dbMax = 0.0;
    double dbMin = -100.0;

    // data width: one pixel per 100 Hz
    int dataWidth = int((maxFreq - minFreq) / 100.0) + 1;
    int dataHeight = 1024; // make taller buffer; scrollbars will appear when zoomed

    QWidget mainWin;
    mainWin.setWindowTitle("Zoom- und Scrollbarer ALSA-Wasserfall");

    QVBoxLayout *mainLay = new QVBoxLayout(&mainWin);

    // Controls: zoom slider + label
    QHBoxLayout *ctlLay = new QHBoxLayout();
    QLabel *zoomLabel = new QLabel("Zoom:");
    QSlider *zoomSlider = new QSlider(Qt::Horizontal);
    zoomSlider->setRange(5, 800); // 0.05x .. 8.0x (mapped)
    zoomSlider->setValue(100); // 1.0x
    QLabel *zoomVal = new QLabel("1.00x");
    ctlLay->addWidget(zoomLabel);
    ctlLay->addWidget(zoomSlider);
    ctlLay->addWidget(zoomVal);
    mainLay->addLayout(ctlLay);

    // Waterfall container inside scroll area
    WaterfallContainer *container = new WaterfallContainer(dataWidth, dataHeight);
    WaterfallCanvas *canvas = container->getCanvas();
    canvas->setDBRange(dbMin, dbMax);
    canvas->setFreqRange(minFreq, maxFreq);
    canvas->setCarriers({11000.0, 15000.0, 24000.0, 48000.0});

    QScrollArea *scroll = new QScrollArea();
    scroll->setWidgetResizable(false); // widget provides its own size via resize()
    scroll->setWidget(container);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mainLay->addWidget(scroll, 1);

    // Hook slider -> zoom
    auto setZoomFromSlider = [&](int val){
        double z = double(val) / 100.0;
        canvas->setZoom(z);
        zoomVal->setText(QString::number(z, 'f', 2) + "x");
        // update scroll widget geometry
        container->resize(canvas->width(), canvas->height());
        container->updateGeometry();
    };
    QObject::connect(zoomSlider, &QSlider::valueChanged, &mainWin, setZoomFromSlider);

    // ctrl+wheel on scroll area: forward to canvas (canvas handles ctrl-wheel zoom)
    // also sync slider when canvas emits zoomChanged
    QObject::connect(canvas, &WaterfallCanvas::zoomChanged, [&](double z){
        int v = int(z * 100.0);
        zoomSlider->blockSignals(true);
        zoomSlider->setValue(v);
        zoomSlider->blockSignals(false);
        zoomVal->setText(QString::number(z, 'f', 2) + "x");
        container->resize(canvas->width(), canvas->height());
    });

    // start ALSA reader
    AlsaReader *reader = new AlsaReader(sampleRate, fftSize, minFreq, maxFreq);
    QObject::connect(reader, &AlsaReader::lineReady, canvas, &WaterfallCanvas::pushLine, Qt::QueuedConnection);
    reader->start();

    mainWin.resize(1000, 600);
    mainWin.show();

    int ret = app.exec();

    reader->stop();
    reader->wait();
    delete reader;
    return ret;
}

#include "main.moc"
