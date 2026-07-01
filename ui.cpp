#include "ui.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <algorithm>

// Platform-specific file dialog
#ifdef _WIN32
#define NOMINMAX
#define GLFW_EXPOSE_NATIVE_WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <GLFW/glfw3native.h>
#else
#include <portable-file-dialogs.h> // not included by default; we'll use a simple fallback
#endif

UI::UI() {
    m_swatches = {
        {0.91f, 0.27f, 0.38f}, {1.00f, 0.65f, 0.01f}, {0.33f, 0.32f, 0.93f},
        {0.48f, 0.93f, 0.62f}, {1.00f, 0.43f, 0.71f}, {0.12f, 0.56f, 1.00f},
        {0.93f, 0.51f, 0.93f}, {0.00f, 0.81f, 0.82f}, {1.00f, 0.82f, 0.35f},
        {0.58f, 0.86f, 0.35f}, {1.00f, 0.55f, 0.31f}, {0.53f, 0.80f, 0.98f},
        {1.00f, 0.20f, 0.20f}, {0.20f, 1.00f, 0.20f}, {0.20f, 0.20f, 1.00f},
        {1.00f, 1.00f, 0.20f}, {0.20f, 1.00f, 1.00f}, {1.00f, 0.20f, 1.00f},
        {1.00f, 1.00f, 1.00f}, {0.50f, 0.50f, 0.50f}, {0.00f, 0.00f, 0.00f},
        {0.80f, 0.50f, 0.20f}, {0.40f, 0.20f, 0.60f}, {0.20f, 0.60f, 0.40f},
    };
}

void UI::init(GLFWwindow* window) {
    m_window = window;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    // Dark style
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.18f, 0.95f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.91f, 0.27f, 0.38f, 0.4f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.91f, 0.27f, 0.38f, 0.6f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.91f, 0.27f, 0.38f, 0.8f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.20f, 0.20f, 0.30f, 0.6f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.91f, 0.27f, 0.38f, 0.5f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.91f, 0.27f, 0.38f, 0.8f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.15f, 0.22f, 0.8f);

    ImGui_ImplGlfw_InitForOpenGL(window, false);
    ImGui_ImplOpenGL3_Init("#version 330");
}

void UI::update(float dt) {
    if (m_toastTimer > 0.0f) {
        m_toastTimer -= dt;
        if (m_toastTimer < 0.0f) m_toastTimer = 0.0f;
    }
}

void UI::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UI::endFrame() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void UI::shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

bool UI::wantCaptureKeyboard() const {
    return ImGui::GetIO().WantCaptureKeyboard;
}

bool UI::wantCaptureMouse() const {
    return ImGui::GetIO().WantCaptureMouse;
}

void UI::mainMenuBar(Scene& scene, ToolSystem& tools, History& history,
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
                     std::function<void()> exportScene) {
    if (ImGui::BeginMainMenuBar()) {
        // Tools
        if (ImGui::BeginMenu("Tools")) {
            if (ImGui::MenuItem("Select", "G", tools.currentTool == Tool::Select))
                tools.setTool(Tool::Select);
            if (ImGui::MenuItem("Move", "W", tools.currentTool == Tool::Move))
                tools.setTool(Tool::Move);
            if (ImGui::MenuItem("Rotate", "E", tools.currentTool == Tool::Rotate))
                tools.setTool(Tool::Rotate);
            if (ImGui::MenuItem("Scale", "R", tools.currentTool == Tool::Scale))
                tools.setTool(Tool::Scale);
            if (ImGui::MenuItem("Paint", "P", tools.currentTool == Tool::Paint))
                tools.setTool(Tool::Paint);
            ImGui::EndMenu();
        }

        // Add
        if (ImGui::BeginMenu("Add")) {
            if (ImGui::MenuItem("Cube")) addPrimitive("Cube");
            if (ImGui::MenuItem("Sphere")) addPrimitive("Sphere");
            if (ImGui::MenuItem("Cylinder")) addPrimitive("Cylinder");
            if (ImGui::MenuItem("Cone")) addPrimitive("Cone");
            if (ImGui::MenuItem("Plane")) addPrimitive("Plane");
            ImGui::EndMenu();
        }

        // Actions
        if (ImGui::BeginMenu("Actions")) {
            if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, tools.selectedObject >= 0))
                duplicateSelected();
            if (ImGui::MenuItem("Delete", "Del", false, tools.selectedObject >= 0))
                deleteSelected();
            if (ImGui::MenuItem("Focus", "F", false, tools.selectedObject >= 0))
                focusSelected();
            ImGui::Separator();
            bool wf = scene.isWireframe();
            if (ImGui::MenuItem("Wireframe", nullptr, &wf))
                toggleWireframe();
            ImGui::EndMenu();
        }

        // History
        if (ImGui::BeginMenu("History")) {
            if (ImGui::MenuItem("Undo", "Ctrl+Z", false, history.canUndo()))
                undoAction();
            if (ImGui::MenuItem("Redo", "Ctrl+Shift+Z", false, history.canRedo()))
                redoAction();
            ImGui::EndMenu();
        }

        // File
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Save", "Ctrl+S")) saveScene();
            if (ImGui::MenuItem("Load", "Ctrl+O")) loadScene();
            if (ImGui::MenuItem("New", "Ctrl+N")) newScene();
            ImGui::Separator();
            if (ImGui::MenuItem("Export GLTF", "Ctrl+E")) exportScene();
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void UI::colorPanel(ToolSystem& tools) {
    if (!showColorPanel) return;
    ImGui::SetNextWindowSize(ImVec2(260, 400), ImGuiCond_FirstUseEver);
    ImGui::Begin("Color", &showColorPanel);

    float col[3] = {tools.paintColor.x, tools.paintColor.y, tools.paintColor.z};
    if (ImGui::ColorEdit3("Picker", col)) {
        tools.paintColor = glm::vec3(col[0], col[1], col[2]);
        tools.paintColorChanged = true;
    }

    ImGui::Separator();
    ImGui::Text("Swatches");

    float btnSize = 28.0f;
    int cols = 6;
    for (int i = 0; i < (int)m_swatches.size(); ++i) {
        if (i % cols != 0) ImGui::SameLine();

        ImGui::PushID(i);
        ImVec4 colBtn(m_swatches[i].x, m_swatches[i].y, m_swatches[i].z, 1.0f);

        bool isActive = (m_activeSwatch == i);
        if (isActive) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(colBtn.x * 1.3f, colBtn.y * 1.3f, colBtn.z * 1.3f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 1, 1, 1));
        }

        ImGui::PushStyleColor(ImGuiCol_Button, colBtn);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(colBtn.x * 1.2f, colBtn.y * 1.2f, colBtn.z * 1.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(colBtn.x * 0.8f, colBtn.y * 0.8f, colBtn.z * 0.8f, 1.0f));

        if (ImGui::Button("##swatch", ImVec2(btnSize, btnSize))) {
            tools.paintColor = m_swatches[i];
            tools.paintColorChanged = true;
            m_activeSwatch = i;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("#%02x%02x%02x",
                (int)(m_swatches[i].x * 255), (int)(m_swatches[i].y * 255), (int)(m_swatches[i].z * 255));
        }

        ImGui::PopStyleColor(3);
        if (isActive) ImGui::PopStyleColor(2);
        ImGui::PopID();
    }

    ImGui::End();
}

void UI::statusBar(const Scene& scene, const ToolSystem& tools) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->Pos.x, vp->Pos.y + vp->Size.y - 28));
    ImGui::SetNextWindowSize(ImVec2(vp->Size.x, 28));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.08f, 0.08f, 0.14f, 1.0f));

    ImGui::Begin("##statusbar", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings);

    ImGui::Text("%s", tools.toolHint());

    ImGui::SameLine(ImGui::GetWindowWidth() - 350);
    std::string rightText;
    if (tools.currentTool == Tool::Paint && tools.selectedObject >= 0) {
        const auto& obj = scene.getObject(tools.selectedObject);
        rightText = "Objects: " + std::to_string(scene.objectCount()) +
                    " | Faces: " + std::to_string(obj.faceCount()) +
                    " | Selected: " + obj.name;
    } else if (tools.selectedObject >= 0) {
        const auto& obj = scene.getObject(tools.selectedObject);
        rightText = "Objects: " + std::to_string(scene.objectCount()) +
                    " | Selected: " + obj.name;
    } else {
        rightText = "Objects: " + std::to_string(scene.objectCount());
    }
    ImGui::Text("%s", rightText.c_str());

    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
}

void UI::toastNotification() {
    if (m_toastTimer <= 0) return;

    float alpha = std::min(m_toastTimer / 0.3f, 1.0f);
    if (m_toastTimer < 0.5f) alpha = m_toastTimer / 0.5f;

    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 size(400, 40);
    ImVec2 pos(vp->Pos.x + (vp->Size.x - size.x) * 0.5f, vp->Pos.y + vp->Size.y - 80);

    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.22f, alpha));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.91f, 0.27f, 0.38f, alpha));

    ImGui::Begin("##toast", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs);

    ImGui::SetCursorPosY((size.y - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::TextColored(ImVec4(1,1,1,alpha), "%s", m_toastMessage.c_str());

    ImGui::End();
    ImGui::PopStyleColor(2);
}

void UI::welcomeScreen(bool& showWelcome) {
    if (!showWelcome) return;

    ImGui::OpenPopup("Welcome");
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(500, 420));

    if (ImGui::BeginPopupModal("Welcome", &showWelcome, ImGuiWindowFlags_NoResize)) {
        ImGui::TextColored(ImVec4(0.91f, 0.27f, 0.38f, 1.0f), "Low-Poly 3D Modeler");
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Keyboard Shortcuts:");
        ImGui::Spacing();
        ImGui::BulletText("Right-click + Drag  — Orbit camera");
        ImGui::BulletText("Scroll              — Zoom in/out");
        ImGui::BulletText("Middle-click + Drag — Pan camera");
        ImGui::BulletText("W / E / R           — Move / Rotate / Scale tools");
        ImGui::BulletText("P                   — Paint tool");
        ImGui::BulletText("G                   — Select tool");
        ImGui::BulletText("F                   — Focus on selected object");
        ImGui::BulletText("Ctrl+Z              — Undo");
        ImGui::BulletText("Ctrl+Shift+Z        — Redo");
        ImGui::BulletText("Ctrl+S              — Save scene");
        ImGui::BulletText("Ctrl+O              — Load scene");
        ImGui::BulletText("Ctrl+D              — Duplicate selected");
        ImGui::BulletText("Del                 — Delete selected");
        ImGui::BulletText("Ctrl+E              — Export GLTF");
        ImGui::BulletText("Ctrl+C / Ctrl+V     — Copy / Paste");
        ImGui::BulletText("Ctrl+X              — Cut");
        ImGui::BulletText("Escape              — Deselect all");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (ImGui::Button("Let's Go!", ImVec2(120, 36))) {
            showWelcome = false;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void UI::showToast(const std::string& msg) {
    m_toastMessage = msg;
    m_toastTimer = TOAST_DURATION;
}

#ifdef _WIN32
std::string UI::saveFileDialog() {
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = glfwGetWin32Window(m_window);
    ofn.lpstrFilter = "LowPoly Scene (*.lowpoly)\0*.lowpoly\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = "lowpoly";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;

    if (GetSaveFileNameA(&ofn)) {
        m_lastDir = std::string(ofn.lpstrFile);
        return m_lastDir;
    }
    return "";
}

std::string UI::openFileDialog() {
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = glfwGetWin32Window(m_window);
    ofn.lpstrFilter = "LowPoly Scene (*.lowpoly)\0*.lowpoly\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = "lowpoly";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameA(&ofn)) {
        m_lastDir = std::string(ofn.lpstrFile);
        return m_lastDir;
    }
    return "";
}
#else
std::string UI::saveFileDialog() {
    // Fallback: use tinyfd or just return a default path
    return "scene.lowpoly";
}
std::string UI::openFileDialog() {
    return "scene.lowpoly";
}
#endif
