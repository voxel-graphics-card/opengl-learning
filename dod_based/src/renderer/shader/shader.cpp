#include "shader.hpp"

#include "../../core/logging/logger.hpp"
#include "../rendering/gl_helper.hpp"

#include <fstream>
#include <glm/gtc/type_ptr.hpp>
#include <sstream>

namespace renderer::shader {

namespace {

[[nodiscard]] auto read_text_file(const char *path) -> std::string {
    std::ifstream file(path);
    if (!file.is_open()) {
        KERROR("Could not open shader file: {}", path);
        return {};
    }

    std::stringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

[[nodiscard]] auto uniform_location(Program &shader, std::string_view name) -> GLint {
    const std::string key(name);
    if (auto it = shader.uniformLocationCache.find(key); it != shader.uniformLocationCache.end()) {
        return it->second;
    }

    const GLint location = glGetUniformLocation(shader.id, key.c_str());
    shader.uniformLocationCache.emplace(key, location);
    return location;
}

}  // namespace

auto create(const char *vertexPath, const char *fragmentPath) -> Program {
    Program shader{};

    const std::string vertexCode = read_text_file(vertexPath);
    if (vertexCode.empty()) {
        KERROR("Vertex shader source is empty: {}", vertexPath);
        return shader;
    }
    KDEBUG("Loaded vertex shader: {}", vertexPath);

    const std::string fragmentCode = read_text_file(fragmentPath);
    if (fragmentCode.empty()) {
        KERROR("Fragment shader source is empty: {}", fragmentPath);
        return shader;
    }
    KDEBUG("Loaded fragment shader: {}", fragmentPath);

    KDEBUG("Creating shader program");
    shader.id = GLHelper::createShaderProgram(vertexCode.c_str(), fragmentCode.c_str());
    if (shader.id == 0) {
        KERROR("Shader program creation failed");
    }

    return shader;
}

void destroy(Program &shader) noexcept {
    if (shader.id != 0) {
        glDeleteProgram(shader.id);
        shader.id = 0;
    }
    shader.uniformLocationCache.clear();
}

void use(const Program &shader) {
    KASSERT(shader.id != 0, "Shader program is not initialized");
    glUseProgram(shader.id);
}

void set_int(Program &shader, std::string_view name, int value) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniform1i(location, value);
}

void set_float(Program &shader, std::string_view name, float value) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniform1f(location, value);
}

void set_vec3(Program &shader, std::string_view name, const glm::vec3 &value) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniform3fv(location, 1, glm::value_ptr(value));
}

void set_vec4(Program &shader, std::string_view name, float x, float y, float z, float w) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniform4f(location, x, y, z, w);
}

void set_mat3(Program &shader, std::string_view name, const glm::mat3 &mat) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(mat));
}

void set_mat4(Program &shader, std::string_view name, const glm::mat4 &mat) {
    const GLint location = uniform_location(shader, name);
    if (location == -1) {
        KWARN("Uniform not found: {}", std::string(name));
        return;
    }
    glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(mat));
}

auto valid(const Program &shader) noexcept -> bool { return shader.id != 0; }

}  // namespace renderer::shader
