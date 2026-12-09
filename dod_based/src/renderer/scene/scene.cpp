#include "scene.hpp"

#include <cstddef>
#include <vector>

#include "../../core/logging/logger.hpp"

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

    const std::size_t shaderIndex =
        resources::load_shader(scene.store, config.vertexShaderPath, config.fragmentShaderPath);
    if (shaderIndex == resources::INVALID_INDEX) {
        KERROR("Shader program initialization failed");
        return false;
    }

    const std::size_t meshIndex = resources::load_mesh(scene.store, config.modelPath);
    if (meshIndex == resources::INVALID_INDEX) {
        KERROR("Model initialization failed");
        return false;
    }

    const std::vector<unsigned char> checker = make_checkerboard();
    const std::size_t textureIndex =
        resources::create_texture(scene.store, "checker", checker, CHECKER_SIZE, CHECKER_SIZE);
    if (textureIndex == resources::INVALID_INDEX) {
        KERROR("Texture creation failed");
        return false;
    }

    const material::Material checkerMaterial{
        .textureIndex = textureIndex,
        .tint = glm::vec3{1.0F},
        .ambient = glm::vec3{0.12F},
        .shininess = 24.0F,
        .specularStrength = 0.5F,
    };
    const std::size_t materialIndex =
        resources::create_material(scene.store, "checker", checkerMaterial);
    if (materialIndex == resources::INVALID_INDEX) {
        KERROR("Material creation failed");
        return false;
    }

    // Warm key + cool fill (directional) plus a warm point accent.
    scene.lights = {
        {.type = light::Type::Directional,
         .position = glm::vec3{0.0F},
         .direction = glm::normalize(glm::vec3{-0.5F, -0.5F, -0.7F}),
         .color = glm::vec3{1.00F, 0.97F, 0.90F},
         .intensity = 1.0F},
        {.type = light::Type::Directional,
         .position = glm::vec3{0.0F},
         .direction = glm::normalize(glm::vec3{0.7F, -0.3F, 0.3F}),
         .color = glm::vec3{0.30F, 0.42F, 0.60F},
         .intensity = 1.0F},
        {.type = light::Type::Point,
         .position = glm::vec3{1.8F, 2.2F, 1.2F},
         .direction = glm::vec3{0.0F},
         .color = glm::vec3{1.00F, 0.75F, 0.45F},
         .intensity = 0.7F},
    };

    KINFO("Scene resources: {} shaders, {} meshes, {} textures, {} materials, {} lights",
          scene.store.shaders.size(), scene.store.meshes.size(), scene.store.textures.size(),
          scene.store.materials.size(), scene.lights.size());

    scene.transforms = {
        {.position = glm::vec3{0.0F},
         .rotation = glm::vec3{0.35F, 0.0F, 0.0F},
         .scale = glm::vec3{1.0F}},
    };

    scene.renderItems.push_back({.meshIndex = meshIndex,
                                 .shaderIndex = shaderIndex,
                                 .materialIndex = materialIndex,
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
    const frame::Resources frameResources{
        .meshes = scene.store.meshes,
        .shaders = scene.store.shaders,
        .materials = scene.store.materials,
        .textures = scene.store.textures,
        .lights = scene.lights,
    };
    frame::draw_items(scene.renderItems, frameResources, view_projection(scene.camera, aspect),
                      scene.camera.position);
}

void destroy(Scene &scene) noexcept {
    resources::destroy(scene.store);

    scene.lights.clear();
    scene.transforms.clear();
    scene.renderItems.clear();
}

}  // namespace renderer::scene
