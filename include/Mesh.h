#pragma once
#include <vector>
#include <GL/glew.h>

struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    Vertex(float x = 0.0f, float y = 0.0f, float z = 0.0f, float nx = 0.0f, float ny = 0.0f, float nz = 0.0f) : x(x), y(y), z(z), nx(nx), ny(ny), nz(nz) {}
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int VAO, VBO, EBO;
    bool dirty = false;

    Mesh();
    ~Mesh();
    void setupBuffers();
    void updateBuffers();
    void draw();
};

class BatchRenderer {
public:
    std::vector<Mesh*> meshes;
    unsigned int VAO, VBO, EBO;
    std::vector<Vertex> allVertices;
    std::vector<unsigned int> allIndices;
    std::vector<size_t> vertexOffsets;
    std::vector<size_t> indexOffsets;

    BatchRenderer();
    ~BatchRenderer();
    void addMesh(Mesh* mesh);
    void buildBatch();
    void updateDirtyMeshes();
    void draw();
};