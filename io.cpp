#include "io.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>
#include <sstream>
#include <iomanip>

namespace IO {

std::string clipboardData;
glm::vec3 clipboardSourcePos{0};

static json vec3ToJson(const glm::vec3& v) {
    return {v.x, v.y, v.z};
}

static glm::vec3 jsonToVec3(const json& j) {
    return glm::vec3(j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>());
}

json serializeObject(const SceneObject& obj) {
    json j;
    j["name"] = obj.name;
    j["position"] = vec3ToJson(obj.position);
    j["rotation"] = vec3ToJson(obj.rotation);
    j["scale"] = vec3ToJson(obj.scale);
    j["visible"] = obj.visible;
    j["castShadow"] = obj.castShadow;

    json vertsArr = json::array();
    for (const auto& v : obj.vertices) {
        json vj;
        vj["pos"] = vec3ToJson(v.position);
        vj["col"] = vec3ToJson(v.color);
        vj["nrm"] = vec3ToJson(v.normal);
        vertsArr.push_back(vj);
    }
    j["vertices"] = vertsArr;
    return j;
}

SceneObject deserializeObject(const json& j) {
    SceneObject obj;
    obj.name = j.value("name", "Object");
    obj.position = jsonToVec3(j.at("position"));
    obj.rotation = jsonToVec3(j.at("rotation"));
    obj.scale = jsonToVec3(j.at("scale"));
    obj.visible = j.value("visible", true);
    obj.castShadow = j.value("castShadow", true);

    obj.vertices.clear();
    if (j.contains("vertices")) {
        for (const auto& vj : j["vertices"]) {
            Vertex v;
            v.position = jsonToVec3(vj.at("pos"));
            v.color = jsonToVec3(vj.at("col"));
            v.normal = jsonToVec3(vj.at("nrm"));
            obj.vertices.push_back(v);
        }
    }
    return obj;
}

std::string serializeScene(const Scene& scene) {
    json j;
    j["version"] = 1;
    json objs = json::array();
    for (const auto& obj : scene.objects()) {
        objs.push_back(serializeObject(obj));
    }
    j["objects"] = objs;
    return j.dump(2);
}

bool deserializeScene(Scene& scene, const std::string& jsonStr) {
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("objects") || !j["objects"].is_array()) return false;

        scene.clear();
        for (const auto& objJson : j["objects"]) {
            SceneObject obj = deserializeObject(objJson);
            int idx = scene.addObject(obj.name, obj.vertices, obj.position, obj.rotation, obj.scale);
            scene.getObject(idx).visible = obj.visible;
            scene.getObject(idx).castShadow = obj.castShadow;
        }
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

std::string exportGLTF(const Scene& scene) {
    json gltf;
    gltf["asset"]["version"] = "2.0";
    gltf["asset"]["generator"] = "LowPolyModeler";

    json scenesArr = json::array();
    json rootScene;
    rootScene["nodes"] = json::array();
    scenesArr.push_back(rootScene);
    gltf["scenes"] = scenesArr;
    gltf["scene"] = 0;

    json nodes = json::array();
    json meshes = json::array();
    json accessors = json::array();
    json bufferViews = json::array();
    json buffers = json::array();

    // Single buffer for all data
    std::vector<uint8_t> bufferData;
    int totalObjects = scene.objectCount();

    for (int oi = 0; oi < totalObjects; ++oi) {
        const auto& obj = scene.objects()[oi];
        if (!obj.visible) continue;

        json node;
        node["name"] = obj.name;
        node["mesh"] = oi;
        // Store transform
        node["translation"] = {obj.position.x, obj.position.y, obj.position.z};
        glm::quat q = glm::quat(glm::radians(obj.rotation));
        node["rotation"] = {q.x, q.y, q.z, q.w};
        node["scale"] = {obj.scale.x, obj.scale.y, obj.scale.z};
        nodes.push_back(node);

        json mesh;
        mesh["name"] = obj.name;

        // Flatten vertices to interleaved float arrays
        std::vector<float> posData, colData;
        std::vector<uint32_t> indices;

        for (int vi = 0; vi < (int)obj.vertices.size(); ++vi) {
            const auto& v = obj.vertices[vi];
            posData.push_back(v.position.x);
            posData.push_back(v.position.y);
            posData.push_back(v.position.z);
            colData.push_back(v.color.x);
            colData.push_back(v.color.y);
            colData.push_back(v.color.z);
            indices.push_back(vi);
        }

        // Position accessor
        int posAccIdx = (int)accessors.size();
        uint32_t posByteOffset = (uint32_t)bufferData.size();
        bufferData.insert(bufferData.end(),
            reinterpret_cast<const uint8_t*>(posData.data()),
            reinterpret_cast<const uint8_t*>(posData.data()) + posData.size() * sizeof(float));

        json posAcc;
        posAcc["bufferView"] = (int)bufferViews.size();
        posAcc["componentType"] = 5126; // FLOAT
        posAcc["count"] = (int)obj.vertices.size();
        posAcc["type"] = "VEC3";
        accessors.push_back(posAcc);

        json bvPos;
        bvPos["buffer"] = 0;
        bvPos["byteOffset"] = posByteOffset;
        bvPos["byteLength"] = posData.size() * sizeof(float);
        bufferViews.push_back(bvPos);

        // Color accessor
        int colAccIdx = (int)accessors.size();
        uint32_t colByteOffset = (uint32_t)bufferData.size();
        bufferData.insert(bufferData.end(),
            reinterpret_cast<const uint8_t*>(colData.data()),
            reinterpret_cast<const uint8_t*>(colData.data()) + colData.size() * sizeof(float));

        json colAcc;
        colAcc["bufferView"] = (int)bufferViews.size();
        colAcc["componentType"] = 5126;
        colAcc["count"] = (int)obj.vertices.size();
        colAcc["type"] = "VEC3";
        accessors.push_back(colAcc);

        json bvCol;
        bvCol["buffer"] = 0;
        bvCol["byteOffset"] = colByteOffset;
        bvCol["byteLength"] = colData.size() * sizeof(float);
        bufferViews.push_back(bvCol);

        // Index accessor
        int idxAccIdx = (int)accessors.size();
        uint32_t idxByteOffset = (uint32_t)bufferData.size();
        bufferData.insert(bufferData.end(),
            reinterpret_cast<const uint8_t*>(indices.data()),
            reinterpret_cast<const uint8_t*>(indices.data()) + indices.size() * sizeof(uint32_t));

        json idxAcc;
        idxAcc["bufferView"] = (int)bufferViews.size();
        idxAcc["componentType"] = 5125; // UNSIGNED_INT
        idxAcc["count"] = (int)indices.size();
        idxAcc["type"] = "SCALAR";
        accessors.push_back(idxAcc);

        json bvIdx;
        bvIdx["buffer"] = 0;
        bvIdx["byteOffset"] = idxByteOffset;
        bvIdx["byteLength"] = indices.size() * sizeof(uint32_t);
        bufferViews.push_back(bvIdx);

        // Primitive
        json prim;
        prim["attributes"]["POSITION"] = posAccIdx;
        prim["attributes"]["COLOR_0"] = colAccIdx;
        prim["indices"] = idxAccIdx;
        prim["mode"] = 4; // TRIANGLES

        mesh["primitives"] = json::array({prim});
        meshes.push_back(mesh);

        rootScene["nodes"].push_back(oi);
    }

    gltf["nodes"] = nodes;
    gltf["meshes"] = meshes;
    gltf["accessors"] = accessors;
    gltf["bufferViews"] = bufferViews;

    json buffer;
    buffer["byteLength"] = bufferData.size();
    // Encode buffer data as base64 or data URI
    // For simplicity, store as embedded data URI
    static const char base64Table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string b64;
    for (size_t i = 0; i < bufferData.size(); i += 3) {
        uint32_t n = (uint32_t(bufferData[i]) << 16);
        if (i + 1 < bufferData.size()) n |= (uint32_t(bufferData[i+1]) << 8);
        if (i + 2 < bufferData.size()) n |= uint32_t(bufferData[i+2]);
        b64 += base64Table[(n >> 18) & 63];
        b64 += base64Table[(n >> 12) & 63];
        b64 += (i + 1 < bufferData.size()) ? base64Table[(n >> 6) & 63] : '=';
        b64 += (i + 2 < bufferData.size()) ? base64Table[n & 63] : '=';
    }
    buffer["uri"] = "data:application/octet-stream;base64," + b64;
    buffers.push_back(buffer);
    gltf["buffers"] = buffers;

    return gltf.dump(2);
}

} // namespace IO
