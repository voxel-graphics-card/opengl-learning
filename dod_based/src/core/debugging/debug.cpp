#include "debug.hpp"

#include "../logging/logger.hpp"
#include "gl_to_string.hpp"

#include <iostream>

auto GLErrorHandler::init() -> void {
    glEnable(GL_DEBUG_OUTPUT);

    // Useful while debugging
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

    glDebugMessageCallback(debugCallback, nullptr);

    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
}

void GLErrorHandler::clearErrors() {
    constexpr int MAX_DRAIN = 64;

    for (int i = 0; i < MAX_DRAIN; ++i) {
        if (glGetError() == GL_NO_ERROR) {
            break;
        }
    }
}

auto GLErrorHandler::checkErrors(std::string_view expr, std::string_view file, int line) -> bool {
    bool ok = true;

    constexpr int MAX_ERRORS = 16;
    int errorsFound = 0;

    while (errorsFound < MAX_ERRORS) {
        GLenum error = glGetError();

        if (error == GL_NO_ERROR) {
            break;
        }

        KERROR("[OpenGL Error] {} (0x{:x})"
               "\n    at: {}"
               "\n    in: {}:{}",
               debug::error_to_string(error), error, expr, file, line);

        ok = false;
        ++errorsFound;
    }

    return ok;
}

void GLAPIENTRY GLErrorHandler::debugCallback(GLenum source, GLenum type, GLuint id,
                                              GLenum severity, [[maybe_unused]] GLsizei length,
                                              const GLchar *message,
                                              [[maybe_unused]] const void *userParam) {
    const std::string_view typeText = debug::type_to_string(type);
    const std::string_view sourceText = debug::source_to_string(source);
    const std::string_view severityText = debug::severity_to_string(severity);
    constexpr auto payload = "[GL Debug] {} | source: {} | severity: {}\n    {}";

    switch (severity) {
    case GL_DEBUG_SEVERITY_HIGH:
        KERROR(payload, id, typeText, sourceText, severityText, message);
        break;

    case GL_DEBUG_SEVERITY_MEDIUM:
    case GL_DEBUG_SEVERITY_LOW:
        KWARN(payload, id, typeText, sourceText, severityText, message);
        break;

    case GL_DEBUG_SEVERITY_NOTIFICATION:
        KINFO(payload, id, typeText, sourceText, severityText, message);
        break;

    default:
        KDEBUG(payload, id, typeText, sourceText, severityText, message);
        break;
    }
}