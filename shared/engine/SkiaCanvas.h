#pragma once
#include <optional>

#ifdef UT_DRAW_HAS_SKIA
#include "core/SkSurface.h"
#endif

namespace utdraw {

// Phase 1B (step 1): adapter between CanvasEngine and Skia.
// - Default build (UT_DRAW_HAS_SKIA undefined): CPU raster FrameStore is
//   used and this class reports unavailable() == false. Tests/CI stay green.
// - Skia build: owns an SkSurface; raster backend now, GPU RenderTarget
//   (shared GrDirectContext) later in 1B step 2+.
class SkiaCanvasSurface {
public:
    static bool available() {
#ifdef UT_DRAW_HAS_SKIA
        return true;
#else
        return false;
#endif
    }

    bool initRaster(int w, int h);
    int width() const { return w_; }
    int height() const { return h_; }
#ifdef UT_DRAW_HAS_SKIA
    SkCanvas* canvas(); // nullptr until initRaster() succeeds
#endif
private:
    int w_ = 0, h_ = 0;
#ifdef UT_DRAW_HAS_SKIA
    sk_sp<SkSurface> surface_;
#endif
};

} // namespace utdraw
