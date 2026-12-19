#include "render/PropRenderer.h"

#include <iostream>
#include <string>

#include "render/shader.h"
#include "render/ShadowMap.h"
#include "render/Texture.h"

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
    materialLoc_ = glGetUniformLocation(program_, "material");
    sunLoc_ = glGetUniformLocation(program_, "sunDirection");
    cameraPosLoc_ = glGetUniformLocation(program_, "cameraPos");
    fogColorLoc_ = glGetUniformLocation(program_, "fogColor");
    fogStartLoc_ = glGetUniformLocation(program_, "fogStart");
    fogEndLoc_ = glGetUniformLocation(program_, "fogEnd");
    return true;
}

bool PropRenderer::loadMaterials(const std::string &dir)
{
    static const char *files[kMaterialCount] = {
        "bark.jpg", "bamboo.jpg", "boulder.jpg", "pillar.jpg", "peak.jpg",
        "plaster.jpg", "brick.jpg", "roof.jpg", "snow.jpg"};

    bool ok = true;
    glUseProgram(program_);
    for (int i = 0; i < kMaterialCount; ++i)
    {
        matTex_[i] = loadTexture2D(dir + "/" + files[i]);
        if (!matTex_[i])
        {
            std::cerr << "PropRenderer: could not load " << dir << "/" << files[i] << std::endl;
            ok = false;
        }
        const std::string name = "matTex" + std::to_string(i + 1);
        glUniform1i(glGetUniformLocation(program_, name.c_str()), kFirstUnit + i);
    }
    return ok;
}

void PropRenderer::begin(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    glUseProgram(program_);
    if (shadow)
        shadow->apply(program_);

    for (int i = 0; i < kMaterialCount; ++i)
    {
        glActiveTexture(GL_TEXTURE0 + kFirstUnit + i);
        glBindTexture(GL_TEXTURE_2D, matTex_[i]);
    }
    glActiveTexture(GL_TEXTURE0);

    glUniformMatrix4fv(vpLoc_, 1, GL_FALSE, &viewProj[0][0]);
    glUniform3fv(sunLoc_, 1, &sunDirection[0]);
    glUniform3fv(cameraPosLoc_, 1, &cameraPos[0]);
    glUniform3fv(fogColorLoc_, 1, &fogColor[0]);
    glUniform1f(fogStartLoc_, fogStart);
    glUniform1f(fogEndLoc_, fogEnd);
}

void PropRenderer::draw(const Mesh &mesh, const glm::mat4 &model, const glm::vec3 &colour, int material) const
{
    if (depthMode_)
    {
        glUniformMatrix4fv(depthModelLoc_, 1, GL_FALSE, &model[0][0]);
        mesh.draw();
        return;
    }
    glUniformMatrix4fv(modelLoc_, 1, GL_FALSE, &model[0][0]);
    glUniform3fv(colourLoc_, 1, &colour[0]);
    glUniform1i(materialLoc_, material);
    mesh.draw();
}

bool PropRenderer::initDepth(const std::string &vertPath, const std::string &fragPath)
{
    depthProgram_ = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (depthProgram_ == 0)
    {
        std::cerr << "PropRenderer: failed to load depth shaders." << std::endl;
        return false;
    }
    depthVpLoc_ = glGetUniformLocation(depthProgram_, "lightVP");
    depthModelLoc_ = glGetUniformLocation(depthProgram_, "model");
    return true;
}

void PropRenderer::beginDepth(const glm::mat4 &lightVP)
{
    depthMode_ = true;
    glUseProgram(depthProgram_);
    glUniformMatrix4fv(depthVpLoc_, 1, GL_FALSE, &lightVP[0][0]);
}

void PropRenderer::endDepth()
{
    depthMode_ = false;
}

void PropRenderer::cleanup()
{
    for (GLuint &t : matTex_)
    {
        if (t)
            glDeleteTextures(1, &t);
        t = 0;
    }

    if (program_)
        glDeleteProgram(program_);
    program_ = 0;

    if (depthProgram_)
        glDeleteProgram(depthProgram_);
    depthProgram_ = 0;
}
