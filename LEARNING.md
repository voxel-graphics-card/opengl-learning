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
    const mesh::Mesh *mesh{nullptr};
    shader::Program *shader{nullptr};  // non-const: uniform cache is written
    glm::mat4 model{1.0F};
};
```

`draw_items(std::span<const RenderItem>)` is the system. It loops and calls
`draw(item)`, which sets `uModel` and issues the draw. The vertex shader now applies
`uModel`, so animation no longer rewrites vertex positions on the CPU.

Why the shader pointer is non-const: `set_mat4` fills `uniformLocationCache`.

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