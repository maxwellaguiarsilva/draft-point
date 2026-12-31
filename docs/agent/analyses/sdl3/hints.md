# Hints (SDL3)

Subject markdown for the `sak::sdl3::hints` object.

- Source object: `include/sak/sdl3/hints.hpp`.
- Source of truth: `SDL_hints.h`.
- Prefix `SDL_` is declared here and omitted from the function names below; raw `SDL_HINT_*` string constants remain at the boundary for per-domain typed access.

## Priority domain

- `SDL_HintPriority` enum (prefix `SDL_HINT_`):
  - `DEFAULT`
  - `NORMAL`
  - `OVERRIDE`: matches environment variable precedence.

## Reading and writing

- `SetHint(const char *name, const char *value) -> bool`: writes at `NORMAL` priority; blocked by existing `OVERRIDE` hints or environment variables.
- `SetHintWithPriority(const char *name, const char *value, SDL_HintPriority priority) -> bool`: replaces existing hints at equal or lower priority.
- `GetHint(const char *name) -> const char *`: returns `NULL` when unset.
- `GetHintBoolean(const char *name, bool default_value) -> bool`
- `ResetHint(const char *name) -> bool`: restores environment variable value or unsets.
- `ResetHints(void) -> void`: resets every hint and fires registered callbacks.

## Change notifications

- `SDL_HintCallback`: called immediately upon registration with both `oldValue` and `newValue` set to the current value, then on each change while the hint subsystem lock is held.
- `AddHintCallback(const char *name, SDL_HintCallback callback, void *userdata) -> bool`
- `RemoveHintCallback(const char *name, SDL_HintCallback callback, void *userdata) -> void`
