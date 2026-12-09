#pragma once

#include <cstddef>
#include <vector>

#include "../rendering/renderer.hpp"
#include "../texture/texture.hpp"
#include "camera.hpp"
#include "transform.hpp"

// DOD: a scene is plain data. create/update/draw/destroy are the systems.
namespace renderer::scene {

struct Scene {
    std::vector<mesh::Mesh> meshes{};
    std::vector<shader::Program> shaders{};
    std::vector<texture::Texture> textures{};
    std::vector<Transform> transforms{};
    std::vector<frame::RenderItem> renderItems{};

    Camera camera{};
    std::size_t meshIndex{0};
    std::size_t shaderIndex{0};
    float spinSpeed{0.8F};
};

struct Config {
    const char *modelPath{"../asets/cube.obj"};
    const char *vertexShaderPath{"shaders/vertex.vert"};
    const char *fragmentShaderPath{"shaders/fragment.frag"};
};

[[nodiscard]] auto create(Scene &scene, const Config &config = {}) -> bool;
void update(Scene &scene, double time);
void draw(Scene &scene, float aspect);
void destroy(Scene &scene) noexcept;

}  // namespace renderer::scene
