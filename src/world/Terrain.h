#pragma once

#include <cmath>
#include <cstdint>

namespace terrain
{
    constexpr float spacing = 20.0f;
    constexpr float chunkSize = 400.0f; // must match ChunkManager and CHUNK in raytrace.frag
    constexpr float poolChance = 0.3f;  // must match POOL_CHANCE in raytrace.frag

    // Same integer hash as hashU / rnd in raytrace.frag, so pond positions agree
    inline uint32_t hashU(uint32_t x, uint32_t y)
    {
        uint32_t h = x * 374761393u + y * 668265263u;
        h = (h ^ (h >> 13u)) * 1274126177u;
        return h ^ (h >> 16u);
    }

    inline float rnd(uint32_t h, uint32_t salt)
    {
        return static_cast<float>(hashU(h, salt) & 0xFFFFu) / 65536.0f;
    }

    // Distance from (x, z) to the edge of the pond belonging to chunk (cx, cz).
    // Negative inside the pond. Returns false if that chunk has no pond.
    inline bool poolEdge(int cx, int cz, float x, float z, float &outside)
    {
        const uint32_t h = hashU(static_cast<uint32_t>(cx), static_cast<uint32_t>(cz));
        const bool forced = (cx == 0 && cz == 0);
        if (!forced && rnd(h, 0u) > poolChance)
            return false;

        float centreX = (cx + 0.5f) * chunkSize + (rnd(h, 1u) - 0.5f) * 160.0f;
        float centreZ = (cz + 0.5f) * chunkSize + (rnd(h, 2u) - 0.5f) * 160.0f;
        float radius = 55.0f + 45.0f * rnd(h, 3u);
        if (forced)
        {
            centreX = 150.0f;
            centreZ = 170.0f;
            radius = 75.0f;
        }

        const float qx = x - centreX;
        const float qz = z - centreZ;
        const float ang = std::atan2(qz, qx);
        const float rr = radius * (1.0f + 0.10f * std::sin(3.0f * ang + rnd(h, 4u) * 6.2831853f) + 0.05f * std::sin(5.0f * ang + rnd(h, 5u) * 6.2831853f));
        outside = std::sqrt(qx * qx + qz * qz) - rr;
        return true;
    }

    inline float smooth01(float e0, float e1, float v)
    {
        float t = (v - e0) / (e1 - e0);
        t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
        return t * t * (3.0f - 2.0f * t);
    }

    // 1 = flat pond ground, 0 = normal hills. Stays at 1 for 30 units past the water's edge
    // (more than a terrain cell), so the water never sits on a slope, then eases out.
    inline float poolInfluence(float x, float z)
    {
        const int cx0 = static_cast<int>(std::floor(x / chunkSize));
        const int cz0 = static_cast<int>(std::floor(z / chunkSize));
        float best = 0.0f;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx)
            {
                float outside = 0.0f;
                if (!poolEdge(cx0 + dx, cz0 + dz, x, z, outside))
                    continue;
                const float f = 1.0f - smooth01(30.0f, 110.0f, outside);
                if (f > best)
                    best = f;
            }
        return best;
    }

    // Height at a grid vertex
    inline float vertexHeight(float x, float z)
    {
        const float broad =
            27.0f * std::sin(x * 0.0030f) * std::cos(z * 0.0025f);

        const float rolling =
            11.0f * std::sin(x * 0.0070f + z * 0.0040f);

        const float detail =
            3.0f * (std::cos(x * 0.0170f - z * 0.0110f) - 1.0f);

        return (broad + rolling + detail) * (1.0f - poolInfluence(x, z));
    }

    // Exact height on the two triangles of a terrain grid cell.
    inline float height(float x, float z)
    {
        const float x0 = std::floor(x / spacing) * spacing;
        const float z0 = std::floor(z / spacing) * spacing;
        const float u = (x - x0) / spacing;
        const float v = (z - z0) / spacing;

        const float a = vertexHeight(x0, z0);
        const float b = vertexHeight(x0, z0 + spacing);
        const float c = vertexHeight(x0 + spacing, z0 + spacing);
        const float d = vertexHeight(x0 + spacing, z0);

        if (v >= u)
            return a + (b - a) * v + (c - b) * u;

        return a + (d - a) * u + (c - d) * v;
    }
}
