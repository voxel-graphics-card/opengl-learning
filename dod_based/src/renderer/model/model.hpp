#pragma once

#include <vector>

#include "../mesh/vertex.hpp"

// DOD: loading is a system that turns a file into plain CPU arrays.
// It knows nothing about GPU objects; the caller uploads the result.
namespace renderer::model {

struct Data {
    std::vector<MeshVertex> vertices{};
    std::vector<unsigned int> indices{};
};

[[nodiscard]] auto load(const char *path) -> Data;

}  // namespace renderer::model
