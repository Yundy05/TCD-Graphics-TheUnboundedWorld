# Boundless Dao: Tracing the Unbounded World

A real-time OpenGL application in which a cultivator walks and flies through an endless xianxia-inspired landscape of peaks, pines, pagodas, floating rocks and glowing lanterns. The world is generated deterministically around the player and never ends. It is lit with cascaded shadow maps, bloom and SSAO, and a hybrid ray-tracing pass adds soft shadows and mirror pools.

Final project for CSU4405 Computer Graphics, Trinity College Dublin.

## Features

- **Infinite world.** Terrain and props are generated in 400-unit chunks around the player from a hash of the chunk coordinates, so the same place always looks the same. Nine prop types: peaks, pines, pagodas, floating rocks, lanterns, boulders, bamboo, bushes and stone pillars.
- **Character.** A skinned, animated cultivator with walking, idle and jump animations, flight, a follow camera and prop collision.
- **Shadow mapping.** Two cascades (a sharp near map and a wide far map) with PCF filtering and light-space caster culling.
- **Post-processing.** HDR bloom and screen-space ambient occlusion (SSAO), both toggleable.
- **Ray tracing.** Two effects traced in a fragment shader: soft shadows (four rays per pixel over the sun disc) and ripple-animated mirror pools with reflections.
- **Atmosphere.** A four-minute day/night cycle with sun, moon and stars, drifting height mist, and distance fog that matches the sky.
- **Lighting and particles.** Emissive lanterns that light their surroundings, and about 14,000 GPU qi particles.
- **Textures.** Triplanar-mapped prop textures and a textured ground.
- **Control panel.** A Dear ImGui panel (press **Tab**) for time of day, mist, shadow distances, lantern and qi amounts, bloom, SSAO and ray tracing.

## Platform

Developed and tested on **macOS** (MacBook Pro, Apple M5, arm64) with OpenGL 3.3 core profile.

**Windows and Linux have not been fully tested.** The libraries used are cross-platform, so it should be possible to build there, but I have not verified it. In particular, the CMake setup defines `GLFW_EXPOSE_NATIVE_NSGL`, which is macOS-specific, and may need to be wrapped in `if(APPLE)` on other systems. [check]

## Requirements

- macOS with the Xcode command line tools (`xcode-select --install`)
- CMake 3.x or newer [check minimum version]
- A GPU and driver supporting OpenGL 3.3 core
- Libraries: GLFW, glad, GLM and Dear ImGui [check: state whether CMake fetches these automatically or they are included in the repository]

## Build and run

From the project root:

```bash
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j
./boundless_dao
```

Build in **Release** mode. The ray tracing is much slower in Debug.

The program looks for its assets and shaders through the `DAO_ASSET_DIR` and `DAO_SHADER_DIR` paths set at build time. If it cannot find them, run it from the project root or rebuild with correct paths. [check]

## Controls

| Input | Action |
|---|---|
| W / A / S / D (or Up / Down arrows) | Move relative to the camera |
| Left Shift | Sprint |
| Space | Jump |
| F or double-tap Space | Toggle flight [check] |
| Left mouse drag, or Left / Right arrows | Orbit the camera |
| Q / E or mouse wheel | Zoom out / in |
| Tab | Show or hide the control panel |
| B | Toggle bloom |
| O | Toggle SSAO |
| V | Show the raw SSAO map |
| Esc | Quit |

Ray tracing, time of day, mist, shadow distances, lantern light and qi amount are controlled from the panel.

## Performance

Measured on an Apple M5 MacBook Pro at 1280x720 with 81 active chunks:

| Configuration | FPS |
|---|---|
| Ray tracing off | 80 to 90 |
| Ray tracing on | 50 to 60 |

The frame rate is shown in the window title.

## Project structure

```
assets/    models, ground and prop textures
shaders/   GLSL: world, character, shadow and post-processing
src/       app, camera, world, render, character and ui code
```

## Credits and acknowledgements

- Textures: CC0 materials from [ambientCG](https://ambientcg.com) (Grass002, Bark014, Bamboo001A, Rock063, Rock064, Rock051, PaintedPlaster008, Bricks043, RoofingTiles012B, Snow011).
- Libraries: GLFW, glad, GLM and [Dear ImGui](https://github.com/ocornut/imgui).
- Character model: reskinned and edited from Lab 4.
- Technique references: [LearnOpenGL](https://learnopengl.com) (shadow mapping, bloom, SSAO), the NVIDIA cascaded shadow maps whitepaper, and Catlike Coding's triplanar mapping tutorial.
- AI assistance: Perplexity was used for discussing ideas, debugging and some code suggestions, as described in the project report.

