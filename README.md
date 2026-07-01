# Low-Poly 3D Modeler

A desktop low-poly 3D modeler built from scratch in C++20 with OpenGL 3.3 Core, GLFW, and Dear ImGui.

## Build Instructions

### Prerequisites

- CMake 3.20+
- C++20 compiler (MSVC 2022, GCC 11+, Clang 14+)
- OpenGL 3.3+ capable GPU and drivers
- Git (for dependency fetching)

### Building

```bash
# Clone or navigate to project directory
cd Gami

# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build --config Release

# Run
./build/Release/LowPolyModeler   # Windows
./build/LowPolyModeler           # Linux
```

Dependencies are fetched automatically via CMake FetchContent:
- GLFW 3.4
- glm 1.0.1
- Dear ImGui 1.91.6
- nlohmann/json 3.11.3

### Platform Notes

- **Windows**: Tested with MSVC 2022. File dialogs use native Win32 API.
- **Linux**: File dialogs fall back to current directory; save/load from `scene.lowpoly`.

## Keyboard Shortcuts

| Key | Action |
|---|---|
| **G** | Select tool |
| **W** | Move tool |
| **E** | Rotate tool |
| **R** | Scale tool |
| **P** | Paint tool |
| **F** | Focus on selected object |
| **Del / Backspace** | Delete selected |
| **Ctrl+D** | Duplicate selected |
| **Ctrl+Z** | Undo |
| **Ctrl+Shift+Z / Ctrl+Y** | Redo |
| **Ctrl+S** | Save scene (.lowpoly) |
| **Ctrl+O** | Load scene (.lowpoly) |
| **Ctrl+N** | New scene |
| **Ctrl+E** | Export GLTF |
| **Ctrl+C** | Copy selected |
| **Ctrl+V** | Paste |
| **Ctrl+X** | Cut selected |
| **Escape** | Deselect all |

### Mouse Controls

| Action | Result |
|---|---|
| **Right-click + Drag** | Orbit camera |
| **Middle-click + Drag** | Pan camera |
| **Scroll** | Zoom in/out |
| **Left-click** | Select object / Paint face |

## Features

- **5 primitives**: Box, Sphere, Cylinder, Cone, Plane
- **5 tools**: Select, Move, Rotate, Scale, Paint
- **Custom gizmos**: Axis arrows, rotation rings, scale cubes
- **Per-face vertex colors**: Paint individual faces with custom colors
- **24 preset color swatches** + custom color picker
- **Shadow mapping**: 2048×2048 depth map with PCF soft shadows
- **ACES filmic tone mapping** for HDR-like rendering
- **Fog**: Distance-based fog matching the dark background
- **Undo/Redo**: Snapshot-based, up to 50 steps
- **Scene I/O**: Save/load `.lowpoly` JSON files, export GLTF 2.0
- **Copy/Paste**: Clipboard support for objects
- **Wireframe mode**: Toggle solid/wireframe rendering
- **Selection outline**: White wireframe on selected mesh
- **Face highlight**: Yellow overlay in Paint mode
- **Welcome screen**: First-launch keyboard shortcut reference

## File Format

Scenes are saved as `.lowpoly` JSON files containing:
- Version number
- Array of objects, each with name, transform (position/rotation/scale),
  and vertex data (position, color, normal per vertex)

GLTF export produces standard glTF 2.0 JSON with embedded base64 buffer data.
