cmake_minimum_required(VERSION 3.20)
project(LowPolyModeler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Force /FS to fix parallel PDB writes with NMake
if(MSVC)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} /FS")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /FS")
endif()

# OpenGL
find_package(OpenGL REQUIRED)

include(FetchContent)

# GLFW
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

# glm
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

# Dear ImGui
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# nlohmann/json
FetchContent_Declare(json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(json)

# Source files
set(SOURCES
    main.cpp
    gl_core.cpp
    renderer.cpp
    mesh.cpp
    camera.cpp
    scene.cpp
    tools.cpp
    history.cpp
    gizmo.cpp
    ui.cpp
    io.cpp
)

# ImGui source files
set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)

add_executable(LowPolyModeler ${SOURCES} ${IMGUI_SOURCES})

target_include_directories(LowPolyModeler PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${glfw_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_link_libraries(LowPolyModeler PRIVATE
    OpenGL::GL
    glfw
    nlohmann_json::nlohmann_json
)

# Windows-specific libraries
if(WIN32)
    target_link_libraries(LowPolyModeler PRIVATE comdlg32)
endif()

# Link glm (header-only, but we need the include path)
target_include_directories(LowPolyModeler PRIVATE ${glm_SOURCE_DIR})

# Compiler warnings
if(MSVC)
    target_compile_options(LowPolyModeler PRIVATE /W4 /utf-8 /FS)
else()
    target_compile_options(LowPolyModeler PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy shaders to build directory
add_custom_command(TARGET LowPolyModeler POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders
    $<TARGET_FILE_DIR:LowPolyModeler>/shaders
)
