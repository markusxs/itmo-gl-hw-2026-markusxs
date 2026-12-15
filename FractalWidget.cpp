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
    m_renderTimer = new QTimer(this);
    connect(m_renderTimer, &QTimer::timeout, this, QOverload<>::of(&QWidget::update));
    m_renderTimer->start(16);
}

FractalWidget::~FractalWidget() {
    makeCurrent();
    m_vbo.destroy();
    m_ebo.destroy();
    m_vao.destroy();
    doneCurrent();
    m_renderTimer->stop();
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

    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/vertex.vs")) {
        qCritical() << "Vertex shader compilation failed:" << m_program.log();
        return;
    }

    if (!m_program.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/fragment.fs")) {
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

    m_vao.release();
    m_program.release();

    ++m_frameCount;

    if (m_timer.elapsed() >= 1000) {
        const double elapsedSeconds = m_timer.restart() / 1000.0;
        double current_fps = m_frameCount / elapsedSeconds;
        m_frameCount = 0;
        emit fpsUpdated(current_fps);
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

        m_offset.setX(m_offset.x() + dx);
        m_offset.setY(m_offset.y() + dy);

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
