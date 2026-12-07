#pragma once

#include <glad/gl.h>

#include <string_view>

// Pure helpers: GL enum -> readable text. Kept separate from the error handler
// so any caller can log GL values without pulling in the debug callback.
namespace debug {

enum class GLEnumKind { Source, Type, Severity, Error };

[[nodiscard]] auto to_string(GLEnumKind kind, GLenum value) -> std::string_view;

// Thin wrappers for readable call sites. Names are prefixed because every
// parameter is a bare GLenum; one overload set cannot distinguish meanings.
[[nodiscard]] inline auto source_to_string(GLenum source) -> std::string_view {
    return to_string(GLEnumKind::Source, source);
}

[[nodiscard]] inline auto type_to_string(GLenum type) -> std::string_view {
    return to_string(GLEnumKind::Type, type);
}

[[nodiscard]] inline auto severity_to_string(GLenum severity) -> std::string_view {
    return to_string(GLEnumKind::Severity, severity);
}

[[nodiscard]] inline auto error_to_string(GLenum error) -> std::string_view {
    return to_string(GLEnumKind::Error, error);
}

}  // namespace debug
