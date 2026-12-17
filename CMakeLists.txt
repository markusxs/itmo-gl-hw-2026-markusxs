cmake_minimum_required(VERSION 3.16)
project(itmo-gl-hw-2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets OpenGLWidgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets OpenGLWidgets)

add_executable(itmo-gl-hw-2026
    main.cpp
    window.cpp
    window.h
    openglwidget.cpp
    openglwidget.h
    resources.qrc
    models/christmas_village.glb
    models/coliseum.glb
    models/portal_gun.glb
    shaders/gbuffer.vs
    shaders/gbuffer.fs
    shaders/fullscreen.vs
    shaders/ssao.fs
    shaders/ssao.vs
    shaders/ssao_blur.fs
    shaders/lighting.fs
    shaders/ssao_display.fs
)

add_subdirectory(gltfloader)
target_link_libraries(itmo-gl-hw-2026 PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::OpenGLWidgets
    gltfloader
)
