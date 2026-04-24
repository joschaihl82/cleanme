// ghost_qt.cpp
// Qt6 Echtzeit Gespensterfilter ohne OpenCV
// Kompiliere mit qmake/CMake; Beispiel qmake-Projekt siehe unten.

#include <QApplication>
#include <QCamera>
#include <QCameraDevice>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QVideoFrame>
#include <QLabel>
#include <QImage>
#include <QVBoxLayout>
#include <QWidget>
#include <QMutex>
#include <QMutexLocker>
#include <QTimer>
#include <cmath>
#include <vector>
#include <algorithm>

// ---------------- Configurable parameters ----------------
const int TARGET_W = 640;
const int TARGET_H = 480;

const float BG_LEARNING = 0.02f;   // Hintergrund-Lernrate
const float MOTION_THRESH = 0.06f; // Bewegungsschwelle (0..1)
const float TRAIL_DECAY = 0.92f;   // Trail-Verfall
const float TRAIL_GAIN = 0.9f;     // Trail-Zuwachs
const int POSTERIZE_LEVELS = 8;    // Posterize Stufen
const float BLOOM_WEIGHT = 0.6f;   // Bloom Anteil
const int BLOOM_RADIUS = 7;        // Bloom Box-Blur Radius (odd)
const float EDGE_WEIGHT = 0.9f;    // Kantenstärke
// ---------------------------------------------------------

static inline float clampf(float v, float a = 0.0f, float b = 1.0f) {
    return v < a ? a : (v > b ? b : v);
}

class GhostWidget : public QWidget {
    Q_OBJECT
public:
    GhostWidget(QWidget* parent = nullptr) : QWidget(parent) {
        label = new QLabel(this);
        label->setAlignment(Qt::AlignCenter);
        QVBoxLayout* l = new QVBoxLayout(this);
        l->addWidget(label);
        setLayout(l);
        initBuffers(TARGET_W, TARGET_H);
    }

public slots:
    void onVideoFrame(const QVideoFrame &frame) {
        // Konvertiere QVideoFrame zu QImage (Qt6: toImage)
        QVideoFrame f(frame);
        if (!f.isValid()) return;
        QImage img = f.toImage();
        if (img.isNull()) return;
        QImage rgb = img.convertToFormat(QImage::Format_RGB888);
        QImage scaled = rgb.scaled(TARGET_W, TARGET_H, Qt::KeepAspectRatioByExpanding);
        processFrame(scaled);
    }

private:
    QLabel* label;
    QMutex mutex;
    int W = 0, H = 0;

    std::vector<float> background; // W*H*3
    std::vector<float> trail;      // W*H*3
    std::vector<float> tmpBuf;     // temporär

    void initBuffers(int w, int h) {
        W = w; H = h;
        background.assign(W * H * 3, 0.0f);
        trail.assign(W * H * 3, 0.0f);
        tmpBuf.assign(W * H * 3, 0.0f);
    }

    // separable box blur für float RGB buffer
    void boxBlur(const std::vector<float>& src, std::vector<float>& dst, int radius) {
        if (radius <= 0) { dst = src; return; }
        int k = radius;
        int w = W, h = H;
        std::vector<float> tmp(w*h*3, 0.0f);
        int kernel = 2*k + 1;
        // horizontal
        for (int y=0;y<h;++y) {
            for (int c=0;c<3;++c) {
                float sum = 0.0f;
                for (int x=-k;x<=k;++x) {
                    int xx = std::min(w-1, std::max(0, x));
                    sum += src[(y*w + xx)*3 + c];
                }
                for (int x=0;x<w;++x) {
                    tmp[(y*w + x)*3 + c] = sum / kernel;
                    int x_out = x - k;
                    int x_in  = x + k + 1;
                    if (x_out >= 0) sum -= src[(y*w + x_out)*3 + c];
                    if (x_in < w) sum += src[(y*w + x_in)*3 + c];
                }
            }
        }
        // vertical
        for (int x=0;x<w;++x) {
            for (int c=0;c<3;++c) {
                float sum = 0.0f;
                for (int y=-k;y<=k;++y) {
                    int yy = std::min(h-1, std::max(0, y));
                    sum += tmp[(yy*w + x)*3 + c];
                }
                for (int y=0;y<h;++y) {
                    dst[(y*w + x)*3 + c] = sum / kernel;
                    int y_out = y - k;
                    int y_in  = y + k + 1;
                    if (y_out >= 0) sum -= tmp[(y_out*w + x)*3 + c];
                    if (y_in < h) sum += tmp[(y_in*w + x)*3 + c];
                }
            }
        }
    }

    // Sobel edges on grayscale
    void sobelEdges(const std::vector<float>& gray, std::vector<float>& edges) {
        edges.assign(W*H, 0.0f);
        for (int y=1;y<H-1;++y) {
            for (int x=1;x<W-1;++x) {
                float gx = -gray[(y-1)*W + (x-1)] - 2*gray[y*W + (x-1)] - gray[(y+1)*W + (x-1)]
                           + gray[(y-1)*W + (x+1)] + 2*gray[y*W + (x+1)] + gray[(y+1)*W + (x+1)];
                float gy = -gray[(y-1)*W + (x-1)] - 2*gray[(y-1)*W + x] - gray[(y-1)*W + (x+1)]
                           + gray[(y+1)*W + (x-1)] + 2*gray[(y+1)*W + x] + gray[(y+1)*W + (x+1)];
                float mag = std::sqrt(gx*gx + gy*gy);
                edges[y*W + x] = clampf(mag * 0.25f);
            }
        }
    }

    void processFrame(const QImage& img) {
        QMutexLocker lock(&mutex);
        if (img.width() != W || img.height() != H) {
            initBuffers(img.width(), img.height());
        }

        // Convert to float RGB [0..1]
        std::vector<float> frame(W*H*3);
        for (int y=0;y<H;++y) {
            const uchar* scan = img.scanLine(y);
            for (int x=0;x<W;++x) {
                int idx = (y*W + x)*3;
                frame[idx+0] = scan[x*3 + 0] / 255.0f; // R
                frame[idx+1] = scan[x*3 + 1] / 255.0f; // G
                frame[idx+2] = scan[x*3 + 2] / 255.0f; // B
            }
        }

        // Background running average
        if (background.empty()) background = frame;
        else {
            for (size_t i=0;i<background.size();++i)
                background[i] = background[i] * (1.0f - BG_LEARNING) + frame[i] * BG_LEARNING;
        }

        // Motion mask (grayscale diff)
        std::vector<float> diffGray(W*H);
        for (int i=0;i<W*H;++i) {
            float r = frame[i*3+0], g = frame[i*3+1], b = frame[i*3+2];
            float br = background[i*3+0], bgc = background[i*3+1], bb = background[i*3+2];
            float d = std::fabs(r - br) + std::fabs(g - bgc) + std::fabs(b - bb);
            diffGray[i] = clampf(d / 3.0f);
        }

        // simple blur on diffGray to reduce noise (radius 1)
        std::vector<float> diffBlur(W*H, 0.0f);
        int kr = 1;
        for (int y=0;y<H;++y) {
            float sum = 0.0f;
            for (int x=-kr;x<=kr;++x) sum += diffGray[y*W + std::min(W-1, std::max(0, x))];
            for (int x=0;x<W;++x) {
                diffBlur[y*W + x] = sum / (2*kr+1);
                int x_out = x - kr;
                int x_in  = x + kr + 1;
                if (x_out >= 0) sum -= diffGray[y*W + x_out];
                if (x_in < W) sum += diffGray[y*W + x_in];
            }
        }
        std::vector<float> motionMask(W*H, 0.0f);
        for (int x=0;x<W;++x) {
            float sum = 0.0f;
            for (int y=-kr;y<=kr;++y) sum += diffBlur[std::min(H-1, std::max(0, y))*W + x];
            for (int y=0;y<H;++y) {
                float v = sum / (2*kr+1);
                motionMask[y*W + x] = v > MOTION_THRESH ? 1.0f : 0.0f;
                int y_out = y - kr;
                int y_in  = y + kr + 1;
                if (y_out >= 0) sum -= diffBlur[y_out*W + x];
                if (y_in < H) sum += diffBlur[y_in*W + x];
            }
        }

        // Update trail buffer
        for (int i=0;i<W*H;++i) {
            float m = motionMask[i];
            for (int c=0;c<3;++c) {
                int idx = i*3 + c;
                trail[idx] = trail[idx] * TRAIL_DECAY + frame[idx] * (m * TRAIL_GAIN);
            }
        }

        // Bloom: blur trail
        std::vector<float> bloomBuf(W*H*3, 0.0f);
        boxBlur(trail, bloomBuf, BLOOM_RADIUS);

        // Posterize base
        std::vector<float> base = frame;
        for (int i=0;i<W*H*3;++i) base[i] = std::floor(base[i] * POSTERIZE_LEVELS) / float(POSTERIZE_LEVELS);

        // Edges
        std::vector<float> gray(W*H);
        for (int i=0;i<W*H;++i) gray[i] = 0.299f*frame[i*3+0] + 0.587f*frame[i*3+1] + 0.114f*frame[i*3+2];
        std::vector<float> edges;
        sobelEdges(gray, edges);

        // Compose final
        std::vector<float> outBuf(W*H*3, 0.0f);
        for (int i=0;i<W*H;++i) {
            float e = edges[i];
            for (int c=0;c<3;++c) {
                float b = base[i*3 + c];
                float bl = bloomBuf[i*3 + c];
                float tr = trail[i*3 + c];
                float val = b * (1.0f - BLOOM_WEIGHT) + bl * BLOOM_WEIGHT + tr * 0.6f;
                // subtle tint purple-ish
                float tintR = 0.7f, tintG = 0.2f, tintB = 0.8f;
                float tint = (c==0? tintR : (c==1? tintG : tintB));
                val = val * 0.85f + tint * 0.15f;
                val += e * EDGE_WEIGHT;
                outBuf[i*3 + c] = clampf(val);
            }
        }

        // Convert to QImage and display
        QImage outImg(W, H, QImage::Format_RGB888);
        for (int y=0;y<H;++y) {
            uchar* scan = outImg.scanLine(y);
            for (int x=0;x<W;++x) {
                int idx = (y*W + x)*3;
                float r = outBuf[idx+0], g = outBuf[idx+1], b = outBuf[idx+2];
                scan[x*3 + 0] = static_cast<uchar>(clampf(r) * 255.0f);
                scan[x*3 + 1] = static_cast<uchar>(clampf(g) * 255.0f);
                scan[x*3 + 2] = static_cast<uchar>(clampf(b) * 255.0f);
            }
        }

        label->setPixmap(QPixmap::fromImage(outImg).scaled(this->size(), Qt::KeepAspectRatio));
    }
};


