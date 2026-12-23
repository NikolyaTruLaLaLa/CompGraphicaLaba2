#pragma once

// Загрузчик геометрии из текстового формата Wavefront OBJ.
// Поддерживаются v, vt, vn и грани f в форматах v, v/vt, v//vn, v/vt/vn,
// отрицательные (относительные) индексы и n-угольники (триангулируются веером).

#include "Math3D.h"

#include <cstdint>
#include <string>
#include <vector>

struct MeshVertex
{
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    float u = 0.0f, v = 0.0f;
    float nx = 0.0f, ny = 0.0f, nz = 1.0f;
};

struct MeshData
{
    std::string sourcePath;
    std::string objectName;
    std::vector<MeshVertex> vertices;
    std::vector<std::uint32_t> indices;

    std::size_t sourcePolygons = 0; // число строк f в файле (полигонов)
    std::size_t sourceTriangles = 0; // число треугольников после триангуляции
    bool hasTexCoords = false;
    bool normalsFromFile = false;

    Vec3 boundsMin;
    Vec3 boundsMax;
};

// Бросает std::runtime_error при ошибке чтения/разбора файла.
MeshData loadObjModel(const std::string& path);
