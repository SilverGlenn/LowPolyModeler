#pragma once

#include <GLFW/glfw3.h>
#include "scene.hpp"
#include "tools.hpp"
#include "history.hpp"
#include "camera.hpp"
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <functional>

class UI {
public:
    UI();

    void init(GLFWwindow* window);
    void update(float dt);
    void beginFrame();
    void endFrame();
    void shutdown();

    // Panels
    void mainMenuBar(Scene& scene, ToolSystem& tools, History& history,
                     std::function<void(const std::string&)> addPrimitive,
                     std::function<void()> duplicateSelected,
                     std::function<void()> deleteSelected,
                     std::function<void()> focusSelected,
                     std::function<void()> toggleWireframe,
                     std::function<void()> undoAction,
                     std::function<void()> redoAction,
                     std::function<void()> saveScene,
                     std::function<void()> loadScene,
                     std::function<void()> newScene,
                     std::function<void()> exportScene);
    void colorPanel(ToolSystem& tools);
    void statusBar(const Scene& scene, const ToolSystem& tools);
    void toastNotification();
    void welcomeScreen(bool& showWelcome);

    // Toast
    void showToast(const std::string& msg);

    // File dialogs
    std::string saveFileDialog();
    std::string openFileDialog();

    bool wantCaptureKeyboard() const;
    bool wantCaptureMouse() const;

    // State
    glm::vec4 clearColor{0.102f, 0.102f, 0.18f, 1.0f}; // #1a1a2e
    bool showColorPanel = false;
    bool showWelcome = true;

private:
    GLFWwindow* m_window = nullptr;
    std::string m_toastMessage;
    float m_toastTimer = 0.0f;
    static constexpr float TOAST_DURATION = 1.8f;
    std::string m_lastDir;

    // Color swatches
    std::vector<glm::vec3> m_swatches;
    int m_activeSwatch = -1;
};
