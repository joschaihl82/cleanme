#include <QApplication>
#include <QMainWindow>
#include <QWebEngineView>

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr)
        : QMainWindow(parent)
        , m_view(new QWebEngineView(this))
    {
        setCentralWidget(m_view);

        // Inline HTML with Leaflet + OpenStreetMap
        const char html[] = R"(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8"/>
  <title>City-to-City Lines</title>
  <link rel="stylesheet" href="https://unpkg.com/leaflet/dist/leaflet.css"/>
  <script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>
  <style>
    html, body { height:100%; margin:0; }
    #map { width:100%; height:100%; }
  </style>
</head>
<body>
  <div id="map"></div>
  <script>
    var map = L.map('map').setView([48.8566, 2.3522], 4); // Paris

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      attribution: '© OpenStreetMap contributors'
    }).addTo(map);

    // Paris → Berlin → Rome
    var latlngs = [
      [48.8566, 2.3522], // Paris
      [52.5200, 13.4050], // Berlin
      [41.9028, 12.4964]  // Rome
    ];

    var polyline = L.polyline(latlngs, {color: 'red'}).addTo(map);
    map.fitBounds(polyline.getBounds());
  </script>
</body>
</html>
        )";

        m_view->setHtml(html, QUrl("https://example.local/"));
    }

private:
    QWebEngineView *m_view;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    MainWindow w;
    w.resize(1024, 768);
    w.show();
    return app.exec();
}

