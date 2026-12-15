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

    // Dirty rect: a small stroke dirties only its neighbourhood, not the
    // whole 200x200 surface (this is the 1C-a.1 present-path lag fix).
    {
        CanvasEngine d(200, 200, canvas);
        Rect full = d.consumeDirtyRect(0); // nothing stamped yet -> full
        assert(full.w == 200 && full.h == 200);
        d.beginStroke(BrushId::Brush, {0,0,0,255}, 4, 1.f);
        d.addPoint(100, 100); d.endStroke();
        Rect r = d.consumeDirtyRect(2);
        assert(r.w > 0 && r.w < 60 && r.h > 0 && r.h < 60);
        assert(r.x <= 100 && 100 < r.x + r.w);
    }
    // Frame copy independence (JNI undo snapshots rely on this):
    // modifying a copy must not disturb the original (tile pointer cache).
    {
        FrameStore a(128, 128); a.blendPixel(70, 70, {255,0,0,255}, 1.f);
        FrameStore b = a; b.blendPixel(70, 70, {0,0,0,255}, 1.f); b.blendPixel(5, 5, {0,255,0,255}, 1.f);
        assert(a.pixel(70,70).r == 255);
        assert(a.pixel(5,5).a == 0);
        assert(b.pixel(70,70).r == 0 && b.pixel(5,5).g == 255);
    }

    // compositePixel: empty inside = white, empty outside = grey, painted blends
    {
        CanvasEngine c(200, 200, canvas);
        assert(c.compositePixel(100,100).r == 255);       // inside, empty
        assert(c.compositePixel(10,10).r == 154);         // outside, empty
        c.beginStroke(BrushId::Brush, {255,0,0,128}, 4, 1.f);
        c.addPoint(100,100); c.endStroke();
        Color px = c.compositePixel(100,100);
        assert(px.r > 200 && px.g < 200 && px.a == 255);  // pinkish blend over white
    }

    std::printf("ALL PHASE-1 TESTS PASSED (brushes=%zu functional=%d)\n",
                allBrushPresets().size(), functional);
    return 0;
}
