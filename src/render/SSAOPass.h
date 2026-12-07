#pragma once

// TODO: depth+normal G-buffer -> hemisphere kernel + noise -> blur -> multiply into lighting (Phase 4, Q2)
class SSAOPass {
public:
    bool init(int width, int height);
    void resize(int width, int height);
    void cleanup();
};
