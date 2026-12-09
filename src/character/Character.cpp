#include "character/Character.h"

#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <tinygltf.h> // the implementation lives in render/third_party_impl.cpp

#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>
#include <limits>

#include "render/shader.h"
#include "render/ShadowMap.h" 

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

struct Character::Impl
{
    int rootMotionNode = -1;
    bool removeRootMotion = true;

    GLuint programID = 0;
    GLuint depthProgram = 0;
    GLint depthVpLoc = -1, depthModelLoc = -1, depthJointLoc = -1;
    GLint vpLoc = -1, modelLoc = -1, colourLoc = -1, sunLoc = -1, cameraPosLoc = -1;
    GLint fogColorLoc = -1, fogStartLoc = -1, fogEndLoc = -1, jointMatricesLoc = -1;

    tinygltf::Model model;

    // Each VAO corresponds to each mesh primitive in the GLTF model
    struct PrimitiveObject
    {
        GLuint vao;
        std::map<int, GLuint> vbos;
    };
    std::vector<PrimitiveObject> primitiveObjects;

    // Skinning
    struct SkinObject
    {
        std::vector<glm::mat4> inverseBindMatrices;
        std::vector<glm::mat4> globalJointTransforms;
        std::vector<glm::mat4> jointMatrices;
    };
    std::vector<SkinObject> skinObjects;

    // Animation
    struct SamplerObject
    {
        std::vector<float> input;
        std::vector<glm::vec4> output;
        int interpolation;
    };
    struct AnimationObject
    {
        std::vector<SamplerObject> samplers;
    };
    std::vector<AnimationObject> animationObjects;

    // ------------------------------------------------------------------
    // Lab 4: node transforms
    // ------------------------------------------------------------------
    glm::mat4 getNodeTransform(const tinygltf::Node &node)
    {
        glm::mat4 transform(1.0f);
        if (node.matrix.size() == 16)
        {
            transform = glm::make_mat4(node.matrix.data());
        }
        else
        {
            if (node.translation.size() == 3)
            {
                transform = glm::translate(transform, glm::vec3(node.translation[0], node.translation[1], node.translation[2]));
            }
            if (node.rotation.size() == 4)
            {
                glm::quat q(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
                transform *= glm::mat4_cast(q);
            }
            if (node.scale.size() == 3)
            {
                transform = glm::scale(transform, glm::vec3(node.scale[0], node.scale[1], node.scale[2]));
            }
        }
        return transform;
    }

    void computeLocalNodeTransform(const tinygltf::Model &model, int nodeIndex,
                                   std::vector<glm::mat4> &localTransforms)
    {
        const tinygltf::Node &node = model.nodes[nodeIndex];
        localTransforms[nodeIndex] = getNodeTransform(node);
        for (const int childIndex : node.children)
        {
            computeLocalNodeTransform(model, childIndex, localTransforms);
        }
    }

    void computeGlobalNodeTransform(const tinygltf::Model &model,
                                    const std::vector<glm::mat4> &localTransforms,
                                    int nodeIndex, const glm::mat4 &parentTransform,
                                    std::vector<glm::mat4> &globalTransforms)
    {
        globalTransforms[nodeIndex] = parentTransform * localTransforms[nodeIndex];
        const tinygltf::Node &node = model.nodes[nodeIndex];
        for (const int childIndex : node.children)
        {
            computeGlobalNodeTransform(model, localTransforms, childIndex, globalTransforms[nodeIndex], globalTransforms);
        }
    }

    // ------------------------------------------------------------------
    // Lab 4: skinning
    // ------------------------------------------------------------------
    std::vector<SkinObject> prepareSkinning(const tinygltf::Model &model)
    {
        std::vector<SkinObject> result;

        for (size_t i = 0; i < model.skins.size(); i++)
        {
            SkinObject skinObject;
            const tinygltf::Skin &skin = model.skins[i];

            // Read inverseBindMatrices
            const tinygltf::Accessor &accessor = model.accessors[skin.inverseBindMatrices];
            assert(accessor.type == TINYGLTF_TYPE_MAT4);
            const tinygltf::BufferView &bufferView = model.bufferViews[accessor.bufferView];
            const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
            const float *ptr = reinterpret_cast<const float *>(
                buffer.data.data() + accessor.byteOffset + bufferView.byteOffset);

            skinObject.inverseBindMatrices.resize(accessor.count);
            for (size_t j = 0; j < accessor.count; j++)
            {
                float m[16];
                memcpy(m, ptr + j * 16, 16 * sizeof(float));
                skinObject.inverseBindMatrices[j] = glm::make_mat4(m);
            }

            assert(skin.joints.size() == accessor.count);

            skinObject.globalJointTransforms.resize(skin.joints.size());
            skinObject.jointMatrices.resize(skin.joints.size());

            // Joint matrices for the bind pose
            std::vector<glm::mat4> localTransforms(model.nodes.size());
            std::vector<glm::mat4> globalTransforms(model.nodes.size());
            int rootNodeIndex = skin.joints[0];
            computeLocalNodeTransform(model, rootNodeIndex, localTransforms);
            computeGlobalNodeTransform(model, localTransforms, rootNodeIndex, glm::mat4(1.0f), globalTransforms);

            for (size_t j = 0; j < skin.joints.size(); j++)
            {
                int jointNodeIndex = skin.joints[j];
                skinObject.globalJointTransforms[j] = globalTransforms[jointNodeIndex];
                skinObject.jointMatrices[j] = skinObject.globalJointTransforms[j] * skinObject.inverseBindMatrices[j];
            }

            result.push_back(skinObject);
        }
        return result;
    }

    // ------------------------------------------------------------------
    // Lab 4: animation
    // ------------------------------------------------------------------
    int findKeyframeIndex(const std::vector<float> &times, float animationTime)
    {
        int left = 0;
        int right = static_cast<int>(times.size()) - 1;

        while (left <= right)
        {
            int mid = (left + right) / 2;

            if (mid + 1 < static_cast<int>(times.size()) && times[mid] <= animationTime && animationTime < times[mid + 1])
            {
                return mid;
            }
            else if (times[mid] > animationTime)
            {
                right = mid - 1;
            }
            else
            {
                left = mid + 1;
            }
        }
        return static_cast<int>(times.size()) - 2;
    }

    std::vector<AnimationObject> prepareAnimation(const tinygltf::Model &model)
    {
        std::vector<AnimationObject> result;
        for (const auto &anim : model.animations)
        {
            AnimationObject animationObject;

            for (const auto &sampler : anim.samplers)
            {
                SamplerObject samplerObject;

                const tinygltf::Accessor &inputAccessor = model.accessors[sampler.input];
                const tinygltf::BufferView &inputBufferView = model.bufferViews[inputAccessor.bufferView];
                const tinygltf::Buffer &inputBuffer = model.buffers[inputBufferView.buffer];

                assert(inputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);
                assert(inputAccessor.type == TINYGLTF_TYPE_SCALAR);

                // Input (time) values
                samplerObject.input.resize(inputAccessor.count);
                const unsigned char *inputPtr = &inputBuffer.data[inputBufferView.byteOffset + inputAccessor.byteOffset];
                int stride = inputAccessor.ByteStride(inputBufferView);
                for (size_t i = 0; i < inputAccessor.count; ++i)
                {
                    samplerObject.input[i] = *reinterpret_cast<const float *>(inputPtr + i * stride);
                }

                const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
                const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
                const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

                assert(outputAccessor.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);

                const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];

                // Output values
                samplerObject.output.resize(outputAccessor.count);
                for (size_t i = 0; i < outputAccessor.count; ++i)
                {
                    if (outputAccessor.type == TINYGLTF_TYPE_VEC3)
                    {
                        memcpy(&samplerObject.output[i], outputPtr + i * 3 * sizeof(float), 3 * sizeof(float));
                    }
                    else if (outputAccessor.type == TINYGLTF_TYPE_VEC4)
                    {
                        memcpy(&samplerObject.output[i], outputPtr + i * 4 * sizeof(float), 4 * sizeof(float));
                    }
                    else
                    {
                        std::cout << "Unsupport accessor type ..." << std::endl;
                    }
                }

                animationObject.samplers.push_back(samplerObject);
            }
            result.push_back(animationObject);
        }
        return result;
    }

    void updateAnimation(const tinygltf::Model &model, const tinygltf::Animation &anim,
                         const AnimationObject &animationObject, float time,
                         std::vector<glm::mat4> &nodeTransforms)
    {
        // There are many channels so we have to accumulate the transforms
        for (const auto &channel : anim.channels)
        {
            int targetNodeIndex = channel.target_node;
            const auto &sampler = anim.samplers[channel.sampler];

            const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
            const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
            const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

            // Current animation time (wrap if necessary)
            const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
            float animationTime = fmod(time, times.back());

            nodeTransforms.resize(model.nodes.size(), glm::mat4(1.0f));
            int keyframeIndex = findKeyframeIndex(times, animationTime);

            const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
            const float *outputBuf = reinterpret_cast<const float *>(outputPtr);

            float t0 = times[keyframeIndex];
            float t1 = times[keyframeIndex + 1];

            float interpolationFactor = (animationTime - t0) / (t1 - t0);
            interpolationFactor = glm::clamp(interpolationFactor, 0.0f, 1.0f);

            if (sampler.interpolation == "STEP")
            {
                interpolationFactor = 0.0f;
            }

            if (channel.target_path == "translation")
            {
                glm::vec3 translation0, translation1;
                memcpy(&translation0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
                memcpy(&translation1, outputPtr + (keyframeIndex + 1) * 3 * sizeof(float), 3 * sizeof(float));

                glm::vec3 translation = glm::mix(translation0, translation1, interpolationFactor);
                if (removeRootMotion && targetNodeIndex == rootMotionNode)
                {
                    translation.x = translation0.x - (translation0.x - outputBuf[0]);
                    translation.z = translation0.z - (translation0.z - outputBuf[2]);
                }

                nodeTransforms[targetNodeIndex] = glm::translate(nodeTransforms[targetNodeIndex], translation);
            }
            else if (channel.target_path == "rotation")
            {
                const float *q0 = outputBuf + keyframeIndex * 4;
                const float *q1 = outputBuf + (keyframeIndex + 1) * 4;

                // glTF stores x, y, z, w; glm::quat's constructor takes w, x, y, z
                glm::quat rotation0 = glm::quat(q0[3], q0[0], q0[1], q0[2]);
                glm::quat rotation1 = glm::quat(q1[3], q1[0], q1[1], q1[2]);

                glm::quat rotation = glm::slerp(rotation0, rotation1, interpolationFactor);
                nodeTransforms[targetNodeIndex] *= glm::mat4_cast(rotation);
            }
            else if (channel.target_path == "scale")
            {
                glm::vec3 scale0, scale1;
                memcpy(&scale0, outputPtr + keyframeIndex * 3 * sizeof(float), 3 * sizeof(float));
                memcpy(&scale1, outputPtr + (keyframeIndex + 1) * 3 * sizeof(float), 3 * sizeof(float));

                glm::vec3 scale = glm::mix(scale0, scale1, interpolationFactor);
                nodeTransforms[targetNodeIndex] = glm::scale(nodeTransforms[targetNodeIndex], scale);
            }
        }
    }

    void updateSkinning(const std::vector<glm::mat4> &nodeTransforms)
    {
        for (size_t i = 0; i < model.skins.size(); ++i)
        {
            const tinygltf::Skin &skin = model.skins[i];
            SkinObject &skinObject = skinObjects[i];

            if (skin.joints.empty())
            {
                continue;
            }

            std::vector<glm::mat4> globalNodeTransforms(model.nodes.size(), glm::mat4(1.0f));
            int rootNodeIndex = skin.joints[0];

            computeGlobalNodeTransform(model, nodeTransforms, rootNodeIndex, glm::mat4(1.0f), globalNodeTransforms);

            for (size_t j = 0; j < skin.joints.size(); ++j)
            {
                int nodeIndex = skin.joints[j];
                skinObject.globalJointTransforms[j] = globalNodeTransforms[nodeIndex];
                skinObject.jointMatrices[j] = skinObject.globalJointTransforms[j] * skinObject.inverseBindMatrices[j];
            }
        }
    }

    void update(float time)
    {
        if (model.animations.empty() || model.skins.empty())
        {
            return;
        }

        const tinygltf::Animation &animation = model.animations[0];
        const AnimationObject &animationObject = animationObjects[0];

        std::vector<glm::mat4> nodeTransforms(model.nodes.size(), glm::mat4(1.0f));
        updateAnimation(model, animation, animationObject, time, nodeTransforms);
        updateSkinning(nodeTransforms);
    }

    // Finds the node whose translation channel travels furthest horizontally
    void findRootMotionNode()
    {
        rootMotionNode = -1;
        if (model.animations.empty())
            return;

        float best = 0.0f;
        const tinygltf::Animation &anim = model.animations[0];
        for (const auto &channel : anim.channels)
        {
            if (channel.target_path != "translation")
                continue;

            const auto &sampler = anim.samplers[channel.sampler];
            const tinygltf::Accessor &acc = model.accessors[sampler.output];
            const tinygltf::BufferView &bv = model.bufferViews[acc.bufferView];
            const tinygltf::Buffer &buf = model.buffers[bv.buffer];
            const float *p = reinterpret_cast<const float *>(&buf.data[bv.byteOffset + acc.byteOffset]);

            glm::vec3 lo(std::numeric_limits<float>::max());
            glm::vec3 hi(-std::numeric_limits<float>::max());
            for (size_t i = 0; i < acc.count; ++i)
            {
                glm::vec3 v(p[i * 3], p[i * 3 + 1], p[i * 3 + 2]);
                lo = glm::min(lo, v);
                hi = glm::max(hi, v);
            }
            glm::vec3 range = hi - lo;
            float horizontal = std::max(range.x, range.z);
            if (horizontal > best)
            {
                best = horizontal;
                rootMotionNode = channel.target_node;
                std::cout << "Root motion candidate: node " << channel.target_node
                          << " (" << model.nodes[channel.target_node].name << ")"
                          << " travel x/y/z = " << range.x << " / " << range.y << " / " << range.z << std::endl;
            }
        }
    }

    // ------------------------------------------------------------------
    // Lab 4: glTF loading and buffers
    // ------------------------------------------------------------------
    bool loadModel(tinygltf::Model &model, const char *filename)
    {
        tinygltf::TinyGLTF loader;
        std::string err;
        std::string warn;

        bool res = loader.LoadASCIIFromFile(&model, &err, &warn, filename);
        if (!warn.empty())
            std::cout << "WARN: " << warn << std::endl;
        if (!err.empty())
            std::cout << "ERR: " << err << std::endl;

        if (!res)
            std::cout << "Failed to load glTF: " << filename << std::endl;
        else
            std::cout << "Loaded glTF: " << filename << std::endl;

        return res;
    }

    void bindMesh(std::vector<PrimitiveObject> &primitiveObjects,
                  tinygltf::Model &model, tinygltf::Mesh &mesh)
    {
        std::map<int, GLuint> vbos;
        for (size_t i = 0; i < model.bufferViews.size(); ++i)
        {
            const tinygltf::BufferView &bufferView = model.bufferViews[i];

            int target = bufferView.target;

            if (bufferView.target == 0)
            {
                // The bufferView with target == 0 in our model refers to the inverse bind
                // matrices, so it is safe to skip.
                continue;
            }

            const tinygltf::Buffer &buffer = model.buffers[bufferView.buffer];
            GLuint vbo;
            glGenBuffers(1, &vbo);
            glBindBuffer(target, vbo);
            glBufferData(target, bufferView.byteLength,
                         &buffer.data.at(0) + bufferView.byteOffset, GL_STATIC_DRAW);

            vbos[i] = vbo;
        }

        // Each mesh can contain several primitives, each bound to its own VAO
        for (size_t i = 0; i < mesh.primitives.size(); ++i)
        {
            tinygltf::Primitive primitive = mesh.primitives[i];
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

            GLuint vao;
            glGenVertexArrays(1, &vao);
            glBindVertexArray(vao);

            for (auto &attrib : primitive.attributes)
            {
                tinygltf::Accessor accessor = model.accessors[attrib.second];
                int byteStride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);
                glBindBuffer(GL_ARRAY_BUFFER, vbos[accessor.bufferView]);

                int size = 1;
                if (accessor.type != TINYGLTF_TYPE_SCALAR)
                {
                    size = accessor.type;
                }

                int vaa = -1;
                if (attrib.first.compare("POSITION") == 0)
                    vaa = 0;
                if (attrib.first.compare("NORMAL") == 0)
                    vaa = 1;
                if (attrib.first.compare("TEXCOORD_0") == 0)
                    vaa = 2;
                if (attrib.first.compare("JOINTS_0") == 0)
                    vaa = 3;
                if (attrib.first.compare("WEIGHTS_0") == 0)
                    vaa = 4;
                if (vaa > -1)
                {
                    glEnableVertexAttribArray(vaa);
                    glVertexAttribPointer(vaa, size, accessor.componentType,
                                          accessor.normalized ? GL_TRUE : GL_FALSE,
                                          byteStride, BUFFER_OFFSET(accessor.byteOffset));
                }
                else
                {
                    std::cout << "vaa missing: " << attrib.first << std::endl;
                }
            }

            PrimitiveObject primitiveObject;
            primitiveObject.vao = vao;
            primitiveObject.vbos = vbos;
            primitiveObjects.push_back(primitiveObject);

            glBindVertexArray(0);
        }
    }

    void bindModelNodes(std::vector<PrimitiveObject> &primitiveObjects,
                        tinygltf::Model &model, tinygltf::Node &node)
    {
        if ((node.mesh >= 0) && (node.mesh < static_cast<int>(model.meshes.size())))
        {
            bindMesh(primitiveObjects, model, model.meshes[node.mesh]);
        }
        for (size_t i = 0; i < node.children.size(); i++)
        {
            assert((node.children[i] >= 0) && (node.children[i] < static_cast<int>(model.nodes.size())));
            bindModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
        }
    }

    std::vector<PrimitiveObject> bindModel(tinygltf::Model &model)
    {
        std::vector<PrimitiveObject> result;
        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i)
        {
            assert((scene.nodes[i] >= 0) && (scene.nodes[i] < static_cast<int>(model.nodes.size())));
            bindModelNodes(result, model, model.nodes[scene.nodes[i]]);
        }
        return result;
    }

    void drawMesh(const std::vector<PrimitiveObject> &primitiveObjects,
                  tinygltf::Model &model, tinygltf::Mesh &mesh)
    {
        for (size_t i = 0; i < mesh.primitives.size(); ++i)
        {
            GLuint vao = primitiveObjects[i].vao;
            std::map<int, GLuint> vbos = primitiveObjects[i].vbos;

            glBindVertexArray(vao);

            tinygltf::Primitive primitive = mesh.primitives[i];
            tinygltf::Accessor indexAccessor = model.accessors[primitive.indices];

            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vbos.at(indexAccessor.bufferView));

            glDrawElements(primitive.mode, indexAccessor.count,
                           indexAccessor.componentType,
                           BUFFER_OFFSET(indexAccessor.byteOffset));

            glBindVertexArray(0);
        }
    }

    void drawModelNodes(const std::vector<PrimitiveObject> &primitiveObjects,
                        tinygltf::Model &model, tinygltf::Node &node)
    {
        if ((node.mesh >= 0) && (node.mesh < static_cast<int>(model.meshes.size())))
        {
            drawMesh(primitiveObjects, model, model.meshes[node.mesh]);
        }
        for (size_t i = 0; i < node.children.size(); i++)
        {
            drawModelNodes(primitiveObjects, model, model.nodes[node.children[i]]);
        }
    }

    void drawModel(const std::vector<PrimitiveObject> &primitiveObjects, tinygltf::Model &model)
    {
        const tinygltf::Scene &scene = model.scenes[model.defaultScene];
        for (size_t i = 0; i < scene.nodes.size(); ++i)
        {
            drawModelNodes(primitiveObjects, model, model.nodes[scene.nodes[i]]);
        }
    }
};

// ----------------------------------------------------------------------
// Public interface
// ----------------------------------------------------------------------
Character::Character() = default;
Character::~Character() = default;

bool Character::load(const std::string &gltfPath, const std::string &vertPath, const std::string &fragPath)
{
    impl_.reset(new Impl());
    Impl &b = *impl_;

    if (!b.loadModel(b.model, gltfPath.c_str()))
        return false;
    if (b.model.skins.empty() || b.model.animations.empty())
    {
        std::cerr << "Character: the glTF needs a skin and an animation." << std::endl;
        return false;
    }

    b.primitiveObjects = b.bindModel(b.model);
    b.skinObjects = b.prepareSkinning(b.model);
    b.animationObjects = b.prepareAnimation(b.model);
    b.findRootMotionNode();

    b.programID = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (b.programID == 0)
    {
        std::cerr << "Character: failed to load shaders." << std::endl;
        return false;
    }

    b.vpLoc = glGetUniformLocation(b.programID, "VP");
    b.modelLoc = glGetUniformLocation(b.programID, "model");
    b.colourLoc = glGetUniformLocation(b.programID, "colour");
    b.sunLoc = glGetUniformLocation(b.programID, "sunDirection");
    b.cameraPosLoc = glGetUniformLocation(b.programID, "cameraPos");
    b.fogColorLoc = glGetUniformLocation(b.programID, "fogColor");
    b.fogStartLoc = glGetUniformLocation(b.programID, "fogStart");
    b.fogEndLoc = glGetUniformLocation(b.programID, "fogEnd");
    b.jointMatricesLoc = glGetUniformLocation(b.programID, "jointMatrices[0]");

    loaded_ = true;
    return true;
}

void Character::update(float animationTime)
{
    if (!loaded_)
        return;
    impl_->removeRootMotion = inPlace;
    impl_->update(animationTime);
}

void Character::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    if (!loaded_)
        return;
    Impl &b = *impl_;

    if (b.skinObjects.empty() || b.skinObjects[0].jointMatrices.empty())
        return;
    const auto &jointMatrices = b.skinObjects[0].jointMatrices;
    if (jointMatrices.size() > 50)
    {
        std::cerr << "Skin has more joints than the shader supports." << std::endl;
        return;
    }

    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(uniformScale));

    glUseProgram(b.programID);
    if (shadow)
        shadow->apply(b.programID);
    glUniformMatrix4fv(b.vpLoc, 1, GL_FALSE, &viewProj[0][0]);
    glUniformMatrix4fv(b.modelLoc, 1, GL_FALSE, &model[0][0]);
    glUniform3fv(b.colourLoc, 1, &colour[0]);
    glUniform3fv(b.sunLoc, 1, &sunDirection[0]);
    glUniform3fv(b.cameraPosLoc, 1, &cameraPos[0]);
    glUniform3fv(b.fogColorLoc, 1, &fogColor[0]);
    glUniform1f(b.fogStartLoc, fogStart);
    glUniform1f(b.fogEndLoc, fogEnd);

    glUniformMatrix4fv(b.jointMatricesLoc, static_cast<GLsizei>(jointMatrices.size()),
                       GL_FALSE, glm::value_ptr(jointMatrices[0]));

    b.drawModel(b.primitiveObjects, b.model);
}

bool Character::loadDepthShader(const std::string &vertPath, const std::string &fragPath)
{
    if (!loaded_)
        return false;
    Impl &b = *impl_;
    b.depthProgram = LoadShadersFromFile(vertPath.c_str(), fragPath.c_str());
    if (b.depthProgram == 0)
        return false;
    b.depthVpLoc = glGetUniformLocation(b.depthProgram, "lightVP");
    b.depthModelLoc = glGetUniformLocation(b.depthProgram, "model");
    b.depthJointLoc = glGetUniformLocation(b.depthProgram, "jointMatrices[0]");
    return true;
}

void Character::renderDepth(const glm::mat4 &lightVP)
{
    if (!loaded_ || impl_->depthProgram == 0)
        return;
    Impl &b = *impl_;
    if (b.skinObjects.empty() || b.skinObjects[0].jointMatrices.empty())
        return;
    const auto &jointMatrices = b.skinObjects[0].jointMatrices;
    if (jointMatrices.size() > 50)
        return;

    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(uniformScale));

    glUseProgram(b.depthProgram);
    glUniformMatrix4fv(b.depthVpLoc, 1, GL_FALSE, &lightVP[0][0]);
    glUniformMatrix4fv(b.depthModelLoc, 1, GL_FALSE, &model[0][0]);
    glUniformMatrix4fv(b.depthJointLoc, static_cast<GLsizei>(jointMatrices.size()),
                       GL_FALSE, glm::value_ptr(jointMatrices[0]));
    b.drawModel(b.primitiveObjects, b.model);
}

void Character::cleanup()
{
    if (impl_ && impl_->programID)
        glDeleteProgram(impl_->programID);
    if (impl_ && impl_->depthProgram)
        glDeleteProgram(impl_->depthProgram);
    impl_.reset();
    loaded_ = false;
}
