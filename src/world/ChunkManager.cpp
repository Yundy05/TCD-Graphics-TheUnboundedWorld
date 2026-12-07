#include "world/ChunkManager.h"

#include <cmath>

namespace {
struct Rng {
    uint32_t state;
    explicit Rng(uint32_t seed) : state(seed != 0 ? seed : 0x9E3779B9u) {}
    uint32_t next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    float uniform() { return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f); }  // [0,1)
    float range(float a, float b) { return a + (b - a) * uniform(); }
};
}  // namespace

uint32_t hashChunk(int x, int z, uint32_t seed) {
    uint32_t h = seed;
    h ^= static_cast<uint32_t>(x) * 0x85EBCA6Bu;
    h = (h << 13) | (h >> 19);
    h = h * 5u + 0xE6546B64u;
    h ^= static_cast<uint32_t>(z) * 0xC2B2AE35u;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h;
}

ChunkManager::ChunkManager(float chunkSize, int radius, uint32_t seed)
    : chunkSize_(chunkSize), radius_(radius), seed_(seed) {}

ChunkCoord ChunkManager::chunkOf(const glm::vec3& p) const {
    return {static_cast<int>(std::floor(p.x / chunkSize_)),
            static_cast<int>(std::floor(p.z / chunkSize_))};
}

bool ChunkManager::update(const glm::vec3& cameraPosition) {
    const ChunkCoord c = chunkOf(cameraPosition);
    if (hasCenter_ && c == center_) return false;

    hasCenter_ = true;
    center_ = c;
    active_.clear();
    for (int dz = -radius_; dz <= radius_; ++dz)
        for (int dx = -radius_; dx <= radius_; ++dx)
            if (dx * dx + dz * dz <= radius_ * radius_) active_.push_back({c.x + dx, c.z + dz});
    return true;
}

std::vector<Prop> ChunkManager::generateProps(ChunkCoord chunk) const {
    Rng rng(hashChunk(chunk.x, chunk.z, seed_));
    std::vector<Prop> props;

    const float x0 = chunk.x * chunkSize_;
    const float z0 = chunk.z * chunkSize_;
    const int count = 3 + static_cast<int>(rng.uniform() * 6.0f);  // 3..8 props

    for (int i = 0; i < count; ++i) {
        Prop p;
        const float r = rng.uniform();
        if (r < 0.15f) p.type = PropType::Peak;
        else if (r < 0.55f) p.type = PropType::Pine;
        else if (r < 0.70f) p.type = PropType::Pagoda;
        else if (r < 0.90f) p.type = PropType::FloatingRock;
        else p.type = PropType::Lantern;

        float height = 0.0f;
        if (p.type == PropType::FloatingRock) height = rng.range(40.0f, 180.0f);
        if (p.type == PropType::Lantern) height = rng.range(5.0f, 30.0f);

        p.position = glm::vec3(x0 + rng.uniform() * chunkSize_, height, z0 + rng.uniform() * chunkSize_);
        p.yawRadians = rng.range(0.0f, 6.2831853f);
        p.scale = (p.type == PropType::Peak) ? rng.range(2.0f, 5.0f) : rng.range(0.7f, 1.6f);
        props.push_back(p);
    }
    return props;
}
