#include "SceneRenderer.h"
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <cstddef>

void SceneRenderer::initialize() {
    auto* context = QOpenGLContext::currentContext();
    const QByteArray header = context->isOpenGLES()
        ? "#version 300 es\nprecision highp float;\n"
        : "#version 330 core\n";
    const QByteArray vertexShader = header + R"GLSL(
        layout(location = 0) in vec3 position;
        layout(location = 1) in vec3 normal;
        uniform mat4 mvp;
        uniform mat3 normalMatrix;
        uniform float pointSize;
        out vec3 eyeNormal;
        void main() {
            gl_Position = mvp * vec4(position, 1.0);
            eyeNormal = normalMatrix * normal;
            gl_PointSize = pointSize;
        }
    )GLSL";
    const QByteArray fragmentShader = header + R"GLSL(
        uniform vec4 color;
        uniform bool shaded;
        in vec3 eyeNormal;
        out vec4 fragment;
        void main() {
            vec3 light = normalize(vec3(-0.4, 0.8, 1.0));
            vec3 rgb = color.rgb;
            if (shaded) {
                float normalLength = length(eyeNormal);
                vec3 n = eyeNormal / max(normalLength, 0.0001);
                float diffuse = max(0.0, dot(gl_FrontFacing ? n : -n, light));
                rgb *= vec3(0.39, 0.42, 0.44) + diffuse;
            }
            fragment = vec4(min(rgb, vec3(1.0)), color.a);
        }
    )GLSL";

    auto shader = std::make_unique<QOpenGLShaderProgram>();
    if (!shader->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShader)
        || !shader->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShader)
        || !shader->link() || !buffer.create() || !attributes.create()) return;

    QOpenGLVertexArrayObject::Binder binding(&attributes);
    shader->bind();
    buffer.bind();
    shader->enableAttributeArray(0);
    shader->enableAttributeArray(1);
    shader->setAttributeBuffer(0, GL_FLOAT, offsetof(SceneVertex, position), 3, sizeof(SceneVertex));
    shader->setAttributeBuffer(1, GL_FLOAT, offsetof(SceneVertex, normal), 3, sizeof(SceneVertex));
    buffer.release();
    shader->release();
    program = std::move(shader);
}

void SceneRenderer::clear() {
    attributes.destroy();
    buffer.destroy();
    program.reset();
}

void SceneRenderer::upload(const std::vector<SceneVertex>& vertices) {
    buffer.bind();
    buffer.allocate(vertices.data(), int(vertices.size() * sizeof(SceneVertex)));
    buffer.release();
}

void SceneRenderer::draw(GLenum mode, int first, int count, const QMatrix4x4& mvp,
                         const QMatrix4x4& view, const QColor& color, bool shaded, float pointSize) {
    if (!count) return;
    auto* context = QOpenGLContext::currentContext();
    auto* gl = context->functions();
#ifdef GL_PROGRAM_POINT_SIZE
    const bool desktopPoints = mode == GL_POINTS && !context->isOpenGLES();
    if (desktopPoints) gl->glEnable(GL_PROGRAM_POINT_SIZE);
#endif
    QOpenGLVertexArrayObject::Binder binding(&attributes);
    program->bind();
    program->setUniformValue("mvp", mvp);
    program->setUniformValue("normalMatrix", view.normalMatrix());
    program->setUniformValue("pointSize", pointSize);
    program->setUniformValue("color", color);
    program->setUniformValue("shaded", shaded);
    gl->glDrawArrays(mode, first, count);
    program->release();
#ifdef GL_PROGRAM_POINT_SIZE
    if (desktopPoints) gl->glDisable(GL_PROGRAM_POINT_SIZE);
#endif
}
