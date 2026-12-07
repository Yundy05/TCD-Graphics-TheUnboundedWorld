// Single translation unit that owns the header-only library implementations.
// Include <tinygltf.h> / <stb_image.h> elsewhere WITHOUT these defines.
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tinygltf.h>
