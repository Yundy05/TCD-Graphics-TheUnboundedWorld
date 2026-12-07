#pragma once
#include <vector>

#include "render/Mesh.h"
#include "render/PropRenderer.h"
#include "world/ChunkManager.h"

// Turns Prop records (type, position, yaw, scale) into drawn meshes.
// Each prop type is assembled from cubes and cones.
class WorldRenderer
{
public:
    void init();
    void render(const PropRenderer &renderer, const std::vector<Prop> &props) const;
    void cleanup();

private:
    Mesh cube_;
    Mesh cone_;
};
