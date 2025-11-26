cmake_minimum_required(VERSION 3.16)
project(Qt_CAD VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt setup
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Set Qt path
set(Qt6_DIR "/Users/mikolaj/Qt/6.9.3/macos/lib/cmake/Qt6")

# Find Qt packages
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGLWidgets)

# Find CADLib
set(CADLib_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../CAD_lib")
include_directories(${CADLib_DIR}/include)

# CADLib sources (we'll compile them directly)
set(CADLIB_SOURCES
    ${CADLib_DIR}/src/Point3D.cpp
    ${CADLib_DIR}/src/Vector3D.cpp
    ${CADLib_DIR}/src/Matrix4x4.cpp
    ${CADLib_DIR}/src/Geometry.cpp
    ${CADLib_DIR}/src/Plane.cpp
    ${CADLib_DIR}/src/Circle.cpp
    ${CADLib_DIR}/src/Loft.cpp
    ${CADLib_DIR}/src/Mesh.cpp
)

# Application sources
set(APP_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/CADViewer.cpp
)

set(APP_HEADERS
    src/MainWindow.h
    src/CADViewer.h
)

# Create executable
add_executable(Qt_CAD ${APP_SOURCES} ${APP_HEADERS} ${CADLIB_SOURCES})

# Link Qt libraries
target_link_libraries(Qt_CAD
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::OpenGLWidgets
)

# Platform-specific settings
if(APPLE)
    target_link_libraries(Qt_CAD "-framework OpenGL")
endif()

# Set output directory
set_target_properties(Qt_CAD PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
