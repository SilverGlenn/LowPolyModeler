#pragma once

#include <glm/glm.hpp>

enum class Tool { Select, Move, Rotate, Scale, Paint };

enum class GizmoAxis { None = -1, X = 0, Y = 1, Z = 2, XY = 3, XZ = 4, YZ = 5 };

class ToolSystem {
public:
    Tool currentTool = Tool::Select;
    int selectedObject = -1;
    int hoveredObject = -1;
    int hoveredFace = -1;
    bool isDraggingGizmo = false;
    GizmoAxis activeAxis = GizmoAxis::None;
    bool gizmoJustReleased = false; // set true on the frame drag ends

    // For tracking drag state
    glm::vec3 dragStartMouseWorld;
    glm::vec3 dragStartObjectPos;
    glm::vec3 dragStartObjectRot;
    glm::vec3 dragStartObjectScale;
    glm::vec2 dragStartMouseNDC;
    float dragStartAngle = 0.0f;

    // Paint
    glm::vec3 paintColor{1.0f, 1.0f, 1.0f};
    bool paintColorChanged = false;

    void setTool(Tool t);
    const char* toolName() const;
    const char* toolHint() const;
    bool isTransformTool() const;
};
