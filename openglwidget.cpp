#include "openglwidget.h"

#include <QRandomGenerator>
#include <QDebug>
#include <QVector2D>
#include <QtMath>
#include <algorithm>
#include <cmath>

OpenGLWidget::OpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setFocus();
}

OpenGLWidget::~OpenGLWidget()
{
    makeCurrent();
    doneCurrent();
}

QMatrix4x4 OpenGLWidget::Camera::viewMatrix() const
{
    QMatrix4x4 view;
    view.lookAt(position, position + front, up);
    return view;
}

void OpenGLWidget::Camera::updateVectors()
{
    const float yawRadians = qDegreesToRadians(yaw);
    const float pitchRadians = qDegreesToRadians(pitch);
    front = QVector3D(std::cos(yawRadians) * std::cos(pitchRadians),
                      std::sin(pitchRadians),
                      std::sin(yawRadians) * std::cos(pitchRadians)).normalized();
    right = QVector3D::crossProduct(front, worldUp).normalized();
    up = QVector3D::crossProduct(right, front).normalized();
}

void OpenGLWidget::setMorphFactor(float value)
{
    morphFactor = std::clamp(value, 0.0f, 1.0f);
    update();
}

void OpenGLWidget::setSampleCount(int value)
{
    sampleCount = std::clamp(value, 8, 64);
    update();
}

void OpenGLWidget::setBlurRadius(int value)
{
    blurRadius = std::clamp(value, 0, 5);
    update();
}

void OpenGLWidget::setDirLightIntensity(float value)
{
    dirLightIntensity = std::clamp(value, 0.0f, 2.0f);
    update();
}

void OpenGLWidget::setSpotLightIntensity(float value)
{
    spotLightIntensity = std::clamp(value, 0.0f, 3.0f);
    update();
}

void OpenGLWidget::setSpotLightCutOff(float value)
{
    spotLightCutOff = std::clamp(value, 5.0f, 45.0f);
    update();
}

void OpenGLWidget::setShowSsaoBuffer(bool enabled)
{
    showSsaoBuffer = enabled;
    update();
}

QOpenGLShaderProgram *OpenGLWidget::createProgram(const QString &name,
                                                   const QString &vertexPath,
                                                   const QString &fragmentPath)
{
    auto *program = new QOpenGLShaderProgram(this);
    if (!program->addShaderFromSourceFile(QOpenGLShader::Vertex, vertexPath)) {
        qCritical().noquote() << name << "vertex shader:" << program->log();
        return nullptr;
    }
    if (!program->addShaderFromSourceFile(QOpenGLShader::Fragment, fragmentPath)) {
        qCritical().noquote() << name << "fragment shader:" << program->log();
        return nullptr;
    }
    if (!program->link()) {
        qCritical().noquote() << name << "shader link:" << program->log();
        return nullptr;
    }
    return program;
}

void OpenGLWidget::initializeGL()
{
    initializeOpenGLFunctions();

    gbufferShader = createProgram("G-buffer", ":/shaders/gbuffer.vs", ":/shaders/gbuffer.fs");
    ssaoShader = createProgram("SSAO", ":/shaders/ssao.vs", ":/shaders/ssao.fs");
    blurShader = createProgram("SSAO filter", ":/shaders/fullscreen.vs", ":/shaders/ssao_blur.fs");
    lightingShader = createProgram("Lighting", ":/shaders/fullscreen.vs", ":/shaders/lighting.fs");
    ssaoDisplayShader = createProgram("SSAO display", ":/shaders/fullscreen.vs",
                                      ":/shaders/ssao_display.fs");

    if (!gbufferShader || !ssaoShader || !blurShader ||
        !lightingShader || !ssaoDisplayShader) {
        return;
    }

    const GLfloat quadVertices[] = {
        -1.0f, 1.0f, -1.0f, -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f
    };
    quadVAO.create();
    quadVBO.create();
    quadVAO.bind();
    quadVBO.bind();
    quadVBO.allocate(quadVertices, sizeof(quadVertices));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), nullptr);
    quadVAO.release();
    quadVBO.release();

    generateTessellatedCube(24);
    generateSSAOKernel();
    generateNoiseTexture();
    setupGBuffer();
    setupSSAO();
    resizeRenderTargets(width(), height());
    setupGLTFModel();
    renderingReady = true;
}

void OpenGLWidget::generateTessellatedCube(int segments)
{
    std::vector<GLfloat> vertices;
    vertices.reserve(static_cast<size_t>(6 * segments * segments * 6 * 6));

    const auto appendVertex = [&vertices](const QVector3D &normal, const QVector3D &position) {
        vertices.insert(vertices.end(), {normal.x(), normal.y(), normal.z(),
                                         position.x(), position.y(), position.z()});
    };

    const auto appendFace = [&appendVertex, segments](const QVector3D &normal, float plane) {
        const float step = 2.0f / static_cast<float>(segments);
        const auto position = [&normal, plane, step](int i, int j) {
            if (std::abs(normal.z()) > 0.5f) {
                return QVector3D(-1.0f + i * step, -1.0f + j * step, plane);
            }
            if (std::abs(normal.y()) > 0.5f) {
                return QVector3D(-1.0f + i * step, plane, -1.0f + j * step);
            }
            return QVector3D(plane, -1.0f + i * step, -1.0f + j * step);
        };

        for (int i = 0; i < segments; ++i) {
            for (int j = 0; j < segments; ++j) {
                const QVector3D p00 = position(i, j);
                const QVector3D p10 = position(i + 1, j);
                const QVector3D p11 = position(i + 1, j + 1);
                const QVector3D p01 = position(i, j + 1);
                appendVertex(normal, p00);
                appendVertex(normal, p10);
                appendVertex(normal, p11);
                appendVertex(normal, p00);
                appendVertex(normal, p11);
                appendVertex(normal, p01);
            }
        }
    };

    appendFace(QVector3D(0.0f, 0.0f, 1.0f), 1.0f);
    appendFace(QVector3D(0.0f, 0.0f, -1.0f), -1.0f);
    appendFace(QVector3D(1.0f, 0.0f, 0.0f), 1.0f);
    appendFace(QVector3D(-1.0f, 0.0f, 0.0f), -1.0f);
    appendFace(QVector3D(0.0f, 1.0f, 0.0f), 1.0f);
    appendFace(QVector3D(0.0f, -1.0f, 0.0f), -1.0f);
    cubeVertexCount = static_cast<GLuint>(vertices.size() / 6);

    cubeVAO.create();
    cubeVBO.create();
    cubeVAO.bind();
    cubeVBO.bind();
    cubeVBO.allocate(vertices.data(), static_cast<int>(vertices.size() * sizeof(GLfloat)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat),
                          reinterpret_cast<const void *>(3 * sizeof(GLfloat)));
    cubeVAO.release();
    cubeVBO.release();
}

void OpenGLWidget::setupGLTFModel()
{
    GltfLoader loader;
    if (loader.loadModel(gltfModel, ":/models/coliseum.glb") != 0) {
        qCritical() << "Failed to load the GLTF scene.";
        return;
    }

    gltfModel.fitToBoundingBox(3.0f, 3.0f, 3.0f);
    gltfModel.translateToCoordinates(2.5f, 0.0f, 0.0f);
    gltfModel.onInit(*gbufferShader);
    modelLoaded = true;
}

void OpenGLWidget::generateSSAOKernel()
{
    ssaoKernel.clear();
    constexpr float kernelRadius = 0.5f;

    for (int i = 0; i < 64; i++) {
        QVector3D v(QRandomGenerator::global()->generateDouble() * 2.0 - 1.0,
                    QRandomGenerator::global()->generateDouble() * 2.0 - 1.0,
                    QRandomGenerator::global()->generateDouble());
        v.normalize();
        float Scale = float(i) / 64.0f;
        Scale = 0.1f + Scale * Scale * (1.0f - 0.1f);
        ssaoKernel.push_back(v * (Scale * kernelRadius));
    }
}

void OpenGLWidget::generateNoiseTexture()
{
    QVector3D noise[16];
    for (QVector3D &sample : noise) {
        sample = QVector3D(
            static_cast<float>(QRandomGenerator::global()->generateDouble() * 2.0 - 1.0),
            static_cast<float>(QRandomGenerator::global()->generateDouble() * 2.0 - 1.0),
            0.0f);
    }

    glGenTextures(1, &noiseTexture);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, 4, 4, 0, GL_RGB, GL_FLOAT, noise);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

void OpenGLWidget::setupGBuffer()
{
    glGenFramebuffers(1, &gBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);

    glGenTextures(1, &gNormal);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gNormal, 0);

    glGenTextures(1, &gAlbedo);
    glBindTexture(GL_TEXTURE_2D, gAlbedo);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gAlbedo, 0);

    glGenTextures(1, &gDepth);
    glBindTexture(GL_TEXTURE_2D, gDepth);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, gDepth, 0);

    const GLenum attachments[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);
}

void OpenGLWidget::setupSSAO()
{
    glGenFramebuffers(1, &ssaoFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
    glGenTextures(1, &ssaoColorBuffer);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, ssaoColorBuffer, 0);

    glGenFramebuffers(1, &ssaoBlurFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    glGenTextures(1, &ssaoBlurColorBuffer);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurColorBuffer);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, ssaoBlurColorBuffer, 0);
}

void OpenGLWidget::resizeRenderTargets(int targetWidth, int targetHeight)
{
    if (targetWidth <= 0 || targetHeight <= 0) {
        return;
    }

    glBindTexture(GL_TEXTURE_2D, gNormal);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, targetWidth, targetHeight,
                 0, GL_RGBA, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, gAlbedo);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, targetWidth, targetHeight,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, gDepth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32F, targetWidth, targetHeight,
                 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, targetWidth, targetHeight,
                 0, GL_RED, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, targetWidth, targetHeight,
                 0, GL_RED, GL_FLOAT, nullptr);

    framebuffersReady = true;
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    framebuffersReady = checkFramebuffer("G-buffer") && framebuffersReady;
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
    framebuffersReady = checkFramebuffer("SSAO") && framebuffersReady;
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    framebuffersReady = checkFramebuffer("SSAO filter") && framebuffersReady;
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
}

bool OpenGLWidget::checkFramebuffer(const char *name)
{
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        qCritical() << name << "framebuffer is incomplete:" << Qt::hex << status;
        return false;
    }
    return true;
}

void OpenGLWidget::resizeGL(int width, int height)
{
    glViewport(0, 0, width, height);
    resizeRenderTargets(width, height);
}

void OpenGLWidget::paintGL()
{
    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    glClearColor(0.035f, 0.045f, 0.06f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!renderingReady || !framebuffersReady || width() <= 0 || height() <= 0) {
        return;
    }

    QMatrix4x4 projection;
    projection.perspective(camera.zoom, static_cast<float>(width()) / height(), 0.1f, 100.0f);
    const QMatrix4x4 view = camera.viewMatrix();

    glEnable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, gBuffer);
    const GLfloat normalClear[] = {0.0f, 0.0f, 1.0f, 0.0f};
    const GLfloat colorClear[] = {0.0f, 0.0f, 0.0f, 0.0f};
    const GLfloat depthClear = 1.0f;
    glClearBufferfv(GL_COLOR, 0, normalClear);
    glClearBufferfv(GL_COLOR, 1, colorClear);
    glClearBufferfv(GL_DEPTH, 0, &depthClear);

    gbufferShader->bind();
    gbufferShader->setUniformValue("view", view);
    gbufferShader->setUniformValue("projection", projection);
    gbufferShader->setUniformValue("u_isMorphingObject", 1);
    gbufferShader->setUniformValue("u_morphFactor", morphFactor);
    gbufferShader->setUniformValue("u_objectColor", QVector3D(0.67f, 0.33f, 0.97f));

    QMatrix4x4 cubeTransform;
    cubeTransform.translate(-1.3f, 0.0f, 4.0f);
    gbufferShader->setUniformValue("trs", cubeTransform);
    cubeVAO.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(cubeVertexCount));
    cubeVAO.release();

    if (modelLoaded) {
        gbufferShader->setUniformValue("u_isMorphingObject", 0);
        gbufferShader->setUniformValue("u_morphFactor", 0.0f);
        gbufferShader->setUniformValue("u_objectColor", QVector3D(0.55f, 0.68f, 0.82f));
        gltfModel.onRender(*gbufferShader);
    }
    gbufferShader->release();

    glDisable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    ssaoShader->bind();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gDepth);
    ssaoShader->setUniformValue("gDepthMap", 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    ssaoShader->setUniformValue("gNormalMap", 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    ssaoShader->setUniformValue("gNoiseMap", 2);
    ssaoShader->setUniformValue(
        "gNoiseScale",
        QVector2D(static_cast<float>(width()) / 4.0f,
                  static_cast<float>(height()) / 4.0f));

    ssaoShader->setUniformValue(
        "gAspectRatio",
        static_cast<float>(width()) / static_cast<float>(height())
        );

    ssaoShader->setUniformValue(
        "gTanHalfFOV",
        std::tan(qDegreesToRadians(camera.zoom / 2.0f))
        );

    ssaoShader->setUniformValue("gProj", projection);
    ssaoShader->setUniformValue("gSampleRad", 0.15f);
    ssaoShader->setUniformValue("gKernelSize", sampleCount);

    for (int i = 0; i < 64; i++) {
        ssaoShader->setUniformValue(
            QString("gKernel[%1]").arg(i).toUtf8().constData(),
            ssaoKernel[i]
            );
    }

    quadVAO.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
    quadVAO.release();

    ssaoShader->release();

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    blurShader->bind();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ssaoColorBuffer);
    blurShader->setUniformValue("gColorMap", 0);
    blurShader->setUniformValue("gBlurRadius", blurRadius);
    quadVAO.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
    quadVAO.release();
    blurShader->release();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, defaultFramebufferObject());
    if (showSsaoBuffer) {
        ssaoDisplayShader->bind();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, ssaoBlurColorBuffer);
        ssaoDisplayShader->setUniformValue("ssaoBuffer", 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, gDepth);
        ssaoDisplayShader->setUniformValue("gDepth", 1);
        quadVAO.bind();
        glDrawArrays(GL_TRIANGLES, 0, 6);
        quadVAO.release();
        ssaoDisplayShader->release();
        return;
    }

    lightingShader->bind();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gAlbedo);
    lightingShader->setUniformValue("gAlbedo", 0);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gNormal);
    lightingShader->setUniformValue("gNormal", 1);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, gDepth);
    lightingShader->setUniformValue("gDepth", 2);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurColorBuffer);
    lightingShader->setUniformValue("ssao", 3);
    lightingShader->setUniformValue("invProjection", projection.inverted());
    lightingShader->setUniformValue("invView", view.inverted());
    lightingShader->setUniformValue("viewPos", camera.position);
    lightingShader->setUniformValue("ambientStrength", 0.2f);
    lightingShader->setUniformValue("dirLightDir", QVector3D(-0.5f, -1.0f, -0.3f));
    lightingShader->setUniformValue("dirLightColor", QVector3D(1.0f, 0.96f, 0.9f));
    lightingShader->setUniformValue("dirLightIntensity", dirLightIntensity);
    lightingShader->setUniformValue("spotLightPos", camera.position);
    lightingShader->setUniformValue("spotLightDir", camera.front);
    lightingShader->setUniformValue("spotLightCutOff", std::cos(qDegreesToRadians(spotLightCutOff)));
    lightingShader->setUniformValue(
        "spotLightOuterCutOff",
        std::cos(qDegreesToRadians(spotLightCutOff + 5.0f)));
    lightingShader->setUniformValue("spotLightColor", QVector3D(0.8f, 0.9f, 1.0f));
    lightingShader->setUniformValue("spotLightIntensity", spotLightIntensity);
    lightingShader->setUniformValue("spotLightQuadratic", 0.032f);
    quadVAO.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
    quadVAO.release();
    lightingShader->release();
}

void OpenGLWidget::keyPressEvent(QKeyEvent *event)
{
    const float step = camera.movementSpeed * 0.1f;
    bool moved = true;
    switch (event->key()) {
    case Qt::Key_W:
        camera.position += camera.front * step;
        break;
    case Qt::Key_S:
        camera.position -= camera.front * step;
        break;
    case Qt::Key_A:
        camera.position -= camera.right * step;
        break;
    case Qt::Key_D:
        camera.position += camera.right * step;
        break;
    case Qt::Key_Q:
        camera.position -= camera.worldUp * step;
        break;
    case Qt::Key_E:
        camera.position += camera.worldUp * step;
        break;
    default:
        moved = false;
        QOpenGLWidget::keyPressEvent(event);
        break;
    }

    if (moved) {
        event->accept();
        update();
    }
}

void OpenGLWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus();

    // if (event->button() != Qt::LeftButton) {
    //     QOpenGLWidget::mousePressEvent(event);
    //     return;
    // }

    mousePressed = true;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    lastMousePosition = event->position().toPoint();
#else
    lastMousePosition = event->pos();
#endif
    event->accept();
}

void OpenGLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!mousePressed) {
        QOpenGLWidget::mouseMoveEvent(event);
        return;
    }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPoint currentPosition = event->position().toPoint();
#else
    const QPoint currentPosition = event->pos();
#endif
    const QPoint delta = currentPosition - lastMousePosition;
    lastMousePosition = currentPosition;
    camera.yaw += delta.x() * camera.mouseSensitivity;
    camera.pitch -= delta.y() * camera.mouseSensitivity;
    camera.pitch = std::clamp(camera.pitch, -89.0f, 89.0f);
    camera.updateVectors();
    update();
    event->accept();
}

void OpenGLWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        mousePressed = false;
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}
