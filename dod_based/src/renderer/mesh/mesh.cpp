#include "mesh.hpp"

#include "../../core/logging/logger.hpp"

#include <stdexcept>

namespace renderer::mesh {

auto create(const std::vector<MeshVertex> &vertices, const std::vector<unsigned int> &indices,
            GLenum primitiveMode) -> Mesh {
    if (vertices.empty()) {
        throw std::invalid_argument("mesh::create: vertex list is empty");
    }
    if (indices.empty()) {
        throw std::invalid_argument("mesh::create: index list is empty");
    }

    Mesh mesh{};
    mesh.primitiveMode = primitiveMode;
    mesh.vao = vertex_array::create();
    mesh.vbo = vertex_buffer::create(vertices.data(),
                                     static_cast<GLsizeiptr>(vertices.size() * sizeof(MeshVertex)));
    mesh.ebo = index_buffer::create(indices.data(), static_cast<unsigned int>(indices.size()));

    BufferLayout layout(attribute("v3_inPosition", &MeshVertex::Position),
                        attribute("v3_inColor", &MeshVertex::Color),
                        attribute("v3_inNormal", &MeshVertex::Normal),
                        attribute("v2_inUV", &MeshVertex::UV));

    KASSERT(layout.getStride() == static_cast<GLsizei>(sizeof(MeshVertex)),
            "BufferLayout must describe every field of MeshVertex");

    vertex_array::bind(mesh.vao);
    vertex_array::add_vertex_buffer(mesh.vao, mesh.vbo, layout);
    index_buffer::bind(mesh.ebo);
    vertex_array::unbind();
    index_buffer::unbind();

    return mesh;
}

void destroy(Mesh &mesh) noexcept {
    index_buffer::destroy(mesh.ebo);
    vertex_buffer::destroy(mesh.vbo);
    vertex_array::destroy(mesh.vao);
    mesh.primitiveMode = GL_TRIANGLES;
}

void bind(const Mesh &mesh) {
    vertex_array::bind(mesh.vao);
    index_buffer::bind(mesh.ebo);
}

void unbind() {
    index_buffer::unbind();
    vertex_array::unbind();
}

void update_vertices(Mesh &mesh, const std::vector<MeshVertex> &vertices) {
    vertex_buffer::update(mesh.vbo, vertices.data(),
                          static_cast<GLsizeiptr>(vertices.size() * sizeof(MeshVertex)));
}

auto index_count(const Mesh &mesh) noexcept -> GLsizei {
    return static_cast<GLsizei>(mesh.ebo.count);
}

}  // namespace renderer::mesh
