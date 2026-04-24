// ghost.cpp
// Qt5 realtime ghost filter without OpenCV
// qmake project: QT += core gui widgets multimedia
// Compile: qmake && make

#include <QApplication>
#include <QCamera>
#include <QCameraInfo>
#include <QAbstractVideoSurface>
#include <QVideoFrame>
#include <QVideoSurfaceFormat>
#include <QLabel>
#include <QImage>
#include <QVBoxLayout>
#include <QWidget>
#include <QMutex>
#include <QMutexLocker>
#include <QDebug>
#include <cmath>
#include <vector>
#include <algorithm>

static inline float clampf(float v, float a = 0.0f, float b = 1.0f) {
    return v < a ? a : (v > b ? b : v);
}

// Convert YUYV (YUY2) buffer to QImage RGB888
static QImage yuyvToImage(const uchar* src, int w, int h, int bytesPerLine) {
    QImage img(w, h, QImage::Format_RGB888);
    for (int y = 0; y < h; ++y) {
        const uchar* row = src + y * bytesPerLine;
        uchar* out = img.scanLine(y);
        int outIdx = 0;
        for (int x = 0; x < w; x += 2) {
            int Y0 = row[0];
            int U  = row[1];
            int Y1 = row[2];
            int V  = row[3];
            auto conv = [&](int Y, int Uv, int Vv) {
                // Standard BT.601 YUV to RGB conversion matrix
                int C = Y - 16;
                int D = Uv - 128;
                int E = Vv - 128;
                int R = (298 * C + 409 * E + 128) >> 8;
                int G = (298 * C - 100 * D - 208 * E + 128) >> 8;
                int B = (298 * C + 516 * D + 128) >> 8;
                
                // Clamping to [0, 255]
                R = std::min(255, std::max(0, R));
                G = std::min(255, std::max(0, G));
                B = std::min(255, std::max(0, B));
                
                out[outIdx++] = static_cast<uchar>(R);
                out[outIdx++] = static_cast<uchar>(G);
                out[outIdx++] = static_cast<uchar>(B);
            };
            conv(Y0, U, V);
            conv(Y1, U, V);
            row += 4;
        }
    }
    return img;
}

// Video surface for Qt5 that emits QImage frames
class VideoSurface : public QAbstractVideoSurface {
    Q_OBJECT
public:
    explicit VideoSurface(QObject* parent = nullptr) : QAbstractVideoSurface(parent) {}

    QList<QVideoFrame::PixelFormat> supportedPixelFormats(QAbstractVideoBuffer::HandleType) const override {
        return {
            QVideoFrame::Format_RGB32,
            QVideoFrame::Format_ARGB32,
            QVideoFrame::Format_RGB24,
            QVideoFrame::Format_YUYV
        };
    }

signals:
    void frameAvailable(const QImage& img);

public:
    bool present(const QVideoFrame &frame) override {
        if (!frame.isValid()) return false;
        QVideoFrame f(frame);
        if (!f.map(QAbstractVideoBuffer::ReadOnly)) return false;

        QImage img;
        switch (f.pixelFormat()) {
            case QVideoFrame::Format_RGB32:
                img = QImage(f.bits(), f.width(), f.height(), f.bytesPerLine(), QImage::Format_RGB32).copy();
                break;
            case QVideoFrame::Format_ARGB32:
                img = QImage(f.bits(), f.width(), f.height(), f.bytesPerLine(), QImage::Format_ARGB32).copy();
                break;
            case QVideoFrame::Format_RGB24:
                img = QImage(f.bits(), f.width(), f.height(), f.bytesPerLine(), QImage::Format_RGB888).copy();
                break;
            case QVideoFrame::Format_YUYV:
                img = yuyvToImage(reinterpret_cast<const uchar*>(f.bits()), f.width(), f.height(), f.bytesPerLine());
                break;
            default:
                f.unmap();
                return false;
        }
        f.unmap();
        emit frameAvailable(img);
        return true;
    }
};

// GhostWidget implements the DSP ghost filter and displays result
class GhostWidget : public QWidget {
    Q_OBJECT
public:
    explicit GhostWidget(QWidget* parent = nullptr)
        : QWidget(parent), label(new QLabel(this)), W(0), H(0)
    {
        label->setAlignment(Qt::AlignCenter);
        QVBoxLayout* l = new QVBoxLayout(this);
        l->addWidget(label);
        setLayout(l);
        initBuffers(640, 480);
    }

public slots:
    void onFrame(const QImage& img) {
        // Konvertiere zu RGB888 vor dem Skalieren, falls nötig
        QImage rgb = img.convertToFormat(QImage::Format_RGB888);
        // Skaliere das Bild auf die Zielgröße (wird oft vom Kamera-Feed abweichen)
        QImage scaled = rgb.scaled(targetW, targetH, Qt::KeepAspectRatioByExpanding);
        processFrame(scaled);
    }

private:
    QLabel* label;
    QMutex mutex;

    // parameters
    const int targetW = 640;
    const int targetH = 480;
    const float BG_LEARNING = 0.02f;
    const float MOTION_THRESH = 0.06f;
    const float TRAIL_DECAY = 0.92f;
    const float TRAIL_GAIN = 0.9f;
    const int POSTERIZE_LEVELS = 8;
    const float BLOOM_WEIGHT = 0.6f;
    const int BLOOM_RADIUS = 7;
    const float EDGE_WEIGHT = 0.9f;

    int W, H;
    std::vector<float> background; // W*H*3
    std::vector<float> trail;      // W*H*3
    std::vector<float> tmpBuf;     // W*H*3

    void initBuffers(int w, int h) {
        W = w; H = h;
        background.assign(W * H * 3, 0.0f);
        trail.assign(W * H * 3, 0.0f);
        tmpBuf.assign(W * H * 3, 0.0f);
    }

    // separable box blur for float RGB buffer (FIXED: Corrected sliding window for edges)
    void boxBlur(const std::vector<float>& src, std::vector<float>& dst, int radius) {
        if (radius <= 0) { dst = src; return; }
        int k = radius;
        int w = W, h = H;
        std::vector<float> tmp(w*h*3, 0.0f);
        int kernel = 2*k + 1;
        
        // Horizontal Pass
        for (int y=0;y<h;++y) {
            for (int c=0;c<3;++c) {
                float sum = 0.0f;
                
                // Initial sum for the first pixel (x=0), correctly handling the left edge clamp
                for (int x_init = -k; x_init <= k; ++x_init) {
                    int xx = std::min(w-1, std::max(0, x_init));
                    sum += src[(y*w + xx)*3 + c];
                }
                
                for (int x=0;x<w;++x) {
                    tmp[(y*w + x)*3 + c] = sum / kernel;
                    
                    int x_out = x - k;
                    int x_in  = x + k + 1;
                    
                    // Update sum for the next pixel (x+1)
                    // Subtract the outgoing pixel value, but only if it was not clamped to the edge
                    if (x_out > 0) {
                        sum -= src[(y*w + x_out - 1)*3 + c]; // Subtract the one before the current kernel's left edge
                    }
                    
                    // Add the incoming pixel value, correctly handling the right edge clamp
                    int x_in_clamped = std::min(w-1, x_in);
                    int x_out_clamped = std::min(w-1, std::max(0, x_out));
                    
                    // Subtract the leftmost pixel of the current window (index x_out_clamped)
                    sum -= src[(y*w + x_out_clamped)*3 + c];
                    
                    // Add the rightmost pixel of the next window (index x_in_clamped)
                    sum += src[(y*w + x_in_clamped)*3 + c];
                }
            }
        }
        
        // Vertical Pass
        for (int x=0;x<w;++x) {
            for (int c=0;c<3;++c) {
                float sum = 0.0f;

                // Initial sum for the first pixel (y=0)
                for (int y_init = -k; y_init <= k; ++y_init) {
                    int yy = std::min(h-1, std::max(0, y_init));
                    sum += tmp[(yy*w + x)*3 + c];
                }

                for (int y=0;y<h;++y) {
                    dst[(y*w + x)*3 + c] = sum / kernel;
                    int y_out = y - k;
                    int y_in  = y + k + 1;
                    
                    // Corrected: Use clamped indices for subtraction/addition
                    int y_out_clamped = std::min(h-1, std::max(0, y_out));
                    int y_in_clamped = std::min(h-1, y_in);
                    
                    // Subtract the top-most pixel of the current window
                    sum -= tmp[(y_out_clamped * w + x)*3 + c];
                    
                    // Add the bottom-most pixel of the next window
                    if (y_in_clamped != y_out_clamped) { // Prevent double-counting on the top edge
                        sum += tmp[(y_in_clamped * w + x)*3 + c];
                    }
                }
            }
        }
    }

    // Sobel edges on grayscale
    void sobelEdges(const std::vector<float>& gray, std::vector<float>& edges) {
        edges.assign(W*H, 0.0f);
        // Only iterate on pixels that have full 3x3 kernel neighbors
        for (int y=1;y<H-1;++y) {
            for (int x=1;x<W-1;++x) {
                // Sobel kernel for Gx (horizontal)
                float gx = -gray[(y-1)*W + (x-1)] - 2.0f*gray[y*W + (x-1)] - gray[(y+1)*W + (x-1)]
                         + gray[(y-1)*W + (x+1)] + 2.0f*gray[y*W + (x+1)] + gray[(y+1)*W + (x+1)];
                // Sobel kernel for Gy (vertical)
                float gy = -gray[(y-1)*W + (x-1)] - 2.0f*gray[(y-1)*W + x] - gray[(y-1)*W + (x+1)]
                         + gray[(y+1)*W + (x-1)] + 2.0f*gray[(y+1)*W + x] + gray[(y+1)*W + (x+1)];
                
                // Magnitude
                float mag = std::sqrt(gx*gx + gy*gy);
                
                // Normalize and clamp (0.25 is an empirical factor for normalization)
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
        if (background.empty() || background.size() != frame.size()) background = frame;
        else {
            for (size_t i=0;i<background.size();++i)
                background[i] = background[i] * (1.0f - BG_LEARNING) + frame[i] * BG_LEARNING;
        }

        // Motion mask (grayscale diff)
        std::vector<float> diffGray(W*H);
        for (int i=0;i<W*H;++i) {
            float r = frame[i*3+0], g = frame[i*3+1], b = frame[i*3+2];
            float br = background[i*3+0], bgc = background[i*3+1], bb = background[i*3+2];
            
            // Sum of absolute differences (L1 norm)
            float d = std::fabs(r - br) + std::fabs(g - bgc) + std::fabs(b - bb);
            
            // Normalize and clamp
            diffGray[i] = clampf(d / 3.0f);
        }

        // simple blur on diffGray to reduce noise (radius 1, separated horizontal/vertical)
        std::vector<float> diffH(W*H, 0.0f);
        std::vector<float> diffBlur(W*H, 0.0f);
        int kr = 1; // Radius 1 means 3-pixel kernel
        int kernel = 2*kr + 1;
        
        // Horizontal blur (for diffGray -> diffH)
        for (int y=0;y<H;++y) {
            float sum = 0.0f;
            // Initial sum
            for (int x_init = -kr; x_init <= kr; ++x_init) sum += diffGray[y*W + std::min(W-1, std::max(0, x_init))];
            
            for (int x=0;x<W;++x) {
                diffH[y*W + x] = sum / kernel;
                int x_out = x - kr;
                int x_in  = x + kr + 1;
                if (x_out >= 0) sum -= diffGray[y*W + x_out];
                if (x_in < W) sum += diffGray[y*W + x_in];
            }
        }

        // Vertical blur (for diffH -> diffBlur)
        for (int x=0;x<W;++x) {
            float sum = 0.0f;
            // Initial sum
            for (int y_init = -kr; y_init <= kr; ++y_init) sum += diffH[std::min(H-1, std::max(0, y_init))*W + x];

            for (int y=0;y<H;++y) {
                float v = sum / kernel;
                diffBlur[y*W + x] = v; // Store blurred difference
                
                int y_out = y - kr;
                int y_in  = y + kr + 1;
                if (y_out >= 0) sum -= diffH[y_out*W + x];
                if (y_in < H) sum += diffH[y_in*W + x];
            }
        }

        // Motion mask binary
        std::vector<float> motionMask(W*H, 0.0f);
        for (int i=0;i<W*H;++i) {
             motionMask[i] = diffBlur[i] > MOTION_THRESH ? 1.0f : 0.0f;
        }

        // Update trail buffer
        for (int i=0;i<W*H;++i) {
            float m = motionMask[i];
            for (int c=0;c<3;++c) {
                int idx = i*3 + c;
                // Trail decays, new frame only contributes where there is motion
                trail[idx] = trail[idx] * TRAIL_DECAY + frame[idx] * (m * TRAIL_GAIN);
            }
        }

        // Bloom: blur trail
        std::vector<float> bloomBuf(W*H*3, 0.0f);
        boxBlur(trail, bloomBuf, BLOOM_RADIUS); // <- DIESE FUNKTION WURDE KORRIGIERT

        // Posterize base
        std::vector<float> base = frame;
        for (int i=0;i<W*H*3;++i) base[i] = std::floor(base[i] * POSTERIZE_LEVELS) / float(POSTERIZE_LEVELS);

        // Edges (Sobel)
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
                
                // Mix: Posterized base + Bloom + Raw trail
                float val = b * (1.0f - BLOOM_WEIGHT) + bl * BLOOM_WEIGHT + tr * 0.6f;
                
                // Tinting (e.g., a purple-ish ghost tint)
                float tintR = 0.7f, tintG = 0.2f, tintB = 0.8f;
                float tint = (c==0? tintR : (c==1? tintG : tintB));
                val = val * 0.85f + tint * 0.15f;
                
                // Add edges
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
                
                // Convert float [0..1] to uchar [0..255]
                scan[x*3 + 0] = static_cast<uchar>(clampf(r) * 255.0f);
                scan[x*3 + 1] = static_cast<uchar>(clampf(g) * 255.0f);
                scan[x*3 + 2] = static_cast<uchar>(clampf(b) * 255.0f);
            }
        }

        label->setPixmap(QPixmap::fromImage(outImg).scaled(this->size(), Qt::KeepAspectRatio));
    }
};

#include "main.moc" // MOC file muss den Namen der Hauptdatei verwenden

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    // choose first available camera
    QList<QCameraInfo> cams = QCameraInfo::availableCameras();
    QCamera* camera = nullptr;
    if (!cams.isEmpty()) {
        camera = new QCamera(cams.first());
    } else {
        camera = new QCamera; // default
    }

    VideoSurface* surface = new VideoSurface;
    GhostWidget* widget = new GhostWidget;
    widget->resize(800, 600);
    widget->show();

    QObject::connect(surface, &VideoSurface::frameAvailable, widget, &GhostWidget::onFrame);

    // Check if the camera is valid and set the surface
    if (camera->supportedViewfinderSettings().contains(QCameraViewfinderSettings())) {
        camera->setViewfinder(surface);
    } else {
        // Log or handle the case where the format is not supported
        qWarning() << "Camera does not support the required video surface format.";
        // Fallback: Try setting the surface anyway, hoping Qt finds a compatible format.
        camera->setViewfinder(surface);
    }
    
    camera->start();

    int ret = app.exec();

    camera->stop();
    delete camera;
    delete surface;
    delete widget;
    return ret;
}


