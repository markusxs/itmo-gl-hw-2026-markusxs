#include "FractalWidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>

FractalWidget::FractalWidget(QWidget *parent)
    : QOpenGLWidget(parent),
    m_vbo(QOpenGLBuffer::VertexBuffer),
    m_ebo(QOpenGLBuffer::IndexBuffer),
    m_offset(0.0f, 0.0f),
    m_scale(1.0f),
    m_mousePressed(false),
    m_iterations(5),
    m_ratio(0.33f),
    m_frameCount(0)
{
    m_timer.start();
}

FractalWidget::~FractalWidget() {
    makeCurrent();
    m_vbo.destroy();
    m_ebo.destroy();
    m_vao.destroy();
    doneCurrent();
}

void FractalWidget::setIterations(int iterations) {
    m_iterations = iterations;
    update();
}

void FractalWidget::setRatio(float ratio) {
    m_ratio = ratio;
    update();
}

void FractalWidget::initializeGL() {
    initializeOpenGLFunctions();

    const char *vertexShaderSource = R"(
        #version 330 core
        layout(location = 0) in vec2 aPos;
        out vec2 vCoord;
        void main() {
            vCoord = aPos;
            gl_Position = vec4(aPos, 0.0, 1.0);
        }
    )";

    const char *fragmentShaderSource = R"(
        #version 330 core
        in vec2 vCoord;
        out vec4 FragColor;

        uniform vec2 u_offset;
        uniform float u_scale;
        uniform int u_iterations;
        uniform float u_ratio;

        void main() {
            vec2 worldPos = (vCoord - u_offset) / u_scale;
            vec2 p = worldPos + vec2(0.5);

            vec2 current = p;
            int removed_at = u_iterations;

            for (int i = 0; i < u_iterations; i++) {
                float left_bound = (1.0 - u_ratio) / 2.0;
                float right_bound = (1.0 + u_ratio) / 2.0;

                bool x_removed = (current.x > left_bound && current.x < right_bound);
                bool y_removed = (current.y > left_bound && current.y < right_bound);

                if (x_removed || y_removed) {
                    removed_at = i;
                    break;
                }

                if (current.x < 0.5) {
                    current.x = current.x / left_bound;
                } else {
                    current.x = (current.x - right_bound) / left_bound;
                }

                if (current.y < 0.5) {
                    current.y = current.y / left_bound;
                } else {
                    current.y = (current.y - right_bound) / left_bound;
                }
            }

            if (removed_at == u_iterations) {
                FragColor = vec4(0.1, 0.8, 0.9, 1.0);
            } else {
                float t = float(removed_at) / float(u_iterations);
                FragColor = vec4(t * 0.2, t * 0.1, t * 0.3, 1.0);
            }
        }
    )";


    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource)) {
        qCritical() << "Vertex shader compilation failed:" << m_program.log();
        return;
    }

    if (!m_program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource)) {
        qCritical() << "Fragment shader compilation failed:" << m_program.log();
        return;
    }

    if (!m_program.link()) {
        qCritical() << "Shader program linking failed:" << m_program.log();
        return;
    }

    float vertices[] = {
        -1.0f,  1.0f,
        -1.0f, -1.0f,
        1.0f, -1.0f,
        1.0f,  1.0f
    };

    unsigned int indices[] = {
        0, 1, 2,
        2, 3, 0
    };

    m_vao.create();
    if (!m_vao.isCreated()) {
        qCritical() << "Failed to create VAO!";
        return;
    }
    m_vao.bind();

    m_vbo.create();
    if (!m_vbo.isCreated()) {
        qCritical() << "Failed to create VBO!";
        return;
    }
    m_vbo.bind();
    m_vbo.allocate(vertices, sizeof(vertices));

    m_ebo.create();
    if (!m_ebo.isCreated()) {
        qCritical() << "Failed to create EBO!";
        return;
    }
    m_ebo.bind();
    m_ebo.allocate(indices, sizeof(indices));

    m_program.bind();

    m_program.setAttributeBuffer(0, GL_FLOAT, 0, 2, 2 * sizeof(float));
    m_program.enableAttributeArray(0);

    m_vao.release();
    m_vbo.release();
    m_ebo.release();
    m_program.release();
}

void FractalWidget::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
}

void FractalWidget::paintGL() {
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    m_program.bind();
    m_vao.bind();

    m_program.setUniformValue("u_offset", m_offset);
    m_program.setUniformValue("u_scale", m_scale);
    m_program.setUniformValue("u_iterations", m_iterations);
    m_program.setUniformValue("u_ratio", m_ratio);

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        qWarning() << "OpenGL error:" << err;
    }

    m_vao.release();
    m_program.release();

    m_frameCount++;
    qint64 elapsed = m_timer.elapsed();
    if (elapsed >= 1000) {
        double fps = (m_frameCount * 1000.0) / elapsed;
        emit fpsUpdated(fps);
        m_frameCount = 0;
        m_timer.restart();
    }
}

void FractalWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_lastMousePos = event->pos();
        m_mousePressed = true;
    }
}

void FractalWidget::mouseMoveEvent(QMouseEvent *event) {
    if (m_mousePressed) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_lastMousePos = event->pos();

        float dx = (2.0f * delta.x()) / width();
        float dy = -(2.0f * delta.y()) / height();

        m_offset.setX(m_offset.x() + dx * m_scale);
        m_offset.setY(m_offset.y() + dy * m_scale);

        update();
    }
}

void FractalWidget::wheelEvent(QWheelEvent *event) {
    float mouseX = (2.0f * event->position().x()) / width() - 1.0f;
    float mouseY = -(2.0f * event->position().y()) / height() + 1.0f;

    QVector2D mouseNDC(mouseX, mouseY);
    QVector2D worldMouse = (mouseNDC - m_offset) / m_scale;

    float zoomFactor = event->angleDelta().y() > 0 ? 0.9f : 1.1f;
    float newScale = m_scale * zoomFactor;
    newScale = std::max(0.001f, std::min(newScale, 1000.0f));

    m_offset = mouseNDC - worldMouse * newScale;
    m_scale = newScale;

    update();
}
