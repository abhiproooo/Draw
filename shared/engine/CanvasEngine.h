#pragma once
#include "FrameStore.h"
#include "../brush/DabGenerator.h"
#include <optional>
#include <vector>

namespace utdraw {

struct Rect { int x = 0, y = 0, w = 0, h = 0; };

// Phase-1 engine: CPU raster behind the interface Skia will fill
// (UT_DRAW_HAS_SKIA). One FrameStore covers the whole *surface*
// (drawable area). The *canvas* rect inside it is the export boundary:
// drawing outside it is kept on the surface but excluded from export.
class CanvasEngine {
public:
    CanvasEngine(int surfaceW, int surfaceH, Rect canvas);
    CanvasEngine(int surfaceW, int surfaceH, Rect canvas, Color background)
        : CanvasEngine(surfaceW, surfaceH, canvas) { background_ = background; }

    bool insideCanvas(int x, int y) const {
        return x >= canvas_.x && y >= canvas_.y &&
               x < canvas_.x + canvas_.w && y < canvas_.y + canvas_.h;
    }
    Rect canvas() const { return canvas_; }
    const FrameStore& frame() const { return frame_; }
    FrameStore& frame() { return frame_; }
    Color background() const { return background_; }
    Color sample(int x, int y) const { return frame_.pixel(x, y); } // eyedropper (Phase 5 UI)
    // Surface pixel composited over the present background (white inside
    // canvas, grey outside). Used by every present path (Bitmap/GL).
    Color compositePixel(int x, int y) const;

    // Stroke lifecycle. Live points stamp dabs into an overlay immediately
    // for latency; endStroke() commits (here: straight into the frame,
    // Phase 1; Skia backend keeps a separate overlay surface).
    void beginStroke(BrushId brush, Color color, float sizePx, float opacity);
    void addPoint(float x, float y, float pressure = 0.f); // 0 = unknown -> 1
    void endStroke();
    bool strokeActive() const { return active_; }

    // Dirty-region present (Phase 1C-a.1 lag fix): returns the union of
    // areas stamped since the last call, expanded by `margin` and clamped
    // to the surface, then clears it. Full surface if nothing stamped.
    Rect consumeDirtyRect(int margin);
    void setFrame(FrameStore f); // JNI undo restore

    // Export crop helper: pixel at canvas coords (0,0 = canvas top-left).
    Color exportPixel(int cx, int cy) const {
        if (cx < 0 || cy < 0 || cx >= canvas_.w || cy >= canvas_.h) return {};
        return frame_.pixel(canvas_.x + cx, canvas_.y + cy);
    }
    void clearFrame() { frame_.clear(); dirty_ = Rect{0, 0, frame_.width(), frame_.height()}; }

private:
    void stamp(float cx, float cy, float radius, float opacity, float angle);
    FrameStore frame_;
    Rect canvas_;
    Color background_{255, 255, 255, 255};
    DabGenerator dabs_;
    bool active_ = false;
    BrushId brush_ = BrushId::PencilHB;
    Color color_{0, 0, 0, 255};
    float size_ = 4.f, opacity_ = 1.f;
    float smoothedPressure_ = -1.f; // <0 = unset; lerped per point (jitter fix)
    std::optional<std::pair<float,float>> last_;
    std::optional<Rect> dirty_;     // union of stamped bounds since last present
};

} // namespace utdraw
