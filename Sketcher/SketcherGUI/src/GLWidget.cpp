#ifdef _WIN32
#include <windows.h>   
#endif

#include "GLWidget.h"
#include <QDebug>
#include <algorithm>
#include <cmath>
#include "plot_utils.h"
#include <GL/gl.h>
#include <GL/glu.h>


GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent) {}

void GLWidget::initializeGL() {
    initializeOpenGLFunctions();
    glClearColor(0.055f, 0.075f, 0.10f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    qDebug() << "OpenGL initialized";
}

void GLWidget::setShapeVertices(const std::vector<std::vector<double>> &verts) {
    vertices = verts;
    faceIndices.clear(); // Clear face indices for normal shapes
    bezierShape.reset();
    fitView();
    update();
}

void GLWidget::setShapeData(const std::vector<std::vector<double>> &verts, const std::vector<std::array<int, 3>> &faces) {
    vertices = verts;
    faceIndices = faces;
    bezierShape.reset();
    fitView();
    update();
}

std::vector<std::vector<double>> GLWidget::getShapeVertices() const {
    return vertices;
}

void GLWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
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
    } else {
        apply(vertices);
    }
    update();
}

QVector3D GLWidget::worldToScreen(const std::vector<double>& worldPt) {
    GLint viewport[4];
    GLdouble modelview[16], projection[16];
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
    glGetIntegerv(GL_VIEWPORT, viewport);

    GLdouble wx, wy, wz;
    gluProject(worldPt[0], worldPt[1], worldPt[2],
               modelview, projection, viewport,
               &wx, &wy, &wz);

    // Qt uses Y axis going down, OpenGL uses up, so invert Y
    return QVector3D(wx, viewport[3] - wy, wz);
}


void GLWidget::mousePressEvent(QMouseEvent *event) {
    lastMousePosition = event->pos();

    if (bezierShape) {
        lastMousePos = event->pos(); // Needed for drag delta
        makeCurrent(); // Ensure OpenGL context is active

        float minDist = 0.05f; // Selection threshold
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
}


// Paint GL
void GLWidget::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(50.0, double(width()) / std::max(1, height()), sceneRadius * 0.01, sceneRadius * 150);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Apply transformations (zoom, translation to center, rotation)
    glTranslatef(0.0f, 0.0f, zoom); // Apply zoom first
    glRotatef(rotationX, 1.0f, 0.0f, 0.0f); // Apply rotation around X-axis
    glRotatef(rotationY, 0.0f, 1.0f, 0.0f); // Apply rotation around Y-axis
    glTranslatef(-center.x(), -center.y(), -center.z()); // Translate to center after rotation

    if (!faceIndices.empty()) {
        // Render using face indices (for OBJ/STL files)
        glPushMatrix();
        glLoadIdentity();
        const GLfloat light[] = {-0.4f, 0.8f, 1.f, 0.f};
        glLightfv(GL_LIGHT0, GL_POSITION, light);
        glPopMatrix();
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glEnable(GL_COLOR_MATERIAL);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
        glColor3f(0.53f, 0.78f, 0.86f);
        glBegin(GL_TRIANGLES);
        for (const auto& face : faceIndices) {
            const auto point = [&](int idx) {
                const auto& v = vertices[idx];
                return QVector3D(v[0], v[1], v[2]);
            };
            const auto n = QVector3D::normal(point(face[1]) - point(face[0]), point(face[2]) - point(face[0]));
            glNormal3f(n.x(), n.y(), n.z());
            for (int i = 0; i < 3; ++i) {
                const auto& vertex = vertices[face[i]];
                glVertex3d(vertex[0], vertex[1], vertex[2]);
            }
        }
        glEnd();
        glDisable(GL_LIGHTING);
        glDisable(GL_COLOR_MATERIAL);
    } else {
        glColor3f(0.75f, 0.93f, 0.99f);
        // Render as lines or points (for shapes without triangles)
        glBegin(GL_LINES);
        for (size_t i = 0; i + 1 < vertices.size(); i += 2) {
            glVertex3d(vertices[i][0], vertices[i][1], vertices[i][2]);
            glVertex3d(vertices[i + 1][0], vertices[i + 1][1], vertices[i + 1][2]);
        }
        glEnd();

        // If vertices are not paired, render remaining points
        glBegin(GL_POINTS);
        if (vertices.size() % 2 != 0) {
            const auto& vertex = vertices.back();
            glVertex3d(vertex[0], vertex[1], vertex[2]);
        }
        glEnd();

        if (bezierShape) {
            glColor3f(0.0f, 1.0f, 1.0f); 
            glPointSize(10.0f);
            glBegin(GL_POINTS);
            for (const auto& pt : bezierShape->getControlPoints()) {
                glVertex3f(pt[0], pt[1], pt[2]);
            }
            glEnd();
        }    
    }
}
