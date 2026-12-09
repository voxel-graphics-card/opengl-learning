#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "../material/material.hpp"
#include "../mesh/mesh.hpp"
#include "../shader/shader.hpp"
#include "../texture/texture.hpp"

// DOD: the resource store is plain data. Load functions own creation and dedupe
// by path/name, and return an index handle into the typed arrays.
namespace renderer::resources {

inline constexpr std::size_t INVALID_INDEX = static_cast<std::size_t>(-1);

struct Store {
    std::vector<shader::Program> shaders{};
    std::vector<mesh::Mesh> meshes{};
    std::vector<texture::Texture> textures{};
    std::vector<material::Material> materials{};

    std::unordered_map<std::string, std::size_t> shaderKeys{};
    std::unordered_map<std::string, std::size_t> meshKeys{};
    std::unordered_map<std::string, std::size_t> textureKeys{};
    std::unordered_map<std::string, std::size_t> materialKeys{};
};

// Loads once per (vertex, fragment) pair; later calls return the same index.
[[nodiscard]] auto load_shader(Store &store, const char *vertexPath, const char *fragmentPath)
    -> std::size_t;

// Loads an OBJ once per path; later calls return the same index.
[[nodiscard]] auto load_mesh(Store &store, const char *path) -> std::size_t;

// Registers an already-uploaded texture under a name; first registration wins.
[[nodiscard]] auto create_texture(Store &store, std::string_view name,
                                  std::span<const unsigned char> pixels, int width, int height)
    -> std::size_t;

// Registers a material under a name; the texture index must already be valid.
[[nodiscard]] auto create_material(Store &store, std::string_view name,
                                   const material::Material &mat) -> std::size_t;

void destroy(Store &store) noexcept;

}  // namespace renderer::resources
