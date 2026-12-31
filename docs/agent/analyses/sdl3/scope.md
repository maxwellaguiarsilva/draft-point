# SDL3 Translation Scope

Canonical scope rules and header classification for translating SDL3 under `include/sak/sdl3/`.

Generic C-to-C++ wrapping rules live in [C API Conversion](../c-api-conversion.md). Architecture and target hierarchy live in [Architecture](architecture.md).

## Scope Rules

- Include the runtime API headers pulled by `SDL.h`.
- Include optional graphics interop headers (`SDL_vulkan.h`) as boundary inputs for owning subjects.
- Keep the `SDL_` prefix at the external boundary and omit it from wrapped identifiers.
- Exclude renamed aliases, deprecated entry points, the SDL test framework, compiler helpers, build metadata, and external API header wrappers.
- Replace portable primitives with standard C++ or `sak` facilities when they already express the required contract.
- Isolate platform-specific functions behind platform-gated boundary sections and expose portable contracts through typed domain methods.
- Expose graphics interop entry points as boundary methods on their owning subjects, delegating the interoperating graphics API to its own domain (such as `sak::opengl`).
- Keep `SDL_hidapi.h` as a boundary dependency rather than mirroring it as a canonical domain.
- Preserve SDL thread and main-thread contracts on the owning methods.
- Treat `SDL_PropertiesID` and hint string names as boundary mechanisms behind typed per-domain accessors.

## Standard and `sak` Substitution Assessment

| SDL3 header | Decision | Basis |
|---|---|---|
| `SDL_stdinc.h` | Boundary | Standard C++ types and `sak` primitives replace C runtime aliases |
| `SDL_atomic.h` | Boundary | `::std::atomic` replaces portable atomics; SDL-specific barriers remain at the boundary |
| `SDL_bits.h` | Exclude | Standard `<bit>` and `sak` math replace bit helpers |
| `SDL_endian.h` | Exclude | Standard `<bit>` and byte handling replace endian helpers |
| `SDL_rect.h` | Map to `sak::geometry` | `SDL_Point`, `SDL_FPoint`, `SDL_Rect`, `SDL_FRect` map to `sak::g2i` and `sak::g2f`; evaluate the ten rect utility functions against `sak::geometry` before wrapping any missing operation |
| `SDL_thread.h` | Wrap | Required when calling SDL threads, thread priorities, naming, and TLS directly; prefer `::std::jthread` in pure C++ code |
| `SDL_mutex.h` | Wrap | Required for interop with SDL synchronization handles; prefer standard mutex primitives in pure C++ code |
| `SDL_filesystem.h` | Wrap | Resolves SDL-specific app/base/pref paths and folder lookups; use `::std::filesystem` or `sak::fso` for generic filesystem operations |
| `SDL_time.h` | Wrap with `::std::chrono` | Bridges SDL calendar and locale formatting; represent durations and timestamps through `::std::chrono` where applicable |

## Header Classification

| Source header | Target subject | Classification | Notes |
|---|---|---|---|
| `SDL.h` | umbrella | Included | Defines the primary runtime include set |
| `SDL_init.h` | `core` | In scope | Init flags, lifecycle, subsystem queries, `SDL_IsMainThread`, `SDL_RunOnMainThread`, app metadata |
| `SDL_version.h` | `core` or `system` | In scope | Runtime `SDL_GetVersion` and `SDL_GetRevision`; compile-time macros stay at the boundary |
| `SDL_error.h` | error boundary | Boundary | Error text consumed by wrappers via `sak::ensure` |
| `SDL_assert.h` | assertion boundary | Boundary | Assertion handler stays at the boundary; project code uses `sak::ensure` |
| `SDL_log.h` | `log` | In scope | Categories, priorities, output callbacks |
| `SDL_events.h` | `events` | In scope | Event types, actions, filters, watchers, and event payloads |
| `SDL_video.h` | `video`, `display`, `window`, `sdl3::opengl` | In scope | Video drivers, screensaver, system theme, displays, windows, `SDL_GL_*`, `SDL_GLAttr`, and `SDL_EGL_*` |
| `SDL_render.h` | `renderer`, `texture` | In scope | Renderer, logical presentation, textures, GPU render state |
| `SDL_surface.h` | `surface` | In scope | Surface lifetime, locking, blit, fill, convert, scale, flip, rotation |
| `SDL_pixels.h` | `pixels` | In scope | Pixel formats, colorspaces, palette, color conversion |
| `SDL_blendmode.h` | `blend_modes` | In scope | Blend modes, operations, and scale modes |
| `SDL_gpu.h` | `gpu` | In scope | Device, resources, shaders, pipelines, command buffers, passes, transfer buffers, fences |
| `SDL_audio.h` | `audio` | In scope | Devices, streams, formats, conversion, capture, postmix |
| `SDL_keyboard.h` | `keyboard` | In scope | Keyboard state, text input, on-screen keyboard |
| `SDL_scancode.h` | `keyboard` | In scope | Scancode value domain |
| `SDL_keycode.h` | `keyboard` | In scope | Keycode value domain and modifiers |
| `SDL_mouse.h` | `mouse`, `cursor` | In scope | Mouse state, capture, relative mode, `SDL_Cursor`, system and color cursors |
| `SDL_touch.h` | `touch` | In scope | Touch devices, fingers, and pinch gestures |
| `SDL_pen.h` | `pen` | In scope | Pen devices, proximity, buttons, axes |
| `SDL_joystick.h` | `joystick` | In scope | Joystick lifetime, state, virtual joysticks |
| `SDL_gamepad.h` | `gamepad` | In scope | Gamepad lifetime, mapping, bindings |
| `SDL_haptic.h` | `haptic` | In scope | Haptic device, effects, queries |
| `SDL_sensor.h` | `sensor` | In scope | Sensor lifetime, types, data |
| `SDL_camera.h` | `camera` | In scope | Camera lifetime, formats, permission, frames |
| `SDL_hidapi.h` | HID boundary | Boundary | Raw HID enumeration and transfer stay at the boundary |
| `SDL_filesystem.h` | `filesystem` | In scope | App path resolution, folders, directory enumeration |
| `SDL_storage.h` | `storage` | In scope | Storage owner and custom storage interface |
| `SDL_iostream.h` | `io_stream` | In scope | Stream owner, properties, callbacks |
| `SDL_asyncio.h` | `async_io` | In scope | Queue-based async IO (`SDL_AsyncIO`, `SDL_AsyncIOQueue`, outcomes) |
| `SDL_process.h` | `process` | In scope | Process owner, stdio channels, signals |
| `SDL_loadso.h` | `shared_object` | In scope | Shared object owner and symbol loader |
| `SDL_thread.h` | `thread` | In scope | Thread owner, priorities, naming, TLS (`SDL_GetTLS`, `SDL_SetTLS`, `SDL_CleanupTLS`) |
| `SDL_mutex.h` | `sync` | In scope | Mutex, read-write lock, semaphore, condition owners |
| `SDL_atomic.h` | atomic boundary | Boundary | See substitution assessment |
| `SDL_timer.h` | `timer` | In scope | Timer owners, performance counters, delays |
| `SDL_time.h` | `time` | In scope | Time value, calendar conversion, locale formats |
| `SDL_properties.h` | `properties` | In scope | Property group owner and typed access |
| `SDL_hints.h` | `hints` | In scope | Typed per-domain hint access; raw hint strings at the boundary |
| `SDL_guid.h` | `guid` | In scope | Guid value type |
| `SDL_locale.h` | `locale` | In scope | Locale values and preference list |
| `SDL_power.h` | `power` | In scope | Power state value and query |
| `SDL_cpuinfo.h` | `cpuinfo` | In scope | CPU feature queries and constants |
| `SDL_system.h` | `system` | In scope | Platform-gated functions isolated at the boundary |
| `SDL_misc.h` | `system` | In scope | Open URL and platform-neutral helpers |
| `SDL_messagebox.h` | `messagebox` | In scope | Synchronous typed message boxes returning the selected button id |
| `SDL_dialog.h` | `dialog` | In scope | File and folder dialogs using `SDL_DialogFileCallback` |
| `SDL_tray.h` | `tray` | In scope | Tray, menu, entry owners and callbacks |
| `SDL_clipboard.h` | `clipboard` | In scope | Text and binary clipboard data callbacks |
| `SDL_rect.h` | `sak::geometry` | Mapped | See substitution assessment |
| `SDL_stdinc.h` | boundary | Boundary | See substitution assessment |
| `SDL_vulkan.h` | `window` interop | Boundary | Surface creation, presentation support, and instance extensions (optional header outside `SDL.h`) |
| `SDL_metal.h` | `window` interop | Boundary | Metal view creation, destruction, and layer access |
| `SDL_opengl.h` | external header | Exclude | Encapsulates system OpenGL headers; `SDL_GL_*` lives in `SDL_video.h` |
| `SDL_opengl_glext.h` | external header | Exclude | Encapsulates OpenGL extension headers |
| `SDL_opengles.h` | external header | Exclude | Encapsulates OpenGL ES headers |
| `SDL_opengles2.h` | external header | Exclude | Encapsulates OpenGL ES 2 headers |
| `SDL_opengles2_gl2.h` | external header | Exclude | Encapsulates OpenGL ES 2 core definitions |
| `SDL_opengles2_gl2ext.h` | external header | Exclude | Encapsulates OpenGL ES 2 extensions |
| `SDL_opengles2_gl2platform.h` | external header | Exclude | Platform macros for OpenGL ES 2 |
| `SDL_opengles2_khrplatform.h` | external header | Exclude | Khronos platform macros |
| `SDL_egl.h` | external header | Exclude | Encapsulates system EGL headers; `SDL_EGL_*` lives in `SDL_video.h` |
| `SDL_oldnames.h` | none | Exclude | Renamed aliases |
| `SDL_main.h` | none | Exclude | Application entry protocol; `sak::sdl3::core` owns the loop |
| `SDL_main_impl.h` | none | Exclude | Entry implementation |
| `SDL_bits.h` | none | Exclude | See substitution assessment |
| `SDL_endian.h` | none | Exclude | See substitution assessment |
| `SDL_intrin.h` | none | Exclude | Compiler intrinsics |
| `SDL_begin_code.h` | none | Exclude | Build boilerplate |
| `SDL_close_code.h` | none | Exclude | Build boilerplate |
| `SDL_platform.h` | none | Exclude | Build-time platform macros |
| `SDL_platform_defines.h` | none | Exclude | Build-time platform macros |
| `SDL_revision.h` | none | Exclude | Build revision metadata |
| `SDL_dlopennote.h` | none | Exclude | Linker annotation macros |
| `SDL_copying.h` | none | Exclude | License header text |
| `SDL_test.h` | none | Exclude | SDL test framework |
| `SDL_test_assert.h` | none | Exclude | SDL test framework |
| `SDL_test_common.h` | none | Exclude | SDL test framework |
| `SDL_test_compare.h` | none | Exclude | SDL test framework |
| `SDL_test_crc32.h` | none | Exclude | SDL test framework |
| `SDL_test_font.h` | none | Exclude | SDL test framework |
| `SDL_test_fuzzer.h` | none | Exclude | SDL test framework |
| `SDL_test_harness.h` | none | Exclude | SDL test framework |
| `SDL_test_log.h` | none | Exclude | SDL test framework |
| `SDL_test_md5.h` | none | Exclude | SDL test framework |
| `SDL_test_memory.h` | none | Exclude | SDL test framework |
