#ifndef SKETCHWINDOW_H
#define SKETCHWINDOW_H

#include <QMainWindow>
#include <array>
#include <vector>
#include <optional>
#include "LocalFileDialog.h"

class SketchGLWidget;

class SketchWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit SketchWindow(QWidget* parent = nullptr);
    void onStlIntersection(); // Move this line here from private section

signals:
    void extruded(const std::vector<std::vector<double>>& vertices,
                  const std::vector<std::array<int,3>>& faces);

private slots:
    void onFinishShape();
    void onUnion();
    void onIntersection();
    void onSubtraction();
    void onTriangleIntersection();

private:
    SketchGLWidget* sketchGLWidget; // Corrected variable name
    std::optional<LocalFileDialog::Mesh> firstStl;
    void checkStlPair(LocalFileDialog::Mesh first, LocalFileDialog::Mesh second);
    void intersectStlPair(const LocalFileDialog::Mesh& first, const LocalFileDialog::Mesh& second);
};

#endif // SKETCHWINDOW_H
