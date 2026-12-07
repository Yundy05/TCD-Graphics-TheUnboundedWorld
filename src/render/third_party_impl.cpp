// The single translation unit that owns the header-only library implementations.
// Everywhere else include <tinygltf.h> / <stb_image.h> WITHOUT these defines.
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include <tinygltf.h>
