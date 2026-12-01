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
#include <QGridLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QInputDialog>
#include <QCheckBox>
#include "LocalFileDialog.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    setCentralWidget(ui->centralwidget);
    glWidget = new GLWidget(this);
    ui->openGLContainer->setLayout(new QVBoxLayout);
    ui->openGLContainer->layout()->addWidget(glWidget);

    auto* edges = new QCheckBox(tr("Triangle edges"), this);
    ui->bottomButtonLayout->addWidget(edges);
    connect(edges, &QCheckBox::toggled, glWidget, &GLWidget::setMeshEdgesVisible);

#ifdef Q_OS_WASM
    auto* tools = new QGridLayout;
    delete ui->bottomButtonLayout;
    ui->verticalLayout->addLayout(tools);
    tools->addWidget(ui->loadFileButton, 0, 0);
    tools->addWidget(ui->saveFileButton, 0, 1);
    tools->addWidget(ui->transformButton, 0, 2);
    tools->addWidget(ui->openSketchWindowButton, 1, 0, 1, 2);
    tools->addWidget(edges, 1, 2);
#endif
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

    if (ui->shapeComboBox->currentIndex() == 0) return;
    auto* dialog = new ShapeInputDialog(shape, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, shape, dialog] {
        const auto values = dialog->getInputs();
        if (shape == "Cuboid") {
            Cuboid cuboid(values["Length"], values["Width"], values["Height"]);
            glWidget->setShapeVertices(cuboid.getEdgeLines());
        } else if (shape == "Cylinder") {
            Cylinder cylinder(values["Radius"], values["Height"], int(values["Resolution"]));
            glWidget->setShapeVertices(cylinder.getEdgeLines());
        } else if (shape == "Sphere") {
            Sphere sphere(values["Radius"], int(values["Segments"]));
            glWidget->setShapeVertices(sphere.getEdgeLines());
        } else if (shape == "Bezier") {
            auto bezier = std::make_unique<Bezier>();
            for (const auto& p : dialog->getBezierControlPoints())
                bezier->addControlPoint(p[0], p[1], p[2]);
            bezier->setInterpolationPoints(dialog->getInterpolationPoints());
            glWidget->setBezierShape(std::move(bezier));
        } else if (shape == "Polygon") {
            Polygon polygon{int(values["Number of Sides"]), values["Radius"]};
            glWidget->setShapeVertices(polygon.getEdgeLines());
        } else if (shape == "3DLine") {
            Line3D line;
            line.setPoints(values["X1"], values["Y1"], values["Z1"],
                           values["X2"], values["Y2"], values["Z2"]);
            glWidget->setShapeVertices(line.getEdgeLines());
        } else if (shape == "Polyline") {
            Polyline polyline;
            for (const auto& point : dialog->getPolylinePoints())
                polyline.addPoint(point[0], point[1], point[2]);
            glWidget->setShapeVertices(polyline.getEdgeLines());
        }
    });
    dialog->open();
}

void MainWindow::on_transformButton_clicked() {
    auto* dialog = new TransformDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QDialog::accepted, this, [this, dialog] {
        const bool move = dialog->isTranslateChecked();
        const bool turn = dialog->isRotateChecked();
        const bool scale = dialog->isScaleChecked();
        glWidget->transform(move ? dialog->dx() : 0, move ? dialog->dy() : 0, move ? dialog->dz() : 0,
                            turn ? dialog->angle() : 0, dialog->axis(),
                            scale ? dialog->sx() : 1, scale ? dialog->sy() : 1, scale ? dialog->sz() : 1);
    });
    dialog->open();
}

void MainWindow::on_loadFileButton_clicked() {
    LocalFileDialog::openMesh(this, tr("Open File"), "3D Files (*.obj *.stl)",
        [this](auto result, const QString& name) {
            if (result.first.empty()) {
                ui->statusbar->showMessage(tr("No readable geometry in this file."));
                return;
            }
            showMesh(result, name);
        });
}

void MainWindow::showMesh(const LocalFileDialog::Mesh& mesh, const QString& name) {
    glWidget->setShapeData(mesh.first, mesh.second);
    ui->shapeComboBox->setCurrentIndex(0);
    ui->statusbar->showMessage(tr("%1   |   %2 vertices   ·   %3 triangles")
        .arg(name).arg(mesh.first.size()).arg(mesh.second.size()));
}

void MainWindow::on_saveFileButton_clicked() {
    LocalFileDialog::saveMesh(this, glWidget->getShapeVertices(), glWidget->faces(),
        [this](const QString& name, bool success) {
            ui->statusbar->showMessage(success ? tr("Saved %1").arg(name)
                : tr("Could not save geometry in this format."));
        });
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
#ifdef Q_OS_WASM
    sketchWindow->showMaximized();
#else
    sketchWindow->show();
#endif
    sketchWindow->raise();
    sketchWindow->activateWindow();
}
