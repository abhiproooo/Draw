#include "engine/CanvasEngine.h"
#include "engine/SkiaCanvas.h"
#include "brush/DabGenerator.h"
#include "model/UnifiedTimeline.h"
#include "model/ProjectUndo.h"
#include "model/Animation.h"
#include "engine/PlaybackEngine.h"
#include "engine/OnionSkin.h"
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

    // ---- Phase 2A: unified timeline model ----
    {
        using NK = ItemKind;
        // Hold semantics: keyframe asset 7 held for 3 frames, then asset 8
        Node seq1 = Node::makeItem(NK::Keyframe, 7, 3);
        auto r0 = resolveInSequence({seq1, Node::makeItem(NK::Keyframe, 8, 2)}, 0);
        auto r2 = resolveInSequence({seq1, Node::makeItem(NK::Keyframe, 8, 2)}, 2);
        auto r3 = resolveInSequence({seq1, Node::makeItem(NK::Keyframe, 8, 2)}, 3);
        assert(r0 && r0->item->assetId == 7 && r0->localTime == 0);
        assert(r2 && r2->item->assetId == 7 && r2->localTime == 2); // still held
        assert(r3 && r3->item->assetId == 8);
        assert(seq1.item.holdUntil() == 3);

        // Group repeat/loop: [A(2) B(1)] x3 = 9 frames, then C
        Node grp = Node::makeGroup({Node::makeItem(NK::Keyframe, 1, 2),
                                    Node::makeItem(NK::Keyframe, 2, 1)}, 3);
        std::vector<Node> seq{grp, Node::makeItem(NK::Image, 9, 1)};
        assert(expandedDuration(grp) == 9);
        auto g0 = resolveInSequence(seq, 0); assert(g0 && g0->item->assetId == 1 && g0->groupCycle == 0);
        auto g2 = resolveInSequence(seq, 2); assert(g2 && g2->item->assetId == 2);
        auto g3 = resolveInSequence(seq, 3); assert(g3 && g3->item->assetId == 1 && g3->groupCycle == 1); // looped
        auto g8 = resolveInSequence(seq, 8); assert(g8 && g8->item->assetId == 2 && g8->groupCycle == 2);
        auto g9 = resolveInSequence(seq, 9); assert(g9 && g9->item->assetId == 9);

        // Nested groups: inner [X(1) Y(1)]x2 inside outer [inner, Z(2)]x2
        Node inner = Node::makeGroup({Node::makeItem(NK::Keyframe, 21, 1),
                                      Node::makeItem(NK::Keyframe, 22, 1)}, 2);
        Node outer = Node::makeGroup({inner, Node::makeItem(NK::Keyframe, 23, 2)}, 2);
        std::vector<Node> oseq{outer};
        assert(expandedDuration(outer) == 12);
        auto n2 = resolveInSequence(oseq, 2); assert(n2 && n2->item->assetId == 21); // inner cycle 2
        auto n4 = resolveInSequence(oseq, 4); assert(n4 && n4->item->assetId == 23);
        auto n6 = resolveInSequence(oseq, 6); assert(n6 && n6->item->assetId == 21); // outer cycle 2
        auto n11 = resolveInSequence(oseq, 11); assert(n11 && n11->item->assetId == 23);

        // Rows: audio row BETWEEN layer rows; video keeps its audio flag
        TimelineRow layer1{TimelineRow::Kind::Layer, 1, {Node::makeItem(NK::Keyframe, 1, 4)}};
        TimelineRow audio {TimelineRow::Kind::Audio, 2, {Node::makeItem(NK::Audio, 55, 6)}};
        TimelineRow layer2{TimelineRow::Kind::Layer, 3, {Node::makeItem(NK::Video, 77, 5, true)}};
        UnifiedTimeline tl; tl.rows = {layer1, audio, layer2};
        assert(tl.rows[1].kind == TimelineRow::Kind::Audio); // audio between layers
        assert(tl.totalFrames() == 6);
        auto ar = tl.rows[1].resolve(3); assert(ar && ar->item->kind == NK::Audio && ar->item->assetId == 55);
        auto vr = tl.rows[2].resolve(0); assert(vr && vr->item->audioIncluded);

        // Project undo: global op order across layers/frames
        ProjectUndoLog undo(10);
        FrameStore f1(32, 32); f1.blendPixel(3, 3, {255,0,0,255}, 1.f);
        FrameStore f2(32, 32); f2.blendPixel(4, 4, {0,0,255,255}, 1.f);
        int64_t s1 = undo.push("stroke layer1", 1, f1);
        int64_t s2 = undo.push("delete frame layer2", 2, f2);
        int64_t s3 = undo.push("delete layer 2", 2, f2);
        assert(s1 < s2 && s2 < s3 && undo.size() == 3);
        auto u3 = undo.undo(); assert(u3 && u3->label == "delete layer 2" && u3->seq == s3);
        auto u2 = undo.undo(); assert(u2 && u2->layerId == 2 && u2->frameSnapshot.pixel(4,4).b == 255);
        auto u1 = undo.undo(); assert(u1 && u1->frameSnapshot.pixel(3,3).r == 255);
        assert(!undo.undo().has_value());
    }

    // ---- Phase 2B: playback + onion skin ----
    {
        auto mkFrame = [](int x, int y, Color c) {
            FrameStore f(32, 32); f.blendPixel(x, y, c, 1.f); return f;
        };
        Animation anim; anim.fps = 12;
        TimelineRow row{TimelineRow::Kind::Layer, 1,
            {Node::makeItem(ItemKind::Keyframe, 1, 1),
             Node::makeItem(ItemKind::Keyframe, 2, 1),
             Node::makeItem(ItemKind::Keyframe, 3, 1)}};
        anim.timeline.rows = {row};
        anim.setKeyframe(1, mkFrame(5, 5, {255, 0, 0, 255}));
        anim.setKeyframe(2, mkFrame(10, 10, {0, 255, 0, 255}));
        anim.setKeyframe(3, mkFrame(20, 20, {0, 0, 255, 255}));

        PlaybackEngine play(&anim);
        assert(play.totalFrames() == 3);
        assert(play.frameIndexAtTime(0.0) == 0);
        assert(play.frameIndexAtTime(0.09) == 1);          // 1.08 frames -> 1
        assert(play.frameIndexAtTime(0.25) == 0);          // looped past end
        assert(play.frameIndexAtTime(0.25, false) == 2);   // clamped
        assert(play.frameIndexAtTime(-1.0) == 0);
        assert(play.frameAtTime(0.09) == anim.payloadAt(1));

        auto px = [&](const std::vector<Color>& img, int x, int y) { return img[size_t(y) * 32 + x]; };
        OnionSettings s; s.beforeOpacity = 1.f; s.afterOpacity = 1.f;
        auto img = OnionSkinRenderer::composite(anim, 1, s);
        assert(img.size() == 32u * 32u);
        assert(px(img, 10, 10).g == 255 && px(img, 10, 10).r == 0); // current untinted
        assert(px(img, 5, 5).r > 0 && px(img, 5, 5).g == 0);        // prev = red tint
        assert(px(img, 20, 20).g > 0 && px(img, 20, 20).r == 0);    // next = green tint

        OnionSettings off; off.enabled = false;
        auto imgOff = OnionSkinRenderer::composite(anim, 1, off);
        assert(px(imgOff, 5, 5).a == 0 && px(imgOff, 20, 20).a == 0);

        OnionSettings plain; plain.colored = false; plain.beforeOpacity = 1.f; plain.afterOpacity = 1.f;
        auto imgP = OnionSkinRenderer::composite(anim, 1, plain);
        assert(px(imgP, 5, 5).r == 255 && px(imgP, 20, 20).b == 255); // untinted onion

        OnionSettings loopS; loopS.beforeOpacity = 1.f; loopS.afterOpacity = 1.f;
        auto imgL = OnionSkinRenderer::composite(anim, 0, loopS);     // prev wraps to frame 3
        assert(px(imgL, 20, 20).r > 0);
        OnionSettings noLoop = loopS; noLoop.looping = false;
        auto imgN = OnionSkinRenderer::composite(anim, 0, noLoop);
        assert(px(imgN, 20, 20).a == 0);

        OnionSettings skip2; skip2.skipping = 2; skip2.beforeOpacity = 1.f; skip2.afterOpacity = 1.f; skip2.looping = false;
        auto imgS = OnionSkinRenderer::composite(anim, 0, skip2);     // next shown = frame idx2, not idx1
        assert(px(imgS, 10, 10).a == 0 && px(imgS, 20, 20).g > 0);

        // Region composite + live-editor override (2C present path):
        // region must match the same pixels of the full composite, and an
        // unsaved override pixel must appear untinted on top.
        {
            auto reg = OnionSkinRenderer::compositeRegion(anim, 1, s, nullptr, 4, 4, 4, 2);
            assert(reg.size() == 8u);
            // region origin (4,4): prev-frame red pixel at (5,5) -> reg idx (1,1)
            assert(reg[size_t(1) * 4 + 1].r > 0 && reg[size_t(1) * 4 + 1].g == 0);
            FrameStore live = mkFrame(6, 4, {255, 255, 255, 255}); // not saved in anim
            auto reg2 = OnionSkinRenderer::compositeRegion(anim, 1, s, &live, 4, 4, 4, 2);
            auto wp = reg2[size_t(0) * 4 + 2]; // (6,4)
            assert(wp.r == 255 && wp.g == 255 && wp.b == 255);
        }

        OnionSettings caps; caps.framesBefore = 9; caps.framesAfter = -2; caps.skipping = 0;
        caps.beforeOpacity = 2.f; caps.clampToMobileCaps();
        assert(caps.framesBefore == 3 && caps.framesAfter == 0 && caps.skipping == 1 && caps.beforeOpacity == 1.f);
    }

    std::printf("ALL PHASE-1 TESTS PASSED (brushes=%zu functional=%d)\n",
                allBrushPresets().size(), functional);
    return 0;
}
