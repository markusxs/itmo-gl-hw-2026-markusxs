#include "window.h"

Window::Window(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("ITMO GL HW 2026: Morphing and SSAO");
    resize(1024, 768);

    auto *centralWidget = new QWidget(this);
    auto *mainLayout = new QHBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);
    glWidget = new OpenGLWidget(centralWidget);
    mainLayout->addWidget(glWidget, 3);

    auto *controlPanel = new QWidget(centralWidget);
    controlPanel->setFixedWidth(250);
    auto *layout = new QVBoxLayout(controlPanel);

    const auto addSlider = [this, layout](const QString &title, int minimum, int maximum,
                                           int initialValue, auto slot) {
        auto *label = new QLabel(title, layout->parentWidget());
        auto *slider = new QSlider(Qt::Horizontal, layout->parentWidget());
        slider->setRange(minimum, maximum);
        slider->setValue(initialValue);
        connect(slider, &QSlider::valueChanged, this, slot);
        layout->addWidget(label);
        layout->addWidget(slider);
        return slider;
    };

    const auto addFloatSlider = [this, layout](const QString &title, int minimum, int maximum,
                                                int initialValue, float scale, auto slot) {
        auto *label = new QLabel(title, layout->parentWidget());
        auto *slider = new QSlider(Qt::Horizontal, layout->parentWidget());
        slider->setRange(minimum, maximum);
        slider->setValue(initialValue);
        connect(slider, &QSlider::valueChanged, this,
                [slot, scale](int value) { slot(value * scale); });
        layout->addWidget(label);
        layout->addWidget(slider);
        return slider;
    };

    morphSlider = addSlider("Morph factor", 0, 100, 0,
                            [this](int value) { glWidget->setMorphFactor(value / 100.0f); });

    layout->addSpacing(16);
    layout->addWidget(new QLabel("<b>SSAO</b>", controlPanel));
    sampleSlider = addSlider("Sample count", 8, 64, 32,
                             [this](int value) { glWidget->setSampleCount(value); });
    blurSlider = addSlider("Filter radius", 0, 5, 2,
                           [this](int value) { glWidget->setBlurRadius(value); });

    layout->addSpacing(16);
    layout->addWidget(new QLabel("<b>Lighting</b>", controlPanel));
    dirLightSlider = addFloatSlider("Directional intensity", 0, 20, 10, 0.1f,
                                    [this](float value) {
                                        glWidget->setDirLightIntensity(value);
                                    });
    spotLightSlider = addFloatSlider("Spotlight intensity", 0, 30, 15, 0.1f,
                                     [this](float value) {
                                         glWidget->setSpotLightIntensity(value);
                                     });
    spotCutOffSlider = addSlider("Spotlight angle", 5, 45, 12,
                                 [this](int value) {
                                     glWidget->setSpotLightCutOff(static_cast<float>(value));
                                 });

    layout->addSpacing(16);
    ssaoCheckBox = new QCheckBox("Show SSAO buffer", controlPanel);
    connect(ssaoCheckBox, &QCheckBox::toggled, this,
            [this](bool enabled) { glWidget->setShowSsaoBuffer(enabled); });
    layout->addWidget(ssaoCheckBox);
    layout->addStretch();

    mainLayout->addWidget(controlPanel, 1);
    setCentralWidget(centralWidget);
}
