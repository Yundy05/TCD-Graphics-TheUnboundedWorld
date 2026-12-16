#include "render/Mesh.h"

#include <glm/glm.hpp>

#include <cmath>

void Mesh::create(const std::vector<float> &interleaved, const std::vector<GLuint> &indices)
{
    indexCount_ = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, interleaved.size() * sizeof(float), interleaved.data(),
                 GL_STATIC_DRAW);

    glGenBuffers(1, &ebo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(),
                 GL_STATIC_DRAW);

    const GLsizei stride = 6 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void Mesh::draw() const
{
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Mesh::cleanup()
{
    if (ebo_)
        glDeleteBuffers(1, &ebo_);
    if (vbo_)
        glDeleteBuffers(1, &vbo_);
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    ebo_ = vbo_ = vao_ = 0;
    indexCount_ = 0;
}

Mesh Mesh::makeCube()
{
    // Each face: outward normal n and two tangents u, v with cross(u, v) = n
    struct Face
    {
        glm::vec3 n, u, v;
    };
    const Face faces[6] = {
        {glm::vec3(1, 0, 0), glm::vec3(0, 1, 0), glm::vec3(0, 0, 1)},
        {glm::vec3(-1, 0, 0), glm::vec3(0, 0, 1), glm::vec3(0, 1, 0)},
        {glm::vec3(0, 1, 0), glm::vec3(0, 0, 1), glm::vec3(1, 0, 0)},
        {glm::vec3(0, -1, 0), glm::vec3(1, 0, 0), glm::vec3(0, 0, 1)},
        {glm::vec3(0, 0, 1), glm::vec3(1, 0, 0), glm::vec3(0, 1, 0)},
        {glm::vec3(0, 0, -1), glm::vec3(0, 1, 0), glm::vec3(1, 0, 0)},
    };
    const float cornerU[4] = {-1.0f, 1.0f, 1.0f, -1.0f};
    const float cornerV[4] = {-1.0f, -1.0f, 1.0f, 1.0f};

    std::vector<float> verts;
    std::vector<GLuint> idx;
    for (const Face &f : faces)
    {
        const GLuint base = static_cast<GLuint>(verts.size() / 6);
        for (int c = 0; c < 4; ++c)
        {
            const glm::vec3 p =
                (f.n + f.u * cornerU[c] + f.v * cornerV[c]) * 0.5f + glm::vec3(0.0f, 0.5f, 0.0f);
            verts.insert(verts.end(), {p.x, p.y, p.z, f.n.x, f.n.y, f.n.z});
        }
        idx.insert(idx.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }

    Mesh m;
    m.create(verts, idx);
    return m;
}

Mesh Mesh::makeCone(int segments)
{
    const float R = 0.5f;
    const float H = 1.0f;
    const float TWO_PI = 6.28318530718f;

    std::vector<float> verts;
    std::vector<GLuint> idx;

    auto pushVertex = [&](const glm::vec3 &p, const glm::vec3 &n)
    {
        verts.insert(verts.end(), {p.x, p.y, p.z, n.x, n.y, n.z});
        return static_cast<GLuint>(verts.size() / 6 - 1);
    };
    auto sideNormal = [&](float a)
    {
        return glm::normalize(glm::vec3(H * std::cos(a), R, H * std::sin(a)));
    };

    // Sloped side: one triangle per segment, smooth normals
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = TWO_PI * i / segments;
        const float a1 = TWO_PI * (i + 1) / segments;
        const float am = 0.5f * (a0 + a1);

        const GLuint v1 = pushVertex(glm::vec3(R * std::cos(a1), 0.0f, R * std::sin(a1)), sideNormal(a1));
        const GLuint v0 = pushVertex(glm::vec3(R * std::cos(a0), 0.0f, R * std::sin(a0)), sideNormal(a0));
        const GLuint va = pushVertex(glm::vec3(0.0f, H, 0.0f), sideNormal(am));
        idx.insert(idx.end(), {v1, v0, va});
    }

    // Flat base, facing down
    const glm::vec3 down(0.0f, -1.0f, 0.0f);
    const GLuint centre = pushVertex(glm::vec3(0.0f), down);
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = TWO_PI * i / segments;
        const float a1 = TWO_PI * (i + 1) / segments;
        const GLuint p0 = pushVertex(glm::vec3(R * std::cos(a0), 0.0f, R * std::sin(a0)), down);
        const GLuint p1 = pushVertex(glm::vec3(R * std::cos(a1), 0.0f, R * std::sin(a1)), down);
        idx.insert(idx.end(), {centre, p0, p1});
    }

    Mesh m;
    m.create(verts, idx);
    return m;
}

Mesh Mesh::makeFrustum(float topRatio, int segments)
{
    const float R0 = 0.5f;
    const float R1 = 0.5f * topRatio;
    const float TWO_PI = 6.28318530718f;

    std::vector<float> verts;
    std::vector<GLuint> idx;
    auto pushVertex = [&](const glm::vec3 &p, const glm::vec3 &n)
    {
        verts.insert(verts.end(), {p.x, p.y, p.z, n.x, n.y, n.z});
        return static_cast<GLuint>(verts.size() / 6 - 1);
    };

    // side: a bottom and top vertex per angle, sharing one smooth normal
    for (int i = 0; i <= segments; ++i)
    {
        const float a = TWO_PI * i / segments;
        const glm::vec3 n = glm::normalize(glm::vec3(std::cos(a), R0 - R1, std::sin(a)));
        pushVertex(glm::vec3(R0 * std::cos(a), 0.0f, R0 * std::sin(a)), n);
        pushVertex(glm::vec3(R1 * std::cos(a), 1.0f, R1 * std::sin(a)), n);
    }
    for (int i = 0; i < segments; ++i)
    {
        const GLuint b0 = 2 * i, t0 = 2 * i + 1, b1 = 2 * (i + 1), t1 = 2 * (i + 1) + 1;
        idx.insert(idx.end(), {b1, b0, t0, b1, t0, t1});
    }

    // bottom cap, facing down
    const glm::vec3 down(0.0f, -1.0f, 0.0f);
    const GLuint bc = pushVertex(glm::vec3(0.0f), down);
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = TWO_PI * i / segments;
        const float a1 = TWO_PI * (i + 1) / segments;
        const GLuint p0 = pushVertex(glm::vec3(R0 * std::cos(a0), 0.0f, R0 * std::sin(a0)), down);
        const GLuint p1 = pushVertex(glm::vec3(R0 * std::cos(a1), 0.0f, R0 * std::sin(a1)), down);
        idx.insert(idx.end(), {bc, p0, p1});
    }

    // top cap, facing up (same triangles, reversed winding)
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const GLuint tc = pushVertex(glm::vec3(0.0f, 1.0f, 0.0f), up);
    for (int i = 0; i < segments; ++i)
    {
        const float a0 = TWO_PI * i / segments;
        const float a1 = TWO_PI * (i + 1) / segments;
        const GLuint p0 = pushVertex(glm::vec3(R1 * std::cos(a0), 1.0f, R1 * std::sin(a0)), up);
        const GLuint p1 = pushVertex(glm::vec3(R1 * std::cos(a1), 1.0f, R1 * std::sin(a1)), up);
        idx.insert(idx.end(), {tc, p1, p0});
    }

    Mesh m;
    m.create(verts, idx);
    return m;
}
