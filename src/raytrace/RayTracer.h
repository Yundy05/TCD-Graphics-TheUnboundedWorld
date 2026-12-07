#pragma once

// TODO (Phases 5-6, Q3): CPU ray tracer with BVH + worker threads.
//   Group 1: mirror reflection on the lake   Group 2: soft shadows
// Render a low-res / partial image on worker threads, upload as a texture and blend over the
// OpenGL frame. Target >= 1 FPS.
class RayTracer {
public:
    bool init(int width, int height);
    void cleanup();
};
