#include "store.hpp"

#include <format>
#include <utility>

#include "../../core/logging/logger.hpp"
#include "../model/model.hpp"

namespace renderer::resources {

namespace {

[[nodiscard]] auto shader_key(const char *vertexPath, const char *fragmentPath) -> std::string {
    return std::format("{}|{}", vertexPath, fragmentPath);
}

}  // namespace

auto load_shader(Store &store, const char *vertexPath, const char *fragmentPath) -> std::size_t {
    const std::string key = shader_key(vertexPath, fragmentPath);
    if (const auto it = store.shaderKeys.find(key); it != store.shaderKeys.end()) {
        return it->second;
    }

    shader::Program program = shader::create(vertexPath, fragmentPath);
    if (!shader::valid(program)) {
        KERROR("Resource load failed: shader '{}'", key);
        return INVALID_INDEX;
    }

    store.shaders.push_back(std::move(program));
    const std::size_t index = store.shaders.size() - 1;
    store.shaderKeys.emplace(key, index);
    KDEBUG("Shader resource '{}' -> {}", key, index);
    return index;
}

auto load_mesh(Store &store, const char *path) -> std::size_t {
    const std::string key(path);
    if (const auto it = store.meshKeys.find(key); it != store.meshKeys.end()) {
        return it->second;
    }

    const model::Data modelData = model::load(path);
    if (modelData.vertices.empty() || modelData.indices.empty()) {
        KERROR("Resource load failed: mesh '{}' has no geometry", path);
        return INVALID_INDEX;
    }

    store.meshes.push_back(mesh::create(modelData.vertices, modelData.indices));
    const std::size_t index = store.meshes.size() - 1;
    store.meshKeys.emplace(key, index);
    KDEBUG("Mesh resource '{}' -> {}", path, index);
    return index;
}

auto create_texture(Store &store, std::string_view name, std::span<const unsigned char> pixels,
                    int width, int height) -> std::size_t {
    const std::string key(name);
    if (const auto it = store.textureKeys.find(key); it != store.textureKeys.end()) {
        return it->second;
    }

    texture::Texture tex = texture::create_from_rgba(pixels, width, height);
    if (!texture::valid(tex)) {
        KERROR("Resource creation failed: texture '{}'", key);
        return INVALID_INDEX;
    }

    store.textures.push_back(tex);
    const std::size_t index = store.textures.size() - 1;
    store.textureKeys.emplace(key, index);
    KDEBUG("Texture resource '{}' -> {}", key, index);
    return index;
}

auto create_material(Store &store, std::string_view name, const material::Material &mat)
    -> std::size_t {
    const std::string key(name);
    if (const auto it = store.materialKeys.find(key); it != store.materialKeys.end()) {
        return it->second;
    }

    if (mat.textureIndex >= store.textures.size()) {
        KERROR("Resource creation failed: material '{}' references texture {}", key,
               mat.textureIndex);
        return INVALID_INDEX;
    }

    store.materials.push_back(mat);
    const std::size_t index = store.materials.size() - 1;
    store.materialKeys.emplace(key, index);
    KDEBUG("Material resource '{}' -> {}", key, index);
    return index;
}

void destroy(Store &store) noexcept {
    for (auto &program : store.shaders) {
        shader::destroy(program);
    }
    for (auto &meshData : store.meshes) {
        mesh::destroy(meshData);
    }
    for (auto &textureData : store.textures) {
        texture::destroy(textureData);
    }

    store.shaders.clear();
    store.meshes.clear();
    store.textures.clear();
    store.materials.clear();
    store.shaderKeys.clear();
    store.meshKeys.clear();
    store.textureKeys.clear();
    store.materialKeys.clear();
}

}  // namespace renderer::resources
