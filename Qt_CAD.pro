QT += core gui widgets openglwidgets

CONFIG += c++17

# CADLib include path
INCLUDEPATH += ../CAD_lib/include

# Sources
SOURCES += \
    src/main.cpp \
    src/MainWindow.cpp \
    src/CADViewer.cpp \
    ../CAD_lib/src/Point3D.cpp \
    ../CAD_lib/src/Vector3D.cpp \
    ../CAD_lib/src/Matrix4x4.cpp \
    ../CAD_lib/src/Geometry.cpp \
    ../CAD_lib/src/Plane.cpp \
    ../CAD_lib/src/Circle.cpp \
    ../CAD_lib/src/Loft.cpp \
    ../CAD_lib/src/Mesh.cpp

# Headers
HEADERS += \
    src/MainWindow.h \
    src/CADViewer.h

# macOS specific
macx {
    QMAKE_MACOSX_DEPLOYMENT_TARGET = 11.0
}

# Output
TARGET = Qt_CAD
TEMPLATE = app
