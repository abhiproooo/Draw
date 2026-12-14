# Architecture (Phase 1)

```
shared/
├── engine/
│   ├── CanvasEngine.h/cpp   # surface + canvas rect, stroke overlay, pressure
│   ├── FrameStore.h/cpp     # sparse 64x64 tile store, dirty rects
│   ├── LayerCompositor      # Phase 3 (stub in spec)
│   ├── OnionSkinRenderer    # Phase 2 (stub)
│   └── ExportPipeline       # Phase 8 (stub)
├── brush/
│   ├── BrushPresets.h/cpp   # all 32 brushes as parameter sets
│   ├── DabGenerator.h/cpp   # dab masks + LRU cache (32)
│   └── TextureCache         # Phase 4
└── platform/ios|android     # Phase 1 Zen: native shells later
app/                         # React Native shell (later Phase 1 step)
prototype/                   # browser preview of brush behaviour
```

## Rendering target: Skia (C++)

- Raster fallback: `SkSurfaces::Raster(SkImageInfo::MakeN32Premul(w,h))`
- GPU: `SkSurfaces::RenderTarget(GrDirectContext, ...)` — one context shared.
- Until Skia is linked, `CanvasEngine` uses the built-in CPU RGBA tile store
  behind the same interface, so the project builds/tests everywhere (CI).

## Performance rules baked in from Phase 1

- **Sparse tiles**: tiles allocated only where content exists.
- **Dab cache**: keyed by (brush, radius, opacity, hardness, angle), LRU 32.
  Cache hit = plain copy, no mask regeneration.
- **Stroke overlay**: active stroke is drawn separately and only committed
  to the frame buffer at stroke end (`CanvasEngine::endStroke`).
- **Dirty rects**: tiles touched by a stroke are marked dirty; compositing
  only re-does those.
- Inner loops use `float` alpha math (vectorizable), per spec §8.3.

## Data model (target, Phases 2–3)

`Project { fps=12, canvasW/H, background, layers[], audioTracks[] }` —
see the detailed spec. Frame 0 always exists per layer; hold semantics
(keyframe lives until next keyframe).
