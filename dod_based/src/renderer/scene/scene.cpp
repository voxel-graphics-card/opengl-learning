#include "scene.hpp"

#include <cstddef>
#include <vector>

#include "../../core/logging/logger.hpp"
#include "../model/model.hpp"

namespace renderer::scene {

namespace {

constexpr int CHECKER_SIZE = 64;
constexpr int CHECKER_CELLS = 8;
constexpr unsigned char CHECKER_LIGHT = 220;
constexpr unsigned char CHECKER_DARK = 45;

// Procedural checkerboard so the texture pass needs no image dependency.
[[nodiscard]] auto make_checkerboard() -> std::vector<unsigned char> {
    const auto size = static_cast<std::size_t>(CHECKER_SIZE);
    std::vector<unsigned char> pixels(size * size * 4);

    const int cell = CHECKER_SIZE / CHECKER_CELLS;
    for (int y = 0; y < CHECKER_SIZE; ++y) {
        for (int x = 0; x < CHECKER_SIZE; ++x) {
            const bool light = ((x / cell) + (y / cell)) % 2 == 0;
            const auto value = static_cast<unsigned char>(light ? CHECKER_LIGHT : CHECKER_DARK);
            const std::size_t index =
                (static_cast<std::size_t>(y) * size + static_cast<std::size_t>(x)) * 4;
            pixels.at(index + 0) = value;
            pixels.at(index + 1) = value;
            pixels.at(index + 2) = value;
            pixels.at(index + 3) = 255;
        }
    }

    return pixels;
}

}  // namespace

auto create(Scene &scene, const Config &config) -> bool {
    scene = Scene{};

    scene.shaders.push_back(shader::create(config.vertexShaderPath, config.fragmentShaderPath));
    if (!shader::valid(scene.shaders.front())) {
        KERROR("Shader program initialization failed");
        return false;
    }

    const model::Data modelData = model::load(config.modelPath);
    if (modelData.vertices.empty() || modelData.indices.empty()) {
        KERROR("Model has no geometry: {}", config.modelPath);
        return false;
    }

    KINFO("Uploading model mesh");
    scene.meshes.push_back(mesh::create(modelData.vertices, modelData.indices));

    const std::vector<unsigned char> checker = make_checkerboard();
    scene.textures.push_back(texture::create_from_rgba(checker, CHECKER_SIZE, CHECKER_SIZE));
    if (!texture::valid(scene.textures.front())) {
        KERROR("Texture creation failed");
        return false;
    }

    scene.transforms = {
        {.position = glm::vec3{0.0F},
         .rotation = glm::vec3{0.35F, 0.0F, 0.0F},
         .scale = glm::vec3{1.0F}},
    };

    scene.renderItems.push_back({.meshIndex = scene.meshIndex,
                                 .shaderIndex = scene.shaderIndex,
                                 .textureIndex = 0,
                                 .model = matrix(scene.transforms.at(0))});

    return true;
}

void update(Scene &scene, double time) {
    update_spin(scene.transforms, time, scene.spinSpeed);

    for (std::size_t i = 0; i < scene.renderItems.size(); ++i) {
        scene.renderItems.at(i).model = matrix(scene.transforms.at(i));
    }
}

void draw(Scene &scene, float aspect) {
    frame::draw_items(scene.renderItems, scene.meshes, scene.shaders, scene.textures,
                      view_projection(scene.camera, aspect));
}

void destroy(Scene &scene) noexcept {
    for (auto &meshData : scene.meshes) {
        mesh::destroy(meshData);
    }
    for (auto &program : scene.shaders) {
        shader::destroy(program);
    }
    for (auto &textureData : scene.textures) {
        texture::destroy(textureData);
    }

    scene.meshes.clear();
    scene.shaders.clear();
    scene.textures.clear();
    scene.transforms.clear();
    scene.renderItems.clear();
}

}  // namespace renderer::scene
