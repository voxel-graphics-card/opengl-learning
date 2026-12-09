#pragma once

#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>
#include <string_view>
#include <unordered_map>

// DOD: shader is a handle + cache data; systems operate on it.
namespace renderer::shader {

struct Program {
    GLuint id{0};
    std::unordered_map<std::string, GLint> uniformLocationCache{};
};

[[nodiscard]] auto create(const char *vertexPath, const char *fragmentPath) -> Program;
void destroy(Program &shader) noexcept;
void use(const Program &shader);
void set_int(Program &shader, std::string_view name, int value);
void set_float(Program &shader, std::string_view name, float value);
void set_vec3(Program &shader, std::string_view name, const glm::vec3 &value);
void set_vec4(Program &shader, std::string_view name, float x, float y, float z, float w);
void set_mat3(Program &shader, std::string_view name, const glm::mat3 &mat);
void set_mat4(Program &shader, std::string_view name, const glm::mat4 &mat);
[[nodiscard]] auto valid(const Program &shader) noexcept -> bool;

}  // namespace renderer::shader
