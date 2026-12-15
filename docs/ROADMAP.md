# Roadmap v2 — one phase at a time (updated with latest reference features)

Move on only when the gate passes. No phase is skipped.
An APK release is published after every phase.

> v2 changes vs v1: **one unified timeline** (Classic mini-strip and Studio
> full view are two presentations of the *same* model — no separate
> structures), **project-level undo** designed in Phase 2 (not bolted on
> later), **recursive frame groups**, **Blur/Smudge**, **Magic Cut**,
> **Voice Maker**, merged **Image/Video import**, **single-frame PNG**
> quick-save (distinct from the Plus PNG-sequence export), **layer
> thumbnails**, and the small UI/performance adjustments listed per phase.

## Where the new items landed

| New item | Phase |
|---|---|
| Dual layout, target-label toggle, drag-to-switch, state preserved | 5 (Classic) + 6 (Studio), model in 2 |
| Unified timeline (frames/images/videos/audio in one view) | Model: 2 · UI: 5–6 |
| Audio embedded in timeline, audio rows between layers | Model: 2 · Audio edit: 7 |
| Frame stretch / hold (`holdUntil`) | 2 (model) · 6 (drag edges) |
| Grouping + group stretch/repeat/loop | 2 (model) · 6 (UI gesture) |
| Group nesting (recursive groups, open to edit inside) | 2 (model) · 6 (UI) |
| Project-level undo (incl. deleted frames/layers, op order) | 2 (design+frames) · 3 (layers) · 5 (UI) |
| Draw outside canvas (core, already in Phase 1) | 1 ✅ |
| Blur & Smudge tools | Engine: 4 · UI/tool entry: 5 |
| Magic Cut AI tool | Tool entry: 5 · AI quality + gating: 9 |
| Voice Maker (TTS dialogue → voiceover track) | 7 |
| Image/Video merged import button; video import includes audio | 5 (button/UI) · 7 (audio handling) |
| Single-frame PNG quick-save (tap current frame) | 8A |
| Layer thumbnail previews in layer selector | 3 (data) · 5–6 (UI) |
| Blending modes stable (exited beta) | 3 |
| Free: 3 layers / 6 audio tracks · Plus: unlimited layers | 3 / 7, enforced 9 |
| Studio shortcuts while colour/brush/font picker open | 6 |
| Classic landscape: canvas not obscured by bottom bar | 5 |
| Text selection box auto-fits text, stays centred | 5 |
| Startup freeze / package size / crash fixes (low-end) | 10 |

## Phases

| # | Phase | Gate (validation) | Status |
|---|-------|-------------------|--------|
| 1 | C++ core + first APK → Skia backend → native Android shell | 60fps native strokes on device; tests pass; draw-outside-canvas excluded from export crop | 🚧 1A done, 1B next |
| 2 | Unified timeline **data model** + frames + onion skin + project undo (frames) | 10-frame loop, no bleed, onion red/green, undo a deleted frame restores it | ⏳ |
| 2.5 | Project save/load (serialize unified model incl. groups) | Kill app → reopen → identical project | ⏳ |
| 3 | Layers (3 free / unlimited Plus), stable blending, alpha lock, layer thumbnails, layer-aware fill | Composite correct; fill clips to active layer; deleted layer undoable | ⏳ |
| 4 | All 32 brushes + **Blur/Smudge engine ops** + brush options UI | Each brush distinct; blur/smudge visibly soften/blend; cache hit >80% | ⏳ |
| 5 | **Classic layout**: dual-layout switching, floating draggable tools, merged Image/Video import, Magic Cut + Blur/Smudge entries, text auto-fit box, landscape fix | Tools draggable/rearrangeable; switch Classic↔Studio (button *and* drag) with zero state loss | ⏳ |
| 6 | **Studio layout**: full **unified timeline** UI — all item types, audio rows between layers, frame/group stretch, **nested groups**, floating preview, picker-open shortcuts | Group (nested) + stretch loops; reorder audio between layers; drag down → Classic | ⏳ |
| 7 | Audio: import/record (6 free), **video audio**, **Voice Maker TTS** | Everything plays in sync in the unified timeline | ⏳ |
| 8 | Export: **8A single-frame PNG (free)** · 8B MP4/GIF + PNG sequence (Plus), transparent, watermark, social sizes | Exports match preview (canvas crop only) | ⏳ |
| 9 | Premium gating + **Magic Cut AI full** + ads-off for Plus | Free limits enforced (3 layers, 6 tracks, watermark, no PNG-seq) | ⏳ |
| 10 | Performance: startup freeze, APK size, crash fixes, scrub 100 frames | OOM-free scrub, 60fps, fast cold start on low-end | ⏳ |

## Phase 1 detail

- [x] 1A Sparse `FrameStore` tiles · `CanvasEngine` surface-vs-canvas + pressure ·
      32 presets / 5 functional brushes · dab LRU · native tests + CI ·
      browser prototype · first APK (WebView shell, `v0.1.0-phase1`)
- [x] 1B-step1 Skia adapter skeleton + CMake opt-in (`UT_DRAW_ENABLE_SKIA`, default OFF; CPU fallback retained)
- [x] 1B-step2 System Skia (`apt libskia-dev`) in CI, `SkSurfaces::Raster` path live + tested
- [ ] 1B-step3 GPU `RenderTarget` backend (shared `GrDirectContext`)
- [ ] 1C Native Android shell: `GLSurfaceView` + JNI → shared C++ core (replaces WebView)

## Phase 2 detail (unified model — the architecture-critical phase)

- [x] 2A Unified timeline model + recursive groups + hold/repeat resolve + project undo log (C++, tests green both modes) — this commit
- [x] 2B Frame store per keyframe (`Animation`) + playback engine (fps/loop/clamp) + onion skin compositing (red/green, skip+loop, mobile caps) — tests green both modes
- [x] 2C App wiring: frame strip (add/select/delete), prev/next, Play/Pause @12fps, onion toggle; APK v0.4.0-phase2 — pending user device check

- [ ] `TimelineRow[]` in display order; a row is a **layer row** or an **audio row**
      (audio rows may sit *between* layer rows)
- [ ] Row items: `Keyframe{startFrame, holdUntil}`, `ImageItem`, `VideoItem{+audio}`,
      `AudioItem{startFrame, durationFrames}` — all in the same timeline/timing space
- [ ] `FrameGroup` is **recursive**: children are items *or groups* (nesting); a group
      carries a stretch/repeat factor used by resolve/playback
- [ ] Playback resolve(t): expand groups, apply hold/stretch → item at time t per row
- [ ] **Project undo log**: monotonic op sequence across *all* frames/layers
      (not per-frame); undo walks it in actual operation order
- [ ] Onion skin on the resolved frames: prev red / next green, ≤3 before + ≤3 after

## Non-negotiables (checked every phase)

1. Floating tools draggable (5) · 2. One unified timeline model; layouts are views (2,5,6) ·
   3. Layout switch preserves state exactly · 4. Onion: prev red, next green ·
   5. Fill layer-aware (3) · 6. Eyedropper instant (5) ·
   7. Draw outside canvas; export = crop only (1 ✅) · 8. Hold semantics + recursive groups (2) ·
   9. Project-wide undo incl. deleted frames/layers (2+) ·
   10. No banned name / no token in repo — CI-enforced every push ✅
- [x] 1C-a Native View + JNI present path (Bitmap snapshot) — APK v0.2.0-phase1c (run 49348110519), .so verified for arm64/armv7/x86_64
- [x] 1C-a.1 Lag hotfix: dirty-region present + tile cache + stylus-only pressure; options parity (opacity/colour/Undo, scrollable toolbar) — APK v0.2.1-phase1c1
- [x] 1C-b GLSurfaceView texture path (dirty-region glTexSubImage2D) — APK v0.3.0-phase1cb, pending user device smoothness check
