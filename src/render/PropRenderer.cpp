#include "render/PropRenderer.h"

#include <iostream>

#include "render/shader.h"

bool PropRenderer::init(const std::string &vertPath, const std::string &fragPath)
{
    program_ = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (program_ == 0)
    {
        std::cerr << "PropRenderer: failed to load shaders." << std::endl;
        return false;
    }
    vpLoc_ = glGetUniformLocation(program_, "VP");
    modelLoc_ = glGetUniformLocation(program_, "model");
    colourLoc_ = glGetUniformLocation(program_, "colour");
    sunLoc_ = glGetUniformLocation(program_, "sunDirection");
    cameraPosLoc_ = glGetUniformLocation(program_, "cameraPos");
    fogColorLoc_ = glGetUniformLocation(program_, "fogColor");
    fogStartLoc_ = glGetUniformLocation(program_, "fogStart");
    fogEndLoc_ = glGetUniformLocation(program_, "fogEnd");
    return true;
}

void PropRenderer::begin(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    glUseProgram(program_);
    glUniformMatrix4fv(vpLoc_, 1, GL_FALSE, &viewProj[0][0]);
    glUniform3fv(sunLoc_, 1, &sunDirection[0]);
    glUniform3fv(cameraPosLoc_, 1, &cameraPos[0]);
    glUniform3fv(fogColorLoc_, 1, &fogColor[0]);
    glUniform1f(fogStartLoc_, fogStart);
    glUniform1f(fogEndLoc_, fogEnd);
}

void PropRenderer::draw(const Mesh &mesh, const glm::mat4 &model, const glm::vec3 &colour) const
{
    glUniformMatrix4fv(modelLoc_, 1, GL_FALSE, &model[0][0]);
    glUniform3fv(colourLoc_, 1, &colour[0]);
    mesh.draw();
}

void PropRenderer::cleanup()
{
    if (program_)
        glDeleteProgram(program_);
    program_ = 0;
}
