#include "SketchGLWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QDebug>
#include <QOpenGLFunctions> // <-- This is correct; do not use <OpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QVector3D>
#include <vector>
#include "polygon_boolean.h"
#include "ExtrudeUtils.h" // Include extrusion utilities

SketchGLWidget::SketchGLWidget(QWidget* parent)
    : QOpenGLWidget(parent), selectedRegionIndex(-1), resultColor(Qt::transparent), bezierMode(false), hoveredIntersectionIndex(-1) 
    {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        resultRegions.clear();
    }

SketchGLWidget::~SketchGLWidget() { cleanupGL(); }

void SketchGLWidget::initializeGL() {
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &SketchGLWidget::cleanupGL,
            Qt::DirectConnection);
    renderer.initialize();
    stlDirty = true;
}

void SketchGLWidget::cleanupGL() {
    if (!context()) return;
    disconnect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &SketchGLWidget::cleanupGL);
    makeCurrent();
    renderer.clear();
    doneCurrent();
}

void SketchGLWidget::paintGL() {
    auto* gl = context()->functions();
    gl->glClearColor(1, 1, 1, 1);
    gl->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    QPainter painter(this);
     painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

#ifdef Q_OS_WASM
    if (robotGuide) drawRobotGuide(painter);
#endif

    // Draw existing curves
    painter.setPen(QPen(Qt::black, 2));
    for (const auto& curveList : shapeCurves) {
        for (const auto& segment : curveList) {
            if (segment.type == CurveSegment::Line) {
                painter.drawLine(segment.p0, segment.p3);
            } else if (segment.type == CurveSegment::CubicBezier) {
                drawBezierCurve(segment, painter);
            }
        }
    }

    // Draw live Bézier preview while placing control points
    if (drawMode == DrawMode::Bezier && !bezierControlPoints.empty()) {
        painter.setPen(QPen(Qt::blue, 1, Qt::DashLine));
        // Draw lines between control points
        for (size_t i = 0; i + 1 < bezierControlPoints.size(); ++i) {
            painter.drawLine(bezierControlPoints[i], bezierControlPoints[i + 1]);
        }

        // Draw the current Bézier preview curve with partial points
        if (bezierControlPoints.size() >= 2) {
            CurveSegment tempBezier;
            tempBezier.type = CurveSegment::CubicBezier;
            tempBezier.p0 = bezierControlPoints[0];
            tempBezier.p1 = bezierControlPoints.size() > 1 ? bezierControlPoints[1] : bezierControlPoints[0];
            tempBezier.p2 = bezierControlPoints.size() > 2 ? bezierControlPoints[2] : tempBezier.p1;
            tempBezier.p3 = bezierControlPoints.size() > 3 ? bezierControlPoints[3] : tempBezier.p2;

            auto previewPoints = flattenBezier(tempBezier, 30);
            for (size_t i = 0; i + 1 < previewPoints.size(); ++i) {
                painter.drawLine(previewPoints[i], previewPoints[i + 1]);
            }
        }
    }

    // Draw intersection points with hover effect and labels
    painter.setPen(Qt::NoPen);
    for (size_t i = 0; i < bezierIntersections.size(); ++i) {
        const QPointF& pt = bezierIntersections[i];
        bool isHovered = (static_cast<int>(i) == hoveredIntersectionIndex);
        int radius = isHovered ? 10 : 6;

        // Red circle
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::red);
        painter.drawEllipse(pt, radius, radius);

        // White crosshair
        painter.setPen(QPen(Qt::white, isHovered ? 3 : 2));
        painter.drawLine(pt.x() - radius, pt.y(), pt.x() + radius, pt.y());
        painter.drawLine(pt.x(), pt.y() - radius, pt.x(), pt.y() + radius);

        // Label
        QFont font = painter.font();
        font.setPointSize(isHovered ? 10 : 8);
        font.setBold(isHovered);
        painter.setFont(font);
        painter.setPen(Qt::black);

        QPointF offset(radius + 6, -radius - 4);
        painter.drawText(pt + offset, QString::number(i + 1));
    }

    // Draw existing polygon shapes
    QPen pen(Qt::black, 2);
    painter.setPen(pen);
    for (const auto& shape : shapes) {
        for (size_t i = 0; i < shape.size(); ++i) {
            painter.drawLine(shape[i], shape[(i + 1) % shape.size()]);
        }
    }

    // Draw current polygon points
    painter.setPen(QPen(Qt::red, 2));
    for (size_t i = 0; i + 1 < currentPoints.size(); ++i) {
        painter.drawLine(currentPoints[i], currentPoints[i + 1]);
    }

    painter.setBrush(QColor(169, 51, 35));
    for (auto pt : currentPoints) painter.drawEllipse(pt, 3, 3);

    // Draw result polygon regions
    QPainterPath fill;
    fill.setFillRule(Qt::OddEvenFill);
    for (const auto& region : resultRegions) {
        QPolygonF poly;
        for (auto p : region) poly << p;
        fill.addPolygon(poly);
        fill.closeSubpath();
    }
    painter.setBrush(selectedRegionIndex >= 0 ? QColor(255, 208, 59, 150) : QColor(100, 100, 255, 100));
    painter.setPen(QPen(QColor(153, 98, 17), 2));
    painter.drawPath(fill);
    painter.end();

    if (!showStlIntersection || !renderer.ready()) return;
    if (stlDirty) uploadStlGeometry();
    const float aspect = float(width()) / std::max(1, height());
    const float radius = stlRadius * 1.2f;
    const float x = radius * std::max(1.f, aspect);
    const float y = radius * std::max(1.f, 1.f / aspect);
    QMatrix4x4 projection, view;
    projection.ortho(-x, x, -y, y, -2 * radius, 2 * radius);
    view.rotate(20, 1, 0, 0);
    view.rotate(-25, 0, 1, 0);
    view.translate(-stlCenter);
    const auto mvp = projection * view;
    gl->glEnable(GL_DEPTH_TEST);
    renderer.draw(GL_TRIANGLES, 0, countA, mvp, view, QColor(51, 102, 255));
    renderer.draw(GL_TRIANGLES, countA, countB, mvp, view, QColor(51, 255, 51));
    gl->glDisable(GL_DEPTH_TEST);
    renderer.draw(GL_LINES, countA + countB, segmentVertices, mvp, view, Qt::red);
}


namespace {
SketchOutline toSketchOutline(const std::vector<QPointF>& points);
}

#ifdef Q_OS_WASM
void SketchGLWidget::drawRobotGuide(QPainter& painter) const {
    static const QPolygonF body{{4,4}, {10,4}, {12,5}, {13,8}, {11,8}, {10,7},
        {10,12}, {8,12}, {8,9}, {6,9}, {6,12}, {4,12}, {4,7}, {3,8}, {1,8}, {2,5}};
    static const QPolygonF head{{5.5,4.5}, {5.5,2}, {6,1.4}, {8,1.4}, {8.5,2}, {8.5,4.5}};
    const float scale = std::min(width() / 16.f, height() / 14.f);
    const auto origin = QPointF(width() / 2.f - 7 * scale, height() / 2.f - 7 * scale);
    const auto& shape = shapes.empty() ? body : head;
    if (shapes.size() >= 2) return;
    QPolygonF guide;
    for (auto point : shape) guide << origin + point * scale;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(QColor(123, 126, 132), 1, Qt::DashLine));
    painter.drawPolygon(guide);
    painter.setPen(QPen(QColor(81, 86, 96), 1));
    for (int i = 0; i < guide.size(); ++i) {
        painter.drawEllipse(guide[i], 3, 3);
        painter.drawText(guide[i] + QPointF(5, -4), QString::number(i + 1));
    }
}
#endif

bool pointFuzzyEqual(const QPointF& a, const QPointF& b, double eps) {
    return std::abs(a.x() - b.x()) < eps && std::abs(a.y() - b.y()) < eps;
}


void SketchGLWidget::mousePressEvent(QMouseEvent* event) {
    QPointF clicked = event->pos();
    selectedRegionIndex = -1;
    for (int i = 0; i < resultRegions.size(); ++i) {
        if (pointInPolygon({clicked.x(), clicked.y()}, toSketchOutline(resultRegions[i]))) {
            selectedRegionIndex = i;
            update();
            return;
        }
    }

    if (drawMode == DrawMode::Bezier) {
        bezierControlPoints.push_back(clicked);
        if (bezierControlPoints.size() == 4) {
            CurveSegment bezier;
            bezier.type = CurveSegment::CubicBezier;
            bezier.p0 = bezierControlPoints[0];
            bezier.p1 = bezierControlPoints[1];
            bezier.p2 = bezierControlPoints[2];
            bezier.p3 = bezierControlPoints[3];

            shapeCurves.push_back({ bezier });
            bezierControlPoints.clear();
            update();
        } else {
            // Live preview update after each control point added
            update();
        }
    } else {
        if (!currentPoints.empty() && pointFuzzyEqual(clicked, currentPoints.front())) {
            finishCurrentShape();
        } else {
            currentPoints.push_back(clicked);
        }
        update();
    }
}

void SketchGLWidget::mouseMoveEvent(QMouseEvent* event) {
    QPointF mousePos = event->pos();
    hoveredIntersectionIndex = -1;
    const double hoverRadius = 10.0; // pixels

    for (size_t i = 0; i < bezierIntersections.size(); ++i) {
        if (QLineF(mousePos, bezierIntersections[i]).length() <= hoverRadius) {
            hoveredIntersectionIndex = static_cast<int>(i);
            break;
        }
    }
    update(); // repaint with hover effect
}


void SketchGLWidget::drawBezierCurve(const CurveSegment& bezier, QPainter& painter) {
    std::vector<QPointF> points = flattenBezier(bezier, 30);
    for (size_t i = 0; i + 1 < points.size(); ++i)
        painter.drawLine(points[i], points[i + 1]);
}

std::vector<QPointF> SketchGLWidget::flattenBezier(const CurveSegment& bez, int segments) {
    std::vector<QPointF> points;
    for (int i = 0; i <= segments; ++i) {
        double t = double(i) / segments;
        double u = 1 - t;

        QPointF pt = 
            bez.p0 * (u * u * u) +
            bez.p1 * (3 * u * u * t) +
            bez.p2 * (3 * u * t * t) +
            bez.p3 * (t * t * t);

        points.push_back(pt);
    }
    return points;
}


void SketchGLWidget::intersectBezierRecursive(const CurveSegment& a, const CurveSegment& b, std::vector<QPointF>& intersections, int depth) {
    if (depth > 10) return;

    auto bounds = [](const CurveSegment& c) {
        QPolygonF hull = {c.p0, c.p1, c.p2, c.p3};
        return hull.boundingRect().adjusted(-0.001, -0.001, 0.001, 0.001);
    };
    auto boxA = bounds(a), boxB = bounds(b);
    if (!boxA.intersects(boxB)) return;
    if (depth == 10 || (std::max(boxA.width(), boxA.height()) < 2 &&
                        std::max(boxB.width(), boxB.height()) < 2)) {
        QPointF pt;
        if (QLineF(a.p0, a.p3).intersects(QLineF(b.p0, b.p3), &pt) == QLineF::BoundedIntersection) {
            for (auto hit : intersections) if (QLineF(hit, pt).length() < 1) return;
            intersections.push_back(pt);
        }
        return;
    }

    // Subdivide
    auto subdivide = [](const CurveSegment& seg) -> std::pair<CurveSegment, CurveSegment> {
        QPointF m01 = (seg.p0 + seg.p1) / 2;
        QPointF m12 = (seg.p1 + seg.p2) / 2;
        QPointF m23 = (seg.p2 + seg.p3) / 2;
        QPointF m012 = (m01 + m12) / 2;
        QPointF m123 = (m12 + m23) / 2;
        QPointF m0123 = (m012 + m123) / 2;

        CurveSegment left = { CurveSegment::CubicBezier, seg.p0, m01, m012, m0123 };
        CurveSegment right = { CurveSegment::CubicBezier, m0123, m123, m23, seg.p3 };
        return { left, right };
    };

    auto [a1, a2] = subdivide(a);
    auto [b1, b2] = subdivide(b);

    intersectBezierRecursive(a1, b1, intersections, depth + 1);
    intersectBezierRecursive(a1, b2, intersections, depth + 1);
    intersectBezierRecursive(a2, b1, intersections, depth + 1);
    intersectBezierRecursive(a2, b2, intersections, depth + 1);
}

void SketchGLWidget::toggleBezierMode() {
    drawMode = (drawMode == DrawMode::Line) ? DrawMode::Bezier : DrawMode::Line;
    bezierMode = (drawMode == DrawMode::Bezier);
    bezierControlPoints.clear();
    update();
}

void SketchGLWidget::findBezierIntersections() {
    bezierIntersections.clear();
    for (size_t i = 0; i < shapeCurves.size(); ++i) {
        for (const auto& a : shapeCurves[i]) {
            if (a.type != CurveSegment::CubicBezier) continue;
            for (size_t j = i + 1; j < shapeCurves.size(); ++j) {
                for (const auto& b : shapeCurves[j]) {
                    if (b.type != CurveSegment::CubicBezier) continue;
                    intersectBezierRecursive(a, b, bezierIntersections);
                }
            }
        }
    }
    update();
}

void SketchGLWidget::finishCurrentShape() {
    if (currentPoints.size() < 3) return;

    shapes.push_back(currentPoints);
    qDebug() << "Added shape with" << currentPoints.size() << "points.";
    currentPoints.clear();
    update();
}

namespace {
SketchOutline toSketchOutline(const std::vector<QPointF>& points) {
    SketchOutline outline;
    outline.reserve(points.size());
    for (const auto& point : points) outline.emplace_back(point.x(), point.y());
    return outline;
}

std::vector<std::vector<QPointF>> toQtRegions(const PolygonBoolean::Regions& regions) {
    std::vector<std::vector<QPointF>> result;
    for (const auto& contour : regions) {
        auto& points = result.emplace_back();
        for (const auto& point : contour) points.emplace_back(point.x(), point.y());
    }
    return result;
}
}

void SketchGLWidget::applyUnion() {
    if (shapes.size() < 2) return;
    const auto& poly1 = shapes[0];
    const auto& poly2 = shapes[1];
    resultRegions = toQtRegions(PolygonBoolean::unionPolygons(toSketchOutline(poly1), toSketchOutline(poly2)));
    selectedRegionIndex = resultRegions.empty() ? -1 : 0;
    update();
}

void SketchGLWidget::applyIntersection() {
    if (shapes.size() < 2) return;
    resultRegions = toQtRegions(PolygonBoolean::intersect(toSketchOutline(shapes[0]), toSketchOutline(shapes[1])));
    selectedRegionIndex = resultRegions.empty() ? -1 : 0;
    update();
}

void SketchGLWidget::applySubtraction(bool isAB) {
    if (shapes.size() < 2) return;
    resultRegions = toQtRegions(PolygonBoolean::subtractPolygons(
        toSketchOutline(shapes[isAB ? 0 : 1]), toSketchOutline(shapes[isAB ? 1 : 0])));
    selectedRegionIndex = resultRegions.empty() ? -1 : 0;
    update();
}

void SketchGLWidget::resetSketch() {
    shapes.clear();
    currentPoints.clear();
    shapeCurves.clear();
    bezierControlPoints.clear();
    bezierMode = false;
    drawMode = DrawMode::Line;
    clearResult();
}

void SketchGLWidget::clearResult() {
    showStlIntersection = false;
    bezierIntersections.clear();
    resultRegions.clear();
    selectedRegionIndex = -1;
    resultColor = Qt::transparent;
    update();
}

std::vector<std::vector<QPointF>> SketchGLWidget::getPolygons() const {
    return shapes;
}

std::vector<QPointF> SketchGLWidget::getSelectedPolygon() const {
    if (resultRegions.size() == 1 && selectedRegionIndex >= 0 && selectedRegionIndex < resultRegions.size())
        return resultRegions[selectedRegionIndex];
    return {};
}

bool SketchGLWidget::isBezierModeActive() const {
    return bezierMode;
}

void SketchGLWidget::setResultRegion(const std::vector<QPointF>& pts) {
    resultRegions.clear();
    resultRegions.push_back(pts);
    selectedRegionIndex = 0;
    update();
}

void SketchGLWidget::setStlMeshes(const std::vector<std::vector<double>>& vertsA, const std::vector<std::array<int,3>>& facesA,
                                  const std::vector<std::vector<double>>& vertsB, const std::vector<std::array<int,3>>& facesB) {
    stlVertsA = vertsA;
    stlFacesA = facesA;
    stlVertsB = vertsB;
    stlFacesB = facesB;
    if (!vertsA.empty() && !vertsB.empty()) {
        QVector3D low(vertsA[0][0], vertsA[0][1], vertsA[0][2]), high = low;
        for (const auto* mesh : {&vertsA, &vertsB}) {
            for (const auto& v : *mesh) {
                for (int i = 0; i < 3; ++i) {
                    low[i] = std::min(low[i], float(v[i]));
                    high[i] = std::max(high[i], float(v[i]));
                }
            }
        }
        stlCenter = (low+high)*0.5f;
        stlRadius = std::max(0.001f, (high-low).length()*0.5f);
    }
    showStlIntersection = true;
    stlDirty = true;
}

void SketchGLWidget::setIntersectionSegments(const std::vector<std::vector<double>>& segments) {
    this->intersectionSegments = segments;
    showStlIntersection = true;
    stlDirty = true;
}

void SketchGLWidget::uploadStlGeometry() {
    std::vector<SceneVertex> data;
    const auto appendMesh = [&data](const auto& vertices, const auto& faces) {
        for (const auto& face : faces) {
            for (auto index : face) {
                const auto& v = vertices[index];
                data.emplace_back(QVector3D(v[0], v[1], v[2]));
            }
        }
    };
    appendMesh(stlVertsA, stlFacesA);
    countA = int(data.size());
    appendMesh(stlVertsB, stlFacesB);
    countB = int(data.size()) - countA;
    for (const auto& segment : intersectionSegments) {
        if (segment.size() != 6) continue;
        data.emplace_back(QVector3D(segment[0], segment[1], segment[2]));
        data.emplace_back(QVector3D(segment[3], segment[4], segment[5]));
    }
    segmentVertices = int(data.size()) - countA - countB;
    renderer.upload(data);
    stlDirty = false;
}
