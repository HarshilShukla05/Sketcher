#ifndef SKETCHGLWIDGET_H
#define SKETCHGLWIDGET_H

#include <QOpenGLWidget>
#include <QMouseEvent>
#include <QColor>
#include <QVector3D>
#include <vector>
#include <QPointF>
#include <array>
#include "SceneRenderer.h"

class SketchGLWidget : public QOpenGLWidget {
    Q_OBJECT

public:
    explicit SketchGLWidget(QWidget* parent = nullptr);

    ~SketchGLWidget() override;
    void resetSketch();
#ifdef Q_OS_WASM
    void setRobotGuide(bool visible) { robotGuide = visible; update(); }
    int finishedOutlines() const { return int(shapes.size()); }
#endif
    int contourCount() const { return int(resultRegions.size()); }
    void finishCurrentShape();
    void applyUnion();
    void applyIntersection();
    void applySubtraction(bool isAB);

    std::vector<std::vector<QPointF>> getPolygons() const;
    
    int getSelectedRegionIndex() const { return selectedRegionIndex; }
    std::vector<QPointF> getSelectedPolygon() const;

    void clearResult();
    
    void toggleBezierMode();
    void findBezierIntersections();

    bool isBezierModeActive() const;

    void setResultRegion(const std::vector<QPointF>& pts);
    void setStlMeshes(const std::vector<std::vector<double>>& vertsA, const std::vector<std::array<int,3>>& facesA,
                      const std::vector<std::vector<double>>& vertsB, const std::vector<std::array<int,3>>& facesB);
    void setIntersectionSegments(const std::vector<std::vector<double>>& segments);

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    


private:
    struct Geometry {
        std::vector<QVector3D> vertices;
        std::vector<unsigned int> indices;
    };

    Geometry extrudedGeometry; // Store extruded geometry
    
    enum class DrawMode { Line, Bezier } drawMode = DrawMode::Line;

    struct CurveSegment {
        enum Type { Line, CubicBezier } type;
        QPointF p0, p1, p2, p3;
    };

    std::vector<std::vector<CurveSegment>> shapeCurves;
    std::vector<QPointF> bezierControlPoints;
    std::vector<QPointF> bezierIntersections;

    void drawGeometry();

    int selectedRegionIndex = -1;
    std::vector<QPointF> currentPoints;
    std::vector<std::vector<QPointF>> shapes;
    std::vector<std::vector<QPointF>> resultRegions;
    // Store the shaded region for visualization
    std::vector<QPointF> shadedRegion;

    // Store the color of the result
    QColor resultColor;


    // STL mesh data for intersection visualization
    std::vector<std::vector<double>> stlVertsA, stlVertsB;
    std::vector<std::array<int,3>> stlFacesA, stlFacesB;
    std::vector<std::vector<double>> intersectionSegments; // Two XYZ endpoints per segment
    QVector3D stlCenter;
    float stlRadius = 1;
    bool showStlIntersection = false;

    bool bezierMode = false;
    void drawBezierCurve(const CurveSegment& bezier, QPainter& painter);
    std::vector<QPointF> flattenBezier(const CurveSegment& bez, int segments);
    void intersectBezierRecursive(const CurveSegment& a, const CurveSegment& b, std::vector<QPointF>& intersections, int depth = 0);

#ifdef Q_OS_WASM
    bool robotGuide = false;
    void drawRobotGuide(QPainter& painter) const;
#endif
    void cleanupGL();
    void uploadStlGeometry();
    SceneRenderer renderer;
    bool stlDirty = true;
    int countA = 0, countB = 0, segmentVertices = 0;

    int hoveredIntersectionIndex = -1;

};

// bool pointInPolygon(const QPointF& point, const std::vector<QPointF>& polygon);
bool pointFuzzyEqual(const QPointF& a, const QPointF& b, double eps = 1e-3);

#endif // SKETCHGLWIDGET_H
