#include "CADViewer.h"
#include "Loft.h"
#include <QDebug>
#include <cmath>

CADViewer::CADViewer(QWidget* parent)
    : QOpenGLWidget(parent)
    , m_vertexBuffer(QOpenGLBuffer::VertexBuffer)
    , m_normalBuffer(QOpenGLBuffer::VertexBuffer)
    , m_indexBuffer(QOpenGLBuffer::IndexBuffer)
    , m_lineBuffer(QOpenGLBuffer::VertexBuffer)
    , m_cameraDistance(20.0f)
    , m_gridBuffer(QOpenGLBuffer::VertexBuffer)
    , m_cameraYaw(45.0f)
    , m_cameraPitch(30.0f)
    , m_cameraTarget(0, 0, 0)
    , m_isRotating(false)
    , m_isPanning(false)
    , m_showWireframe(false)
    , m_showSurfaces(true)
    , m_showAxes(true)
{
    setFocusPolicy(Qt::StrongFocus);
}

CADViewer::~CADViewer() {
    makeCurrent();
    m_vao.destroy();
    m_lineVao.destroy();
    m_edgeVao.destroy();
    m_vertexBuffer.destroy();
    m_normalBuffer.destroy();
    m_indexBuffer.destroy();
    m_lineBuffer.destroy();
    m_edgeBuffer.destroy();
    doneCurrent();
}

void CADViewer::initializeGL() {
    initializeOpenGLFunctions();
    
    // Slightly brighter background so geometry and grid are visible
    // Very light bluish grey background requested by user
    glClearColor(0.92f, 0.94f, 0.97f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    // Setup shaders first (bind attribute locations)
    setupShaders();

    // Setup grid VBO/VAO
    m_gridVao.create();
    m_gridBuffer.create();
    uploadGridData();
    
    // Setup VAO for triangles
    m_vao.create();
    m_vao.bind();
    
    m_vertexBuffer.create();
    m_normalBuffer.create();
    m_indexBuffer.create();
    
    m_vao.release();
    
    // Setup VAO for lines
    m_lineVao.create();
    m_lineVao.bind();
    m_lineBuffer.create();
    m_lineVao.release();

    // VAO/VBO for mesh edges (wireframe) kept separate so we can
    // toggle mesh wireframe display independently from curves.
    m_edgeVao.create();
    m_edgeBuffer.create();
    
    // Add default axes
    if (m_showAxes) {
        CADLib::Mesh axes = CADLib::MeshGenerator::generateAxes(5.0);
        m_lineVertices.insert(m_lineVertices.end(), axes.vertices.begin(), axes.vertices.end());
        m_axesVertexCount = static_cast<int>(axes.vertices.size() / 3);
    }
    
    uploadMeshData();
}

void CADViewer::setupShaders() {
    m_shaderProgram = std::make_unique<QOpenGLShaderProgram>();
    // Bind attribute locations so we can use numeric locations (0=position,1=normal)
    m_shaderProgram->bindAttributeLocation("position", 0);
    m_shaderProgram->bindAttributeLocation("normal", 1);

    // Vertex shader
    const char* vertexShaderSource = R"(
        #version 120
        attribute vec3 position;
        attribute vec3 normal;
        
        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;
        uniform mat3 normalMatrix;
        
        varying vec3 fragNormal;
        varying vec3 fragPosition;
        
        void main() {
            fragPosition = vec3(model * vec4(position, 1.0));
            fragNormal = normalMatrix * normal;
            gl_Position = projection * view * model * vec4(position, 1.0);
        }
    )";
    
    // Fragment shader
    const char* fragmentShaderSource = R"(
        #version 120
        varying vec3 fragNormal;
        varying vec3 fragPosition;
        
        uniform vec3 lightPos;
        uniform vec3 viewPos;
        uniform vec3 objectColor;
        uniform bool unlit;
        
        void main() {
            if (unlit) {
                gl_FragColor = vec4(objectColor, 1.0);
                return;
            }
            vec3 norm = fragNormal;
            if (length(norm) < 1e-4) {
                norm = vec3(0.0, 0.0, 1.0);
            } else {
                norm = normalize(norm);
            }
            vec3 lightDir = normalize(lightPos - fragPosition);
            
            // Ambient (boosted for better visibility)
            float ambientStrength = 0.6;
            vec3 ambient = ambientStrength * vec3(1.0);
            
            // Diffuse
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * vec3(1.0);
            
            // Specular
            float specularStrength = 0.5;
            vec3 viewDir = normalize(viewPos - fragPosition);
            vec3 reflectDir = reflect(-lightDir, norm);
            float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
            vec3 specular = specularStrength * spec * vec3(1.0);
            
            vec3 result = (ambient + diffuse + specular) * objectColor;
                gl_FragColor = vec4(result, 1.0);
        }
    )";
    
    m_shaderProgram->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_shaderProgram->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_shaderProgram->link();
}

void CADViewer::resizeGL(int w, int h) {
    glViewport(0, 0, w, h);
    updateProjectionMatrix();
}

QVector3D CADViewer::getCameraPosition() const {
    float yawRad = qDegreesToRadians(m_cameraYaw);
    float pitchRad = qDegreesToRadians(m_cameraPitch);
    
    QVector3D position;
    position.setX(m_cameraDistance * std::cos(pitchRad) * std::cos(yawRad));
    position.setY(m_cameraDistance * std::cos(pitchRad) * std::sin(yawRad));
    position.setZ(m_cameraDistance * std::sin(pitchRad));
    
    return position + m_cameraTarget;
}

void CADViewer::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    updateViewMatrix();

    m_shaderProgram->bind();
    m_shaderProgram->setUniformValue("projection", m_projectionMatrix);
    m_shaderProgram->setUniformValue("view", m_viewMatrix);
    m_shaderProgram->setUniformValue("model", m_modelMatrix);
    m_shaderProgram->setUniformValue("normalMatrix", m_modelMatrix.normalMatrix());
    m_shaderProgram->setUniformValue("lightPos", getCameraPosition());
    m_shaderProgram->setUniformValue("viewPos", getCameraPosition());
    // Default: not unlit (surfaces/grid lit by default)
    m_shaderProgram->setUniformValue("unlit", false);

    // Draw world grid (always visible, subtle)
    // Use a brighter, high-contrast grid color so origin is visible
    // Draw grid as unlit medium grey
    m_shaderProgram->setUniformValue("unlit", true);
    m_shaderProgram->setUniformValue("objectColor", QVector3D(0.6f, 0.6f, 0.6f));
    m_gridVao.bind();
    glLineWidth(1.0f);
    glDrawArrays(GL_LINES, 0, m_gridLineCount);
    m_gridVao.release();
    m_shaderProgram->setUniformValue("unlit", false);

    // Draw axes (thicker, colored) and make them unlit so colors remain constant
    if (m_showAxes) {
        m_shaderProgram->setUniformValue("unlit", true);
        m_lineVao.bind();
        glLineWidth(2.0f);
        m_shaderProgram->setUniformValue("objectColor", QVector3D(1.0f, 0.0f, 0.0f));
        glDrawArrays(GL_LINES, 0, 2); // X axis
        m_shaderProgram->setUniformValue("objectColor", QVector3D(0.0f, 1.0f, 0.0f));
        glDrawArrays(GL_LINES, 2, 2); // Y axis
        m_shaderProgram->setUniformValue("objectColor", QVector3D(0.0f, 0.0f, 1.0f));
        glDrawArrays(GL_LINES, 4, 2); // Z axis
        m_lineVao.release();
        m_shaderProgram->setUniformValue("unlit", false);
    }

    // Draw mesh geometry (lit)
    if (m_showSurfaces && !m_indices.empty()) {
        m_shaderProgram->setUniformValue("objectColor", QVector3D(0.5f, 0.7f, 0.9f));
        m_vao.bind();
        glDrawElements(GL_TRIANGLES, m_indices.size(), GL_UNSIGNED_INT, 0);
        m_vao.release();
    }

    // Draw mesh edges (wireframe) only if enabled. Edges are stored separately.
    if (m_showWireframe && !m_edgeVertices.empty()) {
        m_shaderProgram->setUniformValue("unlit", false);
        m_shaderProgram->setUniformValue("objectColor", QVector3D(0.3f, 0.3f, 0.3f));
        m_edgeVao.bind();
        glLineWidth(1.5f);
        glDrawArrays(GL_LINES, 0, m_edgeVertices.size() / 3);
        m_edgeVao.release();
    }

    // Draw curves (always visible) in constant light green and unlit
    if (!m_lineVertices.empty()) {
        m_shaderProgram->setUniformValue("unlit", true);
        m_shaderProgram->setUniformValue("objectColor", QVector3D(0.6f, 0.95f, 0.6f));
        m_lineVao.bind();
        glLineWidth(1.5f);
        // skip axes at the start of the buffer
        int total = static_cast<int>(m_lineVertices.size() / 3);
        int start = m_axesVertexCount;
        if (total > start) {
            glDrawArrays(GL_LINES, start, total - start);
        }
        m_lineVao.release();
        // restore unlit = false for any subsequent lit draws
        m_shaderProgram->setUniformValue("unlit", false);
    }

    m_shaderProgram->release();

}

void CADViewer::updateProjectionMatrix() {
    m_projectionMatrix.setToIdentity();
    float aspect = float(width()) / float(height() ? height() : 1);
    m_projectionMatrix.perspective(45.0f, aspect, 0.1f, 1000.0f);
}

void CADViewer::updateViewMatrix() {
    m_viewMatrix.setToIdentity();
    QVector3D cameraPos = getCameraPosition();
    m_viewMatrix.lookAt(cameraPos, m_cameraTarget, QVector3D(0, 0, 1));
}

void CADViewer::uploadMeshData() {
    makeCurrent();
    
    // Upload triangle data
    if (!m_vertices.empty()) {
        m_vao.bind();

        m_vertexBuffer.bind();
        m_vertexBuffer.allocate(m_vertices.data(), m_vertices.size() * sizeof(float));
        // Ensure program attribute bindings are available
        m_shaderProgram->bind();
        m_shaderProgram->enableAttributeArray(0);
        m_shaderProgram->setAttributeBuffer(0, GL_FLOAT, 0, 3);

        m_normalBuffer.bind();
        m_normalBuffer.allocate(m_normals.data(), m_normals.size() * sizeof(float));
        m_shaderProgram->enableAttributeArray(1);
        m_shaderProgram->setAttributeBuffer(1, GL_FLOAT, 0, 3);

        m_indexBuffer.bind();
        m_indexBuffer.allocate(m_indices.data(), m_indices.size() * sizeof(uint32_t));

        m_vao.release();
        m_shaderProgram->release();
    }
    
    // Upload line data
    if (!m_lineVertices.empty()) {
        m_lineVao.bind();

        m_lineBuffer.bind();
        m_lineBuffer.allocate(m_lineVertices.data(), m_lineVertices.size() * sizeof(float));
        m_shaderProgram->bind();
        m_shaderProgram->enableAttributeArray(0);
        m_shaderProgram->setAttributeBuffer(0, GL_FLOAT, 0, 3);
        m_shaderProgram->setAttributeBuffer(1, GL_FLOAT, 0, 3); // Reuse position as normal for lines
        m_shaderProgram->release();

        m_lineVao.release();
    }
    
    // Upload edge (wireframe) data into its own VAO/VBO
    if (!m_edgeVertices.empty()) {
        m_edgeVao.bind();

        m_edgeBuffer.bind();
        m_edgeBuffer.allocate(m_edgeVertices.data(), m_edgeVertices.size() * sizeof(float));
        m_shaderProgram->bind();
        m_shaderProgram->enableAttributeArray(0);
        m_shaderProgram->setAttributeBuffer(0, GL_FLOAT, 0, 3);
        m_shaderProgram->setAttributeBuffer(1, GL_FLOAT, 0, 3); // reuse position as normal
        m_shaderProgram->release();

        m_edgeVao.release();
    }
    doneCurrent();
}

// Geometry addition methods
void CADViewer::addMesh(const CADLib::Mesh& mesh) {
    uint32_t baseIndex = m_vertices.size() / 3;
    
    m_vertices.insert(m_vertices.end(), mesh.vertices.begin(), mesh.vertices.end());
    m_normals.insert(m_normals.end(), mesh.normals.begin(), mesh.normals.end());
    
    for (uint32_t idx : mesh.indices) {
        m_indices.push_back(idx + baseIndex);
    }
    
    // Add edges for wireframe
    auto edges = mesh.generateEdges();
    m_edgeVertices.insert(m_edgeVertices.end(), edges.begin(), edges.end());
    
    uploadMeshData();
    update();
}

void CADViewer::addSurface(const CADLib::Surface& surface, int uSamples, int vSamples) {
    CADLib::Mesh mesh = CADLib::MeshGenerator::tessellate(surface, uSamples, vSamples);
    addMesh(mesh);
}

void CADViewer::addCurve(const CADLib::Curve& curve, int samples) {
    CADLib::Mesh mesh = CADLib::MeshGenerator::generateCurve(curve, samples);
    // Convert ordered curve vertices into line segments (pairs) so GL_LINES
    // renders a continuous polyline instead of disconnected segments.
    size_t vertCount = mesh.vertices.size() / 3;
    if (vertCount >= 2) {
        for (size_t i = 0; i + 1 < vertCount; ++i) {
            // v_i -> v_{i+1}
            m_lineVertices.push_back(mesh.vertices[i*3 + 0]);
            m_lineVertices.push_back(mesh.vertices[i*3 + 1]);
            m_lineVertices.push_back(mesh.vertices[i*3 + 2]);

            m_lineVertices.push_back(mesh.vertices[(i+1)*3 + 0]);
            m_lineVertices.push_back(mesh.vertices[(i+1)*3 + 1]);
            m_lineVertices.push_back(mesh.vertices[(i+1)*3 + 2]);
        }
    }
    uploadMeshData();
    update();
}

void CADViewer::addCircle(const CADLib::Circle& circle, int segments) {
    CADLib::Mesh mesh = CADLib::MeshGenerator::generateCircle(circle, segments, false);
    // Convert perimeter vertices into line segments for GL_LINES (close the loop)
    size_t vertCount = mesh.vertices.size() / 3;
    if (vertCount >= 2) {
        for (size_t i = 0; i < vertCount; ++i) {
            size_t next = (i + 1) % vertCount;
            m_lineVertices.push_back(mesh.vertices[i*3 + 0]);
            m_lineVertices.push_back(mesh.vertices[i*3 + 1]);
            m_lineVertices.push_back(mesh.vertices[i*3 + 2]);

            m_lineVertices.push_back(mesh.vertices[next*3 + 0]);
            m_lineVertices.push_back(mesh.vertices[next*3 + 1]);
            m_lineVertices.push_back(mesh.vertices[next*3 + 2]);
        }
    }
    uploadMeshData();
    update();
}

void CADViewer::addPlaneGrid(const CADLib::Plane& plane, double size, int divisions) {
    CADLib::Mesh mesh = CADLib::MeshGenerator::generatePlaneGrid(plane, size, divisions);
    m_lineVertices.insert(m_lineVertices.end(), mesh.vertices.begin(), mesh.vertices.end());
    uploadMeshData();
    update();
}

void CADViewer::clearGeometry() {
    m_vertices.clear();
    m_normals.clear();
    m_indices.clear();
    m_lineVertices.clear();
    m_edgeVertices.clear();
    
    // Re-add axes
    if (m_showAxes) {
        CADLib::Mesh axes = CADLib::MeshGenerator::generateAxes(5.0);
        m_lineVertices.insert(m_lineVertices.end(), axes.vertices.begin(), axes.vertices.end());
        m_axesVertexCount = static_cast<int>(axes.vertices.size() / 3);
    }
    
    uploadMeshData();
    update();
}

// Camera controls
void CADViewer::resetCamera() {
    m_cameraDistance = 20.0f;
    m_cameraYaw = 45.0f;
    m_cameraPitch = 30.0f;
    // m_cameraTarget should be set by the example before calling resetCamera
    update();
}

void CADViewer::setCameraTarget(const QVector3D& target) {
    m_cameraTarget = target;
    update();
}

void CADViewer::setViewDistance(float distance) {
    m_cameraDistance = distance;
    update();
}

// Mouse interaction
void CADViewer::mousePressEvent(QMouseEvent* event) {
    m_lastMousePos = event->pos();
    
    if (event->button() == Qt::LeftButton) {
        m_isRotating = true;
    } else if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        m_isPanning = true;
    }
}

void CADViewer::mouseMoveEvent(QMouseEvent* event) {
    QPoint delta = event->pos() - m_lastMousePos;
    m_lastMousePos = event->pos();
    
    if (m_isRotating) {
        m_cameraYaw += delta.x() * 0.5f;
        m_cameraPitch += delta.y() * 0.5f;
        
        // Clamp pitch
        m_cameraPitch = qBound(-89.0f, m_cameraPitch, 89.0f);
        
        update();
    } else if (m_isPanning) {
        float panSpeed = m_cameraDistance * 0.001f;
        
        float yawRad = qDegreesToRadians(m_cameraYaw);
        QVector3D right(std::cos(yawRad + M_PI/2), std::sin(yawRad + M_PI/2), 0);
        QVector3D up(0, 0, 1);
        
        m_cameraTarget -= right * delta.x() * panSpeed;
        m_cameraTarget += up * delta.y() * panSpeed;
        
        update();
    }
}

void CADViewer::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_isRotating = false;
    } else if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        m_isPanning = false;
    }
}

void CADViewer::wheelEvent(QWheelEvent* event) {
    float delta = event->angleDelta().y();
    m_cameraDistance *= (1.0f - delta * 0.001f);
    m_cameraDistance = qBound(1.0f, m_cameraDistance, 500.0f);
    update();
}
// Upload grid lines to VBO/VAO
void CADViewer::uploadGridData() {
    // Generate grid lines in X-Y plane
    // 10x10 world grid with 10 divisions (step = 1.0)
    const float gridSize = 10.0f;
    const int gridDivs = 10;
    const float step = gridSize / gridDivs; // =1
    const float half = gridSize * 0.5f;     // =5
    const int halfDivs = gridDivs / 2;      // iterate -5..5 to center grid
    std::vector<float> gridVerts;
    // Grid lines
    for (int i = -halfDivs; i <= halfDivs; ++i) {
        float x = i * step;
        // Lines parallel to Y
        gridVerts.push_back(x); gridVerts.push_back(-half); gridVerts.push_back(0.0f);
        gridVerts.push_back(x); gridVerts.push_back( half); gridVerts.push_back(0.0f);
        // Lines parallel to X
        gridVerts.push_back(-half); gridVerts.push_back(x); gridVerts.push_back(0.0f);
        gridVerts.push_back( half); gridVerts.push_back(x); gridVerts.push_back(0.0f);
    }
    m_gridLineCount = gridVerts.size() / 3;
    m_gridVao.bind();
    m_gridBuffer.bind();
    m_gridBuffer.setUsagePattern(QOpenGLBuffer::StaticDraw);
    m_gridBuffer.allocate(gridVerts.data(), static_cast<int>(gridVerts.size() * sizeof(float)));
    // Use the same attribute locations as other geometry (0 = position)
    m_shaderProgram->enableAttributeArray(0);
    m_shaderProgram->setAttributeBuffer(0, GL_FLOAT, 0, 3);
    m_gridBuffer.release();
    m_gridVao.release();
}