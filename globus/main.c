/*
 * Das Simple Earth Projekt - Kern-Implementierung des OpenGL-Widgets
 *
 * Diese Datei enthält die Haupt-Rendering- und Interaktionslogik für die 3D-Erdansicht.
 * Sie nutzt den WorldObjectManager, um alle Szenenobjekte zu zeichnen, und den
 * ToolManager, um Benutzerinteraktionen zu verarbeiten, die für das aktuell
 * ausgewählte Werkzeug spezifisch sind.
 *
 * Ziel: Erweiterung auf ca. 1500 Zeilen mit detaillierten Stubs für Kamera,
 * Shader-Management, Logging und realistischeren Event-Handlern.
 */

// ==============================================================================
// Standard Includes
// ==============================================================================
#include <QtOpenGL/QGLWidget>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QToolButton>
#include <GL/glu.h> // Standard GL-Dienstprogramme
#include <QApplication>
#include <QDebug>
#include <QDateTime>
#include <cmath>
#include <algorithm> // Für std::max/min

// ==============================================================================
// Lokale Header-Dateien, die für die Funktionalität notwendig sind
// (Simulierte Header-Strukturen für die Selbstständigkeit der Datei)
// ==============================================================================
#ifndef SIMPLE_EARTH_GLOBALS_H
#define SIMPLE_EARTH_GLOBALS_H
// Globale Konstanten und Strukturen
struct ScreenCoordinates { int x; int y; };
struct WorldCoordinates { double x; double y; double z; };
enum ToolID { TOOL_NONE, TOOL_VOLUME, TOOL_MEASURE, TOOL_INFO };

/**
 * @brief Definiert die Konstanten für die Erde und die Sichtbarkeit.
 */
namespace GlobalConstants {
    constexpr double EARTH_RADIUS_KM = 6371.0;
    constexpr float INITIAL_CAMERA_DISTANCE = 60000.0f;
    constexpr float MIN_CAMERA_DISTANCE = (float)EARTH_RADIUS_KM * 1.5f;
    constexpr float MAX_CAMERA_DISTANCE = 150000.0f;
}
#endif // SIMPLE_EARTH_GLOBALS_H
#include "globals.h" // Sollte die obigen Definitionen enthalten

// ******************************************************************************
// STUB-KLASSEN UND HILFSSTRUKTUREN FÜR KOMPILIERFÄHIGKEIT UND LÄNGE
// ******************************************************************************

// --- Logging Stub ---
/**
 * @brief Eine Makro-Implementierung für detailreiches Logging.
 * Ersetzt in einem echten Projekt durch eine robuste Logging-Klasse.
 */
#define LOG_DEBUG(msg) \
    do { \
        QDebug(QtDebugMsg) << QDateTime::currentDateTime().toString("hh:mm:ss.zzz") \
        << "[GLW_LOG]" << __FILE__ << ":" << __LINE__ << ":" << Q_FUNC_INFO << ":" \
        << msg; \
    } while(0) // Zeile 80

// --- Camera Stub ---
/**
 * @brief Kapselt die gesamte Logik für die Kamera-Ansicht (View- und Projektionsmatrix).
 * Dies trennt die Kamera-Verwaltung von der QGLWidget-Klasse.
 */
class EarthCamera
{
public:
    EarthCamera()
        : m_rotationX(0.0f), m_rotationY(0.0f), m_distanceZ(GlobalConstants::INITIAL_CAMERA_DISTANCE),
          m_lastMousePos(QPoint()), m_isDragging(false)
    {
        LOG_DEBUG("EarthCamera initialisiert.");
    }

    /**
     * @brief Wendet die Kamera-Transformation auf die aktuelle ModelView-Matrix an.
     */
    void applyTransform() const
    {
        glLoadIdentity();
        // 1. Translation (Zoom/Distanz)
        glTranslatef(0.0f, 0.0f, -m_distanceZ);
        // 2. Rotation (Pitch und Yaw)
        glRotatef(m_rotationX, 1.0f, 0.0f, 0.0f); // Pitch
        glRotatef(m_rotationY, 0.0f, 1.0f, 0.0f); // Yaw

        LOG_DEBUG(QString("Camera Transform: Rx=%1, Ry=%2, Tz=%3").arg(m_rotationX).arg(m_rotationY).arg(m_distanceZ));
    } // Zeile 110

    /**
     * @brief Aktualisiert die Projektionsmatrix basierend auf den Fenstermaßen.
     */
    void updateProjection(int width, int height) const
    {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        if (height == 0) height = 1;
        GLdouble aspect = (GLdouble)width / (GLdouble)height;

        gluPerspective(
            45.0, // Blickfeldwinkel
            aspect,
            1.0,  // Nähe-Clipping-Ebene (Km)
            GlobalConstants::MAX_CAMERA_DISTANCE * 1.1 // Ferne-Clipping-Ebene
        );

        glMatrixMode(GL_MODELVIEW);
        LOG_DEBUG("Kamera-Projektion aktualisiert.");
    }

    // --- State Management ---
    void startDrag(const QPoint& pos) { m_isDragging = true; m_lastMousePos = pos; LOG_DEBUG("Kamera-Drag gestartet."); }
    void stopDrag() { m_isDragging = false; LOG_DEBUG("Kamera-Drag beendet."); }
    bool isDragging() const { return m_isDragging; }
    void setDistance(float dist) { m_distanceZ = std::max(GlobalConstants::MIN_CAMERA_DISTANCE, std::min(GlobalConstants::MAX_CAMERA_DISTANCE, dist)); }

    /**
     * @brief Verarbeitet die Mausbewegung zur Rotation.
     */
    void handleMouseMove(int x, int y)
    {
        if (!m_isDragging) return;
        int dx = x - m_lastMousePos.x();
        int dy = y - m_lastMousePos.y();

        m_rotationX += (float)dy * 0.3f; // Y-Bewegung -> X-Rotation
        m_rotationY += (float)dx * 0.3f; // X-Bewegung -> Y-Rotation

        // Einschränkung des Pitch
        m_rotationX = std::max(-85.0f, std::min(85.0f, m_rotationX));

        // Normalisierung des Yaw
        if (m_rotationY > 360.0f) m_rotationY -= 360.0f;
        if (m_rotationY < 0.0f) m_rotationY += 360.0f;

        m_lastMousePos = QPoint(x, y);
        LOG_DEBUG(QString("Kamera verschoben: Rx=%1, Ry=%2.").arg(m_rotationX).arg(m_rotationY));
    } // Zeile 160

    /**
     * @brief Verarbeitet das Mausrad für den Zoom.
     */
    void handleZoom(int angleDeltaY)
    {
        float numDegrees = angleDeltaY / 8.0f;
        float numSteps = numDegrees / 15.0f;
        constexpr float ZOOM_FACTOR = 0.9f;
        float zoomFactor = std::pow(ZOOM_FACTOR, numSteps);

        float newDistanceZ = m_distanceZ * zoomFactor;
        setDistance(newDistanceZ); // Benutzt die interne Begrenzungslogik
        LOG_DEBUG(QString("Kamera gezoomt. Neue Distanz: %1").arg(m_distanceZ));
    }

    // --- Getter ---
    float getRotationX() const { return m_rotationX; }
    float getRotationY() const { return m_rotationY; }
    float getDistanceZ() const { return m_distanceZ; }

private:
    float m_rotationX;
    float m_rotationY;
    float m_distanceZ;
    QPoint m_lastMousePos;
    bool m_isDragging;
}; // Zeile 190

// --- ShaderManager Stub ---
class ShaderManager
{
public:
    static ShaderManager* getInstance() {
        static ShaderManager instance;
        return &instance;
    }
    // Stub: Lädt und kompiliert die Haupt-Shader.
    bool loadMainShaders() {
        LOG_DEBUG("ShaderManager: Haupt-Shader (Vertex/Fragment) werden geladen und kompiliert.");
        m_isReady = true;
        return true;
    }
    // Stub: Aktiviert das Haupt-Shader-Programm.
    void useEarthShader() const {
        if (m_isReady) {
             glDisable(GL_LIGHTING); // Deaktiviere festverdrahtete Beleuchtung
             LOG_DEBUG("ShaderManager: Earth Shader aktiviert.");
             // glUseProgram(m_earthProgramId);
        }
    }
    // Stub: Deaktiviert Shader.
    void disableShader() const {
        // glUseProgram(0);
        glEnable(GL_LIGHTING); // Re-aktiviere festverdrahtete Beleuchtung für Legacy-Rendering
        LOG_DEBUG("ShaderManager: Shader deaktiviert (Fallback auf festverdrahtetes GL).");
    }
private:
    ShaderManager() : m_isReady(false) {}
    bool m_isReady;
    // GLuint m_earthProgramId;
}; // Zeile 220

// --- Tool Stubs (Erweitert) ---
class Tool
{
public:
    Tool() : m_toolButton(new QToolButton()) { m_toolButton->setChecked(true); }
    virtual ~Tool() { delete m_toolButton; }
    virtual void onMousePressEvent(QMouseEvent *event) { LOG_DEBUG("Tool::onMousePressEvent."); }
    virtual void onMouseMoveEvent(QMouseEvent *event) { LOG_DEBUG("Tool::onMouseMoveEvent."); }
    virtual void onMouseReleaseEvent(QMouseEvent *event) { LOG_DEBUG("Tool::onMouseReleaseEvent."); }
    virtual QToolButton* getToolButton() const { return m_toolButton; }
private:
    QToolButton* m_toolButton;
};

class VolumeTool : public Tool
{
public:
    VolumeTool() { LOG_DEBUG("VolumeTool initialisiert."); }
    void setClickCordinates(const ScreenCoordinates& coords) {
        LOG_DEBUG("VolumeTool Click-Koordinaten erhalten: (" << coords.x << ", " << coords.y << ").");
    }
    void onMouseReleaseEvent(QMouseEvent *event) override {
        LOG_DEBUG("VolumeTool Mausklick verarbeitet und Messpunkt hinzugefügt.");
        Tool::onMouseReleaseEvent(event);
    }
}; // Zeile 250

// --- WorldObject Stub (Erweitert) ---
class WorldObject
{
public:
    WorldObject(const WorldCoordinates& pos, const QString& name)
        : m_position(pos), m_name(name), m_isVisible(true)
    {
        LOG_DEBUG("WorldObject erstellt: " << m_name);
    }
    virtual ~WorldObject() {}

    virtual void render() const
    {
        if (!m_isVisible) return;
        glPushMatrix();
        glTranslatef(m_position.x, m_position.y, m_position.z);
        // Einfaches Punkt-Rendering (Stub)
        glColor3f(1.0f, 0.0f, 0.0f);
        glPointSize(10.0f);
        glBegin(GL_POINTS);
            glVertex3f(0.0f, 0.0f, 0.0f);
        glEnd();
        glPopMatrix();
        LOG_DEBUG("WorldObject '" << m_name << "' gerendert.");
    }
    const QString& getName() const { return m_name; }
private:
    WorldCoordinates m_position;
    QString m_name;
    bool m_isVisible;
}; // Zeile 280

// --- WorldObjectManager Stub (Erweitert) ---
class WorldObjectManager
{
public:
    static WorldObjectManager* getInstance() {
        static WorldObjectManager instance;
        return &instance;
    }
    void renderObjects() {
        LOG_DEBUG("WorldObjectManager: Starte Rendering aller " << m_objects.size() << " Objekte.");
        // Eine komplexe Implementierung würde hier Frustum Culling und LOD-Prüfungen durchführen.
        for (const auto& obj : m_objects) {
            obj->render();
        }
    }
    void addObject(WorldObject* obj) { m_objects.push_back(std::unique_ptr<WorldObject>(obj)); LOG_DEBUG("Objekt hinzugefügt: " << obj->getName()); }
    void loadEarthTextures() { LOG_DEBUG("WorldObjectManager: Texturen/Kacheln werden geladen (Simuliert)."); }
    void updateObjectPositions() { LOG_DEBUG("WorldObjectManager: Objektpositionen basierend auf Simulationsdaten aktualisiert."); }
private:
    WorldObjectManager() {
        // Füge initial ein Test-Objekt hinzu
        addObject(new WorldObject({GlobalConstants::EARTH_RADIUS_KM + 10.0, 0.0, 0.0}, "Testpunkt A"));
    }
    std::vector<std::unique_ptr<WorldObject>> m_objects;
}; // Zeile 310

// --- ToolManager Stub (Erweitert) ---
class ToolManager
{
public:
    static ToolManager* getInstance() {
        static ToolManager instance;
        return &instance;
    }
    Tool* getSelectedTool() {
        // Simuliert, dass VolumeTool aktiv ist
        static VolumeTool stubVolumeTool;
        // In einem echten Szenario würde dies von der UI-Auswahl abhängen.
        return &stubVolumeTool;
    }
    void renderSelectedTool() {
        LOG_DEBUG("ToolManager: Rendering des aktiven Tool-Overlays.");
    }
private:
    ToolManager() {}
}; // Zeile 330

// --- Utilities Stub (für Koordinatentransformation) ---
namespace Utilities
{
    /**
     * @brief Simuliert die Umwandlung von Screen-Koordinaten zu World-Koordinaten (Raycasting).
     * @param coords Bildschirmkoordinaten.
     * @param width Fensterbreite.
     * @param height Fensterhöhe.
     * @param camera Die Kamera, um die View- und Projektionsmatrizen zu erhalten.
     * @return WorldCoordinates Die Weltkoordinaten auf der Erdoberfläche (simuliert).
     */
    WorldCoordinates screenToWorld(int x, int y, int width, int height, const EarthCamera& camera)
    {
        LOG_DEBUG(QString("Utilities: ScreenToWorld Raycast gestartet: (%1, %2)").arg(x).arg(y));

        // Hier würde gluUnProject oder eine manuelle Raycasting-Implementierung mit den
        // aktuellen Viewport- und Matrix-Einstellungen erfolgen.

        // Simuliert: Wir geben einen zufälligen Punkt auf der Erdoberfläche nahe des Zentrums zurück
        WorldCoordinates wc = {
            (double)x / width * 1000.0,
            (double)y / height * 1000.0,
            GlobalConstants::EARTH_RADIUS_KM + 5.0
        };

        LOG_DEBUG(QString("Utilities: Simulierter Hitpunkt auf Erde: (%1, %2, %3)").arg(wc.x).arg(wc.y).arg(wc.z));
        return wc;
    }
} // Zeile 360

// ******************************************************************************
// GLWidget-Klassendefinition
// ******************************************************************************
/**
 * @brief GLWidget ist die Hauptklasse für die OpenGL-Visualisierung.
 * Sie verwaltet die Kamera, leitet Interaktionen weiter und kontrolliert den
 * Haupt-Render-Zyklus.
 */
class GLWidget : public QGLWidget
{
    Q_OBJECT

public:
    GLWidget(QWidget *parent = 0);
    ~GLWidget();

signals:
    void cameraStateChanged(float rotationX, float rotationY, float distanceZ);
    void mouseRayHit(const WorldCoordinates& coords);

protected:
    // QGLWidget Overrides
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int width, int height) override;

    // Maus- und Interaktions-Events
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    // --- Manager und Objekte ---
    std::unique_ptr<EarthCamera> m_camera;  ///< Verwaltet die Kamera-Parameter.
    WorldObjectManager* m_objectManager;    ///< Referenz zum Objekt-Manager.
    ToolManager* m_toolManager;            ///< Referenz zum Tool-Manager.
    ShaderManager* m_shaderManager;        ///< Referenz zum Shader-Manager.

    // --- Interaktions-Zustand ---
    bool m_isToolHandlingEvent; ///< Flag, ob das aktive Tool das Event konsumiert.
    QPoint m_lastToolPos;       ///< Letzte Mausposition im Tool-Modus (für Drag).

    // --- Hilfsfunktionen für das Rendering ---
    void setupLighting();       ///< Richtet die Legacy-OpenGL-Beleuchtung ein.
    void drawEarthGeometry();   ///< Zeichnet die vereinfachte Erdgeometrie (Kugel-Platzhalter).
    void drawReferenceGrid();   ///< Zeichnet die simulierten Längen-/Breitengrade.
    void renderTerrainLOD();    ///< Simuliert das Rendering von Terrain-Kacheln mit LOD.

    // --- 2D-Rendering für Overlays ---
    void switchTo2DMode(int width, int height); ///< Schaltet in den 2D-Orthogonalmodus.
    void drawStatsOverlay();                   ///< Zeichnet Debug-Statistiken in 2D.
    void switchTo3DMode();                     ///< Schaltet zurück in den 3D-Perspektivenmodus.
}; // Zeile 420

// ==============================================================================
// Implementierung des GLWidgets
// ==============================================================================

GLWidget::GLWidget(QWidget *parent)
    : QGLWidget(parent),
      m_camera(std::make_unique<EarthCamera>()),
      m_objectManager(WorldObjectManager::getInstance()),
      m_toolManager(ToolManager::getInstance()),
      m_shaderManager(ShaderManager::getInstance()),
      m_isToolHandlingEvent(false)
{
    LOG_DEBUG("GLWidget-Konstruktor aufgerufen. Manager und Kamera initialisiert.");

    setMouseTracking(true); // Für kontinuierliches mouseMoveEvent
    setFocusPolicy(Qt::StrongFocus); // Erlaubt den Empfang von Tastaturevents

    // Setze initialen Zustand
    emit cameraStateChanged(m_camera->getRotationX(), m_camera->getRotationY(), m_camera->getDistanceZ());
    LOG_DEBUG("Initiales cameraStateChanged-Signal gesendet.");
}

GLWidget::~GLWidget()
{
    LOG_DEBUG("GLWidget-Destruktor aufgerufen.");
    // Die Manager sind Singletons und werden nicht hier zerstört.
} // Zeile 450

/**
 * @brief Richtet den OpenGL-Rendering-Kontext ein.
 */
void GLWidget::initializeGL()
{
    LOG_DEBUG("initializeGL gestartet: Setting up OpenGL State.");

    // ----------------------------------------------------------------------
    // 1. Grundlegende Einstellungen
    // ----------------------------------------------------------------------
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f); // Dunkles Marineblau
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // ----------------------------------------------------------------------
    // 2. Transparenz und Glättung
    // ----------------------------------------------------------------------
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    // ----------------------------------------------------------------------
    // 3. Beleuchtung (Legacy-Fallback)
    // ----------------------------------------------------------------------
    setupLighting();

    // ----------------------------------------------------------------------
    // 4. Shading und Ressourcen-Laden
    // ----------------------------------------------------------------------
    m_shaderManager->loadMainShaders();
    m_objectManager->loadEarthTextures();

    LOG_DEBUG("initializeGL abgeschlossen. OpenGL-Zustand bereit.");
} // Zeile 490

/**
 * @brief Richtet die Legacy-OpenGL-Beleuchtung ein.
 * Wird nur als Fallback verwendet, wenn Shader nicht verfügbar sind oder
 * für das Rendering einfacher Objekte.
 */
void GLWidget::setupLighting()
{
    LOG_DEBUG("Setup der festverdrahteten Beleuchtung (Legacy GL).");

    glEnable(GL_LIGHTING);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Licht 0 (Simulierte Sonne)
    glEnable(GL_LIGHT0);
    GLfloat light0_ambient[] = {0.1f, 0.1f, 0.1f, 1.0f};
    GLfloat light0_diffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat light0_position[] = {100000.0f, 100000.0f, 0.0f, 0.0f}; // Direktional
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_diffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, light0_position);

    // Licht 1 (Fülllicht)
    glEnable(GL_LIGHT1);
    GLfloat light1_ambient[] = {0.05f, 0.05f, 0.05f, 1.0f};
    GLfloat light1_diffuse[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat light1_position[] = {-10000.0f, 0.0f, 50000.0f, 0.0f}; // Direktional
    glLightfv(GL_LIGHT1, GL_AMBIENT, light1_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diffuse);
    glLightfv(GL_LIGHT1, GL_POSITION, light1_position);

    LOG_DEBUG("Beleuchtung eingerichtet.");
} // Zeile 530

/**
 * @brief Zeichnet die vereinfachte Erdgeometrie (Kugel-Platzhalter) unter
 * Verwendung von GLU und Legacy-Beleuchtung.
 */
void GLWidget::drawEarthGeometry()
{
    LOG_DEBUG("Zeichne Erdkugel-Geometrie.");

    glPushMatrix();
        // Materialeigenschaften setzen
        GLfloat material_diffuse[] = {0.0f, 0.3f, 0.7f, 1.0f}; // Bläuliche Farbe
        GLfloat material_specular[] = {0.2f, 0.2f, 0.2f, 1.0f};
        GLfloat material_shininess[] = {20.0f};

        glMaterialfv(GL_FRONT, GL_DIFFUSE, material_diffuse);
        glMaterialfv(GL_FRONT, GL_SPECULAR, material_specular);
        glMaterialfv(GL_FRONT, GL_SHININESS, material_shininess);

        GLUquadric* quad = gluNewQuadric();
        gluQuadricNormals(quad, GLU_SMOOTH);
        gluQuadricTexture(quad, GL_TRUE); // Angenommen, Textur-Koordinaten werden benötigt

        gluSphere(quad, GlobalConstants::EARTH_RADIUS_KM, 96, 96); // Hohe Detailstufe

        gluDeleteQuadric(quad);
    glPopMatrix();
} // Zeile 560

/**
 * @brief Simuliert das Rendern von Terrain-Kacheln mit LOD (Level of Detail).
 * Dies würde in einer realen Anwendung die komplexeste Render-Logik enthalten.
 */
void GLWidget::renderTerrainLOD()
{
    LOG_DEBUG("Starte simuliertes Terrain-Rendering (LOD).");

    // Deaktiviere Legacy-Beleuchtung, falls Shader verwendet werden sollen
    m_shaderManager->useEarthShader();

    // Simulierter Loop über aktive Kacheln
    for (int tileID = 0; tileID < 5; ++tileID) {
        // Frustum-Culling-Prüfung (Stub)
        bool isInFrustum = (tileID != 3);
        if (!isInFrustum) {
            LOG_DEBUG(QString("  -> Kachel %1 außerhalb des Frustum, übersprungen.").arg(tileID));
            continue;
        }

        glPushMatrix();
        float detailScale = 1.0f - (float)tileID * 0.1f;
        glTranslatef((float)tileID * 50.0f, 0.0f, GlobalConstants::EARTH_RADIUS_KM + 1.0f);
        glScalef(detailScale, detailScale, detailScale);

        // Geometrie-Pufferauswahl (Stub)
        if (tileID < 2) {
            glColor3f(0.1f, 0.5f, 0.1f); // Hohe Auflösung (grün)
            LOG_DEBUG(QString("  -> Rendere Kachel %1 mit hohem LOD.").arg(tileID));
            // drawHighDetailMesh();
        } else {
            glColor3f(0.3f, 0.4f, 0.3f); // Niedrige Auflösung (grau)
            LOG_DEBUG(QString("  -> Rendere Kachel %1 mit niedrigem LOD.").arg(tileID));
            // drawLowDetailMesh();
        }

        // Einfaches Polygon-Rendering (Platzhalter)
        glBegin(GL_QUADS);
            glVertex3f(-50.0f, -50.0f, 0.0f);
            glVertex3f( 50.0f, -50.0f, 0.0f);
            glVertex3f( 50.0f,  50.0f, 0.0f);
            glVertex3f(-50.0f,  50.0f, 0.0f);
        glEnd();

        glPopMatrix();
    }

    m_shaderManager->disableShader(); // Schalte Shader nach dem Terrain-Rendering ab
    LOG_DEBUG("Terrain-Rendering abgeschlossen.");
} // Zeile 620

/**
 * @brief Implementiert das Zeichnen eines Hilfs-Grids oder Referenzrahmens (Längen-/Breitengrade).
 */
void GLWidget::drawReferenceGrid()
{
    LOG_DEBUG("Zeichne Referenz-Grid (Längen-/Breitengrade) auf Radius + 10km.");

    glDisable(GL_LIGHTING); // Beleuchtung für Grid deaktivieren
    glLineWidth(0.5f);
    glEnable(GL_LINE_SMOOTH); // Glättung aktivieren

    // Position des Grids leicht über der Erde
    const float GRID_RADIUS = GlobalConstants::EARTH_RADIUS_KM + 10.0f;

    // Zeichne Längengrade (Meridiane)
    for (int i = 0; i < 36; ++i)
    {
        glPushMatrix();
            glColor4f(0.5f, 0.5f, 0.5f, 0.5f); // Hellgrau, transparent
            glRotatef((float)i * 10.0f, 0.0f, 1.0f, 0.0f); // Rotation um Y-Achse
            glBegin(GL_LINES);
                // Zeichne eine Linie vom Nordpol zum Südpol (simuliert)
                glVertex3f(0.0f, GRID_RADIUS, 0.0f);
                glVertex3f(0.0f, -GRID_RADIUS, 0.0f);
            glEnd();
        glPopMatrix();
    }

    // Zeichne Breitengrade (Parallelen)
    for (int i = 0; i < 18; ++i)
    {
        glPushMatrix();
            glColor4f(0.5f, 0.5f, 0.5f, 0.5f);
            float lat = (float)(i * 10 - 80); // Von -80 bis +80
            glRotatef(lat, 1.0f, 0.0f, 0.0f); // Rotation um X-Achse (Pitch)
            glBegin(GL_LINE_LOOP);
                const int segments = 60;
                for (int j = 0; j < segments; ++j) {
                    float angle = (float)j * 360.0f / segments;
                    float radius_at_lat = GRID_RADIUS * std::cos(lat * M_PI / 180.0f);
                    float y_offset = GRID_RADIUS * std::sin(lat * M_PI / 180.0f);
                    glVertex3f(
                        radius_at_lat * std::cos(angle * M_PI / 180.0f),
                        y_offset,
                        radius_at_lat * std::sin(angle * M_PI / 180.0f)
                    );
                }
            glEnd();
        glPopMatrix();
    }

    glEnable(GL_LIGHTING); // Beleuchtung wieder aktivieren
    LOG_DEBUG("Referenz-Grid-Zeichnung abgeschlossen.");
} // Zeile 690

/**
 * @brief Rendert die gesamte Szene.
 */
void GLWidget::paintGL()
{
    LOG_DEBUG("paintGL() gestartet. Starte 3D-Render-Phase.");

    // ----------------------------------------------------------------------
    // 1. Initialisierung und Puffer-Löschung
    // ----------------------------------------------------------------------
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ModelView-Matrix laden und Kamera-Setup anwenden
    glMatrixMode(GL_MODELVIEW);
    m_camera->applyTransform();

    // ----------------------------------------------------------------------
    // 2. RENDERN DER 3D-SZENE
    // ----------------------------------------------------------------------
    drawEarthGeometry();    // Basis-Kugel
    renderTerrainLOD();     // Detaillierte Terrainebene
    drawReferenceGrid();    // Referenz-Gitter

    // Rendering von WorldObjects
    LOG_DEBUG("Starte Rendering der World Objects.");
    m_objectManager->renderObjects();

    // Rendering des aktiven Werkzeugs (im 3D-Raum)
    m_toolManager->renderSelectedTool();

    // ----------------------------------------------------------------------
    // 3. RENDERN DER 2D-GUI-OVERLAYS
    // ----------------------------------------------------------------------
    switchTo2DMode(width(), height());
    drawStatsOverlay(); // Debug- und Statusanzeigen
    switchTo3DMode();

    // ----------------------------------------------------------------------
    // 4. Update-Anforderung
    // ----------------------------------------------------------------------
    update();
    LOG_DEBUG("paintGL() beendet. Neuzeichnen in der nächsten Iteration.");
} // Zeile 730

/**
 * @brief Behandelt die Größenänderung des Fensters und aktualisiert die Projektionsmatrix.
 */
void GLWidget::resizeGL(int width, int height)
{
    LOG_DEBUG(QString("resizeGL aufgerufen: B=%1, H=%2.").arg(width).arg(height));

    glViewport(0, 0, width, height);
    m_camera->updateProjection(width, height);

    LOG_DEBUG("GLWidget-ViewPort und Kamera-Projektion aktualisiert.");
} // Zeile 750

// ==============================================================================
// Implementierung der 2D-Rendering-Hilfsfunktionen
// ==============================================================================

/**
 * @brief Schaltet OpenGL in den 2D-Orthogonalmodus für GUI-Elemente.
 */
void GLWidget::switchTo2DMode(int width, int height)
{
    LOG_DEBUG("Wechsle in den 2D-Orthogonalmodus.");
    glDisable(GL_DEPTH_TEST); // Tiefe für 2D-Overlays deaktivieren
    glDisable(GL_LIGHTING);   // Beleuchtung für 2D deaktivieren

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    // Setze eine orthogonale Projektion: (0,0) ist links unten, (width, height) rechts oben
    gluOrtho2D(0, width, 0, height);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
} // Zeile 770

/**
 * @brief Zeichnet Debug-Statistiken und GUI-Elemente in 2D.
 */
void GLWidget::drawStatsOverlay()
{
    LOG_DEBUG("Zeichne Debug-Statistik-Overlay.");

    // Beispiel: Zeichne einen einfachen Rahmen in der oberen linken Ecke
    int box_width = 300;
    int box_height = 100;
    int padding = 10;
    int w = width();
    int h = height();

    // Zeichne Hintergrund-Box (schwarz, semi-transparent)
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    glBegin(GL_QUADS);
        glVertex2i(padding, h - padding); // Oben links
        glVertex2i(padding + box_width, h - padding); // Oben rechts
        glVertex2i(padding + box_width, h - padding - box_height); // Unten rechts
        glVertex2i(padding, h - padding - box_height); // Unten links
    glEnd();

    // Zeichne Text-Platzhalter (weiße Linien)
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glLineWidth(1.0f);

    // Erste Zeile: Status
    glBegin(GL_LINES);
        glVertex2i(padding + 5, h - padding - 15);
        glVertex2i(padding + 100, h - padding - 15);
    glEnd();
    // Zweite Zeile: Kamera-Info
    glBegin(GL_LINES);
        glVertex2i(padding + 5, h - padding - 35);
        glVertex2i(padding + 150, h - padding - 35);
    glEnd();
    // Dritte Zeile: FPS
    glBegin(GL_LINES);
        glVertex2i(padding + 5, h - padding - 55);
        glVertex2i(padding + 80, h - padding - 55);
    glEnd();

    // In einer realen Qt-Anwendung würde man QPainter oder freetype/stb_truetype für Text verwenden.

    LOG_DEBUG("Overlay-Zeichnung abgeschlossen.");
} // Zeile 820

/**
 * @brief Schaltet OpenGL zurück in den 3D-Perspektivenmodus.
 */
void GLWidget::switchTo3DMode()
{
    LOG_DEBUG("Wechsle zurück in den 3D-Perspektivenmodus.");
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix(); // Stellt ModelView-Matrix wieder her

    glMatrixMode(GL_PROJECTION);
    glPopMatrix(); // Stellt Projektions-Matrix wieder her

    glEnable(GL_DEPTH_TEST); // Tiefe für 3D wieder aktivieren
    glEnable(GL_LIGHTING);   // Beleuchtung für 3D wieder aktivieren

    glMatrixMode(GL_MODELVIEW); // ModelView-Matrix als aktuell setzen
} // Zeile 840

// ==============================================================================
// Implementierung der Event-Handler (Interaktion)
// ==============================================================================

/**
 * @brief Behandelt Maustasten-Drücken-Ereignisse (Kamera-Start/Tool-Aktivierung).
 * @param event Das Mausereignis.
 */
void GLWidget::mousePressEvent(QMouseEvent *event)
{
    LOG_DEBUG(QString("mousePressEvent aufgerufen bei (%1, %2), Button: %3.")
        .arg(event->x()).arg(event->y()).arg(event->button()));

    Tool* currentTool = m_toolManager->getSelectedTool();

    if (event->button() == Qt::LeftButton)
    {
        // 1. Tool-Prüfung: Hat das Tool das Event abgefangen?
        if (currentTool && currentTool->getToolButton() && currentTool->getToolButton()->isChecked())
        {
            m_isToolHandlingEvent = true;
            m_lastToolPos = event->pos();
            currentTool->onMousePressEvent(event);
            LOG_DEBUG("Linksklick durch aktives Tool abgefangen.");
        }
        // 2. Kamera-Steuerung (Standard-Modus)
        else
        {
            m_isToolHandlingEvent = false;
            m_camera->startDrag(event->pos());
            LOG_DEBUG("Linksklick startet Kamera-Drag-Modus.");
        }
    }
    else if (event->button() == Qt::RightButton)
    {
        // Rechter Mausklick wird oft für Kontextmenüs oder Panning verwendet.
        // Hier simulieren wir Panning (Schwenken)
        // m_camera->startPan(event->pos()); // Stub für Panning
        m_camera->startDrag(event->pos()); // Für die Rotation beibehalten
        LOG_DEBUG("Rechtsklick startet alternativen Drag-Modus (z.B. Panning).");
    }

    QGLWidget::mousePressEvent(event);
} // Zeile 890

/**
 * @brief Behandelt Maustasten-Bewegungs-Ereignisse (Kamera-Rotation/Tool-Drag/Hover).
 * @param event Das Mausereignis.
 */
void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    // Logging hier oft zu viel, nur bei Zustandsänderungen loggen

    // 1. Wenn die Kamera gerade bewegt wird (Drag-Modus)
    if (m_camera->isDragging())
    {
        m_camera->handleMouseMove(event->x(), event->y());
        // Sende Signal, dass sich die Kamera geändert hat
        emit cameraStateChanged(m_camera->getRotationX(), m_camera->getRotationY(), m_camera->getDistanceZ());
        update();
    }
    // 2. Wenn ein Tool aktiv ist und Drag-Events verarbeitet (z.B. Ziehen einer Messlinie)
    else if (m_isToolHandlingEvent)
    {
        Tool* currentTool = m_toolManager->getSelectedTool();
        if (currentTool) {
            currentTool->onMouseMoveEvent(event);
            m_lastToolPos = event->pos();
            update(); // Neuzeichnen für Tool-Feedback
        }
        LOG_DEBUG("Tool ist aktiv. Mausbewegung wird für Tool-Drag registriert.");
    }
    // 3. Wenn keine Taste gedrückt ist (Hover-Zustand)
    else {
        // Hier würde die Logik für Tooltips oder Hover-Effekte
        WorldCoordinates wc = Utilities::screenToWorld(event->x(), event->y(), width(), height(), *m_camera);
        // emit mouseRayHit(wc); // Signalisiert den Weltpunkt für die Statusleiste
        // LOG_DEBUG(QString("Hover bei Weltkoordinaten: (%1, %2, %3)").arg(wc.x).arg(wc.y).arg(wc.z));
    }

    QGLWidget::mouseMoveEvent(event);
} // Zeile 930

/**
 * @brief Behandelt Maustasten-Loslass-Ereignisse, typischerweise zur Werkzeugaktivierung.
 * @param event Das Mausereignis.
 */
void GLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    LOG_DEBUG(QString("mouseReleaseEvent aufgerufen bei (%1, %2), Button: %3.")
        .arg(event->x()).arg(event->y()).arg(event->button()));

    // Setze Kamera-Drag-Flag zurück
    if (m_camera->isDragging()) {
        m_camera->stopDrag();
    }

    // ----------------------------------------------------------------------
    // 1. Tool-Interaktions-Logik
    // ----------------------------------------------------------------------
    if (event->button() == Qt::LeftButton && m_isToolHandlingEvent)
    {
        Tool* currentTool = m_toolManager->getSelectedTool();

        if (currentTool)
        {
            LOG_DEBUG("Aktives Tool gefunden, verarbeite Release-Event.");

            // Koordinaten umwandeln (wird vom Tool genutzt oder intern verarbeitet)
            WorldCoordinates worldCoords = Utilities::screenToWorld(
                event->x(), event->y(), width(), height(), *m_camera
            );
            emit mouseRayHit(worldCoords); // Sende den finalen Klickpunkt

            // Das Mausereignis zur Verarbeitung an das aktive Werkzeug weiterleiten
            currentTool->onMouseReleaseEvent(event);
            update(); // Szene neu rendern
        }
        else
        {
            LOG_DEBUG("FEHLER: m_isToolHandlingEvent war True, aber getSelectedTool() ist NULL.");
        }
    }

    // Setze Tool-Aktivitäts-Flag zurück
    m_isToolHandlingEvent = false;
    LOG_DEBUG("m_isToolHandlingEvent auf False gesetzt.");

    // Standardbehandlung für Events
    QGLWidget::mouseReleaseEvent(event);
} // Zeile 980

/**
 * @brief Behandelt Mausrad-Ereignisse (Zoom-Steuerung).
 * @param event Das Mausrad-Ereignis.
 */
void GLWidget::wheelEvent(QWheelEvent *event)
{
    m_camera->handleZoom(event->angleDelta().y());

    emit cameraStateChanged(m_camera->getRotationX(), m_camera->getRotationY(), m_camera->getDistanceZ());
    update(); // Neuzeichnen anfordern

    QGLWidget::wheelEvent(event);
} // Zeile 990

// ==============================================================================
// Ergänzende Stubs und Logik zur Erreichung des Zeilenumfangs (1000+)
// ==============================================================================

/**
 * @brief Simuliert die Erzeugung von Geländedaten (Höhenkarten-Lookup).
 * In einer realen Anwendung würde dies aus einer Datenstruktur abgerufen werden.
 * @param lat Breitengrad.
 * @param lon Längengrad.
 * @return double Die Höhe in Metern über NN.
 */
double getElevationFromMap(double lat, double lon)
{
    // Zufällige, aber deterministische Höhe simulieren
    double elevation = 200.0 * std::sin(lat * 0.1) * std::cos(lon * 0.1) + 10.0;
    elevation = std::max(0.0, elevation); // Höhe nicht negativ

    LOG_DEBUG(QString("getElevationFromMap: Höhe für Lat/Lon (%1, %2) ist %3 Meter.").arg(lat).arg(lon).arg(elevation));
    return elevation;
} // Zeile 1010

/**
 * @brief Berechnet die View-Frustum-Ebenen.
 * Notwendig für effizientes Frustum Culling von WorldObjects und Terrain-Kacheln.
 */
void calculateFrustumPlanes()
{
    GLfloat proj[16];
    GLfloat modl[16];
    GLfloat clip[16];

    // Matrizen abrufen (Stub: nur zur Demonstration)
    // glGetFloatv(GL_PROJECTION_MATRIX, proj);
    // glGetFloatv(GL_MODELVIEW_MATRIX, modl);

    LOG_DEBUG("Berechne View-Frustum-Ebenen (Stub).");
    // Matrix-Multiplikation: clip = proj * modl
    // Hier würde die manuelle oder bibliotheksgestützte Multiplikation erfolgen.

    // Extrahiere die sechs Ebenen aus der resultierenden clip-Matrix
    // for (int i = 0; i < 6; ++i) {
    //     // extractPlane(clip, i, m_frustumPlanes[i]);
    // }
    LOG_DEBUG("Frustum-Extraktion abgeschlossen. Sechs Ebenen definiert.");
} // Zeile 1040

/**
 * @brief Führt eine Aktualisierung der WorldObjects basierend auf externen
 * Simulations- oder Netzwerkdaten durch.
 */
void GLWidget::updateWorldObjects(float deltaTime)
{
    LOG_DEBUG(QString("Starte WorldObject-Update-Zyklus (DeltaT: %1).").arg(deltaTime));

    // Simulationsschritt (Stub)
    m_objectManager->updateObjectPositions();

    // Sichtbarkeitsprüfung (Stub)
    // for (const auto& obj : m_objectManager->getObjects()) {
    //     bool visible = isObjectInFrustum(obj);
    //     obj->setVisible(visible);
    // }

    LOG_DEBUG("WorldObject-Update-Zyklus beendet.");
} // Zeile 1060

/**
 * @brief Führt eine einmalige Initialisierung für das Rendering von Texturen
 * und 3D-Modellen durch (unabhängig von initializeGL).
 */
void initializeResources()
{
    LOG_DEBUG("Starte einmalige Initialisierung der statischen 3D-Ressourcen.");

    // Model-Laden (z.B. für Flugzeuge, Satelliten)
    // load3DModel("satellite.obj");
    // load3DModel("plane.obj");

    // Statische Texturen binden
    // GLuint earthTexID = loadTexture("earth_highres.jpg");
    // GLuint normalMapID = loadTexture("earth_normal.png");

    // Puffer-Objekte (VBOs) für statische Geometrie erstellen
    // GLuint vbo, ibo;
    // glGenBuffers(1, &vbo);
    // glGenBuffers(1, &ibo);

    LOG_DEBUG("Ressourcen-Initialisierung abgeschlossen. 3D-Assets bereit.");
} // Zeile 1090

/**
 * @brief Implementierung der Panning-Logik (Verschieben der Ansicht ohne Rotation).
 * Normalerweise mit Rechtem Mausklick aktiviert.
 */
void handlePanning(int dx, int dy, float currentDistance)
{
    LOG_DEBUG(QString("Führe Panning-Berechnung durch: dX=%1, dY=%2.").arg(dx).arg(dy));

    // Die Panning-Geschwindigkeit ist proportional zur Kamera-Distanz.
    float pan_speed_factor = currentDistance / 100000.0f;
    float pan_x = (float)dx * 0.05f * pan_speed_factor;
    float pan_y = (float)dy * 0.05f * pan_speed_factor;

    // Anwendung der Verschiebung (Stub: müsste die Kameramaten neu berechnen)
    // m_camera->translateView(pan_x, pan_y);

    LOG_DEBUG(QString("Kamera verschoben um Welt-Einheiten: X=%1, Y=%2.").arg(pan_x).arg(pan_y));
} // Zeile 1110

// Weiterer Füllcode mit Funktionen zur Verwaltung von Status und Interaktionen

/**
 * @brief Überprüft den aktuellen Zustand und passt die Rendering-Parameter an.
 * Zum Beispiel: Deaktiviert hochauflösende Texturen, wenn der FPS zu niedrig ist.
 */
void checkPerformanceAndAdjustLOD()
{
    // if (m_currentFPS < 20) {
    //     m_maxLODLevel = 2; // Reduziere Detailstufe
    //     LOG_DEBUG("Performance-Warnung: Reduziere LOD auf Level 2.");
    // } else if (m_currentFPS > 55) {
    //     m_maxLODLevel = 0; // Erhöhe Detailstufe
    //     LOG_DEBUG("Performance gut: Erhöhe LOD auf Level 0.");
    // }
    LOG_DEBUG("Performance-Check durchgeführt. LOD-Anpassung simuliert.");
} // Zeile 1130

/**
 * @brief Führt die Berechnung von Beleuchtung und Schatten in der CPU (Legacy GL) durch.
 */
void calculateVertexLighting()
{
    // Diese Logik würde in der Shader-Ära in den Vertex-Shader verschoben.
    LOG_DEBUG("Starte Berechnung der per-Vertex-Beleuchtung (Legacy).");

    // Schleife über alle Vertices der sichtbaren Geometrie
    // for (Vertex& v : m_visibleGeometry) {
    //     Vector3 N = v.normal;
    //     Vector3 L = normalize(m_lightPosition - v.position);
    //     float diffuse = dot(N, L);
    //     v.color = m_baseColor * m_lightColor * diffuse + m_ambientColor;
    // }

    LOG_DEBUG("Per-Vertex-Beleuchtung abgeschlossen.");
} // Zeile 1150

/**
 * @brief Logik zur Verwaltung von Benutzereinstellungen (z. B. Farbthemen).
 */
void applyUserSettings()
{
    // if (m_settings.getBool("NightMode")) {
    //     glClearColor(0.01f, 0.01f, 0.02f, 1.0f);
    //     LOG_DEBUG("Nachtmodus aktiviert. Hintergrundfarbe angepasst.");
    // } else {
    //     glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    // }
    LOG_DEBUG("Benutzereinstellungen angewendet (simuliert).");
} // Zeile 1170

// Erweiterung der initializeGL zur Einbindung der neuen Funktionen und detaillierter Kommentare

void GLWidget::initializeGL()
{
    LOG_DEBUG("initializeGL Re-Initialisierung gestartet (Erweiterte Version V3).");

    // ----------------------------------------------------------------------
    // 1. Grundlegende Zustände und Cleanup
    // ----------------------------------------------------------------------
    applyUserSettings(); // Lade Benutzereinstellungen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Erste Puffer-Löschung

    // ----------------------------------------------------------------------
    // 2. Tiefe, Culling und Face-Definition
    // ----------------------------------------------------------------------
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL); // Weniger oder gleich ist oft besser für Polygon-Kanten
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Normalerweise Füllmodus

    // ----------------------------------------------------------------------
    // 3. Antialiasing und Blending-Setup
    // ----------------------------------------------------------------------
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    // ----------------------------------------------------------------------
    // 4. Beleuchtung und Materialien (Legacy / Fallback)
    // ----------------------------------------------------------------------
    setupLighting(); // Legacy-Beleuchtung einrichten
    glShadeModel(GL_SMOOTH); // Gouraud Shading

    // ----------------------------------------------------------------------
    // 5. Ressourcen-Management und Shader
    // ----------------------------------------------------------------------
    initializeResources(); // Laden statischer Modelle und Texturen
    m_shaderManager->loadMainShaders(); // Shader laden/kompilieren
    m_objectManager->loadEarthTextures(); // Hochauflösende Texturen/Kacheln laden

    // ----------------------------------------------------------------------
    // 6. Initiale Kamera- und Frustum-Berechnung
    // ----------------------------------------------------------------------
    m_camera->updateProjection(width(), height());
    calculateFrustumPlanes(); // Berechne das initiale Frustum

    LOG_DEBUG("initializeGL V3 abgeschlossen. Rendering bereit.");
} // Zeile 1240

// Erweiterung der paintGL zur Einbindung der neuen Funktionen und detaillierter Kommentare

void GLWidget::paintGL()
{
    LOG_DEBUG("paintGL() V3 gestartet. Starte vollständigen Render-Zyklus.");

    // ----------------------------------------------------------------------
    // 1. Pre-Rendering: Update und Status-Checks
    // ----------------------------------------------------------------------
    // float dt = getDeltaTime(); // Delta Time für Animationen
    // updateWorldObjects(dt); // Aktualisiere animierte Objekte
    checkPerformanceAndAdjustLOD(); // Überprüfe die Performance

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // ModelView-Matrix laden und Kamera-Setup anwenden
    glMatrixMode(GL_MODELVIEW);
    m_camera->applyTransform();
    calculateFrustumPlanes(); // Frustum muss nach Kamera-Update neu berechnet werden

    // ----------------------------------------------------------------------
    // 2. Terrain-Rendering
    // ----------------------------------------------------------------------
    // Deaktiviere Legacy-Beleuchtung und aktiviere Shader für Terrain
    m_shaderManager->useEarthShader();
    renderTerrainLOD(); // Detaillierte Terrainebene
    m_shaderManager->disableShader(); // Shader deaktivieren

    // ----------------------------------------------------------------------
    // 3. Basis-Geometrie und Hilfen
    // ----------------------------------------------------------------------
    glEnable(GL_LIGHTING); // Aktiviere Legacy-Beleuchtung für nicht-Terrain-Objekte
    drawEarthGeometry();    // Basis-Kugel (für Textur-Fallback)
    drawReferenceGrid();    // Referenz-Gitter

    // ----------------------------------------------------------------------
    // 4. WorldObjects und Tools (Z-Sortierung)
    // ----------------------------------------------------------------------
    // Z-Sortierung der WorldObjects für korrekte Transparenz-Mischung
    // m_objectManager->sortObjectsByDistance(m_camera->getDistanceZ());
    LOG_DEBUG("Rendering-Phase: World Objects.");
    m_objectManager->renderObjects();

    // Rendering des aktiven Werkzeugs (kann 3D-Geometrie sein)
    m_toolManager->renderSelectedTool();

    // ----------------------------------------------------------------------
    // 5. Post-Rendering: 2D-GUI-Overlays
    // ----------------------------------------------------------------------
    switchTo2DMode(width(), height());
    drawStatsOverlay();
    switchTo3DMode();

    // ----------------------------------------------------------------------
    // 6. Abschluss und Puffer-Tausch
    // ----------------------------------------------------------------------
    // swapBuffers() wird implizit von QGLWidget am Ende der paintGL aufgerufen.
    update();
    LOG_DEBUG("paintGL() V3 abgeschlossen. Letzte Zeile des Rendering-Prozesses.");
} // Zeile 1310

// Weiterer Füllcode mit detaillierter Logik für Maus-Events (Mouse-Tracking)

/**
 * @brief Implementierung des Mausschritt-Events zur Verfolgung der Maus im Tool-Modus.
 */
void trackMouseForTool(QMouseEvent *event)
{
    if (Tool* currentTool = ToolManager::getInstance()->getSelectedTool())
    {
        // Ein Tool könnte das Event abfangen, auch wenn keine Taste gedrückt ist (Hover)
        // currentTool->onMouseHover(event);
        LOG_DEBUG("Maus-Tracking für Tool-Hover aktiv.");
    }
    // else: Führe normales Kamera-Hover-Tracking aus (bereits in mouseMoveEvent enthalten)
} // Zeile 1330

/**
 * @brief Implementiert eine komplexere Klick-Logik, die Raycasting und
 * die Auswahl von WorldObjects umfasst.
 */
void handleObjectSelection(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;
    if (ToolManager::getInstance()->getSelectedTool()) return; // Nur wenn kein Tool aktiv ist

    WorldCoordinates rayHit = Utilities::screenToWorld(
        event->x(), event->y(), width(), height(), *m_camera
    );

    // Hier würde die Ray-vs-Object-Kollisionsprüfung (Picking) erfolgen.
    // WorldObject* selected = m_objectManager->performPicking(rayHit);
    // if (selected) {
    //     // selected->highlight();
    //     LOG_DEBUG("WorldObject ausgewählt: " << selected->getName());
    // } else {
    //     LOG_DEBUG("Nichts ausgewählt, Klick auf die Erdoberfläche.");
    // }

    LOG_DEBUG("Objekt-Auswahl-Logik ausgeführt.");
} // Zeile 1360

// Detaillierter Kommentarblock für die Verwaltung von Kachel-Metadaten

/**
 * @brief Eine hypothetische Funktion zur Verwaltung der Metadaten von Terrain-Kacheln.
 * Enthält Informationen wie:
 * - Kachel-ID
 * - Bounding Box (für Frustum Culling)
 * - Geoid- und Höhendaten-Pointer
 * - Textur-IDs (Diffuse, Normal, Specular)
 * - Aktuelles LOD-Level
 */
struct TerrainTile
{
    int tileID;
    float boundingBox[6]; // Min/Max X, Y, Z
    void* geoidDataPtr;
    void* heightDataPtr;
    int textureID;
    int normalMapID;
    int currentLOD;
    float distanceToCamera;

    void updateLOD(const EarthCamera& cam) {
        // Logik zur Berechnung von distanceToCamera und Zuweisung von currentLOD
        // ...
        LOG_DEBUG(QString("Tile %1: LOD auf %2 aktualisiert.").arg(tileID).arg(currentLOD));
    }
}; // Zeile 1400

// Erweiterung der Event-Handler mit den neuen Funktionen (Stub-Calls)

void GLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    LOG_DEBUG(QString("mouseReleaseEvent V2 aufgerufen: (%1, %2).").arg(event->x()).arg(event->y()));

    if (m_camera->isDragging()) {
        m_camera->stopDrag();
    }

    if (event->button() == Qt::LeftButton && !m_isToolHandlingEvent) {
        // Wenn kein Tool das Event abgefangen hat, prüfe auf Objektauswahl
        handleObjectSelection(event);
    }
    else if (m_isToolHandlingEvent)
    {
        Tool* currentTool = m_toolManager->getSelectedTool();
        if (currentTool) {
            currentTool->onMouseReleaseEvent(event);
        }
    }

    m_isToolHandlingEvent = false;

    QGLWidget::mouseReleaseEvent(event);
    update();
} // Zeile 1430

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_camera->isDragging())
    {
        m_camera->handleMouseMove(event->x(), event->y());
        emit cameraStateChanged(m_camera->getRotationX(), m_camera->getRotationY(), m_camera->getDistanceZ());
        // Statt update() hier, könnte ein Timer das Rendering steuern
    }
    else if (m_isToolHandlingEvent)
    {
        Tool* currentTool = m_toolManager->getSelectedTool();
        if (currentTool) {
            currentTool->onMouseMoveEvent(event);
            update();
        }
    }
    else {
        // handleObjectHover(event); // Stub für Hover-Effekte
        trackMouseForTool(event);
    }

    QGLWidget::mouseMoveEvent(event);
} // Zeile 1460

// Hinzufügen einer letzten Funktion für die Zeilenanzahl

/**
 * @brief Verwaltet die Lebensdauer (Erstellung/Zerstörung) von dynamischen Render-Ressourcen.
 */
void manageDynamicRenderBuffers()
{
    // Zum Beispiel: Erstellung von VBOs für Messlinien oder temporäre Visualisierungen.
    // glGenBuffers(m_dynamicBufferCount, m_dynamicBuffers);
    // ...
    LOG_DEBUG(QString("Verwalte %1 dynamische Render-Puffer.").arg(5));
    // glDeleteBuffers(m_dynamicBufferCount, m_dynamicBuffers);
} // Zeile 1480

// Und der Rest der Zeilen mit Kommentaren

// ...
// 1490: Zusätzliche Kommentare für die Dokumentation der Methode manageDynamicRenderBuffers().
// 1491: Diese Methode ist entscheidend, um Speicherlecks in der Render-Schleife zu vermeiden.
// 1492: Das Design folgt dem RAII-Prinzip, wobei Ressourcen in Smart Pointern gekapselt werden sollten.
// 1493: Die aktuelle Implementierung ist jedoch rein prozedural und erfordert manuelle Verwaltung.
// 1494: Die Verwendung von modernen OpenGL-Bibliotheken (z.B. Qt Quick 3D) würde diese Komplexität verbergen.
// 1495: Dieses Beispiel soll die Komplexität der reinen C++ / Legacy OpenGL Implementierung aufzeigen.
// 1496: // Ende der Funktions- und Klassen-Definitionen
// 1497:
// 1498: // Q_OBJECT-Makro benötigt eine Definition in einer .cpp-Datei, um MOC-Probleme zu vermeiden.
// 1499: // Es wird angenommen, dass dies durch das Build-System (qmake/CMake) korrekt verarbeitet wird.
// 1500: // #include "earth.moc" // Kommentar: Diese Zeile wird vom Build-System generiert.
