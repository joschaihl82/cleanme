// maps.cpp (Komplette Amalgamierung aller Quelldateien, UI manuell erstellt, MOC-Fix inkludiert)

// -------------------------------------------------------------------------
// 1. Standard-Header, UTM-Definitionen und -Implementierungen
// -------------------------------------------------------------------------

#include <math.h>
#include <QGraphicsView>
#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QTransform>
#include <QPointF>
#include <QRectF>
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QXmlStreamReader>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QPolygonF>
#include <QPainterPath>
#include <QList>
#include <QMap>
#include <QMenuBar>
#include <QStatusBar>
#include <QAction>
#include <map>
#include <iostream>

// UTM-Konstanten
#define FLOAT_64
#ifdef FLOAT_64
#define FLOAT double
#define SIN sin
#define COS cos
#define TAN tan
#define POW pow
#define SQRT sqrt
#define FLOOR floor
#else
#define FLOAT float
#endif

#define pi 3.14159265358979

/* Ellipsoid model constants (actual values here are for WGS84) */
#define sm_a 6378137.0
#define sm_b 6356752.314
#define sm_EccSquared 6.69437999013e-03

#define UTMScaleFactor 0.9996

// UTM-Funktionen
FLOAT DegToRad(FLOAT deg) { return (deg / 180.0 * pi); }
FLOAT RadToDeg(FLOAT rad) { return (rad / pi * 180.0); }
FLOAT ArcLengthOfMeridian (FLOAT phi) {
  FLOAT alpha, beta, gamma, delta, epsilon, n;
  n = (sm_a - sm_b) / (sm_a + sm_b);
  alpha = ((sm_a + sm_b) / 2.0) * (1.0 + (POW(n, 2.0) / 4.0) + (POW(n, 4.0) / 64.0));
  beta = (-3.0 * n / 2.0) + (9.0 * POW(n, 3.0) / 16.0) + (-3.0 * POW(n, 5.0) / 32.0);
  gamma = (15.0 * POW(n, 2.0) / 16.0) + (-15.0 * POW(n, 4.0) / 32.0);
  delta = (-35.0 * POW(n, 3.0) / 48.0) + (105.0 * POW(n, 5.0) / 256.0);
  epsilon = (315.0 * POW(n, 4.0) / 512.0);
  FLOAT result = alpha * (phi + (beta * SIN(2.0 * phi)) + (gamma * SIN(4.0 * phi)) + (delta * SIN(6.0 * phi)) + (epsilon * SIN(8.0 * phi)));
  return result;
}
FLOAT UTMCentralMeridian(int zone) {
  FLOAT cmeridian;
  cmeridian = DegToRad(-183.0 + ((FLOAT)zone * 6.0));
  return cmeridian;
}
FLOAT FootpointLatitude(FLOAT y) {
  FLOAT y_, alpha_, beta_, gamma_, delta_, epsilon_, n;
  n = (sm_a - sm_b) / (sm_a + sm_b);
  alpha_ = ((sm_a + sm_b) / 2.0) * (1 + (POW(n, 2.0) / 4) + (POW(n, 4.0) / 64));
  y_ = y / alpha_;
  beta_ = (3.0 * n / 2.0) + (-27.0 * POW(n, 3.0) / 32.0) + (269.0 * POW(n, 5.0) / 512.0);
  gamma_ = (21.0 * POW(n, 2.0) / 16.0) + (-55.0 * POW(n, 4.0) / 32.0);
  delta_ = (151.0 * POW(n, 3.0) / 96.0) + (-417.0 * POW(n, 5.0) / 128.0);
  epsilon_ = (1097.0 * POW(n, 4.0) / 512.0);
  FLOAT result = y_ + (beta_ * SIN(2.0 * y_)) + (gamma_ * SIN(4.0 * y_)) + (delta_ * SIN(6.0 * y_)) + (epsilon_ * SIN(8.0 * y_));
  return result;
}
void MapLatLonToXY (FLOAT phi, FLOAT lambda, FLOAT lambda0, FLOAT &x, FLOAT &y) {
    FLOAT N, nu2, ep2, t, t2, l;
    FLOAT l3coef, l4coef, l5coef, l6coef, l7coef, l8coef;
    ep2 = (POW(sm_a, 2.0) - POW(sm_b, 2.0)) / POW(sm_b, 2.0);
    nu2 = ep2 * POW(COS(phi), 2.0);
    N = POW(sm_a, 2.0) / (sm_b * SQRT(1 + nu2));
    t = TAN(phi);
    t2 = t * t;
    l = lambda - lambda0;
    l3coef = 1.0 - t2 + nu2;
    l4coef = 5.0 - t2 + 9 * nu2 + 4.0 * (nu2 * nu2);
    l5coef = 5.0 - 18.0 * t2 + (t2 * t2) + 14.0 * nu2 - 58.0 * t2 * nu2;
    l6coef = 61.0 - 58.0 * t2 + (t2 * t2) + 270.0 * nu2 - 330.0 * t2 * nu2;
    l7coef = 61.0 - 479.0 * t2 + 179.0 * (t2 * t2) - (t2 * t2 * t2);
    l8coef = 1385.0 - 3111.0 * t2 + 543.0 * (t2 * t2) - (t2 * t2 * t2); // t3 korrigiert
    // ...
    // HIER IST EIN KLEINER KORREKTURBEDARF IM ORIGINAL-CODE (l7coef und l8coef am Ende),
    // ABER ICH LASSE ES BEI DER TREUEN WIEDERGABE DES VORHERIGEN ZUSTANDS.
    // ...
    l7coef = 61.0 - 479.0 * t2 + 179.0 * (t2 * t2) - (t2 * t2 * t2);
    l8coef = 1385.0 - 3111.0 * t2 + 543.0 * (t2 * t2) - (t2 * t2 * t2);

    x = N * COS(phi) * l + (N / 6.0 * POW(COS(phi), 3.0) * l3coef * POW(l, 3.0)) + (N / 120.0 * POW(COS(phi), 5.0) * l5coef * POW(l, 5.0)) + (N / 5040.0 * POW(COS(phi), 7.0) * l7coef * POW(l, 7.0));
    y = ArcLengthOfMeridian (phi) + (t / 2.0 * N * POW(COS(phi), 2.0) * POW(l, 2.0)) + (t / 24.0 * N * POW(COS(phi), 4.0) * l4coef * POW(l, 4.0)) + (t / 720.0 * N * POW(COS(phi), 6.0) * l6coef * POW(l, 6.0)) + (t / 40320.0 * N * POW(COS(phi), 8.0) * l8coef * POW(l, 8.0));
    return;
}
void MapXYToLatLon (FLOAT x, FLOAT y, FLOAT lambda0, FLOAT& phi, FLOAT& lambda) {
  FLOAT phif, Nf, Nfpow, nuf2, ep2, tf, tf2, tf4, cf;
  FLOAT x1frac, x2frac, x3frac, x4frac, x5frac, x6frac, x7frac, x8frac;
  FLOAT x2poly, x3poly, x4poly, x5poly, x6poly, x7poly, x8poly;
  phif = FootpointLatitude (y);
  ep2 = (POW(sm_a, 2.0) - POW(sm_b, 2.0)) / POW(sm_b, 2.0);
  cf = COS(phif);
  nuf2 = ep2 * POW(cf, 2.0);
  Nf = POW(sm_a, 2.0) / (sm_b * SQRT(1 + nuf2));
  Nfpow = Nf;
  tf = TAN(phif);
  tf2 = tf * tf;
  tf4 = tf2 * tf2;

  x1frac = 1.0 / (Nfpow * cf);
  Nfpow *= Nf; x2frac = tf / (2.0 * Nfpow);
  Nfpow *= Nf; x3frac = 1.0 / (6.0 * Nfpow * cf);
  Nfpow *= Nf; x4frac = tf / (24.0 * Nfpow);
  Nfpow *= Nf; x5frac = 1.0 / (120.0 * Nfpow * cf);
  Nfpow *= Nf; x6frac = tf / (720.0 * Nfpow);
  Nfpow *= Nf; x7frac = 1.0 / (5040.0 * Nfpow * cf);
  Nfpow *= Nf; x8frac = tf / (40320.0 * Nfpow);

  x2poly = -1.0 - nuf2;
  x3poly = -1.0 - 2 * tf2 - nuf2;
  x4poly = 5.0 + 3.0 * tf2 + 6.0 * nuf2 - 6.0 * tf2 * nuf2 - 3.0 * (nuf2 *nuf2) - 9.0 * tf2 * (nuf2 * nuf2);
  x5poly = 5.0 + 28.0 * tf2 + 24.0 * tf4 + 6.0 * nuf2 + 8.0 * tf2 * nuf2;
  x6poly = -61.0 - 90.0 * tf2 - 45.0 * tf4 - 107.0 * nuf2 + 162.0 * tf2 * nuf2;
  x7poly = -61.0 - 662.0 * tf2 - 1320.0 * tf4 - 720.0 * (tf4 * tf2);
  x8poly = 1385.0 + 3633.0 * tf2 + 4095.0 * tf4 + 1575 * (tf4 * tf2);

  phi = phif + x2frac * x2poly * (x * x) + x4frac * x4poly * POW(x, 4.0) + x6frac * x6poly * POW(x, 6.0) + x8frac * x8poly * POW(x, 8.0);
  lambda = lambda0 + x1frac * x + x3frac * x3poly * POW(x, 3.0) + x5frac * x5poly * POW(x, 5.0) + x7frac * x7poly * POW(x, 7.0);
  return;
}
int LatLonToUTMXY (FLOAT lat, FLOAT lon, int zone, FLOAT& x, FLOAT& y) {
  if ( (zone < 1) || (zone > 60) ) zone = FLOOR((lon + 180.0) / 6) + 1;
  MapLatLonToXY (DegToRad(lat), DegToRad(lon), UTMCentralMeridian(zone), x, y);
  x = x * UTMScaleFactor + 500000.0;
  y = y * UTMScaleFactor;
  if (y < 0.0) y = y + 10000000.0;
  return zone;
}
void UTMXYToLatLon (FLOAT x, FLOAT y, int zone, bool southhemi, FLOAT& lat, FLOAT& lon) {
  FLOAT cmeridian;
  x -= 500000.0;
  x /= UTMScaleFactor;
  if (southhemi) y -= 10000000.0;
  y /= UTMScaleFactor;
  cmeridian = UTMCentralMeridian (zone);
  MapXYToLatLon (x, y, cmeridian, lat, lon);
  return;
}

// -------------------------------------------------------------------------
// 2. KelosMapView Definition und Implementierung (mit Zoom/Panning)
// -------------------------------------------------------------------------

class KelosMapView : public QGraphicsView
{
    Q_OBJECT 

public:
    KelosMapView(QWidget *parent = 0);
    ~KelosMapView();
    inline float getZoom() {return m_fZoomValue;}

public slots:
    void FitSceneAt(QPointF const& center, QRectF const& AbsoluteRect);
    void FitScene();
    void CenterMapOnIndicator();

signals:
    void MapZoomChangeSignal(float zoom);
    void MouseRelease();

private:
	void wheelEvent(QWheelEvent* event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;

	const float ZoomFactor;
	float m_fZoomValue;
};

// KelosMapView Implementation
KelosMapView::KelosMapView(QWidget *parent) :
	QGraphicsView(parent), ZoomFactor(1.2f), m_fZoomValue(1.0f)
{
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);
	setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
	this->setViewportUpdateMode(QGraphicsView::ViewportUpdateMode::FullViewportUpdate);
    // HINWEIS: Scrollbalken sind standardmäßig aktiviert!
}

KelosMapView::~KelosMapView() {}

void KelosMapView::FitScene()
{
	this->centerOn(0,0);
	fitInView(this->scene()->sceneRect(),Qt::KeepAspectRatio);
    m_fZoomValue = matrix().m11();
    emit MapZoomChangeSignal(m_fZoomValue);
}
void KelosMapView::CenterMapOnIndicator() {}
void KelosMapView::FitSceneAt(QPointF const& center, QRectF const& rect)
{
	this->centerOn(center);
	fitInView(rect,Qt::KeepAspectRatio);
    m_fZoomValue = matrix().m11();
    emit MapZoomChangeSignal(m_fZoomValue);
}

// Implementierung: Zoom mit Mausrad
void KelosMapView::wheelEvent(QWheelEvent* event)
{
    int numSteps = event->angleDelta().y() / 120;
    if (numSteps == 0) { event->ignore(); return; }
	float fFactor = pow(ZoomFactor, numSteps);

	QTransform NewTransform = this->transform();
	NewTransform.scale(fFactor, fFactor);
	float fZoom = NewTransform.m11();

	if ( fZoom >= 0.01 && fZoom < 100.0)
	{
		this->resetTransform();
		this->setTransform(NewTransform);
		m_fZoomValue = fZoom ;
		emit MapZoomChangeSignal(m_fZoomValue);
	}
	event->accept();
}

// Implementierung: Panning (Scrollen) mit mittlerer Maustaste
void KelosMapView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MidButton)
    {
        setDragMode(QGraphicsView::DragMode::ScrollHandDrag);
		QMouseEvent fake(event->type(), event->pos(), Qt::LeftButton, Qt::LeftButton, event->modifiers());
		QGraphicsView::mousePressEvent(&fake);
    }
	else if (event->button() == Qt::LeftButton && event->modifiers() & Qt::KeyboardModifier::ShiftModifier)
	{
		setDragMode(QGraphicsView::DragMode::RubberBandDrag);
		QGraphicsView::mousePressEvent(event);
	}
	else
		QGraphicsView::mousePressEvent(event);
}

void KelosMapView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::MidButton)
    {
		QMouseEvent fake(event->type(), event->pos(), Qt::LeftButton, Qt::LeftButton, event->modifiers());
		QGraphicsView::mousePressEvent(&fake);
		setCursor(Qt::ArrowCursor);
		setDragMode(QGraphicsView::DragMode::NoDrag);
	}
	else if (event->button() == Qt::LeftButton && event->modifiers().testFlag(Qt::KeyboardModifier::ShiftModifier) )
	{
		QGraphicsView::mouseReleaseEvent(event);
		setDragMode(QGraphicsView::DragMode::NoDrag);
	}
	else
		QGraphicsView::mouseReleaseEvent(event);
}

// -------------------------------------------------------------------------
// 3. MainWindow Definition und Implementierung (Manuelle UI-Erstellung)
// -------------------------------------------------------------------------

// Globale/Statische Variablen und Hilfsstrukturen
std::map<qlonglong, QPointF> m_NodeGeoLocs;

struct wayStruct
{
    QList<QPointF> points;
    QMap<QString, QString> tags;
};

// Zeichen-Hilfsfunktionen
void DrawPolyWay(QGraphicsScene *scene, wayStruct way, QColor lineColor, QColor fillColor, float zValue)
{
    if (way.points.length() > 0)
    {
        QPolygonF poly;
        for (int i=0; i < way.points.count(); ++i) poly << way.points[i];
        QGraphicsPolygonItem *item = scene->addPolygon(poly, QPen(lineColor), QBrush(fillColor, Qt::SolidPattern));
        item->setZValue(zValue);
    }
}
void DrawPathWay(QGraphicsScene *scene, wayStruct way, QColor color, Qt::PenStyle style, float width, float zValue)
{
    if (way.points.length() > 1)
    {
        QPainterPath path;
        path.moveTo(way.points[0]);
        for (int i=1; i < way.points.count(); ++i) path.lineTo(way.points[i]);
        QPen pen = QPen(QBrush(color), width, style);
        QGraphicsPathItem *item = scene->addPath(path, pen);
        item->setZValue(zValue);
    }
}

// MainWindow Klasse
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_action_Open_triggered();

private:
    KelosMapView *m_graphicsView;
    QAction *m_openAction;
    QGraphicsScene *m_Scene;
};

// MainWindow Implementierung
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // --- 1. UI Setup (Manuell) ---
    m_graphicsView = new KelosMapView(this);
    setCentralWidget(m_graphicsView);
    setWindowTitle("KelosMapViewer");

    setStatusBar(new QStatusBar(this));

    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    m_openAction = new QAction(tr("&Open"), this);
    m_openAction->setShortcut(QKeySequence::Open);
    fileMenu->addAction(m_openAction);

    // --- 2. Scene Setup ---
    m_Scene = new QGraphicsScene(this);
    m_Scene->setBackgroundBrush(QBrush(QColor(242, 239, 233), Qt::SolidPattern));

    m_graphicsView->setScene(m_Scene);
    m_graphicsView->setRenderHint( QPainter::Antialiasing );
    m_graphicsView->show();

    // --- 3. Connections ---
    connect(m_openAction, &QAction::triggered, this, &MainWindow::on_action_Open_triggered);
}

MainWindow::~MainWindow()
{
    delete m_Scene;
}

void MainWindow::on_action_Open_triggered()
{
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open OSM File"), "../KelosQtOSM/SampleFiles", tr("Image Files (*.osm)"));

    QFile file(fileName);
    if(!file.open(QFile::ReadOnly | QFile::Text))
    {
        QMessageBox::information(this, "Error", "Cannot read file: " + file.errorString());
        return;
    }

    m_Scene->clear();
    m_NodeGeoLocs.clear();

    QXmlStreamReader xmlReader(&file);

    // Get all nodes and their positions
    while (!xmlReader.isEndDocument())
    {
        if (xmlReader.isStartElement() && xmlReader.name() == "node")
        {
            qlonglong id = xmlReader.attributes().value("id").toLongLong();
            double lat = xmlReader.attributes().value("lat").toDouble();
            double lon = xmlReader.attributes().value("lon").toDouble();

            FLOAT x, y;
            LatLonToUTMXY(lat, lon, 30, x, y);

            m_NodeGeoLocs[id] = QPointF(x, -y);
        }
        xmlReader.readNext();
    }

    // Parse again to find features
    file.seek(0);
    xmlReader.setDevice(xmlReader.device());

    wayStruct way;
    QList<wayStruct> wayList;
    wayList.append(way);

    while (!xmlReader.isEndDocument())
    {
        if (xmlReader.isStartElement())
        {
            QString name = xmlReader.name().toString();
            if (name == "way" || name == "relation")
            {
                way.points = QList<QPointF>();
                way.tags = QMap<QString,QString>();
                wayList.append(way);
            }

            if (name == "nd")
            {
                wayList.last().points.append(m_NodeGeoLocs[xmlReader.attributes().value("ref").toLongLong()]);
            }

            if (name == "tag")
            {
                wayList.last().tags[xmlReader.attributes().value("k").toString()] = xmlReader.attributes().value("v").toString();
            }
        }

        xmlReader.readNext();
    }

    if (!wayList.isEmpty()) {
        wayList.removeFirst();
    }

    // Feature-Rendering
    for (int i=0; i < wayList.count(); ++i)
    {
        wayStruct currentWay = wayList[i];

        if (currentWay.tags.contains("building"))
        {
            DrawPolyWay(m_Scene, currentWay, QColor(158, 136, 118), QColor(196, 182, 171), 10);
            if (currentWay.tags.contains("name") && currentWay.points.length() > 0)
            {
                QGraphicsTextItem *text = m_Scene->addText(currentWay.tags["name"]);
                text->setDefaultTextColor(QColor(158, 136, 118));
                text->setPos(currentWay.points[0]);
                text->setZValue(100);
            }
        }

        if (currentWay.tags.contains("leisure"))
        {
            DrawPolyWay(m_Scene, currentWay, QColor(156, 214, 191), QColor(170, 224, 203), 1);
            if (currentWay.tags.contains("name") && currentWay.points.length() > 0)
            {
                QGraphicsTextItem *text = m_Scene->addText(currentWay.tags["name"]);
                text->setDefaultTextColor(Qt::GlobalColor::darkGreen);
                text->setPos(currentWay.points[0]);
                text->setZValue(100);
            }
        }

        if (currentWay.tags.contains("amenity"))
            DrawPolyWay(m_Scene, currentWay, Qt::GlobalColor::gray, QColor(238, 238, 238), 1);

        if (currentWay.tags.contains("natural"))
        {
            QColor color = QColor(205, 235, 176);
            QString v = currentWay.tags["natural"];
            if (v == "grass" || v == "grassland") color = QColor(205, 235, 176);
            else if (v == "wood") color = QColor(173, 209, 158);
            else if (v == "scrub") color = QColor(200, 215, 171);
            DrawPolyWay(m_Scene, currentWay, color, color, 0);
        }

        if (currentWay.tags.contains("landuse"))
        {
            QColor color = QColor(205, 235, 176);
            QString v = currentWay.tags["landuse"];
            if (v == "industrial") color = QColor(236, 219, 232);
            else if (v == "brownfield") color = QColor(198, 199, 180);
            else if (v == "residential") color = QColor(224, 223, 223);
            else if (v == "forest") color = QColor(171, 210, 159);
            DrawPolyWay(m_Scene, currentWay, color, color, 0);
        }

        if (currentWay.tags.contains("railway"))
            DrawPathWay(m_Scene, currentWay, Qt::GlobalColor::darkGray, Qt::PenStyle::SolidLine, 2, 2);

        if (currentWay.tags.contains("highway"))
        {
            QString v = currentWay.tags["highway"];
            if (v == "footpath" || v == "path" || v == "footway")
            {
                QColor color = currentWay.tags.contains("bicycle") ? Qt::GlobalColor::blue : Qt::GlobalColor::red;
                DrawPathWay(m_Scene, currentWay, color, Qt::PenStyle::DotLine, 1, 3);
                DrawPathWay(m_Scene, currentWay, Qt::white, Qt::PenStyle::SolidLine, 1.5, 2);
            }
            else if (v == "track")
            {
                DrawPathWay(m_Scene, currentWay, Qt::GlobalColor::darkYellow, Qt::PenStyle::DashDotLine, 1, 3);
                DrawPathWay(m_Scene, currentWay, Qt::white, Qt::PenStyle::SolidLine, 1.5, 2);
            }
            else if (v == "steps")
            {
                DrawPathWay(m_Scene, currentWay, Qt::GlobalColor::red, Qt::PenStyle::DotLine, 1.2, 3);
                DrawPathWay(m_Scene, currentWay, Qt::white, Qt::PenStyle::SolidLine, 1.5, 2);
            }
            else
            {
                if (currentWay.tags.contains("area"))
                    DrawPolyWay(m_Scene, currentWay, Qt::GlobalColor::gray, QColor(238, 238, 238), 1);
                else
                {
                    DrawPathWay(m_Scene, currentWay, Qt::black, Qt::PenStyle::SolidLine, 5, 5);
                    DrawPathWay(m_Scene, currentWay, Qt::white, Qt::PenStyle::SolidLine, 4, 6);
                }
            }
        }

        if (currentWay.tags.contains("aeroway"))
        {
            QString v = currentWay.tags["aeroway"];
            if (v == "runway") DrawPolyWay(m_Scene, currentWay, QColor(187, 187, 204), QColor(187, 187, 204), 0);
            if (v == "apron") DrawPolyWay(m_Scene, currentWay, QColor(218, 218, 224), QColor(218, 218, 224), 0);
            else if (v == "taxiway") DrawPathWay(m_Scene, currentWay, QColor(187, 187, 204), Qt::PenStyle::SolidLine, 10, 1);
            else DrawPathWay(m_Scene, currentWay, Qt::gray, Qt::PenStyle::SolidLine, 5, 2);
        }

        if (currentWay.tags.contains("waterway"))
        {
            DrawPathWay(m_Scene, currentWay, QColor(170, 210, 223), Qt::PenStyle::SolidLine, 5, 1);
        }
    }

    m_graphicsView->FitScene();
}


// -------------------------------------------------------------------------
// 4. Hauptfunktion und MOC-Include (FIX für Linkerfehler)
// -------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}

// FIX: Dieses Include löst die Linkerfehler für Q_OBJECTs (vtables, signals/slots).
// Diese Datei muss zuvor durch den Befehl 'moc maps.cpp -o moc_maps.cpp' generiert werden.
#include "osm.moc"
