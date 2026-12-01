#include "SketchWindow.h"
#include "SketchGLWidget.h"
#include "GLWidget.h"
#include "ExtrudeUtils.h"
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QStatusBar>
#include "FileConverter.h"
#include "TriangleIntersection.h"

SketchWindow::SketchWindow(QWidget* parent)
    : QMainWindow(parent) { // Corrected base class
    sketchGLWidget = new SketchGLWidget(this); // Corrected variable name

    QPushButton* newBtn = new QPushButton("New Sketch");
    QPushButton* finishShapeBtn = new QPushButton("Finish Shape");
    QPushButton* unionBtn = new QPushButton("Union");
    QPushButton* intersectBtn = new QPushButton("Intersection");
    QPushButton* subtractBtn = new QPushButton("Subtraction");
    QPushButton* clearResultBtn = new QPushButton("Clear Result");
    QPushButton* extrudeBtn = new QPushButton("Extrude");
    QPushButton* bezierBtn = new QPushButton("Bezier Mode");
    QPushButton* triIntersectBtn = new QPushButton("Triangle-Triangle Intersection");
    QPushButton* stlIntersectBtn = new QPushButton("STL Intersection");

    connect(finishShapeBtn, &QPushButton::clicked, this, &SketchWindow::onFinishShape);
    connect(unionBtn, &QPushButton::clicked, this, &SketchWindow::onUnion);
    connect(intersectBtn, &QPushButton::clicked, this, &SketchWindow::onIntersection);
    connect(subtractBtn, &QPushButton::clicked, this, &SketchWindow::onSubtraction);
    connect(clearResultBtn, &QPushButton::clicked, this, [this]() {
        sketchGLWidget->clearResult();
        statusBar()->showMessage(tr("Result cleared"));
    });
    connect(extrudeBtn, &QPushButton::clicked, this, [this]() {
        auto outline = sketchGLWidget->getSelectedPolygon();
        if (outline.size() < 3) {
            statusBar()->showMessage(tr("Select a single filled contour to extrude."));
            return;
        }
        bool ok;
        float depth = QInputDialog::getDouble(this, "Extrusion Depth", "Enter depth:", 10.0, 0.1, 1000.0, 1, &ok);
        if (ok) {
            SketchOutline points;
            for (const auto& p : outline) points.emplace_back(p.x(), p.y());
            auto [vertices, faces] = ExtrudeUtils::extrudePolygon(points, depth);
            if (faces.empty()) {
                statusBar()->showMessage(tr("The outline could not be triangulated."));
                return;
            }
            emit extruded(vertices, faces);
        }
    });
    connect(bezierBtn, &QPushButton::clicked, sketchGLWidget, &SketchGLWidget::toggleBezierMode);
    connect(triIntersectBtn, &QPushButton::clicked, this, &SketchWindow::onTriangleIntersection);
    connect(stlIntersectBtn, &QPushButton::clicked, this, &SketchWindow::onStlIntersection);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(newBtn);
    buttons->addWidget(finishShapeBtn);
    buttons->addWidget(unionBtn);
    buttons->addWidget(intersectBtn);
    buttons->addWidget(subtractBtn);
    buttons->addWidget(clearResultBtn);
    buttons->addWidget(extrudeBtn);
    buttons->addWidget(bezierBtn); 
    buttons->addWidget(triIntersectBtn);
    buttons->addWidget(stlIntersectBtn);

    QVBoxLayout* layout = new QVBoxLayout;
    layout->addWidget(sketchGLWidget);
    layout->addLayout(buttons);

    QWidget* centralWidget = new QWidget(this);
    centralWidget->setLayout(layout);
    setCentralWidget(centralWidget);

    bezierBtn->setCheckable(true);
    connect(newBtn, &QPushButton::clicked, this, [this, bezierBtn]() {
        if (QMessageBox::question(this, tr("New Sketch"), tr("Clear the current sketch and start again?")) != QMessageBox::Yes) return;
        sketchGLWidget->resetSketch();
        bezierBtn->setChecked(false);
        statusBar()->showMessage(tr("Click to place corners, then Finish Shape."));
    });
    statusBar()->showMessage(tr("Click to place corners, then Finish Shape. Draw two outlines for a Boolean operation."));
    setWindowTitle("Sketcher — 2D Sketch Editor");
    resize(800, 600);
}

void SketchWindow::onFinishShape() {
    sketchGLWidget->finishCurrentShape();
    statusBar()->showMessage(tr("%1 closed outlines").arg(sketchGLWidget->getPolygons().size()));
}
void SketchWindow::onUnion() {
    sketchGLWidget->applyUnion();
    statusBar()->showMessage(tr("Union   |   Contours  %1").arg(sketchGLWidget->contourCount()));
}
// void SketchWindow::onIntersection() { sketchGLWidget->applyIntersection(); }

void SketchWindow::onIntersection() {
    if (sketchGLWidget->isBezierModeActive()) {
        sketchGLWidget->findBezierIntersections();
        statusBar()->showMessage(tr("Bézier intersections   |   Hover over a crossing to inspect it."));
    } else {
        sketchGLWidget->applyIntersection();
        statusBar()->showMessage(tr("Intersection   |   Contours  %1").arg(sketchGLWidget->contourCount()));
    }
}

void SketchWindow::onSubtraction() {
    QStringList options = { "A - B", "B - A" };
    bool ok;
    QString choice = QInputDialog::getItem(this, "Subtraction Operation", 
                                           "Choose operation:", options, 0, false, &ok);
    if (ok && !choice.isEmpty()) {
        if (choice == "A - B") {
            sketchGLWidget->applySubtraction(true);  // A - B
        } else if (choice == "B - A") {
            sketchGLWidget->applySubtraction(false); // B - A
        }
        statusBar()->showMessage(tr("Subtraction %1   |   Contours  %2").arg(choice).arg(sketchGLWidget->contourCount()));
    }
}

void SketchWindow::onTriangleIntersection() {
    auto polys = sketchGLWidget->getPolygons();  
    if (polys.size() < 2 || polys[0].size() != 3 || polys[1].size() != 3) {
        qDebug() << "Please draw exactly two triangles.";
        return;
    }

    // Both editor triangles lie on the sketch plane.
    sketchGLWidget->applyIntersection();
    statusBar()->showMessage(tr("Triangle–triangle intersection   |   Contours  %1").arg(sketchGLWidget->contourCount()));
}

void SketchWindow::onStlIntersection() {
    loadStlFilesAndIntersect();
}

void SketchWindow::loadStlFilesAndIntersect() {
    stlFileA = QFileDialog::getOpenFileName(this, "Select First STL File", "", "STL Files (*.stl)");
    if (stlFileA.isEmpty()) return;
    stlFileB = QFileDialog::getOpenFileName(this, "Select Second STL File", "", "STL Files (*.stl)");
    if (stlFileB.isEmpty()) return;

    FileConverter converter;
    auto meshA = converter.load(stlFileA.toStdString());
    auto meshB = converter.load(stlFileB.toStdString());

    qDebug() << "STL A vertices:" << meshA.first.size() << "faces:" << meshA.second.size();
    qDebug() << "STL B vertices:" << meshB.first.size() << "faces:" << meshB.second.size();

    if (meshA.first.empty() || meshA.second.empty()) {
        QMessageBox::warning(this, "Error", "Failed to load first STL file or it contains no faces.");
        sketchGLWidget->setStlMeshes({}, {}, {}, {});
        sketchGLWidget->setIntersectionSegments({});
        sketchGLWidget->update();
        return;
    }
    if (meshB.first.empty() || meshB.second.empty()) {
        QMessageBox::warning(this, "Error", "Failed to load second STL file or it contains no faces.");
        sketchGLWidget->setStlMeshes({}, {}, {}, {});
        sketchGLWidget->setIntersectionSegments({});
        sketchGLWidget->update();
        return;
    }

    // Warn if mesh is large
    if (meshA.second.size() * meshB.second.size() > 500000) {
        if (QMessageBox::question(this, tr("Large mesh pair"), tr("Testing these triangle pairs can take a long time. Continue?"),
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    }

    std::vector<std::vector<double>> intersectionSegments;
    for (const auto& fa : meshA.second) {
        if (fa[0] >= meshA.first.size() || fa[1] >= meshA.first.size() || fa[2] >= meshA.first.size())
            continue;
        Triangle triA;
        triA.v0 = QVector3D(meshA.first[fa[0]][0], meshA.first[fa[0]][1], meshA.first[fa[0]][2]);
        triA.v1 = QVector3D(meshA.first[fa[1]][0], meshA.first[fa[1]][1], meshA.first[fa[1]][2]);
        triA.v2 = QVector3D(meshA.first[fa[2]][0], meshA.first[fa[2]][1], meshA.first[fa[2]][2]);
        for (const auto& fb : meshB.second) {
            if (fb[0] >= meshB.first.size() || fb[1] >= meshB.first.size() || fb[2] >= meshB.first.size())
                continue;
            Triangle triB;
            triB.v0 = QVector3D(meshB.first[fb[0]][0], meshB.first[fb[0]][1], meshB.first[fb[0]][2]);
            triB.v1 = QVector3D(meshB.first[fb[1]][0], meshB.first[fb[1]][1], meshB.first[fb[1]][2]);
            triB.v2 = QVector3D(meshB.first[fb[2]][0], meshB.first[fb[2]][1], meshB.first[fb[2]][2]);
            std::vector<QVector3D> intersections;
            if (triangleIntersectsTriangle(triA, triB, intersections) && !intersections.empty()) {
                const auto& a = intersections.front();
                const auto& b = intersections.back();
                intersectionSegments.push_back({a.x(), a.y(), a.z(), b.x(), b.y(), b.z()});
            }
        }
    }

    sketchGLWidget->setStlMeshes(meshA.first, meshA.second, meshB.first, meshB.second);
    sketchGLWidget->setIntersectionSegments(intersectionSegments);
    sketchGLWidget->update();

    statusBar()->showMessage(tr("STL intersection   |   Intersecting triangle pairs  %1").arg(intersectionSegments.size()));
    if (intersectionSegments.empty()) {
        QMessageBox::information(this, "STL Intersection", "No intersections found between the selected STL files.");
    }
}
