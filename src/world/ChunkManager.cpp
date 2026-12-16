#include "world/ChunkManager.h"

#include <cmath>
#include <algorithm>

#include "world/Terrain.h"

namespace
{
    struct Rng
    {
        uint32_t state;
        explicit Rng(uint32_t seed) : state(seed != 0 ? seed : 0x9E3779B9u) {}
        uint32_t next()
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            return state;
        }
        float uniform() { return static_cast<float>(next() >> 8) * (1.0f / 16777216.0f); } // [0,1)
        float range(float a, float b) { return a + (b - a) * uniform(); }
    };

    // Tuning knobs for prop placement
    constexpr int kGrid = 6;               // small-prop slots per chunk side (4 -> 16 slots)
    constexpr float kSmallChance = 0.55f;  // chance a slot gets a small prop
    constexpr float kPeakChance = 0.30f;   // chance a chunk has a peak landmark
    constexpr float kPagodaChance = 0.15f; // chance a chunk has a pagoda landmark

} // namespace

uint32_t hashChunk(int x, int z, uint32_t seed)
{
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

ChunkCoord ChunkManager::chunkOf(const glm::vec3 &p) const
{
    return {static_cast<int>(std::floor(p.x / chunkSize_)),
            static_cast<int>(std::floor(p.z / chunkSize_))};
}

bool ChunkManager::update(const glm::vec3 &cameraPosition)
{
    const ChunkCoord c = chunkOf(cameraPosition);
    if (hasCenter_ && c == center_)
        return false;

    hasCenter_ = true;
    center_ = c;
    active_.clear();
    for (int dz = -radius_; dz <= radius_; ++dz)
        for (int dx = -radius_; dx <= radius_; ++dx)
            if (dx * dx + dz * dz <= radius_ * radius_)
                active_.push_back({c.x + dx, c.z + dz});

    // Regenerate props only when the camera crosses into a new chunk
    activeProps_.clear();
    for (const ChunkCoord &chunk : active_)
    {
        const std::vector<Prop> props = generateProps(chunk);
        activeProps_.insert(activeProps_.end(), props.begin(), props.end());
    }

    return true;
}

std::vector<Prop> ChunkManager::generateProps(ChunkCoord chunk) const
{
    Rng rng(hashChunk(chunk.x, chunk.z, seed_));
    std::vector<Prop> props;

    const float x0 = chunk.x * chunkSize_;
    const float z0 = chunk.z * chunkSize_;
    const float half = chunkSize_ * 0.5f;

    // ---- 1. At most one large landmark, kept near the middle of the chunk ----
    bool hasLandmark = false;
    glm::vec3 landmarkPos(0.0f);
    float clearRadius = 0.0f;

    const float r = rng.uniform();
    if (r < kPeakChance + kPagodaChance)
    {
        Prop p;
        p.position = glm::vec3(x0 + half + rng.range(-0.25f * chunkSize_, 0.25f * chunkSize_), 0.0f,
                               z0 + half + rng.range(-0.25f * chunkSize_, 0.25f * chunkSize_));
        p.yawRadians = rng.range(0.0f, 6.2831853f);
        if (r < kPeakChance)
        {
            p.type = PropType::Peak;
            p.scale = rng.range(1.5f, 3.0f);
            clearRadius = 30.0f * p.scale + 30.0f; // base radius + margin
        }
        else
        {
            p.type = PropType::Pagoda;
            p.scale = rng.range(1.2f, 2.0f);
            clearRadius = 25.0f * p.scale + 25.0f;
        }
        landmarkPos = p.position;
        hasLandmark = true;
        props.push_back(p);
    }

    // ---- 2. Small props on a jittered grid: at most one per slot ----
    const float cell = chunkSize_ / kGrid;
    for (int gz = 0; gz < kGrid; ++gz)
    {
        for (int gx = 0; gx < kGrid; ++gx)
        {
            if (rng.uniform() > kSmallChance)
                continue;

            const float px = x0 + (gx + 0.5f) * cell + rng.range(-0.35f * cell, 0.35f * cell);
            const float pz = z0 + (gz + 0.5f) * cell + rng.range(-0.35f * cell, 0.35f * cell);

            if (hasLandmark)
            {
                const float dx = px - landmarkPos.x;
                const float dz = pz - landmarkPos.z;
                if (dx * dx + dz * dz < clearRadius * clearRadius)
                    continue;
            }

            Prop p;
            p.position = glm::vec3(px, 0.0f, pz);
            p.yawRadians = rng.range(0.0f, 6.2831853f);

            const float t = rng.uniform();
            p.scale = rng.range(0.8f, 1.5f);

            if (t < 0.30f)
            {
                p.type = PropType::Pine;
            }
            else if (t < 0.47f)
            {
                p.type = PropType::Bamboo;
            }
            else if (t < 0.65f)
            {
                p.type = PropType::Boulder;
            }
            else if (t < 0.83f)
            {
                p.type = PropType::Bush;
            }
            else if (t < 0.90f)
            {
                p.type = PropType::StonePillar;
            }
            else if (t < 0.96f)
            {
                p.type = PropType::Lantern;
                p.position.y = rng.range(8.0f, 25.0f);
            }
            else
            {
                p.type = PropType::FloatingRock;
                p.position.y = rng.range(100.0f, 180.0f);
            }

            props.push_back(p);
        }
    }

    // Keep an open starting area, including room for the character's width.
    props.erase(
        std::remove_if(
            props.begin(), props.end(),
            [](const Prop &p)
            {
                const float distance =
                    std::sqrt(p.position.x * p.position.x +
                              p.position.z * p.position.z);

                if (distance < 65.0f + 50.0f * p.scale)
                    return true;

                // grounded props must not stand in a pond; floating things may hover over one
                const bool airborne = p.type == PropType::Lantern || p.type == PropType::FloatingRock;
                return !airborne && terrain::poolInfluence(p.position.x, p.position.z) > 0.02f;
            }),
        props.end());

    // Existing y values remain offsets above the terrain for airborne props.
    for (Prop &p : props)
        p.position.y += terrain::height(p.position.x, p.position.z);

    return props;
}
