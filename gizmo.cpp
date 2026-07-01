#include "gizmo.hpp"
#include "scene.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>

Gizmo::Gizmo() {}
Gizmo::~Gizmo() {}

void Gizmo::init() {
    createArrowMesh();
    createRingMesh();
    createCubeMesh();
}

// Simple cone + cylinder arrow pointing along +Y, to be rotated per axis
void Gizmo::createArrowMesh() {
    // Cylinder from y=0 to y=0.7, radius 0.03
    // Cone from y=0.7 to y=1.0, radius 0.08 at base
    int segs = 8;
    float cylH = 0.7f;
    float cylR = 0.03f;
    float coneH = 0.3f;
    float coneR = 0.08f;

    m_arrowVerts.clear();
    for (int i = 0; i < segs; ++i) {
        float a0 = 2.0f * glm::pi<float>() * float(i) / float(segs);
        float a1 = 2.0f * glm::pi<float>() * float(i + 1) / float(segs);

        glm::vec3 b0(cos(a0) * cylR, 0, sin(a0) * cylR);
        glm::vec3 b1(cos(a1) * cylR, 0, sin(a1) * cylR);
        glm::vec3 t0(cos(a0) * cylR, cylH, sin(a0) * cylR);
        glm::vec3 t1(cos(a1) * cylR, cylH, sin(a1) * cylR);

        glm::vec3 n;
        // Cylinder side
        n = computeFaceNormal(b0, b1, t1);
        m_arrowVerts.push_back({b0, {1,1,1}, n});
        m_arrowVerts.push_back({b1, {1,1,1}, n});
        m_arrowVerts.push_back({t1, {1,1,1}, n});
        n = computeFaceNormal(b0, t1, t0);
        m_arrowVerts.push_back({b0, {1,1,1}, n});
        m_arrowVerts.push_back({t1, {1,1,1}, n});
        m_arrowVerts.push_back({t0, {1,1,1}, n});

        // Cone
        glm::vec3 cb0(cos(a0) * coneR, cylH, sin(a0) * coneR);
        glm::vec3 cb1(cos(a1) * coneR, cylH, sin(a1) * coneR);
        glm::vec3 tip(0, cylH + coneH, 0);
        n = computeFaceNormal(cb0, cb1, tip);
        m_arrowVerts.push_back({cb0, {1,1,1}, n});
        m_arrowVerts.push_back({cb1, {1,1,1}, n});
        m_arrowVerts.push_back({tip, {1,1,1}, n});
    }
    m_arrowMesh.upload(m_arrowVerts);
}

void Gizmo::createRingMesh() {
    // Simple torus ring: major radius 0.85, minor radius 0.03
    int majSegs = 32;
    int minSegs = 8;
    float majR = 0.85f;
    float minR = 0.03f;
    m_ringVerts.clear();

    for (int i = 0; i < majSegs; ++i) {
        float a0 = 2.0f * glm::pi<float>() * float(i) / float(majSegs);
        float a1 = 2.0f * glm::pi<float>() * float(i + 1) / float(majSegs);
        for (int j = 0; j < minSegs; ++j) {
            float b0 = 2.0f * glm::pi<float>() * float(j) / float(minSegs);
            float b1 = 2.0f * glm::pi<float>() * float(j + 1) / float(minSegs);

            auto ringPt = [&](float a, float b) -> glm::vec3 {
                float r = majR + minR * cos(b);
                return glm::vec3(r * cos(a), minR * sin(b), r * sin(a));
            };

            glm::vec3 p00 = ringPt(a0, b0);
            glm::vec3 p10 = ringPt(a1, b0);
            glm::vec3 p01 = ringPt(a0, b1);
            glm::vec3 p11 = ringPt(a1, b1);

            glm::vec3 n = computeFaceNormal(p00, p10, p11);
            m_ringVerts.push_back({p00, {1,1,1}, n});
            m_ringVerts.push_back({p10, {1,1,1}, n});
            m_ringVerts.push_back({p11, {1,1,1}, n});
            n = computeFaceNormal(p00, p11, p01);
            m_ringVerts.push_back({p00, {1,1,1}, n});
            m_ringVerts.push_back({p11, {1,1,1}, n});
            m_ringVerts.push_back({p01, {1,1,1}, n});
        }
    }
    m_ringMesh.upload(m_ringVerts);
}

void Gizmo::createCubeMesh() {
    float s = 0.08f;
    std::vector<Vertex> verts;
    auto cube = createBox(glm::vec3(0, 0.92f, 0), glm::vec3(s * 2));
    verts = cube.vertices;
    for (auto& v : verts) v.color = {1,1,1};
    m_cubeVerts = verts;
    m_cubeMesh.upload(m_cubeVerts);
}

float Gizmo::gizmoScreenSize(const glm::vec3& pos, const glm::mat4& view, const glm::mat4& proj) const {
    glm::vec4 clip = proj * view * glm::vec4(pos, 1.0f);
    float depth = clip.w;
    // Keep gizmo roughly 0.12 of screen height
    return depth * 0.12f;
}

static glm::mat4 axisRotation(GizmoAxis axis) {
    switch (axis) {
        case GizmoAxis::X:  return glm::rotate(glm::mat4(1), glm::radians(-90.0f), glm::vec3(0, 0, 1));
        case GizmoAxis::Y:  return glm::mat4(1);
        case GizmoAxis::Z:  return glm::rotate(glm::mat4(1), glm::radians(90.0f), glm::vec3(1, 0, 0));
        default: return glm::mat4(1);
    }
}

static glm::vec3 axisColor(GizmoAxis axis, bool highlight) {
    float bright = highlight ? 1.5f : 1.0f;
    switch (axis) {
        case GizmoAxis::X: return glm::vec3(0.9f, 0.2f, 0.2f) * bright;
        case GizmoAxis::Y: return glm::vec3(0.2f, 0.9f, 0.2f) * bright;
        case GizmoAxis::Z: return glm::vec3(0.2f, 0.4f, 0.9f) * bright;
        default: return glm::vec3(1);
    }
}

void Gizmo::render(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& position,
                   const glm::quat& rotation, Tool tool, GizmoAxis highlightAxis) {
    float size = gizmoScreenSize(position, view, proj);
    glm::mat4 baseModel = glm::translate(glm::mat4(1), position) * glm::mat4_cast(rotation);
    glm::mat4 scaleM = glm::scale(glm::mat4(1), glm::vec3(size));

    if (tool == Tool::Move) {
        // 3 colored arrows
        for (int a = 0; a < 3; ++a) {
            GizmoAxis ax = static_cast<GizmoAxis>(a);
            glm::mat4 model = baseModel * axisRotation(ax) * scaleM;
            // Temporarily color the arrow
            glm::vec3 col = axisColor(ax, highlightAxis == ax);
            auto coloredVerts = m_arrowVerts;
            for (auto& v : coloredVerts) v.color = col;
            GpuMesh tempMesh;
            tempMesh.upload(coloredVerts);
            tempMesh.draw();
        }
    } else if (tool == Tool::Rotate) {
        // 3 colored rings
        for (int a = 0; a < 3; ++a) {
            GizmoAxis ax = static_cast<GizmoAxis>(a);
            glm::mat4 model = baseModel * axisRotation(ax) * scaleM;
            glm::vec3 col = axisColor(ax, highlightAxis == ax);
            auto coloredVerts = m_ringVerts;
            for (auto& v : coloredVerts) v.color = col;
            GpuMesh tempMesh;
            tempMesh.upload(coloredVerts);
            tempMesh.draw();
        }
    } else if (tool == Tool::Scale) {
        // 3 colored cubes at arrow tips
        for (int a = 0; a < 3; ++a) {
            GizmoAxis ax = static_cast<GizmoAxis>(a);
            glm::mat4 model = baseModel * axisRotation(ax) * scaleM;
            glm::vec3 col = axisColor(ax, highlightAxis == ax);
            auto coloredVerts = m_cubeVerts;
            for (auto& v : coloredVerts) v.color = col;
            GpuMesh tempMesh;
            tempMesh.upload(coloredVerts);
            tempMesh.draw();
        }
    }
}

glm::vec3 Gizmo::axisDirection(GizmoAxis axis, const glm::quat& rotation) const {
    glm::vec3 dir;
    switch (axis) {
        case GizmoAxis::X: dir = glm::vec3(1,0,0); break;
        case GizmoAxis::Y: dir = glm::vec3(0,1,0); break;
        case GizmoAxis::Z: dir = glm::vec3(0,0,1); break;
        default: return glm::vec3(0);
    }
    return glm::normalize(rotation * dir);
}

GizmoAxis Gizmo::pickAxis(const glm::vec3& rayOrigin, const glm::vec3& rayDir,
                           const glm::vec3& gizmoPos, const glm::quat& gizmoRot,
                           const glm::mat4& view, const glm::mat4& proj, Tool tool) {
    float size = gizmoScreenSize(gizmoPos, view, proj);
    // Test each axis with a simple sphere/capsule around the arrow/ring
    float threshold = size * 0.15f; // picking radius in world units

    GizmoAxis best = GizmoAxis::None;
    float bestDist = std::numeric_limits<float>::max();

    for (int a = 0; a < 3; ++a) {
        GizmoAxis ax = static_cast<GizmoAxis>(a);
        glm::vec3 dir = axisDirection(ax, gizmoRot);

        if (tool == Tool::Move) {
            // Arrow: capsule from gizmoPos to gizmoPos + dir * size
            glm::vec3 tip = gizmoPos + dir * size;
            // Test against axis line segment
            glm::vec3 closest = gizmoPos + dir * glm::clamp(glm::dot(rayOrigin - gizmoPos, dir), 0.0f, size);
            // Also test the handle part (first 70% of arrow)
            glm::vec3 midPoint = gizmoPos + dir * size * 0.5f;

            // Sphere test at mid and tip
            for (const auto& pt : {midPoint, tip}) {
                glm::vec3 oc = rayOrigin - pt;
                float b = glm::dot(oc, rayDir);
                float c = glm::dot(oc, oc) - threshold * threshold;
                float disc = b*b - c;
                if (disc > 0) {
                    float t = -b - sqrt(disc);
                    if (t > 0 && t < bestDist) {
                        bestDist = t;
                        best = ax;
                    }
                }
            }
        } else if (tool == Tool::Rotate) {
            // Ring: test against a torus
            glm::vec3 ringCenter = gizmoPos;
            float ringR = size * 0.85f;
            // Simplified: test against sphere at ring distance along axis
            glm::vec3 perpDir = glm::normalize(glm::cross(dir, glm::vec3(0,1,0)));
            if (glm::length(perpDir) < 0.1f) perpDir = glm::normalize(glm::cross(dir, glm::vec3(1,0,0)));
            glm::vec3 pt = ringCenter + perpDir * ringR;

            glm::vec3 oc = rayOrigin - pt;
            float b = glm::dot(oc, rayDir);
            float c = glm::dot(oc, oc) - threshold * threshold;
            float disc = b*b - c;
            if (disc > 0) {
                float t = -b - sqrt(disc);
                if (t > 0 && t < bestDist) {
                    bestDist = t;
                    best = ax;
                }
            }
        } else if (tool == Tool::Scale) {
            // Cube at arrow tip
            glm::vec3 tip = gizmoPos + dir * size;
            glm::vec3 oc = rayOrigin - tip;
            float b = glm::dot(oc, rayDir);
            float c = glm::dot(oc, oc) - threshold * threshold;
            float disc = b*b - c;
            if (disc > 0) {
                float t = -b - sqrt(disc);
                if (t > 0 && t < bestDist) {
                    bestDist = t;
                    best = ax;
                }
            }
        }
    }
    return best;
}
