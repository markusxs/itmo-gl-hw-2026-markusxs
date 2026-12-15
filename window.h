#pragma once

#include <QMainWindow>
#include <QSlider>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "FractalWidget.h"

class window : public QMainWindow {
    Q_OBJECT

public:
    explicit window (QWidget *parent = nullptr);

private slots:
    void onFpsUpdated(double fps);
    void onIterationsChanged(int value);
    void onRatioChanged(int value);

private:
    FractalWidget *m_glWidget;
    QLabel *m_fpsLabel;
    QSlider *m_iterationsSlider;
    QSlider *m_ratioSlider;
    QLabel *m_iterationsLabel;
    QLabel *m_ratioLabel;
};
