#pragma once

#include "mesh.hpp"
#include "tools.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>

class Gizmo {
public:
    Gizmo();
    ~Gizmo();
    Gizmo(const Gizmo&) = delete;
    Gizmo& operator=(const Gizmo&) = delete;

    void init();
    void render(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& position,
                const glm::quat& rotation, Tool tool, GizmoAxis highlightAxis);

    // Detect which axis is under the mouse cursor
    GizmoAxis pickAxis(const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                       const glm::vec3& gizmoPos, const glm::quat& gizmoRot,
                       const glm::mat4& view, const glm::mat4& proj, Tool tool);

    // Get the drag direction in world space for a given axis
    glm::vec3 axisDirection(GizmoAxis axis, const glm::quat& rotation) const;

    float gizmoScreenSize(const glm::vec3& pos, const glm::mat4& view, const glm::mat4& proj) const;

private:
    void createArrowMesh();
    void createRingMesh();
    void createCubeMesh();

    GpuMesh m_arrowMesh;   // cone + cylinder for translate
    GpuMesh m_ringMesh;    // torus for rotate
    GpuMesh m_cubeMesh;    // cube for scale

    std::vector<Vertex> m_arrowVerts;
    std::vector<Vertex> m_ringVerts;
    std::vector<Vertex> m_cubeVerts;
};
