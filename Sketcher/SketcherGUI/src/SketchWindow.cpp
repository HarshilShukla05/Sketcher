#include "SketchWindow.h"
#include "SketchGLWidget.h"
#include "GLWidget.h"
#include "ExtrudeUtils.h"
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QGridLayout>
#include "LocalFileDialog.h"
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
        auto* dialog = new QInputDialog(this);
        dialog->setWindowTitle(tr("Extrusion Depth"));
        dialog->setLabelText(tr("Enter depth:"));
        dialog->setInputMode(QInputDialog::DoubleInput);
        dialog->setDoubleRange(0.1, 1000.0);
        dialog->setDoubleDecimals(1);
        dialog->setDoubleValue(10.0);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(dialog, &QInputDialog::doubleValueSelected, this, [this, outline](double depth) {
            SketchOutline points;
            for (const auto& p : outline) points.emplace_back(p.x(), p.y());
            auto [vertices, faces] = ExtrudeUtils::extrudePolygon(points, depth);
            if (faces.empty()) {
                statusBar()->showMessage(tr("The outline could not be triangulated."));
                return;
            }
            emit extruded(vertices, faces);
        });
        dialog->open();
    });
    connect(bezierBtn, &QPushButton::clicked, sketchGLWidget, &SketchGLWidget::toggleBezierMode);
    connect(triIntersectBtn, &QPushButton::clicked, this, &SketchWindow::onTriangleIntersection);
    connect(stlIntersectBtn, &QPushButton::clicked, this, &SketchWindow::onStlIntersection);

#ifdef Q_OS_WASM
    // Keep the sketch and all controls inside a narrow embedded frame.
    auto* buttons = new QGridLayout;
    const QList<QPushButton*> tools{newBtn, finishShapeBtn, unionBtn, intersectBtn, subtractBtn,
        clearResultBtn, extrudeBtn, bezierBtn, triIntersectBtn, stlIntersectBtn};
    auto* robotGuide = new QPushButton(tr("Robot guide"), this);
    robotGuide->setCheckable(true);
    connect(robotGuide, &QPushButton::toggled, sketchGLWidget, &SketchGLWidget::setRobotGuide);
    buttons->addWidget(robotGuide, 3, 1, 1, 2);
    triIntersectBtn->setText(tr("Triangle test"));
    stlIntersectBtn->setText(tr("STL pair"));
    for (int i = 0; i < tools.size(); ++i)
        buttons->addWidget(tools[i], i / 3, i % 3);
#else
    auto* buttons = new QHBoxLayout;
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
#endif

    QVBoxLayout* layout = new QVBoxLayout;
    layout->addWidget(sketchGLWidget);
    layout->addLayout(buttons);

    QWidget* centralWidget = new QWidget(this);
    centralWidget->setLayout(layout);
    setCentralWidget(centralWidget);

    bezierBtn->setCheckable(true);
    connect(newBtn, &QPushButton::clicked, this, [this, bezierBtn]() {
        auto* dialog = new QMessageBox(QMessageBox::Question, tr("New Sketch"),
            tr("Clear the current sketch and start again?"), QMessageBox::Yes | QMessageBox::No, this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(dialog, &QDialog::finished, this, [this, bezierBtn](int result) {
            if (result != QMessageBox::Yes) return;
            sketchGLWidget->resetSketch();
            bezierBtn->setChecked(false);
            firstStl.reset();
            statusBar()->showMessage(tr("Click to place corners, then Finish Shape."));
        });
        dialog->open();
    });
    statusBar()->showMessage(tr("Click to place corners, then Finish Shape. Draw two outlines for a Boolean operation."));
    setWindowTitle("2D Sketch Editor");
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
    auto* dialog = new QInputDialog(this);
    dialog->setWindowTitle(tr("Subtraction Operation"));
    dialog->setLabelText(tr("Choose operation:"));
    dialog->setComboBoxItems({"A - B", "B - A"});
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QInputDialog::textValueSelected, this, [this](const QString& choice) {
        sketchGLWidget->applySubtraction(choice == "A - B");
        statusBar()->showMessage(tr("Subtraction %1   |   Contours %2")
            .arg(choice).arg(sketchGLWidget->contourCount()));
    });
    dialog->open();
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
    LocalFileDialog::openMesh(this, tr("Select First STL File"), "STL Files (*.stl)",
        [this](LocalFileDialog::Mesh first, const QString&) {
            if (first.second.empty()) {
                statusBar()->showMessage(tr("The first STL has no readable faces."));
                return;
            }
#ifdef Q_OS_WASM
            // A second button click gives the browser a fresh user gesture for its picker.
            if (firstStl) {
                auto mesh = std::move(*firstStl);
                firstStl.reset();
                checkStlPair(std::move(mesh), std::move(first));
                return;
            }
            firstStl = std::move(first);
            statusBar()->showMessage(tr("First STL loaded. Click STL pair to choose the second."));
#else
            LocalFileDialog::openMesh(this, tr("Select Second STL File"), "STL Files (*.stl)",
                [this, first = std::move(first)](auto second, const QString&) mutable {
                    checkStlPair(std::move(first), std::move(second));
                });
#endif
        });
}

void SketchWindow::checkStlPair(LocalFileDialog::Mesh first, LocalFileDialog::Mesh second) {
    if (second.second.empty()) {
        statusBar()->showMessage(tr("The second STL has no readable faces."));
        return;
    }
    if (first.second.size() > 500000 / second.second.size()) {
        auto* dialog = new QMessageBox(QMessageBox::Question, tr("Large mesh pair"),
            tr("Testing these triangle pairs can take a long time. Continue?"),
            QMessageBox::Yes | QMessageBox::No, this);
        dialog->setDefaultButton(QMessageBox::No);
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        connect(dialog, &QDialog::finished, this,
                [this, first = std::move(first), second = std::move(second)](int result) {
            if (result == QMessageBox::Yes) intersectStlPair(first, second);
        });
        dialog->open();
    } else {
        intersectStlPair(first, second);
    }
}

void SketchWindow::intersectStlPair(const LocalFileDialog::Mesh& meshA, const LocalFileDialog::Mesh& meshB) {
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
}
