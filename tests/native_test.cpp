#include "engine/CanvasEngine.h"
#include "engine/SkiaCanvas.h"
#include "brush/DabGenerator.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace utdraw;
static int paintedCount(const FrameStore& f, bool insideCanvasOnly, const Rect& c) {
    int n = 0;
    for (int y = 0; y < f.height(); ++y)
        for (int x = 0; x < f.width(); ++x) {
            bool in = x>=c.x && y>=c.y && x<c.x+c.w && y<c.y+c.h;
            if (insideCanvasOnly && !in) continue;
            if (f.pixel(x,y).a > 0) ++n;
        }
    return n;
}

int main() {
    // 32 presets defined, exactly 5 functional in Phase 1
    assert(allBrushPresets().size() == 32);
    int functional = 0;
    for (auto& p : allBrushPresets()) if (p.functionalPhase1) ++functional;
    assert(functional == 5);
    assert(brushPreset(BrushId::PencilHB) != nullptr);

    // Phase 1B step 1: Skia adapter present but opt-in (off in default build)
#ifndef UT_DRAW_HAS_SKIA
    assert(!SkiaCanvasSurface::available());
    SkiaCanvasSurface sk; assert(!sk.initRaster(8, 8));
#else
    assert(SkiaCanvasSurface::available());
    { SkiaCanvasSurface sk; assert(sk.initRaster(16, 16)); assert(sk.canvas() != nullptr); }
#endif

    // Surface 200x200, canvas rect inset by 50 (export boundary)
    Rect canvas{50, 50, 100, 100};
    CanvasEngine e(200, 200, canvas);

    // Draw OUTSIDE canvas: retained on surface, excluded from export crop
    e.beginStroke(BrushId::Brush, {255,0,0,255}, 6, 1.f);
    e.addPoint(10, 10); e.addPoint(30, 10); e.endStroke();
    assert(paintedCount(e.frame(), false, canvas) > 0);
    assert(paintedCount(e.frame(), true, canvas) == 0);
    assert(e.exportPixel(0,0).a == 0);
    assert(!e.insideCanvas(10,10) && e.insideCanvas(60,60));

    // Draw inside canvas: appears in export crop
    e.beginStroke(BrushId::Brush, {0,0,255,255}, 6, 1.f);
    e.addPoint(60, 60); e.addPoint(90, 60); e.endStroke();
    assert(e.exportPixel(10,10).a > 0);

    // Pressure: low pressure -> smaller dab -> fewer pixels than full pressure
    CanvasEngine lo(200,200,canvas), hi(200,200,canvas);
    lo.beginStroke(BrushId::PencilHB, {0,0,0,255}, 12, 1.f); lo.addPoint(100,100,0.05f); lo.endStroke();
    hi.beginStroke(BrushId::PencilHB, {0,0,0,255}, 12, 1.f); hi.addPoint(100,100,1.f);   hi.endStroke();
    assert(paintedCount(lo.frame(), false, canvas) < paintedCount(hi.frame(), false, canvas));

    // Airbrush centre is softer than Pixel centre (flow/falloff)
    DabGenerator g;
    auto& air = g.get(BrushId::Airbrush, 10, 1.f, 0.05f, 0.f);
    auto& pix = g.get(BrushId::Pixel, 10, 1.f, 1.f, 0.f);
    assert(air.sample(0,0) < pix.sample(0,0));
    assert(pix.isPixelBrush && pix.sample(10,10) == 1.f); // square corner filled

    // Cache: repeated get hits, size capped at 32
    DabGenerator g2;
    for (int i = 0; i < 50; ++i) g2.get(BrushId::Brush, float(2+i), 1.f, 0.9f, 0.f);
    assert(g2.cacheSize() <= DabGenerator::kCacheSize);
    size_t hitsBefore = g2.stats().hits;
    g2.get(BrushId::Brush, 5.f, 1.f, 0.9f, 0.f);
    g2.get(BrushId::Brush, 5.f, 1.f, 0.9f, 0.f);
    assert(g2.stats().hits >= hitsBefore + 1);

    // Crayon grain: not perfectly uniform inside dab
    DabGenerator g3;
    auto& cr = g3.get(BrushId::Crayon, 12, 1.f, 0.5f, 0.f);
    float mn = 2.f, mx = -1.f;
    for (int y=-4;y<=4;++y) for (int x=-4;x<=4;++x){ float v=cr.sample(x,y); mn=v<mn?v:mn; mx=v>mx?v:mx; }
    assert(mx > mn);

    std::printf("ALL PHASE-1 TESTS PASSED (brushes=%zu functional=%d)\n",
                allBrushPresets().size(), functional);
    return 0;
}
