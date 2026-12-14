# app/ — mobile shell (next Phase 1 step)

Planned: React Native (Turbo Modules + JSI) **or** fully native
(iOS Metal `MTKView` / Android `GLSurfaceView`), both driving the shared
C++ core in `../shared/` via Skia.

Not scaffolded yet on purpose: Phase 1 gate is the C++ core + tests +
browser prototype. The RN/native shell lands once `CanvasEngine` is
backed by Skia, so we don't maintain two drawing paths.
