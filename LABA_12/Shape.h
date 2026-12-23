#pragma once
#include <GL/glew.h>
#include <vector>

// Общий формат вершины для всех объектов:
// координаты (location 0), цвет (location 1), текстурные координаты (location 2).
struct Vertex
{
    GLfloat x, y, z;
    GLfloat r, g, b;
    GLfloat u, v;
};

// VAO + VBO с вершинами одного объекта.
struct Mesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
};

void InitMesh(Mesh& mesh, const std::vector<Vertex>& vertices);
void DrawMesh(const Mesh& mesh);
void ReleaseMesh(Mesh& mesh);

// Геометрия объектов сцены.
std::vector<Vertex> BuildTetrahedron();
std::vector<Vertex> BuildCube(float halfSize, bool colored);
std::vector<Vertex> BuildGradientCircle(float radius, int segments);
