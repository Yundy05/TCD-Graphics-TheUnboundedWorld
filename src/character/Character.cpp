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
#include "render/Mesh.h"
#include "render/PropRenderer.h"
#include "render/Atmosphere.h"

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

// matches "LeftArm" against "LeftArm", "mixamorig:LeftArm", "mixamorig_LeftArm", ...
static bool nameMatches(const std::string &nodeName, const char *bone)
{
    const std::string b(bone);
    if (nodeName.size() < b.size())
        return false;
    if (nodeName.compare(nodeName.size() - b.size(), b.size(), b) != 0)
        return false;
    const std::string prefix = nodeName.substr(0, nodeName.size() - b.size());
    return prefix.empty() || prefix.compare(0, 9, "mixamorig") == 0;
}

// which part of the outfit a bone belongs to (0 robe, 1 trousers, 2 skin, 3 sash, 4 boots)
static int regionForBone(const std::string &n)
{
    auto has = [&](const char *s)
    { return n.find(s) != std::string::npos; };
    if (has("Head") || has("Neck") || has("Hand") || has("Wrist"))
        return 2;
    if (has("Toe") || has("Foot"))
        return 4;
    if (has("Leg"))
        return 1;
    if (has("Hips"))
        return 3;
    return 0; // spine, shoulders, arms
}

struct Character::Impl
{
    int rootMotionNode = -1;
    bool removeRootMotion = true;

    // Heading the clip turns through over one loop: yaw(t) = rootYaw0 + rootYawTotal * t / duration
    float rootYaw0 = 0.0f;
    float rootYawTotal = 0.0f;
    // Pose blending (running <-> idle)
    struct NodePose
    {
        glm::vec3 t = glm::vec3(0.0f);
        glm::quat r = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        glm::vec3 s = glm::vec3(1.0f);
    };
    float runWeight = 0.0f; // 0 = idle, 1 = running
    float idleClock = 0.0f;
    std::vector<int> parent;        // parent node of each node (-1 for none)
    std::vector<NodePose> idleBase; // the custom standing pose
    float armBackDeg = 30.0f;       // how far the elbows swing behind the body
    int spineNode = -1, leftFootNode = -1, rightFootNode = -1;
    // Jump pose
    std::vector<NodePose> restPose;
    float hipsOffsetY = 0.0f;
    float jumpWeight = 0.0f, jumpRise = 0.0f;
    int jLUpLeg = -1, jLLeg = -1, jRUpLeg = -1, jRLeg = -1;
    int jLArm = -1, jLFore = -1, jRArm = -1, jRFore = -1;

    GLuint programID = 0;
    GLuint depthProgram = 0;
    GLint depthVpLoc = -1, depthModelLoc = -1, depthJointLoc = -1;
    GLint vpLoc = -1, modelLoc = -1, colourLoc = -1, sunLoc = -1, cameraPosLoc = -1;
    GLint fogColorLoc = -1, fogStartLoc = -1, fogEndLoc = -1, jointMatricesLoc = -1;
    GLint regionLoc = -1;
    std::vector<GLint> jointRegion;

    tinygltf::Model model;

    // accessories
    std::vector<glm::mat4> boneGlobal; // model-space transform of every node, from the last update
    int nHead = -1, nHips = -1, nSpine1 = -1;
    Mesh cube, cone;
    Mesh meshSleeve, meshThigh, meshShin, meshSkirt, meshRing;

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
            if (i == 0)
                boneGlobal = globalNodeTransforms;
        }
    }

    // Samples the clip at `time` into per-node translation/rotation/scale
    void samplePose(float time, std::vector<NodePose> &pose)
    {
        const tinygltf::Animation &anim = model.animations[0];
        const AnimationObject &animationObject = animationObjects[0];
        pose.assign(model.nodes.size(), NodePose());

        for (const auto &channel : anim.channels)
        {
            const int node = channel.target_node;
            const auto &sampler = anim.samplers[channel.sampler];

            const tinygltf::Accessor &outputAccessor = model.accessors[sampler.output];
            const tinygltf::BufferView &outputBufferView = model.bufferViews[outputAccessor.bufferView];
            const tinygltf::Buffer &outputBuffer = model.buffers[outputBufferView.buffer];

            const std::vector<float> &times = animationObject.samplers[channel.sampler].input;
            const float animationTime = std::fmod(time, times.back());
            const int k = findKeyframeIndex(times, animationTime);

            const unsigned char *outputPtr = &outputBuffer.data[outputBufferView.byteOffset + outputAccessor.byteOffset];
            const float *outputBuf = reinterpret_cast<const float *>(outputPtr);

            float f = (animationTime - times[k]) / (times[k + 1] - times[k]);
            f = glm::clamp(f, 0.0f, 1.0f);
            if (sampler.interpolation == "STEP")
                f = 0.0f;

            if (channel.target_path == "translation")
            {
                glm::vec3 t0, t1;
                memcpy(&t0, outputPtr + k * 3 * sizeof(float), 3 * sizeof(float));
                memcpy(&t1, outputPtr + (k + 1) * 3 * sizeof(float), 3 * sizeof(float));
                glm::vec3 t = glm::mix(t0, t1, f);
                if (removeRootMotion && node == rootMotionNode)
                {
                    // Pin the root over the model's origin (its rest X/Z)
                    const tinygltf::Node &rootNode = model.nodes[rootMotionNode];
                    t.x = rootNode.translation.size() == 3 ? static_cast<float>(rootNode.translation[0]) : 0.0f;
                    t.z = rootNode.translation.size() == 3 ? static_cast<float>(rootNode.translation[2]) : 0.0f;
                }
                pose[node].t = t;
            }
            else if (channel.target_path == "rotation")
            {
                const float *q0 = outputBuf + k * 4;
                const float *q1 = outputBuf + (k + 1) * 4;
                // glTF stores x, y, z, w; glm::quat takes w, x, y, z
                glm::quat r = glm::slerp(glm::quat(q0[3], q0[0], q0[1], q0[2]),
                                         glm::quat(q1[3], q1[0], q1[1], q1[2]), f);
                if (removeRootMotion && node == rootMotionNode)
                {
                    // Remove the heading (turn about the vertical axis)
                    const glm::vec3 fwd = r * glm::vec3(0.0f, 0.0f, 1.0f);
                    r = glm::angleAxis(-std::atan2(fwd.x, fwd.z), glm::vec3(0.0f, 1.0f, 0.0f)) * r;
                    // Remove the sideways lean (the jog banks into its circle); forward lean stays
                    const glm::vec3 up = r * glm::vec3(0.0f, 1.0f, 0.0f);
                    r = glm::angleAxis(std::atan2(up.x, up.y), glm::vec3(0.0f, 0.0f, 1.0f)) * r;
                }
                pose[node].r = r;
            }
            else if (channel.target_path == "scale")
            {
                glm::vec3 s0, s1;
                memcpy(&s0, outputPtr + k * 3 * sizeof(float), 3 * sizeof(float));
                memcpy(&s1, outputPtr + (k + 1) * 3 * sizeof(float), 3 * sizeof(float));
                pose[node].s = glm::mix(s0, s1, f);
            }
        }
    }

    void poseToTransforms(const std::vector<NodePose> &pose, std::vector<glm::mat4> &out)
    {
        out.resize(pose.size());
        for (size_t i = 0; i < pose.size(); ++i)
        {
            out[i] = glm::translate(glm::mat4(1.0f), pose[i].t) * glm::mat4_cast(pose[i].r) *
                     glm::scale(glm::mat4(1.0f), pose[i].s);
        }
    }

    static glm::quat rotateFromTo(glm::vec3 from, glm::vec3 to)
    {
        from = glm::normalize(from);
        to = glm::normalize(to);
        const float d = glm::clamp(glm::dot(from, to), -1.0f, 1.0f);
        if (d > 0.99999f)
            return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        if (d < -0.99999f)
            return glm::angleAxis(3.14159265f, glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::angleAxis(std::acos(d), glm::normalize(glm::cross(from, to)));
    }

    // Rotation of a node in model space, given the pose's local rotations
    glm::quat worldRotation(const std::vector<NodePose> &pose, int node)
    {
        glm::quat q = pose[node].r;
        for (int p = parent[node]; p >= 0; p = parent[p])
            q = pose[p].r * q;
        return q;
    }

    // Turns a bone so that its length axis (local +Y) points along worldDir
    void aimBone(std::vector<NodePose> &pose, int node, const glm::vec3 &worldDir)
    {
        const glm::quat P = parent[node] >= 0 ? worldRotation(pose, parent[node]) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        const glm::quat W = P * pose[node].r;
        const glm::vec3 current = W * glm::vec3(0.0f, 1.0f, 0.0f);
        pose[node].r = glm::inverse(P) * (rotateFromTo(current, worldDir) * W);
    }

    // Standing straight with both hands clasped behind the back
    void buildIdlePose()
    {
        const size_t n = model.nodes.size();
        parent.assign(n, -1);
        for (size_t i = 0; i < n; ++i)
            for (int c : model.nodes[i].children)
                parent[c] = static_cast<int>(i);

        auto find = [&](const char *name)
        {
            for (size_t i = 0; i < n; ++i)
                if (nameMatches(model.nodes[i].name, name))
                    return static_cast<int>(i);
            return -1;
        };
        spineNode = find("Spine1");
        leftFootNode = find("LeftFoot");
        rightFootNode = find("RightFoot");
        const int lArm = find("LeftArm"), lFore = find("LeftForeArm");
        const int rArm = find("RightArm"), rFore = find("RightForeArm");
        const int lHand = find("LeftHand"), lTip = find("L_Wrist_End");

        // Start from the bind pose: upright torso and head, straight legs, flat feet
        idleBase.assign(n, NodePose());
        for (size_t i = 0; i < n; ++i)
        {
            const tinygltf::Node &nd = model.nodes[i];
            if (nd.translation.size() == 3)
                idleBase[i].t = glm::vec3(nd.translation[0], nd.translation[1], nd.translation[2]);
            if (nd.rotation.size() == 4)
                idleBase[i].r = glm::quat(nd.rotation[3], nd.rotation[0], nd.rotation[1], nd.rotation[2]);
            if (nd.scale.size() == 3)
                idleBase[i].s = glm::vec3(nd.scale[0], nd.scale[1], nd.scale[2]);
        }

        // Arms: upper arms hang down and back; forearms form a V meeting on the spine
        if (lArm >= 0 && lFore >= 0 && rArm >= 0 && rFore >= 0 && lHand >= 0 && lTip >= 0 && !model.skins.empty())
        {
            const float a = glm::radians(armBackDeg);
            const glm::vec3 upperDir(0.0f, -std::cos(a), -std::sin(a));
            aimBone(idleBase, lArm, upperDir);
            aimBone(idleBase, rArm, upperDir);

            // Where the elbows ended up (model space)
            const int rootJoint = model.skins[0].joints[0];
            std::vector<glm::mat4> local, global(n);
            poseToTransforms(idleBase, local);
            computeGlobalNodeTransform(model, local, rootJoint, glm::mat4(1.0f), global);
            const glm::vec3 elbowL = glm::vec3(global[lFore][3]);
            const glm::vec3 elbowR = glm::vec3(global[rFore][3]);

            // Forearm length plus (most of) the hand: how far the hand reaches from the elbow
            const auto &ht = model.nodes[lHand].translation;
            const auto &tt = model.nodes[lTip].translation;
            const float handTipFraction = 0.8f; // 0 = wrists meet, 1 = fingertips meet
            const float reach = glm::length(glm::vec3(ht[0], ht[1], ht[2])) +
                                handTipFraction * glm::length(glm::vec3(tt[0], tt[1], tt[2]));

            // Meeting point on the centre line, low enough that the reach just touches it
            const float ex = std::abs(elbowL.x);
            const float drop = std::sqrt(std::max(reach * reach - ex * ex, 0.0f));
            const float handStack = 0.4f; // small depth offset so one hand sits over the other
            const glm::vec3 meetL(0.0f, elbowL.y - drop, elbowL.z - handStack);
            const glm::vec3 meetR(0.0f, elbowR.y - drop, elbowR.z + handStack);

            aimBone(idleBase, lFore, meetL - elbowL);
            aimBone(idleBase, rFore, meetR - elbowR);
        }

        // Lower the hips so the standing feet are at the same height as the running feet
        if (rootMotionNode >= 0 && leftFootNode >= 0 && rightFootNode >= 0 && !model.skins.empty())
        {
            const int rootJoint = model.skins[0].joints[0];
            const float duration = animationObjects[0].samplers[0].input.back();
            std::vector<NodePose> pose;
            std::vector<glm::mat4> local, global(n);

            float runFootY = std::numeric_limits<float>::max();
            for (int i = 0; i < 120; ++i)
            {
                samplePose(duration * static_cast<float>(i) / 120.0f, pose);
                poseToTransforms(pose, local);
                computeGlobalNodeTransform(model, local, rootJoint, glm::mat4(1.0f), global);
                runFootY = std::min(runFootY, std::min(global[leftFootNode][3].y, global[rightFootNode][3].y));
            }
            poseToTransforms(idleBase, local);
            computeGlobalNodeTransform(model, local, rootJoint, glm::mat4(1.0f), global);
            const float idleFootY = std::min(global[leftFootNode][3].y, global[rightFootNode][3].y);
            idleBase[rootMotionNode].t.y += runFootY - idleFootY;
            std::cout << "Idle pose: hips lowered by " << (runFootY - idleFootY) << std::endl;
        }
    }

    void prepareAccessories()
    {
        auto find = [&](const char *name)
        {
            for (size_t i = 0; i < model.nodes.size(); ++i)
                if (nameMatches(model.nodes[i].name, name))
                    return static_cast<int>(i);
            return -1;
        };
        nHead = find("Head");
        nHips = find("Hips");
        nSpine1 = find("Spine1");
        cube = Mesh::makeCube();
        cone = Mesh::makeCone();
        meshSleeve = Mesh::makeFrustum(2.0f); // narrow at the elbow, flares toward the wrist
        meshThigh = Mesh::makeFrustum(0.85f); // slightly narrower at the knee
        meshShin = Mesh::makeFrustum(1.25f);  // flares toward the ankle
        meshSkirt = Mesh::makeFrustum(0.45f); // wide hem, narrow waist
        meshRing = Mesh::makeFrustum(1.0f);   // straight tube, used for sash and cuffs
    }

    void prepareJump()
    {
        const size_t n = model.nodes.size();
        auto find = [&](const char *name)
        {
            for (size_t i = 0; i < n; ++i)
                if (nameMatches(model.nodes[i].name, name))
                    return static_cast<int>(i);
            return -1;
        };
        jLUpLeg = find("LeftUpLeg");
        jLLeg = find("LeftLeg");
        jRUpLeg = find("RightUpLeg");
        jRLeg = find("RightLeg");
        jLArm = find("LeftArm");
        jLFore = find("LeftForeArm");
        jRArm = find("RightArm");
        jRFore = find("RightForeArm");

        // The bind pose (T-pose) from the glTF nodes
        restPose.assign(n, NodePose());
        for (size_t i = 0; i < n; ++i)
        {
            const tinygltf::Node &nd = model.nodes[i];
            if (nd.translation.size() == 3)
                restPose[i].t = glm::vec3(nd.translation[0], nd.translation[1], nd.translation[2]);
            if (nd.rotation.size() == 4)
                restPose[i].r = glm::quat(nd.rotation[3], nd.rotation[0], nd.rotation[1], nd.rotation[2]);
            if (nd.scale.size() == 3)
                restPose[i].s = glm::vec3(nd.scale[0], nd.scale[1], nd.scale[2]);
        }

        // Same hip height correction the idle pose uses, so his feet leave the ground from the right height
        hipsOffsetY = 0.0f;
        if (rootMotionNode >= 0 && idleBase.size() == n)
            hipsOffsetY = idleBase[rootMotionNode].t.y - restPose[rootMotionNode].t.y;
    }

    // rise = +1 just after take-off, 0 at the top, -1 about to land
    void makeJumpPose(float rise, std::vector<NodePose> &pose)
    {
        pose = restPose;
        if (jLUpLeg < 0 || jLLeg < 0 || jRUpLeg < 0 || jRLeg < 0 || jLArm < 0 || jLFore < 0 || jRArm < 0 || jRFore < 0)
            return;
        if (rootMotionNode >= 0)
            pose[rootMotionNode].t.y += hipsOffsetY;

        const float t = glm::clamp(0.5f * (rise + 1.0f), 0.0f, 1.0f); // 1 = rising, 0 = falling
        auto V = [](float x, float y, float z)
        { return glm::vec3(x, y, z); };
        auto dir = [&](const glm::vec3 &falling, const glm::vec3 &rising)
        { return glm::normalize(glm::mix(falling, rising, t)); };

        // Legs: knees tuck up while rising, legs extend while falling
        aimBone(pose, jLUpLeg, dir(V(0.15f, -0.98f, 0.10f), V(0.10f, -0.65f, 0.75f)));
        aimBone(pose, jRUpLeg, dir(V(-0.15f, -0.98f, 0.10f), V(-0.10f, -0.65f, 0.75f)));
        aimBone(pose, jLLeg, dir(V(0.0f, -1.0f, -0.05f), V(0.0f, -0.55f, -0.83f)));
        aimBone(pose, jRLeg, dir(V(0.0f, -1.0f, -0.05f), V(0.0f, -0.55f, -0.83f)));

        // Arms: stay bent in the air: elbows swing forward and up while rising,
        // then drop to the sides with the forearms still raised while falling
        aimBone(pose, jLArm, dir(V(0.60f, -0.05f, 0.10f), V(0.50f, 0.55f, 0.65f)));
        aimBone(pose, jRArm, dir(V(-0.60f, -0.05f, 0.10f), V(-0.50f, 0.55f, 0.65f)));
        aimBone(pose, jLFore, dir(V(0.45f, 0.70f, 0.45f), V(0.15f, 0.90f, 0.40f)));
        aimBone(pose, jRFore, dir(V(-0.45f, 0.70f, 0.45f), V(-0.15f, 0.90f, 0.40f)));
    }

    // stand-in run cycle for models that come without an animation clip
    void makeRunPose(float time, std::vector<NodePose> &pose)
    {
        pose = restPose;
        if (jLUpLeg < 0 || jLLeg < 0 || jRUpLeg < 0 || jRLeg < 0 ||
            jLArm < 0 || jLFore < 0 || jRArm < 0 || jRFore < 0)
            return;

        const float w = time * 5.0f; // stride speed
        auto V = [](float x, float y, float z)
        { return glm::normalize(glm::vec3(x, y, z)); };

        for (int side = 0; side < 2; ++side)
        {
            const float sgn = side == 0 ? 1.0f : -1.0f; // +x is the left side
            const float ph = w + (side == 0 ? 0.0f : 3.14159265f);
            const float swing = 0.75f * std::sin(ph);                      // thigh angle, + = forward
            const float bend = 0.2f + 0.9f * std::max(0.0f, std::cos(ph)); // knee folds while the leg swings forward
            const float armSwing = -0.8f * std::sin(ph);                   // arms swing against the legs
            const float elbow = 1.2f;

            aimBone(pose, side == 0 ? jLUpLeg : jRUpLeg, V(sgn * 0.08f, -std::cos(swing), std::sin(swing)));
            aimBone(pose, side == 0 ? jLLeg : jRLeg, V(0.0f, -std::cos(swing - bend), std::sin(swing - bend)));
            aimBone(pose, side == 0 ? jLArm : jRArm, V(sgn * 0.15f, -std::cos(armSwing), std::sin(armSwing)));
            aimBone(pose, side == 0 ? jLFore : jRFore,
                    V(sgn * 0.10f, -std::cos(armSwing + elbow), std::sin(armSwing + elbow)));
        }
        if (spineNode >= 0) // lean into the run
            pose[spineNode].r = glm::angleAxis(0.15f, glm::vec3(1.0f, 0.0f, 0.0f)) * pose[spineNode].r;
    }

    void update(float time, float dt, bool moving)
    {
        if (model.skins.empty())
            return;

        // Ease between idle (0) and running (1) in about 0.17 s
        const float step = 6.0f * dt;
        runWeight += glm::clamp((moving ? 1.0f : 0.0f) - runWeight, -step, step);
        idleClock += dt;

        std::vector<NodePose> runPose;
        if (model.animations.empty())
            makeRunPose(time, runPose);
        else
            samplePose(time, runPose);

        // Standing pose, with a slight breathing sway in the upper spine
        std::vector<NodePose> idlePose = (idleBase.size() == runPose.size()) ? idleBase : runPose;
        if (spineNode >= 0)
            idlePose[spineNode].r = glm::angleAxis(0.03f * std::sin(idleClock * 2.0f), glm::vec3(1.0f, 0.0f, 0.0f)) * idlePose[spineNode].r;

        std::vector<NodePose> pose(runPose.size());
        for (size_t i = 0; i < pose.size(); ++i)
        {
            pose[i].t = glm::mix(idlePose[i].t, runPose[i].t, runWeight);
            pose[i].r = glm::slerp(idlePose[i].r, runPose[i].r, runWeight);
            pose[i].s = glm::mix(idlePose[i].s, runPose[i].s, runWeight);
        }
        // Jumping: blend toward the procedural jump pose while airborne
        if (jumpWeight > 0.001f)
        {
            std::vector<NodePose> jumpPose;
            makeJumpPose(jumpRise, jumpPose);
            if (jumpPose.size() == pose.size())
            {
                for (size_t i = 0; i < pose.size(); ++i)
                {
                    pose[i].t = glm::mix(pose[i].t, jumpPose[i].t, jumpWeight);
                    pose[i].r = glm::slerp(pose[i].r, jumpPose[i].r, jumpWeight);
                    pose[i].s = glm::mix(pose[i].s, jumpPose[i].s, jumpWeight);
                }
            }
        }

        std::vector<glm::mat4> nodeTransforms;
        poseToTransforms(pose, nodeTransforms);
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
    // Measures how far the root's heading turns over one loop of the clip
    void computeRootYawTrend()
    {
        rootYaw0 = 0.0f;
        rootYawTotal = 0.0f;
        if (rootMotionNode < 0 || model.animations.empty())
            return;

        const tinygltf::Animation &anim = model.animations[0];
        for (const auto &channel : anim.channels)
        {
            if (channel.target_node != rootMotionNode || channel.target_path != "rotation")
                continue;

            const auto &sampler = anim.samplers[channel.sampler];
            const tinygltf::Accessor &acc = model.accessors[sampler.output];
            const tinygltf::BufferView &bv = model.bufferViews[acc.bufferView];
            const tinygltf::Buffer &buf = model.buffers[bv.buffer];
            const float *p = reinterpret_cast<const float *>(&buf.data[bv.byteOffset + acc.byteOffset]);

            float first = 0.0f, prev = 0.0f, unwrapped = 0.0f;
            for (size_t i = 0; i < acc.count; ++i)
            {
                // glTF stores x, y, z, w; glm::quat takes w, x, y, z
                glm::quat q(p[i * 4 + 3], p[i * 4], p[i * 4 + 1], p[i * 4 + 2]);
                glm::vec3 f = q * glm::vec3(0.0f, 0.0f, 1.0f); // where the body's forward axis points
                float psi = std::atan2(f.x, f.z);              // heading around the vertical axis
                if (i == 0)
                {
                    first = psi;
                    unwrapped = psi;
                }
                else
                {
                    float d = psi - prev;
                    d = std::atan2(std::sin(d), std::cos(d)); // shortest step, handles wrap-around
                    unwrapped += d;
                }
                prev = psi;
            }
            rootYaw0 = first;
            rootYawTotal = unwrapped - first;
            std::cout << "Root heading: starts at " << glm::degrees(rootYaw0)
                      << " deg, turns " << glm::degrees(rootYawTotal) << " deg per loop" << std::endl;
            return;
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
    if (b.model.skins.empty())
    {
        std::cerr << "Character: the glTF needs a skin (a rigged mesh)." << std::endl;
        return false;
    }
    if (b.model.animations.empty())
        std::cout << "Character: no animation clip found, using the procedural run." << std::endl;

    b.primitiveObjects = b.bindModel(b.model);
    b.skinObjects = b.prepareSkinning(b.model);
    b.animationObjects = b.prepareAnimation(b.model);
    b.findRootMotionNode();
    b.computeRootYawTrend();
    b.buildIdlePose();
    b.prepareJump();
    b.prepareAccessories();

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
    b.regionLoc = glGetUniformLocation(b.programID, "jointRegion[0]");
    for (const int nodeIndex : b.model.skins[0].joints)
        b.jointRegion.push_back(regionForBone(b.model.nodes[nodeIndex].name));

    loaded_ = true;
    return true;
}

void Character::update(float animationTime, float dt, bool moving)
{
    if (!loaded_)
        return;
    impl_->removeRootMotion = inPlace;
    impl_->jumpWeight = jumpWeight;
    impl_->jumpRise = jumpRise;
    impl_->update(animationTime, dt, moving);
}

void Character::render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos)
{
    if (!loaded_)
        return;
    Impl &b = *impl_;

    if (b.skinObjects.empty() || b.skinObjects[0].jointMatrices.empty())
        return;
    const auto &jointMatrices = b.skinObjects[0].jointMatrices;
    if (jointMatrices.size() > 128)
    {
        std::cerr << "Skin has more joints than the shader supports." << std::endl;
        return;
    }

    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(uniformScale));
    if (mirrored)
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.0f * mirrorPlaneY, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, -1.0f, 1.0f)) * model;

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

    if (b.regionLoc >= 0)
        glUniform1iv(b.regionLoc, static_cast<GLsizei>(b.jointRegion.size()), b.jointRegion.data());
    atmosphere().uploadCurrent();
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
    if (jointMatrices.size() > 128)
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

void Character::renderAccessories(const PropRenderer &r) const
{
    if (!loaded_ || !impl_ || impl_->boneGlobal.empty())
        return;
    const Impl &b = *impl_;

    glm::mat4 world = glm::translate(glm::mat4(1.0f), position);
    world = glm::rotate(world, yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
    world = glm::scale(world, glm::vec3(uniformScale));
    if (mirrored) // same flip as the skinned mesh uses for the pool reflection
        world = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 2.0f * mirrorPlaneY, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(1.0f, -1.0f, 1.0f)) * world;

    auto boneFrame = [&](int bone)
    { return world * b.boneGlobal[bone]; };
    auto draw = [&](const Mesh &mesh, const glm::mat4 &frame, const glm::vec3 &offset,
                    const glm::vec3 &size, const glm::vec3 &colour)
    {
        r.draw(mesh, glm::scale(glm::translate(frame, offset), size), colour);
    };

    const glm::vec3 robe(0.88f, 0.88f, 0.82f);
    const glm::vec3 gold(0.78f, 0.60f, 0.20f);
    const glm::vec3 hair(0.07f, 0.06f, 0.06f);
    const glm::vec3 blade(0.75f, 0.80f, 0.85f);
    const glm::vec3 grip(0.15f, 0.10f, 0.08f);
    const glm::vec3 jade(0.3f, 2.6f, 1.8f); // over 1.0 on purpose, so bloom picks it up

    if (b.nHips >= 0)
    {
        const glm::mat4 f = boneFrame(b.nHips);
        draw(b.meshSkirt, f, {0.0f, -13.0f, 0.0f}, {24.0f, 16.0f, 24.0f}, robe); // flared tunic, hem at mid-thigh
        draw(b.meshRing, f, {0.0f, 0.6f, 0.0f}, {14.5f, 2.6f, 13.0f}, gold);     // round sash
        draw(b.cube, f, {0.0f, -1.0f, 6.8f}, {1.8f, 3.2f, 0.8f}, jade);          // pendant
    }

    // wide robe trousers, one tube per thigh and shin so the cloth follows the legs
    const int legBones[2][2] = {{b.jLUpLeg, b.jLLeg}, {b.jRUpLeg, b.jRLeg}};
    for (const auto &leg : legBones)
    {
        if (leg[0] < 0 || leg[1] < 0)
            continue;
        const glm::mat4 thigh = boneFrame(leg[0]);
        const glm::mat4 shin = boneFrame(leg[1]);
        draw(b.meshThigh, thigh, {0.0f, -0.5f, 0.0f}, {9.0f, 17.2f, 9.4f}, robe);
        draw(b.meshShin, shin, {0.0f, -0.5f, 0.0f}, {7.6f, 16.4f, 8.0f}, robe);
        draw(b.meshRing, shin, {0.0f, 14.6f, 0.0f}, {9.8f, 0.9f, 10.2f}, gold); // ankle cuff
    }

    for (const int bone : {impl_->jLFore, impl_->jRFore}) // flowing sleeves
    {
        if (bone < 0)
            continue;
        const glm::mat4 f = boneFrame(bone);
        draw(b.meshSleeve, f, {0.0f, -1.0f, 0.0f}, {4.5f, 11.5f, 4.5f}, robe);
        draw(b.meshRing, f, {0.0f, 10.0f, 0.0f}, {9.2f, 0.9f, 9.2f}, gold); // cuff
    }

    if (b.nHead >= 0)
    {
        const glm::mat4 f = boneFrame(b.nHead);
        const float headTop = 5.0f;                                                     // height of the top of the head above the head joint
        const float headFwd = 0.8f;                                                     // forward/back position (+ is toward the face)
        draw(b.cone, f, {0.0f, headTop, headFwd}, {4.4f, 4.8f, 4.4f}, hair);            // topknot
        draw(b.meshRing, f, {0.0f, headTop - 0.6f, headFwd}, {3.4f, 1.4f, 3.4f}, gold); // crown band
        draw(b.cube, f, {0.0f, headTop + 1.2f, headFwd}, {8.0f, 0.6f, 0.6f}, gold);     // hairpin
    }

    if (b.nSpine1 >= 0) // sword slung diagonally across the back
    {
        glm::mat4 f = boneFrame(b.nSpine1);
        f = glm::translate(f, glm::vec3(-3.5f, -10.0f, -6.0f));
        f = glm::rotate(f, glm::radians(-30.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        draw(b.cube, f, {0.0f, 0.0f, 0.0f}, {1.0f, 24.0f, 0.5f}, blade);
        draw(b.cube, f, {0.0f, 24.0f, 0.0f}, {4.5f, 0.9f, 1.4f}, gold); // guard
        draw(b.cube, f, {0.0f, 24.9f, 0.0f}, {1.2f, 6.0f, 1.2f}, grip); // grip
        draw(b.cube, f, {0.0f, 30.9f, 0.0f}, {1.8f, 1.0f, 1.8f}, jade); // pommel gem
    }
}

void Character::cleanup()
{
    if (impl_ && impl_->programID)
        glDeleteProgram(impl_->programID);
    if (impl_ && impl_->depthProgram)
        glDeleteProgram(impl_->depthProgram);
    if (impl_)
    {
        impl_->cube.cleanup();
        impl_->cone.cleanup();
        impl_->meshSleeve.cleanup();
        impl_->meshThigh.cleanup();
        impl_->meshShin.cleanup();
        impl_->meshSkirt.cleanup();
        impl_->meshRing.cleanup();
    }

    impl_.reset();
    loaded_ = false;
}
