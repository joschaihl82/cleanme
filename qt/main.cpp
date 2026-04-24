/*
 dj.cpp
 Vollständige DJ-Probe mit:
  - Qt GUI (2 SpectrogramWidgets, Play/Pause pro Deck, Crossfader)
  - MP3-Tabelle aus /dat/Musik unter den Plattenspielern mit Spalten:
      Filename | Path | Bitrate | SampleRate | Channels | Duration | BPM
  - Chrom-ähnliche Plattenteller-Hintergründe
  - Spectrogram-Widget mit einstellbaren Farbverläufen
  - mpg123 Decoder, ALSA Playback (period=512, periods=3)
  - Echtzeit-Hilfen (mlockall, SCHED_FIFO, CPU affinity) - erfordern Rechte
 Note: Dieses Beispiel ist ein Prototyp. Für Produktion sind umfassende Fehlerbehandlung,
 Thread-Safety-, Performance- und UX-Verbesserungen erforderlich.
*/

#include <QtWidgets>
#include <thread>
#include <atomic>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <cmath>
#include <complex>
#include <valarray>
#include <mpg123.h>
#include <alsa/asoundlib.h>

#include <sys/mman.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

// --------------------------- FFT (kompakt) ---------------------------
using Complex = std::complex<double>;
using CArray = std::valarray<Complex>;

static void fft_rec(CArray& x) {
    const size_t N = x.size();
    if (N <= 1) return;
    CArray even = x[std::slice(0, N/2, 2)];
    CArray odd  = x[std::slice(1, N/2, 2)];
    fft_rec(even);
    fft_rec(odd);
    for (size_t k=0;k<N/2;k++) {
        Complex t = std::polar(1.0, -2.0*M_PI*k/N) * odd[k];
        x[k] = even[k] + t;
        x[k+N/2] = even[k] - t;
    }
}

static void fft_real(const std::vector<float>& in, std::vector<float>& out_mag) {
    size_t N = 1; while (N < in.size()) N <<= 1;
    CArray data(N);
    for (size_t i=0;i<in.size();++i) data[i] = Complex(in[i],0);
    for (size_t i=in.size(); i<N; ++i) data[i] = Complex(0,0);
    fft_rec(data);
    out_mag.resize(N/2);
    for (size_t i=0;i<N/2;++i) out_mag[i] = std::abs(data[i]);
}

// --------------------------- SpectrogramWidget ---------------------------
class SpectrogramWidget : public QWidget {
    Q_OBJECT
public:
    SpectrogramWidget(QWidget* parent=nullptr)
        : QWidget(parent), fftSize(1024) {
        const int W = 800, H = 256;
        img = QImage(W,H,QImage::Format_RGB32);
        img.fill(Qt::black);
        audioBuf.resize(fftSize, 0.0f);
        setMinimumSize(400, 128);
        // default gradient
        gradTop = QColor(234,246,255);
        gradMid = QColor(101,184,230);
        gradLow = QColor(20,60,100);
    }

    void setGradientColors(const QColor& top, const QColor& mid, const QColor& low) {
        gradTop = top; gradMid = mid; gradLow = low;
    }

    void pushAudioBlock(const float* samples, int n) {
        if (n <= 0) return;
        std::lock_guard<std::mutex> g(bufMutex);
        if (n >= (int)audioBuf.size()) {
            for (size_t i=0;i<audioBuf.size();++i) audioBuf[i] = samples[n - audioBuf.size() + i];
        } else {
            size_t shift = audioBuf.size() - n;
            for (size_t i=0;i<shift;++i) audioBuf[i] = audioBuf[i+n];
            for (int i=0;i<n;++i) audioBuf[shift+i] = samples[i];
        }
        computeColumn();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // draw chrome platter behind spectrogram
        QPoint center = rect().center();
        int r = std::min(width(), height()) / 2;
        QConicalGradient cg(center, 0);
        cg.setColorAt(0.0, QColor(240,240,250));
        cg.setColorAt(0.15, QColor(200,220,235));
        cg.setColorAt(0.35, QColor(120,150,200));
        cg.setColorAt(0.6, QColor(200,220,235));
        cg.setColorAt(1.0, QColor(240,240,250));
        p.setBrush(cg);
        p.setPen(Qt::NoPen);
        QRectF platterRect(rect().center().x()-r, rect().center().y()-r, r*2, r*2);
        p.drawEllipse(platterRect);

        // overlay the spectrogram image with slight transparency and rounded clip
        p.setOpacity(0.95);
        QPainterPath path;
        path.addRoundedRect(rect(), 6, 6);
        p.setClipPath(path);
        p.drawImage(rect(), img);
    }

private:
    QImage img;
    std::vector<float> audioBuf;
    int fftSize;
    std::mutex bufMutex;
    QColor gradTop, gradMid, gradLow;

    void computeColumn() {
        std::vector<float> in;
        {
            std::lock_guard<std::mutex> g(bufMutex);
            in = audioBuf;
        }
        std::vector<float> mag;
        fft_real(in, mag);

        // shift image left by 1 pixel: copy area [1..w-1] to [0..w-2]
        if (img.width() > 1) {
            QImage tmp = img.copy(1, 0, img.width() - 1, img.height());
            img.fill(Qt::black);
            QPainter p(&img);
            p.drawImage(0, 0, tmp);
            // draw new right-most column
            int H = img.height();
            int W = img.width();
            for (int y = 0; y < H; ++y) {
                int bin = (int)((1.0 - double(y) / (H - 1)) * (mag.size() - 1));
                float v = mag[std::max(0, std::min((int)mag.size() - 1, bin))];
                float norm = std::min(1.0f, logf(1.0f + v) / 6.0f);
                QColor c;
                if (norm < 0.5f) {
                    float t = norm / 0.5f;
                    c.setRgb(
                        int(gradLow.red() * (1 - t) + gradMid.red() * t),
                        int(gradLow.green() * (1 - t) + gradMid.green() * t),
                        int(gradLow.blue() * (1 - t) + gradMid.blue() * t)
                    );
                } else {
                    float t = (norm - 0.5f) / 0.5f;
                    c.setRgb(
                        int(gradMid.red() * (1 - t) + gradTop.red() * t),
                        int(gradMid.green() * (1 - t) + gradTop.green() * t),
                        int(gradMid.blue() * (1 - t) + gradTop.blue() * t)
                    );
                }
                int intensity = std::max(1, std::min(255, (int)(norm * 255)));
                QColor finalC = c.toHsv();
                finalC.setHsv(finalC.hue(), finalC.saturation(), intensity);
                p.setPen(finalC);
                p.drawPoint(W - 1, y);
            }
            p.end();
        }
    }
};

// --------------------------- FloatRingBuffer ---------------------------
class FloatRingBuffer {
public:
    FloatRingBuffer(size_t capacity=1<<20) : buf(capacity), head(0), tail(0), cap(capacity) {}
    size_t write(const float* data, size_t frames) {
        size_t written=0;
        std::lock_guard<std::mutex> g(mutex);
        while (written < frames && freeCount()>0) {
            buf[tail] = data[written];
            tail = (tail+1)%cap;
            ++written;
        }
        return written;
    }
    size_t read(float* out, size_t frames) {
        size_t readc=0;
        std::lock_guard<std::mutex> g(mutex);
        while (readc < frames && available()>0) {
            out[readc] = buf[head];
            head = (head+1)%cap;
            ++readc;
        }
        return readc;
    }
    size_t available() {
        if (tail >= head) return tail-head;
        return cap - (head-tail);
    }
    size_t freeCount() { return cap - available() - 1; }
private:
    std::vector<float> buf;
    size_t head, tail, cap;
    std::mutex mutex;
};

// --------------------------- Deck (mpg123) ---------------------------
class Deck {
public:
    Deck() : handle(nullptr), sampleRate(44100), channels(2), playing(false), running(false), ring(1<<19) {
        mpg123_init();
    }
    ~Deck() {
        stop();
        if (handle) { mpg123_close(handle); mpg123_delete(handle); handle = nullptr; }
        mpg123_exit();
    }
    bool loadFile(const std::string& path) {
        stop();
        int err = MPG123_OK;
        handle = mpg123_new(NULL, &err);
        if (!handle) return false;
        if (mpg123_open(handle, path.c_str()) != MPG123_OK) return false;
        long rate; int ch;
        if (mpg123_getformat(handle, &rate, &ch, NULL) != MPG123_OK) return false;
        sampleRate = (int)rate; channels = ch;
        mpg123_format_none(handle);
        mpg123_format(handle, sampleRate, channels, MPG123_ENC_FLOAT_32);
        running = true;
        decodeThread = std::thread([this](){ decodeLoop(); });
        return true;
    }
    void play() { playing.store(true); }
    void pause() { playing.store(false); }
    void stop() {
        running = false;
        playing.store(false);
        if (decodeThread.joinable()) decodeThread.join();
        if (handle) { mpg123_close(handle); mpg123_delete(handle); handle = nullptr; }
    }
    size_t provideAudio(float* out, size_t frames) {
        size_t needed = frames * channels;
        size_t got = ring.read(out, needed);
        if (got < needed) {
            for (size_t i=got;i<needed;++i) out[i]=0.0f;
        }
        return frames;
    }
    size_t provideForViz(float* outMono, size_t maxFrames) {
        std::vector<float> tmp(maxFrames*channels);
        size_t r = ring.read(tmp.data(), maxFrames*channels);
        size_t frames = r / channels;
        for (size_t i=0;i<frames;++i) {
            float s=0;
            for (int c=0;c<channels;++c) s += tmp[i*channels + c];
            outMono[i] = s / channels;
        }
        return frames;
    }
    int getSampleRate() const { return sampleRate; }
    int getChannels() const { return channels; }
    bool isPlaying() const { return playing.load(); }

private:
    mpg123_handle* handle;
    int sampleRate;
    int channels;
    std::atomic<bool> playing;
    std::atomic<bool> running;
    std::thread decodeThread;
    FloatRingBuffer ring;

    void decodeLoop() {
        const size_t bufSamples = 8192;
        std::vector<float> outBuf(bufSamples);
        while (running) {
            if (!handle) break;
            if (!playing.load()) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); continue; }
            size_t done = 0;
            int err = mpg123_read(handle, (unsigned char*)outBuf.data(), bufSamples * sizeof(float), (size_t*)&done);
            size_t frames = done / (sizeof(float) * channels);
            if (frames > 0) {
                ring.write(outBuf.data(), frames*channels);
            }
            if (err == MPG123_DONE) {
                playing.store(false);
                mpg123_seek(handle, 0, SEEK_SET);
            } else if (err != MPG123_OK && err != MPG123_NEED_MORE) {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        }
    }
};

// --------------------------- AudioEngine (ALSA + Echtzeit) ---------------------------
class AudioEngine {
public:
    AudioEngine() : running(false), deckA(nullptr), deckB(nullptr), cross(0.5f), outRate(44100), outCh(2) {}
    ~AudioEngine() { stop(); }
    void setDecks(Deck* a, Deck* b) { deckA = a; deckB = b; if (a) outRate = a->getSampleRate(); }
    bool start() {
        if (running) return true;
        running = true;
        audioThread = std::thread([this](){ this->threadLoop(); });
        return true;
    }
    void stop() {
        running = false;
        if (audioThread.joinable()) audioThread.join();
    }
    void setCrossfader(float v) { cross = std::min(1.0f, std::max(0.0f, v)); }

private:
    std::thread audioThread;
    std::atomic<bool> running;
    Deck* deckA;
    Deck* deckB;
    std::atomic<float> cross;
    int outRate, outCh;

    void configureRealtime() {
        if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
            qWarning() << "mlockall failed, requires privileges";
        }
        struct sched_param sp;
        sp.sched_priority = 70;
        if (pthread_setschedparam(pthread_self(), SCHED_FIFO, &sp) != 0) {
            qWarning() << "pthread_setschedparam failed, insufficient privileges";
        }
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(0, &cpuset);
        if (pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) != 0) {
            qWarning() << "pthread_setaffinity_np failed";
        }
    }

    void threadLoop() {
        configureRealtime();

        snd_pcm_t *handle;
        snd_pcm_hw_params_t *params;
        int rc = snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
        if (rc < 0) {
            qWarning() << "ALSA open error:" << snd_strerror(rc);
            running = false;
            return;
        }

        snd_pcm_hw_params_malloc(&params);
        snd_pcm_hw_params_any(handle, params);
        snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
        snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_FLOAT_LE);

        unsigned int rate = outRate;
        snd_pcm_hw_params_set_rate_near(handle, params, &rate, 0);
        snd_pcm_hw_params_set_channels(handle, params, outCh);

        snd_pcm_uframes_t period = 512;
        snd_pcm_hw_params_set_period_size_near(handle, params, &period, 0);
        const unsigned int periods = 3;
        snd_pcm_uframes_t buffer = period * periods;
        snd_pcm_hw_params_set_buffer_size_near(handle, params, &buffer);

        rc = snd_pcm_hw_params(handle, params);
        if (rc < 0) {
            qWarning() << "ALSA set params error:" << snd_strerror(rc);
            snd_pcm_close(handle);
            running = false;
            return;
        }
        snd_pcm_hw_params_free(params);
        snd_pcm_prepare(handle);

        const int bufFrames = (int)period;
        std::vector<float> mixbuf(bufFrames * outCh);
        std::vector<float> tmpA(bufFrames * outCh);
        std::vector<float> tmpB(bufFrames * outCh);

        while (running) {
            if (deckA) deckA->provideAudio(tmpA.data(), bufFrames);
            if (deckB) deckB->provideAudio(tmpB.data(), bufFrames);

            float xa = 1.0f - cross.load();
            float xb = cross.load();
            for (int i=0;i<bufFrames*outCh;++i) {
                float a = tmpA[i];
                float b = tmpB[i];
                mixbuf[i] = a*xa + b*xb;
                if (mixbuf[i] > 1.0f) mixbuf[i] = 1.0f;
                if (mixbuf[i] < -1.0f) mixbuf[i] = -1.0f;
            }

            snd_pcm_sframes_t framesWritten = snd_pcm_writei(handle, mixbuf.data(), bufFrames);
            if (framesWritten == -EPIPE) {
                qWarning() << "ALSA underrun (EPIPE), preparing";
                snd_pcm_prepare(handle);
            } else if (framesWritten < 0) {
                qWarning() << "ALSA write error:" << snd_strerror(framesWritten);
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }

        snd_pcm_drain(handle);
        snd_pcm_close(handle);
    }
};

// --------------------------- MainWindow ---------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent=nullptr) : QMainWindow(parent) {
        QWidget* central = new QWidget;
        setCentralWidget(central);

        deckA = new Deck();
        deckB = new Deck();
        engine = new AudioEngine();
        engine->setDecks(deckA, deckB);
        engine->start();

        spectA = new SpectrogramWidget;
        spectB = new SpectrogramWidget;

        // color schemes
        spectA->setGradientColors(QColor("#EAF6FF"), QColor("#65B8E6"), QColor("#143B5C"));
        spectB->setGradientColors(QColor("#FFF0E0"), QColor("#FF7E50"), QColor("#6B1F0F"));

        // Table for files (below the decks)
        fileTable = new QTableWidget;
        fileTable->setColumnCount(7);
        fileTable->setHorizontalHeaderLabels(QStringList() << "Filename" << "Path" << "Bitrate" << "SampleRate" << "Channels" << "Duration" << "BPM");
        fileTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        fileTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        fileTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        fileTable->setMinimumHeight(220);

        // Controls
        QPushButton* loadA = new QPushButton("Load A");
        QPushButton* playA = new QPushButton("Play A");
        QPushButton* pauseA = new QPushButton("Pause A");
        QPushButton* loadB = new QPushButton("Load B");
        QPushButton* playB = new QPushButton("Play B");
        QPushButton* pauseB = new QPushButton("Pause B");

        QSlider* cross = new QSlider(Qt::Horizontal);
        cross->setRange(0,100); cross->setValue(50);

        connect(loadA, &QPushButton::clicked, this, [this](){
            QString f = QFileDialog::getOpenFileName(this, "Load MP3 for Deck A");
            if (!f.isEmpty()) deckA->loadFile(f.toStdString());
        });
        connect(playA, &QPushButton::clicked, this, [this](){ deckA->play(); });
        connect(pauseA, &QPushButton::clicked, this, [this](){ deckA->pause(); });

        connect(loadB, &QPushButton::clicked, this, [this](){
            QString f = QFileDialog::getOpenFileName(this, "Load MP3 for Deck B");
            if (!f.isEmpty()) deckB->loadFile(f.toStdString());
        });
        connect(playB, &QPushButton::clicked, this, [this](){ deckB->play(); });
        connect(pauseB, &QPushButton::clicked, this, [this](){ deckB->pause(); });

        connect(cross, &QSlider::valueChanged, this, [this](int v){
            engine->setCrossfader(v/100.0f);
        });

        // Layout: left deck, center cross+table, right deck
        QVBoxLayout* leftCol = new QVBoxLayout;
        leftCol->addWidget(spectA);
        QHBoxLayout* ctrlA = new QHBoxLayout;
        ctrlA->addWidget(loadA); ctrlA->addWidget(playA); ctrlA->addWidget(pauseA);
        leftCol->addLayout(ctrlA);

        QVBoxLayout* rightCol = new QVBoxLayout;
        rightCol->addWidget(spectB);
        QHBoxLayout* ctrlB = new QHBoxLayout;
        ctrlB->addWidget(loadB); ctrlB->addWidget(playB); ctrlB->addWidget(pauseB);
        rightCol->addLayout(ctrlB);

        QVBoxLayout* centerCol = new QVBoxLayout;
        centerCol->addWidget(cross);
        centerCol->addWidget(fileTable);

        QHBoxLayout* top = new QHBoxLayout;
        top->addLayout(leftCol);
        top->addLayout(centerCol);
        top->addLayout(rightCol);

        central->setLayout(top);

        // Populate file table (may block on large libs; consider moving to worker thread)
        populateTableFromDir("/dat/Musik");

        // connect double click on table row to load into active deck
        connect(fileTable, &QTableWidget::cellDoubleClicked, this, [this](int row, int){
            if (row < 0 || row >= fileTable->rowCount()) return;
            QString path = fileTable->item(row,1)->text();
            // simple policy: if left deck not playing load into A else load into B
            if (!deckA->isPlaying()) deckA->loadFile(path.toStdString());
            else deckB->loadFile(path.toStdString());
        });

        QTimer* vizTimer = new QTimer(this);
        connect(vizTimer, &QTimer::timeout, this, &MainWindow::onVizTick);
        vizTimer->start(40);
        setWindowTitle("dj.cpp - DJ Prototype");
        resize(1400, 700);
    }

    ~MainWindow() {
        engine->stop();
        delete engine;
        delete deckA;
        delete deckB;
    }

private slots:
    void onVizTick() {
        const int maxF = 1024;
        std::vector<float> bufA(maxF), bufB(maxF);
        size_t aFrames = deckA->provideForViz(bufA.data(), maxF);
        size_t bFrames = deckB->provideForViz(bufB.data(), maxF);
        if (aFrames>0) spectA->pushAudioBlock(bufA.data(), (int)aFrames);
        if (bFrames>0) spectB->pushAudioBlock(bufB.data(), (int)bFrames);
    }

private:
    Deck* deckA;
    Deck* deckB;
    AudioEngine* engine;
    SpectrogramWidget* spectA;
    SpectrogramWidget* spectB;
    QTableWidget* fileTable;

    // --------------------------- MP3 info helpers ---------------------------
    struct Mp3Info { QString filename; QString path; int bitrate; int samplerate; int channels; double duration; double bpm; };

    Mp3Info readMp3Info(const QString& path) {
        Mp3Info info;
        info.path = path;
        info.filename = QFileInfo(path).fileName();
        info.bitrate = 0; info.samplerate = 0; info.channels = 0; info.duration = 0.0; info.bpm = 0.0;

        mpg123_handle *mh = nullptr;
        int err = MPG123_OK;
        mh = mpg123_new(NULL, &err);
        if (!mh) return info;
        if (mpg123_open(mh, path.toUtf8().constData()) == MPG123_OK) {
            long rate=0; int ch=0; int enc=0;
            if (mpg123_getformat(mh, &rate, &ch, &enc) == MPG123_OK) {
                info.samplerate = (int)rate;
                info.channels = ch;
            }
            off_t frames = mpg123_length(mh); // samples per channel
            if (frames > 0 && info.samplerate>0) info.duration = double(frames) / double(info.samplerate);
            // Attempt to estimate bitrate: mpg123 doesn't always expose; try header-based fallback
            // We'll leave bitrate as 0 if unknown
            // Simple BPM estimate: read a chunk and run rudimentary energy-autocorrelation
            const size_t readSamples = 65536;
            std::vector<float> buf(readSamples);
            size_t done = 0;
            int r = mpg123_read(mh, (unsigned char*)buf.data(), readSamples * sizeof(float), &done);
            size_t samplesRead = done / sizeof(float);
            if (samplesRead > 1024 && info.samplerate>0) {
                int win = 1024;
                int hops = 512;
                std::vector<float> energy;
                for (size_t i=0;i+win<samplesRead; i+=hops) {
                    double e=0;
                    for (int j=0;j<win;++j) { float s = buf[i+j]; e += s*s; }
                    energy.push_back((float)e);
                }
                int N = (int)energy.size();
                if (N>8) {
                    int maxLag = std::min(200, N/2);
                    int bestLag = 0; double bestVal=0;
                    for (int lag=4; lag<maxLag; ++lag) {
                        double ac=0;
                        for (int i=0;i+lag<N;++i) ac += energy[i]*energy[i+lag];
                        if (ac > bestVal) { bestVal = ac; bestLag = lag; }
                    }
                    if (bestLag>0) {
                        double secsPerBeat = (double)(hops * bestLag) / double(info.samplerate);
                        if (secsPerBeat > 0.0) info.bpm = 60.0 / secsPerBeat;
                    }
                }
            }
        }
        mpg123_close(mh);
        mpg123_delete(mh);
        return info;
    }

    void populateTableFromDir(const QString& root) {
        fileTable->setRowCount(0);
        QDirIterator it(root, QStringList() << "*.mp3" << "*.MP3", QDir::Files, QDirIterator::Subdirectories);
        QVector<Mp3Info> list;
        while (it.hasNext()) {
            QString p = it.next();
            Mp3Info m = readMp3Info(p);
            list.append(m);
        }
        fileTable->setRowCount(list.size());
        for (int r=0; r<list.size(); ++r) {
            const Mp3Info& m = list[r];
            fileTable->setItem(r, 0, new QTableWidgetItem(m.filename));
            fileTable->setItem(r, 1, new QTableWidgetItem(m.path));
            fileTable->setItem(r, 2, new QTableWidgetItem(m.bitrate?QString::number(m.bitrate):QString("-")));
            fileTable->setItem(r, 3, new QTableWidgetItem(m.samplerate?QString::number(m.samplerate):QString("-")));
            fileTable->setItem(r, 4, new QTableWidgetItem(m.channels?QString::number(m.channels):QString("-")));
            fileTable->setItem(r, 5, new QTableWidgetItem(m.duration>0?QString::number(m.duration,'f',1)+" s":QString("-")));
            fileTable->setItem(r, 6, new QTableWidgetItem(m.bpm>0?QString::number(m.bpm,'f',1):QString("-")));
        }
    }
};

// --------------------------- main ---------------------------
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}

#include "main.moc"
