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

## Data model (target, Phases 2–3) — unified timeline

One timeline model drives *both* layouts (Classic mini-strip and Studio
full view are presentations of it, never separate structures):

```
Project { id, name, fps=12, canvasW/H, background, timeline, createdAt, modifiedAt }

Timeline        { rows: TimelineRow[] }              // display order = z-order
TimelineRow     = LayerRow | AudioRow                // audio rows may sit BETWEEN layer rows
LayerRow        { layerId, nodes: Node[] }           // frame 0 keyframe always exists
AudioRow        { trackId, nodes: Node[] }           // volume, muted

Node            = Item | Group                       // GROUP NESTING: recursive
Item            = Keyframe { startFrame, holdUntil, frameTileData }   // hold = stretch
                | ImageItem { startFrame, durationFrames, asset }
                | VideoItem { startFrame, durationFrames, asset, audioIncluded }
                | AudioItem { startFrame, durationFrames, asset }
Group           { children: Node[], repeat: int }    // stretch group => repeat/loop

resolve(row, t): walk nodes in order, expand groups by `repeat`,
                 apply hold/stretch -> the item visible at frame t
```

- **Project undo log** (Phase 2+): every mutating op appends
  `{seq: monotonic, kind, before/after snapshot refs}` across *all*
  rows/frames/layers. Undo pops in true operation order — deleted
  frames and whole layers are recoverable. Not a per-frame stack.
- **Layer thumbnails** (Phase 3): each layer caches a small downscaled
  composite thumbnail, refreshed on dirty tiles; shown in the layer selector.
- **Blur / Smudge** (Phase 4 engine, Phase 5 tool): dab ops that sample
  and blend existing pixels instead of painting new colour; they live in
  the brush engine next to paint dabs, with size/strength params.
- **Magic Cut** (tool entry Phase 5, AI quality Phase 9): selection →
  cutout (on-device model or simplified saliency first), result becomes
  a floating selection / new layer content.
- Free limits in the model from the start: layers ≤3 (free) / unlimited
  (Plus), audio tracks ≤6 (free) — enforced in Phase 9, represented in
  Phase 2/3/7 data so no migration is needed later.
