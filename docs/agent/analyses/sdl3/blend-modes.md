# Blend Modes (SDL3)

Subject markdown for `include/sak/sdl3/blend_modes.hpp`.

- Source object: `include/sak/sdl3/blend_modes.hpp`.
- Source of truth: `SDL_blendmode.h` and `SDL_ScaleMode` from `SDL_surface.h`.
- Prefix `SDL_` is declared here and omitted from the function name below.

## Blend mode domain

- `SDL_BlendMode` (prefix `SDL_BLENDMODE_`):
  - `NONE`
  - `BLEND`: standard alpha blending.
  - `BLEND_PREMULTIPLIED`
  - `ADD`: additive blending.
  - `ADD_PREMULTIPLIED`
  - `MOD`: color modulation.
  - `MUL`: color multiplication.
  - `INVALID`

## Blend operations

- `SDL_BlendOperation` enum (prefix `SDL_BLENDOPERATION_`):
  - `ADD`
  - `SUBTRACT`: `src - dst`.
  - `REV_SUBTRACT`: `dst - src`.
  - `MINIMUM`
  - `MAXIMUM`

## Blend factors

- `SDL_BlendFactor` enum (prefix `SDL_BLENDFACTOR_`):
  - `ZERO`
  - `ONE`
  - `SRC_COLOR`
  - `ONE_MINUS_SRC_COLOR`
  - `SRC_ALPHA`
  - `ONE_MINUS_SRC_ALPHA`
  - `DST_COLOR`
  - `ONE_MINUS_DST_COLOR`
  - `DST_ALPHA`
  - `ONE_MINUS_DST_ALPHA`

## Scale mode domain

- `SDL_ScaleMode` enum (prefix `SDL_SCALEMODE_`):
  - `INVALID`
  - `NEAREST`
  - `LINEAR`
  - `PIXELART`: available since SDL 3.4.0.

## Composition

- `ComposeCustomBlendMode(SDL_BlendFactor srcColorFactor, SDL_BlendFactor dstColorFactor, SDL_BlendOperation colorOperation, SDL_BlendFactor srcAlphaFactor, SDL_BlendFactor dstAlphaFactor, SDL_BlendOperation alphaOperation) -> SDL_BlendMode`: backend support varies by renderer.
