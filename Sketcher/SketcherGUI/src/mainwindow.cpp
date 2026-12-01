#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "GLWidget.h"
#include "ShapeInputDialog.h"
#include "cuboid.h"
#include "cylinder.h"
#include "sphere.h"
#include "bezier.h"
#include "polygon.h"
#include "line3D.h"
#include "polyline.h"
#include "TransformDialogue.h"
#include "plot_utils.h"
#include "FileConverter.h"
#include "SketchWindow.h"


#include <QVBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    setCentralWidget(ui->centralwidget);
    glWidget = new GLWidget(this);
    ui->openGLContainer->setLayout(new QVBoxLayout);
    ui->openGLContainer->layout()->addWidget(glWidget);

    connect(ui->shapeComboBox, &QComboBox::textActivated,
        this, &MainWindow::onShapeSelected);

    sketchWindow = nullptr; // Initialize the pointer
}

MainWindow::~MainWindow() {
    delete ui;
}

void MainWindow::onShapeSelected(const QString &shape) {
    ui->statusbar->clearMessage();
    qDebug() << "Selected shape:" << shape;

    if (shape == "Cuboid") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            QMap<QString, double> values = dialog.getInputs();
            double length = values["Length"];
            double width = values["Width"];
            double height = values["Height"];

            Cuboid cuboid(length, width, height);
            glWidget->setShapeVertices(cuboid.getEdgeLines());
        }
    } else if (shape == "Cylinder") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            QMap<QString, double> values = dialog.getInputs();
            double radius = values["Radius"];
            double height = values["Height"];
            int resolution = static_cast<int>(values["Resolution"]);

            Cylinder cylinder(radius, height, resolution);
            glWidget->setShapeVertices(cylinder.getEdgeLines());
        }
    }
    else if (shape == "Sphere") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            QMap<QString, double> values = dialog.getInputs();
            double radius = values["Radius"];
            int segments = static_cast<int>(values["Segments"]);

            Sphere sphere(radius, segments);
            glWidget->setShapeVertices(sphere.getEdgeLines());
        }
    }
    else if (shape == "Bezier") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            auto bezier = std::make_unique<Bezier>();
            for (const auto& p : dialog.getBezierControlPoints())
                bezier->addControlPoint(p[0], p[1], p[2]);
            bezier->setInterpolationPoints(dialog.getInterpolationPoints());
            glWidget->setBezierShape(std::move(bezier));
        }
    } 
    else if (shape == "Polygon") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            int numSides = dialog.getInputs()["Number of Sides"];  // Get number of sides
            double radius = dialog.getInputs()["Radius"];  // Get radius for the polygon
    
            Polygon polygon(numSides, radius); 
            glWidget->setShapeVertices(polygon.getEdgeLines());  
        }
    }
    else if (shape == "3DLine") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            QMap<QString, double> values = dialog.getInputs();
            double x1 = values["X1"];
            double y1 = values["Y1"];
            double z1 = values["Z1"];
            double x2 = values["X2"];
            double y2 = values["Y2"];
            double z2 = values["Z2"];

            Line3D line;
            line.setPoints(x1, y1, z1, x2, y2, z2);
            glWidget->setShapeVertices(line.getEdgeLines());
        }
    }
    else if (shape == "Polyline") {
        ShapeInputDialog dialog(shape, this);
        if (dialog.exec() == QDialog::Accepted) {
            QVector<QVector<double>> points = dialog.getPolylinePoints();

            Polyline polyline;
            for (const auto &point : points) {
                polyline.addPoint(point[0], point[1], point[2]);
            }

            glWidget->setShapeVertices(polyline.getEdgeLines()); // Corrected type
        }
    }
    glWidget->update();
}

void MainWindow::on_transformButton_clicked() {
    TransformDialog dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        const bool move = dialog.isTranslateChecked();
        const bool turn = dialog.isRotateChecked();
        const bool scale = dialog.isScaleChecked();
        glWidget->transform(move ? dialog.dx() : 0, move ? dialog.dy() : 0, move ? dialog.dz() : 0,
                            turn ? dialog.angle() : 0, dialog.axis(),
                            scale ? dialog.sx() : 1, scale ? dialog.sy() : 1, scale ? dialog.sz() : 1);
    }
}

void MainWindow::on_loadFileButton_clicked() {
    QString filePath = QFileDialog::getOpenFileName(this, "Open File", "", "3D Files (*.obj *.stl)");
    if (!filePath.isEmpty()) {
        FileConverter converter;
        auto result = converter.load(filePath.toStdString());
        const auto& vertices = result.first;
        const auto& faces = result.second;

        if (!vertices.empty()) {
            glWidget->setShapeData(vertices, faces);
            ui->shapeComboBox->setCurrentIndex(0);
            ui->statusbar->showMessage(tr("%1   |   %2 vertices   ·   %3 triangles")
                .arg(QFileInfo(filePath).fileName()).arg(vertices.size()).arg(faces.size()));
        } else {
            QMessageBox::warning(this, tr("Open File"), tr("No readable geometry in this file."));
        }
    }
}

void MainWindow::on_saveFileButton_clicked() {
    const QString filters = glWidget->faces().empty() ? "Wavefront OBJ (*.obj)"
                                                      : "Wavefront OBJ (*.obj);;ASCII STL (*.stl)";
    QString filter;
    QString filePath = QFileDialog::getSaveFileName(this, "Save File", "", filters, &filter);
    if (!filePath.isEmpty() && QFileInfo(filePath).suffix().isEmpty())
        filePath += filter.contains("*.stl") ? ".stl" : ".obj";
    if (!filePath.isEmpty()) {
        FileConverter converter;
        std::vector<std::vector<double>> vertices = glWidget->getShapeVertices();  // Get current shape
        if (converter.save(vertices, filePath.toStdString(), glWidget->faces()))
            ui->statusbar->showMessage(tr("Saved %1").arg(QFileInfo(filePath).fileName()));
        else
            QMessageBox::warning(this, tr("Save File"), tr("Could not save geometry in this format."));
    }
}


void MainWindow::applyTransformations(const std::vector<std::vector<double>> &verts) {
    glWidget->setShapeVertices(verts);
    glWidget->update();
}


void MainWindow::on_openSketchWindowButton_clicked() {
    if (!sketchWindow) {
        sketchWindow = new SketchWindow(this);
        connect(sketchWindow, &SketchWindow::extruded, this, [this](const auto& vertices, const auto& faces) {
            glWidget->setShapeData(vertices, faces);
            ui->shapeComboBox->setCurrentIndex(0);
            ui->statusbar->showMessage(tr("Extruded sketch   |   %1 vertices   ·   %2 triangles")
                .arg(vertices.size()).arg(faces.size()));
            sketchWindow->hide();
            raise();
            activateWindow();
        });
    }
    sketchWindow->show();
    sketchWindow->raise();
    sketchWindow->activateWindow();
}
