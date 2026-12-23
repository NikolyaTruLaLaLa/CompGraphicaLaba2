#include "ObjLoader.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace
{
struct RawVec2
{
    float u = 0.0f;
    float v = 0.0f;
};

struct RawVec3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

int parseIndex(const std::string& token)
{
    if (token.empty())
        return 0;
    std::size_t consumed = 0;
    const int value = std::stoi(token, &consumed);
    if (consumed != token.size())
        throw std::runtime_error("invalid index token: " + token);
    return value;
}

int resolveIndex(int raw, int count, const char* what, int lineNumber)
{
    if (raw == 0)
        throw std::runtime_error("line " + std::to_string(lineNumber) + ": zero " + what + " index");
    const int resolved = raw > 0 ? raw - 1 : count + raw;
    if (resolved < 0 || resolved >= count)
    {
        throw std::runtime_error("line " + std::to_string(lineNumber) + ": " + what +
                                 " index out of range: " + std::to_string(raw));
    }
    return resolved;
}
}

MeshData loadObjModel(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("could not open OBJ file: " + path);

    std::vector<RawVec3> positions;
    std::vector<RawVec2> texCoords;
    std::vector<RawVec3> normals;

    MeshData mesh;
    mesh.sourcePath = path;
    mesh.boundsMin = { std::numeric_limits<float>::max(),
                       std::numeric_limits<float>::max(),
                       std::numeric_limits<float>::max() };
    mesh.boundsMax = { -std::numeric_limits<float>::max(),
                       -std::numeric_limits<float>::max(),
                       -std::numeric_limits<float>::max() };

    std::map<std::tuple<int, int, int>, std::uint32_t> uniqueVertices;
    bool anyCornerMissingNormal = false;
    bool anyCornerHasTexCoord = false;

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line))
    {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::size_t commentPos = line.find('#');
        if (commentPos != std::string::npos)
            line.resize(commentPos);

        std::istringstream stream(line);
        std::string prefix;
        if (!(stream >> prefix))
            continue;

        if (prefix == "o")
        {
            std::string rest;
            std::getline(stream, rest);
            if (!rest.empty() && rest.front() == ' ')
                rest.erase(rest.begin());
            mesh.objectName = rest;
        }
        else if (prefix == "v")
        {
            RawVec3 p;
            if (!(stream >> p.x >> p.y >> p.z))
                throw std::runtime_error("line " + std::to_string(lineNumber) + ": bad vertex");
            positions.push_back(p);
        }
        else if (prefix == "vt")
        {
            RawVec2 t;
            if (!(stream >> t.u >> t.v))
            {
                stream.clear();
                std::istringstream retry(line);
                std::string tag;
                retry >> tag >> t.u;
                t.v = 0.0f;
            }
            texCoords.push_back(t);
        }
        else if (prefix == "vn")
        {
            RawVec3 n;
            if (!(stream >> n.x >> n.y >> n.z))
                throw std::runtime_error("line " + std::to_string(lineNumber) + ": bad normal");
            normals.push_back(n);
        }
        else if (prefix == "f")
        {
            std::vector<std::uint32_t> polygon;
            std::string token;
            while (stream >> token)
            {
                const std::size_t slash1 = token.find('/');
                int rawV = 0, rawVt = 0, rawVn = 0;
                try
                {
                    if (slash1 == std::string::npos)
                    {
                        rawV = parseIndex(token);
                    }
                    else
                    {
                        rawV = parseIndex(token.substr(0, slash1));
                        const std::size_t slash2 = token.find('/', slash1 + 1);
                        const std::string vtPart = token.substr(
                            slash1 + 1, slash2 == std::string::npos ? std::string::npos : slash2 - slash1 - 1);
                        if (!vtPart.empty())
                            rawVt = parseIndex(vtPart);
                        if (slash2 != std::string::npos)
                        {
                            const std::string vnPart = token.substr(slash2 + 1);
                            if (!vnPart.empty())
                                rawVn = parseIndex(vnPart);
                        }
                    }
                }
                catch (const std::exception&)
                {
                    throw std::runtime_error("line " + std::to_string(lineNumber) + ": bad face token: " + token);
                }

                const int vi = resolveIndex(rawV, static_cast<int>(positions.size()), "vertex", lineNumber);
                const int ti = rawVt != 0
                    ? resolveIndex(rawVt, static_cast<int>(texCoords.size()), "texcoord", lineNumber)
                    : -1;
                const int ni = rawVn != 0
                    ? resolveIndex(rawVn, static_cast<int>(normals.size()), "normal", lineNumber)
                    : -1;

                if (ti >= 0)
                    anyCornerHasTexCoord = true;
                if (ni < 0)
                    anyCornerMissingNormal = true;

                const auto key = std::make_tuple(vi, ti, ni);
                auto it = uniqueVertices.find(key);
                std::uint32_t vertexIndex = 0;
                if (it == uniqueVertices.end())
                {
                    MeshVertex vertex;
                    vertex.px = positions[vi].x;
                    vertex.py = positions[vi].y;
                    vertex.pz = positions[vi].z;
                    if (ti >= 0)
                    {
                        vertex.u = texCoords[ti].u;
                        vertex.v = texCoords[ti].v;
                    }
                    if (ni >= 0)
                    {
                        vertex.nx = normals[ni].x;
                        vertex.ny = normals[ni].y;
                        vertex.nz = normals[ni].z;
                    }
                    else
                    {
                        vertex.nx = 0.0f;
                        vertex.ny = 0.0f;
                        vertex.nz = 0.0f;
                    }

                    vertexIndex = static_cast<std::uint32_t>(mesh.vertices.size());
                    mesh.vertices.push_back(vertex);
                    uniqueVertices.emplace(key, vertexIndex);

                    mesh.boundsMin.x = std::min(mesh.boundsMin.x, vertex.px);
                    mesh.boundsMin.y = std::min(mesh.boundsMin.y, vertex.py);
                    mesh.boundsMin.z = std::min(mesh.boundsMin.z, vertex.pz);
                    mesh.boundsMax.x = std::max(mesh.boundsMax.x, vertex.px);
                    mesh.boundsMax.y = std::max(mesh.boundsMax.y, vertex.py);
                    mesh.boundsMax.z = std::max(mesh.boundsMax.z, vertex.pz);
                }
                else
                {
                    vertexIndex = it->second;
                }
                polygon.push_back(vertexIndex);
            }

            if (polygon.size() < 3)
                throw std::runtime_error("line " + std::to_string(lineNumber) + ": face has fewer than 3 vertices");

            ++mesh.sourcePolygons;
            for (std::size_t i = 1; i + 1 < polygon.size(); ++i)
            {
                mesh.indices.push_back(polygon[0]);
                mesh.indices.push_back(polygon[i]);
                mesh.indices.push_back(polygon[i + 1]);
            }
        }
    }

    if (mesh.vertices.empty() || mesh.indices.empty())
        throw std::runtime_error("OBJ file has no geometry: " + path);

    mesh.sourceTriangles = mesh.indices.size() / 3;
    mesh.hasTexCoords = anyCornerHasTexCoord;
    mesh.normalsFromFile = !anyCornerMissingNormal;

    if (!mesh.normalsFromFile)
    {
        // Вычисляем сглаженные нормали по граням (взвешенно по площади).
        std::vector<Vec3> accum(mesh.vertices.size(), Vec3{});
        for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
        {
            const std::uint32_t ia = mesh.indices[i];
            const std::uint32_t ib = mesh.indices[i + 1];
            const std::uint32_t ic = mesh.indices[i + 2];
            const Vec3 a{ mesh.vertices[ia].px, mesh.vertices[ia].py, mesh.vertices[ia].pz };
            const Vec3 b{ mesh.vertices[ib].px, mesh.vertices[ib].py, mesh.vertices[ib].pz };
            const Vec3 c{ mesh.vertices[ic].px, mesh.vertices[ic].py, mesh.vertices[ic].pz };
            const Vec3 n = cross(b - a, c - a);
            accum[ia] += n;
            accum[ib] += n;
            accum[ic] += n;
        }
        for (std::size_t i = 0; i < mesh.vertices.size(); ++i)
        {
            const Vec3 n = normalize(accum[i]);
            mesh.vertices[i].nx = n.x;
            mesh.vertices[i].ny = n.y;
            mesh.vertices[i].nz = n.z;
        }
    }
    else
    {
        for (MeshVertex& vertex : mesh.vertices)
        {
            const Vec3 n = normalize({ vertex.nx, vertex.ny, vertex.nz });
            vertex.nx = n.x;
            vertex.ny = n.y;
            vertex.nz = n.z;
        }
    }

    return mesh;
}
