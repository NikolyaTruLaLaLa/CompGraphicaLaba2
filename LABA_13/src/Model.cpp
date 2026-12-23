#include "Model.h"

#include <iostream>

bool ModelGpu::upload(const MeshData& mesh)
{
    release();

    if (mesh.vertices.empty() || mesh.indices.empty())
    {
        std::cerr << "cannot upload empty mesh: " << mesh.sourcePath << '\n';
        return false;
    }

    vertexCount = mesh.vertices.size();
    indexCount = static_cast<GLsizei>(mesh.indices.size());
    instanceCapacity = 16;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glGenBuffers(1, &instanceVbo);

    glBindVertexArray(vao);

    // Геометрия: позиция (location 0), UV (1), нормаль (2).
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(MeshVertex)), mesh.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)), mesh.indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<const void*>(offsetof(MeshVertex, px)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<const void*>(offsetof(MeshVertex, u)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), reinterpret_cast<const void*>(offsetof(MeshVertex, nx)));

    // Буфер экземпляров: одна матрица model на экземпляр (4 атрибута по vec4).
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instanceCapacity * sizeof(Mat4)), nullptr, GL_DYNAMIC_DRAW);

    for (int column = 0; column < 4; ++column)
    {
        const GLuint location = static_cast<GLuint>(3 + column);
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, 4, GL_FLOAT, GL_FALSE, sizeof(Mat4), reinterpret_cast<const void*>(column * sizeof(float) * 4));
        glVertexAttribDivisor(location, 1);
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);

    return true;
}

void ModelGpu::draw(const std::vector<Mat4>& instanceModels)
{
    if (!valid() || instanceModels.empty())
        return;

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);
    if (instanceModels.size() > instanceCapacity)
    {
        instanceCapacity = instanceModels.size();
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(instanceCapacity * sizeof(Mat4)), nullptr, GL_DYNAMIC_DRAW);
    }
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(instanceModels.size() * sizeof(Mat4)), instanceModels.data());

    glDrawElementsInstanced(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(instanceModels.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void ModelGpu::release()
{
    if (instanceVbo != 0)
        glDeleteBuffers(1, &instanceVbo);
    if (ebo != 0)
        glDeleteBuffers(1, &ebo);
    if (vbo != 0)
        glDeleteBuffers(1, &vbo);
    if (vao != 0)
        glDeleteVertexArrays(1, &vao);

    instanceVbo = 0;
    ebo = 0;
    vbo = 0;
    vao = 0;
    indexCount = 0;
    vertexCount = 0;
    instanceCapacity = 0;
}
