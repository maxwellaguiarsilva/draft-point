# sdl3-tag

Mini `uv` project that backs the `sdl3` analysis. It extracts the public SDL3 C API from `/usr/include/SDL3/` into a SQLite database (`sdl3_tag.db`) reusing the flat `object`/`tag`/`object_tag`/`operation`/`rule` schema from `opengl-tag`, plus `symbol_meta` and `function_signature` tables for documentation and signature facts.

## Usage

```sh
uv run sdl3-tag --reset                               # rebuild database from /usr/include/SDL3/
uv run sdl3-tag --summary                             # counts grouped by symbol kind
uv run sdl3-tag --count-by-tag                        # counts per tag
uv run sdl3-tag --tag in-scope-functions              # list in-scope functions
uv run sdl3-tag --header-functions SDL_properties.h   # inspect parsed function signatures
```
