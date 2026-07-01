#pragma once

#include "mesh.hpp"
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <memory>
#include <functional>

struct SceneObject {
    std::string name;
    std::shared_ptr<GpuMesh> gpuMesh;
    std::vector<Vertex> vertices;   // CPU copy for raycasting and painting
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};       // Euler angles in degrees
    glm::vec3 scale{1.0f};
    bool visible = true;
    bool castShadow = true;
    bool wireframe = false;

    glm::mat4 modelMatrix() const;
    std::vector<glm::vec3> faceCenters() const;
    int faceCount() const { return static_cast<int>(vertices.size()) / 3; }

    // Face helpers
    void setFaceColor(int faceIdx, const glm::vec3& color);
    glm::vec3 getFaceColor(int faceIdx) const;
    void getFaceVertices(int faceIdx, glm::vec3& v0, glm::vec3& v1, glm::vec3& v2) const;
};

struct MeshPrimitive {
    std::vector<Vertex> vertices;
    glm::vec3 center;
};

// Primitive generators
MeshPrimitive createBox(const glm::vec3& center = glm::vec3(0), const glm::vec3& size = glm::vec3(1));
MeshPrimitive createSphere(const glm::vec3& center = glm::vec3(0), float radius = 0.6f, int segments = 12, int rings = 8);
MeshPrimitive createCylinder(const glm::vec3& center = glm::vec3(0), float radius = 0.5f, float height = 1.2f, int segments = 10);
MeshPrimitive createCone(const glm::vec3& center = glm::vec3(0), float radius = 0.55f, float height = 1.3f, int segments = 10);
MeshPrimitive createPlane(const glm::vec3& center = glm::vec3(0), float size = 1.2f);

// Default color palette
extern const std::vector<glm::vec3> kDefaultPalette;

class Scene {
public:
    using ChangeCallback = std::function<void()>;

    Scene();
    Scene(const Scene&) = default;
    Scene& operator=(const Scene&) = default;

    int addObject(const std::string& name, const std::vector<Vertex>& vertices,
                  const glm::vec3& pos = glm::vec3(0), const glm::vec3& rot = glm::vec3(0),
                  const glm::vec3& scl = glm::vec3(1));

    void removeObject(int index);
    void clear();
    SceneObject& getObject(int index);
    const SceneObject& getObject(int index) const;
    int objectCount() const { return static_cast<int>(m_objects.size()); }
    const std::vector<SceneObject>& objects() const { return m_objects; }
    std::vector<SceneObject>& objects() { return m_objects; }

    void setWireframe(bool wf);
    bool isWireframe() const { return m_wireframe; }

    void setChangeCallback(ChangeCallback cb) { m_onChange = cb; }
    void notifyChanged() { if (m_onChange) m_onChange(); }

    // Raycast: returns {objectIndex, faceIndex, distance} or {-1,-1,0}
    struct HitResult {
        int objectIndex = -1;
        int faceIndex = -1;
        float distance = 0.0f;
        glm::vec3 point;
    };
    HitResult raycast(const glm::vec3& origin, const glm::vec3& dir) const;

private:
    std::vector<SceneObject> m_objects;
    bool m_wireframe = false;
    ChangeCallback m_onChange;
};
