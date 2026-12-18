#include "render/Sky.h"

#include <iostream>

#include "render/shader.h"
#include "render/Atmosphere.h"

bool Sky::init(const std::string &vertPath, const std::string &fragPath)
{
    program_ = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (program_ == 0)
    {
        std::cerr << "Sky: failed to load shaders." << std::endl;
        return false;
    }
    invVPLoc_ = glGetUniformLocation(program_, "invViewProj");
    cameraPosLoc_ = glGetUniformLocation(program_, "cameraPos");
    sunLoc_ = glGetUniformLocation(program_, "sunDirection");
    horizonLoc_ = glGetUniformLocation(program_, "horizonColor");
    zenithLoc_ = glGetUniformLocation(program_, "zenithColor");

    glGenVertexArrays(1, &vao_);
    return true;
}

void Sky::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    const glm::mat4 invViewProj = glm::inverse(viewProj);

    // The sky is the backdrop: no depth test, no culling for this one triangle
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glUseProgram(program_);
    glUniformMatrix4fv(invVPLoc_, 1, GL_FALSE, &invViewProj[0][0]);
    glUniform3fv(cameraPosLoc_, 1, &cameraPos[0]);
    glUniform3fv(sunLoc_, 1, &sunDirection[0]);
    glUniform3fv(horizonLoc_, 1, &horizonColor[0]);
    glUniform3fv(zenithLoc_, 1, &zenithColor[0]);
    glUniform1f(glGetUniformLocation(program_, "starAmount"), atmosphere().nightness);

    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void Sky::cleanup()
{
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    if (program_)
        glDeleteProgram(program_);
    vao_ = program_ = 0;
}
