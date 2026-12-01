#include "GLWidget.h"
#include <QApplication>
#include <algorithm>
#include <cmath>
#include "plot_utils.h"


GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent) {}

GLWidget::~GLWidget() { cleanupGL(); }

void GLWidget::initializeGL() {
    initializeOpenGLFunctions();
    connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &GLWidget::cleanupGL,
            Qt::DirectConnection);
    renderer.initialize();
    geometryDirty = true;
}

void GLWidget::cleanupGL() {
    if (!context()) return;
    disconnect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &GLWidget::cleanupGL);
    makeCurrent();
    renderer.clear();
    doneCurrent();
}

void GLWidget::setShapeVertices(const std::vector<std::vector<double>> &verts) {
    vertices = verts;
    geometryDirty = true;
    faceIndices.clear(); // Clear face indices for normal shapes
    bezierShape.reset();
    fitView();
    update();
}

void GLWidget::setShapeData(const std::vector<std::vector<double>> &verts, const std::vector<std::array<int, 3>> &faces) {
    vertices = verts;
    faceIndices = faces;
    geometryDirty = true;
    bezierShape.reset();
    fitView();
    update();
}

std::vector<std::vector<double>> GLWidget::getShapeVertices() const {
    return vertices;
}

void GLWidget::fitView() {
    if (vertices.empty()) return;
    QVector3D low(vertices[0][0], vertices[0][1], vertices[0][2]), high = low;
    for (const auto& v : vertices) {
        for (int i = 0; i < 3; ++i) {
            low[i] = std::min(low[i], float(v[i]));
            high[i] = std::max(high[i], float(v[i]));
        }
    }
    center = (low + high) * 0.5f;
    sceneRadius = std::max(0.001f, (high - low).length() * 0.5f);
    zoom = -2.35f * sceneRadius * std::max(1.f, float(height()) / std::max(1, width()));
    rotationX = 18;
    rotationY = -24;
}

void GLWidget::transform(double dx, double dy, double dz, double angle, char axis,
                         double sx, double sy, double sz) {
    auto apply = [&](auto& points) {
        PlotUtils::translate(points, dx, dy, dz);
        PlotUtils::rotate(points, angle, axis);
        PlotUtils::scale(points, sx, sy, sz);
    };
    if (bezierShape) {
        auto controls = bezierShape->getControlPoints();
        apply(controls);
        for (size_t i = 0; i < controls.size(); ++i) bezierShape->setControlPoint(i, controls[i]);
        vertices = bezierShape->getEdgeLines();
        geometryDirty = true;
    } else {
        apply(vertices);
    }
    geometryDirty = true;
    update();
}

QMatrix4x4 GLWidget::projection() const {
    QMatrix4x4 matrix;
    matrix.perspective(50.f, float(width()) / std::max(1, height()),
                       sceneRadius * 0.01f, sceneRadius * 150.f);
    return matrix;
}

QMatrix4x4 GLWidget::view() const {
    QMatrix4x4 matrix;
    matrix.translate(0, 0, zoom);
    matrix.rotate(rotationX, 1, 0, 0);
    matrix.rotate(rotationY, 0, 1, 0);
    matrix.translate(-center);
    return matrix;
}

QVector3D GLWidget::worldToScreen(const std::vector<double>& point) {
    const QVector3D position(point[0], point[1], point[2]);
    auto mapped = position.project(view(), projection(), rect());
    mapped.setY(height() - mapped.y());
    return mapped;
}

void GLWidget::mousePressEvent(QMouseEvent *event) {
    lastMousePosition = event->pos();

    if (bezierShape) {
        lastMousePos = event->pos(); // Needed for drag delta

        selectedControlPointIndex = -1;

        for (int i = 0; i < bezierShape->getControlPoints().size(); ++i) {
            auto pt = bezierShape->getControlPoints()[i];

            // Convert world to screen
            QVector3D screenPt = worldToScreen(pt);
            float dx = event->pos().x() - screenPt.x();
            float dy = event->pos().y() - screenPt.y();

            if (sqrt(dx * dx + dy * dy) < 10.0) { // pixel threshold
                selectedControlPointIndex = i;
                break;
            }
        }
    }
}

void GLWidget::mouseMoveEvent(QMouseEvent *event) {
    if (selectedControlPointIndex != -1 && bezierShape) {
        // Calculate world movement based on mouse delta
        QPoint delta = event->pos() - lastMousePos;
        lastMousePos = event->pos();

        float dx = delta.x() * 0.01f;
        float dy = -delta.y() * 0.01f; // Invert Y

        auto pt = bezierShape->getControlPoints()[selectedControlPointIndex];
        pt[0] += dx;
        pt[1] += dy;

        bezierShape->setControlPoint(selectedControlPointIndex, pt);
        bezierShape->setCurveVertices(bezierShape->calculateBezierCurve());
        vertices = bezierShape->getEdgeLines();
        geometryDirty = true;
        update();
    } 
    
    else if (event->buttons() & Qt::LeftButton) {
        int dx = event->pos().x() - lastMousePosition.x();
        int dy = event->pos().y() - lastMousePosition.y();

        rotationX += dy;
        rotationY += dx;
    }

    lastMousePosition = event->pos();
    update();
}

void GLWidget::mouseReleaseEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    selectedControlPointIndex = -1;
}

void GLWidget::wheelEvent(QWheelEvent *event) {
    zoom = std::clamp(float(zoom * std::pow(0.88, event->angleDelta().y() / 120.0)),
                      -100.f * sceneRadius, -0.05f * sceneRadius);
    update();
}

void GLWidget::setBezierShape(std::unique_ptr<Bezier> bezier) {
    setShapeVertices(bezier->getEdgeLines());
    bezierShape = std::move(bezier);
    selectedControlPointIndex = -1;
}


void GLWidget::uploadGeometry() {
    std::vector<SceneVertex> data;
    data.reserve(faceIndices.empty() ? vertices.size() : faceIndices.size() * 3);
    const auto point = [this](size_t index) {
        const auto& v = vertices[index];
        return QVector3D(v[0], v[1], v[2]);
    };
    if (faceIndices.empty()) {
        for (size_t i = 0; i < vertices.size(); ++i) data.emplace_back(point(i));
    } else {
        for (const auto& face : faceIndices) {
            const auto a = point(face[0]), b = point(face[1]), c = point(face[2]);
            const auto normal = QVector3D::normal(b - a, c - a);
            for (const auto& p : {a, b, c}) data.emplace_back(p, normal);
        }
    }
    primary = int(data.size());
    // Mesh outlines are opt-in. Their explicit line endpoints work on WebGL as well as desktop.
    if (showMeshEdges && !faceIndices.empty()) {
        for (const auto& face : faceIndices) {
            for (int i = 0; i < 3; ++i) {
                data.emplace_back(point(face[i]));
                data.emplace_back(point(face[(i + 1) % 3]));
            }
        }
    }
    edges = int(data.size()) - primary;
    if (bezierShape) {
        for (const auto& p : bezierShape->getControlPoints())
            data.emplace_back(QVector3D(p[0], p[1], p[2]));
    }
    controls = int(data.size()) - primary - edges;
    renderer.upload(data);
    geometryDirty = false;
}

void GLWidget::paintGL() {
    const QColor background = qApp->property("viewportColor").value<QColor>();
    const QColor clear = background.isValid() ? background : QColor(Qt::black);
    glClearColor(clear.redF(), clear.greenF(), clear.blueF(), 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!renderer.ready()) return;
    if (geometryDirty) uploadGeometry();

    glEnable(GL_DEPTH_TEST);
    const auto modelView = view();
    const auto mvp = projection() * modelView;
    const bool lightBackground = clear.lightnessF() > 0.5;
    const QColor foreground = lightBackground ? Qt::black : Qt::white;
    const QColor solid = lightBackground ? QColor(78, 89, 103) : QColor(214, 214, 214);
    if (!faceIndices.empty()) {
        if (edges) {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(1, 1);
        }
        renderer.draw(GL_TRIANGLES, 0, primary, mvp, modelView, solid, true);
        if (edges) {
            glDisable(GL_POLYGON_OFFSET_FILL);
            renderer.draw(GL_LINES, primary, edges, mvp, modelView, QColor(23, 43, 54));
        }
    } else {
        const int lineCount = primary - primary % 2;
        renderer.draw(GL_LINES, 0, lineCount, mvp, modelView, foreground);
        renderer.draw(GL_POINTS, lineCount, primary - lineCount, mvp, modelView, foreground);
        renderer.draw(GL_POINTS, primary, controls, mvp, modelView, Qt::cyan, false, 10 * devicePixelRatioF());
    }
}
