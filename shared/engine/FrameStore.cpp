#include "FrameStore.h"
#include <algorithm>

namespace utdraw {

const FrameStore::Tile* FrameStore::tileFor(int x, int y) const {
    int64_t k = tileKey(x / kTile, y / kTile);
    if (lastValid_ && lastKey_ == k) return lastTile_;
    auto it = tiles_.find(k);
    if (it == tiles_.end()) { lastValid_ = false; lastTile_ = nullptr; return nullptr; }
    lastKey_ = k; lastTile_ = const_cast<Tile*>(&it->second); lastValid_ = true;
    return lastTile_;
}
FrameStore::Tile& FrameStore::tileFor(int x, int y, bool /*create*/) {
    int64_t k = tileKey(x / kTile, y / kTile);
    if (lastValid_ && lastKey_ == k && lastTile_) return *lastTile_;
    auto [it, inserted] = tiles_.try_emplace(k);
    if (inserted) it->second.px.assign(size_t(kTile) * kTile * 4, 0);
    lastKey_ = k; lastTile_ = &it->second; lastValid_ = true;
    return it->second;
}

void FrameStore::blendPixel(int x, int y, Color src, float mul) {
    if (!inBounds(x, y) || mul <= 0.f) return;
    Tile& t = tileFor(x, y, true);
    size_t i = (size_t(y % kTile) * kTile + (x % kTile)) * 4;
    float sa = (src.a / 255.f) * std::clamp(mul, 0.f, 1.f);
    if (sa <= 0.f) return;
    float da = t.px[i+3] / 255.f;
    float oa = sa + da * (1.f - sa);
    if (oa <= 0.f) return;
    // straight-alpha source-over, float math (vectorizable)
    float dr = t.px[i+0]/255.f, dg = t.px[i+1]/255.f, db = t.px[i+2]/255.f;
    float inv = 1.f - sa;
    t.px[i+0] = uint8_t(std::clamp((src.r/255.f*sa + dr*da*inv)/oa, 0.f, 1.f) * 255.f + 0.5f);
    t.px[i+1] = uint8_t(std::clamp((src.g/255.f*sa + dg*da*inv)/oa, 0.f, 1.f) * 255.f + 0.5f);
    t.px[i+2] = uint8_t(std::clamp((src.b/255.f*sa + db*da*inv)/oa, 0.f, 1.f) * 255.f + 0.5f);
    t.px[i+3] = uint8_t(std::clamp(oa, 0.f, 1.f) * 255.f + 0.5f);
    dirtyTiles_[tileKey(x / kTile, y / kTile)] = 1;
}

Color FrameStore::pixel(int x, int y) const {
    if (!inBounds(x, y)) return {};
    const Tile* t = tileFor(x, y);
    if (!t) return {};
    size_t i = (size_t(y % kTile) * kTile + (x % kTile)) * 4;
    return {t->px[i], t->px[i+1], t->px[i+2], t->px[i+3]};
}
void FrameStore::clear() { tiles_.clear(); dirtyTiles_.clear(); resetCache(); }

} // namespace utdraw
