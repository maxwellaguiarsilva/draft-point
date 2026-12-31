# Properties (SDL3)

Subject markdown for the `sak::sdl3::properties` object.

- Source object: `include/sak/sdl3/properties.hpp`.
- Source of truth: `SDL_properties.h`.
- Prefix `SDL_` is declared here and omitted from the function names below; opaque or typed `SDL_*` names keep their prefix.

## Handle and value types

- `SDL_PropertiesID`: numeric identifier for a property group; the reserved invalid value indicates failure or absence.
- `SDL_PropertyType` enum (prefix `SDL_PROPERTY_TYPE_`):
  - `INVALID`: returned when the property is unset.
  - `POINTER`
  - `STRING`
  - `NUMBER`: signed 64-bit integer.
  - `FLOAT`
  - `BOOLEAN`
- `SDL_PROP_NAME_STRING`: standard generic property key for human-readable labels.

## Lifecycle and ownership

- `GetGlobalProperties(void) -> SDL_PropertiesID`: shared global group; borrowed without owner destruction.
- `CreateProperties(void) -> SDL_PropertiesID`: newly owned group; automatically destroyed on `SDL_Quit()`.
- `DestroyProperties(SDL_PropertiesID props) -> void`: invokes cleanup callbacks on deleted pointer properties; requires the group to be unlocked.
- `CopyProperties(SDL_PropertiesID src, SDL_PropertiesID dst) -> bool`: skips properties registered with a cleanup callback and overwrites matching keys on `dst`.

## Synchronization

- `LockProperties(SDL_PropertiesID props) -> bool`: acquires group mutex for atomic multi-property access.
- `UnlockProperties(SDL_PropertiesID props) -> void`

## Queries

- `HasProperty(SDL_PropertiesID props, const char *name) -> bool`
- `GetPropertyType(SDL_PropertiesID props, const char *name) -> SDL_PropertyType`
- `ClearProperty(SDL_PropertiesID props, const char *name) -> bool`

## Typed accessors

- Pointer:
  - `GetPointerProperty(SDL_PropertiesID props, const char *name, void *default_value) -> void *`
  - `SetPointerProperty(SDL_PropertiesID props, const char *name, void *value) -> bool`
  - `SetPointerPropertyWithCleanup(SDL_PropertiesID props, const char *name, void *value, SDL_CleanupPropertyCallback cleanup, void *userdata) -> bool`: calls `cleanup` on deletion or failure.
  - `SDL_CleanupPropertyCallback`: invoked with no locks held.
- String:
  - `GetStringProperty(SDL_PropertiesID props, const char *name, const char *default_value) -> const char *`
  - `SetStringProperty(SDL_PropertiesID props, const char *name, const char *value) -> bool`: copies the string; passing `NULL` deletes the property.
- Number:
  - `GetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 default_value) -> Sint64`
  - `SetNumberProperty(SDL_PropertiesID props, const char *name, Sint64 value) -> bool`
- Float:
  - `GetFloatProperty(SDL_PropertiesID props, const char *name, float default_value) -> float`
  - `SetFloatProperty(SDL_PropertiesID props, const char *name, float value) -> bool`
- Boolean:
  - `GetBooleanProperty(SDL_PropertiesID props, const char *name, bool default_value) -> bool`
  - `SetBooleanProperty(SDL_PropertiesID props, const char *name, bool value) -> bool`

## Enumeration

- `SDL_EnumeratePropertiesCallback`: invoked once per property while the group lock is held.
- `EnumerateProperties(SDL_PropertiesID props, SDL_EnumeratePropertiesCallback callback, void *userdata) -> bool`
