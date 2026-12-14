#pragma once
#include "BrushPresets.h"
#include <cstdint>
#include <list>
#include <unordered_map>
#include <vector>

namespace utdraw {

struct DabMask {
    int radius = 0;                 // px; mask is (2r+1)^2
    std::vector<float> alpha;       // 0..1 per texel, row-major
    bool isPixelBrush = false;      // hard square mask (Pixel)
    float sample(int dx, int dy) const { // dx,dy in [-r, r]
        int s = 2 * radius + 1;
        int mx = dx + radius, my = dy + radius;
        if (mx < 0 || my < 0 || mx >= s || my >= s) return 0.f;
        return alpha[size_t(my) * s + mx];
    }
};

// Procedural dab masks with an LRU cache (32 entries, per spec §8.3).
// Phase 1 generators: PencilHB (paper grain), Brush (solid, taper via
// engine), Airbrush (soft falloff × flow), Crayon (strong grain),
// Pixel (hard square). Others fall back to a soft line dab until Phase 4.
class DabGenerator {
public:
    struct Stats { size_t hits = 0, misses = 0; };
    static constexpr size_t kCacheSize = 32;

    const DabMask& get(BrushId id, float radiusPx, float opacity,
                       float hardness, float angleRad);
    Stats stats() const { return stats_; }
    size_t cacheSize() const { return cache_.size(); }
    void clearCache() { cache_.clear(); order_.clear(); stats_ = {}; }

private:
    struct Key {
        int brush; int radius; int opacityQ; int hardnessQ; int angleQ;
        bool operator==(const Key& o) const {
            return brush==o.brush && radius==o.radius && opacityQ==o.opacityQ &&
                   hardnessQ==o.hardnessQ && angleQ==o.angleQ;
        }
    };
    struct KeyHash {
        size_t operator()(const Key& k) const noexcept {
            size_t h = size_t(k.brush * 1315423911u);
            h ^= size_t(k.radius + 0x9e3779b9 + (h<<6) + (h>>2));
            h ^= size_t(k.opacityQ * 31 + k.hardnessQ * 17 + k.angleQ);
            return h;
        }
    };
    DabMask makeMask(BrushId id, int radius, float opacity, float hardness, float angle) const;

    std::unordered_map<Key, DabMask, KeyHash> cache_;
    std::list<Key> order_; // front = most recent
    Stats stats_;
};

} // namespace utdraw
