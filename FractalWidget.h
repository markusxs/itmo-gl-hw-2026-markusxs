#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QElapsedTimer>
#include <QVector2D>
#include <QTimer>
#include <QPoint>

class FractalWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit FractalWidget(QWidget *parent = nullptr);
    ~FractalWidget();

    void setIterations(int iterations);
    void setRatio(float ratio);

signals:
    void fpsUpdated(double fps);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QOpenGLShaderProgram m_program;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer m_vbo;
    QOpenGLBuffer m_ebo;

    QVector2D m_offset;
    float m_scale;

    QPoint m_lastMousePos;
    bool m_mousePressed;

    int m_iterations;
    float m_ratio;

    QElapsedTimer m_timer;
    int m_frameCount;

    QTimer *m_renderTimer;
};
