# SDL3 Inventory Tooling

Proposed `sdl3-tag` pipeline for inventorying and tracking the SDL3 public C API, modeled on `docs/agent/analyses/opengl/opengl-tag/`.

## Objective

- Extract the public SDL3 API from `/usr/include/SDL3/` into a queryable SQLite database.
- Compute coverage and backlog reports from tag queries rather than storing scalar counts in markdown documents.
- Supply structured facts to inform subject markdowns and boundary generation.

## Pipeline Design

- Project location: `docs/agent/analyses/sdl3/sdl3-tag/` (managed with `uv`).
- Storage model: reuse the flat `tag`, `rule`, `operation` SQLite schema from `opengl-tag`.
- Extracted symbol kinds:
  - functions
  - constants and macros
  - typedefs and opaque handles
  - enumerations and enumerators
  - callback function-pointer types
  - structs and unions
- Extracted signature facts per function:
  - receiver handle (leading parameter or ownership target)
  - output parameters
  - pointer and length pairs
  - callback and user-data pairs
  - boolean or sentinel failure return
  - ownership direction (acquire, borrow, release)
- Extracted documentation facts per symbol:
  - `\since`
  - `\deprecated`
  - `\threadsafety`
  - platform preprocessor gates
- Atomic tagging dimensions:
  - source header
  - category root
  - target subject
  - receiver class
  - value domain or flag set
  - callback shape (listener, one-shot callback, queue-based)
  - ownership role (owner, borrowed, value)
  - deprecation state

## Code Generation Boundary

- Reuse `cpp_create_class`, `cpp_create_test`, `cpp_code_verifier`, `cpp_include_tree`, and `cpp_compile` from `project-mcp-tools`.
- Add targeted SDL3 generators only where repeated boundary shapes justify abstraction.
