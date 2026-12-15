#include "CanvasEngine.h"
#include <algorithm>
#include <cmath>

namespace utdraw {

CanvasEngine::CanvasEngine(int surfaceW, int surfaceH, Rect canvas)
    : frame_(surfaceW, surfaceH), canvas_(canvas) {}

void CanvasEngine::beginStroke(BrushId brush, Color color, float sizePx, float opacity) {
    brush_ = brush; color_ = color;
    size_ = std::max(0.5f, sizePx);
    opacity_ = std::clamp(opacity, 0.f, 1.f);
    active_ = true; last_.reset(); smoothedPressure_ = -1.f;
}

Rect CanvasEngine::consumeDirtyRect(int margin) {
    Rect full{0, 0, frame_.width(), frame_.height()};
    if (!dirty_) return full;
    Rect d = *dirty_; dirty_.reset();
    d.x -= margin; d.y -= margin; d.w += 2 * margin; d.h += 2 * margin;
    int x1 = std::max(0, d.x), y1 = std::max(0, d.y);
    int x2 = std::min(full.w, d.x + d.w), y2 = std::min(full.h, d.y + d.h);
    if (x2 <= x1 || y2 <= y1) return Rect{x1, y1, 0, 0};
    return Rect{x1, y1, x2 - x1, y2 - y1};
}

Color CanvasEngine::compositePixel(int x, int y) const {
    Color bg = insideCanvas(x, y) ? Color{255, 255, 255, 255} : Color{154, 154, 154, 255};
    Color p = frame_.pixel(x, y);
    float a = p.a / 255.f, ia = 1.f - a;
    return {uint8_t(p.r * a + bg.r * ia + 0.5f),
            uint8_t(p.g * a + bg.g * ia + 0.5f),
            uint8_t(p.b * a + bg.b * ia + 0.5f), 255};
}

void CanvasEngine::setFrame(FrameStore f) {
    frame_ = std::move(f);
    dirty_ = Rect{0, 0, frame_.width(), frame_.height()};
}

void CanvasEngine::stamp(float cx, float cy, float radius, float opacity, float angle) {
    const BrushPreset* p = brushPreset(brush_);
    float hardness = p ? p->hardness : 0.8f;
    const DabMask& m = dabs_.get(brush_, radius, opacity, hardness, angle);
    int ix = int(std::round(cx)), iy = int(std::round(cy));
    int r = m.radius;
    {   // expand dirty union by dab bounds
        Rect b{ix - r, iy - r, 2 * r + 1, 2 * r + 1};
        if (!dirty_) dirty_ = b;
        else {
            int x1 = std::min(dirty_->x, b.x), y1 = std::min(dirty_->y, b.y);
            int x2 = std::max(dirty_->x + dirty_->w, b.x + b.w);
            int y2 = std::max(dirty_->y + dirty_->h, b.y + b.h);
            dirty_ = Rect{x1, y1, x2 - x1, y2 - y1};
        }
    }
    for (int dy = -r; dy <= r; ++dy)
        for (int dx = -r; dx <= r; ++dx) {
            float a = m.sample(dx, dy);
            if (a > 0.f) frame_.blendPixel(ix + dx, iy + dy, color_, a);
        }
}

void CanvasEngine::addPoint(float x, float y, float pressure) {
    if (!active_) return;
    const BrushPreset* p = brushPreset(brush_);
    float prRaw = (pressure > 0.f) ? std::clamp(pressure, 0.f, 1.f) : 1.f;
    // Smooth pressure across points: raw touch pressure jitters badly
    // and made stroke width wobble (stylus callers pass real pressure;
    // finger callers pass 1.0 from Kotlin and are unaffected).
    smoothedPressure_ = (smoothedPressure_ < 0.f) ? prRaw
                        : smoothedPressure_ + (prRaw - smoothedPressure_) * 0.35f;
    float pr = smoothedPressure_;
    float radius = size_;
    float opacity = opacity_;
    if (p && p->pressureToSize) radius = size_ * (0.35f + 0.65f * pr);
    if (p && p->pressureToOpacity) opacity = opacity_ * (0.35f + 0.65f * pr);

    if (!last_) { stamp(x, y, radius, opacity, 0.f); last_ = {x, y}; return; }
    auto [lx2, ly2] = *last_;
    float dx = x - lx2, dy = y - ly2;
    float dist = std::sqrt(dx*dx + dy*dy);
    float spacing = std::max(1.f, radius * (p ? p->spacing : 0.25f));
    int steps = std::max(1, int(std::ceil(dist / spacing)));
    float angle = dist > 0.001f ? std::atan2(dy, dx) : 0.f;
    for (int i = 1; i <= steps; ++i) {
        float t = float(i) / steps;
        stamp(lx2 + dx * t, ly2 + dy * t, radius, opacity, angle);
    }
    last_ = {x, y};
}

void CanvasEngine::endStroke() { active_ = false; last_.reset(); }

} // namespace utdraw
