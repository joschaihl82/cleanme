// gst.cpp
// Amalgamated Live Ghost Filter with GStreamer fallback and cyclic-wrap convolution
// Build:
//   g++ -std=c++17 gst.cpp `pkg-config --cflags --libs opencv4` -O2 -o gst
//
// Run examples:
//   ./gst
//   ./gst "v4l2src device=/dev/video0 ! video/x-raw, width=1280, height=720, framerate=30/1 ! videoconvert ! appsink"
// Notes:
//   - If you pass a GStreamer pipeline string as argv[1], it will be used to open VideoCapture.
//   - Press q or ESC to quit; n toggles noise; Up/Down adjusts noise sigma; s toggles diff view.

#include <opencv2/opencv.hpp>
#include <iostream>
#include <random>
#include <string>

using namespace cv;
using namespace std;

static void help() {
    cout << "gst.cpp — Live Ghost Filter (single-file)\n"
         << "Usage:\n"
         << "  ./gst [GSTREAMER_PIPELINE]\n\n"
         << "Keys:\n"
         << "  q, ESC : quit\n"
         << "  n      : toggle additive measurement noise\n"
         << "  Up/Down: increase/decrease noise sigma\n"
         << "  s      : toggle show difference (basis - post)\n";
}

static Mat applyKernelWithWrap(const Mat &srcFloat, const Mat &kernel) {
    // Emulate cyclic wrap by padding with BORDER_WRAP, filtering, then cropping.
    int krows = kernel.rows, kcols = kernel.cols;
    int padY = krows / 2;
    int padX = kcols / 2;
    Mat padded;
    copyMakeBorder(srcFloat, padded, padY, padY, padX, padX, BORDER_WRAP);
    Mat paddedFiltered;
    // Use BORDER_DEFAULT on padded image to avoid unsupported border modes in filter2D
    filter2D(padded, paddedFiltered, -1, kernel, Point(-1,-1), 0.0, BORDER_DEFAULT);
    Mat cropped = paddedFiltered(Rect(padX, padY, srcFloat.cols, srcFloat.rows)).clone();
    return cropped;
}

int main(int argc, char** argv) {
    help();

    string gstPipeline;
    if(argc > 1) {
        // Use entire argv[1] as pipeline (user can quote it on shell)
        gstPipeline = argv[1];
    }

    // Try to open VideoCapture with GStreamer pipeline if provided, otherwise default camera
    VideoCapture cap;
    if(!gstPipeline.empty()) {
        cout << "Attempting to open GStreamer pipeline:\n  " << gstPipeline << "\n";
        cap.open(gstPipeline, cv::CAP_GSTREAMER);
        if(!cap.isOpened()) {
            cerr << "Warning: could not open provided GStreamer pipeline, falling back to default camera\n";
        } else {
            cout << "Opened GStreamer pipeline successfully\n";
        }
    }
    if(!cap.isOpened()) {
        cap.open(0);
        if(!cap.isOpened()) {
            cerr << "Error: cannot open camera\n";
            return -1;
        }
    }

    // Desired low-resolution sampling grid
    int lowW = 64, lowH = 64;

    // Kernel K from paper: [0 -1 0; -1 0 1; 0 1 0]
    Mat K = (Mat_<float>(3,3) << 0, -1, 0,
                                -1, 0, 1,
                                 0,  1, 0);

    bool noiseOn = false;
    double noiseSigma = 8.0; // in same range as pixel values (0-255)
    bool showDiff = false;

    // RNG for Gaussian noise
    std::default_random_engine rng((unsigned)time(nullptr));
    std::normal_distribution<double> gauss(0.0, 1.0);

    // Get capture size (may be 0 if unknown; fall back to 640x480)
    int w = (int)cap.get(CAP_PROP_FRAME_WIDTH);
    int h = (int)cap.get(CAP_PROP_FRAME_HEIGHT);
    if(w <= 0 || h <= 0) { w = 640; h = 480; }

    string winName = "Ghost: Original | Basis-processed | Post-processed";
    namedWindow(winName, WINDOW_NORMAL);
    resizeWindow(winName, min(w*3, 1920), min(h*3/2, 1080));

    Mat frame;
    while(true) {
        cap >> frame;
        if(frame.empty()) {
            // Some cameras/pipelines may return empty frames; continue or break
            cerr << "Warning: empty frame grabbed, retrying...\n";
            waitKey(5);
            continue;
        }

        Mat gray;
        if(frame.channels() == 3) cvtColor(frame, gray, COLOR_BGR2GRAY);
        else gray = frame.clone();

        // Convert to float for filtering (CV_32F)
        Mat grayF;
        gray.convertTo(grayF, CV_32F);

        // BASIS-PROCESSED: apply kernel on full-res with cyclic wrap, then downsample
        Mat basisFiltered = applyKernelWithWrap(grayF, K);
        Mat basisSampled;
        resize(basisFiltered, basisSampled, Size(lowW, lowH), 0, 0, INTER_AREA);

        if(noiseOn) {
            // add measurement noise at sampling stage
            for(int y=0;y<basisSampled.rows;y++){
                float* ptr = basisSampled.ptr<float>(y);
                for(int x=0;x<basisSampled.cols;x++){
                    ptr[x] = ptr[x] + (float)(gauss(rng) * noiseSigma);
                }
            }
        }

        Mat basisUpscaled;
        resize(basisSampled, basisUpscaled, Size(w, h), 0, 0, INTER_NEAREST);

        // POST-PROCESSED: downsample first (simulate measurement), optional noise, then apply kernel with wrap
        Mat sampled;
        resize(grayF, sampled, Size(lowW, lowH), 0, 0, INTER_AREA);
        if(noiseOn) {
            for(int y=0;y<sampled.rows;y++){
                float* ptr = sampled.ptr<float>(y);
                for(int x=0;x<sampled.cols;x++){
                    ptr[x] = ptr[x] + (float)(gauss(rng) * noiseSigma);
                }
            }
        }
        Mat postFiltered = applyKernelWithWrap(sampled, K);
        Mat postUpscaled;
        resize(postFiltered, postUpscaled, Size(w, h), 0, 0, INTER_NEAREST);

        // Prepare displays: normalize and colormap for visibility
        auto toDisplay = [](const Mat &srcFloat)->Mat {
            Mat tmp;
            // Normalize to 0..255 for display
            double mn, mx;
            minMaxLoc(srcFloat, &mn, &mx);
            if(fabs(mx - mn) < 1e-6) {
                tmp = Mat::zeros(srcFloat.size(), CV_8U);
            } else {
                Mat scaled;
                srcFloat.convertTo(scaled, CV_8U, 255.0/(mx - mn), -255.0*mn/(mx - mn));
                tmp = scaled;
            }
            Mat colored;
            applyColorMap(tmp, colored, COLORMAP_BONE);
            return colored;
        };

        Mat origDisplay;
        {
            Mat gray8;
            Mat norm;
            grayF.convertTo(norm, CV_8U);
            applyColorMap(norm, origDisplay, COLORMAP_BONE);
        }

        Mat basisDisplay = toDisplay(basisUpscaled);
        Mat postDisplay  = toDisplay(postUpscaled);

        Mat rightDisplay;
        if(showDiff) {
            // compute basis - post difference and visualize with JET
            Mat bF, pF;
            basisUpscaled.convertTo(bF, CV_32F);
            postUpscaled.convertTo(pF, CV_32F);
            Mat diff = bF - pF;
            Mat diffVis = toDisplay(diff);
            applyColorMap(diffVis, rightDisplay, COLORMAP_JET);
        } else {
            rightDisplay = postDisplay;
        }

        // horizontally concatenate
        Mat combined;
        hconcat(vector<Mat>{origDisplay, basisDisplay, rightDisplay}, combined);

        // overlay text
        string noiseTxt = string("Noise: ") + (noiseOn ? "ON" : "OFF") + " sigma=" + to_string((int)noiseSigma);
        string instr = "n: toggle noise | Up/Down: scale noise | s: toggle diff | q: quit";
        putText(combined, noiseTxt, Point(10,20), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255,255,255), 1, LINE_AA);
        putText(combined, instr, Point(10,40), FONT_HERSHEY_SIMPLEX, 0.45, Scalar(255,255,255), 1, LINE_AA);

        imshow(winName, combined);

        int key = waitKey(1);
        if(key == 27 || key == 'q' || key == 'Q') break;
        if(key == 'n' || key == 'N') noiseOn = !noiseOn;
        if(key == 's' || key == 'S') showDiff = !showDiff;
        // handle arrow keys: on many systems Up/Down map to 2490368 / 2621440; handle common cases
        if(key == 82 || key == 2490368) { // up
            noiseSigma = min(200.0, noiseSigma + 1.0);
        } else if(key == 84 || key == 2621440) { // down
            noiseSigma = max(0.0, noiseSigma - 1.0);
        }
    }

    cap.release();
    destroyAllWindows();
    return 0;
}

