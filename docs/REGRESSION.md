# Regression checklist — every build must keep all previous features

Rule (from 0.2.1 onward): a new build is not "done" until every row below
passes. Automated = C++/CI tests. Device = checked by hand on a phone
after install. Add rows as phases land; never delete rows, only mark them.

## Feature history by build

| Feature | Since | C++ test | Device check |
|---|---|---|---|
| 5 brushes (Pencil HB, Brush, Airbrush, Crayon, Pixel) distinct | 0.1.0 prototype / 0.2.0 native | ✅ dab masks differ (airbrush soft, pixel square, crayon grain) | ✅ 0.2.1 strokes smooth (user-verified) |
| Brush size slider | 0.1.0 | ✅ pressure→size radius test | ☐ recheck each APK |
| Opacity slider | 0.1.0 (restored 0.2.1 native) | ✅ presets opacity | ☐ |
| Colour selection | 0.1.0 picker / 0.2.1 palette | — (UI) | ☐ |
| Clear frame | 0.1.0 | ✅ clearFrame/export empty | ☐ |
| Undo (stroke-level interim; project-wide = Phase 2) | 0.1.0 prototype undo / 0.2.1 native | ✅ FrameStore copy independence | ☐ |
| Draw outside canvas = surface only, excluded from export crop | 0.1.0 | ✅ outside retained, exportPixel empty | ☐ dashed frame visible |
| Stylus pressure → size/opacity per brush preset | 0.1.0 / 0.2.0 | ✅ low-vs-full pressure pixel count | ☐ stylus only; finger = pressure 1 (0.2.1) |
| Pressure smoothing (no width wobble) | 0.2.1 | ✅ smoothing in engine | ✅ 0.2.1 user-verified smooth |
| Dirty-region present (no full-frame copy per move) | 0.2.1 | ✅ consumeDirtyRect small-area test | ✅ 0.2.1 user-verified smooth |
| Native JNI core in APK (.so arm64/armv7/x86_64) | 0.2.0 | ✅ CI builds both fallback + Skia | ✅ APK contents verified each release |
| All controls reachable (scrollable toolbar) | 0.2.1 | — (UI) | ☐ Pixel/Undo/Clear visible on small screens |

| GL present path (texture quad, dirty sub-upload) | 0.3.0-phase1cb | ✅ compositePixel test | ✅ device: user-verified all well (upright, smooth, dashed frame) |

| Unified timeline model (hold/group/nested/audio-between-layers) + project undo log | 0.4.0-phase2 (in progress, 2A) | ✅ resolve/group/nested/undo-order tests | ☐ device when UI lands (2C) |

| Playback (Play/Pause @12fps, looping) + onion toggle (red prev/green next) + frame strip add/select/delete | 0.4.0-phase2 (2C) | ✅ playback/onion tests | ☐ device: draw F1, +Frame draw F2, onion shows neighbours, Play loops both |
| All pre-2C features (brushes/size/opacity/colour/undo/clear/stylus/outside/toolbar) | 0.1.0–0.3.0 | ✅ tests in both modes | ☐ recheck on 0.4.0 device pass |

## Per-release gate

1. `utdraw_tests` green in both modes: CPU fallback **and** `-DUT_DRAW_ENABLE_SKIA=ON`.
2. Android CI green; APK verified to contain `libutdraw_native.so` ×3 ABIs.
3. Banned-name / token scans clean (CI enforces).
4. Device pass (user): draw with each brush, size/opacity/colour changes,
   undo, clear, outside-frame drawing, finger + stylus if available.
5. Update this file: tick device rows, add new features from the phase.
