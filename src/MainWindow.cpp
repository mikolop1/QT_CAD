#include "MainWindow.h"
#include "CADViewer.h"
#include "Loft.h"
#include <fstream>
#include <QToolBar>
#include <QStatusBar>
#include <QLabel>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUI();
    createToolbar();
    
    statusBar()->showMessage("Ready - Use mouse to rotate (left drag), pan (right drag), zoom (wheel)");
}

void MainWindow::setupUI() {
    setWindowTitle("Qt CAD Viewer");
    resize(1200, 800);
    
    // Create central widget
    m_viewer = new CADViewer(this);
    setCentralWidget(m_viewer);
}

void MainWindow::createToolbar() {
    QToolBar* toolbar = addToolBar("Main Toolbar");
    
    // Add example buttons
    QPushButton* btnExample = new QPushButton("Bezier Surface", this);
    connect(btnExample, &QPushButton::clicked, this, &MainWindow::createExampleGeometry);
    toolbar->addWidget(btnExample);
    
    QPushButton* btnLoft = new QPushButton("Loft Example", this);
    connect(btnLoft, &QPushButton::clicked, this, &MainWindow::createLoftExample);
    toolbar->addWidget(btnLoft);
    
    QPushButton* btnCircle = new QPushButton("Circle Example", this);
    connect(btnCircle, &QPushButton::clicked, this, &MainWindow::createCircleExample);
    toolbar->addWidget(btnCircle);
    
    toolbar->addSeparator();
    
    QPushButton* btnClear = new QPushButton("Clear", this);
    connect(btnClear, &QPushButton::clicked, this, &MainWindow::clearAll);
    toolbar->addWidget(btnClear);
    
    QPushButton* btnReset = new QPushButton("Reset View", this);
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::resetView);
    toolbar->addWidget(btnReset);
}

void MainWindow::createExampleGeometry() {
    m_viewer->clearGeometry();

    // Create a curved Bezier surface
    std::vector<std::vector<CADLib::Point3D>> controlPoints = {
        {CADLib::Point3D(0, 0, 0), CADLib::Point3D(0, 5, 2), CADLib::Point3D(0, 10, 0)},
        {CADLib::Point3D(5, 0, 2), CADLib::Point3D(5, 5, 5), CADLib::Point3D(5, 10, 2)},
        {CADLib::Point3D(10, 0, 0), CADLib::Point3D(10, 5, 2), CADLib::Point3D(10, 10, 0)}
    };

    CADLib::BezierSurface surface(controlPoints);
    m_viewer->addSurface(surface, 20, 20);

    // (no automatic construction plane grid here — use world grid)

    // Center camera on the surface
    m_viewer->setCameraTarget(QVector3D(5, 5, 2));
    m_viewer->resetCamera();

    statusBar()->showMessage("Created Bezier surface example");
}

void MainWindow::createLoftExample() {
    m_viewer->clearGeometry();

    // Create two circles at different heights and loft between them
    CADLib::Plane bottomPlane(CADLib::Point3D(0, 0, 0), CADLib::Vector3D(0, 0, 1));
    CADLib::Plane topPlane(CADLib::Point3D(0, 0, 5), CADLib::Vector3D(0, 0, 1));

    CADLib::Circle bottomCircle(bottomPlane, 3.0);
    CADLib::Circle topCircle(topPlane, 1.0);

    // Show the circles
    m_viewer->addCircle(bottomCircle, 64);
    m_viewer->addCircle(topCircle, 64);

    // Debug: dump circle perimeter vertices and loft mesh vertices
    {
        std::ofstream dbg("/tmp/loft_debug.txt");
        if (dbg) {
            dbg << "Bottom circle vertices (x y z):\n";
            CADLib::Mesh bmesh = CADLib::MeshGenerator::generateCircle(bottomCircle, 32, false);
            for (size_t i = 0; i < bmesh.vertices.size(); i += 3) {
                dbg << bmesh.vertices[i] << " " << bmesh.vertices[i+1] << " " << bmesh.vertices[i+2] << "\n";
            }
            dbg << "\nTop circle vertices (x y z):\n";
            CADLib::Mesh tmesh = CADLib::MeshGenerator::generateCircle(topCircle, 32, false);
            for (size_t i = 0; i < tmesh.vertices.size(); i += 3) {
                dbg << tmesh.vertices[i] << " " << tmesh.vertices[i+1] << " " << tmesh.vertices[i+2] << "\n";
            }
            dbg << "\nLoft tessellated vertices (x y z):\n";
        }
    }

    // Create lofted mesh directly between circles (avoids Bezier interpolation artifacts)
    CADLib::Mesh loftMesh = CADLib::MeshGenerator::generateLoft(bottomCircle, topCircle, 32);
    m_viewer->addMesh(loftMesh);

    // Append tessellated loft vertices to debug file
    {
        std::ofstream dbg("/tmp/loft_debug.txt", std::ios::app);
        if (dbg) {
            // Also dump tessellated BezierSurface (for comparison)
            CADLib::BezierSurface lofted = CADLib::Loft::straightLoft(bottomCircle, topCircle, 16);
            CADLib::Mesh loftMesh2 = CADLib::MeshGenerator::tessellate(lofted, 16, 20);
            for (size_t i = 0; i < loftMesh2.vertices.size(); i += 3) {
                dbg << loftMesh2.vertices[i] << " " << loftMesh2.vertices[i+1] << " " << loftMesh2.vertices[i+2] << "\n";
            }
        }
    }

    // Center camera between the circles
    //m_viewer->setCameraTarget(QVector3D(0, 0, 5));
    //m_viewer->resetCamera();

    statusBar()->showMessage("Created loft between two circles");
}

void MainWindow::createCircleExample() {
    m_viewer->clearGeometry();

    // Create circles on different planes
    CADLib::Plane xyPlane = CADLib::Plane::worldXY();
    CADLib::Circle circle1(xyPlane, 5.0);
    m_viewer->addCircle(circle1, 64);

    // Tilted plane
    CADLib::Plane tiltedPlane(CADLib::Point3D(0, 0, 5), 
                              CADLib::Vector3D(1, 0, 1).normalized());
    CADLib::Circle circle2(tiltedPlane, 3.0);
    m_viewer->addCircle(circle2, 64);

    // Add Bezier curves
    std::vector<CADLib::Point3D> curvePoints = {
        CADLib::Point3D(-8, -8, 0),
        CADLib::Point3D(-8, 0, 4),
        CADLib::Point3D(-8, 8, 0)
    };
    CADLib::BezierCurve curve(curvePoints);
    m_viewer->addCurve(curve, 50);

    // (no automatic construction plane grids in example)

    // Center camera between the two circles and curve
    m_viewer->setCameraTarget(QVector3D(0, 0, 2.5));
    m_viewer->resetCamera();

    statusBar()->showMessage("Created circles and curves on construction planes");
}

void MainWindow::clearAll() {
    m_viewer->clearGeometry();
    statusBar()->showMessage("Cleared all geometry");
}

void MainWindow::resetView() {
    m_viewer->resetCamera();
    statusBar()->showMessage("Reset camera view");
}
