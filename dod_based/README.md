# OpenGL Learning - DOD Fork

This is a **local** fork of `opengl-learning` for experimenting with **Data-Oriented Design (DOD)**. It is intentionally kept separate from the main project so you can refactor freely without disturbing the baseline.

## Goal

Learn DOD by taking the existing OOP-ish/OpenGL learning code and gradually reshaping it around:

- **Data layout first**: identify hot data, keep it compact, prefer contiguous arrays/structs-of-arrays where it helps.
- **Systems over objects**: move behavior into functions/systems that operate over data.
- **Explicit ownership/lifetimes**: make creation, update, and destruction of GPU/CPU resources obvious.
- **Measurable changes**: change one thing at a time and observe complexity, cache behavior, and clarity.

## What was copied

This fork starts from the current project state, including:

- `src/` - application, platform, renderer, core, and input code
- `shaders/` - GLSL shaders
- `tests/` - existing tests
- `build.bat` / `.power_builder.conf` - build configuration
- `third_party/` - local third-party sources already used by the repo

Build artifacts (`bin/`, logs, object files) are not copied.

## Build

From `dod_based/`:

```bash
DYNA rebuild
```

Or use the platform build script if you are on Windows:

```bat
build.bat
```

The fork uses the same dependencies as the main project (OpenGL 4.5, GLFW, GLAD, GLM, ImGui, Assimp, C++23).

## Suggested DOD exercises

Start small; keep the program running after each step.

1. **Audit data flow**
   - Map frame data: input state, transforms, mesh vertices, render commands, UI state.
   - Mark hot/cold data and ownership boundaries.

2. **Separate state from behavior**
   - Pick one component (e.g. keyboard, mesh, renderer) and extract plain data structs.
   - Move methods into free functions/systems operating on those structs.

3. **Try SoA where useful**
   - Example: particle/debug-vertex/input-event streams can be SoA candidates.
   - Keep AoS when it is clearer or matches GPU upload/layout needs.

4. **Make update passes explicit**
   - Define clear passes: `poll_input -> update -> render -> end_frame`.
   - Avoid hidden state transitions inside unrelated objects.

5. **Measure before/after**
   - Track frame time, allocation count, code size/complexity, and readability.
   - Do not force DOD where it makes code worse.

## Notes

- This directory is ignored by the root repo (`/dod_based/` in root `.gitignore`) so it stays local.
- If you want to promote an experiment back into the main project, copy/cherry-pick the specific change deliberately instead of merging blindly.
