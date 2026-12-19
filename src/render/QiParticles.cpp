#include "render/QiParticles.h"

#include <algorithm>
#include <iostream>
#include <vector>

#include "render/shader.h"

namespace
{
    float rand01(unsigned &s)
    {
        s = s * 1664525u + 1013904223u;
        return static_cast<float>(s >> 8) / 16777216.0f;
    }
} // namespace

bool QiParticles::init(const std::string &vertPath, const std::string &fragPath)
{
    program_ = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (program_ == 0)
    {
        std::cerr << "QiParticles: failed to load shaders." << std::endl;
        return false;
    }

    // Four random numbers per particle; the vertex shader turns them into a moving position
    std::vector<float> seeds(static_cast<size_t>(kMax) * 4);
    unsigned s = 12345u;
    for (float &v : seeds)
        v = rand01(s);

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(seeds.size() * sizeof(float)), seeds.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glBindVertexArray(0);
    return true;
}

void QiParticles::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos, const glm::vec3 &centre,
                         float time, float nightness, float pixelScale, float amount)
{
    const int n = glm::clamp(static_cast<int>(kMax * amount), 0, kMax);
    if (n == 0)
        return;

    glUseProgram(program_);
    glUniformMatrix4fv(glGetUniformLocation(program_, "VP"), 1, GL_FALSE, &viewProj[0][0]);
    glUniform3fv(glGetUniformLocation(program_, "cameraPos"), 1, &cameraPos[0]);
    glUniform3fv(glGetUniformLocation(program_, "centre"), 1, &centre[0]);
    glUniform1f(glGetUniformLocation(program_, "time"), time);
    glUniform1f(glGetUniformLocation(program_, "box"), boxSize);
    glUniform1f(glGetUniformLocation(program_, "nightness"), nightness);
    glUniform1f(glGetUniformLocation(program_, "pixelScale"), pixelScale);
    glUniform1f(glGetUniformLocation(program_, "fogStart"), fogStart);
    glUniform1f(glGetUniformLocation(program_, "fogEnd"), fogEnd);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // additive: overlapping sparkles add up
    glDepthMask(GL_FALSE);             // test against the scene, but don't write depth

    glBindVertexArray(vao_);
    glDrawArrays(GL_POINTS, 0, n);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void QiParticles::cleanup()
{
    if (program_)
        glDeleteProgram(program_);
    if (vbo_)
        glDeleteBuffers(1, &vbo_);
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    program_ = vbo_ = vao_ = 0;
}
