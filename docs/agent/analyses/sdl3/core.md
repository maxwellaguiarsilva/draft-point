# Core (SDL3)

Subject markdown for the `sak::sdl3::core` object.

- Source object: `include/sak/sdl3/core.hpp`.
- Source of truth: `SDL_init.h`, `SDL_version.h`, and system lifecycle events from `SDL_events.h`.
- Prefix `SDL_` is declared here and omitted from the function names below; opaque or typed `SDL_*` names keep their prefix.

## Flags and result types

- `SDL_InitFlags` (prefix `SDL_INIT_`):
  - `AUDIO`
  - `VIDEO`: implies `EVENTS`.
  - `JOYSTICK`: implies `EVENTS`.
  - `HAPTIC`
  - `GAMEPAD`: implies `JOYSTICK`.
  - `EVENTS`
  - `SENSOR`: implies `EVENTS`.
  - `CAMERA`: implies `EVENTS`.
- `SDL_AppResult` enum (prefix `SDL_APP_`):
  - `CONTINUE`
  - `SUCCESS`
  - `FAILURE`

## Lifecycle and subsystems

- `Init(SDL_InitFlags flags) -> bool`: initializes requested subsystems and arms global shutdown.
- `InitSubSystem(SDL_InitFlags flags) -> bool`: reference-counts additional subsystems.
- `QuitSubSystem(SDL_InitFlags flags) -> void`
- `WasInit(SDL_InitFlags flags) -> SDL_InitFlags`: returns active subsystem mask matching `flags`, or all active subsystems when `flags` is empty.
- `Quit(void) -> void`: releases every initialized subsystem.

## Main thread

- `IsMainThread(void) -> bool`
- `RunOnMainThread(SDL_MainThreadCallback callback, void *userdata, bool wait_complete) -> bool`: executes immediately when called on the main thread, otherwise queues execution during event processing.
- `SDL_MainThreadCallback`: invoked with the supplied userdata pointer.

## App metadata

- `SetAppMetadata(const char *appname, const char *appversion, const char *appidentifier) -> bool`: sets the three core metadata properties at once.
- `SetAppMetadataProperty(const char *name, const char *value) -> bool`
- `GetAppMetadataProperty(const char *name) -> const char *`
- Metadata property keys (prefix `SDL_PROP_APP_METADATA_`):
  - `NAME_STRING`
  - `VERSION_STRING`
  - `IDENTIFIER_STRING`
  - `CREATOR_STRING`
  - `COPYRIGHT_STRING`
  - `URL_STRING`
  - `TYPE_STRING`

## Runtime version

- `GetVersion(void) -> int`: returns the linked library version, packed for extraction with `VERSIONNUM_MAJOR`, `VERSIONNUM_MINOR`, and `VERSIONNUM_MICRO`.
- `GetRevision(void) -> const char *`: returns the linked library revision identifier.

## System lifecycle and global events

- Dispatched through `events::watch` (immediate handling required by SDL):
  - `TERMINATING`
  - `LOW_MEMORY`
  - `WILL_ENTER_BACKGROUND`
  - `DID_ENTER_BACKGROUND`
  - `WILL_ENTER_FOREGROUND`
  - `DID_ENTER_FOREGROUND`
- Dispatched during `poll()`:
  - `QUIT`
  - `LOCALE_CHANGED`
  - `SYSTEM_THEME_CHANGED`
  - Display events (`DISPLAY_FIRST` through `DISPLAY_LAST`)
  - Window, keyboard, and window-scoped drop events routed via `window::owner_property_key`
  - Windowless drop events routed to `core::listener::drop`
  - Render events (`RENDER_TARGETS_RESET`, `RENDER_DEVICE_RESET`, `RENDER_DEVICE_LOST`) routed to `window::listener` when `windowID` resolves, otherwise to `core::listener`
  - Custom range routers registered through `core::add_router`
