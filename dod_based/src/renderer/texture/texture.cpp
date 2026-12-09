#include "texture.hpp"

#include "../rendering/gl_helper.hpp"

namespace renderer::texture {

auto create_from_rgba(std::span<const unsigned char> pixels, int width, int height) -> Texture {
    if (pixels.empty() || width <= 0 || height <= 0) {
        return {};
    }

    Texture texture{};
    texture.id = GLHelper::createTexture2D(width, height, pixels.data());
    texture.width = width;
    texture.height = height;
    return texture;
}

void destroy(Texture &texture) noexcept {
    GLHelper::destroyTexture(texture.id);
    texture = Texture{};
}

void bind(const Texture &texture, std::uint32_t unit) { GLHelper::bindTextureUnit(unit, texture.id); }

auto valid(const Texture &texture) noexcept -> bool { return texture.id != 0; }

}  // namespace renderer::texture
