#include "render/Ground.h"

#include <cmath>
#include <iostream>
#include <vector>
#include <algorithm>

#include "render/shader.h"
#include "render/ShadowMap.h"
#include "world/Terrain.h"
#include "render/Atmosphere.h"

bool Ground::init(const std::string &vertPath, const std::string &fragPath)
{
    program_ = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (program_ == 0)
    {
        std::cerr << "Ground: failed to load shaders." << std::endl;
        return false;
    }

    vpLoc_ = glGetUniformLocation(program_, "VP");
    centreLoc_ = glGetUniformLocation(program_, "centre");
    halfSizeLoc_ = glGetUniformLocation(program_, "halfSize");
    cameraPosLoc_ = glGetUniformLocation(program_, "cameraPos");
    fogColorLoc_ = glGetUniformLocation(program_, "fogColor");
    tileSizeLoc_ = glGetUniformLocation(program_, "tileSize");
    fogStartLoc_ = glGetUniformLocation(program_, "fogStart");
    fogEndLoc_ = glGetUniformLocation(program_, "fogEnd");
    sunLoc_ = glGetUniformLocation(program_, "sunDirection");
    texLoc_ = glGetUniformLocation(program_, "groundTex");

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);

    glGenBuffers(1, &ebo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        3 * sizeof(float), reinterpret_cast<void *>(0));
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    rebuildTerrain(0.0f, 0.0f);
    return true;
}

void Ground::rebuildTerrain(float centreX, float centreZ)
{
    const int radius =
        std::max(1, static_cast<int>(std::ceil(halfSize / terrain::spacing)));
    const int side = radius * 2 + 1;

    const float startX = centreX - radius * terrain::spacing;
    const float startZ = centreZ - radius * terrain::spacing;

    std::vector<float> vertices;
    std::vector<GLuint> indices;

    vertices.reserve(static_cast<size_t>(side) * side * 3);
    indices.reserve(static_cast<size_t>(side - 1) * (side - 1) * 6);

    for (int z = 0; z < side; ++z)
    {
        for (int x = 0; x < side; ++x)
        {
            const float wx = startX + x * terrain::spacing;
            const float wz = startZ + z * terrain::spacing;

            vertices.insert(vertices.end(), {wx, terrain::vertexHeight(wx, wz), wz});
        }
    }

    for (int z = 0; z < side - 1; ++z)
    {
        for (int x = 0; x < side - 1; ++x)
        {
            const GLuint a = static_cast<GLuint>(z * side + x);
            const GLuint b = a + side;
            const GLuint c = b + 1;
            const GLuint d = a + 1;

            indices.insert(indices.end(), {a, b, c, a, c, d});
        }
    }

    terrainIndexCount_ = static_cast<GLsizei>(indices.size());

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        indices.size() * sizeof(GLuint),
        indices.data(),
        GL_STATIC_DRAW);

    glBindVertexArray(0);
}

void Ground::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    // Move the grid only every 100 world units.
    constexpr int snapCells = 5;

    const int cellX = static_cast<int>(
        std::floor(cameraPos.x / (terrain::spacing * snapCells)));
    const int cellZ = static_cast<int>(
        std::floor(cameraPos.z / (terrain::spacing * snapCells)));

    if (cellX != terrainCellX_ || cellZ != terrainCellZ_)
    {
        terrainCellX_ = cellX;
        terrainCellZ_ = cellZ;

        rebuildTerrain(
            cellX * terrain::spacing * snapCells,
            cellZ * terrain::spacing * snapCells);
    }

    const glm::vec3 centre(0.0f);

    glUseProgram(program_);
    if (shadow)
        shadow->apply(program_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(texLoc_, 0);
    glUniformMatrix4fv(vpLoc_, 1, GL_FALSE, &viewProj[0][0]);
    glUniform3fv(centreLoc_, 1, &centre[0]);
    glUniform1f(halfSizeLoc_, halfSize);
    glUniform3fv(cameraPosLoc_, 1, &cameraPos[0]);
    glUniform3fv(fogColorLoc_, 1, &fogColor[0]);
    glUniform1f(tileSizeLoc_, tileSize);
    glUniform1f(fogStartLoc_, fogStart);
    glUniform1f(fogEndLoc_, fogEnd);
    glUniform3fv(sunLoc_, 1, &sunDirection[0]);
    atmosphere().uploadCurrent();

    glBindVertexArray(vao_);
    glDrawElements(
        GL_TRIANGLES, terrainIndexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void Ground::cleanup()
{
    if (ebo_)
        glDeleteBuffers(1, &ebo_);
    if (vbo_)
        glDeleteBuffers(1, &vbo_);
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    if (program_)
        glDeleteProgram(program_);
    ebo_ = vbo_ = vao_ = program_ = 0;
}
