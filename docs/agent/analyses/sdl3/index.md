# SDL3

## Objective

- Gather information that will help build a RAII, object-oriented C++ library for SDL3, following the resources and patterns of the `sak` library.
- The resulting API lives under the `sak/sdl3` hierarchy (`include/sak/sdl3/`).
- Each SDL3 object is analyzed in its own subject markdown; this index points to them.

## Strategy

The strategy for analyzing and handling this problem is defined 100% by the owner, minutely, through specific instructions passed along the way.

## Markdown documentation rules

Rules for documenting an SDL3 API in its subject markdown:

1. Group symbols by **semantic grouping identified during the API analysis**.
2. Represent the hierarchy with bullet levels.
3. Do not include internal values or representations (e.g. numeric or hexadecimal codes).
4. Declare a common name/prefix once in an upper level and, in the following levels, use only the remaining component, without repeating the full name.
5. Do not add a description that merely paraphrases the symbol's name; include a description only when it adds a fact or value beyond the name itself. Interpreted aggressively: strip every reworking that adds no fact beyond the name, keeping only pure added facts.
6. Do not use inline lists; always one item per line (each item its own list bullet or tree node). Interpreted literally: every multi-symbol inline group is split, each member on its own bullet — this covers region/enum member enumerations, long property lists, and parameter sets alike.

## Nodes

- [Scope](scope.md): inclusion criteria, standard/`sak` substitution decisions, and complete header classification.
- [Architecture](architecture.md): SDL3-specific mapping conventions, event categories, and target hierarchy.
- [Plan](plan.md): dependency-ordered execution waves and per-subject verification.
- [Tooling](tooling.md): proposed `sdl3-tag` inventory and tagging pipeline.
- [Properties](properties.md): RAII wrapper and typed accessors for SDL3 property groups.
- [Hints](hints.md): typed hint accessors and RAII watcher callbacks.
- [Blend Modes](blend-modes.md): scoped blend mode, operation, factor, and scale mode domains.
- [Pixels](pixels.md): pixel format, colorspace, value types, and RAII palette wrapper.
- [Surface](surface.md): RAII surface wrapper, scoped lock guard, blitting, and pixel conversion.
- [Texture](texture.md): RAII texture wrapper, scoped pixel/surface lock guards, shared rendering enums, and vertex aggregate.
- [Renderer](renderer.md): RAII 2D renderer, GPU render state, drawing operations, interop boundary, and render event routing.
- [Video](video.md): video driver enumeration, screensaver control, and system theme query.
- [Core](core.md): RAII wrapper for the SDL3 core lifecycle, runtime version, metadata, and event routing.
- [Display](display.md) — RAII wrapper for an SDL3 display.
- [Window](window.md) — RAII wrapper for an SDL3 window.
- [OpenGL Context](opengl-context.md) — RAII wrapper for an SDL3 OpenGL context.
- [OpenGL Attributes](opengl-attributes.md) — typed value domains for `SDL_GLAttr` set on a context.
- [Events](events.md) — event dispatcher architecture and loop integration.
