#ifndef OPENGLWIDGET_H
#define OPENGLWIDGET_H

#include <QKeyEvent>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QPoint>
#include <QVector3D>
#include <vector>

#include "gltfloader/gltfloader.h"

class OpenGLWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    explicit OpenGLWidget(QWidget *parent = nullptr);
    ~OpenGLWidget() override;

    void setMorphFactor(float value);
    void setSampleCount(int value);
    void setBlurRadius(int value);
    void setDirLightIntensity(float value);
    void setSpotLightIntensity(float value);
    void setSpotLightCutOff(float value);
    void setShowSsaoBuffer(bool enabled);

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    struct Camera
    {
        QVector3D position{0.0f, 1.5f, 12.0f};
        QVector3D front{0.0f, 0.0f, -1.0f};
        QVector3D up{0.0f, 1.0f, 0.0f};
        QVector3D right{1.0f, 0.0f, 0.0f};
        QVector3D worldUp{0.0f, 1.0f, 0.0f};
        float yaw = -90.0f;
        float pitch = -10.0f;
        float movementSpeed = 3.0f;
        float mouseSensitivity = 0.15f;
        float zoom = 45.0f;

        QMatrix4x4 viewMatrix() const;
        void updateVectors();
    };

    QOpenGLShaderProgram *createProgram(const QString &name,
                                        const QString &vertexPath,
                                        const QString &fragmentPath);
    void setupGBuffer();
    void setupSSAO();
    void resizeRenderTargets(int width, int height);
    bool checkFramebuffer(const char *name);
    void generateTessellatedCube(int segments);
    void setupGLTFModel();
    void generateSSAOKernel();
    void generateNoiseTexture();

    Camera camera;
    QPoint lastMousePosition;
    bool mousePressed = false;
    bool modelLoaded = false;
    bool framebuffersReady = false;
    bool renderingReady = false;
    bool showSsaoBuffer = false;

    float morphFactor = 0.0f;
    int sampleCount = 32;
    int blurRadius = 2;
    float dirLightIntensity = 1.0f;
    float spotLightIntensity = 1.5f;
    float spotLightCutOff = 12.0f;

    QOpenGLShaderProgram *gbufferShader = nullptr;
    QOpenGLShaderProgram *ssaoShader = nullptr;
    QOpenGLShaderProgram *blurShader = nullptr;
    QOpenGLShaderProgram *lightingShader = nullptr;
    QOpenGLShaderProgram *ssaoDisplayShader = nullptr;

    QOpenGLVertexArrayObject quadVAO;
    QOpenGLVertexArrayObject cubeVAO;
    QOpenGLBuffer quadVBO{QOpenGLBuffer::VertexBuffer};
    QOpenGLBuffer cubeVBO{QOpenGLBuffer::VertexBuffer};
    GLuint cubeVertexCount = 0;

    GltfModel gltfModel;

    GLuint gBuffer = 0;
    GLuint gNormal = 0;
    GLuint gAlbedo = 0;
    GLuint gDepth = 0;
    GLuint ssaoFBO = 0;
    GLuint ssaoBlurFBO = 0;
    GLuint ssaoColorBuffer = 0;
    GLuint ssaoBlurColorBuffer = 0;
    GLuint noiseTexture = 0;

    std::vector<QVector3D> ssaoKernel;
};

#endif
