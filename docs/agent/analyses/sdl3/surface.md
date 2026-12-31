# Surface (SDL3)

Subject markdown for the `sak::sdl3::surface` object.

- Source object: `include/sak/sdl3/surface.hpp`.
- Source of truth: `SDL_surface.h`.
- Prefix `SDL_` is declared here and omitted from the function names below.
- `SDL_ScaleMode` is grouped under [Blend Modes](blend-modes.md).

## Flags and flip mode

- `SDL_SurfaceFlags` (prefix `SDL_SURFACE_`):
  - `PREALLOCATED`: uses caller-owned pixel memory.
  - `LOCK_NEEDED`: requires locking before pixel access.
  - `LOCKED`
  - `SIMD_ALIGNED`
- `SDL_MUSTLOCK(surface)`: evaluates lock requirement from flags.
- `SDL_FlipMode` (prefix `SDL_FLIP_`):
  - `NONE`
  - `HORIZONTAL`
  - `VERTICAL`
  - `HORIZONTAL_AND_VERTICAL`: combined horizontal and vertical flip.

## Lifecycle and IO

- `CreateSurface(int width, int height, SDL_PixelFormat format) -> SDL_Surface *`
- `CreateSurfaceFrom(int width, int height, SDL_PixelFormat format, void *pixels, int pitch) -> SDL_Surface *`: caller retains ownership of `pixels`.
- `DestroySurface(SDL_Surface *surface) -> void`
- `DuplicateSurface(SDL_Surface *surface) -> SDL_Surface *`
- `LoadSurface(const char *file) -> SDL_Surface *`
- `LoadSurface_IO(SDL_IOStream *src, bool closeio) -> SDL_Surface *`
- `LoadBMP(const char *file) -> SDL_Surface *`
- `LoadBMP_IO(SDL_IOStream *src, bool closeio) -> SDL_Surface *`
- `SaveBMP(SDL_Surface *surface, const char *file) -> bool`
- `SaveBMP_IO(SDL_Surface *surface, SDL_IOStream *dst, bool closeio) -> bool`
- `LoadPNG(const char *file) -> SDL_Surface *`
- `LoadPNG_IO(SDL_IOStream *src, bool closeio) -> SDL_Surface *`
- `SavePNG(SDL_Surface *surface, const char *file) -> bool`
- `SavePNG_IO(SDL_Surface *surface, SDL_IOStream *dst, bool closeio) -> bool`

## Metadata and locking

- `GetSurfaceProperties(SDL_Surface *surface) -> SDL_PropertiesID`: borrowed property group.
- `GetSurfaceColorspace(SDL_Surface *surface) -> SDL_Colorspace`
- `SetSurfaceColorspace(SDL_Surface *surface, SDL_Colorspace colorspace) -> bool`
- `CreateSurfacePalette(SDL_Surface *surface) -> SDL_Palette *`: owned by the surface; returned handle is borrowed.
- `GetSurfacePalette(SDL_Surface *surface) -> SDL_Palette *`: borrowed handle.
- `SetSurfacePalette(SDL_Surface *surface, SDL_Palette *palette) -> bool`
- `LockSurface(SDL_Surface *surface) -> bool`: scoped via `lock_guard`.
- `UnlockSurface(SDL_Surface *surface) -> void`

## Alternate images

- `AddSurfaceAlternateImage(SDL_Surface *surface, SDL_Surface *image) -> bool`
- `SurfaceHasAlternateImages(SDL_Surface *surface) -> bool`
- `GetSurfaceImages(SDL_Surface *surface, int *count) -> SDL_Surface **`: heap pointer array freed with `SDL_free()`; elements are borrowed.
- `RemoveSurfaceAlternateImages(SDL_Surface *surface) -> void`

## Rendering attributes

- `SetSurfaceRLE(SDL_Surface *surface, bool enabled) -> bool`
- `SurfaceHasRLE(SDL_Surface *surface) -> bool`
- `SetSurfaceColorKey(SDL_Surface *surface, bool enabled, Uint32 key) -> bool`
- `SurfaceHasColorKey(SDL_Surface *surface) -> bool`
- `GetSurfaceColorKey(SDL_Surface *surface, Uint32 *key) -> bool`
- `SetSurfaceColorMod(SDL_Surface *surface, Uint8 r, Uint8 g, Uint8 b) -> bool`
- `GetSurfaceColorMod(SDL_Surface *surface, Uint8 *r, Uint8 *g, Uint8 *b) -> bool`
- `SetSurfaceAlphaMod(SDL_Surface *surface, Uint8 alpha) -> bool`
- `GetSurfaceAlphaMod(SDL_Surface *surface, Uint8 *alpha) -> bool`
- `SetSurfaceBlendMode(SDL_Surface *surface, SDL_BlendMode blendMode) -> bool`
- `GetSurfaceBlendMode(SDL_Surface *surface, SDL_BlendMode *blendMode) -> bool`
- `SetSurfaceClipRect(SDL_Surface *surface, const SDL_Rect *rect) -> bool`: returns whether the clip rectangle intersects the surface.
- `GetSurfaceClipRect(SDL_Surface *surface, SDL_Rect *rect) -> bool`

## Transforms and conversion

- `FlipSurface(SDL_Surface *surface, SDL_FlipMode flip) -> bool`
- `RotateSurface(SDL_Surface *surface, float angle) -> SDL_Surface *`: returns a clockwise-rotated copy.
- `ScaleSurface(SDL_Surface *surface, int width, int height, SDL_ScaleMode scaleMode) -> SDL_Surface *`
- `ConvertSurface(SDL_Surface *surface, SDL_PixelFormat format) -> SDL_Surface *`
- `ConvertSurfaceAndColorspace(SDL_Surface *surface, SDL_PixelFormat format, SDL_Palette *palette, SDL_Colorspace colorspace, SDL_PropertiesID props) -> SDL_Surface *`
- `ConvertPixels(int width, int height, SDL_PixelFormat src_format, const void *src, int src_pitch, SDL_PixelFormat dst_format, void *dst, int dst_pitch) -> bool`
- `ConvertPixelsAndColorspace(int width, int height, SDL_PixelFormat src_format, SDL_Colorspace src_colorspace, SDL_PropertiesID src_properties, const void *src, int src_pitch, SDL_PixelFormat dst_format, SDL_Colorspace dst_colorspace, SDL_PropertiesID dst_properties, void *dst, int dst_pitch) -> bool`
- `PremultiplyAlpha(int width, int height, SDL_PixelFormat src_format, const void *src, int src_pitch, SDL_PixelFormat dst_format, void *dst, int dst_pitch, bool linear) -> bool`
- `PremultiplySurfaceAlpha(SDL_Surface *surface, bool linear) -> bool`

## Drawing and blitting

- `ClearSurface(SDL_Surface *surface, float r, float g, float b, float a) -> bool`
- `FillSurfaceRect(SDL_Surface *dst, const SDL_Rect *rect, Uint32 color) -> bool`
- `FillSurfaceRects(SDL_Surface *dst, const SDL_Rect *rects, int count, Uint32 color) -> bool`
- `BlitSurface(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect) -> bool`
- `BlitSurfaceUnchecked(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect) -> bool`
- `BlitSurfaceScaled(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect, SDL_ScaleMode scaleMode) -> bool`
- `BlitSurfaceUncheckedScaled(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect, SDL_ScaleMode scaleMode) -> bool`
- `StretchSurface(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect, SDL_ScaleMode scaleMode) -> bool`
- `BlitSurfaceTiled(SDL_Surface *src, const SDL_Rect *srcrect, SDL_Surface *dst, const SDL_Rect *dstrect) -> bool`
- `BlitSurfaceTiledWithScale(SDL_Surface *src, const SDL_Rect *srcrect, float scale, SDL_ScaleMode scaleMode, SDL_Surface *dst, const SDL_Rect *dstrect) -> bool`
- `BlitSurface9Grid(SDL_Surface *src, const SDL_Rect *srcrect, int left_width, int right_width, int top_height, int bottom_height, float scale, SDL_ScaleMode scaleMode, SDL_Surface *dst, const SDL_Rect *dstrect) -> bool`

## Pixel access

- `MapSurfaceRGB(SDL_Surface *surface, Uint8 r, Uint8 g, Uint8 b) -> Uint32`
- `MapSurfaceRGBA(SDL_Surface *surface, Uint8 r, Uint8 g, Uint8 b, Uint8 a) -> Uint32`
- `ReadSurfacePixel(SDL_Surface *surface, int x, int y, Uint8 *r, Uint8 *g, Uint8 *b, Uint8 *a) -> bool`
- `ReadSurfacePixelFloat(SDL_Surface *surface, int x, int y, float *r, float *g, float *b, float *a) -> bool`
- `WriteSurfacePixel(SDL_Surface *surface, int x, int y, Uint8 r, Uint8 g, Uint8 b, Uint8 a) -> bool`
- `WriteSurfacePixelFloat(SDL_Surface *surface, int x, int y, float r, float g, float b, float a) -> bool`
