#include "scene.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include <algorithm>
#include <limits>

const std::vector<glm::vec3> kDefaultPalette = {
    {0.91f, 0.27f, 0.38f}, // #e94560
    {1.00f, 0.65f, 0.01f}, // #ffa502
    {0.33f, 0.32f, 0.93f}, // #5352ed
    {0.48f, 0.93f, 0.62f}, // #7bed9f
    {1.00f, 0.43f, 0.71f}, // #ff6eb4
    {0.12f, 0.56f, 1.00f}, // #1e90ff
    {0.93f, 0.51f, 0.93f}, // #ed82ed
    {0.00f, 0.81f, 0.82f}, // #00cfcf
    {1.00f, 0.82f, 0.35f}, // #ffd158
    {0.58f, 0.86f, 0.35f}, // #95db58
    {1.00f, 0.55f, 0.31f}, // #ff8c4f
    {0.53f, 0.80f, 0.98f}, // #87ceeb
};

static glm::vec3 randomColor() {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_int_distribution<int> dist(0, (int)kDefaultPalette.size() - 1);
    return kDefaultPalette[dist(rng)];
}

static float randomOffset(float range) {
    static std::mt19937 rng(std::random_device{}());
    static std::uniform_real_distribution<float> dist(-range, range);
    return dist(rng);
}

// --- SceneObject ---
glm::mat4 SceneObject::modelMatrix() const {
    glm::mat4 m(1.0f);
    m = glm::translate(m, position);
    m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0, 0, 1));
    m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0, 1, 0));
    m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1, 0, 0));
    m = glm::scale(m, scale);
    return m;
}

std::vector<glm::vec3> SceneObject::faceCenters() const {
    std::vector<glm::vec3> centers;
    for (int i = 0; i < faceCount(); ++i) {
        glm::vec3 v0, v1, v2;
        getFaceVertices(i, v0, v1, v2);
        centers.push_back((v0 + v1 + v2) / 3.0f);
    }
    return centers;
}

void SceneObject::setFaceColor(int faceIdx, const glm::vec3& color) {
    int base = faceIdx * 3;
    if (base + 2 < (int)vertices.size()) {
        vertices[base].color = color;
        vertices[base + 1].color = color;
        vertices[base + 2].color = color;
    }
}

glm::vec3 SceneObject::getFaceColor(int faceIdx) const {
    int base = faceIdx * 3;
    if (base < (int)vertices.size()) return vertices[base].color;
    return {1,1,1};
}

void SceneObject::getFaceVertices(int faceIdx, glm::vec3& v0, glm::vec3& v1, glm::vec3& v2) const {
    int base = faceIdx * 3;
    v0 = vertices[base].position;
    v1 = vertices[base + 1].position;
    v2 = vertices[base + 2].position;
}

// --- Primitive generators ---
static void addFace(std::vector<Vertex>& verts, const glm::vec3& v0, const glm::vec3& v1,
                    const glm::vec3& v2, const glm::vec3& color) {
    glm::vec3 n = computeFaceNormal(v0, v1, v2);
    verts.push_back({v0, color, n});
    verts.push_back({v1, color, n});
    verts.push_back({v2, color, n});
}

MeshPrimitive createBox(const glm::vec3& center, const glm::vec3& size) {
    std::vector<Vertex> verts;
    glm::vec3 h = size * 0.5f;

    auto c = [&](float x, float y, float z) { return center + glm::vec3(x * h.x, y * h.y, z * h.z); };

    glm::vec3 colors[6];
    for (int i = 0; i < 6; ++i) colors[i] = randomColor();

    // +X, -X, +Y, -Y, +Z, -Z
    addFace(verts, c(1,-1,1), c(1,-1,-1), c(1,1,-1), colors[0]); // +X (with proper winding)
    addFace(verts, c(1,1,-1), c(1,1,1), c(1,-1,1), colors[0]);
    addFace(verts, c(-1,1,1), c(-1,1,-1), c(-1,-1,-1), colors[1]); // -X
    addFace(verts, c(-1,-1,-1), c(-1,-1,1), c(-1,1,1), colors[1]);
    addFace(verts, c(-1,1,-1), c(1,1,-1), c(1,1,1), colors[2]); // +Y
    addFace(verts, c(1,1,1), c(-1,1,1), c(-1,1,-1), colors[2]);
    addFace(verts, c(-1,-1,-1), c(1,-1,-1), c(1,-1,1), colors[3]); // -Y
    addFace(verts, c(1,-1,1), c(-1,-1,1), c(-1,-1,-1), colors[3]);
    addFace(verts, c(1,-1,1), c(1,1,1), c(-1,1,1), colors[4]); // +Z
    addFace(verts, c(-1,1,1), c(-1,-1,1), c(1,-1,1), colors[4]);
    addFace(verts, c(-1,-1,-1), c(-1,1,-1), c(1,1,-1), colors[5]); // -Z
    addFace(verts, c(1,1,-1), c(1,-1,-1), c(-1,-1,-1), colors[5]);

    return {verts, center};
}

MeshPrimitive createSphere(const glm::vec3& center, float radius, int segments, int rings) {
    std::vector<Vertex> verts;
    for (int j = 0; j < rings; ++j) {
        float phi0 = glm::pi<float>() * float(j) / float(rings) - glm::half_pi<float>();
        float phi1 = glm::pi<float>() * float(j + 1) / float(rings) - glm::half_pi<float>();
        for (int i = 0; i < segments; ++i) {
            float theta0 = 2.0f * glm::pi<float>() * float(i) / float(segments);
            float theta1 = 2.0f * glm::pi<float>() * float(i + 1) / float(segments);

            glm::vec3 p00(cos(phi0) * cos(theta0), sin(phi0), cos(phi0) * sin(theta0));
            glm::vec3 p10(cos(phi1) * cos(theta0), sin(phi1), cos(phi1) * sin(theta0));
            glm::vec3 p01(cos(phi0) * cos(theta1), sin(phi0), cos(phi0) * sin(theta1));
            glm::vec3 p11(cos(phi1) * cos(theta1), sin(phi1), cos(phi1) * sin(theta1));

            p00 = center + p00 * radius;
            p10 = center + p10 * radius;
            p01 = center + p01 * radius;
            p11 = center + p11 * radius;

            glm::vec3 col = randomColor();
            addFace(verts, p00, p10, p11, col);
            addFace(verts, p00, p11, p01, col);
        }
    }
    return {verts, center};
}

MeshPrimitive createCylinder(const glm::vec3& center, float radius, float height, int segments) {
    std::vector<Vertex> verts;
    float hh = height * 0.5f;
    glm::vec3 topC = center + glm::vec3(0, hh, 0);
    glm::vec3 botC = center - glm::vec3(0, hh, 0);

    for (int i = 0; i < segments; ++i) {
        float a0 = 2.0f * glm::pi<float>() * float(i) / float(segments);
        float a1 = 2.0f * glm::pi<float>() * float(i + 1) / float(segments);

        glm::vec3 b0(cos(a0) * radius, -hh, sin(a0) * radius);
        glm::vec3 b1(cos(a1) * radius, -hh, sin(a1) * radius);
        glm::vec3 t0(cos(a0) * radius, hh, sin(a0) * radius);
        glm::vec3 t1(cos(a1) * radius, hh, sin(a1) * radius);

        b0 += center; b1 += center; t0 += center; t1 += center;

        glm::vec3 col = randomColor();
        // Side
        addFace(verts, b0, b1, t1, col);
        addFace(verts, b0, t1, t0, col);
        // Top cap
        addFace(verts, t0, t1, topC, col);
        // Bottom cap
        addFace(verts, b1, b0, botC, col);
    }
    return {verts, center};
}

MeshPrimitive createCone(const glm::vec3& center, float radius, float height, int segments) {
    std::vector<Vertex> verts;
    float hh = height * 0.5f;
    glm::vec3 tip = center + glm::vec3(0, hh, 0);
    glm::vec3 baseC = center - glm::vec3(0, hh, 0);

    for (int i = 0; i < segments; ++i) {
        float a0 = 2.0f * glm::pi<float>() * float(i) / float(segments);
        float a1 = 2.0f * glm::pi<float>() * float(i + 1) / float(segments);

        glm::vec3 b0(cos(a0) * radius, -hh, sin(a0) * radius);
        glm::vec3 b1(cos(a1) * radius, -hh, sin(a1) * radius);
        b0 += center; b1 += center;

        glm::vec3 col = randomColor();
        // Side
        addFace(verts, b0, b1, tip, col);
        // Base
        addFace(verts, b1, b0, baseC, col);
    }
    return {verts, center};
}

MeshPrimitive createPlane(const glm::vec3& center, float size) {
    std::vector<Vertex> verts;
    float h = size * 0.5f;
    glm::vec3 col = randomColor();
    glm::vec3 v0 = center + glm::vec3(-h, 0, -h);
    glm::vec3 v1 = center + glm::vec3(h, 0, -h);
    glm::vec3 v2 = center + glm::vec3(h, 0, h);
    glm::vec3 v3 = center + glm::vec3(-h, 0, h);
    addFace(verts, v0, v1, v2, col);
    addFace(verts, v0, v2, v3, col);
    return {verts, center};
}

// --- Scene ---
Scene::Scene() {}

int Scene::addObject(const std::string& name, const std::vector<Vertex>& vertices,
                     const glm::vec3& pos, const glm::vec3& rot, const glm::vec3& scl) {
    SceneObject obj;
    obj.name = name;
    obj.vertices = vertices;
    obj.position = pos;
    obj.rotation = rot;
    obj.scale = scl;
    obj.gpuMesh = std::make_shared<GpuMesh>();
    obj.gpuMesh->upload(vertices);
    obj.wireframe = false;
    m_objects.push_back(std::move(obj));
    return (int)m_objects.size() - 1;
}

void Scene::removeObject(int index) {
    if (index >= 0 && index < (int)m_objects.size()) {
        m_objects.erase(m_objects.begin() + index);
    }
}

void Scene::clear() {
    m_objects.clear();
}

SceneObject& Scene::getObject(int index) { return m_objects[index]; }
const SceneObject& Scene::getObject(int index) const { return m_objects[index]; }

void Scene::setWireframe(bool wf) {
    m_wireframe = wf;
    for (auto& obj : m_objects) obj.wireframe = wf;
}

// Ray-triangle intersection using Möller–Trumbore
static bool rayTriangleIntersect(const glm::vec3& orig, const glm::vec3& dir,
                                  const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2,
                                  float& t, bool cullBackface = true) {
    const float EPS = 1e-6f;
    glm::vec3 e1 = v1 - v0;
    glm::vec3 e2 = v2 - v0;
    glm::vec3 pvec = glm::cross(dir, e2);
    float det = glm::dot(e1, pvec);
    if (cullBackface) {
        if (det < EPS) return false;
    } else {
        if (std::abs(det) < EPS) return false;
    }
    float invDet = 1.0f / det;
    glm::vec3 tvec = orig - v0;
    float u = glm::dot(tvec, pvec) * invDet;
    if (u < 0.0f || u > 1.0f) return false;
    glm::vec3 qvec = glm::cross(tvec, e1);
    float v = glm::dot(dir, qvec) * invDet;
    if (v < 0.0f || u + v > 1.0f) return false;
    t = glm::dot(e2, qvec) * invDet;
    return t > EPS;
}

Scene::HitResult Scene::raycast(const glm::vec3& origin, const glm::vec3& dir) const {
    HitResult best;
    best.objectIndex = -1;
    best.faceIndex = -1;
    best.distance = std::numeric_limits<float>::max();

    for (int oi = 0; oi < (int)m_objects.size(); ++oi) {
        const auto& obj = m_objects[oi];
        if (!obj.visible) continue;

        glm::mat4 invModel = glm::inverse(obj.modelMatrix());
        glm::vec3 localOrig = glm::vec3(invModel * glm::vec4(origin, 1.0f));
        glm::vec3 localDir = glm::vec3(invModel * glm::vec4(dir, 0.0f));
        localDir = glm::normalize(localDir);

        for (int fi = 0; fi < obj.faceCount(); ++fi) {
            glm::vec3 v0, v1, v2;
            obj.getFaceVertices(fi, v0, v1, v2);
            float t;
            if (rayTriangleIntersect(localOrig, localDir, v0, v1, v2, t)) {
                if (t < best.distance) {
                    best.distance = t;
                    best.objectIndex = oi;
                    best.faceIndex = fi;
                    best.point = origin + dir * t;
                }
            }
        }
    }
    return best;
}
