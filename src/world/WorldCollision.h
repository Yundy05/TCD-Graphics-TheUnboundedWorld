#pragma once

#include "world/ChunkManager.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace worldCollision
{
    inline void resolve(
        glm::vec3 &position,
        float feetY,
        float playerRadius,
        float playerHeight,
        const std::vector<Prop> &props)
    {
        // Several passes help when two nearby obstacles overlap.
        for (int pass = 0; pass < 4; ++pass)
        {
            bool moved = false;

            for (const Prop &p : props)
            {
                float radius = 0.0f;
                float bottom = p.position.y;
                float top = bottom;

                switch (p.type)
                {
                case PropType::Pine:
                    radius = 3.6f * p.scale;
                    top += 60.0f * p.scale;
                    break;

                case PropType::Bamboo:
                    radius = 7.0f * p.scale;
                    top += 49.0f * p.scale;
                    break;

                case PropType::Boulder:
                    radius = 16.0f * p.scale;
                    bottom -= 2.0f * p.scale;
                    top += 13.0f * p.scale;
                    break;

                case PropType::StonePillar:
                    radius = 10.7f * p.scale;
                    bottom -= 2.0f * p.scale;
                    top += 40.0f * p.scale;
                    break;

                case PropType::Pagoda:
                    radius = 21.3f * p.scale;
                    top += 68.0f * p.scale;
                    break;

                case PropType::Peak:
                    radius = 30.0f * p.scale;
                    top += 110.0f * p.scale;
                    break;

                case PropType::FloatingRock:
                    radius = 42.5f * p.scale;
                    bottom -= 60.0f * p.scale;
                    top += 15.0f * p.scale;
                    break;

                default:
                    continue;
                }

                if (feetY >= top || feetY + playerHeight <= bottom)
                    continue;

                glm::vec2 delta(
                    position.x - p.position.x,
                    position.z - p.position.z);

                const float minimum = radius + playerRadius;
                const float distanceSquared = glm::dot(delta, delta);

                if (distanceSquared >= minimum * minimum)
                    continue;

                const float distance = std::sqrt(distanceSquared);
                const glm::vec2 normal =
                    distance > 0.0001f
                        ? delta / distance
                        : glm::vec2(1.0f, 0.0f);

                const float push = minimum - distance + 0.01f;
                position.x += normal.x * push;
                position.z += normal.y * push;
                moved = true;
            }

            if (!moved)
                break;
        }
    }
}
