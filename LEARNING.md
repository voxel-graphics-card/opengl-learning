# Learning Notes

Personal reference. Gitignored, not part of the repo.

This file tracks the **working tree**, which is ahead of `origin/main`. Where the two
differ, that is called out.

---

# Part 1 -- Math library (`src/math/`)

## Type map

| Type | Fields | Bytes | GLSL |
|------|--------|-------|------|
| `Vector2` | `x, y` | 8 | `vec2` |
| `Vector3` | `x, y, z` | 12 | `vec3` |
| `Vector4` | `x, y, z, w` | 16 | `vec4` |

Layout matches GLSL, so no conversion when uploading.

## Operators (same set on all three)

```
a + b      a - b       arithmetic, component-wise
-a         negation, component-wise
a * s      scalar      every component times s
a * b      component-wise
a / s      scalar
a += b  a -= b  a *= s  a *= b  a /= s
a == b  a != b          exact float comparison
```

`s * a` also works, via a non-member overload.

## Methods

```
dot(other)        float      a . b
cross(other)      Vector3    a x b            (Vector3 only)
lengthSquared()   float      |a|^2, no sqrt
length()          float      sqrt of the above
normalized()      self       a / |a|
distance(other)   float      |a - b|
lerp(other, t)    self       a + (b - a) * t
```

## Behaviour worth knowing

- `normalized()` on a zero vector returns the zero vector. No NaN.
- `lerp` does not clamp `t`. Outside `[0,1]` extrapolates. Matches GLM.
- `operator==` is exact. `0.1f + 0.2f == 0.3f` is false. Tests use an epsilon.
- `operator/` does not guard divide-by-zero. Same as GLM.

## Design notes

**Why not `constexpr` on the operations?** A `constexpr` declaration without an in-class
definition makes the function implicitly `inline`, and other translation units never see
a body, so it cannot be used in constant expressions. GCC reports it as
`inline function used but never defined`. Only the constructors are `constexpr`, because
they really are defined in-class. Getting compile-time evaluation means moving the
bodies into the headers.

**Why `<iosfwd>`?** The headers only name `std::ostream` in a return type. `<iosfwd>`
declares it without dragging the stream library into every translation unit.

**Why the duplication between the three types?** About 90% identical, on purpose. A CRTP
base would remove it but make each type unreadable top to bottom, which is the wrong
trade here. The cost is manual mirroring, and a mirror has been missed before.

---

# Part 2 -- Vertex data

## Current working-tree version

```cpp
struct MeshVertex {
    Vector3 Position{0.0f, 0.0f, 0.0f};
    Vector3 Color{0.0f, 0.0f, 0.0f};
    Vector3 Normal{0.0f, 0.0f, 0.0f};
};                                       // 36 bytes
```

Three `Vector3`s. Original `Vertex` had two and 24 bytes.

## The layout must list every field, even empty ones

```cpp
BufferLayout Layout{
    {"v3_Position", GL_FLOAT, 3, GL_FALSE},   // offset 0,  size 12
    {"v3_Normal",   GL_FLOAT, 3, GL_FALSE},   // offset 12, size 12
    {"v3_Color",    GL_FLOAT, 3, GL_FALSE},   // offset 24, size 12
};
// stride = 36
```

`BufferLayout` computes offsets and stride from the list. If a field is left out of the
layout, everything after it is read from the wrong bytes. An attribute that is present
in the struct but all zeros still needs a layout entry, otherwise the stride is wrong
for every attribute after it.

## Where this is broken right now

The layout is correct, the shader is not. `vertex.vert` declares:

**EVEN THOUGH IT SEEMS BROKEN LOGICALLY SOMEHOW IT ALL WORKS AS `MeshVertex` GETS THE ORDER CORRECT**

```glsl
layout (location = 0) in vec3 v3_inPosition;
layout (location = 1) in vec3 v3_inColor;
```

Attribute indices are assigned in layout order, so the VAO now has position at 0,
**normal at 1**, color at 2. The shader reads location 1 as color and gets the normal
instead. The quad will shade using its normals, which are all zero, so it renders black.

Two ways out:

- Add `layout (location = 1) in vec3 v3_inNormal;` and move color to `location = 2`.
- Or put color before normal in the layout, keeping color at 1.

---

# Part 3 -- Two vertex attribute paths

A VAO records vertex attribute state so it does not have to be re-specified per draw.
Both paths write into a VAO; they differ in how they store the buffer reference.

## Legacy -- `glVertexAttribPointer` (active)

```cpp
glBindVertexArray(vaoId);
glBindBuffer(GL_ARRAY_BUFFER, vboId);      // must be explicit
for (const auto& e : layout.getElements()) {
    glEnableVertexAttribArray(i);
    glVertexAttribPointer(i, e.count, e.type, e.normalized, layout.getStride(), e.offset);
    ++i;
}
glBindVertexArray(0);
```

Buffer is referenced **implicitly**. The VAO captures whichever VBO was bound to
`GL_ARRAY_BUFFER` at the moment of the call.

## OpenGL 4.x -- `glVertexAttribFormat` + `glVertexAttribBinding`

```cpp
glBindVertexArray(vaoId);
glBindVertexBuffer(bindingSlot, vboId, 0, stride);   // VBO -> slot, stored in the VAO
for (const auto& e : layout.getElements()) {
    glVertexAttribFormat(i, e.count, e.type, e.normalized, e.offset);  // format only
    glVertexAttribBinding(i, bindingSlot);                              // link to slot
    glEnableVertexAttribArray(i);
    ++i;
}
glBindVertexArray(0);
```

Buffer is referenced **explicitly**. No `GL_ARRAY_BUFFER` bind needed.

| | Legacy | 4.x |
|---|---|---|
| Calls for 3 attributes | 7 | 11 |
| Buffer reference | implicit, global | explicit, via slot |
| Format and buffer | one call | two calls |
| Tables in the VAO | one | two |
| Swapping a buffer | re-specify every attribute | rebind the slot |

## What `bindingSlot` is

An index into the VAO's binding table. An indirection layer:

```
attribute 0 --> slot 0 --> VBO 1 (offset 0, stride 36)
attribute 1 --> slot 0 --> VBO 1 (offset 0, stride 36)
attribute 2 --> slot 0 --> VBO 1 (offset 0, stride 36)
```

It decouples where data comes from from how it is interpreted. Useful with separate
VBOs per attribute, or to swap one buffer without touching the others' formats. With a
single VBO it is pure overhead, which is the concrete argument for the legacy path when
learning.

## The trap

`updateVertices` calls `glBufferSubData(GL_ARRAY_BUFFER, ...)`. That binding is global
context state and survives the function return. The legacy path leaves the VBO bound as
a side effect, so the update lands in the right buffer by accident.

Under the 4.x path nothing binds `GL_ARRAY_BUFFER` at all, so the accident stops
happening and `updateVertices` would write to the wrong or no buffer. The 4.x path is
more correct in principle, but every write then has to go through the VAO or use
`glNamedBufferSubData`.

---

# Part 4 -- Full trace with real values

```
vertex 0: position(-0.5, -0.5, 0)  color(1, 0, 0)  red
vertex 1: position( 0.5, -0.5, 0)  color(0, 1, 0)  green
vertex 2: position( 0.5,  0.5, 0)  color(0, 0, 1)  blue
vertex 3: position(-0.5,  0.5, 0)  color(1, 1, 0)  yellow
indices:  0 1 2  2 3 0
```

4 vertices x 36 bytes = **144 bytes**. 6 indices x 4 = **24 bytes**.

## 1. Buffer creation, `Mesh::Mesh`

```cpp
m_vbo(vertices.data(), 144)   // createAndUploadBuffer(GL_ARRAY_BUFFER, 144, ..., GL_STATIC_DRAW)
m_ebo(indices.data(), 6)      // createAndUploadBuffer(GL_ELEMENT_ARRAY_BUFFER, 24, ...)
m_vao.bind();
m_vao.addVertexBuffer(m_vbo, Layout);
```

## 2. `VertexArray::addVertexBuffer`

```cpp
GLHelper::attachLayoutToVAO(m_id, vbo.getId(), Layout, m_bindingIndex, m_attributeIndex);
//  VAO 1     VBO 1                                 0                0
// after: m_bindingIndex = 1, m_attributeIndex = 3
```

## 3. `attachLayoutToVAO`

```
glBindVertexArray(1)
glBindBuffer(GL_ARRAY_BUFFER, 1)

// iteration 0: v3_Position, offset 0
glEnableVertexAttribArray(0)
glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, (void*)0)

// iteration 1: v3_Normal, offset 12
glEnableVertexAttribArray(1)
glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 36, (void*)12)

// iteration 2: v3_Color, offset 24
glEnableVertexAttribArray(2)
glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 36, (void*)24)

glBindVertexArray(0)
```

## VAO 1 final state

| Attr | Enabled | Size | Type | Stride | Offset | Buffer | Shader expects |
|---|---|---|---|---|---|---|---|
| 0 | TRUE | 3 | GL_FLOAT | 36 | 0 | VBO 1 | position, location 0 |
| 1 | TRUE | 3 | GL_FLOAT | 36 | 12 | VBO 1 | **mismatch, shader wants color (WHAT U MAY THINK)** |
| 2 | TRUE | 3 | GL_FLOAT | 36 | 24 | VBO 1 | unused |

## 4. Render loop

```
Rectangle.updateVertices(animatedVertices)
  -> Mesh::updateVertices
  -> VertexBuffer::update
  GLHelper::updateBufferSubData(GL_ARRAY_BUFFER, 1, 0, 144, data)

Renderer.draw(Rectangle, Shader)
  glBindVertexArray(1)
  GLHelper::bindBuffer(GL_ELEMENT_ARRAY_BUFFER, eboId)
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr)
  glBindVertexArray(0)
```

## What the GPU reads

For vertex *i* at byte offset *i x 36*:

```
attribute 0 (position) <- [i*36 + 0,  i*36 + 12)   3 floats
attribute 1 (normal)   <- [i*36 + 12, i*36 + 24)   3 floats
attribute 2 (color)    <- [i*36 + 24, i*36 + 36)   3 floats
```

| Vertex | Bytes | Position | Color |
|--------|-------|----------|-------|
| 0 | 0-35 | (-0.5, -0.5, 0) | red |
| 1 | 36-71 | (0.5, -0.5, 0) | green |
| 2 | 72-107 | (0.5, 0.5, 0) | blue |
| 3 | 108-143 | (-0.5, 0.5, 0) | yellow |

`(0,1,2) (2,3,0)` gives two triangles sharing edge 2-0.

---

# Part 5 -- C++ to GLSL mapping

| C++ | GLSL |
|-----|------|
| `Vector2/3/4` | `vec2/3/4` |
| `MeshVertex::Position` | `v3_inPosition`, location 0 |
| `MeshVertex::Color` | `v3_inColor`, location 2 |
| `MeshVertex::Normal` | `v3_inNormal`, needs a declaration |
| attribute index | `layout(location = N)` |
| `BufferElement.name` | informational only, binding is by location |
| `GL_TRIANGLES` | 3 indices per triangle |
| `GL_STATIC_DRAW` | uploaded once |
| `GL_DYNAMIC_DRAW` | rewritten every frame, which is what `updateVertices` does |

**This is the fragile coupling.** Attribute indices are handed out in layout order and
must line up with the shader's `location` values. Get it wrong and the geometry silently
reads the wrong attributes. Nothing errors. Add a field to the struct and forget the
layout, and the shader starts reading garbage.

---

# Part 6 -- Buffer access

Every `glGenBuffers`, `glBindBuffer`, `glBufferData`, `glBufferSubData` and
`glDeleteBuffers` in the project is inside `renderer/rendering/gl_helper.cpp`. Nothing
else calls them. To confirm:

```bash
grep -rn "glGenBuffers\|glBindBuffer\|glBufferData\|glBufferSubData" src/ --include="*.cpp" | grep -v gl_helper
```

`GLHelper` surface:

```
createAndUploadBuffer(target, size, data, usage) -> GLuint
bindBuffer(target, id)
updateBufferSubData(target, bufferId, offset, size, data)
destroyBuffer(id)
createVertexArray / destroyVertexArray
attachLayoutToVAO(vao, vbo, layout, bindingSlot, startingAttribIndex)
createShaderProgram / destroyShaderProgram
clearFrame / drawElements
```

`bindVertexBuffer(id)` was renamed to `bindBuffer(target, id)` because it hardcoded
`GL_ARRAY_BUFFER` and `IndexBuffer` could not use it.

`setVertexBufferData` and `drawArrays` were deleted, zero callers. `drawArrays` stays
gone because `Mesh` is always indexed.

---

# Part 7 -- Logging and GL errors

Two mechanisms, and they overlap:

- `GLErrorHandler::debugCallback`, registered in `init()`, push based. Fires when GL
  reports a problem. This is the one that works.
- `GLErrorHandler::checkErrors` plus the `GL_SWEEP` macro, poll based. **Zero callers.**
  `GL_SWEEP` has never been invoked anywhere.

`clearErrors()` and `checkErrors()` both loop up to a cap draining `glGetError`.

Levels, from `logger.hpp`: `Fatal, Error, Warn, Info, Debug, Trace`. `Fatal` is the most
severe. Messages go to stderr. `KASSERT` logs and then asserts.

`LOG_DEBUG_ENABLED` and `LOG_TRACE_ENABLED` are `1` in debug, `0` when `NDEBUG` is
defined, which is what makes release builds skip the calls. Both branches used to be `1`,
so the guard did nothing.

---

# Part 8 -- Building and testing

GCC, C++23, `-Wall -Wextra -Wpedantic`. Debug is `-O0 -g -DDEBUG`. Links `-lGL -lglfw
-lglad`.

```bash
g++ -std=c++23 -Wall -Wextra -Wpedantic -O0 -g -DDEBUG -Isrc \
    src/main.cpp src/*/*.cpp src/*/*/*.cpp -lGL -lglfw -lglad -o bin/test
```

Add include and library paths for wherever GLAD and GLFW live.

Tests are `assert` based, one binary per type:

```bash
g++ -std=c++23 -Wall -Wextra -Wpedantic -Werror -O0 -g -Isrc \
    tests/vector3_test.cpp src/math/vector3.cpp -o /tmp/v3 && /tmp/v3
```

**`rm` the binary first.** A stale one from an earlier build will happily report success
while the current source does not compile. That cost a debugging cycle already.

`-Werror` is worth keeping on for the math tests. It caught a `lengthSquared`
definition that was dropped mid-refactor.

Shaders load by relative path at runtime, so run from the repo root.

---

# Part 9 -- Architecture

```
src/
├── main.cpp                 entry, render loop, the pulse animation
├── app/Application.cpp      dead, see below
├── core/
│   ├── debugging/           GL error callback, GL_SWEEP
│   └── logging/             Log, KINFO/KWARN/KERROR/KDEBUG/KTRACE
├── math/                    Vector2, Vector3, Vector4
├── platform/window.cpp      GLFW window and context
└── renderer/
    ├── buffers/             VertexBuffer, IndexBuffer, VertexArray, BufferLayout
    ├── mesh/                MeshVertex, Mesh
    ├── rendering/           Renderer, GLHelper
    └── shader/              Shader
```

## Known dead code

| Thing | Status |
|-------|--------|
| `src/app/Application.cpp` | never instantiated, duplicates what `Window` does |
| `GL_SWEEP` | zero callers |
| `GLErrorHandler::checkErrors` | only reachable from `GL_SWEEP` |
| `clearErrors` | only called from `GL_SWEEP` |
| `drawArrays` | deleted |

`sourceToString`, `typeToString` and `severityToString` exist only for the debug
callback and are worth keeping. `errorToString` is only used by the polling path, so it
would go if that path goes.

---

# Part 10 -- Git layout

`origin/main` is the fork's trunk, kept in sync with `upstream/main`. Work lands on a
feature branch, merges to `origin/main`, then a single PR goes to upstream.

The vector tests are split across that boundary. `tests/vector3_test.cpp` is on
`origin/main` but is an old version that predates the new operators.
`vector2_test.cpp` and `vector4_test.cpp` were never committed. All three current
versions are still in a stash.

`LEARNING.md` itself was meant to be gitignored, but it was committed on the
`dod-branch` DOD fork in `176d4c0` along with `dod_based/bin/test`.

---

# Part 11 -- DOD fork: input

The DOD experiments live on `dod-branch` / `origin/dod-branch`, rooted at `dod_based/`.

## Callback vs polling

GLFW callbacks are delivered during `glfwPollEvents()`. A fast tap can produce
`GLFW_PRESS` **and** `GLFW_RELEASE` inside the same poll. If input only stores the
final "current" state, that tap disappears:

```
previous = 0
press callback    -> current = 1
release callback  -> current = 0
end of frame      -> pressed = current & ~previous = 0   // lost
```

So the fork stays callback-driven and **latches edges when the event arrives**:

- `held` set on press, reset on release
- `pressed` set only on the transition up -> down
- `released` set only on the transition down -> up
- `end_frame` clears `pressed`/`released` only

`current` + `previous` bitsets would be the smaller state, but only if input is
sampled once per frame with `glfwGetKey()`. With callbacks, latches avoid the lost tap.

## Layout

`input::State` owns `keyboard::State`. `platform::window::State` owns `input::State`.
The window user pointer is the window, so the GLFW adapter reaches input through it:

```
glfw_key_callback -> window::State* -> window.input.keyboard
```

`begin_frame` is an explicit no-op boundary for callback mode; `end_frame` is where
one-frame edges die. Keeping both makes the frame order visible in `main.cpp`.

Gotcha: `keyboard::glfw_callback` is now redundant with `input::glfw_key_callback`.
It was kept and patched to the new path only so the build stayed green.

---

# Part 12 -- DOD fork: render items and transforms

## Render items

`renderer::frame::RenderItem` is plain data:

```cpp
struct RenderItem {
    std::size_t meshIndex{0};
    std::size_t shaderIndex{0};
    glm::mat4 model{1.0F};
};
```

`draw_items(std::span<const RenderItem>, span<Mesh>, span<Program>, viewProj)` is the
system. It loops and calls `draw(item, ...)`, which looks the mesh/shader up by index,
sets `uModel`, and issues the draw. The vertex shader now applies both `uModel` and
`uViewProj`, so animation no longer rewrites vertex positions on the CPU.

## Transforms as data (step 1)

`renderer::scene::Transform` holds `position` + `scale` and is stored in a contiguous
`std::vector`. Two systems operate on it:

- `update_pulse(span<Transform>, time, min, max)` writes uniform scale
- `matrix(transform)` converts one record to the value the renderer consumes

The frame loop now does:

```
update_pulse(transforms, time)
for each render item: item.model = matrix(transforms[i])
draw_items(renderItems)
```

`matrix` is `translate * scale`, so scale happens around the transform's origin and
then the whole thing is moved. Swapping the order changes the result.

`std::lerp` for the pulse lives in `<cmath>` (C++20). `std::sin` is there too, which is
why `main.cpp` no longer needs its own `<cmath>` include.

Acceptance for this step: same pulsing quad, mesh data untouched per frame, and
`DYNA rebuild` passes.

Next: build render items from the transform array (`build_render_items`), then add a
second transform/item so iteration is actually exercised.

---

# Part 13 -- DOD fork: first real 3D step

## Hardcoded demo is gone

`scene::create` no longer contains a vertex/index array or a list of hand-written
transforms. It asks the model system for CPU arrays, uploads exactly one mesh, and
places one transform at the origin.

## Assimp model loading

`renderer/model/model.hpp` exposes a single system:

```cpp
struct Data { std::vector<MeshVertex> vertices; std::vector<unsigned int> indices; };
Data load(const char *path);
```

The implementation uses `Assimp::Importer` with `aiProcess_Triangulate`. Every `aiMesh`
is flattened into the same CPU arrays (indices are offset by the current vertex count).
The result is pure data; the model system does not know about VAOs, VBOs or shaders.
(The cube asset already supplies normals, so no normal-generation postprocess is
needed.)

`asets/cube.obj` replaces the old `asets/cube.hpp` stub. It has four vertices per face
so each face has its own normal. `*.obj` is normally ignored as compiler output, so
the root `.gitignore` has an explicit `!/asets/*.obj` exception.

Build note: the local (gitignored) `.power_builder.conf` now links `-lassimp`:

```
EXTRA_LIBS=-lGL -lglfw -lglad -limgui -lassimp
```

## Camera

`renderer::scene::Camera` was initially plain `position`/`target`/`up` + FOV data.
Part 14 replaces it with orbit parameters and adds mouse controls; the derived
position still feeds `view_projection(camera, aspect)`, which returns
`perspective * lookAt`. `scene::draw(scene, aspect)` builds it every frame and passes
it to the renderer, which uploads it as `uViewProj` before drawing.

## Transform rotation

`Transform` now has `position`, `rotation` (Euler radians) and `scale`.
`matrix` is `translate * rotateY * rotateX * rotateZ * scale`. The update pass is now
`update_spin(span<Transform>, time, radiansPerSecond)`, which writes `rotation.y`.
Fixed X tilt plus the Y spin is enough to make the cube read as 3D.

## Normals and depth

`MeshVertex` gained `Normal`, and the buffer layout now lists three attributes:
position, color, normal. Part 14 replaces the initial `mat3(uModel)` normal transform
with an inverse-transpose `uNormalMatrix`; the fragment shader does a tiny
directional-light calculation:

```glsl
float ambient = 0.25;
float diffuse = max(dot(normal, lightDirection), 0.0);
outColor = vec4(v3_inColor * (ambient + diffuse), 1.0);
```

Depth testing was already enabled in `window::create` (`glEnable(GL_DEPTH_TEST)`), and
the frame loop already cleared `GL_DEPTH_BUFFER_BIT`; with perspective and a real cube
those settings finally matter.

## Acceptance

- `DYNA rebuild` links Assimp and passes.
- Runtime log confirms `Loaded ../asets/cube.obj: ... vertices, ... indices`.
- 2s smoke run exits via timeout (`124`), i.e. it did not crash.
- One spinning cube with visible face shading, one camera, no hardcoded mesh data.

Next: texture coordinates + a texture, or a small automatic orbit camera. Keep
`RenderItem` immediate-mode until batching actually earns its complexity.

---

# Part 14 -- DOD fork: orbit camera, mouse input, correctness

## Camera as orbit data

The camera no longer stores a world-space `position`. It stores the orbit values and
derives the eye position:

```cpp
struct Camera {
    glm::vec3 target{0.0F};
    glm::vec3 up{0.0F, 1.0F, 0.0F};
    float yaw{0.571F};
    float pitch{0.423F};
    float distance{3.65F};
    float fovDegrees{45.0F};
    float nearPlane{0.1F};
    float farPlane{100.0F};
};
```

```text
eye = target + distance * (
    cos(pitch) * sin(yaw),
    sin(pitch),
    cos(pitch) * cos(yaw))
```

`pitch` is clamped to just below ±90° so `lookAt` cannot degenerate. `distance` is
clamped to `[1.5, 20]`. `reset(camera)` is just `camera = Camera{}`.

The renderer still only receives deltas/scroll through systems:

```cpp
void orbit(Camera&, double deltaX, double deltaY) noexcept;
void zoom(Camera&, double scrollY) noexcept;
void reset(Camera&) noexcept;
```

This keeps the renderer/scene layer independent of GLFW input.

## Mouse input

`input::mouse::State` mirrors the keyboard model:

- `held` / `pressed` / `released` bitsets for buttons
- cursor `x`, `y`
- accumulated `deltaX`, `deltaY`
- accumulated `scrollY`

`begin_frame` resets the per-frame accumulators before `glfwPollEvents`;
`end_frame` clears the button edges after systems consume them.

Callbacks live in `input.cpp` and use the same window user pointer as the keyboard.
`window::create` registers cursor position, mouse button, scroll and cursor-enter
callbacks. ImGui's GLFW backend is initialized with callback installation enabled, so
it chains the previous callbacks and both systems see the events.

`handle_cursor_enter` clears `hasLastPosition` so re-entering the window does not
produce a large one-frame delta.

## Drag semantics

`main.cpp` keeps a small `orbiting` flag:

```cpp
if (mouse::pressed(LEFT) && !gui::captures_mouse(gui))
    orbiting = true;
if (mouse::released(LEFT))
    orbiting = false;
if (orbiting && !gui::captures_mouse(gui))
    scene::orbit(camera, mouse::delta_x(...), mouse::delta_y(...));
```

`ui::gui::captures_mouse` checks `gui.visible` as well as
`ImGui::GetIO().WantCaptureMouse`. Without the visibility check, `WantCaptureMouse`
can stay true after the GUI is hidden, permanently blocking the camera.

Controls now:

- left-drag: orbit
- scroll: zoom
- `R`: reset camera
- `Space`: pause/resume cube spin

## Correctness fixes

### Normal matrix

`mat3(model)` is only correct for rotation plus uniform scale. The renderer now sends
the inverse transpose:

```cpp
const glm::mat3 model3{item.model};
const glm::mat3 normalMatrix = std::abs(glm::determinant(model3)) > 1.0E-8F
                                   ? glm::transpose(glm::inverse(model3))
                                   : glm::mat3{1.0F};
```

`shader::set_mat3` uploads it as `uNormalMatrix`; the vertex shader uses
`uNormalMatrix * v3_inNormal`.

### Const-correct mesh span

`draw` / `draw_items` take `std::span<const mesh::Mesh>`. The shader span stays mutable
because `set_mat*` writes the uniform-location cache.

### Framebuffer aspect

`window::State` now tracks `framebufferWidth` / `framebufferHeight`. `main.cpp` uses
those for aspect instead of the window/screen size, which is the correct choice on
HiDPI displays.

### Delta time and pause

The loop uses a clamped delta:

```cpp
const double rawDt = now - previousTime;
const auto dt = float(std::clamp(rawDt, 0.0, 0.1));
previousTime = now;
elapsedTime += rawDt;

if (!paused) {
    spinTime += double(dt);
}
scene::update(scene, spinTime);
```

The clamped `dt` feeds the spin; the raw delta feeds elapsed time. Using
accumulated spin time instead of absolute `glfwGetTime()` makes pause/resume
seamless and avoids a jump after a long pause or window drag.

### Asset config

`scene::Config` carries the default asset and shader paths:

```cpp
struct Config {
    const char *modelPath{"../asets/cube.obj"};
    const char *vertexShaderPath{"shaders/vertex.vert"};
    const char *fragmentShaderPath{"shaders/fragment.frag"};
};
```

`main.cpp` calls `scene::create(scene)`; custom paths remain possible by passing a
different config.

## Verification

- `DYNA rebuild`: links Assimp and passes.
- Camera math test: default eye is `(1.8, 1.5, 2.8)`, pitch and distance clamp,
  `view_projection` is finite.
- Mouse state test: deltas accumulate, press/release edges clear, scroll resets on
  `begin_frame`.
- 2s runtime smoke: model and shaders load, no missing uniforms, exit `124`.

## Deliberately deferred

- `uViewProj` is still uploaded per render item. That is redundant with one shader but
  not incorrect; the real fix is grouping render items by shader, i.e. a render queue.
- MSAA, gamma correction, richer lighting, a floor/grid, and textures are visual
  steps, not part of this camera/correctness pass.
- Model loader still only triangulates; assets lacking normals would need
  `aiProcess_GenSmoothNormals` or `aiProcess_GenNormals`.

---

# Part 15 -- DOD fork: textures and UVs

## UVs are just another vertex attribute

`MeshVertex` gained a `glm::vec2 UV`, and `mesh::create` adds it to the layout:

```cpp
BufferLayout layout(attribute("v3_inPosition", &MeshVertex::Position),
                    attribute("v3_inColor", &MeshVertex::Color),
                    attribute("v3_inNormal", &MeshVertex::Normal),
                    attribute("v2_inUV", &MeshVertex::UV));
```

The important gotcha: `attachLayoutToVAO` assigns **`location = 0, 1, 2, ...` positionally**
in layout order. The names are only for logging. So the vertex shader must use
`layout(location = 3) in vec2 v2_inUV;` -- it is the fourth attribute, not because of
the name. The `KASSERT(stride == sizeof(MeshVertex))` still catches a forgotten field.

The OBJ now has one shared UV square reused by every face in local
`(bottom-left, bottom-right, top-right, top-left)` order:

```text
vt 0 0
vt 1 0
vt 1 1
vt 0 1
```

Faces switched from `f v//vn` to `f v/vt/vn`. The loader reads them like normals:

```cpp
glm::vec2 uv{0.0F, 0.0F};
if (source.HasTextureCoords(0) && source.mTextureCoords[0] != nullptr) {
    const aiVector3D &sourceUv = source.mTextureCoords[0][i];
    uv = glm::vec2{sourceUv.x, sourceUv.y};
}
```

The default vertex color is now white, so the texture shows true colors and the
vertex color remains available as a tint.

## Texture as plain data

`renderer::texture::Texture` is a DSA handle plus dimensions, mirroring the mesh and
shader structs:

```cpp
struct Texture {
    GLuint id{0};
    int width{0};
    int height{0};
};
```

The raw GL calls live in `GLHelper` like every other GPU resource:

```cpp
glCreateTextures(GL_TEXTURE_2D, 1, &id);
glTextureStorage2D(id, levels, GL_RGBA8, width, height);
glTextureSubImage2D(id, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_REPEAT);
glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_REPEAT);
glGenerateTextureMipmap(id);
```

`levels` is `floor(log2(max(width, height))) + 1`. If you ask for
`GL_LINEAR_MIPMAP_LINEAR` but never allocate/generate mips, the texture is incomplete
and samples black.

To avoid an image dependency for the first pass, `scene.cpp` builds a 64x64
checkerboard (8x8 cells) into RGBA bytes and uploads it. Swapping in `stb_image` later
is just a different `create_from_*`.

## Scene and renderer wiring

The scene owns a contiguous texture array and a render item points at one:

```cpp
struct Scene { /* ... */ std::vector<texture::Texture> textures{}; };

struct RenderItem {
    std::size_t meshIndex{0};
    std::size_t shaderIndex{0};
    std::size_t textureIndex{0};
    glm::mat4 model{1.0F};
};
```

`draw_items` now takes `span<const texture::Texture>` next to the mesh/shader spans.
`draw` range-checks all three indices, sets the sampler once, and binds the texture:

```cpp
shader::set_int(shaderData, "uTexture", 0);
texture::bind(textures[item.textureIndex], 0);
```

`uTexture` is set with a new `shader::set_int` (`glUniform1i`). Binding uses
`glBindTextureUnit(0, id)` (DSA), so it does not touch the `GL_TEXTURE0` global.

## Shaders

Vertex:

```glsl
layout (location = 3) in vec2 v2_inUV;
layout (location = 2) out vec2 v2_outUV;
// ...
v2_outUV = v2_inUV;
```

Fragment:

```glsl
layout (location = 2) in vec2 v2_inUV;
uniform sampler2D uTexture;
// ...
vec3 texel = texture(uTexture, v2_inUV).rgb;
outColor = vec4(texel * v3_inColor * (ambient + diffuse), 1.0F);
```

## Verification

- `DYNA rebuild` passes; new files are well under 350 lines.
- `uv_test`: the loader reports `36` vertices with UVs spanning `(0,0)..(1,1)`.
- 3s smoke run exits `124`, logs `Created texture 1 (64x64, 7 mip levels)`, and has
  no `Uniform not found: uTexture`.
- Screenshot confirms the checker is visible on every face with directional lighting.

## Deliberately deferred

- Textures are uploaded as `GL_RGBA8`; sRGB (`GL_SRGB8_ALPHA8`) and gamma correction
  belong with the later color/lighting pass.
- Real image loading via `stb_image` (`stbi_set_flip_vertically_on_load(true)`) can
  replace the procedural checker without touching the renderer.
- Sampler objects, anisotropic filtering, multiple textures/material atlases, and a
  render queue remain future work.

---

# Part 16 -- DOD fork: free-fly (FPS) camera

The orbit rig from Part 14 is replaced by a free-fly camera: the eye is now the
primary data, and the view direction is derived from yaw/pitch.

## Camera as plain data

```cpp
struct Camera {
    glm::vec3 position{1.8F, 1.5F, 2.8F};
    glm::vec3 up{0.0F, 1.0F, 0.0F};
    float yaw{0.571F};     // radians, 0 looks toward -Z
    float pitch{-0.424F};  // radians, positive looks up
    float fovDegrees{45.0F};
    float nearPlane{0.1F};
    float farPlane{100.0F};
    float moveSpeed{3.0F};
    float boostMultiplier{3.0F};
};
```

The defaults point from the old orbit eye `(1.8, 1.5, 2.8)` at the origin, so the
initial framing is identical, but nothing orbits anymore.

## Derived basis

```cpp
forward = (-cos(pitch) * sin(yaw), sin(pitch), -cos(pitch) * cos(yaw));
right   = normalize(cross(forward, worldUp));
```

`yaw = 0, pitch = 0` gives `forward = (0, 0, -1)`, the standard OpenGL "into the
screen" direction. `view_projection` is now:

```cpp
glm::lookAt(camera.position, camera.position + forward(camera), camera.up);
```

`pitch` is clamped to `+-1.55` rad so forward never becomes parallel to `up` and
degenerates `lookAt`.

## Look and move systems

The scene layer still takes plain deltas, not GLFW events:

```cpp
void look(Camera&, double deltaX, double deltaY) noexcept;
void move(Camera&, movementDirection, float distance) noexcept;
void adjust_speed(Camera&, double scrollY) noexcept;
void reset(Camera&) noexcept;
```

`movementDirection` is the enum started in the WIP stub, extended with `UP`/`DOWN`.
`move` translates `position` along the derived basis.

Look signs: screen Y grows downward, so `pitch -= deltaY` means drag down looks
down; `yaw -= deltaX` means drag right looks right.

## Input mapping (`main.cpp`)

```text
W / S        forward / backward (along the full view direction)
A / D        strafe left / right
E / Q        world up / down
Shift        boost (x3)
Left/Right drag   look
Scroll       adjust move speed
R            reset camera
Space        pause cube spin
G            toggle GUI
```

The main loop builds net axes and normalizes diagonal movement:

```cpp
const int activeAxes = (forwardAxis != 0) + (rightAxis != 0) + (upAxis != 0);
const float step = speed * deltaTime / std::sqrt(float(activeAxes));
```

Because forward/right/up are orthonormal, dividing by `sqrt(n)` makes a two-axis
diagonal exactly as fast as one axis. Movement is skipped when the GUI owns the
mouse only for look/scroll; keys still drive the camera.

Scroll speed is multiplicative and clamped:

```cpp
camera.moveSpeed = clamp(moveSpeed * pow(1.15, scrollY), 0.5F, 50.0F);
```

## Verification

- `DYNA rebuild` passes with no warnings (the earlier unused `move` stub is now real).
- `camera_test`: default forward points at the origin, `right` is unit and
  perpendicular, pitch and speed clamp, forward movement matches the basis, reset
  restores defaults, and the view matrix is finite.
- Injected a real `W` key via XTest for ~450 ms; the screenshot shows the cube
  visibly larger, confirming the input-to-camera path.
- 3s smoke run exits `124` with shaders/model/texture loaded and no missing uniforms.

## Deliberately deferred

- No cursor capture / infinite mouse look; looking requires holding a mouse button
  so ImGui keeps working.
- No smoothing/inertia, no collision, no ground clamp, no FOV zoom (scroll changes
  speed instead).
- Yaw is not wrapped; it only matters after extremely long continuous spinning.

---

Continue from here: shadow mapping, a floor/grid for depth cues, or a simple
PBR/lighting pass would all build naturally on this camera.

---

# Part 17 -- DOD fork: key + fill + Blinn-Phong specular

The single ambient+diffuse term from Part 15 becomes two directional lights plus a
specular highlight. Normals, light directions, and the view direction are all in
**world space**, so the math is consistent regardless of the model matrix.

## World position varying

The specular half-vector needs the fragment's world position, so the vertex stage
passes one more value out at location 3 (0=color, 1=normal, 2=uv):

```glsl
layout (location = 3) out vec3 v3_outWorldPosition;
// ...
v3_outWorldPosition = worldPosition.xyz;
```

and the fragment stage reads it back:

```glsl
layout (location = 3) in vec3 v3_inWorldPosition;
uniform vec3 uCameraPosition;
```

## Two-light model

```glsl
vec3 keyDir  = normalize(vec3(0.5, 0.5, 0.7));   // warm, above/front
vec3 fillDir = normalize(vec3(-0.7, 0.3, -0.3)); // cool, opposite side

const vec3 keyColor  = vec3(1.00, 0.97, 0.90);
const vec3 fillColor = vec3(0.30, 0.42, 0.60);
const float ambient = 0.12;

float keyDiffuse  = max(dot(normal, keyDir), 0.0);
float fillDiffuse = max(dot(normal, fillDir), 0.0);
```

A directional light has no position; only its direction matters. `max(dot, 0)`
clamps the terminator so faces turned away from a light get nothing from it. The
key dominates and stays warm, the fill is dimmer and cool, and `ambient` keeps the
shadowed side from going black.

## Blinn-Phong specular (key only)

```glsl
vec3 viewDir  = normalize(uCameraPosition - v3_inWorldPosition);
vec3 halfway  = normalize(keyDir + viewDir);
float spec = pow(max(dot(normal, halfway), 0.0), 24.0) * 0.5;
```

Blinn-Phong replaces the reflection vector with the **half-vector** between the
light and the view direction, which is cheaper and gives a slightly broader
highlight than classic Phong. `shininess = 24` keeps the spot wide enough to read
from the level FPS camera (at 64 it was nearly invisible head-on), and a strength
of `0.5` makes it visible on the checker's dark cells.

## Combining

```glsl
vec3 albedo = texture(uTexture, v2_inUV).rgb * v3_inColor;
vec3 lit = albedo * (ambient + keyDiffuse * keyColor + fillDiffuse * fillColor)
         + spec * keyColor;
```

The diffuse terms are modulated by the albedo; the **specular term is added
un-tinted by the albedo** (`spec * keyColor`), because a dielectric's highlight
takes the light's color, not the surface's. That is why the highlight shows on
dark checker cells instead of vanishing.

## C++ plumbing

- `shader::set_vec3(Program&, name, const glm::vec3&)` wraps `glUniform3fv`
  alongside the existing `set_vec2/vec4`.
- `renderer::draw` / `draw_items` gained a `const glm::vec3 &cameraPosition`
  parameter and set `uCameraPosition` next to `uNormalMatrix`.
- `scene::draw` passes `scene.camera.position`; `main.cpp` needed no change.

The uniform-location cache keeps the per-item `uCameraPosition` update cheap, and
passing the value explicitly keeps the renderer independent of the camera struct.

## Verification

- `DYNA rebuild` clean, no warnings.
- 3s smoke exits `124` with **no `Uniform not found: uCameraPosition`**.
- Screenshots at two spin times: warm key on the lit faces, cool fill on the
  opposite side, and a specular highlight that tracks the camera as the cube
  rotates.

## Deliberately deferred

- Lights are compile-time shader constants; multiple light structs, per-light
  color/intensity uniforms, and point/spot lights come later.
- Specular ignores the fill light (keep the highlight single and clean).
- No roughness/metallic/PBR yet -- that is the natural successor to this term.

---

# Part 18 -- DOD fork: material and light systems

Part 17 hard-coded the key/fill lights and the surface response in
`fragment.frag`. This part turns both into **data**: a `Material` and a small
array of `Light`s live in the scene and are uploaded as uniforms.

## Material is plain data

```cpp
struct Material {
    std::size_t textureIndex{0};
    glm::vec3 tint{1.0F};          // multiplied with the sampled texture
    glm::vec3 ambient{0.12F};      // ambient light color
    float shininess{24.0F};        // Blinn-Phong exponent
    float specularStrength{0.5F};  // scales the highlight
};
```

The material owns the **texture index** now. A `RenderItem` points at a material
(`meshIndex`, `shaderIndex`, `materialIndex`, `model`), and the material points at
a texture. That is the usual chain: draw command -> material -> texture.

The renderer uploads the non-texture fields as `uAlbedoTint`, `uAmbientColor`,
`uShininess`, and `uSpecularStrength`, which replaces the shader constants from
Part 17.

## Light is plain data too

```cpp
inline constexpr int MAX_LIGHTS = 4;

enum class Type : std::uint8_t { Directional, Point };

struct Light {
    Type type{Type::Directional};
    glm::vec3 position{0.0F};                  // point lights only
    glm::vec3 direction{-0.5F, -0.5F, -0.7F};  // direction the rays travel
    glm::vec3 color{1.0F};
    float intensity{1.0F};
};
```

`direction` is the direction the **rays travel**, not the direction to the light.
The shader turns it into a light vector with `normalize(-direction)`. Documenting
that once avoids the classic sign flip when adding lights later.

`MAX_LIGHTS` is duplicated as `const int MAX_LIGHTS = 4;` in the shader (GLSL
cannot read a C++ constant); the two must stay in sync.

## Uniform struct array

GLSL supports arrays of structs directly:

```glsl
struct Light {
    int type;        // 0 = directional, 1 = point
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
};

uniform int uLightCount;
uniform Light uLights[MAX_LIGHTS];
```

Each field is set by name, e.g. `uLights[0].color`. The renderer builds the name
with `std::format("uLights[{}].{}", index, field)` and reuses the uniform-location
cache, so this stays cheap. Because the shader loops to the **uniform**
`uLightCount`, the compiler keeps every array element active and there are no
"uniform not found" warnings for unused slots.

Only `uLightCount` lights are uploaded; the renderer clamps to `MAX_LIGHTS` so a
longer vector can never index past the shader array.

## One light loop, two light types

```glsl
vec3 toLight;
float attenuation = 1.0;
if (light.type == 1) {
    vec3 offset = light.position - v3_inWorldPosition;
    float dist = length(offset);
    toLight = offset / max(dist, 1.0e-4);
    attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
} else {
    toLight = normalize(-light.direction);
}
```

Directional lights have no falloff; point lights use the standard inverse
quadratic `1 / (1 + a*d + b*d^2)` with `(0.09, 0.032)`. The `max(dist, 1e-4)`
guards the normalize at the light's exact position.

Both types then share the same diffuse + Blinn-Phong specular term:

```glsl
vec3 radiance = light.color * light.intensity * attenuation;
result += albedo * max(dot(normal, toLight), 0.0) * radiance;

vec3 halfSum = toLight + viewDir;
if (dot(halfSum, halfSum) > 0.0) {
    vec3 halfway = normalize(halfSum);
    float spec = pow(max(dot(normal, halfway), 0.0), uShininess);
    result += spec * uSpecularStrength * radiance;
}
```

Diffuse is tinted by the albedo; specular is not. The `dot(halfSum, halfSum)`
check skips the highlight when the light and view vectors cancel exactly, which
would otherwise normalize a zero vector into NaNs.

## Bundling the draw inputs

Adding materials and lights pushed `draw` past a comfortable parameter count, so
the renderer now takes one struct:

```cpp
struct Resources {
    std::span<const mesh::Mesh> meshes{};
    std::span<shader::Program> shaders{};
    std::span<const material::Material> materials{};
    std::span<const texture::Texture> textures{};
    std::span<const light::Light> lights{};
};

void draw(const RenderItem &item, const Resources &resources,
          const glm::mat4 &viewProjection, const glm::vec3 &cameraPosition);
```

`scene::draw` just builds the spans from the scene vectors. The renderer remains a
stateless system; `Resources` is a view over data it does not own.

## Default scene data

```cpp
scene.materials = {{.textureIndex = 0, .tint = {1}, .ambient = {0.12},
                    .shininess = 24.0F, .specularStrength = 0.5F}};

scene.lights = {
    // warm key (directional), cool fill (directional), warm point accent
    {Directional, normalize({-0.5, -0.5, -0.7}), {1.00, 0.97, 0.90}, 1.0},
    {Directional, normalize({ 0.7, -0.3,  0.3}), {0.30, 0.42, 0.60}, 1.0},
    {Point,       position {1.8, 2.2, 1.2},      {1.00, 0.75, 0.45}, 0.7},
};
```

The directional directions are the **negatives** of Part 17's light vectors, since
the struct stores travel direction. The point accent is kept dim (`0.7`) so it
adds falloff without washing out the key/fill contrast.

## Verification

- `DYNA rebuild` clean, no warnings.
- 3s smoke exits `124`, shader links, **no missing uniforms** (all material and
  `uLights[i].*` locations resolve), and logs `Scene materials: 1, lights: 3`.
- Screenshots at two spin times show the warm key, cool fill, and a soft warm
  falloff from the point light; the highlight still tracks the camera.

## Deliberately deferred

- Light uniforms are re-uploaded per render item. Fine for one object; move them
  to a "bind shader once, upload lights once" pass when draw counts grow.
- No GUI editing yet -- the debug panel still shows transform/item/camera only.
- No `.mtl`/material asset loading, no per-material shaders, no spot lights, and
  still no shadows or PBR.

---

# Part 19 -- DOD fork: resource store

Until now `Scene` owned four separate vectors and `scene::create` did all the
loading inline. That works for one cube, but there was no answer to "do I already
have this shader/mesh/texture loaded?". The resource store answers that in one
place.

## The store is still plain data

```cpp
inline constexpr std::size_t INVALID_INDEX = static_cast<std::size_t>(-1);

struct Store {
    std::vector<shader::Program> shaders{};
    std::vector<mesh::Mesh> meshes{};
    std::vector<texture::Texture> textures{};
    std::vector<material::Material> materials{};

    std::unordered_map<std::string, std::size_t> shaderKeys{};
    std::unordered_map<std::string, std::size_t> meshKeys{};
    std::unordered_map<std::string, std::size_t> textureKeys{};
    std::unordered_map<std::string, std::size_t> materialKeys{};
};
```

Typed arrays hold the resources; the maps turn a path/name into an index. Lights
stay in `Scene` -- they are cheap per-frame data, not GPU assets.

## Free functions, index handles

```cpp
auto load_shader(Store&, const char *vertexPath, const char *fragmentPath) -> std::size_t;
auto load_mesh(Store&, const char *path) -> std::size_t;
auto create_texture(Store&, std::string_view name,
                    std::span<const unsigned char> pixels, int width, int height) -> std::size_t;
auto create_material(Store&, std::string_view name, const material::Material&) -> std::size_t;
void destroy(Store&) noexcept;
```

Every loader follows the same shape:

1. Build the cache key.
2. If the key exists, return the stored index.
3. Otherwise create the resource, push it, record `index = size() - 1`, cache it.

Failure returns `INVALID_INDEX` instead of a half-valid object. Shaders are keyed
by the vertex/fragment pair (`"vertex|fragment"`), assets by path, materials and
textures by name.

Indices are deliberate: `std::vector` reallocation would invalidate pointers, but
an index stays valid as long as resources are only appended (which is all the
store allows today).

`create_material` validates that the referenced texture already exists, so a
typo cannot produce a material that points past the texture array:

```cpp
if (mat.textureIndex >= store.textures.size()) {
    KERROR("Resource creation failed: material '{}' references texture {}", key,
           mat.textureIndex);
    return INVALID_INDEX;
}
```

## Scene wiring

`Scene` now holds one store instead of four vectors:

```cpp
struct Scene {
    resources::Store store{};
    std::vector<light::Light> lights{};
    std::vector<Transform> transforms{};
    std::vector<frame::RenderItem> renderItems{};
    Camera camera{};
    float spinSpeed{0.8F};
};
```

The per-scene `meshIndex`/`shaderIndex`/`materialIndex` fields are gone -- the
handles live in `RenderItem`, where they are actually used. `scene::create` reads
like a resource manifest:

```cpp
const std::size_t shaderIndex =
    resources::load_shader(scene.store, config.vertexShaderPath, config.fragmentShaderPath);
const std::size_t meshIndex = resources::load_mesh(scene.store, config.modelPath);
const std::size_t textureIndex =
    resources::create_texture(scene.store, "checker", checker, CHECKER_SIZE, CHECKER_SIZE);
const std::size_t materialIndex =
    resources::create_material(scene.store, "checker", checkerMaterial);
```

`draw` does not care that a store exists; it still sees spans:

```cpp
const frame::Resources frameResources{
    .meshes = scene.store.meshes,
    .shaders = scene.store.shaders,
    .materials = scene.store.materials,
    .textures = scene.store.textures,
    .lights = scene.lights,
};
```

`scene::destroy` is now one call to `resources::destroy` plus clearing the scene
vectors, so GL cleanup cannot drift away from creation.

## Verification

- `DYNA rebuild` clean, no warnings.
- A temporary self-check loaded each resource a second time and compared handles:
  shader, mesh, texture, and material all returned their original indices (the
  `KASSERT` did not fire), and the log showed exactly one creation line per
  resource. The check was removed after it passed.
- 3s smoke exits `124` and logs:
  `Scene resources: 1 shaders, 1 meshes, 1 textures, 1 materials, 3 lights`.
- Screenshots at two spin times are unchanged from Part 18.

## Deliberately deferred

- No removal/unload or reference counting; resources live for the scene's
  lifetime. Indices stay stable precisely because nothing is removed.
- No hot reload or file watching, no async loading, and textures are still
  procedural -- a `load_texture(path)` with `stb_image` is the natural next
  loader.
- Materials are keyed by name but not yet loaded from `.mtl` files; shaders are
  pair-keyed rather than by a named pipeline.