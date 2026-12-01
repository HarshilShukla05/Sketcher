#include <QApplication>
#include <QColor>
#include <QSurfaceFormat>
#include "mainwindow.h"

#ifdef Q_OS_WASM
#include <emscripten.h>
#include <QAbstractButton>
#include <QComboBox>
#include <QDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QStatusBar>
#include "GLWidget.h"
#include "SketchGLWidget.h"

EM_JS(void, reportTestState, (const char* json), {
    if (new URLSearchParams(location.search).has('test'))
        window.__sketcherState = JSON.parse(UTF8ToString(json));
});

extern "C" EMSCRIPTEN_KEEPALIVE void sketcherTestState() {
    QJsonArray widgets;
    for (const auto* widget : QApplication::allWidgets()) {
        if (!widget->isVisible()) continue;
        QString label;
        if (auto* button = qobject_cast<const QAbstractButton*>(widget)) label = button->text();
        else if (auto* box = qobject_cast<const QComboBox*>(widget)) label = box->currentText();
        else if (qobject_cast<const QLineEdit*>(widget)) label = QStringLiteral("Input");
        else if (qobject_cast<const SketchGLWidget*>(widget)) label = QStringLiteral("Sketch canvas");
        else if (qobject_cast<const GLWidget*>(widget)) label = QStringLiteral("3D viewport");
        else continue;
        const auto pos = widget->mapToGlobal(QPoint{});
        widgets.append(QJsonObject{{"label", label}, {"x", pos.x()}, {"y", pos.y()},
            {"width", widget->width()}, {"height", widget->height()}});
    }
    int contours = 0, triangles = 0, outlines = 0;
    QString status;
    for (const auto* window : QApplication::topLevelWidgets()) {
        if (auto* sketch = window->findChild<SketchGLWidget*>()) {
            contours = sketch->contourCount();
            outlines = sketch->finishedOutlines();
        }
        if (auto* view = window->findChild<GLWidget*>()) {
            triangles = int(view->faces().size());
            status = window->findChild<QStatusBar*>()->currentMessage();
        }
    }
    const auto json = QJsonDocument(QJsonObject{{"widgets", widgets},
        {"contours", contours}, {"triangles", triangles}, {"outlines", outlines}, {"status", status}}).toJson(QJsonDocument::Compact);
    reportTestState(json.constData());
}

EM_JS(void, notifyPageEscape, (), {
    parent.postMessage({ type: 'sketcher-escape' }, location.origin);
});

EM_JS(void, noteViewFrame, (), {
    if (window.sketcherFirstFrame === undefined) window.sketcherFirstFrame = performance.now();
    window.sketcherFrameCount = (window.sketcherFrameCount || 0) + 1;
});
EM_JS(int, useTestHooks, (), {
    return Number(new URLSearchParams(location.search).has('test'));
});

extern "C" EMSCRIPTEN_KEEPALIVE int sketcherEscape() {
    if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) return 0;
    notifyPageEscape();
    return 1;
}

static void applyTheme(QApplication& app) {
    const auto args = app.arguments();
    if (args.size() != 4) return;
    const QColor background(args[1]), foreground(args[2]), border(args[3]);
    if (!background.isValid() || !foreground.isValid() || !border.isValid()) return;
    app.setProperty("viewportColor", background);
    app.setStyleSheet(QString(
        "QMainWindow, QDialog { background: %1; color: %2; }"
        "QLabel, QStatusBar, QCheckBox, QComboBox, QPushButton, QLineEdit, QDoubleSpinBox, QSpinBox { color: %2; }"
        "QComboBox, QPushButton, QLineEdit, QDoubleSpinBox, QSpinBox { background-color: %1; border: 1px solid %3; padding: 3px; }"
        "QComboBox QAbstractItemView { background: %1; color: %2; selection-background-color: %3; }"
        "QPushButton:hover, QLineEdit:focus, QComboBox:focus { border-color: %2; }"
    ).arg(background.name(), foreground.name(), border.name()));
}
#endif

int main(int argc, char *argv[]) {
    QSurfaceFormat format;
#ifdef Q_OS_WASM
    format.setRenderableType(QSurfaceFormat::OpenGLES);
    format.setVersion(3, 0);
#else
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
#endif
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    MainWindow mainWindow;
#ifdef Q_OS_WASM
    applyTheme(app);
    if (useTestHooks()) {
        if (auto* view = mainWindow.findChild<GLWidget*>())
            QObject::connect(view, &QOpenGLWidget::frameSwapped, &mainWindow, [] { noteViewFrame(); });
    }
    mainWindow.showMaximized();
#else
    mainWindow.show();
#endif
    return app.exec();
}
