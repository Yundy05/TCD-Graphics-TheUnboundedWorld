#include "render/Ground.h"

#include <cmath>
#include <iostream>

#include "render/shader.h"
#include "render/ShadowMap.h"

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

    // Unit quad in the XZ plane, wound counter-clockwise when seen from above (+Y)
    const GLfloat vertices[] = {
        -1.0f,
        0.0f,
        -1.0f,
        -1.0f,
        0.0f,
        1.0f,
        1.0f,
        0.0f,
        1.0f,
        1.0f,
        0.0f,
        -1.0f,
    };
    const GLuint indices[] = {0, 1, 2, 0, 2, 3};

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glGenBuffers(1, &ebo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (void *)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return true;
}

void Ground::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    // Snap to a multiple of two tiles so the checker pattern never appears to slide
    const float snap = tileSize * 2.0f;
    const glm::vec3 centre(std::floor(cameraPos.x / snap) * snap, 0.0f,
                           std::floor(cameraPos.z / snap) * snap);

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

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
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
