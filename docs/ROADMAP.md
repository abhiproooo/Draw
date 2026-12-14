# Roadmap — one phase at a time

Move on only when the gate passes. No phase is skipped.

| # | Phase | Gate (validation) | Status |
|---|-------|-------------------|--------|
| 1 | C++ canvas + single-layer drawing, 5 brushes | Smooth strokes; tests pass; draw-outside-canvas retained, excluded from export crop | 🚧 in progress (this commit) |
| 2 | Frame model + onion skin (1 before/after, red/green) | 10-frame loop, no frame bleed, onion visible | ⏳ |
| 3 | Layers (3 free), blending, alpha lock, layer-aware fill | Composite correct; fill clips to active layer only | ⏳ |
| 4 | All 32 brushes + parameter UI | Each brush visually distinct; dab-cache hit rate > 80% | ⏳ |
| 5 | Classic layout UI + floating tools | Tools draggable + rearrangeable, context-sensitive panel | ⏳ |
| 6 | Studio layout + full timeline | Frame drag/hold/group, audio waveform rows, floating preview | ⏳ |
| 7 | Audio import/record + timeline sync | Plays in sync with playback | ⏳ |
| 8 | Export MP4 / GIF / PNG sequence | Exported video matches preview (canvas crop only) | ⏳ |
| 9 | Premium gating + ads | Free/Plus separation (layers, tracks, watermark, PNG seq) | ⏳ |
| 10 | Performance pass | Scrub 100 frames without stutter, OOM-free, 60fps drawing | ⏳ |

## Phase 1 scope (current)

- [x] Sparse tile `FrameStore` (64×64 tiles)
- [x] `CanvasEngine`: surface vs canvas rect, stroke overlay, pressure mapping
- [x] 32 brush presets defined; 5 functional dab generators
- [x] Dab LRU cache (32 entries)
- [x] Native tests + CI
- [x] Browser prototype (`prototype/index.html`)
- [ ] Skia backend behind `CanvasEngine` interface (`UT_DRAW_HAS_SKIA`)
- [ ] React Native shell (`app/`) drawing via the shared core

## Non-negotiables (from spec, revisited each phase)

1. Floating tools draggable (Phase 5) — signature UX.
2. Layout switch preserves state — no reset, no frame loss (Phases 5–6).
3. Onion skin: previous = red tint, next = green tint (Phase 2).
4. Bucket fill is **layer-aware** — spills by design if art is on another layer (Phase 3).
5. Eyedropper applies immediately, no dialog (Phase 5).
6. Draw outside canvas; export = canvas rect only (Phase 1 ✅).
7. Frame hold semantics: keyframe persists until next keyframe (Phase 2).
8. Project-wide undo incl. deleted frames/layers (Phase 5+).
