# Video (SDL3)

Subject markdown for `include/sak/sdl3/video.hpp`.

- Source object: `include/sak/sdl3/video.hpp`.
- Source of truth: global video section of `SDL_video.h`.
- Prefix `SDL_` is declared here and omitted from the function names below.

## System theme domain

- `SDL_SystemTheme` enum (prefix `SDL_SYSTEM_THEME_`):
  - `UNKNOWN`
  - `LIGHT`
  - `DARK`

## Video drivers

- `GetNumVideoDrivers(void) -> int`: safe to call before video initialization.
- `GetVideoDriver(int index) -> const char *`: returns a built-in driver name in probe order.
- `GetCurrentVideoDriver(void) -> const char *`: returns active driver name or `NULL` when video is uninitialized.

## Screensaver and theme

- `ScreenSaverEnabled(void) -> bool`
- `EnableScreenSaver(void) -> bool`
- `DisableScreenSaver(void) -> bool`
- `GetSystemTheme(void) -> SDL_SystemTheme`

## Global video properties

- `SDL_PROP_GLOBAL_VIDEO_WAYLAND_WL_DISPLAY_POINTER`: shared Wayland display handle exposed on global properties.
