#pragma once

#include <QMainWindow>
#include <vector>
#include "SketchWindow.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class GLWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    
private slots:
    void onShapeSelected(const QString &shape);
    void on_transformButton_clicked();
    void applyTransformations(const std::vector<std::vector<double>> &verts);
    void on_loadFileButton_clicked();
    void on_saveFileButton_clicked();
    void on_openSketchWindowButton_clicked();
private:
    Ui::MainWindow *ui;
    GLWidget *glWidget;
    SketchWindow* sketchWindow;
};
