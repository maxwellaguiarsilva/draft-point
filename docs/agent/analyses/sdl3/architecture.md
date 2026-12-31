# SDL3 Architecture

Target structure and SDL3-specific translation conventions under `include/sak/sdl3/`.

Generic C-to-C++ wrapping rules (handles, bitmasks, enums, error handling, listeners, spans, ranges, macros, deduplication, public surface) live in [C API Conversion](../c-api-conversion.md). Header classification lives in [Scope](scope.md). Execution sequence lives in [Plan](plan.md).

## SDL3-Specific Conventions

| SDL3 construct | Architectural mapping |
|---|---|
| Owner lookup from window events | Stored pointer property `"sak.sdl3.window"` on `SDL_GetWindowProperties` |
| Event loop and routing | `core` polls `SDL_Event`, handles lifecycle and global events, and routes subject events to the owning wrapper using typed event payloads |
| System lifecycle events (`TERMINATING`, `LOW_MEMORY`, background/foreground) | Dispatched through event watch callbacks registered via `SDL_AddEventWatch` because SDL requires immediate handling |
| Queue-based async IO (`SDL_AsyncIOQueue`) | Owned queue exposing non-blocking poll and timed wait returning typed outcome values |
| File and folder dialogs (`SDL_dialog.h`) | Direct one-shot callback trampoline wrapping `SDL_DialogFileCallback` |
| Message boxes (`SDL_messagebox.h`) | Synchronous calls returning the selected button identifier |
| OpenGL and EGL interop (`SDL_GL_*`, `SDL_EGL_*` in `SDL_video.h`) | `include/sak/sdl3/opengl/` owns context, attributes, loader, and EGL context access; `window` exposes window-scoped swap and EGL surface access |
| Vulkan and Metal interop (`SDL_vulkan.h`, `SDL_metal.h`) | Exposed as boundary methods on `window`, returning raw interop handles with documented ownership |
| Runtime library version and revision (`SDL_GetVersion`, `SDL_GetRevision`) | Exposed as module or `core` queries |
| Property groups (`SDL_PropertiesID`) | Owned `properties` wrapper exposing typed getters and setters; raw IDs stay at the boundary |
| Hints (`SDL_hints.h`) | Typed per-domain accessors over the raw hint string boundary |
| Numeric identifier handles (`SDL_DisplayID`, `SDL_JoystickID`, etc.) | OOP object class keyed internally by the source ID; the public API uses the class and raw ID stays behind `id()` |
| Opaque handle types (`SDL_Window*`, `SDL_Renderer*`, `SDL_Texture*`, `SDL_Surface*`, etc.) | RAII or non-owning OOP class; raw handle stays behind `id()` and boundary factories stay internal |
| Borrowed pointers owned by another object | Non-owning class instance exposing the semantic object; raw pointer stays behind `id()` |
| Descriptor structures (e.g. `SDL_GPU*CreateInfo`, `SDL_AudioSpec`) | Aggregate structs with typed enum fields and default initializers |
| GPU passes (`render`, `compute`, `copy`) | Scoped RAII owners bound to the parent `command_buffer` lifetime |
| Umbrella header `include/sak/sdl3/sdl3.hpp` | Lists leaf headers retained by `cpp_include_tree` after transitive deduplication |

## Event Categories

Categories declared in `SDL_events.h`:

- Core and system:
  - quit
  - terminating, low memory, entering/leaving background and foreground (watch callbacks)
  - locale changed
  - system theme changed
- Display:
  - orientation, added, removed, moved, desktop mode changed, current mode changed, content scale changed, usable bounds changed
- Window:
  - shown, hidden, exposed, moved, resized, pixel size changed, Metal view resized, minimized, maximized, restored, mouse enter/leave, focus gained/lost, close requested, hit test, ICC profile changed, display changed, display scale changed, safe area changed, occluded, enter/leave fullscreen, destroyed, HDR state changed
- Keyboard and text:
  - key down/up, text editing, text editing candidates, text input, keymap changed, keyboard added/removed, screen keyboard shown/hidden
- Mouse:
  - motion, button down/up, wheel, mouse added/removed
- Touch and gestures:
  - finger down/up/motion/canceled, pinch begin/update/end
- Pen:
  - proximity in/out, down/up, button down/up, motion, axis
- Joystick:
  - axis/ball/hat motion, button down/up, added/removed, battery updated, update complete
- Gamepad:
  - axis motion, button down/up, added/removed, remapped, touchpad down/motion/up, sensor update, update complete, Steam handle updated
- Sensor:
  - update
- Audio:
  - device added/removed/format changed
- Camera:
  - device added/removed/approved/denied
- Render:
  - targets reset, device reset, device lost
- Clipboard:
  - update
- Drop:
  - begin, file, text, position, complete
- Polling and custom:
  - poll sentinel, user events

## Target Hierarchy

- Foundation:
  - `include/sak/sdl3/properties.hpp`
  - `include/sak/sdl3/hints.hpp`
  - `include/sak/sdl3/core.hpp`
  - `include/sak/sdl3/video.hpp`
  - `include/sak/sdl3/pixels.hpp`
  - `include/sak/sdl3/blend_modes.hpp`
  - `include/sak/sdl3/surface.hpp`
  - `include/sak/sdl3/display.hpp`
  - `include/sak/sdl3/window.hpp`
  - `include/sak/sdl3/events.hpp`
  - `include/sak/sdl3/renderer.hpp`
  - `include/sak/sdl3/texture.hpp`
- Input:
  - `include/sak/sdl3/keyboard.hpp`
  - `include/sak/sdl3/mouse.hpp`
  - `include/sak/sdl3/cursor.hpp`
  - `include/sak/sdl3/touch.hpp`
  - `include/sak/sdl3/pen.hpp`
  - `include/sak/sdl3/joystick.hpp`
  - `include/sak/sdl3/gamepad.hpp`
  - `include/sak/sdl3/haptic.hpp`
  - `include/sak/sdl3/sensor.hpp`
  - `include/sak/sdl3/camera.hpp`
- Audio:
  - `include/sak/sdl3/audio.hpp`
- GPU:
  - `include/sak/sdl3/gpu/device.hpp`
  - `include/sak/sdl3/gpu/buffer.hpp`
  - `include/sak/sdl3/gpu/texture.hpp`
  - `include/sak/sdl3/gpu/sampler.hpp`
  - `include/sak/sdl3/gpu/shader.hpp`
  - `include/sak/sdl3/gpu/pipeline.hpp` (graphics and compute pipelines)
  - `include/sak/sdl3/gpu/command_buffer.hpp`
  - `include/sak/sdl3/gpu/passes.hpp` (render, compute, and copy pass scoped owners)
  - `include/sak/sdl3/gpu/transfer_buffer.hpp`
  - `include/sak/sdl3/gpu/fence.hpp`
- System and IO:
  - `include/sak/sdl3/filesystem.hpp`
  - `include/sak/sdl3/storage.hpp`
  - `include/sak/sdl3/io_stream.hpp`
  - `include/sak/sdl3/async_io.hpp`
  - `include/sak/sdl3/process.hpp`
  - `include/sak/sdl3/shared_object.hpp`
  - `include/sak/sdl3/thread.hpp`
  - `include/sak/sdl3/sync.hpp`
  - `include/sak/sdl3/timer.hpp`
  - `include/sak/sdl3/time.hpp`
  - `include/sak/sdl3/guid.hpp`
  - `include/sak/sdl3/locale.hpp`
  - `include/sak/sdl3/power.hpp`
  - `include/sak/sdl3/cpuinfo.hpp`
  - `include/sak/sdl3/log.hpp`
  - `include/sak/sdl3/system.hpp`
  - `include/sak/sdl3/messagebox.hpp`
  - `include/sak/sdl3/dialog.hpp`
  - `include/sak/sdl3/tray.hpp`
  - `include/sak/sdl3/clipboard.hpp`
- OpenGL interop:
  - `include/sak/sdl3/opengl/attributes.hpp`
  - `include/sak/sdl3/opengl/loader.hpp`
  - `include/sak/sdl3/opengl/context.hpp`
- Umbrella:
  - `include/sak/sdl3/sdl3.hpp`

Vulkan and Metal interop live as boundary methods on `window` rather than standalone wrapper headers. EGL access lives on `window` and `sak::sdl3::opengl::context`. HID remains a boundary dependency when needed.
