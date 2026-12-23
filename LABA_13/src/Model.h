#pragma once

// GPU-представление одной загруженной модели.
// Геометрия загружается в видеопамять один раз; экземпляры рисуются одним
// вызовом glDrawElementsInstanced, а их матрицы приходят через отдельный
// instanced VBO (атрибуты 3..6 с divisor = 1).

#include "Math3D.h"
#include "ObjLoader.h"

#include <GL/glew.h>

#include <cstddef>
#include <vector>

class ModelGpu
{
public:
    ModelGpu() = default;
    ~ModelGpu() = default;
    ModelGpu(const ModelGpu&) = delete;
    ModelGpu& operator=(const ModelGpu&) = delete;

    bool upload(const MeshData& mesh);
    void draw(const std::vector<Mat4>& instanceModels);
    void release();

    bool valid() const { return vao != 0 && indexCount > 0; }
    std::size_t getVertexCount() const { return vertexCount; }
    std::size_t getTriangleCount() const { return static_cast<std::size_t>(indexCount) / 3; }

private:
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLuint instanceVbo = 0;
    GLsizei indexCount = 0;
    std::size_t vertexCount = 0;
    std::size_t instanceCapacity = 0;
};
