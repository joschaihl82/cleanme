// ==== main.cpp ====
/*
    Author: Jesper Thomschutz 2008, jesper@jespersaur.com

    This file is part of Trippy.

    Trippy is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Trippy is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Trippy.  If not, see <http://www.gnu.org/licenses/>.
*/


int main(int argc, char* argv[])
{
  QApplication app(argc, argv);
  Trippy trippy;
  return app.exec();
}

// ==== window.cpp ====
/*
    Author: Jesper Thomschutz 2008, jesper@jespersaur.com

    This file is part of Trippy.

    Trippy is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Trippy is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Trippy.  If not, see <http://www.gnu.org/licenses/>.
*/


Window::Window(QWidget *parent)
    :QMainWindow(parent)
{
  ui.setupUi(this);

  ui.lv_photos->setIconSize(QSize(60, 60));
  m_marble = new TrippyMarbleWidget(this);

  //Needed to fetch missing tiles. Hope it's alright to use this KDE hosted one...
  m_marble->setDownloadUrl( "http://download.kde.org/apps/marble/" );

  //Default view for now is mercator and Atlas, since they're my favorite at the moment.
  ui.actionAtlas->trigger();
  atlasClicked();
  ui.actionMercator->trigger();
  mercatorClicked();

  ui.verticalLayout->addWidget(m_marble);
  
  m_fileDialog = new QFileDialog(this, "Select geo-tagged images");
  m_fileDialog->setNameFilter("Image Files (*.jpg)");
  m_fileDialog->setFileMode(QFileDialog::ExistingFiles);  

  m_previousItem = new QStandardItem;

  //Add photos button and menu item
  QObject::connect(ui.pb_addPhotos, SIGNAL(clicked()), this, SLOT(selectFile()));
  QObject::connect(ui.action_Add_Photos, SIGNAL(triggered()), this, SLOT(selectFile()));

  //Menubar items:
  QObject::connect(ui.actionAtlas, SIGNAL(triggered()), this, SLOT(atlasClicked()));
  QObject::connect(ui.actionOpen_Street_Map, SIGNAL(triggered()), this, SLOT(openStreetMapClicked()));
  QObject::connect(ui.actionFlat, SIGNAL(triggered()), this, SLOT(flatClicked()));
  QObject::connect(ui.actionMercator, SIGNAL(triggered()), this, SLOT(mercatorClicked()));
  QObject::connect(ui.actionGlobe, SIGNAL(triggered()), this, SLOT(globeClicked()));

  //Files selected from the file dialog
  QObject::connect(m_fileDialog, SIGNAL(filesSelected(const QStringList &)), this, SLOT(filesSelected(const QStringList &)));

  //An item (photo) was clicked in the list view.
  QObject::connect(ui.lv_photos, SIGNAL(clicked(const QModelIndex &)), this, SLOT(photoClicked(const QModelIndex &)));
  
  //Back and Next buttons
  QObject::connect(ui.pb_back, SIGNAL(clicked()), this, SLOT(backClicked()));
  QObject::connect(ui.pb_next, SIGNAL(clicked()), this, SLOT(nextClicked()));
}

void Window::hideMapClutter()
{
  m_marble->setShowCompass(false);
  m_marble->setShowScaleBar(false);
  m_marble->setShowOverviewMap(false);
}

void Window::repaintMarbleWidget()
{
  m_marble->repaint();
}

void Window::selectFile()
{
  m_fileDialog->show();
}

void Window::backClicked()
{
  int rowCount = ((QStandardItemModel *)ui.lv_photos->model())->rowCount();

  if (0 == rowCount)
  {
    return;
  }

  int currentRow = ui.lv_photos->currentIndex().row();
  QStandardItem *nextItem = ((QStandardItemModel *)ui.lv_photos->model())->item(currentRow-1);
  
  if (!nextItem)
  {
    nextItem = ((QStandardItemModel *)ui.lv_photos->model())->item(rowCount-1);
  }
  
  ui.lv_photos->setCurrentIndex(nextItem->index());
  photoClicked(nextItem->index());
}

void Window::nextClicked()
{
  int rowCount = ((QStandardItemModel *)ui.lv_photos->model())->rowCount();

  if (0 == rowCount)
  {
    return;
  }

  int currentRow = ui.lv_photos->currentIndex().row();
  
  QStandardItem *nextItem = ((QStandardItemModel *)ui.lv_photos->model())->item(currentRow+1);
  
  if (!nextItem)
  {
    nextItem = ((QStandardItemModel *)ui.lv_photos->model())->item(0);
  }
  
  ui.lv_photos->setCurrentIndex(nextItem->index());
  photoClicked(nextItem->index());
}

void Window::filesSelected(const QStringList &selected)
{
  ui.pb_next->setEnabled(true);
  ui.pb_back->setEnabled(true);
 
  m_fileDialog->hide();
  emit selectedFiles(selected);
}

void Window::photoClicked(const QModelIndex &index)
{
  QStandardItemModel *model = (QStandardItemModel *)ui.lv_photos->model();
  QStandardItem *item = model->itemFromIndex(index);
  item->setData(true, SelectedRole);

  if (item != m_previousItem)
  {
    m_previousItem->setData(false, SelectedRole);
    m_previousItem = item;
  }

  QVariant v = item->data(PhotoRole);
  Photo photo = v.value<Photo>();
  centerMapOn(&photo);
}

void Window::centerMapOn(Photo *photo)
{
  ui.l_photo->setPixmap(photo->getThumbnail()); 
  m_marble->centerOn(photo->getGpsLong(), photo->getGpsLat());
  m_marble->zoomView(3000);
}


void Window::atlasClicked()
{
  m_marble->setMapThemeId(QLatin1String("earth/srtm/srtm.dgml"));
  ui.actionAtlas->setChecked(true);
  ui.actionOpen_Street_Map->setChecked(false);
  hideMapClutter();
}

void Window::openStreetMapClicked()
{
  m_marble->setMapThemeId(QLatin1String("earth/openstreetmap/openstreetmap.dgml"));
  ui.actionOpen_Street_Map->setChecked(true);
  ui.actionAtlas->setChecked(false);
  hideMapClutter();
}

void Window::mercatorClicked()
{
  m_marble->setProjection(Mercator);
  ui.actionMercator->setChecked(true);
  ui.actionGlobe->setChecked(false);
  ui.actionFlat->setChecked(false);
}

void Window::flatClicked()
{
  m_marble->setProjection(Equirectangular);
  ui.actionFlat->setChecked(true);
  ui.actionGlobe->setChecked(false);
  ui.actionMercator->setChecked(false);
}

void Window::globeClicked()
{
  m_marble->setProjection(Spherical);
  ui.actionGlobe->setChecked(true);
  ui.actionMercator->setChecked(false);
  ui.actionFlat->setChecked(false);
}

// ==== trippymarblewidget.cpp ====
/*
    Author: Jesper Thomschutz 2008, jesper@jespersaur.com

    This file is part of Trippy.

    Trippy is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Trippy is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Trippy.  If not, see <http://www.gnu.org/licenses/>.
*/



TrippyMarbleWidget::TrippyMarbleWidget(QWidget *parent)
  : MarbleWidget(parent)
{

  m_photoModel = new QStandardItemModel();
}

void TrippyMarbleWidget::setPhotoModel(QStandardItemModel &model)
{
  delete m_photoModel;
  m_photoModel = &model;
}

void TrippyMarbleWidget::customPaint(GeoPainter *painter)
{
  QPen pen(Qt::blue);
  pen.setWidth(2);
  painter->setPen(pen);

  GeoDataPoint selected;
  GeoDataPoint selected_source;

  bool selectionExists = false;
  bool selectionSourceExists = false;
  bool isSelected = false;

  for (int i=0; i<m_photoModel->rowCount(); ++i)
  {
    QVariant v = m_photoModel->item(i)->data(PhotoRole);
    Photo current = v.value<Photo>();
    isSelected = m_photoModel->item(i)->data(SelectedRole).toBool();

    if (isSelected)
    {
      selectionExists = true;
      selected = GeoDataPoint(current.getGpsLong(), current.getGpsLat(), 0 , GeoDataCoordinates::Degree);
    }
    
    painter->drawEllipse(GeoDataPoint(current.getGpsLong(), current.getGpsLat(), 0 , GeoDataCoordinates::Degree), 6, 6);

    if (i != 0)
    {
      QVariant v = m_photoModel->item(i - 1)->data(PhotoRole);
      Photo last = v.value<Photo>();

      if (isSelected)
      {
        selectionSourceExists = true;
        selected_source = GeoDataPoint(last.getGpsLong(), last.getGpsLat(), 0 , GeoDataCoordinates::Degree);
      }

      painter->drawLine(GeoDataPoint(current.getGpsLong(), current.getGpsLat(), 0 , GeoDataCoordinates::Degree), GeoDataPoint(last.getGpsLong(), last.getGpsLat(), 0 , GeoDataCoordinates::Degree));
    }
  }

  //re-drawing the currently selected item, this time in red to make it stand out.
  if (selectionExists)
  {
    pen.setColor(Qt::red);
    painter->setPen(pen);

    painter->drawEllipse(selected, 6, 6);
    if (selectionSourceExists)
    {
      painter->drawLine(selected, selected_source);
    }
  }
}

// ==== trippy.cpp ====
/*
    Author: Jesper Thomschutz 2008, jesper@jespersaur.com

    This file is part of Trippy.

    Trippy is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Trippy is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Trippy.  If not, see <http://www.gnu.org/licenses/>.
*/


Trippy::Trippy()
{
  m_window = new Window();
  m_window->show();
  
  m_window->ui.lv_photos->setModel(&m_photos);
  m_window->m_marble->setPhotoModel(m_photos);

  QObject::connect(m_window, SIGNAL(selectedFiles(const QStringList &)), this, SLOT(filesSelected(const QStringList &)));

  m_loadScreen = new LoadScreen(m_window);
}

void Trippy::filesSelected(const QStringList &selected)
{
  QStringList sortedFiles = selected;
  sortedFiles.sort();

  m_loadScreen->ui.progressBar->setValue(0);
  m_loadScreen->ui.progressBar->setMaximum(sortedFiles.size());
  m_loadScreen->ui.l_currentPhoto->setText("");
  m_loadScreen->showFailedPhotos(false);
  m_loadScreen->clearFailedPhotos();

  m_loadScreen->show();

  for (int i=0; i < sortedFiles.size(); ++i)
  {
    m_loadScreen->ui.l_currentPhoto->setText(sortedFiles[i]);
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

  sortPhotos();
  m_window->repaintMarbleWidget();
}

//Takes a Photo object and creates a QStandardItem, then places it into the model.
void Trippy::addPhoto(Photo photo)
{
  QStandardItem *newItem = new QStandardItem(QIcon(photo.getThumbnail()), photo.getTimestamp().toString());
  newItem->setEditable(false);
  newItem->setData(QVariant::fromValue(photo), PhotoRole);
  newItem->setData(photo.getTimestamp(), TimestampRole);
  newItem->setData(false, SelectedRole);
  newItem->setData(photo.getFilename(), Qt::ToolTipRole);
  m_photos.appendRow(newItem);
}

void Trippy::sortPhotos()
{
  QList<QStandardItem *> photos;

  //Move the items from the model to a list...
  while (m_photos.rowCount() > 0)
  {
    photos.append(m_photos.takeRow(0).first());
  }

  /* A very simple version of insertion sort from wikipedia...

  insertionSort(array A)
    for i = 1 to length[A]-1 do
    begin
        value = A[i]
        j = i-1
        while j ≥ 0 and A[j] > value do
        begin
            A[j + 1] = A[j]
            j = j-1
        end
        A[j+1] = value
    end
  */

  //Using insertion sort to sort the items in the List by timestamp.
  for (int n=0; n < photos.size(); ++n)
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

  //Put the sorted items back into the model.
  for (int k=0; k < photos.size(); ++k)
  {
    m_photos.insertRow(k, photos.at(k));
  }
}

// ==== loadscreen.cpp ====
/*
    Author: Jesper Thomschutz 2008, jesper@jespersaur.com

    This file is part of Trippy.

    Trippy is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Trippy is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Trippy.  If not, see <http://www.gnu.org/licenses/>.
*/


LoadScreen::LoadScreen(QWidget *parent)
  :QDialog(parent)
{
  ui.setupUi(this);
  showFailedPhotos(false);
}

void LoadScreen::clearFailedPhotos()
{
    ui.lw_failPhotos->clear();
}

void LoadScreen::showFailedPhotos(bool show)
{
  ui.gb_failures->setVisible(show);
  adjustSize();
}

// ==== WorldWindTileManager.h ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */





#define DEFAULT_MAX_TEXTURES 100

namespace gaia {

/**
 * Tile manager.
 *
 * Handles requests for tiles, starts retrival of needed tiles from
 * storages, removes unneeded tiles from memory.
 *
 * @deprecated should be restructured
 */
class WorldWindTileManager {
public:
	/**
	 * Constructor.
	 *
	 * @param ts tile storage to pass tile to for loading
	 */
	WorldWindTileManager(TileStorage *ts);

	/**
	 * Destructor.
	 */
	virtual ~WorldWindTileManager();

	/**
	 * Gets texture tile with given coords.
	 */
	TextureTilePtr GetTexture(int x, int y, int level);

	/**
	 * Removes unneeded objects from memory.
	 *
	 * Currently removes one texture each call, until number
	 * of textures >= DEFAULT_MAX_TEXTURES
	 *
	 * @todo implement tunable limits
	 */
	int Cleanup();

private:
	/**
	 * Finds best texture tile to remove from memory.
	 */
	TextureTilePtr FindTextureToDrop(TextureTilePtr cur, TextureTilePtr best);

private:
	TileStorage	*m_FirstTileStorage;	///< Tile storage to pass tile to for loading

	int		m_nTextureTiles;	///< Root element of TextureTile quadtree
	TextureTilePtr	m_TextureRoot;		///< Number of texture tiles in a tree
};

} /* namespace gaia */



// ==== WorldWindTileManager.cc ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


namespace gaia {

WorldWindTileManager::WorldWindTileManager(TileStorage *ts): m_TextureRoot(new TextureTile(0, 0, 0, TextureTilePtr(0))) {
	m_FirstTileStorage = ts;
	m_nTextureTiles = 1;
}

WorldWindTileManager::~WorldWindTileManager() {
}

TextureTilePtr WorldWindTileManager::GetTexture(int x, int y, int level) {
	TextureTilePtr cur = m_TextureRoot;

	for (int curlevel = 0; curlevel <= level; curlevel++) {
		int cx = (x >> (level - curlevel));
		int cy = (y >> (level - curlevel));

		int dx = cx & 1;
		int dy = cy & 1;

		if (cur->GetChild(dx, dy) == 0) {
			TextureTilePtr child = new TextureTile(cx, cy, curlevel, cur);

			cur->SetChild(dx, dy, child);
			m_nTextureTiles++;
			m_FirstTileStorage->Enqueue(TilePtr((Tile*)child.GetPtr()));	// XXX: unsafe. double check
			cur = child;
		} else
			cur = cur->GetChild(dx, dy);

		cur->Touch();
	}

	return cur;
}

TextureTilePtr WorldWindTileManager::FindTextureToDrop(TextureTilePtr cur, TextureTilePtr best) {
	if (cur == 0)
		return best;

	if (cur->GetParent() != 0 && cur->IsLeaf() && cur->IsOld()) {
		if (best == 0 || cur->GetLevel() > best->GetLevel())
			best = cur;
		else if (best == 0 || cur->GetAge() > best->GetAge())
			best = cur;
	}

	for (int i = 0; i < 4; i++)
		best = FindTextureToDrop(cur->GetChild(i), best);

	return best;
}

int WorldWindTileManager::Cleanup() {
	/*
	 * How cache cleanup works:
	 *
	 * 0. Tiles with children are not dropped
	 * 0. Tiles recently used (!IsOld) are not dropped
	 * 0. Root is not dropped
	 * 1. Tile with highest level is dropped first.
	 * 2. Of same level, Tile with higher age is dropped first.
	 *
	 * This ensures:
	 * - Minimal number of textures loaded
	 * - All visible tiles are always in memory
	 * - No reloading tiles on zoomout
	 */

	if (m_nTextureTiles <= DEFAULT_MAX_TEXTURES)
		return 0;

	TextureTilePtr victim = FindTextureToDrop(m_TextureRoot, 0);

	if (victim == 0)
		return 0;

	for (int i = 0; i < 4; i++)
		if (victim->GetParent()->GetChild(i) == victim) {
			victim->GetParent()->SetChild(i, 0);	/* after this, victim is doomed */
			victim->Unload();			/* be sure no opengl will be touched in threads XXX: review this */
			m_nTextureTiles--;
			return 1;
		}

	return 0;
}

} /* namespace gaia */

// ==== WorldWindLayer.h ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */





#define MIN_TEXTURE_DISTANCE 192.0

namespace gaia {

/**
 * NASA World Wind map layer
 */
class WorldWindLayer: public Layer {
	DECLARE_GAIA_LAYER(WorldWindLayer);
public:
	WorldWindLayer();
	virtual ~WorldWindLayer();

	void RenderRegion(Region *rgn);

	int GetSplitLevel(double wlen, double plen);

protected:
	WorldWindTileManager	*m_TileManager;
	WorldWindFetcher        *m_ImageFetcher;
	FilesystemStorage       *m_DiskCache;
};

} /* namespace gaia */



// ==== WorldWindLayer.cc ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


namespace gaia {

IMPLEMENT_GAIA_LAYER(WorldWindLayer, "World Wind", LAYERGROUP_OPAQUE, 1);

WorldWindLayer::WorldWindLayer() {
	m_DiskCache = 0;
	m_ImageFetcher = 0;
	m_TileManager = 0;

	try {
		/* XXX: temporary hack; config system is needed */
		std::string storageroot = std::string(getenv("HOME")) + "/.gaia/cache";

		/* create disk cache */
		m_DiskCache = new FilesystemStorage(storageroot);
		m_ImageFetcher = new WorldWindFetcher();

		m_ImageFetcher->SetSaveStorage(m_DiskCache);
		m_DiskCache->SetNextLoadStorage(m_ImageFetcher);

		m_TileManager = new WorldWindTileManager(m_DiskCache);
	} catch (...) {
		delete m_TileManager;
		delete m_ImageFetcher;
		delete m_DiskCache;

		throw;
	}
}

WorldWindLayer::~WorldWindLayer() {
	delete m_TileManager;

	m_ImageFetcher->Detach();
	m_DiskCache->Detach();

	delete m_ImageFetcher;
	delete m_DiskCache;
}

#define EPSILON 0.00001

void WorldWindLayer::RenderRegion(Region *rgn) {
	/* select maximal tile level for this region
	 * (later every tile is checked and it's individual level may be lowered */
	int level = max4(GetSplitLevel(rgn->w[1].x - rgn->w[0].x, rgn->proj_length(0,1)),
			GetSplitLevel(rgn->w[1].x - rgn->w[0].x, rgn->proj_length(2,3)),
			GetSplitLevel(rgn->w[1].y - rgn->w[0].y, rgn->proj_length(1,2)),
			GetSplitLevel(rgn->w[1].y - rgn->w[0].y, rgn->proj_length(3,0)));

	double step = 1.0/(double)(1 << level);

	int x,y;

	/* min/max indices of tiles that fit into current region */
	int x0 = (int)((rgn->w[0].x + 0.5) / step);
	int x1 = (int)((rgn->w[1].x + 0.5) / step - EPSILON);

	int y0 = (int)((rgn->w[0].y + 0.5) / step);
	int y1 = (int)((rgn->w[1].y + 0.5) / step - EPSILON);

	/* XXX: optimize this: coords should be calculated 1 time for each
	 * vertex, not 4; use addition instead of recalculating linearly
	 * distributed value; move expressions out of inner loop */
	glColor3f(1.0, 1.0, 1.0);
	for (x = x0; x <= x1; x++) {
		for (y = y0; y <= y1; y++) {
			/* coords of sides for current tile */
			double tile_x0 = (double)x * step - 0.5;
			double tile_x1 = (double)(x+1) * step - 0.5;
			double tile_y0 = (double)y * step - 0.5;
			double tile_y1 = (double)(y+1) * step - 0.5;

			/* texture coordinates for the tile */
			double texture_x0 = 0.0;
			double texture_x1 = 1.0;
			double texture_y0 = 1.0;
			double texture_y1 = 0.0;

			/* tile corners in region-local coordinates */
			double xk0 = (tile_x0 - rgn->w[0].x)/(rgn->w[1].x - rgn->w[0].x);
			double xk1 = (tile_x1 - rgn->w[0].x)/(rgn->w[1].x - rgn->w[0].x);
			double yk0 = (tile_y0 - rgn->w[0].y)/(rgn->w[1].y - rgn->w[0].y);
			double yk1 = (tile_y1 - rgn->w[0].y)/(rgn->w[1].y - rgn->w[0].y);

			/* projected coordinates for this tile; should be placed before clipping, as it's used in LOD */
			Vector3d p0 = rgn->p[0]*(1.0-xk0)*(1.0-yk0) + rgn->p[1]*xk0*(1.0-yk0) + rgn->p[2]*xk0*yk0 + rgn->p[3]*(1.0-xk0)*yk0;
			Vector3d p1 = rgn->p[0]*(1.0-xk1)*(1.0-yk0) + rgn->p[1]*xk1*(1.0-yk0) + rgn->p[2]*xk1*yk0 + rgn->p[3]*(1.0-xk1)*yk0;
			Vector3d p2 = rgn->p[0]*(1.0-xk1)*(1.0-yk1) + rgn->p[1]*xk1*(1.0-yk1) + rgn->p[2]*xk1*yk1 + rgn->p[3]*(1.0-xk1)*yk1;
			Vector3d p3 = rgn->p[0]*(1.0-xk0)*(1.0-yk1) + rgn->p[1]*xk0*(1.0-yk1) + rgn->p[2]*xk0*yk1 + rgn->p[3]*(1.0-xk0)*yk1;

			/* projected lengths of tile sides */
			//double pl01 = (p0 - p1).length();
			//double pl12 = (p1 - p2).length();
			//double pl23 = (p2 - p3).length();
			//double pl30 = (p3 - p0).length();

			/* clip tile to region */
			if (xk0 < 0.0) texture_x0 = (-xk0)/(xk1-xk0);
			if (xk1 > 1.0) texture_x1 = 1.0-(xk1-1.0)/(xk1-xk0);
			if (yk0 < 0.0) texture_y0 = 1.0-(-yk0)/(yk1-yk0);
			if (yk1 > 1.0) texture_y1 = (yk1-1.0)/(yk1-yk0);

			if (xk0 < 0.0) xk0 = 0.0;
			if (xk1 > 1.0) xk1 = 1.0;
			if (yk0 < 0.0) yk0 = 0.0;
			if (yk1 > 1.0) yk1 = 1.0;

			/* virtual vertices for this tile */
			Vector3d v0 = rgn->v[0]*(1.0-xk0)*(1.0-yk0) + rgn->v[1]*xk0*(1.0-yk0) + rgn->v[2]*xk0*yk0 + rgn->v[3]*(1.0-xk0)*yk0;
			Vector3d v1 = rgn->v[0]*(1.0-xk1)*(1.0-yk0) + rgn->v[1]*xk1*(1.0-yk0) + rgn->v[2]*xk1*yk0 + rgn->v[3]*(1.0-xk1)*yk0;
			Vector3d v2 = rgn->v[0]*(1.0-xk1)*(1.0-yk1) + rgn->v[1]*xk1*(1.0-yk1) + rgn->v[2]*xk1*yk1 + rgn->v[3]*(1.0-xk1)*yk1;
			Vector3d v3 = rgn->v[0]*(1.0-xk0)*(1.0-yk1) + rgn->v[1]*xk0*(1.0-yk1) + rgn->v[2]*xk0*yk1 + rgn->v[3]*(1.0-xk0)*yk1;

			int reall = level;
			int realx = x;
			int realy = y;

			/* ensure we use correct level for this tile (without this
			 * we may actually have higher level, as level = max4(...) */
/*			while ( (pl01 < MIN_TEXTURE_DISTANCE || pl12 < MIN_TEXTURE_DISTANCE || pl23 < MIN_TEXTURE_DISTANCE || pl30 < MIN_TEXTURE_DISTANCE) && reall > 0) {
				texture_x0 = ((double)(realx & 1) + texture_x0)/2.0;
				texture_y0 = ((double)(1 ^ (realy & 1)) + texture_y0)/2.0;
				texture_x1 = ((double)(realx & 1) + texture_x1)/2.0;
				texture_y1 = ((double)(1 ^ (realy & 1)) + texture_y1)/2.0;

				realx /= 2;
				realy /= 2;
				reall--;

				pl01 *= 2.0;
				pl12 *= 2.0;
				pl23 *= 2.0;
				pl30 *= 2.0;
			}*/

			/* The Rendering */
			glEnable(GL_TEXTURE_2D);
			glColor3d(1.0, 1.0, 1.0);

			TextureTilePtr texture = m_TileManager->GetTexture(realx, realy, reall);

			/* try to use needed texture */
			if (texture->IsReady()) {
				texture->SetTexture();
			} else {
				/* find best available texture */
				TextureTilePtr cur;
				while (reall >= 0) {
					cur = m_TileManager->GetTexture(realx, realy, reall);
					if (cur->IsReady())
						break;
					else {
						/* change texture coordinates for lower level*/
						texture_x0 = ((double)(realx & 1) + texture_x0)/2.0;
						texture_y0 = ((double)(1 ^ (realy & 1)) + texture_y0)/2.0;
						texture_x1 = ((double)(realx & 1) + texture_x1)/2.0;
						texture_y1 = ((double)(1 ^ (realy & 1)) + texture_y1)/2.0;
					}

					realx /= 2;
					realy /= 2;
					reall--;
				}

				if (cur->IsReady()) {
					/* use this texture */
					cur->SetTexture();
				} else {
					/* we have no texture at all */
					glDisable(GL_TEXTURE_2D);
					glColor3f(0.25f, 0.25f, 0.25f);
				}
			}

			/* render tile */
			glBegin(GL_QUADS);
			glTexCoord2d(texture_x0, texture_y0);
			glVertex3d(v0.x, v0.y, v0.z);
			glTexCoord2d(texture_x1, texture_y0);
			glVertex3d(v1.x, v1.y, v1.z);
			glTexCoord2d(texture_x1, texture_y1);
			glVertex3d(v2.x, v2.y, v2.z);
			glTexCoord2d(texture_x0, texture_y1);
			glVertex3d(v3.x, v3.y, v3.z);
			glEnd();

			glDisable(GL_TEXTURE_2D);
		}
	}

	/* XXX: does it belong here? */
	m_TileManager->Cleanup();
}

int WorldWindLayer::GetSplitLevel(double wlen, double plen) {
	int level = 0;
	while(1) {
		if (plen/wlen/(double)(1 << (level+1)) < MIN_TEXTURE_DISTANCE)
			return level;
		level++;
	}
}

} /* namespace gaia */

// ==== WorldWindFetcher.h ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */





namespace gaia {

/**
 * Fetcher for NASA World Wind maps
 *
 * Handles and encapsulates all network stuff, authentification and
 * downloading of tiles from NASA server. Of course, only handles
 * loading of tiles.
 *
 * @deprecated should be restructured
 */
class WorldWindFetcher: public SimpleTileStorage {
public:
	/**
	 * Constructor
	 */
	WorldWindFetcher();

	/**
	 * Destructor
	 */
	virtual ~WorldWindFetcher();

protected:
	/**
	 * Download single tile
	 */
	void Process(TilePtr tile);

private:
	wwfetch		m_WWFetch;
};

} /* namespace gaia */



// ==== WorldWindFetcher.cc ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


namespace gaia {

WorldWindFetcher::WorldWindFetcher() {
	int res;
	if ((res = wwfetch_init(&m_WWFetch)) != WWFETCH_OK)
		throw ErrnoException("wwfetch_init() failed", res);
}

WorldWindFetcher::~WorldWindFetcher() {
	wwfetch_cleanup(&m_WWFetch);
}

void WorldWindFetcher::Process(TilePtr tile) {
	int res;

	if ((res = wwfetch_fetch_image(&m_WWFetch, tile->GetX(), tile->GetY(), tile->GetLevel())) == WWFETCH_NOT_FOUND) {
		tile->Null();
		return;
	} else if (res != WWFETCH_OK) {
		warning("Couldn't fetch image: %s\n", wwfetch_strerror(res));
		if (res == WWFETCH_CURL_ERROR)
			warning("   Curl error: %s\n", curl_easy_strerror(wwfetch_getlastcurlerror(&m_WWFetch)));
		sleep(1);	/* don't do a DOS in case of any problems */
		throw ErrnoException("wwfetch_fetch_image() failed", res);
	}

	RawBuffer *buf = new RawBuffer(wwfetch_get_data_ptr(&m_WWFetch), wwfetch_get_data_size(&m_WWFetch));

	try {
		tile->Load(buf, m_pSaveStorage != 0);
	} catch (...) {
		delete buf;
		throw;
	}
}

} /* namespace gaia */

// ==== Viewpoint.h ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */




#define DEFAULT_TRANSLATION_TIME	1.0

namespace gaia {

/**
 * Coordinates of virtual `eye'.
 */
class Eye {
public:
	/**
	 * Default constructor.
	 * Eye is located in 0 long, 0 lat, fov is 90 degrees
	 */
	Eye() {
		x=	0.0;
		y=	0.0;
		h=	1.0;
		orient=	0.0;
		pitch=	0.0;
		fov=	M_PI_2;
	};

	/**
	 * Constructor with given FOV.
	 */
	Eye(double nh, double nfov) {
		x=	0.0;
		y=	0.0;
		h=	nh;
		orient=	0.0;
		pitch=	0.0;
		fov=	nfov;
	};

	/**
	 * Constructor with all coordinates given.
	 */
	Eye(double nx, double ny, double nh, double norient, double npitch, double nfov) {
		x = nx;
		y = ny;
		h = nh;
		orient = norient;
		pitch = npitch;
		fov = nfov;
	};

	/**
	 * Addition operator.
	 * There's no sense in adding two eyes, but this method is used in interpolation.
	 */
	inline Eye operator + (const Eye &e) const {
		return Eye(x+e.x, y+e.y, h+e.h, orient+e.orient, pitch+e.pitch, fov+e.fov);
	};

	/**
	 * Multiplication by number operator.
	 * There's no sense in multiplying eye on a number, but this is used in interpolation.
	 */
	inline Eye operator * (const double k) const {
		return Eye(x*k, y*k, h*k, orient*k, pitch*k, fov*k);
	};

	/**
	 * Calculates span of earth surface viewed (x axis).
	 */
	double xspan(double aspect) {
		return aspect * 2.0 * tan(fov/2.0) * h / sqrt(1.0 + aspect * aspect);
	};

	/**
	 * Calculates span of earth surface viewed (y axis).
	 */
	double yspan(double aspect) {
		return 2.0 * tan(fov/2.0) * h / sqrt(1.0 + aspect * aspect);
	};

	double span() {
		return 2.0 * tan(fov/2.0) * h;
	};

	double xfov(double aspect) {
		return atan2(xspan(aspect) / 2.0, h) * 2.0;
	};

	double yfov(double aspect) {
		return atan2(yspan(aspect) / 2.0, h) * 2.0;
	};

public:
	double x;	///< longitude [-0.5..0.5]
	double y;	///< latitude [-0.25..0.25]
	double h;	///< height above the surface - in same units as x and y
	double orient;	///< orientation [0..2*PI] where 0 is north
	double pitch;	///< pitch [0..PI/2] where 0 is for straight top-down view
	double fov;	///< field-of-view angle
};

/**
 * View point representation.
 * Class representing observer - contains current position and animation
 * parameters
 *
 * @deprecated no longer used anywhere - EarthView's fully control `eye' movements on their own
 */
class Viewpoint {
public:
	Viewpoint();
	Viewpoint(Eye &eye);
	virtual ~Viewpoint();

	void SetCurrentCoordinates(Eye &eye);
	void SetTargetCoordinates(Eye &eye);
	void Animate(double delta);

	Eye GetEye();

protected:
	double TranslationFunction(double percent);

protected:
	Eye m_CurrentEye;
	Eye m_SourceEye;
	Eye m_TargetEye;
	double m_Translation;
	double m_TranslationTime;
};

} /* namespace gaia */



// ==== Viewpoint.cc ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


namespace gaia {

Viewpoint::Viewpoint() {
	m_Translation = 0.0;
	m_TranslationTime = DEFAULT_TRANSLATION_TIME;
}

Viewpoint::Viewpoint(Eye &eye) {
	m_CurrentEye = eye;
	m_SourceEye = eye;
	m_TargetEye = eye;

	m_Translation = 1.0;
	m_TranslationTime = DEFAULT_TRANSLATION_TIME;
}

Viewpoint::~Viewpoint() {
}

void Viewpoint::SetCurrentCoordinates(Eye &eye) {
	m_CurrentEye = eye;
	m_SourceEye = eye;
	m_TargetEye = eye;

	m_Translation = 1.0;
}

void Viewpoint::SetTargetCoordinates(Eye &eye) {
	m_SourceEye = m_CurrentEye;
	m_TargetEye = eye;

	m_Translation = 0.0;
}

void Viewpoint::Animate(double delta) {
	if (m_Translation >= 1.0)
		return;

	m_Translation += delta/m_TranslationTime;

	if (m_Translation >= 1.0) {
		m_Translation = 1.0;
		m_CurrentEye = m_TargetEye;
		return;
	}

	double trans = TranslationFunction(m_Translation);
	m_CurrentEye = m_SourceEye * (1.0 - trans) + m_TargetEye * trans;
}

double Viewpoint::TranslationFunction(double percent) {
	/*
	 * 1-(1-x)^n is most suitable here
	 */
	return percent * (2.0 - percent);
}

Eye Viewpoint::GetEye() {
	return m_CurrentEye;
}

} /* namespace gaia */

// ==== Timer.h ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */




#define UNSAFE_TICKS_LENGTH	0x100000000ULL

namespace gaia {

typedef uint64_t		ticks_t;
typedef uint32_t		unsafe_ticks_t;

/**
 * Singleton timer class.
 *
 * Can output 64bit time in milliseconds.
 * Uses terms:
 * - Unsafe ticks - milliseconds stored as 32 bit unsigned integer
 *   Those tend to overflow every ~47 days, thus considered unsafe
 * - Safe ticks - milliseconds stored as 64 bit unsigned integer
 */
class Timer {
public:
	/**
	 * Returns instance of Timer
	 */
	static Timer *Instance();

	/**
	 * Initializes timer.
	 *
	 * @param time is current unsafe ticks value.
	 */
	void Initialize(ticks_t time);

	/**
	 * Updates current time given unsae ticks value.
	 * Correctly handles overflows.
	 *
	 * @returns time delta to last call
	 */
	unsafe_ticks_t Update(unsafe_ticks_t time);

	/**
	 * Returns current safe ticks value.
	 */
	ticks_t GetTime();

	/**
	 * Returns current frame number
	 */
	ticks_t GetFrame();

protected:
	/**
	 * Protected constructor
	 */
	Timer();

private:
	static Timer	*m_Instance;

	ticks_t		m_Ticks;
	unsafe_ticks_t	m_UnsafeTicks;
	ticks_t		m_Frame;
};

} /* namespace gaia */



// ==== Timer.cc ====
/*
 * gaia - opensource 3D interface to the planet
 * Copyright (C) 2006 gaia project
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */


namespace gaia {

Timer *Timer::m_Instance = 0;

Timer *Timer::Instance() {
	if (!m_Instance)
		m_Instance = new Timer;

	return m_Instance;
}

Timer::Timer() {
	m_Ticks = 0;
	m_UnsafeTicks = 0;
	m_Frame = 0;
}

void Timer::Initialize(ticks_t ticks) {
	m_Ticks = ticks;
	m_UnsafeTicks = (unsafe_ticks_t)ticks;
	m_Frame = 0;
}

unsafe_ticks_t Timer::Update(unsafe_ticks_t ticks) {
	unsafe_ticks_t delta;

	if (ticks < m_UnsafeTicks) {
		delta = (unsafe_ticks_t)((ticks_t)ticks + (ticks_t)UNSAFE_TICKS_LENGTH - (ticks_t)m_UnsafeTicks);
	} else {
		delta = ticks - m_UnsafeTicks;
	}

	m_UnsafeTicks = ticks;
	m_Ticks += delta;

	m_Frame++;

	return delta;
}

ticks_t Timer::GetTime() {
	return m_Ticks;
}

ticks_t Timer::GetFrame() {
	return m_Frame;
}

} /* namespace gaia */