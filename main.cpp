#include "gl_core.hpp"
#include "renderer.hpp"
#include "mesh.hpp"
#include "scene.hpp"
#include "camera.hpp"
#include "tools.hpp"
#include "history.hpp"
#include "gizmo.hpp"
#include "ui.hpp"
#include "io.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <fstream>
#include <memory>
#include <chrono>
#include <cmath>
#include <cstdlib>

// Global app state
struct App {
    GLFWwindow* window = nullptr;
    int windowWidth = 1280;
    int windowHeight = 720;

    Scene scene;
    OrbitCamera camera;
    ToolSystem tools;
    History history;
    Gizmo gizmo;
    UI ui;

    // Shaders
    Shader meshShader;
    Shader gridShader;
    Shader highlightShader;
    Shader outlineShader;
    Shader shadowShader;
    Shader gizmoShader;
    Shader groundShader;

    // Shadow map
    std::unique_ptr<ShadowMap> shadowMap;

    // Grid mesh
    GpuMesh gridMesh;

    // Ground plane
    GpuMesh groundMesh;

    // Highlight mesh (created on demand for the hovered face)
    GpuMesh highlightMesh;
    bool highlightMeshValid = false;

    // Selection outline mesh (created on demand)
    GpuMesh outlineMesh;
    bool outlineMeshValid = false;
    int outlineObjectIndex = -1;

    // Mouse state
    glm::dvec2 lastMousePos{0};
    bool rightButtonDown = false;
    bool middleButtonDown = false;
    bool leftButtonDown = false;
    glm::dvec2 mouseOnPress{0};

    // Timing
    float deltaTime = 0.0f;
    double lastFrameTime = 0.0;

    // Welcome
    bool showWelcome = true;
    bool firstFrame = true;
};

// Forward declarations
static void framebufferSizeCallback(GLFWwindow* w, int width, int height);
static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
static void scrollCallback(GLFWwindow* w, double xoffset, double yoffset);
static void keyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
static void cursorPosCallback(GLFWwindow* w, double xpos, double ypos);

static App* g_app = nullptr;

// Helper for adding a face with per-vertex color
static void addFaceStatic(std::vector<Vertex>& verts, const glm::vec3& v0, const glm::vec3& v1,
                          const glm::vec3& v2, const glm::vec3& color) {
    glm::vec3 n = computeFaceNormal(v0, v1, v2);
    verts.push_back({v0, color, n});
    verts.push_back({v1, color, n});
    verts.push_back({v2, color, n});
}

// Random offset for spawning primitives
static float randomOffset(float range) {
    return (static_cast<float>(rand()) / RAND_MAX * 2.0f - 1.0f) * range;
}

// --- Grid mesh creation ---
static void createGridMesh(GpuMesh& mesh) {
    std::vector<Vertex> verts;
    int divisions = 20;
    float size = 20.0f;
    float y = -0.01f;
    glm::vec3 col1(0.227f, 0.227f, 0.353f); // #3a3a5a
    glm::vec3 col2(0.133f, 0.133f, 0.251f); // #222240

    for (int i = 0; i <= divisions; ++i) {
        float t = -size/2.0f + size * float(i) / float(divisions);
        glm::vec3 c = (i % 2 == 0) ? col1 : col2;
        // Line along X
        verts.push_back({{-size/2.0f, y, t}, c, {0,1,0}});
        verts.push_back({{size/2.0f, y, t}, c, {0,1,0}});
        // Line along Z
        verts.push_back({{t, y, -size/2.0f}, c, {0,1,0}});
        verts.push_back({{t, y, size/2.0f}, c, {0,1,0}});
    }
    mesh.upload(verts);
}

// --- Ground plane mesh ---
static void createGroundMesh(GpuMesh& mesh) {
    std::vector<Vertex> verts;
    float s = 15.0f;
    glm::vec3 n(0,1,0);
    verts.push_back({{-s, -0.02f, -s}, {1,1,1}, n});
    verts.push_back({{s, -0.02f, -s}, {1,1,1}, n});
    verts.push_back({{s, -0.02f, s}, {1,1,1}, n});
    verts.push_back({{-s, -0.02f, -s}, {1,1,1}, n});
    verts.push_back({{s, -0.02f, s}, {1,1,1}, n});
    verts.push_back({{-s, -0.02f, s}, {1,1,1}, n});
    mesh.upload(verts);
}

// --- Shader loading ---
static bool loadShaders(App& app) {
    bool ok = true;
    ok = ok && app.meshShader.compile("shaders/mesh.vert", "shaders/mesh.frag");
    ok = ok && app.gridShader.compile("shaders/grid.vert", "shaders/grid.frag");
    ok = ok && app.highlightShader.compile("shaders/highlight.vert", "shaders/highlight.frag");
    ok = ok && app.outlineShader.compile("shaders/outline.vert", "shaders/outline.frag");
    ok = ok && app.shadowShader.compile("shaders/shadow.vert", "shaders/shadow.frag");
    ok = ok && app.gizmoShader.compile("shaders/gizmo.vert", "shaders/gizmo.frag");
    ok = ok && app.groundShader.compile("shaders/ground.vert", "shaders/ground.frag");
    return ok;
}

// --- Scene helpers ---
static int addPrimitiveToScene(App& app, const std::string& type) {
    MeshPrimitive prim;
    glm::vec3 pos(randomOffset(1.5f), 0.6f + std::abs(randomOffset(0.5f)), randomOffset(1.5f));
    if (type == "Cube") prim = createBox(pos);
    else if (type == "Sphere") prim = createSphere(pos);
    else if (type == "Cylinder") prim = createCylinder(pos);
    else if (type == "Cone") prim = createCone(pos);
    else if (type == "Plane") prim = createPlane(pos);
    else return -1;

    int idx = app.scene.addObject(type, prim.vertices, glm::vec3(0), glm::vec3(0), glm::vec3(1));
    app.scene.getObject(idx).position = pos;
    return idx;
}

// --- Render passes ---
static void renderShadowPass(App& app) {
    app.shadowMap->bind();
    gl::Enable(GL_DEPTH_TEST);
    gl::CullFace(GL_FRONT); // Reduce peter-panning

    app.shadowShader.use();
    glm::mat4 lightProj = glm::ortho(-15.0f, 15.0f, -15.0f, 15.0f, 0.1f, 50.0f);
    glm::vec3 sunPos(8, 14, 6);
    glm::mat4 lightView = glm::lookAt(sunPos, glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    glm::mat4 lightSpace = lightProj * lightView;
    app.shadowShader.setMat4("uLightSpaceMatrix", lightSpace);

    for (int i = 0; i < app.scene.objectCount(); ++i) {
        const auto& obj = app.scene.objects()[i];
        if (!obj.visible || !obj.castShadow) continue;
        app.shadowShader.setMat4("uModel", obj.modelMatrix());
        obj.gpuMesh->draw();
    }

    gl::CullFace(GL_BACK);
    app.shadowMap->unbind();
}

static void renderScenePass(App& app) {
    int w = app.camera.viewportWidth();
    int h = app.camera.viewportHeight();
    gl::Viewport(0, 0, w, h);
    gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    gl::ClearColor(0.102f, 0.102f, 0.18f, 1.0f);
    gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl::Enable(GL_DEPTH_TEST);
    gl::DepthFunc(GL_LESS);

    glm::mat4 view = app.camera.viewMatrix();
    glm::mat4 proj = app.camera.projectionMatrix();
    glm::vec3 camPos = app.camera.position();

    // Mesh shader uniforms (shared)
    app.meshShader.use();
    app.meshShader.setMat4("uView", view);
    app.meshShader.setMat4("uProjection", proj);
    app.meshShader.setVec3("uCamPos", camPos);

    // Lighting
    app.meshShader.setVec3("uSunDir", glm::normalize(glm::vec3(-8, -14, -6)));
    app.meshShader.setVec3("uSunColor", glm::vec3(1, 1, 1));
    app.meshShader.setFloat("uSunIntensity", 2.5f);
    app.meshShader.setVec3("uAmbientColor", glm::vec3(1, 1, 1));
    app.meshShader.setFloat("uAmbientIntensity", 1.2f);
    app.meshShader.setVec3("uFillColor", glm::vec3(0.533f, 0.6f, 0.8f)); // #8899cc
    app.meshShader.setFloat("uFillIntensity", 0.8f);
    app.meshShader.setVec3("uRimColor", glm::vec3(1.0f, 0.867f, 0.8f)); // #ffddcc
    app.meshShader.setFloat("uRimIntensity", 0.5f);
    app.meshShader.setFloat("uRoughness", 0.4f);
    app.meshShader.setFloat("uMetalness", 0.02f);
    app.meshShader.setVec3("uFogColor", glm::vec3(0.102f, 0.102f, 0.18f));
    app.meshShader.setFloat("uFogNear", 20.0f);
    app.meshShader.setFloat("uFogFar", 80.0f);

    // Shadow
    glm::vec3 sunPos(8, 14, 6);
    glm::mat4 lightProj = glm::ortho(-15.0f, 15.0f, -15.0f, 15.0f, 0.1f, 50.0f);
    glm::mat4 lightView = glm::lookAt(sunPos, glm::vec3(0), glm::vec3(0, 1, 0));
    glm::mat4 lightSpace = lightProj * lightView;
    app.meshShader.setMat4("uLightSpaceMatrix", lightSpace);
    app.meshShader.setInt("uShadowMap", 1);

    app.shadowMap->bindTexture(1);

    // Render all meshes
    for (int i = 0; i < app.scene.objectCount(); ++i) {
        const auto& obj = app.scene.objects()[i];
        if (!obj.visible) continue;
        app.meshShader.setMat4("uModel", obj.modelMatrix());
        if (obj.wireframe) {
            gl::PolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            obj.gpuMesh->draw();
            gl::PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        } else {
            obj.gpuMesh->draw();
        }
    }

    // Ground plane
    gl::Enable(GL_BLEND);
    gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    gl::DepthMask(GL_FALSE);
    app.groundShader.use();
    app.groundShader.setMat4("uView", view);
    app.groundShader.setMat4("uProjection", proj);
    app.groundShader.setMat4("uModel", glm::mat4(1));
    app.groundShader.setMat4("uLightSpaceMatrix", lightSpace);
    app.groundShader.setFloat("uOpacity", 0.15f);
    app.groundShader.setInt("uShadowMap", 1);
    app.groundMesh.draw();
    gl::DepthMask(GL_TRUE);
    gl::Disable(GL_BLEND);

    // Grid
    gl::Enable(GL_BLEND);
    gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    app.gridShader.use();
    app.gridShader.setMat4("uView", view);
    app.gridShader.setMat4("uProjection", proj);
    app.gridShader.setVec3("uGridColor1", glm::vec3(0.227f, 0.227f, 0.353f));
    app.gridShader.setVec3("uGridColor2", glm::vec3(0.133f, 0.133f, 0.251f));
    app.gridShader.setFloat("uOpacity", 0.6f);
    gl::LineWidth(1.0f);
    app.gridMesh.drawLines();
    gl::Disable(GL_BLEND);

    // Selection outline
    if (app.tools.selectedObject >= 0 && app.tools.selectedObject < app.scene.objectCount()) {
        int selIdx = app.tools.selectedObject;
        const auto& obj = app.scene.objects()[selIdx];

        // Rebuild outline mesh if needed
        if (!app.outlineMeshValid || app.outlineObjectIndex != selIdx) {
            app.outlineMesh.upload(obj.vertices);
            app.outlineMeshValid = true;
            app.outlineObjectIndex = selIdx;
        }

        gl::Enable(GL_BLEND);
        gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        gl::DepthFunc(GL_LEQUAL);
        gl::PolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        gl::LineWidth(1.5f);

        app.outlineShader.use();
        app.outlineShader.setMat4("uView", view);
        app.outlineShader.setMat4("uProjection", proj);
        app.outlineShader.setMat4("uModel", obj.modelMatrix());
        app.outlineShader.setVec4("uOutlineColor", glm::vec4(1, 1, 1, 0.7f));
        app.outlineMesh.draw();

        gl::PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        gl::DepthFunc(GL_LESS);
        gl::Disable(GL_BLEND);
    }

    // Face highlight (paint mode)
    if (app.tools.currentTool == Tool::Paint && app.tools.hoveredObject >= 0 && app.tools.hoveredFace >= 0) {
        // Create highlight mesh for the hovered face
        const auto& obj = app.scene.objects()[app.tools.hoveredObject];
        glm::vec3 v0, v1, v2;
        obj.getFaceVertices(app.tools.hoveredFace, v0, v1, v2);

        std::vector<Vertex> hlVerts;
        hlVerts.push_back({v0, {1,1,1}, glm::vec3(0)});
        hlVerts.push_back({v1, {1,1,1}, glm::vec3(0)});
        hlVerts.push_back({v2, {1,1,1}, glm::vec3(0)});
        app.highlightMesh.upload(hlVerts);
        app.highlightMeshValid = true;

        gl::Enable(GL_BLEND);
        gl::BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        gl::DepthFunc(GL_LEQUAL);
        gl::DepthMask(GL_FALSE);

        app.highlightShader.use();
        app.highlightShader.setMat4("uView", view);
        app.highlightShader.setMat4("uProjection", proj);
        app.highlightShader.setMat4("uModel", obj.modelMatrix());
        app.highlightShader.setVec3("uHighlightColor", glm::vec3(1.0f, 0.867f, 0.0f)); // #ffdd00
        app.highlightShader.setFloat("uOpacity", 0.6f);
        app.highlightMesh.draw();

        gl::DepthMask(GL_TRUE);
        gl::DepthFunc(GL_LESS);
        gl::Disable(GL_BLEND);
    }

    // Gizmo
    if (app.tools.isTransformTool() && app.tools.selectedObject >= 0) {
        const auto& obj = app.scene.objects()[app.tools.selectedObject];
        gl::Disable(GL_DEPTH_TEST); // Draw on top
        app.gizmoShader.use();
        app.gizmoShader.setMat4("uView", view);
        app.gizmoShader.setMat4("uProjection", proj);
        glm::quat rot = glm::quat(glm::radians(obj.rotation));
        app.gizmo.render(view, proj, obj.position, rot, app.tools.currentTool, app.tools.activeAxis);
        gl::Enable(GL_DEPTH_TEST);
    }
}

// --- Raycasting helpers ---
static glm::vec3 screenToWorldRay(const glm::dvec2& mousePos, const OrbitCamera& cam) {
    float x = (2.0f * (float)mousePos.x) / cam.viewportWidth() - 1.0f;
    float y = 1.0f - (2.0f * (float)mousePos.y) / cam.viewportHeight();

    glm::mat4 invProj = glm::inverse(cam.projectionMatrix());
    glm::mat4 invView = glm::inverse(cam.viewMatrix());

    glm::vec4 clip(x, y, -1.0f, 1.0f);
    glm::vec4 eye = invProj * clip;
    eye = glm::vec4(eye.x, eye.y, -1.0f, 0.0f);
    glm::vec3 world = glm::vec3(invView * eye);
    return glm::normalize(world);
}

// --- Event handlers ---
static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(w, button, action, mods);
    App& app = *g_app;
    (void)mods;
    if (ImGui::GetIO().WantCaptureMouse) return;

    double x, y;
    glfwGetCursorPos(w, &x, &y);

    if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        app.rightButtonDown = (action == GLFW_PRESS);
    }
    if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
        app.middleButtonDown = (action == GLFW_PRESS);
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            app.leftButtonDown = true;
            app.mouseOnPress = {x, y};
            app.history.saveState();

            if (app.tools.isTransformTool() && app.tools.selectedObject >= 0) {
                // Check gizmo interaction
                glm::vec3 rayDir = screenToWorldRay({x, y}, app.camera);
                glm::vec3 rayOrigin = app.camera.position();
                const auto& obj = app.scene.objects()[app.tools.selectedObject];
                glm::quat rot = glm::quat(glm::radians(obj.rotation));

                GizmoAxis picked = app.gizmo.pickAxis(rayOrigin, rayDir, obj.position, rot,
                    app.camera.viewMatrix(), app.camera.projectionMatrix(), app.tools.currentTool);

                if (picked != GizmoAxis::None) {
                    app.tools.isDraggingGizmo = true;
                    app.tools.activeAxis = picked;
                    app.tools.dragStartObjectPos = obj.position;
                    app.tools.dragStartObjectRot = obj.rotation;
                    app.tools.dragStartObjectScale = obj.scale;
                    app.tools.dragStartMouseNDC = glm::vec2(
                        (2.0f * (float)x) / app.camera.viewportWidth() - 1.0f,
                        1.0f - (2.0f * (float)y) / app.camera.viewportHeight()
                    );
                    return;
                }
            }

            // Not gizmo - do selection
            glm::vec3 rayDir = screenToWorldRay({x, y}, app.camera);
            glm::vec3 rayOrigin = app.camera.position();

            if (app.tools.currentTool == Tool::Paint) {
                auto hit = app.scene.raycast(rayOrigin, rayDir);
                if (hit.objectIndex >= 0 && hit.faceIndex >= 0) {
                    // Paint the face
                    auto& obj = app.scene.objects()[hit.objectIndex];
                    obj.setFaceColor(hit.faceIndex, app.tools.paintColor);
                    obj.gpuMesh->updateVertices(obj.vertices);
                    app.outlineMeshValid = false; // invalidate outline
                    app.scene.notifyChanged();
                    app.ui.showToast("Face painted");
                }
            } else {
                auto hit = app.scene.raycast(rayOrigin, rayDir);
                if (hit.objectIndex >= 0) {
                    app.tools.selectedObject = hit.objectIndex;
                    app.outlineMeshValid = false;
                    app.outlineObjectIndex = -1;
                } else {
                    app.tools.selectedObject = -1;
                }
            }
        } else if (action == GLFW_RELEASE) {
            app.leftButtonDown = false;
            if (app.tools.isDraggingGizmo) {
                app.tools.isDraggingGizmo = false;
                app.tools.activeAxis = GizmoAxis::None;
                app.tools.gizmoJustReleased = true;
                app.scene.notifyChanged();
            }
        }
    }
}

static void scrollCallback(GLFWwindow* w, double xoffset, double yoffset) {
    ImGui_ImplGlfw_ScrollCallback(w, xoffset, yoffset);
    App& app = *g_app;
    (void)xoffset;
    if (ImGui::GetIO().WantCaptureMouse) return;
    app.camera.zoom((float)yoffset);
}

static void cursorPosCallback(GLFWwindow* w, double xpos, double ypos) {
    ImGui_ImplGlfw_CursorPosCallback(w, xpos, ypos);
    App& app = *g_app;
    if (app.rightButtonDown || app.middleButtonDown || app.leftButtonDown) {
        if (ImGui::GetIO().WantCaptureMouse) return;
    }
    glm::dvec2 current(xpos, ypos);
    glm::dvec2 delta = current - app.lastMousePos;

    if (app.rightButtonDown) {
        app.camera.orbit((float)delta.x, (float)delta.y);
    }
    if (app.middleButtonDown) {
        app.camera.pan((float)delta.x, (float)delta.y);
    }

    // Gizmo dragging
    if (app.tools.isDraggingGizmo && app.tools.selectedObject >= 0) {
        auto& obj = app.scene.objects()[app.tools.selectedObject];
        glm::vec3 axisDir = app.gizmo.axisDirection(app.tools.activeAxis, glm::quat(glm::radians(obj.rotation)));

        // Project mouse movement onto axis
        glm::vec2 currentNDC(
            (2.0f * (float)xpos) / app.camera.viewportWidth() - 1.0f,
            1.0f - (2.0f * (float)ypos) / app.camera.viewportHeight()
        );
        glm::vec2 deltaNDC = currentNDC - app.tools.dragStartMouseNDC;

        // Project axis onto screen
        glm::mat4 view = app.camera.viewMatrix();
        glm::mat4 proj = app.camera.projectionMatrix();
        glm::vec4 axisWorld(obj.position + axisDir, 1.0f);
        glm::vec4 axisClip = proj * view * axisWorld;
        glm::vec2 axisScreen(axisClip.x / axisClip.w, axisClip.y / axisClip.w);

        glm::vec4 originClip = proj * view * glm::vec4(obj.position, 1.0f);
        glm::vec2 originScreen(originClip.x / originClip.w, originClip.y / originClip.w);
        glm::vec2 axisOnScreen = axisScreen - originScreen;

        if (glm::length(axisOnScreen) > 0.001f) {
            axisOnScreen = glm::normalize(axisOnScreen);
            float amount = glm::dot(deltaNDC, axisOnScreen);

            if (app.tools.currentTool == Tool::Move) {
                obj.position = app.tools.dragStartObjectPos + axisDir * amount * 5.0f;
            } else if (app.tools.currentTool == Tool::Rotate) {
                float& rotAxis = (app.tools.activeAxis == GizmoAxis::X) ? obj.rotation.x :
                                 (app.tools.activeAxis == GizmoAxis::Y) ? obj.rotation.y : obj.rotation.z;
                rotAxis = app.tools.dragStartObjectRot[(int)app.tools.activeAxis] + amount * 100.0f;
            } else if (app.tools.currentTool == Tool::Scale) {
                glm::vec3 newScale = app.tools.dragStartObjectScale;
                float scaleAmount = 1.0f + amount * 2.0f;
                if (scaleAmount < 0.01f) scaleAmount = 0.01f;
                if (app.tools.activeAxis == GizmoAxis::X) newScale.x = app.tools.dragStartObjectScale.x * scaleAmount;
                else if (app.tools.activeAxis == GizmoAxis::Y) newScale.y = app.tools.dragStartObjectScale.y * scaleAmount;
                else newScale.z = app.tools.dragStartObjectScale.z * scaleAmount;
                obj.scale = newScale;
            }

            // Update GPU mesh with new vertex data (scaled positions)
            if (app.tools.currentTool == Tool::Scale) {
                // For scale, we need to rebuild the mesh geometry at the new scale
                // We'll use the model matrix for rendering, so scaling is handled there
                // No GPU update needed for simple scale
            }
            app.outlineMeshValid = false;
        }
    }

    // Hover detection for paint tool
    if (!app.tools.isDraggingGizmo && app.tools.currentTool == Tool::Paint) {
        glm::vec3 rayDir = screenToWorldRay(current, app.camera);
        glm::vec3 rayOrigin = app.camera.position();
        auto hit = app.scene.raycast(rayOrigin, rayDir);
        app.tools.hoveredObject = hit.objectIndex;
        app.tools.hoveredFace = hit.faceIndex;
    }

    app.lastMousePos = current;
}

static void keyCallback(GLFWwindow* w, int key, int scancode, int action, int mods) {
    ImGui_ImplGlfw_KeyCallback(w, key, scancode, action, mods);
    App& app = *g_app;
    if (ImGui::GetIO().WantCaptureKeyboard) return;
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;

    bool ctrl = (mods & GLFW_MOD_CONTROL) != 0;
    bool shift = (mods & GLFW_MOD_SHIFT) != 0;

    // Debounce repeats for most actions
    if (action == GLFW_REPEAT) return;

    if (!ctrl && !shift) {
        switch (key) {
            case GLFW_KEY_G: app.tools.setTool(Tool::Select); break;
            case GLFW_KEY_W: app.tools.setTool(Tool::Move); break;
            case GLFW_KEY_E: app.tools.setTool(Tool::Rotate); break;
            case GLFW_KEY_R: app.tools.setTool(Tool::Scale); break;
            case GLFW_KEY_P: app.tools.setTool(Tool::Paint); break;
            case GLFW_KEY_F:
                if (app.tools.selectedObject >= 0) {
                    const auto& obj = app.scene.objects()[app.tools.selectedObject];
                    app.camera.animateToTarget(obj.position, 4.0f, 0.6f);
                }
                break;
            case GLFW_KEY_DELETE:
            case GLFW_KEY_BACKSPACE:
            case GLFW_KEY_X:
                if (app.tools.selectedObject >= 0) {
                    app.history.saveState();
                    app.scene.removeObject(app.tools.selectedObject);
                    app.tools.selectedObject = -1;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                    app.ui.showToast("Object deleted");
                }
                break;
            case GLFW_KEY_ESCAPE:
                app.tools.selectedObject = -1;
                app.outlineMeshValid = false;
                break;
        }
    }

    if (ctrl && !shift) {
        switch (key) {
            case GLFW_KEY_Z:
                app.history.undo();
                app.tools.selectedObject = -1;
                app.outlineMeshValid = false;
                app.scene.notifyChanged();
                break;
            case GLFW_KEY_Y:
                app.history.redo();
                app.tools.selectedObject = -1;
                app.outlineMeshValid = false;
                app.scene.notifyChanged();
                break;
            case GLFW_KEY_D:
                if (app.tools.selectedObject >= 0) {
                    app.history.saveState();
                    const auto& src = app.scene.objects()[app.tools.selectedObject];
                    glm::vec3 newPos = src.position + glm::vec3(1.2f, 0, 0);
                    int idx = app.scene.addObject(src.name + "_copy", src.vertices, newPos, src.rotation, src.scale);
                    app.tools.selectedObject = idx;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                    app.ui.showToast("Object duplicated");
                }
                break;
            case GLFW_KEY_S:
                {
                    std::string path = app.ui.saveFileDialog();
                    if (!path.empty()) {
                        std::string json = IO::serializeScene(app.scene);
                        std::ofstream f(path);
                        f << json;
                        app.ui.showToast("Scene saved");
                    }
                }
                break;
            case GLFW_KEY_O:
                {
                    std::string path = app.ui.openFileDialog();
                    if (!path.empty()) {
                        app.history.saveState();
                        std::ifstream f(path);
                        std::string json((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                        if (IO::deserializeScene(app.scene, json)) {
                            app.tools.selectedObject = -1;
                            app.outlineMeshValid = false;
                            app.scene.notifyChanged();
                            app.ui.showToast("Scene loaded");
                        } else {
                            app.ui.showToast("Failed to load scene");
                        }
                    }
                }
                break;
            case GLFW_KEY_N:
                app.history.saveState();
                app.scene.clear();
                app.tools.selectedObject = -1;
                app.outlineMeshValid = false;
                app.scene.notifyChanged();
                app.ui.showToast("New scene");
                break;
            case GLFW_KEY_E:
                {
                    std::string path = app.ui.saveFileDialog();
                    if (!path.empty()) {
                        // Change extension to .gltf
                        size_t dot = path.rfind('.');
                        if (dot != std::string::npos) path = path.substr(0, dot);
                        path += ".gltf";
                        std::string gltf = IO::exportGLTF(app.scene);
                        std::ofstream f(path);
                        f << gltf;
                        app.ui.showToast("GLTF exported");
                    }
                }
                break;
            case GLFW_KEY_C:
                if (app.tools.selectedObject >= 0) {
                    const auto& obj = app.scene.objects()[app.tools.selectedObject];
                    json j = IO::serializeObject(obj);
                    IO::clipboardData = j.dump();
                    IO::clipboardSourcePos = obj.position;
                    app.ui.showToast("Copied to clipboard");
                }
                break;
            case GLFW_KEY_V:
                if (!IO::clipboardData.empty()) {
                    app.history.saveState();
                    json j = json::parse(IO::clipboardData);
                    SceneObject newObj = IO::deserializeObject(j);
                    newObj.position = IO::clipboardSourcePos + glm::vec3(1.2f, 0, 0);
                    int idx = app.scene.addObject(newObj.name, newObj.vertices, newObj.position, newObj.rotation, newObj.scale);
                    app.tools.selectedObject = idx;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                    app.ui.showToast("Pasted");
                }
                break;
            case GLFW_KEY_X:
                if (app.tools.selectedObject >= 0) {
                    const auto& obj = app.scene.objects()[app.tools.selectedObject];
                    json j = IO::serializeObject(obj);
                    IO::clipboardData = j.dump();
                    IO::clipboardSourcePos = obj.position;
                    app.history.saveState();
                    app.scene.removeObject(app.tools.selectedObject);
                    app.tools.selectedObject = -1;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                    app.ui.showToast("Cut to clipboard");
                }
                break;
        }
    }

    if (ctrl && shift) {
        if (key == GLFW_KEY_Z) {
            app.history.redo();
            app.tools.selectedObject = -1;
            app.outlineMeshValid = false;
            app.scene.notifyChanged();
        }
    }
}

static void framebufferSizeCallback(GLFWwindow* w, int width, int height) {
    App& app = *g_app;
    app.windowWidth = width;
    app.windowHeight = height;
    app.camera.setViewport(width, height);
    gl::Viewport(0, 0, width, height);
}

// --- Demo scene ---
static void createDemoScene(App& app) {
    // Create a demo cube with 6 colored faces
    glm::vec3 center(0, 0.5f, 0);
    glm::vec3 h(0.5f);
    std::vector<Vertex> verts;

    auto c = [&](float x, float y, float z) { return center + glm::vec3(x * h.x, y * h.y, z * h.z); };

    glm::vec3 colors[6] = {
        {0.91f, 0.27f, 0.38f}, // #e94560
        {1.00f, 0.65f, 0.01f}, // #ffa502
        {0.33f, 0.32f, 0.93f}, // #5352ed
        {0.48f, 0.93f, 0.62f}, // #7bed9f
        {1.00f, 0.43f, 0.71f}, // #ff6eb4
        {0.12f, 0.56f, 1.00f}, // #1e90ff
    };

    // +X
    addFaceStatic(verts, c(1,-1,1), c(1,-1,-1), c(1,1,-1), colors[0]);
    addFaceStatic(verts, c(1,1,-1), c(1,1,1), c(1,-1,1), colors[0]);
    // -X
    addFaceStatic(verts, c(-1,1,1), c(-1,1,-1), c(-1,-1,-1), colors[1]);
    addFaceStatic(verts, c(-1,-1,-1), c(-1,-1,1), c(-1,1,1), colors[1]);
    // +Y
    addFaceStatic(verts, c(-1,1,-1), c(1,1,-1), c(1,1,1), colors[2]);
    addFaceStatic(verts, c(1,1,1), c(-1,1,1), c(-1,1,-1), colors[2]);
    // -Y
    addFaceStatic(verts, c(-1,-1,-1), c(1,-1,-1), c(1,-1,1), colors[3]);
    addFaceStatic(verts, c(1,-1,1), c(-1,-1,1), c(-1,-1,-1), colors[3]);
    // +Z
    addFaceStatic(verts, c(1,-1,1), c(1,1,1), c(-1,1,1), colors[4]);
    addFaceStatic(verts, c(-1,1,1), c(-1,-1,1), c(1,-1,1), colors[4]);
    // -Z
    addFaceStatic(verts, c(-1,-1,-1), c(-1,1,-1), c(1,1,-1), colors[5]);
    addFaceStatic(verts, c(1,1,-1), c(1,-1,-1), c(-1,-1,-1), colors[5]);

    app.scene.addObject("Demo Cube", verts, glm::vec3(0), glm::vec3(0), glm::vec3(1));
}

// --- Main ---
int main(int argc, char** argv) {
    // Init GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Low-Poly 3D Modeler", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window. OpenGL 3.3+ required." << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // VSync

    // Load OpenGL
    if (!gl::load()) {
        std::cerr << "Failed to load OpenGL functions" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "OpenGL " << gl::GetString(GL_VERSION) << std::endl;
    std::cout << "GLSL " << gl::GetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    // Check OpenGL version
    const char* version = (const char*)gl::GetString(GL_VERSION);
    if (!version || version[0] < '3' || (version[0] == '3' && version[2] < '3')) {
        std::cerr << "OpenGL 3.3 or higher required. Got: " << (version ? version : "unknown") << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // App state
    App app;
    g_app = &app;
    app.window = window;
    app.windowWidth = 1280;
    app.windowHeight = 720;

    // Init modules
    app.camera = OrbitCamera();
    app.camera.setViewport(1280, 720);

    app.ui.init(window);

    app.gizmo.init();

    // Shaders
    if (!loadShaders(app)) {
        std::cerr << "Shader compilation errors. Check console for details." << std::endl;
    }

    // Shadow map
    app.shadowMap = std::make_unique<ShadowMap>(2048, 2048);

    // Grid and ground
    createGridMesh(app.gridMesh);
    createGroundMesh(app.groundMesh);

    // Setup history
    app.history.init(
        [&]() { return IO::serializeScene(app.scene); },
        [&](const std::string& s) {
            IO::deserializeScene(app.scene, s);
            app.tools.selectedObject = -1;
            app.outlineMeshValid = false;
        }
    );

    // Scene change callback
    app.scene.setChangeCallback([&]() {
        app.outlineMeshValid = false;
    });

    // Demo scene
    createDemoScene(app);

    // Callbacks
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetKeyCallback(window, keyCallback);

    app.lastFrameTime = glfwGetTime();

    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Delta time
        double now = glfwGetTime();
        app.deltaTime = (float)(now - app.lastFrameTime);
        app.lastFrameTime = now;

        // Update camera
        app.camera.update(app.deltaTime);

        // Update UI (toast timer)
        app.ui.update(app.deltaTime);

        // Begin UI frame
        app.ui.beginFrame();

        // Welcome screen
        if (app.showWelcome) {
            app.ui.welcomeScreen(app.showWelcome);
        }

        // Main menu bar
        app.ui.mainMenuBar(app.scene, app.tools, app.history,
            [&](const std::string& type) {
                app.history.saveState();
                int idx = addPrimitiveToScene(app, type);
                if (idx >= 0) {
                    app.tools.selectedObject = idx;
                    app.outlineMeshValid = false;
                }
                app.scene.notifyChanged();
            },
            [&]() { // Duplicate
                if (app.tools.selectedObject >= 0) {
                    app.history.saveState();
                    const auto& src = app.scene.objects()[app.tools.selectedObject];
                    glm::vec3 newPos = src.position + glm::vec3(1.2f, 0, 0);
                    int idx = app.scene.addObject(src.name + "_copy", src.vertices, newPos, src.rotation, src.scale);
                    app.tools.selectedObject = idx;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                }
            },
            [&]() { // Delete
                if (app.tools.selectedObject >= 0) {
                    app.history.saveState();
                    app.scene.removeObject(app.tools.selectedObject);
                    app.tools.selectedObject = -1;
                    app.outlineMeshValid = false;
                    app.scene.notifyChanged();
                }
            },
            [&]() { // Focus
                if (app.tools.selectedObject >= 0) {
                    const auto& obj = app.scene.objects()[app.tools.selectedObject];
                    app.camera.animateToTarget(obj.position, 4.0f, 0.6f);
                }
            },
            [&]() { // Wireframe toggle
                app.scene.setWireframe(!app.scene.isWireframe());
            },
            [&]() { app.history.undo(); app.tools.selectedObject = -1; app.outlineMeshValid = false; app.scene.notifyChanged(); },
            [&]() { app.history.redo(); app.tools.selectedObject = -1; app.outlineMeshValid = false; app.scene.notifyChanged(); },
            [&]() { // Save
                std::string path = app.ui.saveFileDialog();
                if (!path.empty()) {
                    std::string json = IO::serializeScene(app.scene);
                    std::ofstream f(path);
                    f << json;
                    app.ui.showToast("Scene saved");
                }
            },
            [&]() { // Load
                std::string path = app.ui.openFileDialog();
                if (!path.empty()) {
                    app.history.saveState();
                    std::ifstream f(path);
                    std::string json((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                    if (IO::deserializeScene(app.scene, json)) {
                        app.tools.selectedObject = -1;
                        app.outlineMeshValid = false;
                        app.scene.notifyChanged();
                        app.ui.showToast("Scene loaded");
                    } else {
                        app.ui.showToast("Failed to load scene");
                    }
                }
            },
            [&]() { // New
                app.history.saveState();
                app.scene.clear();
                app.tools.selectedObject = -1;
                app.outlineMeshValid = false;
                app.scene.notifyChanged();
            },
            [&]() { // Export
                std::string path = app.ui.saveFileDialog();
                if (!path.empty()) {
                    size_t dot = path.rfind('.');
                    if (dot != std::string::npos) path = path.substr(0, dot);
                    path += ".gltf";
                    std::string gltf = IO::exportGLTF(app.scene);
                    std::ofstream f(path);
                    f << gltf;
                    app.ui.showToast("GLTF exported");
                }
            }
        );

        // Color panel visibility
        app.ui.showColorPanel = (app.tools.currentTool == Tool::Paint);
        if (app.ui.showColorPanel) {
            app.ui.colorPanel(app.tools);
        }

        // Check if gizmo was just released for undo
        if (app.tools.gizmoJustReleased) {
            app.tools.gizmoJustReleased = false;
        }

        // Render passes
        renderShadowPass(app);
        renderScenePass(app);

        // Status bar
        app.ui.statusBar(app.scene, app.tools);

        // Toast
        app.ui.toastNotification();

        // End UI frame
        app.ui.endFrame();

        glfwSwapBuffers(window);
        glfwPollEvents();

        // Handle first frame
        if (app.firstFrame) {
            app.firstFrame = false;
            // Set initial mouse position for proper delta tracking
            double x, y;
            glfwGetCursorPos(window, &x, &y);
            app.lastMousePos = {x, y};
        }
    }

    // Cleanup
    app.ui.shutdown();
    app.gridMesh.release();
    app.groundMesh.release();
    app.highlightMesh.release();
    app.outlineMesh.release();
    app.shadowMap.reset();
    app.scene.clear();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
