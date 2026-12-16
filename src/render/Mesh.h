#pragma once
#include <glad/gl.h>

#include <vector>

// A static triangle mesh with interleaved position (3 floats) + normal (3 floats).
// Meshes are built sitting on y = 0, so they stand on the ground when placed at y = 0.
class Mesh
{
public:
    void create(const std::vector<float> &interleaved, const std::vector<GLuint> &indices);
    void draw() const;
    void cleanup();

    // Unit cube: x,z in [-0.5, 0.5], y in [0, 1]
    static Mesh makeCube();
    // Cone: base radius 0.5 at y = 0, apex at y = 1
    static Mesh makeCone(int segments = 24);
    // Round tube: bottom radius 0.5 at y = 0, top radius 0.5 * topRatio at y = 1
    // (topRatio < 1 narrows, > 1 flares). Smooth normals, flat caps.
    static Mesh makeFrustum(float topRatio, int segments = 24);

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};
