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
        const glm::vec3 shade(t); // textured parts: colour is only a small brightness variation

        switch (p.type)
        {
        case PropType::Peak:
        {
            r.draw(cone_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(60 * s, 110 * s, 60 * s)),
                   shade, PropRenderer::Peak);
            r.draw(cone_, modelOf(p, glm::vec3(0, 71.5f * s, 0), glm::vec3(21.8f * s, 39.3f * s, 21.8f * s)),
                   glm::vec3(1.0f), PropRenderer::Snow);
            break;
        }
        case PropType::Pine:
        {
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(5 * s, 22 * s, 5 * s)),
                   glm::vec3(1.0f), PropRenderer::Bark);
            r.draw(cone_, modelOf(p, glm::vec3(0, 14 * s, 0), glm::vec3(28 * s, 70 * s, 28 * s)),
                   glm::vec3(0.18f, 0.38f, 0.27f) * t);
            r.draw(cone_, modelOf(p, glm::vec3(0, 45 * s, 0), glm::vec3(20 * s, 45 * s, 20 * s)),
                   glm::vec3(0.22f, 0.44f, 0.31f) * t);
            break;
        }
        case PropType::Pagoda:
        {
            const glm::vec3 white(1.0f);
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(30 * s, 22 * s, 30 * s)),
                   white, PropRenderer::Brick);
            r.draw(cone_, modelOf(p, glm::vec3(0, 22 * s, 0), glm::vec3(50 * s, 14 * s, 50 * s)),
                   white, PropRenderer::Roof);
            r.draw(cube_, modelOf(p, glm::vec3(0, 36 * s, 0), glm::vec3(22 * s, 20 * s, 22 * s)),
                   white, PropRenderer::Plaster);
            r.draw(cone_, modelOf(p, glm::vec3(0, 56 * s, 0), glm::vec3(40 * s, 12 * s, 40 * s)),
                   white, PropRenderer::Roof);
            r.draw(cone_, modelOf(p, glm::vec3(0, 68 * s, 0), glm::vec3(10 * s, 26 * s, 10 * s)),
                   glm::vec3(0.85f, 0.70f, 0.25f));
            break;
        }
        case PropType::FloatingRock:
        {
            // Slab with a grassy top, and an upside-down cone hanging below it
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(60 * s, 12 * s, 60 * s)),
                   shade, PropRenderer::Boulder);
            r.draw(cube_, modelOf(p, glm::vec3(0, 12 * s, 0), glm::vec3(60 * s, 3 * s, 60 * s)),
                   glm::vec3(0.35f, 0.55f, 0.40f));
            r.draw(cone_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(56 * s, 60 * s, 56 * s), true),
                   shade, PropRenderer::Boulder);
            break;
        }
        case PropType::Lantern:
            r.draw(cube_, modelOf(p, glm::vec3(0, 0, 0), glm::vec3(8 * s, 12 * s, 8 * s)),
                   glm::vec3(1.0f, 0.75f, 0.35f) * 4.0f); // > 1.0 = glows
            r.draw(cone_, modelOf(p, glm::vec3(0, 12 * s, 0), glm::vec3(13 * s, 6 * s, 13 * s)),
                   glm::vec3(0.35f, 0.12f, 0.10f));
            break;

        case PropType::Boulder:
        {
            r.draw(cone_, modelOf(p, {-3 * s, -2 * s, 0}, {25 * s, 15 * s, 22 * s}),
                   shade, PropRenderer::Boulder);
            r.draw(cone_, modelOf(p, {7 * s, -1 * s, 4 * s}, {15 * s, 10 * s, 17 * s}),
                   shade, PropRenderer::Boulder);

            // Small mossy patch.
            r.draw(cone_, modelOf(p, {-3 * s, 8 * s, 0}, {10 * s, 4 * s, 9 * s}),
                   glm::vec3(0.25f, 0.36f, 0.19f) * t);
            break;
        }

        case PropType::Bamboo:
        {
            const glm::vec3 offsets[] = {
                {-4, 0, -2}, {3, 0, 2}, {0, 0, -5}};

            for (int i = 0; i < 3; ++i)
            {
                const glm::vec3 o = offsets[i] * s;
                const float h = (35.0f + 7.0f * i) * s;

                r.draw(cube_, modelOf(p, o, {1.8f * s, h, 1.8f * s}),
                       shade, PropRenderer::Bamboo);

                for (int j = 1; j <= 3; ++j)
                {
                    r.draw(cube_,
                           modelOf(p, o + glm::vec3(0, h * j / 4.0f, 0), {2.1f * s, 0.6f * s, 2.1f * s}),
                           glm::vec3(0.43f, 0.56f, 0.25f) * t);
                }

                r.draw(cone_, modelOf(p, o + glm::vec3(0, h * 0.55f, 0), {13 * s, 16 * s, 11 * s}),
                       glm::vec3(0.19f, 0.37f, 0.18f) * t);
            }
            break;
        }

        case PropType::Bush:
        {
            r.draw(cone_, modelOf(p, {-4 * s, -1 * s, 0}, {18 * s, 12 * s, 17 * s}),
                   glm::vec3(0.23f, 0.37f, 0.18f) * t);
            r.draw(cone_, modelOf(p, {5 * s, -1 * s, 3 * s}, {15 * s, 9 * s, 14 * s}),
                   glm::vec3(0.30f, 0.43f, 0.22f) * t);
            break;
        }

        case PropType::StonePillar:
        {
            r.draw(cube_, modelOf(p, {0, -2 * s, 0}, {15 * s, 5 * s, 15 * s}),
                   shade, PropRenderer::Pillar);
            r.draw(cube_, modelOf(p, {0, 3 * s, 0}, {8 * s, 27 * s, 8 * s}),
                   shade, PropRenderer::Pillar);
            r.draw(cube_, modelOf(p, {0, 30 * s, 0}, {13 * s, 3 * s, 13 * s}),
                   shade, PropRenderer::Pillar);
            r.draw(cone_, modelOf(p, {0, 33 * s, 0}, {12 * s, 7 * s, 12 * s}),
                   glm::vec3(0.29f, 0.34f, 0.26f) * t);
            break;
        }
        }
    }
}
