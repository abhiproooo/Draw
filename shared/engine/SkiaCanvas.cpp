#include "SkiaCanvas.h"

namespace utdraw {

bool SkiaCanvasSurface::initRaster(int w, int h) {
    w_ = w; h_ = h;
#ifdef UT_DRAW_HAS_SKIA
    SkImageInfo info = SkImageInfo::MakeN32Premul(w, h);
    surface_ = SkSurfaces::Raster(info);
    return surface_ != nullptr;
#else
    (void)w; (void)h;
    return false; // CPU FrameStore fallback path (CanvasEngine)
#endif
}

#ifdef UT_DRAW_HAS_SKIA
SkCanvas* SkiaCanvasSurface::canvas() {
    return surface_ ? surface_->getCanvas() : nullptr;
}
#endif

} // namespace utdraw
