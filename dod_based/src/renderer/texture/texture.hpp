#pragma once

#include <glad/gl.h>

#include <cstdint>
#include <span>

// DOD: a texture is plain data (a GPU handle + dimensions). Sampling policy is
// fixed at creation; systems pass it to the renderer like meshes and shaders.
namespace renderer::texture {

struct Texture {
    GLuint id{0};
    int width{0};
    int height{0};
};

// Uploads tightly packed RGBA8 pixels and builds a full mip chain.
[[nodiscard]] auto create_from_rgba(std::span<const unsigned char> pixels, int width, int height)
    -> Texture;

void destroy(Texture &texture) noexcept;

// DSA: binds to a texture unit without touching the active unit global.
void bind(const Texture &texture, std::uint32_t unit);

[[nodiscard]] auto valid(const Texture &texture) noexcept -> bool;

}  // namespace renderer::texture
