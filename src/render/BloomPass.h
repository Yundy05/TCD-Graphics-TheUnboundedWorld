#pragma once

// TODO: HDR scene -> bright-pass -> ping-pong Gaussian blur -> additive composite (Phase 3, Q2)
class BloomPass {
public:
    bool init(int width, int height);
    void resize(int width, int height);
    void cleanup();
};
