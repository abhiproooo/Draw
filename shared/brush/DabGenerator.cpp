#include "DabGenerator.h"
#include <algorithm>
#include <cmath>

namespace utdraw {

static uint32_t hash2(int x, int y, int seed) { // deterministic grain
    uint32_t h = uint32_t(x * 374761393 + y * 668265263 + seed * 974634211);
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

DabMask DabGenerator::makeMask(BrushId id, int radius, float opacity,
                               float hardness, float angle) const {
    const BrushPreset* p = brushPreset(id);
    DabMask m;
    m.radius = radius;
    m.isPixelBrush = (p && p->family == BrushFamily::Pixel);
    int s = 2 * radius + 1;
    m.alpha.assign(size_t(s) * s, 0.f);
    if (radius <= 0) { m.alpha[0] = opacity; return m; }

    float ca = std::cos(angle), sa = std::sin(angle);
    for (int y = -radius; y <= radius; ++y)
        for (int x = -radius; x <= radius; ++x) {
            float a = 0.f;
            if (m.isPixelBrush) {
                a = (std::abs(x) <= radius && std::abs(y) <= radius) ? 1.f : 0.f;
            } else {
                // rotate sample coords by -angle (calligraphy/future directional brushes)
                float rx = x * ca + y * sa, ry = -x * sa + y * ca;
                float d = std::sqrt(rx * rx + ry * ry) / float(radius); // 0..~1.41
                if (id == BrushId::Airbrush || id == BrushId::AirbrushDarker) {
                    float fall = std::exp(-d * d * 2.2f);
                    a = fall * (p ? p->flow : 1.f);
                } else {
                    // hard core from `hardness`, soft rim outside it
                    float core = std::clamp((hardness - d) / std::max(1.f - hardness, 0.01f) + 1.f, 0.f, 1.f);
                    float rim = std::clamp(1.f - (d - hardness) / std::max(1.f - hardness, 0.01f), 0.f, 1.f);
                    a = (d <= hardness) ? 1.f : rim;
                    (void)core;
                }
                // paper grain for textured Phase-1 brushes
                float grain = 0.f;
                if (id == BrushId::Crayon) grain = (hash2(x, y, 7) % 1000) / 1000.f;
                else if (id == BrushId::PencilHB) grain = (hash2(x, y, 3) % 1000) / 1000.f;
                if (grain > 0.f) {
                    float strength = p ? p->textureStrength : 0.f;
                    float keep = 1.f - strength * (0.55f * grain + 0.2f);
                    a *= keep;
                }
            }
            m.alpha[size_t(y + radius) * s + (x + radius)] = std::clamp(a * opacity, 0.f, 1.f);
        }
    return m;
}

const DabMask& DabGenerator::get(BrushId id, float radiusPx, float opacity,
                                 float hardness, float angleRad) {
    int radius = std::max(0, int(std::round(radiusPx)));
    Key key{int(id), radius, int(std::round(opacity * 20.f)),
            int(std::round(hardness * 20.f)), int(std::round(angleRad * 8.f))};
    auto it = cache_.find(key);
    if (it != cache_.end()) {
        stats_.hits++;
        order_.remove(key);
        order_.push_front(key);
        return it->second;
    }
    stats_.misses++;
    DabMask mask = makeMask(id, radius, opacity, hardness, angleRad);
    auto [inserted, ok] = cache_.try_emplace(key, std::move(mask));
    (void)ok;
    order_.push_front(key);
    while (cache_.size() > kCacheSize) {
        Key victim = order_.back(); order_.pop_back();
        cache_.erase(victim);
    }
    return inserted->second;
}

} // namespace utdraw
