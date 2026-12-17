#ifndef WINDOW_H
#define WINDOW_H

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QSlider>
#include <QVBoxLayout>

#include "openglwidget.h"

class Window : public QMainWindow
{
    Q_OBJECT

public:
    explicit Window(QWidget *parent = nullptr);

private:
    OpenGLWidget *glWidget = nullptr;
    QSlider *morphSlider = nullptr;
    QSlider *sampleSlider = nullptr;
    QSlider *blurSlider = nullptr;
    QSlider *dirLightSlider = nullptr;
    QSlider *spotLightSlider = nullptr;
    QSlider *spotCutOffSlider = nullptr;
    QCheckBox *ssaoCheckBox = nullptr;
};

#endif
