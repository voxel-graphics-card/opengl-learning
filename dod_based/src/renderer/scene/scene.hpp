#pragma once

#include <cstddef>
#include <vector>

#include "../light/light.hpp"
#include "../rendering/renderer.hpp"
#include "../resources/store.hpp"
#include "camera.hpp"
#include "transform.hpp"

// DOD: a scene is plain data. create/update/draw/destroy are the systems.
namespace renderer::scene {

struct Scene {
    resources::Store store{};
    std::vector<light::Light> lights{};
    std::vector<Transform> transforms{};
    std::vector<frame::RenderItem> renderItems{};

    Camera camera{};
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
