// ghost_filter.cpp
// Live ghost-image-inspired filter using OpenCV4 (C++). Compile with:
// g++ -std=c++17 ghost_filter.cpp `pkg-config --cflags --libs opencv4` -O2 -o ghost_filter

#include <opencv2/opencv.hpp>
#include <iostream>
#include <random>

using namespace cv;
using namespace std;

static void help() {
    cout << "Live Ghost Video Filter\n"
         << "Keys:\n"
         << "  q, ESC : quit\n"
         << "  n      : toggle additive measurement noise\n"
         << "  Up/Down: increase/decrease noise sigma\n"
         << "  s      : toggle show difference (basis - post)\n";
}

int main(int argc, char** argv) {
    help();

    // Parameters
    int lowW = 64, lowH = 64; // low-resolution sampling simulating bucket/pixel grid
    bool noiseOn = false;
    double noiseSigma = 8.0; // synthetic measurement noise amplitude (0-255 scale)
    bool showDiff = false;

    // Edge kernel K from the paper
    Mat K = (Mat_<float>(3,3) << 0, -1, 0,
                                -1, 0, 1,
                                 0,  1, 0);

    VideoCapture cap(0);
    if(!cap.isOpened()){
        cerr << "Error: cannot open default camera\n";
        return -1;
    }

    // Get capture frame size
    int w = (int)cap.get(CAP_PROP_FRAME_WIDTH);
    int h = (int)cap.get(CAP_PROP_FRAME_HEIGHT);
    if(w <= 0 || h <= 0){ w = 640; h = 480; }

    namedWindow("GhostFilter: Original | Basis-processed | Post-processed", WINDOW_NORMAL);
    resizeWindow("GhostFilter: Original | Basis-processed | Post-processed", w*3/2, h);

    std::default_random_engine rng((unsigned)time(nullptr));
    std::normal_distribution<double> gauss(0.0, 1.0);

    Mat frame;
    while(true){
        cap >> frame;
        if(frame.empty()) break;

        Mat gray;
        cvtColor(frame, gray, COLOR_BGR2GRAY);
        gray.convertTo(gray, CV_32F); // use float for filtering

        // BASIS-PROCESSED: Apply kernel first (full-res), then downsample
        Mat basisFiltered;
        filter2D(gray, basisFiltered, -1, K, Point(-1,-1), 0, BORDER_WRAP); // cyclic bc similar to paper
        Mat basisSampled;
        resize(basisFiltered, basisSampled, Size(lowW, lowH), 0, 0, INTER_AREA);
        // simulate measurement noise at sampling stage if noiseOn
        if(noiseOn){
            for(int y=0;y<basisSampled.rows;y++){
                float* rowptr = basisSampled.ptr<float>(y);
                for(int x=0;x<basisSampled.cols;x++){
                    double r = gauss(rng) * noiseSigma;
                    rowptr[x] = (float)(rowptr[x] + r);
                }
            }
        }
        Mat basisUpscaled;
        resize(basisSampled, basisUpscaled, Size(w, h), 0, 0, INTER_NEAREST);
        Mat basisDisplay;
        basisUpscaled.convertTo(basisDisplay, CV_8U);
        applyColorMap(basisDisplay, basisDisplay, COLORMAP_BONE);

        // POST-PROCESSED: Downsample first (simulate measurement), then apply kernel to low-res image
        Mat sampled;
        Mat temp = gray.clone();
        if(noiseOn){
            // add noise at measurement (low-res) stage
            Mat tempDown;
            resize(temp, tempDown, Size(lowW, lowH), 0, 0, INTER_AREA);
            for(int y=0;y<tempDown.rows;y++){
                float* rptr = tempDown.ptr<float>(y);
                for(int x=0;x<tempDown.cols;x++){
                    double r = gauss(rng) * noiseSigma;
                    rptr[x] = (float)(rptr[x] + r);
                }
            }
            sampled = tempDown;
        } else {
            resize(temp, sampled, Size(lowW, lowH), 0, 0, INTER_AREA);
        }
        Mat postFiltered;
        filter2D(sampled, postFiltered, -1, K, Point(-1,-1), 0, BORDER_WRAP);
        Mat postUpscaled;
        resize(postFiltered, postUpscaled, Size(w, h), 0, 0, INTER_NEAREST);
        Mat postDisplay;
        postUpscaled.convertTo(postDisplay, CV_8U);
        applyColorMap(postDisplay, postDisplay, COLORMAP_BONE);

        // Original for comparison (normalized display)
        Mat origDisplay;
        Mat gray8;
        Mat grayNorm;
        normalize(gray, grayNorm, 0, 255, NORM_MINMAX);
        grayNorm.convertTo(gray8, CV_8U);
        applyColorMap(gray8, origDisplay, COLORMAP_BONE);

        // Compose a horizontal strip: original | basis | post (or show diff)
        Mat left = origDisplay;
        Mat middle = basisDisplay;
        Mat right = showDiff ? Mat::zeros(h, w, middle.type()) : postDisplay;

        if(showDiff){
            // compute basis - post difference (float) -> visualize
            Mat bF, pF;
            basisUpscaled.convertTo(bF, CV_32F);
            postUpscaled.convertTo(pF, CV_32F);
            Mat diff = bF - pF; // positive values = basis > post
            // scale for visualization
            double mn, mx;
            minMaxLoc(diff, &mn, &mx);
            Mat diffNorm;
            if(mx - mn < 1e-6) diffNorm = Mat::zeros(diff.size(), CV_8U);
            else {
                diff.convertTo(diffNorm, CV_8U, 255.0/(mx - mn), -255.0*mn/(mx - mn));
            }
            applyColorMap(diffNorm, right, COLORMAP_JET);
        }

        // concat horizontally
        Mat topRow;
        hconcat(vector<Mat>{left, middle, right}, topRow);

        // overlay text info
        string noiseTxt = string("Noise: ") + (noiseOn ? "ON" : "OFF") + " sigma=" + to_string((int)noiseSigma);
        string instr = "n: toggle noise | Up/Down: scale noise | s: toggle diff | q: quit";
        putText(topRow, noiseTxt, Point(10,20), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255,255,255), 1, LINE_AA);
        putText(topRow, instr, Point(10,40), FONT_HERSHEY_SIMPLEX, 0.45, Scalar(255,255,255), 1, LINE_AA);

        imshow("GhostFilter: Original | Basis-processed | Post-processed", topRow);

        // handle keys
        int key = waitKey(1);
        if(key == 27 || key == 'q' || key == 'Q') break;
        if(key == 'n' || key == 'N') noiseOn = !noiseOn;
        if(key == 's' || key == 'S') showDiff = !showDiff;
        if(key == 82) { // up arrow
            noiseSigma = min(200.0, noiseSigma + 1.0);
        } else if(key == 84) { // down arrow
            noiseSigma = max(0.0, noiseSigma - 1.0);
        }
    }

    cap.release();
    destroyAllWindows();
    return 0;
}

