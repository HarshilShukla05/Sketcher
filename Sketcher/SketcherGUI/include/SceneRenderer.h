#pragma once

#include <QColor>
#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <memory>
#include <vector>

struct SceneVertex {
    float position[3];
    float normal[3];

    explicit SceneVertex(const QVector3D& p, const QVector3D& n = {})
        : position{p.x(), p.y(), p.z()}, normal{n.x(), n.y(), n.z()} {}
};

// The owning widget must make its context current for initialization, drawing and cleanup.
class SceneRenderer {
public:
    void initialize();
    void clear();
    bool ready() const { return bool(program); }
    void upload(const std::vector<SceneVertex>& vertices);
    void draw(GLenum mode, int first, int count, const QMatrix4x4& mvp, const QMatrix4x4& view,
              const QColor& color, bool shaded = false, float pointSize = 1);

private:
    QOpenGLBuffer buffer;
    QOpenGLVertexArrayObject attributes;
    std::unique_ptr<QOpenGLShaderProgram> program;
};
