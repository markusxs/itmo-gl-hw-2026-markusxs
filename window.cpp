#include "window.h"

window::window(QWidget *parent) : QMainWindow(parent) {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    m_glWidget = new FractalWidget(this);
    mainLayout->addWidget(m_glWidget, 1);

    QHBoxLayout *controlsLayout = new QHBoxLayout();

    QVBoxLayout *iterLayout = new QVBoxLayout();
    m_iterationsLabel = new QLabel("Iterations: 5", this);
    m_iterationsSlider = new QSlider(Qt::Horizontal, this);
    m_iterationsSlider->setRange(1, 10);
    m_iterationsSlider->setValue(5);
    iterLayout->addWidget(m_iterationsLabel);
    iterLayout->addWidget(m_iterationsSlider);
    controlsLayout->addLayout(iterLayout);

    QVBoxLayout *ratioLayout = new QVBoxLayout();
    m_ratioLabel = new QLabel("Ratio: 0.33", this);
    m_ratioSlider = new QSlider(Qt::Horizontal, this);
    m_ratioSlider->setRange(10, 50);
    m_ratioSlider->setValue(33);
    ratioLayout->addWidget(m_ratioLabel);
    ratioLayout->addWidget(m_ratioSlider);
    controlsLayout->addLayout(ratioLayout);

    m_fpsLabel = new QLabel("FPS: 0.0", this);
    m_fpsLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    controlsLayout->addWidget(m_fpsLabel);

    mainLayout->addLayout(controlsLayout);

    connect(m_iterationsSlider, &QSlider::valueChanged, this, &window::onIterationsChanged);
    connect(m_ratioSlider, &QSlider::valueChanged, this, &window::onRatioChanged);
    connect(m_glWidget, &FractalWidget::fpsUpdated, this, &window::onFpsUpdated);
}

void window::onFpsUpdated(double fps) {
    m_fpsLabel->setText(QString("FPS: %1").arg(fps, 0, 'f', 1));
}

void window::onIterationsChanged(int value) {
    m_iterationsLabel->setText(QString("Iterations: %1").arg(value));
    m_glWidget->setIterations(value);
}

void window::onRatioChanged(int value) {
    float ratio = value / 100.0f;
    m_ratioLabel->setText(QString("Ratio: %1").arg(ratio, 0, 'f', 2));
    m_glWidget->setRatio(ratio);
}
