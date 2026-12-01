#ifndef SKETCHWINDOW_H
#define SKETCHWINDOW_H

#include <QMainWindow>
#include <array>
#include <vector>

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
    QString stlFileA, stlFileB; // Store STL file paths
    void loadStlFilesAndIntersect(); // Helper
};

#endif // SKETCHWINDOW_H
