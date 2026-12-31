# SDL3 Execution Plan

Ordered waves for translating the SDL3 API defined in [Scope](scope.md) according to [Architecture](architecture.md) and [C API Conversion](../c-api-conversion.md).

Dependencies flow strictly forward: each wave consumes only types introduced in earlier waves or in the same wave.

## Wave 0: Inventory Tooling

- Follow [Tooling](tooling.md) once approved by the owner.
- Populate the symbol, signature, and documentation database from `/usr/include/SDL3/`.
- Derive coverage and backlog queries from the database.

## Wave 1: Base Support Types

- Convert `properties`: owned property group and typed accessors.
- Convert `hints`: typed per-domain hint access layer over raw hint strings.
- Convert `pixels`: pixel format, color type, layout, range, colorspace, primaries, transfer, matrix, chroma, palette, color conversion.
- Convert `blend_modes`: blend mode, blend operation, blend factor, scale mode.
- Convert `surface`: RAII owner, properties, clipping, scoped locking owner, blit, fill, convert, scale, flip, rotation, color modulation, palette access.
- Exit criteria: `properties`, `pixels`, `blend_modes`, and `surface` compile cleanly and accept typed values and `::std::span< sak::byte >`.

## Wave 2: Core, Video, and Event Infrastructure

- Complete `core`: subsystem queries, `SDL_IsMainThread`, `SDL_RunOnMainThread`, app metadata properties, runtime version and revision (`SDL_GetVersion`, `SDL_GetRevision`), event watch registration for system lifecycle events.
- Convert `video`: video drivers, screensaver control, system theme query.
- Complete `display`: display list, modes (using `pixels`), bounds, usable bounds, content scale, name, properties, point and rectangle lookup, closest fullscreen mode.
- Complete `window`: remaining state, opacity, parent, popup, modal, grabs, mouse rectangle, aspect ratio, safe area, borders, pixel density and scale, icon and shape (using `surface`), fullscreen mode, pixel format (using `pixels`), properties, window surface accessor.
- Convert `events`: event type and action enumerations, typed payloads, event filter and watch callbacks, generic routing mechanism in `core`, plus listeners for core/system, display, window, and drop events.
- Exit criteria: every in-scope function in `SDL_init.h`, `SDL_version.h`, and the display/window/video sections of `SDL_video.h` is wrapped, and `core` routes core, display, window, and drop events through typed payloads.

## Wave 3: 2D Rasterization

- Convert `renderer` and `texture`: RAII owners, logical presentation, viewport, clip, scale, vsync, blend and draw operations, texture updates and readback, geometry submission spans, debug text, GPU render state boundary.
- Attach render event listeners (`targets reset`, `device reset`, `device lost`) to the event routing mechanism from Wave 2.
- Exit criteria: surface and renderer share module-scoped value domains from Wave 1, and pixel transfers cross the boundary as spans.

## Wave 4: Input

- Convert `keyboard` (`SDL_keyboard.h`, `SDL_scancode.h`, `SDL_keycode.h`): scoped enumerations, key modifiers, keyboard state, text input, on-screen keyboard; replace raw `SDL_KeyboardEvent` in listeners with typed payloads.
- Convert `mouse` and `cursor` (`SDL_mouse.h`): mouse state, capture, relative mode, warp, RAII `cursor` owner with system and color cursors (using `surface` from Wave 1).
- Convert `touch` and `pen`: device enumerations, finger and pinch gestures, pen axes.
- Convert `joystick`, `gamepad`, `haptic`, `sensor`, and `camera`: RAII owners, device discovery, state queries, mappings and bindings, haptic effects, frame callbacks.
- Attach typed listeners for keyboard, mouse, touch, pen, joystick, gamepad, sensor, and camera events to the event routing mechanism from Wave 2.
- Exit criteria: device owners release through RAII, shared input enums live at module scope, and input listeners expose typed C++ payloads.

## Wave 5: Audio

- Replace the current playback stream subset with the full `SDL_audio.h` model: device enumeration and owners, unified playback and capture stream owner, format and channel maps, conversion, postmix callbacks.
- Convert `SDL_AudioSpec` to a typed aggregate with scoped format enums.
- Represent audio buffers as `::std::span` over `sak::byte` or typed samples.
- Attach audio device event listeners (`added`, `removed`, `format changed`) to the event routing mechanism from Wave 2.
- Exit criteria: playback and capture share one stream owner model and device events route through typed listeners.

## Wave 6: GPU

- Convert `gpu` under `include/sak/sdl3/gpu/`.
- Model `device`, `buffer`, `texture`, `sampler`, `shader`, `graphics_pipeline`, `compute_pipeline`, `command_buffer`, `transfer_buffer`, and `fence` as RAII owners.
- Model `render_pass`, `compute_pass`, and `copy_pass` as scoped RAII owners bound to the parent `command_buffer`.
- Model descriptor structures as aggregates with typed enumerations and defaults.
- Expose vertex, index, and transfer data as spans.
- Exit criteria: resource and pass lifetimes are enforced by RAII and all GPU enumerations are scoped.

## Wave 7: System, IO, and Desktop Integration

- Convert `filesystem` (`SDL_filesystem.h`): app path resolution, folder enum, directory enumeration.
- Convert `storage`, `io_stream`, `process`, and `shared_object` as RAII owners.
- Convert `async_io` (`SDL_asyncio.h`): owned `async_io` handle and `async_io_queue` with poll and timed wait returning typed outcomes.
- Convert `thread` (`SDL_thread.h`): thread owner, priorities, naming, TLS wrappers.
- Convert `sync` (`SDL_mutex.h`): mutex, read-write lock, semaphore, condition owners.
- Convert `timer` (`SDL_timer.h`) as an RAII owner with stored callback and static trampoline; convert `time` (`SDL_time.h`) with calendar and locale conversions.
- Convert `guid`, `locale`, `power`, and `cpuinfo` as value types or module queries.
- Convert `log` (`SDL_log.h`) with output callback and listener support.
- Convert `system` (`SDL_system.h`, `SDL_misc.h`) with platform-gated boundary sections.
- Convert `messagebox` (`SDL_messagebox.h`) as synchronous typed calls returning the selected button id.
- Convert `dialog` (`SDL_dialog.h`) using one-shot callback trampolines over `SDL_DialogFileCallback`.
- Convert `tray` (`SDL_tray.h`) with tray, menu, and entry owners plus callbacks.
- Convert `clipboard` (`SDL_clipboard.h`) with text and binary clipboard data callbacks.
- Attach locale, system theme, and clipboard update event listeners to the event routing mechanism from Wave 2.
- Exit criteria: system and IO subjects expose typed values, RAII owners, and callbacks/listeners matching each source header's execution model.

## Wave 8: Interop Boundary

- Complete OpenGL interop in `include/sak/sdl3/opengl/` and `window`: window surface swap, remaining `SDL_GLAttr` coverage, context sharing, and EGL accessors (`SDL_EGL_*` from `SDL_video.h`).
- Expose Vulkan surface creation, presentation support, and instance extensions (`SDL_vulkan.h`) from `window`.
- Expose Metal view creation, destruction, and layer access (`SDL_metal.h`) from `window`.
- Keep HID access (`SDL_hidapi.h`) behind a boundary module if a concrete consumer requires it.
- Exit criteria: interop methods reside on their owning subjects with documented boundary handle ownership.

## Per-Subject Verification

- Audit public signatures for SDL ID-named types, raw handles, and SDL structs before validation.
- Write or update the subject markdown following the documentation rules in [SDL3 Index](index.md).
- Run `cpp_include_tree` with `flg_auto_fix` before compilation.
- Run `cpp_code_verifier` on every modified header with zero violations.
- Run `cpp_compile` after each increment.
- Create adhoc verification units via `cpp_create_test` for construction, callback dispatch, and error translation paths.
- Update `include/sak/sdl3/sdl3.hpp` to include new leaf headers retained after `cpp_include_tree`.
