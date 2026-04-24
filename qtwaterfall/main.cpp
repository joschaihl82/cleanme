// main.cpp
#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QImage>
#include <QMutex>
#include <QThread>
#include <QTimer>
#include <QObject>
#include <QFontMetrics>
#include <complex>
#include <vector>
#include <cmath>
#include <alsa/asoundlib.h>
#include <cstring>

// ---------------- FFT (iterative Cooley-Tukey)
using Complex = std::complex<double>;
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

// ---------------- Color mapping: blue->green->yellow->red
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

// ---------------- Waterfall widget with axes, dB scale and carrier markers
class WaterfallWidget : public QWidget {
    Q_OBJECT
public:
    WaterfallWidget(QWidget *parent = nullptr)
        : QWidget(parent),
          sampleRate(192000),
          fftSize(2048),
          minFreq(1000.0),
          maxFreq(96000.0),
          dbMax(0.0),
          dbMin(-100.0)
    {
        // Width in pixels: each 100 Hz -> 1 pixel
        dataWidth = int((maxFreq - minFreq) / 100.0) + 1;
        dataHeight = 512; // waterfall buffer height in pixels
        // Layout margins for axes and legend
        leftMargin = 60;
        bottomMargin = 30;
        rightMargin = 120; // space for color legend
        topMargin = 10;

        // Ensure Format_RGB32 for predictable memory layout
        canvas = QImage(dataWidth, dataHeight, QImage::Format_RGB32);
        canvas.fill(Qt::black);

        setMinimumSize(leftMargin + dataWidth + rightMargin, topMargin + dataHeight + bottomMargin);

        // Default example carriers (Hz)
        carriers = {12000, 24000, 48000};
    }

    void setCarriers(const std::vector<double> &c) {
        carriers = c;
    }

public slots:
    // Efficient pushLine using memmove on raw pixel buffer
    void pushLine(const std::vector<double> &magnitudes) {
        QMutexLocker lock(&mutex);
        if (canvas.isNull()) return;

        // memory layout: QImage::Format_RGB32 -> 4 bytes per pixel (0xFFRRGGBB on little-endian)
        int bytesPerLine = canvas.bytesPerLine();
        uchar *bits = canvas.bits();
        if (!bits) return;

        // Move existing lines down by 1 (from top to bottom: dst starts at second row)
        // dst = row 1 .. last, src = row 0 .. last-1
        // memmove allows overlapping ranges
        memmove(bits + bytesPerLine, bits, size_t(bytesPerLine) * size_t(dataHeight - 1));

        // Fill top row (y = 0) with new magnitudes
        // Each pixel is 4 bytes (Format_RGB32). We'll write QRgb values directly into uint32_t slots.
        uint32_t *rowPtr = reinterpret_cast<uint32_t*>(bits); // points to first pixel of row 0
        int bins = (int)magnitudes.size();
        for (int x = 0; x < dataWidth; ++x) {
            double mag = (x < bins ? magnitudes[x] : 0.0);
            double db = 20.0 * log10(mag + 1e-12);
            double norm = (db - dbMin) / (dbMax - dbMin); // dbMin..dbMax -> 0..1
            if (norm < 0) norm = 0;
            if (norm > 1) norm = 1;
            QRgb c = levelToColor(norm);
            rowPtr[x] = static_cast<uint32_t>(c);
        }
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), Qt::black);

        // draw waterfall image in data area
        QRect dataRect(leftMargin, topMargin, dataWidth, dataHeight);
        {
            QMutexLocker lock(&mutex);
            p.drawImage(dataRect, canvas);
        }

        p.setRenderHint(QPainter::Antialiasing, false);
        // draw border
        p.setPen(QColor(150,150,150));
        p.drawRect(dataRect);

        // draw frequency axis (bottom)
        p.setPen(Qt::white);
        QFontMetrics fm(p.font());
        int ticks = 10;
        for (int i = 0; i <= ticks; ++i) {
            double t = double(i)/double(ticks);
            double freq = minFreq + t * (maxFreq - minFreq);
            int x = leftMargin + int(t * dataWidth);
            p.drawLine(x, topMargin + dataHeight, x, topMargin + dataHeight + 6);
            QString label = QString::number(int(freq/1000.0)) + " k";
            int tw = fm.horizontalAdvance(label);
            p.drawText(x - tw/2, topMargin + dataHeight + 6 + fm.ascent(), label);
        }

        // draw dB axis (left)
        int dbTicks = 8;
        for (int i = 0; i <= dbTicks; ++i) {
            double t = double(i)/double(dbTicks);
            double db = dbMax - t * (dbMax - dbMin);
            int y = topMargin + int(t * dataHeight);
            p.drawLine(leftMargin - 6, y, leftMargin, y);
            QString label = QString::number(int(db));
            int tw = fm.horizontalAdvance(label);
            p.drawText(leftMargin - 8 - tw, y + fm.ascent()/2, label);
        }
        // axis labels
        p.drawText(leftMargin + dataWidth/2 - fm.horizontalAdvance("Frequenz (kHz)")/2,
                   topMargin + dataHeight + bottomMargin - 4, "Frequenz (kHz)");
        p.save();
        p.translate(12, topMargin + dataHeight/2 + fm.horizontalAdvance("dB")/2);
        p.rotate(-90);
        p.drawText(0, 0, "Pegel (dB)");
        p.restore();

        // draw carrier markers (vertical lines) and labels
        p.setPen(QPen(Qt::magenta, 1, Qt::DashLine));
        for (double carrier : carriers) {
            if (carrier < minFreq || carrier > maxFreq) continue;
            double t = (carrier - minFreq) / (maxFreq - minFreq);
            int x = leftMargin + int(t * dataWidth);
            p.drawLine(x, topMargin, x, topMargin + dataHeight);
            QString lab = QString::number(int(carrier/1000.0)) + "k";
            p.drawText(x + 2, topMargin + fm.ascent() + 2, lab);
        }

        // draw color legend on the right (vertical gradient)
        int legendW = 18;
        int legendH = dataHeight;
        int lx = leftMargin + dataWidth + 20;
        int ly = topMargin;
        for (int i = 0; i < legendH; ++i) {
            double t = double(i) / double(legendH-1); // 0 top -> bottom
            double norm = 1.0 - t;
            QRgb c = levelToColor(norm);
            p.setPen(QColor(c));
            p.drawLine(lx, ly + i, lx + legendW, ly + i);
        }
        p.setPen(Qt::white);
        p.drawRect(lx, ly, legendW, legendH);
        // legend ticks
        int legendTicks = 5;
        for (int i = 0; i <= legendTicks; ++i) {
            double t = double(i) / double(legendTicks);
            double db = dbMax - t*(dbMax - dbMin);
            int y = ly + int(t * legendH);
            p.drawLine(lx + legendW + 2, y, lx + legendW + 8, y);
            QString lbl = QString::number(int(db));
            p.drawText(lx + legendW + 10, y + fm.ascent()/2, lbl);
        }

        // draw title
        p.setPen(Qt::white);
        p.drawText(8, 14, "ALSA Wasserfall 1kHz-96kHz  (100 Hz -> 1 px)");
    }

private:
    QImage canvas;
    QMutex mutex;

public:
    int sampleRate;
    int fftSize;
    double minFreq;
    double maxFreq;
    double dbMax;
    double dbMin;
    std::vector<double> carriers;

private:
    int dataWidth;
    int dataHeight;
    int leftMargin;
    int bottomMargin;
    int rightMargin;
    int topMargin;
};

// ---------------- ALSA capture thread
class AlsaReader : public QThread {
    Q_OBJECT
public:
    AlsaReader(int sampleRate, int fftSize, double minFreq, double maxFreq, QObject *parent = nullptr)
        : QThread(parent), sampleRate(sampleRate), fftSize(fftSize), minFreq(minFreq), maxFreq(maxFreq)
    {}

    void stop() {
        QMutexLocker lock(&stopMutex);
        running = false;
    }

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
        snd_pcm_uframes_t frames = fftSize / 2; // read half-fft (50% overlap)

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

        // Buffer to hold samples (int16)
        std::vector<int16_t> buf(frames * channels);

        // circular buffer to accumulate fftSize samples (float)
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
            // convert int16 -> float (-1..1)
            for (int i = 0; i < rc * channels; ++i) {
                sampleBuf.push_back(float(buf[i]) / 32768.0f);
            }
            // when enough samples -> FFT
            while ((int)sampleBuf.size() >= fftSize) {
                std::vector<Complex> x(fftSize);
                for (int i = 0; i < fftSize; ++i) {
                    double w = 0.5 * (1.0 - cos(2.0*M_PI*i/(fftSize-1))); // Hann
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
                // remove half for 50% overlap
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

// ---------------- main
int main(int argc, char **argv) {
    QApplication app(argc, argv);

    // parameters (anpassen falls nötig)
    int sampleRate = 192000; // versuche 192 kHz; ALSA passt ggf. an
    int fftSize = 2048;      // potenz von 2
    double minFreq = 1000.0;
    double maxFreq = 96000.0;

    WaterfallWidget w;
    w.sampleRate = sampleRate;
    w.fftSize = fftSize;
    w.minFreq = minFreq;
    w.maxFreq = maxFreq;
    w.dbMax = 0.0;   // obere dB-Grenze (0 dB)
    w.dbMin = -100.0;// untere dB-Grenze (-100 dB)
    // Beispiel: Trägerfrequenzen markieren (Hz)
    w.setCarriers({11000.0, 15000.0, 24000.0, 48000.0});

    AlsaReader *reader = new AlsaReader(sampleRate, fftSize, minFreq, maxFreq);
    QObject::connect(reader, &AlsaReader::lineReady, &w, &WaterfallWidget::pushLine, Qt::QueuedConnection);

    reader->start();

    w.setWindowTitle("ALSA Wasserfall mit dB-Skala und Trägerkennzeichnung");
    w.show();

    int ret = app.exec();

    reader->stop();
    reader->wait();
    delete reader;
    return ret;
}

#include "main.moc"
