#pragma once
#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

// Infinite world: the plane is divided into square chunks. Contents of a chunk are a pure
// function of (chunk coordinates, seed), so a chunk looks identical every time it is
// (re)generated and nothing needs to be stored for chunks the camera has left.

struct ChunkCoord
{
    int x = 0;
    int z = 0;
    bool operator==(const ChunkCoord &o) const { return x == o.x && z == o.z; }
    bool operator!=(const ChunkCoord &o) const { return !(*this == o); }
};

enum class PropType
{
    Peak,
    Pine,
    Pagoda,
    FloatingRock,
    Lantern,
    Boulder,
    Bamboo,
    Bush,
    StonePillar
};

struct Prop
{
    PropType type;
    glm::vec3 position;
    float yawRadians;
    float scale;
};

uint32_t hashChunk(int x, int z, uint32_t seed);

class ChunkManager
{
public:
    explicit ChunkManager(float chunkSize = 400.0f, int radius = 6, uint32_t seed = 1337u);

    // Call every frame. Returns true when the set of active chunks changed.
    bool update(const glm::vec3 &cameraPosition);

    ChunkCoord chunkOf(const glm::vec3 &worldPosition) const;
    const std::vector<ChunkCoord> &activeChunks() const { return active_; }
    const std::vector<Prop> &activeProps() const { return activeProps_; }

    // Deterministic contents of one chunk (positions are in world space).
    std::vector<Prop> generateProps(ChunkCoord chunk) const;

    float chunkSize() const { return chunkSize_; }

private:
    float chunkSize_;
    int radius_;
    uint32_t seed_;
    bool hasCenter_ = false;
    ChunkCoord center_{};
    std::vector<ChunkCoord> active_;
    std::vector<Prop> activeProps_;
};
