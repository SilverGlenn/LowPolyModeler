#pragma once

#include "scene.hpp"
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace IO {

// Serialize entire scene to JSON string
std::string serializeScene(const Scene& scene);

// Deserialize scene from JSON string (returns true on success)
bool deserializeScene(Scene& scene, const std::string& jsonStr);

// Serialize a single SceneObject to JSON
json serializeObject(const SceneObject& obj);

// Deserialize a single SceneObject (vertices only, no GPU upload)
SceneObject deserializeObject(const json& j);

// Export scene as GLTF JSON
std::string exportGLTF(const Scene& scene);

// Clipboard helpers
extern std::string clipboardData;
extern glm::vec3 clipboardSourcePos;

} // namespace IO
