#include "gfx/ObjLoader.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace gfx {
namespace {

struct Triple {
    int v = -1;
    int vt = -1;
    int vn = -1;
};

struct FaceRange {
    std::uint32_t begin = 0;
    std::uint32_t count = 0;
    int material = 0;
};

struct VertexKey {
    int v = -1;
    int vt = -1;
    int vn = -1;

    bool operator==(const VertexKey& other) const {
        return v == other.v && vt == other.vt && vn == other.vn;
    }
};

struct VertexKeyHash {
    std::size_t operator()(const VertexKey& key) const {
        std::size_t h = static_cast<std::size_t>(key.v) * 73856093u;
        h ^= static_cast<std::size_t>(key.vt) * 19349663u;
        h ^= static_cast<std::size_t>(key.vn) * 83492791u;
        return h;
    }
};

std::string trim(const std::string& text) {
    const auto begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

int resolveIndex(int value, std::size_t count, const char* kind, std::size_t line) {
    if (value > 0) {
        return value - 1;
    }
    if (value < 0) {
        return static_cast<int>(count) + value;
    }
    throw std::runtime_error("OBJ line " + std::to_string(line) + ": empty " + kind + " index");
}

struct MtlEntry {
    Material material;
    std::filesystem::path texturePath;
    bool hasTexture = false;
};

void parseMaterialFile(const std::filesystem::path& path, TextureCache& textures,
                       std::unordered_map<std::string, Material>& out) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "OBJ: cannot open material library %s\n", path.string().c_str());
        return;
    }

    MtlEntry entry;
    std::string current;
    std::string line;

    while (std::getline(file, line)) {
        const std::string clean = trim(line);
        if (clean.empty() || clean[0] == '#') {
            continue;
        }

        std::istringstream stream(clean);
        std::string key;
        stream >> key;

        if (key == "newmtl") {
            if (!current.empty() && entry.hasTexture) {
                entry.material.albedo = textures.load(entry.texturePath, true);
            }
            if (!current.empty()) {
                out[current] = entry.material;
            }

            std::string name;
            stream >> name;
            current = name;
            entry = MtlEntry{};
            entry.material.name = name;
        } else if (current.empty()) {
            continue;
        } else if (key == "Kd") {
            stream >> entry.material.diffuse.x >> entry.material.diffuse.y >> entry.material.diffuse.z;
        } else if (key == "Ks") {
            stream >> entry.material.specular.x >> entry.material.specular.y >> entry.material.specular.z;
        } else if (key == "Ke") {
            stream >> entry.material.emissive.x >> entry.material.emissive.y >> entry.material.emissive.z;
        } else if (key == "Ns") {
            stream >> entry.material.shininess;
        } else if (key == "d") {
            stream >> entry.material.opacity;
        } else if (key == "Tr") {
            float transparency = 0.0f;
            stream >> transparency;
            entry.material.opacity = 1.0f - transparency;
        } else if (key == "map_Kd") {
            std::string remainder;
            std::getline(stream, remainder);
            remainder = trim(remainder);
            if (!remainder.empty()) {
                entry.texturePath = path.parent_path() / remainder;
                entry.hasTexture = true;
            }
        }
    }

    if (!current.empty()) {
        if (entry.hasTexture) {
            entry.material.albedo = textures.load(entry.texturePath, true);
        }
        out[current] = entry.material;
    }
}

} // namespace

const Texture* TextureCache::load(const std::filesystem::path& path, bool srgb) {
    std::error_code error;
    std::filesystem::path absolute = std::filesystem::weakly_canonical(path, error);
    if (error) {
        absolute = path;
    }

    const std::string key = absolute.string();
    const auto existing = textures_.find(key);
    if (existing != textures_.end()) {
        return existing->second.get();
    }

    try {
        auto texture = std::make_unique<Texture>(Texture::fromFile(absolute, srgb, true, true));
        if (texture->id() == 0) {
            return nullptr;
        }
        const Texture* result = texture.get();
        textures_.emplace(key, std::move(texture));
        return result;
    } catch (const std::exception& exception) {
        std::fprintf(stderr, "OBJ: texture '%s' failed: %s\n", absolute.string().c_str(),
                     exception.what());
        return nullptr;
    }
}

Model loadObj(const std::filesystem::path& path, TextureCache& textures) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open OBJ: " + path.string());
    }

    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> texCoords;
    std::vector<glm::vec3> normals;
    std::vector<Triple> faceVertices;
    std::vector<FaceRange> faces;

    std::vector<std::string> materialNames;
    std::unordered_map<std::string, int> materialIds;
    int currentMaterial = -1;

    std::unordered_map<std::string, Material> materials;
    std::string objectName;
    std::size_t lineNumber = 0;

    positions.reserve(200000);
    texCoords.reserve(200000);
    normals.reserve(200000);
    faceVertices.reserve(600000);
    faces.reserve(200000);

    auto internMaterial = [&](const std::string& name) {
        const auto it = materialIds.find(name);
        if (it != materialIds.end()) {
            return it->second;
        }
        const int id = static_cast<int>(materialNames.size());
        materialNames.push_back(name);
        materialIds.emplace(name, id);
        return id;
    };

    std::string line;
    while (std::getline(file, line)) {
        ++lineNumber;
        const std::string clean = trim(line);
        if (clean.empty() || clean[0] == '#') {
            continue;
        }

        std::istringstream stream(clean);
        std::string tag;
        stream >> tag;

        if (tag == "v") {
            glm::vec3 position(0.0f);
            stream >> position.x >> position.y >> position.z;
            positions.push_back(position);
        } else if (tag == "vt") {
            glm::vec2 uv(0.0f);
            stream >> uv.x >> uv.y;
            texCoords.push_back(uv);
        } else if (tag == "vn") {
            glm::vec3 normal(0.0f);
            stream >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        } else if (tag == "o" || tag == "g") {
            if (objectName.empty()) {
                std::string name;
                stream >> name;
                objectName = name;
            }
        } else if (tag == "mtllib") {
            std::string name;
            stream >> name;
            if (!name.empty()) {
                parseMaterialFile(path.parent_path() / name, textures, materials);
            }
        } else if (tag == "usemtl") {
            std::string name;
            stream >> name;
            currentMaterial = internMaterial(name);
        } else if (tag == "f") {
            const std::uint32_t begin = static_cast<std::uint32_t>(faceVertices.size());
            std::string token;

            while (stream >> token) {
                Triple triple;
                const auto first = token.find('/');
                const std::string vText = token.substr(0, first);
                if (vText.empty()) {
                    throw std::runtime_error("OBJ line " + std::to_string(lineNumber) +
                                             ": empty position index");
                }
                triple.v = resolveIndex(std::stoi(vText), positions.size(), "position", lineNumber);

                if (first != std::string::npos) {
                    const auto second = token.find('/', first + 1);
                    const std::string vtText = second == std::string::npos
                                                   ? token.substr(first + 1)
                                                   : token.substr(first + 1, second - first - 1);
                    if (!vtText.empty()) {
                        triple.vt = resolveIndex(std::stoi(vtText), texCoords.size(), "texcoord",
                                                 lineNumber);
                    }
                    if (second != std::string::npos) {
                        const std::string vnText = token.substr(second + 1);
                        if (!vnText.empty()) {
                            triple.vn = resolveIndex(std::stoi(vnText), normals.size(), "normal",
                                                     lineNumber);
                        }
                    }
                }

                faceVertices.push_back(triple);
            }

            const std::uint32_t count = static_cast<std::uint32_t>(faceVertices.size()) - begin;
            if (count >= 3) {
                faces.push_back(FaceRange{begin, count,
                                          currentMaterial >= 0 ? currentMaterial : 0});
            } else {
                faceVertices.resize(begin);
            }
        }
    }

    if (positions.empty() || faces.empty()) {
        throw std::runtime_error("OBJ has no geometry: " + path.string());
    }
    if (materialNames.empty()) {
        materialNames.push_back("default");
    }

    // Build area-weighted smooth normals when the file does not provide them.
    std::vector<glm::vec3> generatedNormals(positions.size(), glm::vec3(0.0f));
    bool needNormals = normals.empty();
    if (!needNormals) {
        for (const Triple& triple : faceVertices) {
            if (triple.vn < 0) {
                needNormals = true;
                break;
            }
        }
    }

    if (needNormals) {
        for (const FaceRange& face : faces) {
            const Triple& a = faceVertices[face.begin];
            for (std::uint32_t i = 1; i + 1 < face.count; ++i) {
                const Triple& b = faceVertices[face.begin + i];
                const Triple& c = faceVertices[face.begin + i + 1];
                const glm::vec3 edge0 = positions[static_cast<std::size_t>(b.v)] -
                                        positions[static_cast<std::size_t>(a.v)];
                const glm::vec3 edge1 = positions[static_cast<std::size_t>(c.v)] -
                                        positions[static_cast<std::size_t>(a.v)];
                const glm::vec3 normal = glm::cross(edge0, edge1);
                generatedNormals[static_cast<std::size_t>(a.v)] += normal;
                generatedNormals[static_cast<std::size_t>(b.v)] += normal;
                generatedNormals[static_cast<std::size_t>(c.v)] += normal;
            }
        }

        for (glm::vec3& normal : generatedNormals) {
            const float length = glm::length(normal);
            normal = length > 1e-12f ? normal / length : glm::vec3(0.0f, 1.0f, 0.0f);
        }
    }

    // Group triangles by material while preserving first-use order.
    Model model;
    model.name = objectName.empty() ? path.stem().string() : objectName;
    model.boundsMin = glm::vec3(1e30f);
    model.boundsMax = glm::vec3(-1e30f);

    for (const glm::vec3& position : positions) {
        model.boundsMin = glm::min(model.boundsMin, position);
        model.boundsMax = glm::max(model.boundsMax, position);
    }

    std::unordered_map<int, std::size_t> submeshByMaterial;
    std::vector<std::unordered_map<VertexKey, std::uint32_t, VertexKeyHash>> maps;

    for (const FaceRange& face : faces) {
        auto submeshIt = submeshByMaterial.find(face.material);
        if (submeshIt == submeshByMaterial.end()) {
            const std::size_t index = model.parts.size();
            model.parts.emplace_back();
            maps.emplace_back();

            const std::string& materialName = materialNames[static_cast<std::size_t>(face.material)];
            const auto materialIt = materials.find(materialName);
            if (materialIt != materials.end()) {
                model.parts.back().material = materialIt->second;
            } else {
                model.parts.back().material.name = materialName;
                std::fprintf(stderr, "OBJ: material '%s' not found in MTL, using defaults\n",
                             materialName.c_str());
            }

            submeshIt = submeshByMaterial.emplace(face.material, index).first;
        }

        SubMesh& submesh = model.parts[submeshIt->second];
        std::unordered_map<VertexKey, std::uint32_t, VertexKeyHash>& map =
            maps[submeshIt->second];

        auto vertexIndex = [&](const Triple& triple) -> std::uint32_t {
            if (triple.v < 0 || static_cast<std::size_t>(triple.v) >= positions.size()) {
                throw std::runtime_error("OBJ: position index out of range in " + path.string());
            }

            const int normalIndex = triple.vn >= 0 ? triple.vn : -1 - triple.v;
            const VertexKey key{triple.v, triple.vt, normalIndex};
            const auto existing = map.find(key);
            if (existing != map.end()) {
                return existing->second;
            }

            Vertex vertex;
            vertex.position = positions[static_cast<std::size_t>(triple.v)];
            if (triple.vn >= 0) {
                if (static_cast<std::size_t>(triple.vn) >= normals.size()) {
                    throw std::runtime_error("OBJ: normal index out of range in " + path.string());
                }
                vertex.normal = normals[static_cast<std::size_t>(triple.vn)];
                const float length = glm::length(vertex.normal);
                if (length > 1e-12f) {
                    vertex.normal /= length;
                }
            } else {
                vertex.normal = generatedNormals[static_cast<std::size_t>(triple.v)];
            }

            if (triple.vt >= 0) {
                if (static_cast<std::size_t>(triple.vt) >= texCoords.size()) {
                    throw std::runtime_error("OBJ: texcoord index out of range in " + path.string());
                }
                vertex.uv = texCoords[static_cast<std::size_t>(triple.vt)];
            }

            const std::uint32_t index = static_cast<std::uint32_t>(submesh.vertices.size());
            submesh.vertices.push_back(vertex);
            map.emplace(key, index);
            return index;
        };

        const std::uint32_t first = vertexIndex(faceVertices[face.begin]);
        for (std::uint32_t i = 1; i + 1 < face.count; ++i) {
            const std::uint32_t b = vertexIndex(faceVertices[face.begin + i]);
            const std::uint32_t c = vertexIndex(faceVertices[face.begin + i + 1]);
            submesh.indices.push_back(first);
            submesh.indices.push_back(b);
            submesh.indices.push_back(c);
        }
    }

    return model;
}

} // namespace gfx
