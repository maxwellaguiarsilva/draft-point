# Renderer (SDL3)

Subject markdown for `include/sak/sdl3/renderer.hpp`.

- Source object: `include/sak/sdl3/renderer.hpp`.
- Source of truth: renderer and GPU render state sections of `SDL_render.h`, plus render events from `SDL_events.h`.
- Prefix `SDL_` is declared here and omitted from the function names below; opaque or typed `SDL_*` names keep their prefix.

## Driver discovery

- `GetNumRenderDrivers`
- `GetRenderDriver`

## Lifetime and ownership

- `CreateRenderer`
- `CreateSoftwareRenderer`
- `CreateRendererWithProperties`
- `CreateGPURenderer`
- `CreateWindowAndRenderer`
- `GetRenderer`
- `GetRendererFromTexture`
- `DestroyRenderer`

## Queries and properties

- `GetRendererName`
- `GetRenderWindow`
- `GetGPURendererDevice`
- `GetRendererProperties`
- `GetRenderOutputSize`
- `GetCurrentRenderOutputSize`
- `GetRenderSafeArea`

## Target, presentation, and coordinates

- `GetRenderTarget`
- `SetRenderTarget`
- `GetRenderLogicalPresentation`
- `SetRenderLogicalPresentation`
- `GetRenderLogicalPresentationRect`
- `RenderCoordinatesFromWindow`
- `RenderCoordinatesToWindow`
- `ConvertEventToRenderCoordinates`

## Viewport, clip, scale, and state

- `GetRenderViewport`
- `SetRenderViewport`
- `RenderViewportSet`
- `GetRenderClipRect`
- `SetRenderClipRect`
- `RenderClipEnabled`
- `GetRenderScale`
- `SetRenderScale`
- `GetRenderDrawColor`
- `SetRenderDrawColor`
- `GetRenderDrawColorFloat`
- `SetRenderDrawColorFloat`
- `GetRenderColorScale`
- `SetRenderColorScale`
- `GetRenderDrawBlendMode`
- `SetRenderDrawBlendMode`
- `GetRenderTextureAddressMode`
- `SetRenderTextureAddressMode`
- `GetDefaultTextureScaleMode`
- `SetDefaultTextureScaleMode`
- `GetRenderVSync`
- `SetRenderVSync`

## Drawing, textures, geometry, and readback

- `RenderClear`
- `RenderPresent`
- `FlushRenderer`
- `RenderPoint`
- `RenderPoints`
- `RenderLine`
- `RenderLines`
- `RenderRect`
- `RenderRects`
- `RenderFillRect`
- `RenderFillRects`
- `RenderTexture`
- `RenderTextureRotated`
- `RenderTextureAffine`
- `RenderTextureTiled`
- `RenderTexture9Grid`
- `RenderTexture9GridTiled`
- `RenderGeometry`
- `RenderGeometryRaw`
- `RenderReadPixels`: returns owned `SDL_Surface *`.
- `RenderDebugText`
- `RenderDebugTextFormat`

## GPU render state and interop

- `CreateGPURenderState`
- `SetGPURenderStateFragmentUniforms`
- `SetGPURenderState`
- `DestroyGPURenderState`
- `GetRenderMetalLayer`
- `GetRenderMetalCommandEncoder`
- `AddVulkanRenderSemaphores`

## Render events

- Routed by `core::poll` to `window::listener` when `windowID` resolves, otherwise to `core::listener`:
  - `RENDER_TARGETS_RESET`
  - `RENDER_DEVICE_RESET`
  - `RENDER_DEVICE_LOST`

## Constants and property keys

- Constants:
  - `DEBUG_TEXT_FONT_CHARACTER_SIZE`
  - `GPU_RENDERER`
  - `SOFTWARE_RENDERER`
  - `RENDERER_VSYNC_DISABLED`
  - `RENDERER_VSYNC_ADAPTIVE`
- Prefix `SDL_PROP_RENDERER_CREATE_`:
  - `NAME_STRING`
  - `WINDOW_POINTER`
  - `SURFACE_POINTER`
  - `OUTPUT_COLORSPACE_NUMBER`
  - `PRESENT_VSYNC_NUMBER`
  - `GPU_DEVICE_POINTER`
  - `GPU_SHADERS_SPIRV_BOOLEAN`
  - `GPU_SHADERS_DXIL_BOOLEAN`
  - `GPU_SHADERS_MSL_BOOLEAN`
  - `VULKAN_INSTANCE_POINTER`
  - `VULKAN_SURFACE_NUMBER`
  - `VULKAN_PHYSICAL_DEVICE_POINTER`
  - `VULKAN_DEVICE_POINTER`
  - `VULKAN_GRAPHICS_QUEUE_FAMILY_INDEX_NUMBER`
  - `VULKAN_PRESENT_QUEUE_FAMILY_INDEX_NUMBER`
- Prefix `SDL_PROP_RENDERER_`:
  - `NAME_STRING`
  - `WINDOW_POINTER`
  - `SURFACE_POINTER`
  - `VSYNC_NUMBER`
  - `MAX_TEXTURE_SIZE_NUMBER`
  - `TEXTURE_FORMATS_POINTER`
  - `TEXTURE_WRAPPING_BOOLEAN`
  - `OUTPUT_COLORSPACE_NUMBER`
  - `HDR_ENABLED_BOOLEAN`
  - `SDR_WHITE_POINT_FLOAT`
  - `HDR_HEADROOM_FLOAT`
  - `D3D9_DEVICE_POINTER`
  - `D3D11_DEVICE_POINTER`
  - `D3D11_SWAPCHAIN_POINTER`
  - `D3D12_DEVICE_POINTER`
  - `D3D12_SWAPCHAIN_POINTER`
  - `D3D12_COMMAND_QUEUE_POINTER`
  - `VULKAN_INSTANCE_POINTER`
  - `VULKAN_SURFACE_NUMBER`
  - `VULKAN_PHYSICAL_DEVICE_POINTER`
  - `VULKAN_DEVICE_POINTER`
  - `VULKAN_GRAPHICS_QUEUE_FAMILY_INDEX_NUMBER`
  - `VULKAN_PRESENT_QUEUE_FAMILY_INDEX_NUMBER`
  - `VULKAN_SWAPCHAIN_IMAGE_COUNT_NUMBER`
  - `GPU_DEVICE_POINTER`
