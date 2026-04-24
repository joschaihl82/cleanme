// main.cpp - Amalgamierte, kompilierfähige Version
#include <QApplication>
#include <QMainWindow>
#include <QDialog>
#include <QObject>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QVariant>
#include <QIcon>
#include <QDateTime>
#include <QPixmap>
#include <QStringList>
#include <QFileDialog>
#include <QModelIndex>
#include <QDebug>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>
#include <QProgressBar>
#include <QListWidget>
#include <QGroupBox>
#include <QMetaType>
#include <QStatusBar>

// Marble
#include <MarbleWidget.h>
#include <GeoPainter.h>
#include <GeoDataPoint.h>
#include <GeoDataCoordinates.h>

// Exiv2
#include <exiv2/image.hpp>
#include <exiv2/exif.hpp>
#include <exiv2/tags.hpp>
#include <exiv2/error.hpp>

using namespace Marble;

// Roles
#define PhotoRole Qt::UserRole
#define TimestampRole Qt::UserRole + 1
#define SelectedRole Qt::UserRole + 2

// Forward declarations
class Photo;
class TrippyMarbleWidget;
class Window;
class LoadScreen;
class Trippy;

// --- Photo ---
class Photo
{
public:
    Photo(const QString &path = QString())
      : m_gpsLat(-1), m_gpsLong(-1), m_filename(path)
    {
        if (path.isNull() || path.isEmpty()) return;

        try {
            Exiv2::Image::AutoPtr image = Exiv2::ImageFactory::open(path.toStdString());
            if (!image.get()) {
                qDebug() << "Exiv2: could not open image" << path;
                return;
            }
            image->readMetadata();
            Exiv2::ExifData &exifData = image->exifData();

            if (exifData.empty()) {
                qDebug() << "Whoops! Couldn't find any metadata in" << path;
                return;
            }

            if (!exivHasKey("Exif.GPSInfo.GPSLatitudeRef", exifData)) return;
            if (!exivHasKey("Exif.GPSInfo.GPSLongitudeRef", exifData)) return;
            if (!exivHasKey("Exif.GPSInfo.GPSLatitude", exifData)) return;
            if (!exivHasKey("Exif.GPSInfo.GPSLongitude", exifData)) return;
            if (!exivHasKey("Exif.Photo.DateTimeOriginal", exifData)) return;

            QString gpsLatRef = QString::fromStdString(exifData["Exif.GPSInfo.GPSLatitudeRef"].value().toString());
            QString gpsLongRef = QString::fromStdString(exifData["Exif.GPSInfo.GPSLongitudeRef"].value().toString());

            m_gpsLat = convertToCoordinate(
                          QString::fromStdString(exifData["Exif.GPSInfo.GPSLatitude"].value().toString()),
                          gpsLatRef
            );

            m_gpsLong = convertToCoordinate(
                          QString::fromStdString(exifData["Exif.GPSInfo.GPSLongitude"].value().toString()),
                          gpsLongRef
            );

            m_timestamp = QDateTime::fromString(
                            QString::fromStdString(exifData["Exif.Photo.DateTimeOriginal"].value().toString()),
                            "yyyy:MM:dd HH:mm:ss");

        } catch (const Exiv2::Error &e) {
            qDebug() << "Exiv2 Error reading metadata from" << path << ":" << e.what();
            m_gpsLat = -1;
            m_gpsLong = -1;
        }
    }

    bool isGeoTagged() const { return ((m_gpsLat != -1) && (m_gpsLong != -1)); }
    QPixmap getImage() const { return QPixmap(m_filename); }
    QPixmap getThumbnail() const { return getImage().scaled(QSize(280, 280), Qt::KeepAspectRatio); }
    qreal getGpsLat() const { return m_gpsLat; }
    qreal getGpsLong() const { return m_gpsLong; }
    QDateTime getTimestamp() const { return m_timestamp; }
    QString getFilename() const { return m_filename; }

private:
    bool exivHasKey(const QString &key, Exiv2::ExifData &data)
    {
        Exiv2::ExifData::iterator pos = data.findKey(Exiv2::ExifKey(key.toStdString()));
        return (pos != data.end());
    }

    qreal convertToCoordinate(const QString &coord, const QString &ref)
    {
        qreal total = 0;
        QStringList points = coord.split(" ");
        qreal temp = 0;

        for (int i=0; i < points.size(); ++i)
        {
            QStringList value = points[i].split("/");
            if (value.size() != 2) continue;

            bool ok1=false, ok2=false;
            float numerator = value[0].toFloat(&ok1);
            float denominator = value[1].toFloat(&ok2);

            if (ok1 && ok2 && denominator != 0.0f) {
                temp = numerator / denominator;
                switch (i)
                {
                    case 0: total += temp; break;
                    case 1: total += temp/60.0; break;
                    case 2: total += temp/3600.0; break;
                }
            }
        }

        if (ref == "W" || ref == "S")
            total *= -1;

        return total;
    }

    QDateTime m_timestamp;
    qreal m_gpsLat;
    qreal m_gpsLong;
    QString m_filename;
};
Q_DECLARE_METATYPE(Photo)

// --- TrippyMarbleWidget ---
class TrippyMarbleWidget : public MarbleWidget
{
    Q_OBJECT
public:
    TrippyMarbleWidget(QWidget *parent=0)
      : MarbleWidget(parent), m_photoModel(nullptr)
    {
    }

    void setPhotoModel(QStandardItemModel &model)
    {
        m_photoModel = &model;
    }

protected:
    void customPaint(GeoPainter *painter) override
    {
        if (!m_photoModel || m_photoModel->rowCount() == 0) return;

        QPen bluePen(Qt::blue);
        bluePen.setWidth(2);

        QPen redPen(Qt::red);
        redPen.setWidth(2);

        GeoDataCoordinates selectedCoord;
        GeoDataCoordinates selectedSourceCoord;

        bool selectionExists = false;
        bool selectionSourceExists = false;

        for (int i = 0; i < m_photoModel->rowCount(); ++i)
        {
            QStandardItem *item = m_photoModel->item(i);
            if (!item) continue;

            QVariant var = item->data(PhotoRole);
            if (!var.isValid()) continue;

            Photo current = var.value<Photo>();
            bool isSelected = item->data(SelectedRole).toBool();

            GeoDataPoint currentGeoPoint(current.getGpsLong(), current.getGpsLat(), 0, GeoDataCoordinates::Degree);
            GeoDataCoordinates currentCoords = currentGeoPoint.coordinates();

            painter->setPen(bluePen);
            painter->drawEllipse(currentCoords, 6.0, 6.0, false);

            if (i > 0)
            {
                QStandardItem *lastItem = m_photoModel->item(i - 1);
                if (lastItem) {
                    Photo last = lastItem->data(PhotoRole).value<Photo>();
                    GeoDataPoint lastGeoPoint(last.getGpsLong(), last.getGpsLat(), 0, GeoDataCoordinates::Degree);
                    GeoDataCoordinates lastCoords = lastGeoPoint.coordinates();
                    painter->drawLine(currentCoords, lastCoords);
                }
            }

            if (isSelected)
            {
                selectionExists = true;
                selectedCoord = currentCoords;
                if (i > 0)
                {
                    QStandardItem *lastItem = m_photoModel->item(i - 1);
                    if (lastItem) {
                        Photo last = lastItem->data(PhotoRole).value<Photo>();
                        GeoDataPoint lastGeoPoint(last.getGpsLong(), last.getGpsLat(), 0, GeoDataCoordinates::Degree);
                        selectedSourceCoord = lastGeoPoint.coordinates();
                        selectionSourceExists = true;
                    } else {
                        selectionSourceExists = false;
                    }
                }
            }
        }

        if (selectionExists)
        {
            painter->setPen(redPen);
            painter->drawEllipse(selectedCoord, 6.0, 6.0, false);
            if (selectionSourceExists)
            {
                painter->drawLine(selectedCoord, selectedSourceCoord);
            }
        }
    }

private:
    QStandardItemModel *m_photoModel;
};

// --- LoadScreen ---
class LoadScreen : public QDialog
{
    Q_OBJECT
public:
    struct LoadScreenUi {
        QProgressBar *progressBar;
        QLabel *l_currentPhoto;
        QListWidget *lw_failPhotos;
        QGroupBox *groupBox;
    } ui;

    LoadScreen(QWidget *parent = 0) : QDialog(parent)
    {
        setWindowTitle("Loading Photos...");
        setMinimumSize(500, 0);
        setWindowModality(Qt::WindowModal);

        QVBoxLayout *verticalLayout = new QVBoxLayout(this);

        QHBoxLayout *horizontalLayout_3 = new QHBoxLayout();
        QLabel *label_2 = new QLabel("<b>Loading:</b>");
        ui.l_currentPhoto = new QLabel("<currentImage>");
        QSpacerItem *horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_3->addWidget(label_2);
        horizontalLayout_3->addWidget(ui.l_currentPhoto);
        horizontalLayout_3->addItem(horizontalSpacer_2);
        verticalLayout->addLayout(horizontalLayout_3);

        ui.progressBar = new QProgressBar(this);
        verticalLayout->addWidget(ui.progressBar);

        ui.groupBox = new QGroupBox("Could not load required metadata from the following files:");
        ui.groupBox->setMaximumHeight(300);

        QVBoxLayout *verticalLayout_3 = new QVBoxLayout(ui.groupBox);
        ui.lw_failPhotos = new QListWidget(ui.groupBox);
        verticalLayout_3->addWidget(ui.lw_failPhotos);
        ui.groupBox->setLayout(verticalLayout_3);

        verticalLayout->addWidget(ui.groupBox);

        QHBoxLayout *horizontalLayout = new QHBoxLayout();
        QSpacerItem *horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
        QPushButton *pushButton_2 = new QPushButton("Close");

        horizontalLayout->addItem(horizontalSpacer);
        horizontalLayout->addWidget(pushButton_2);
        verticalLayout->addLayout(horizontalLayout);

        QObject::connect(pushButton_2, &QPushButton::clicked, this, &LoadScreen::close);

        showFailedPhotos(false);
    }

    void showFailedPhotos(bool show) {
        ui.groupBox->setVisible(show);
    }

    void clearFailedPhotos() {
        ui.lw_failPhotos->clear();
    }
};

// --- Window ---
class Window : public QMainWindow
{
    Q_OBJECT
public:
    struct WindowUi {
        QLabel *l_photo;
        QListView *lv_photos;
        QPushButton *pb_back;
        QPushButton *pb_addPhotos;
        QPushButton *pb_next;
        QAction *action_Add_Photos;
        QAction *actionAtlas;
        QAction *actionOpen_Street_Map;
        QAction *actionFlat;
        QAction *actionMercator;
        QAction *actionGlobe;
        QVBoxLayout *verticalLayout;
    } ui;

    Window(QWidget *parent=0) : QMainWindow(parent), m_previousItem(nullptr)
    {
      setWindowTitle("Trippy");

      QWidget *centralwidget = new QWidget(this);
      setCentralWidget(centralwidget);

      QHBoxLayout *mainLayout = new QHBoxLayout(centralwidget);

      QWidget *leftPanel = new QWidget();
      leftPanel->setMaximumWidth(300);
      QVBoxLayout *verticalLayout2 = new QVBoxLayout(leftPanel);

      ui.l_photo = new QLabel();
      ui.l_photo->setMinimumSize(280, 280);
      ui.l_photo->setMaximumSize(280, 280);
      ui.l_photo->setAlignment(Qt::AlignCenter);
      verticalLayout2->addWidget(ui.l_photo);

      ui.lv_photos = new QListView();
      ui.lv_photos->setIconSize(QSize(60, 60));
      verticalLayout2->addWidget(ui.lv_photos);

      QHBoxLayout *horizontalLayout2 = new QHBoxLayout();
      ui.pb_back = new QPushButton("< Back");
      ui.pb_addPhotos = new QPushButton("+ Add Photos");
      ui.pb_next = new QPushButton("Next >");

      horizontalLayout2->addWidget(ui.pb_back);
      horizontalLayout2->addWidget(ui.pb_addPhotos);
      horizontalLayout2->addWidget(ui.pb_next);
      verticalLayout2->addLayout(horizontalLayout2);

      mainLayout->addWidget(leftPanel);

      QWidget *marbleContainer = new QWidget();
      ui.verticalLayout = new QVBoxLayout(marbleContainer);
      ui.verticalLayout->setContentsMargins(0, 0, 0, 0);

      m_marble = new TrippyMarbleWidget(this);
      ui.verticalLayout->addWidget(m_marble);
      mainLayout->addWidget(marbleContainer);

      QMenuBar *menuBar = new QMenuBar(this);
      setMenuBar(menuBar);

      QMenu *menu_Photos = menuBar->addMenu("&Photos");
      ui.action_Add_Photos = new QAction("&Add Photos", this);
      menu_Photos->addAction(ui.action_Add_Photos);

      QMenu *menu_Map = menuBar->addMenu("&Map");

      QMenu *menu_Themes = menu_Map->addMenu("Themes");
      ui.actionAtlas = new QAction("Atlas Map", this);
      ui.actionOpen_Street_Map = new QAction("Open Street Map", this);
      ui.actionAtlas->setCheckable(true);
      ui.actionOpen_Street_Map->setCheckable(true);
      menu_Themes->addAction(ui.actionAtlas);
      menu_Themes->addAction(ui.actionOpen_Street_Map);

      QMenu *menu_Projection = menu_Map->addMenu("Projection");
      ui.actionFlat = new QAction("Flat Projection", this);
      ui.actionMercator = new QAction("Mercator Projection", this);
      ui.actionGlobe = new QAction("Globe Projection", this);
      ui.actionFlat->setCheckable(true);
      ui.actionMercator->setCheckable(true);
      ui.actionGlobe->setCheckable(true);
      menu_Projection->addAction(ui.actionFlat);
      menu_Projection->addAction(ui.actionMercator);
      menu_Projection->addAction(ui.actionGlobe);

      setStatusBar(new QStatusBar(this));

      m_fileDialog = new QFileDialog(this, "Select geo-tagged images");
      m_fileDialog->setNameFilter("Image Files (*.jpg)");
      m_fileDialog->setFileMode(QFileDialog::ExistingFiles);

      ui.actionAtlas->trigger();
      atlasClicked();
      ui.actionMercator->trigger();
      mercatorClicked();

      QObject::connect(ui.pb_addPhotos, &QPushButton::clicked, this, &Window::selectFile);
      QObject::connect(ui.action_Add_Photos, &QAction::triggered, this, &Window::selectFile);
      QObject::connect(m_fileDialog, &QFileDialog::filesSelected, this, &Window::filesSelected);
      QObject::connect(ui.lv_photos, &QListView::clicked, this, &Window::photoClicked);
      QObject::connect(ui.pb_back, &QPushButton::clicked, this, &Window::backClicked);
      QObject::connect(ui.pb_next, &QPushButton::clicked, this, &Window::nextClicked);

      QObject::connect(ui.actionAtlas, &QAction::triggered, this, &Window::atlasClicked);
      QObject::connect(ui.actionOpen_Street_Map, &QAction::triggered, this, &Window::openStreetMapClicked);
      QObject::connect(ui.actionFlat, &QAction::triggered, this, &Window::flatClicked);
      QObject::connect(ui.actionMercator, &QAction::triggered, this, &Window::mercatorClicked);
      QObject::connect(ui.actionGlobe, &QAction::triggered, this, &Window::globeClicked);
    }

    void centerMapOn(Photo *photo)
    {
        if (!photo) return;
        ui.l_photo->setPixmap(photo->getThumbnail());
        m_marble->centerOn(photo->getGpsLong(), photo->getGpsLat());
        m_marble->zoomView(3000);
    }

    void repaintMarbleWidget()
    {
        m_marble->repaint();
    }

    TrippyMarbleWidget *m_marble;

private:
    QFileDialog *m_fileDialog;
    QStandardItem *m_previousItem;

private slots:
    void selectFile()
    {
        m_fileDialog->show();
    }

    void filesSelected(const QStringList &selected)
    {
        ui.pb_next->setEnabled(true);
        ui.pb_back->setEnabled(true);

        m_fileDialog->hide();
        emit selectedFiles(selected);
    }

    void photoClicked(const QModelIndex &index)
    {
        QStandardItemModel *model = qobject_cast<QStandardItemModel *>(ui.lv_photos->model());
        if (!model) return;

        QStandardItem *item = model->itemFromIndex(index);
        if (!item) return;

        item->setData(true, SelectedRole);

        if (item != m_previousItem)
        {
            if (m_previousItem) m_previousItem->setData(false, SelectedRole);
            m_previousItem = item;
        }

        QVariant v = item->data(PhotoRole);
        if (!v.isValid()) return;
        Photo photo = v.value<Photo>();
        centerMapOn(&photo);
    }

    void hideMapClutter()
    {
        m_marble->setShowCompass(false);
        m_marble->setShowScaleBar(false);
        m_marble->setShowOverviewMap(false);
    }

    void backClicked()
    {
        QStandardItemModel *model = qobject_cast<QStandardItemModel *>(ui.lv_photos->model());
        if (!model) return;
        int rowCount = model->rowCount();
        if (rowCount == 0) return;

        int currentRow = ui.lv_photos->currentIndex().row();
        int nextRow = (currentRow > 0) ? (currentRow - 1) : (rowCount - 1);

        QStandardItem *nextItem = model->item(nextRow);
        if (nextItem) {
            ui.lv_photos->setCurrentIndex(nextItem->index());
            photoClicked(nextItem->index());
        }
    }

    void nextClicked()
    {
        QStandardItemModel *model = qobject_cast<QStandardItemModel *>(ui.lv_photos->model());
        if (!model) return;
        int rowCount = model->rowCount();
        if (rowCount == 0) return;

        int currentRow = ui.lv_photos->currentIndex().row();
        int nextRow = (currentRow < rowCount - 1) ? (currentRow + 1) : 0;

        QStandardItem *nextItem = model->item(nextRow);
        if (nextItem) {
            ui.lv_photos->setCurrentIndex(nextItem->index());
            photoClicked(nextItem->index());
        }
    }

    void atlasClicked()
    {
        m_marble->setMapThemeId(QLatin1String("earth/srtm/srtm.dgml"));
        ui.actionAtlas->setChecked(true);
        ui.actionOpen_Street_Map->setChecked(false);
        hideMapClutter();
    }

    void openStreetMapClicked()
    {
        m_marble->setMapThemeId(QLatin1String("earth/openstreetmap/openstreetmap.dgml"));
        ui.actionOpen_Street_Map->setChecked(true);
        ui.actionAtlas->setChecked(false);
        hideMapClutter();
    }

    void mercatorClicked()
    {
        m_marble->setProjection(Mercator);
        ui.actionMercator->setChecked(true);
        ui.actionGlobe->setChecked(false);
        ui.actionFlat->setChecked(false);
    }

    void flatClicked()
    {
        m_marble->setProjection(Equirectangular);
        ui.actionFlat->setChecked(true);
        ui.actionGlobe->setChecked(false);
        ui.actionMercator->setChecked(false);
    }

    void globeClicked()
    {
        m_marble->setProjection(Spherical);
        ui.actionGlobe->setChecked(true);
        ui.actionMercator->setChecked(false);
        ui.actionFlat->setChecked(false);
    }

signals:
    void selectedFiles(const QStringList &files);
};

// --- Trippy ---
class Trippy : public QObject
{
    Q_OBJECT
public:
    Trippy()
    {
        m_window = new Window();
        m_window->show();

        m_window->ui.lv_photos->setModel(&m_photos);
        m_window->m_marble->setPhotoModel(m_photos);

        QObject::connect(m_window, &Window::selectedFiles, this, &Trippy::filesSelected);

        m_loadScreen = new LoadScreen(m_window);
    }

private:
    Window *m_window;
    LoadScreen *m_loadScreen;
    QStandardItemModel m_photos;

private slots:
    void filesSelected(const QStringList &selected)
    {
        QStringList sortedFiles = selected;
        sortedFiles.sort();

        m_loadScreen->ui.progressBar->setValue(0);
        m_loadScreen->ui.progressBar->setMaximum(sortedFiles.size());
        m_loadScreen->ui.l_currentPhoto->setText("");
        m_loadScreen->showFailedPhotos(false);
        m_loadScreen->clearFailedPhotos();

        m_loadScreen->show();
        QApplication::processEvents();

        for (int i=0; i < sortedFiles.size(); ++i)
        {
            m_loadScreen->ui.l_currentPhoto->setText(sortedFiles[i]);
            QApplication::processEvents();

            Photo photo(sortedFiles[i]);
            if (!photo.isGeoTagged())
            {
                m_loadScreen->showFailedPhotos(true);
                m_loadScreen->ui.lw_failPhotos->addItem(sortedFiles[i]);
            }
            else
            {
                addPhoto(photo);
            }
            m_loadScreen->ui.progressBar->setValue(i + 1);
        }

        m_loadScreen->close();

        sortPhotos();
        m_window->repaintMarbleWidget();
    }

    void addPhoto(const Photo &photo)
    {
        QStandardItem *newItem = new QStandardItem(QIcon(photo.getThumbnail()), photo.getTimestamp().toString());
        newItem->setEditable(false);
        newItem->setData(QVariant::fromValue(photo), PhotoRole);
        newItem->setData(photo.getTimestamp(), TimestampRole);
        newItem->setData(false, SelectedRole);
        newItem->setData(photo.getFilename(), Qt::ToolTipRole);
        m_photos.appendRow(newItem);
    }

    void sortPhotos()
    {
        QList<QStandardItem *> photos;

        while (m_photos.rowCount() > 0)
        {
            QList<QStandardItem*> row = m_photos.takeRow(0);
            if (!row.isEmpty()) photos.append(row.first());
        }

        for (int n=1; n < photos.size(); ++n)
        {
            QStandardItem *temp = photos.at(n);
            int j = n - 1;

            while ((j >= 0) &&
                  (photos.at(j)->data(TimestampRole).toDateTime() > temp->data(TimestampRole).toDateTime()))
            {
                photos[j + 1] = photos.at(j);
                j = j-1;
            }
            photos[j+1] = temp;
        }

        for (int k=0; k < photos.size(); ++k)
        {
            m_photos.appendRow(photos.at(k));
        }
    }
};

// --- main ---
int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    qRegisterMetaType<Photo>("Photo");

    Trippy trippy;
    return app.exec();
}

// MOC include for single-file build
#include "earth.moc"

