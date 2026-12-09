#pragma once
#include <glad/gl.h>
#include <string>

// Loads an image file (jpg/png) into a mipmapped, repeating RGBA texture. Returns 0 on failure.
GLuint loadTexture2D(const std::string &path);
