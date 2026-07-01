#include "tools.hpp"

void ToolSystem::setTool(Tool t) {
    currentTool = t;
    isDraggingGizmo = false;
    activeAxis = GizmoAxis::None;
}

const char* ToolSystem::toolName() const {
    switch (currentTool) {
        case Tool::Select: return "Select";
        case Tool::Move:   return "Move";
        case Tool::Rotate: return "Rotate";
        case Tool::Scale:  return "Scale";
        case Tool::Paint:  return "Paint";
    }
    return "Unknown";
}

const char* ToolSystem::toolHint() const {
    switch (currentTool) {
        case Tool::Select: return "Click to select | G";
        case Tool::Move:   return "Drag arrows to move | W";
        case Tool::Rotate: return "Drag rings to rotate | E";
        case Tool::Scale:  return "Drag cubes to scale | R";
        case Tool::Paint:  return "Click face to paint | P";
    }
    return "";
}

bool ToolSystem::isTransformTool() const {
    return currentTool == Tool::Move || currentTool == Tool::Rotate || currentTool == Tool::Scale;
}
