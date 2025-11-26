#ifndef CADVIEWER_H
#define CADVIEWER_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QVector3D>
#include <QMouseEvent>
#include <memory>
#include <vector>

// CADLib includes
#include "Mesh.h"
#include "Geometry.h"
#include "Circle.h"
#include "Plane.h"

/**
 * @brief OpenGL widget for rendering CAD geometry
 */
class CADViewer : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit CADViewer(QWidget* parent = nullptr);
    ~CADViewer() override;

    // Add geometry to the scene
    void addMesh(const CADLib::Mesh& mesh);
    void addSurface(const CADLib::Surface& surface, int uSamples = 20, int vSamples = 20);
    void addCurve(const CADLib::Curve& curve, int samples = 50);
    void addCircle(const CADLib::Circle& circle, int segments = 32);
    void addPlaneGrid(const CADLib::Plane& plane, double size = 10.0, int divisions = 10);

    // Clear all geometry
    void clearGeometry();

    // Camera controls
    void resetCamera();
    void setViewDistance(float distance);
    void setCameraTarget(const QVector3D& target);

protected:
    // OpenGL functions
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    
    // Mouse interaction
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    void setupShaders();
    void updateProjectionMatrix();
    void updateViewMatrix();
    void uploadMeshData();
    QVector3D getCameraPosition() const;
    void uploadGridData();

    QOpenGLVertexArrayObject m_gridVao;
    QOpenGLBuffer m_gridBuffer;
    int m_gridLineCount = 0;
    
    // Shader program
    std::unique_ptr<QOpenGLShaderProgram> m_shaderProgram;
    
    // OpenGL objects
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer m_vertexBuffer;
    QOpenGLBuffer m_normalBuffer;
    QOpenGLBuffer m_indexBuffer;
    
    // Line rendering
    QOpenGLVertexArrayObject m_lineVao;
    QOpenGLBuffer m_lineBuffer;
    QOpenGLVertexArrayObject m_edgeVao;
    QOpenGLBuffer m_edgeBuffer;
    
    // Mesh data
    std::vector<float> m_vertices;
    std::vector<float> m_normals;
    std::vector<uint32_t> m_indices;
    std::vector<float> m_lineVertices;
    // Separate storage for mesh edge (wireframe) vertices so we can
    // control displaying them independently from curves/axes lines.
    std::vector<float> m_edgeVertices;
    
    // Camera state
    QMatrix4x4 m_projectionMatrix;
    QMatrix4x4 m_viewMatrix;
    QMatrix4x4 m_modelMatrix;
    
    float m_cameraDistance;
    float m_cameraYaw;
    float m_cameraPitch;
    QVector3D m_cameraTarget;
    
    // Mouse interaction
    QPoint m_lastMousePos;
    bool m_isRotating;
    bool m_isPanning;

    // Number of line vertices reserved for axes (so we can draw curves separately)
    int m_axesVertexCount = 0;
    
    // Rendering options
    bool m_showWireframe;
    bool m_showSurfaces;
    bool m_showAxes;
};

#endif // CADVIEWER_H
