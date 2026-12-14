# UT Draw

UT Draw — a 2D frame-by-frame animation app — built **incrementally, one feature at a time**.

Mobile-first (iOS + Android) with a shared C++ rendering core (Skia target, CPU raster fallback for CI/dev).

> Status: **Phase 1 in progress** — see [docs/ROADMAP.md](docs/ROADMAP.md).
> This repo intentionally does *not* try to build everything at once.

## Layouts (planned, shared project state)

| Layout | Purpose |
|---|---|
| **Classic** | Clean drawing focus. Mini timeline at bottom. Floating, draggable tools on stage. |
| **Studio** | Full timeline: layers, audio tracks, frame groups, playback controls. |

Switching layouts must preserve the project exactly — no canvas reset.

## What's in this commit (Phase 1 only)

- `shared/` — C++ core skeleton
  - `engine/FrameStore` — sparse tile store (64×64 tiles, allocated on demand), dirty-rect tracking
  - `engine/CanvasEngine` — surface (drawable area incl. *outside* the canvas frame) vs. canvas/export rect, active-stroke overlay, pressure → size/opacity mapping
  - `brush/BrushPresets` — **all 32 reference brushes defined as parameter sets** (metadata now, full dab generators in Phase 4)
  - `brush/DabGenerator` — procedural dab masks + **LRU cache (32 entries)**; 5 brushes functional now: **Pencil HB, Brush, Airbrush, Crayon, Pixel**
- `prototype/index.html` — runnable browser preview of the Phase-1 brush behaviour (open it, draw with mouse/touch/stylus)
- `tests/native_test.cpp` — C++ tests for tiles, dab cache, pressure, draw-outside-canvas
- `docs/` — architecture + phased roadmap with acceptance criteria per phase

Not yet built (later phases, in order): frame model + onion skin → layers →
all brushes → Classic UI/floating tools → Studio timeline → audio →
export (MP4/GIF/PNG) → premium gating → performance pass.

## Build the C++ core (no Skia needed yet)

```sh
cmake -S . -B build
cmake --build build
./build/utdraw_tests
```

The CPU raster fallback compiles and tests on Linux/macOS/Windows today.
Skia (`SkSurfaces::Raster` / GPU `RenderTarget`) plugs into `CanvasEngine`
behind the same interface in a later Phase-1 step — see `docs/ARCHITECTURE.md`.

## Try the prototype

Open `prototype/index.html` in any browser (or serve it):

```sh
python3 -m http.server 8000 --directory prototype
# -> http://localhost:8000
```

Draw outside the dashed canvas frame: it stays visible on the surface but
is excluded from the export crop.

## Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md) — 10 phases, each with a validation gate.
We move to the next phase only when the current gate passes.
