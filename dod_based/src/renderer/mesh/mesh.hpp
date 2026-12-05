#pragma once

#include <glad/gl.h>

#include <vector>

#include "../buffers/buffer_layout.hpp"
#include "../buffers/index_buffer.hpp"
#include "../buffers/vertex_array.hpp"
#include "../buffers/vertex_buffer.hpp"
#include "vertex.hpp"

// DOD: GPU mesh is plain data (handles + draw metadata).
namespace renderer::mesh {

struct Mesh {
    vertex_array::Array vao{};
    vertex_buffer::Buffer vbo{};
    index_buffer::Buffer ebo{};
    GLenum primitiveMode{GL_TRIANGLES};
};

[[nodiscard]] auto create(const std::vector<MeshVertex> &vertices,
                          const std::vector<unsigned int> &indices,
                          GLenum primitiveMode = GL_TRIANGLES) -> Mesh;
void destroy(Mesh &mesh) noexcept;
void bind(const Mesh &mesh);
void unbind();
void update_vertices(Mesh &mesh, const std::vector<MeshVertex> &vertices);
[[nodiscard]] auto index_count(const Mesh &mesh) noexcept -> GLsizei;

}  // namespace renderer::mesh
