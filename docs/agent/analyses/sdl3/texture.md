# Texture (SDL3)

Subject markdown for `include/sak/sdl3/texture.hpp`.

- Source object: `include/sak/sdl3/texture.hpp`.
- Source of truth: texture and shared rendering enum sections of `SDL_render.h`.
- Prefix `SDL_` is declared here and omitted from the function names below; opaque or typed `SDL_*` names keep their prefix.

## Shared value domains

- `SDL_TextureAccess` enum (prefix `SDL_TEXTUREACCESS_`):
  - `STATIC`
  - `STREAMING`
  - `TARGET`
- `SDL_TextureAddressMode` enum (prefix `SDL_TEXTURE_ADDRESS_`):
  - `INVALID`
  - `AUTO`
  - `CLAMP`
  - `WRAP`
- `SDL_RendererLogicalPresentation` enum (prefix `SDL_LOGICAL_PRESENTATION_`):
  - `DISABLED`
  - `STRETCH`
  - `LETTERBOX`
  - `OVERSCAN`
  - `INTEGER_SCALE`

## Vertex aggregate

- `SDL_Vertex`:
  - `position` (`SDL_FPoint`)
  - `color` (`SDL_FColor`)
  - `tex_coord` (`SDL_FPoint`)

## Lifetime and ownership

- `CreateTexture`
- `CreateTextureFromSurface`
- `CreateTextureWithProperties`
- `DestroyTexture`
- `GetRendererFromTexture`: returns non-owning `SDL_Renderer *`.

## Properties and geometry

- `GetTextureProperties`
- `GetTextureSize`
- `GetTexturePalette`
- `SetTexturePalette`

## Color, alpha, blend, and scale modulation

- `GetTextureColorMod`
- `SetTextureColorMod`
- `GetTextureColorModFloat`
- `SetTextureColorModFloat`
- `GetTextureAlphaMod`
- `SetTextureAlphaMod`
- `GetTextureAlphaModFloat`
- `SetTextureAlphaModFloat`
- `GetTextureBlendMode`
- `SetTextureBlendMode`
- `GetTextureScaleMode`
- `SetTextureScaleMode`

## Pixel transfer and scoped locking

- `UpdateTexture`
- `UpdateYUVTexture`
- `UpdateNVTexture`
- `LockTexture`: write-only pixel access guarded by `texture::lock_guard`.
- `LockTextureToSurface`: borrowed `SDL_Surface *` guarded by `texture::surface_lock_guard`.
- `UnlockTexture`

## Property keys

- Prefix `SDL_PROP_TEXTURE_CREATE_`:
  - `COLORSPACE_NUMBER`
  - `FORMAT_NUMBER`
  - `ACCESS_NUMBER`
  - `WIDTH_NUMBER`
  - `HEIGHT_NUMBER`
  - `PALETTE_POINTER`
  - `SDR_WHITE_POINT_FLOAT`
  - `HDR_HEADROOM_FLOAT`
  - `D3D11_TEXTURE_POINTER`
  - `D3D11_TEXTURE_U_POINTER`
  - `D3D11_TEXTURE_V_POINTER`
  - `D3D12_TEXTURE_POINTER`
  - `D3D12_TEXTURE_U_POINTER`
  - `D3D12_TEXTURE_V_POINTER`
  - `METAL_PIXELBUFFER_POINTER`
  - `OPENGL_TEXTURE_NUMBER`
  - `OPENGL_TEXTURE_UV_NUMBER`
  - `OPENGL_TEXTURE_U_NUMBER`
  - `OPENGL_TEXTURE_V_NUMBER`
  - `OPENGLES2_TEXTURE_NUMBER`
  - `OPENGLES2_TEXTURE_UV_NUMBER`
  - `OPENGLES2_TEXTURE_U_NUMBER`
  - `OPENGLES2_TEXTURE_V_NUMBER`
  - `VULKAN_TEXTURE_NUMBER`
  - `VULKAN_LAYOUT_NUMBER`
  - `GPU_TEXTURE_POINTER`
  - `GPU_TEXTURE_UV_POINTER`
  - `GPU_TEXTURE_U_POINTER`
  - `GPU_TEXTURE_V_POINTER`
- Prefix `SDL_PROP_TEXTURE_`:
  - `COLORSPACE_NUMBER`
  - `FORMAT_NUMBER`
  - `ACCESS_NUMBER`
  - `WIDTH_NUMBER`
  - `HEIGHT_NUMBER`
  - `SDR_WHITE_POINT_FLOAT`
  - `HDR_HEADROOM_FLOAT`
  - `D3D11_TEXTURE_POINTER`
  - `D3D11_TEXTURE_U_POINTER`
  - `D3D11_TEXTURE_V_POINTER`
  - `D3D12_TEXTURE_POINTER`
  - `D3D12_TEXTURE_U_POINTER`
  - `D3D12_TEXTURE_V_POINTER`
  - `OPENGL_TEXTURE_NUMBER`
  - `OPENGL_TEXTURE_UV_NUMBER`
  - `OPENGL_TEXTURE_U_NUMBER`
  - `OPENGL_TEXTURE_V_NUMBER`
  - `OPENGL_TEXTURE_TARGET_NUMBER`
  - `OPENGL_TEX_W_FLOAT`
  - `OPENGL_TEX_H_FLOAT`
  - `OPENGLES2_TEXTURE_NUMBER`
  - `OPENGLES2_TEXTURE_UV_NUMBER`
  - `OPENGLES2_TEXTURE_U_NUMBER`
  - `OPENGLES2_TEXTURE_V_NUMBER`
  - `OPENGLES2_TEXTURE_TARGET_NUMBER`
  - `VULKAN_TEXTURE_NUMBER`
  - `GPU_TEXTURE_POINTER`
  - `GPU_TEXTURE_UV_POINTER`
  - `GPU_TEXTURE_U_POINTER`
  - `GPU_TEXTURE_V_POINTER`
