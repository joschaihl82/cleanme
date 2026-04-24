#include <QApplication>
#include <QMainWindow>
#include <QtCharts>
#include <QChartView>
#include <QLineSeries>
#include <QValueAxis>
#include <QTimer>
#include <iostream>
#include <QDebug>
#include <QWidget>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QDateTime>
#include <QVector>
#include <QOpenGLWidget>
#include <QPainter>
#include <cmath>
#include <QComboBox>
#include <QRandomGenerator>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>

#include <alsa/asoundlib.h>

QT_CHARTS_USE_NAMESPACE

class DosimeterWidget: public QWidget {
	Q_OBJECT

public:
	DosimeterWidget(QWidget *parent = nullptr);
	~DosimeterWidget();

public slots:
	void updateData();
	void stopAlert(); // Stop the alert sound

private:
	QChart *chart;
	QLineSeries *series;
	QTimer *timer;
	int pointCount;
	double accumulatedDosage;
	QProgressBar *progressBar;
	QLabel *timeLabel;
	QLabel *dosageLabel;
	QVector<double> history;
	QOpenGLWidget *glWidget;
	snd_pcm_t *alertPcmHandle; // ALSA handle for alert
	QTimer *alertTimer; // Timer to stop the alert
	std::thread alertThread;
	std::mutex alertMutex;
	std::condition_variable alertCv;
	bool alertRequested;
	bool alertStopRequested;

	double translateNoiseToRad(int noiseType);
	void paintGL(QPainter *painter);
	void playAlsaClickSound();
	void playAlert(); // Request the alert sound
	void alertThreadFunction();
};

// Simple Sine Wave Generator
std::vector<short> generateSineWave(double frequency, double duration,
		int sampleRate, double amplitude) {
	int numSamples = static_cast<int>(duration * sampleRate);
	std::vector<short> samples(numSamples);

	for (int i = 0; i < numSamples; ++i) {
		double time = static_cast<double>(i) / sampleRate;
		double value = amplitude * sin(2.0 * M_PI * frequency * time);
		samples[i] = static_cast<short>(value);
	}
	return samples;
}

// Simple Square Wave Generator
std::vector<short> generateSquareWave(double frequency, double duration,
		int sampleRate, double amplitude) {
	int numSamples = static_cast<int>(duration * sampleRate);
	std::vector<short> samples(numSamples);

	for (int i = 0; i < numSamples; ++i) {
		double time = static_cast<double>(i) / sampleRate;
		double value = amplitude
				* ((sin(2.0 * M_PI * frequency * time) >= 0) ? 1.0 : -1.0);
		samples[i] = static_cast<short>(value);
	}
	return samples;
}

// Simple Click Generator
std::vector<short> generateClick(double duration, int sampleRate,
		double amplitude) {
	int numSamples = static_cast<int>(duration * sampleRate);
	std::vector<short> samples(numSamples);
	double frequency = 10000.0; // High frequency for a sharp click.
	for (int i = 0; i < numSamples; ++i) {
		double time = static_cast<double>(i) / sampleRate;
		samples[i] = (short) (amplitude * sin(2.0 * M_PI * frequency * time)
				* exp(-time * 500));
	}
	return samples;
}

// Combine sound waves
std::vector<short> combineWaves(const std::vector<std::vector<short>> &waves) {
	if (waves.empty())
		return {};

	size_t maxLength = 0;
	for (const auto &wave : waves) {
		maxLength = std::max(maxLength, wave.size());
	}

	std::vector<short> combinedWave(maxLength, 0);

	for (size_t i = 0; i < maxLength; ++i) {
		int combinedSample = 0;
		for (const auto &wave : waves) {
			if (i < wave.size()) {
				combinedSample += wave[i];
			}
		}
		combinedWave[i] = static_cast<short>(combinedSample / waves.size()); // Average the samples
	}
	return combinedWave;
}

DosimeterWidget::DosimeterWidget(QWidget *parent) :
		QWidget(parent), pointCount(0), accumulatedDosage(0), alertPcmHandle(
				nullptr), alertRequested(false), alertStopRequested(false) {
	// UI Setup
	QGridLayout *layout = new QGridLayout(this);

	progressBar = new QProgressBar(this);
	progressBar->setRange(0, 100);
	layout->addWidget(progressBar, 0, 0, 1, 2);

	timeLabel = new QLabel(this);
	layout->addWidget(timeLabel, 2, 0);

	dosageLabel = new QLabel(this);
	layout->addWidget(dosageLabel, 2, 1);

	chart = new QChart();
	series = new QLineSeries();
	chart->addSeries(series);
	chart->createDefaultAxes();
	chart->setTitle("Microwave Readings (rad/m²)");

	QChartView *chartView = new QChartView(chart);
	chartView->setRenderHint(QPainter::Antialiasing);
	layout->addWidget(chartView, 1, 0, 1, 2);

	glWidget = new QOpenGLWidget(this);
	layout->addWidget(glWidget, 3, 0, 1, 2);

	// Timer and Data Update
	timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, &DosimeterWidget::updateData);
	timer->start(100); // Update every 100 milliseconds

	// Alert setup
	alertTimer = new QTimer(this);
	connect(alertTimer, &QTimer::timeout, this, &DosimeterWidget::stopAlert);

	alertThread = std::thread(&DosimeterWidget::alertThreadFunction, this);
}

DosimeterWidget::~DosimeterWidget() {
	{
		std::unique_lock<std::mutex> lock(alertMutex);
		alertStopRequested = true;
	}
	alertCv.notify_one();
	if (alertThread.joinable()) {
		alertThread.join();
	}
	if (alertPcmHandle) {
		snd_pcm_close(alertPcmHandle);
	}
	delete alertTimer;
}

void DosimeterWidget::updateData() {
	// Simulate noise type (replace with actual sensor data)
	int noiseType = QRandomGenerator::global()->bounded(5);

	double radValue = translateNoiseToRad(noiseType);
	accumulatedDosage += radValue;

	series->append(pointCount, radValue);
	history.append(radValue);

	if (history.size() > 15 * 10) { // 15 seconds of history (10 samples/second)
		history.removeFirst();
	}

	pointCount++;

	// Update UI
	progressBar->setValue(qMin(100, (int) (radValue * 10))); // Example scaling
	timeLabel->setText(QDateTime::currentDateTime().toString("hh:mm:ss.zzz")); // Include milliseconds
	dosageLabel->setText(QString("Dosage: %1 rad/m²").arg(accumulatedDosage));

	if (pointCount > 100) {
		chart->axisX()->setRange(pointCount - 100, pointCount);
	} else {
		chart->axisX()->setRange(0, 100);
	}

	glWidget->update();
	playAlsaClickSound();

	if (radValue > 3.0) { // Threshold for high radiation
		playAlert();
	}
}

double DosimeterWidget::translateNoiseToRad(int noiseType) {
	// Example translation table (replace with your actual data)
	switch (noiseType) {
	case 0:
		return 0.1;
	case 1:
		return 0.5;
	case 2:
		return 1.0;
	case 3:
		return 2.0;
	case 4:
		return 5.0;
	default:
		return 0.0;
	}
}

void DosimeterWidget::paintGL(QPainter *painter) {
	painter->fillRect(glWidget->rect(), Qt::black);

	if (history.isEmpty())
		return;

	int width = glWidget->width();
	int height = glWidget->height();
	int numPoints = history.size();
	double maxRad = 5.0; // Adjust based on your max expected rad value

	painter->setPen(Qt::green);

	for (int i = 1; i < numPoints; ++i) {
		int x1 = (i - 1) * width / numPoints;
		int y1 = height - (history[i - 1] / maxRad) * height;
		int x2 = i * width / numPoints;
		int y2 = height - (history[i] / maxRad) * height;

		painter->drawLine(x1, y1, x2, y2);
	}
}

void DosimeterWidget::playAlsaClickSound() {
	snd_pcm_t *pcm_handle;
	snd_pcm_hw_params_t *params;
	unsigned int sample_rate = 44100;
	unsigned int channels = 1;
	unsigned int duration_ms = 10; // Short duration for a click
	snd_pcm_uframes_t frames = sample_rate * duration_ms / 1000;
	short *buffer = new short[frames];

	// Synthesize a click sound (short burst of a high frequency)
	double frequency = 2000.0; // High frequency for a click
	double amplitude = 32000.0; // Max amplitude for 16-bit audio
	for (snd_pcm_uframes_t i = 0; i < frames; ++i) {
		double time = (double) i / sample_rate;
		buffer[i] = (short) (amplitude * sin(2.0 * M_PI * frequency * time)
				* exp(-time * 100)); // Exponential decay
	}

	// Open ALSA device
	int rc = snd_pcm_open(&pcm_handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
	if (rc < 0) {
		std::cerr << "ALSA open error: " << snd_strerror(rc) << std::endl;
		delete[] buffer;
		return;
	}

	// Allocate hardware parameters
	snd_pcm_hw_params_alloca(&params);
	snd_pcm_hw_params_any(pcm_handle, params);

	// Set hardware parameters
	snd_pcm_hw_params_set_access(pcm_handle, params,
			SND_PCM_ACCESS_RW_INTERLEAVED);
	snd_pcm_hw_params_set_format(pcm_handle, params, SND_PCM_FORMAT_S16_LE);
	snd_pcm_hw_params_set_channels(pcm_handle, params, channels);
	snd_pcm_hw_params_set_rate_near(pcm_handle, params, &sample_rate, nullptr);
	snd_pcm_hw_params_set_period_size_near(pcm_handle, params, &frames,
			nullptr);

	// Write parameters to device
	rc = snd_pcm_hw_params(pcm_handle, params);
	if (rc < 0) {
		std::cerr << "ALSA set params error: " << snd_strerror(rc) << std::endl;
		snd_pcm_close(pcm_handle);
		delete[] buffer;
		return;
	}

	// Write data to device
	rc = snd_pcm_writei(pcm_handle, buffer, frames);
	if (rc < 0) {
		std::cerr << "ALSA write error: " << snd_strerror(rc) << std::endl;
	}

	// Drain and close
	snd_pcm_drain(pcm_handle);
	snd_pcm_close(pcm_handle);
	delete[] buffer;
}

void DosimeterWidget::playAlert() {
	{
		std::unique_lock<std::mutex> lock(alertMutex);
		alertRequested = true;
	}
	alertCv.notify_one();
}

void DosimeterWidget::alertThreadFunction() {
	while (true) {
		std::unique_lock<std::mutex> lock(alertMutex);
		alertCv.wait(lock, [this] {
			return alertRequested || alertStopRequested;
		});

		if (alertStopRequested) {
			break;
		}

		if (alertRequested) {
			alertRequested = false;

			if (alertPcmHandle == nullptr) {
				// Initialize ALSA for alert sound
				int rc = snd_pcm_open(&alertPcmHandle, "default",
						SND_PCM_STREAM_PLAYBACK, 0);
				if (rc < 0) {
					std::cerr << "ALSA alert open error: " << snd_strerror(rc)
							<< std::endl;
					continue;
				}

				snd_pcm_hw_params_t *params;
				snd_pcm_hw_params_alloca(&params);
				snd_pcm_hw_params_any(alertPcmHandle, params);
				unsigned int sampleRate = 44100;
				snd_pcm_hw_params_set_access(alertPcmHandle, params,
						SND_PCM_ACCESS_RW_INTERLEAVED);
				snd_pcm_hw_params_set_format(alertPcmHandle, params,
						SND_PCM_FORMAT_S16_LE);
				snd_pcm_hw_params_set_channels(alertPcmHandle, params, 1);
				snd_pcm_hw_params_set_rate_near(alertPcmHandle, params,
						&sampleRate, nullptr);
				snd_pcm_hw_params(alertPcmHandle, params);
			}

			double duration = 5.0; // 5 seconds alert
			double amplitude = 32000.0; // Max amplitude for 16-bit audio
			double baseFrequency = 440.0; // Base tone frequency
			double clickFrequency = 10; // clicks per second
			int sampleRate = 44100;

			// Generate tones
			std::vector<short> baseTone = generateSquareWave(baseFrequency,
					duration, sampleRate, amplitude);
			std::vector<short> modulatedTone = generateSineWave(
					baseFrequency * 1.5, duration, sampleRate, amplitude * 0.5); // Modulation tone
			std::vector<short> clickTrack;

			for (double t = 0; t < duration; t += (1.0 / clickFrequency)) {
				std::vector<short> click = generateClick(0.005, sampleRate,
						amplitude);
				clickTrack.insert(clickTrack.end(), click.begin(), click.end());
			}

			// Combine tones
			std::vector<std::vector<short>> combinedTones = { baseTone,
					modulatedTone, clickTrack };
			std::vector<short> combinedWave = combineWaves(combinedTones);

			// Play the combined wave
			snd_pcm_uframes_t frames = combinedWave.size();
			short *buffer = combinedWave.data();
			snd_pcm_writei(alertPcmHandle, buffer, frames);
		}
	}
}

void DosimeterWidget::stopAlert() {
	if (alertPcmHandle) {
		snd_pcm_drain(alertPcmHandle);
		alertTimer->stop();
	}
}

int main(int argc, char *argv[]) {
	QApplication app(argc, argv);
	DosimeterWidget dosimeter;
	dosimeter.show();
	return app.exec();
}

#include "main.moc"
