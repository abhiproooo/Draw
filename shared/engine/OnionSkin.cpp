#include "OnionSkin.h"
#include <algorithm>

namespace utdraw {
namespace {

void blendOver(Color& dst, Color src, float alphaScale) {
    float sa = (src.a / 255.f) * alphaScale;
    if (sa <= 0.f) return;
    float da = dst.a / 255.f;
    float oa = sa + da * (1.f - sa);
    if (oa <= 0.f) return;
    auto mix = [&](uint8_t s, uint8_t d) {
        return uint8_t(((s / 255.f) * sa + (d / 255.f) * da * (1.f - sa)) / oa * 255.f + 0.5f);
    };
    dst.r = mix(src.r, dst.r); dst.g = mix(src.g, dst.g); dst.b = mix(src.b, dst.b);
    dst.a = uint8_t(oa * 255.f + 0.5f);
}

Color tinted(Color p, bool isPrev, bool colored) {
    if (!colored) return p;
    uint8_t lum = uint8_t((int(p.r) + int(p.g) + int(p.b)) / 3);
    return isPrev ? Color{lum, 0, 0, p.a} : Color{0, lum, 0, p.a};
}

float fadeForDistance(int dist) { // dist 1 = strongest (1.0), then 0.75, 0.5...
    return dist <= 1 ? 1.f : std::max(0.25f, 1.f - 0.25f * float(dist - 1));
}

} // namespace

std::vector<Color> OnionSkinRenderer::composite(const Animation& anim, int currentFrame,
                                                 OnionSettings settings) {
    settings.clampToMobileCaps();
    int w = anim.surfaceWidth(), h = anim.surfaceHeight();
    if (w <= 0 || h <= 0) return {};
    std::vector<Color> out(size_t(w) * h, Color{0, 0, 0, 0});
    int total = anim.totalFrames();
    if (total <= 0) return out;

    auto wrapIndex = [&](int idx, bool& ok) {
        if (settings.looping) {
            ok = true;
            int m = idx % total; return m < 0 ? m + total : m;
        }
        ok = idx >= 0 && idx < total;
        return idx;
    };

    auto paintLayer = [&](int frameIdx, bool isPrev, float opacity, bool applyTint) {
        const FrameStore* f = anim.payloadAt(frameIdx);
        if (!f) return;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                Color p = f->pixel(x, y);
                if (p.a == 0) continue;
                Color src = applyTint ? tinted(p, isPrev, settings.colored) : p;
                blendOver(out[size_t(y) * w + x], src, opacity);
            }
    };

    if (settings.enabled) {
        for (int d = settings.framesAfter; d >= 1; --d) {
            bool ok; int idx = wrapIndex(currentFrame + d * settings.skipping, ok);
            if (ok) paintLayer(idx, false, settings.afterOpacity * fadeForDistance(d), true);
        }
        for (int d = settings.framesBefore; d >= 1; --d) {
            bool ok; int idx = wrapIndex(currentFrame - d * settings.skipping, ok);
            if (ok) paintLayer(idx, true, settings.beforeOpacity * fadeForDistance(d), true);
        }
    }
    paintLayer(currentFrame, false, 1.f, false); // current frame, untinted, on top
    return out;
}

} // namespace utdraw
