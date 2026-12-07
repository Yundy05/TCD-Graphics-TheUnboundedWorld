#include "world/WorldRenderer.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace
{

    // Model matrix for one part of a prop: prop transform * local offset * (optional flip) * size.
    // "flip" turns a cone upside down (apex pointing down), used for floating islands.
    glm::mat4 modelOf(const Prop &p, const glm::vec3 &offset, const glm::vec3 &size, bool flip = false)
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), p.position);
        m = glm::rotate(m, p.yawRadians, glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::translate(m, offset);
        if (flip)
            m = glm::rotate(m, 3.14159265f, glm::vec3(1.0f, 0.0f, 0.0f));
        return glm::scale(m, size);
    }

    // Small deterministic brightness variation so identical props do not look cloned
    float tintOf(const glm::vec3 &pos)
    {
        const float s = std::sin(pos.x * 12.9898f + pos.z * 78.233f) * 43758.5453f;
        return 0.88f + 0.24f * (s - std::floor(s));
    }

} // namespace

void WorldRenderer::init()
{
    cube_ = Mesh::makeCube();
    cone_ = Mesh::makeCone();
}

void WorldRenderer::cleanup()
{
    cube_.cleanup();
    cone_.cleanup();
}

void WorldRenderer::render(const PropRenderer &r, const std::vector<Prop> &props) const
{
    for (const Prop &p : props)
    {
        const float s = p.scale;
        const float t = tintOf(p.position);

        switch (p.type)
        {
        case PropType::Peak:
        {
            // Grey rock cone with a white snow cap just proud of the surface
            r.draw(cone_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(60 * s, 110 * s, 60 * s)),
                   glm::vec3(0.45f, 0.48f, 0.52f) * t);
            r.draw(cone_, modelOf(p, glm::vec3(0, 71.5f * s, 0), glm::vec3(21.8f * s, 39.3f * s, 21.8f * s)),
                   glm::vec3(0.95f, 0.96f, 0.98f));
            break;
        }
        case PropType::Pine:
        {
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(5 * s, 22 * s, 5 * s)),
                   glm::vec3(0.35f, 0.25f, 0.18f));
            r.draw(cone_, modelOf(p, glm::vec3(0, 14 * s, 0), glm::vec3(28 * s, 70 * s, 28 * s)),
                   glm::vec3(0.18f, 0.38f, 0.27f) * t);
            r.draw(cone_, modelOf(p, glm::vec3(0, 45 * s, 0), glm::vec3(20 * s, 45 * s, 20 * s)),
                   glm::vec3(0.22f, 0.44f, 0.31f) * t);
            break;
        }
        case PropType::Pagoda:
        {
            const glm::vec3 wall(0.85f, 0.80f, 0.68f);
            const glm::vec3 roof(0.45f, 0.18f, 0.15f);
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(30 * s, 22 * s, 30 * s)), wall);
            r.draw(cone_, modelOf(p, glm::vec3(0, 22 * s, 0), glm::vec3(50 * s, 14 * s, 50 * s)), roof);
            r.draw(cube_, modelOf(p, glm::vec3(0, 36 * s, 0), glm::vec3(22 * s, 20 * s, 22 * s)), wall);
            r.draw(cone_, modelOf(p, glm::vec3(0, 56 * s, 0), glm::vec3(40 * s, 12 * s, 40 * s)), roof);
            r.draw(cone_, modelOf(p, glm::vec3(0, 68 * s, 0), glm::vec3(10 * s, 26 * s, 10 * s)),
                   glm::vec3(0.85f, 0.70f, 0.25f));
            break;
        }
        case PropType::FloatingRock:
        {
            // Slab with a grassy top, and an upside-down cone hanging below it
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(60 * s, 12 * s, 60 * s)),
                   glm::vec3(0.50f, 0.52f, 0.50f) * t);
            r.draw(cube_, modelOf(p, glm::vec3(0, 12 * s, 0), glm::vec3(60 * s, 3 * s, 60 * s)),
                   glm::vec3(0.35f, 0.55f, 0.40f));
            r.draw(cone_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(56 * s, 60 * s, 56 * s), true),
                   glm::vec3(0.42f, 0.40f, 0.38f) * t);
            break;
        }
        case PropType::Lantern:
        {
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(8 * s, 12 * s, 8 * s)),
                   glm::vec3(1.0f, 0.75f, 0.35f));
            break;
        }
        }
    }
}
