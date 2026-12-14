#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace utdraw {

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 0;
    bool operator==(const Color& o) const { return r==o.r && g==o.g && b==o.b && a==o.a; }
};

// Sparse tile store: 64x64 RGBA tiles allocated only where content exists.
// Coordinates are surface coordinates (origin = surface top-left).
class FrameStore {
public:
    static constexpr int kTile = 64;
    FrameStore(int width, int height) : w_(width), h_(height) {}
    // Copy/move must reset the tile pointer cache (pointers belong to the
    // source container) — matters for JNI undo snapshots of whole frames.
    FrameStore(const FrameStore& o)
        : w_(o.w_), h_(o.h_), tiles_(o.tiles_), dirtyTiles_(o.dirtyTiles_) {}
    FrameStore& operator=(const FrameStore& o) {
        if (this != &o) { w_=o.w_; h_=o.h_; tiles_=o.tiles_; dirtyTiles_=o.dirtyTiles_; resetCache(); }
        return *this;
    }
    FrameStore(FrameStore&& o) noexcept
        : w_(o.w_), h_(o.h_), tiles_(std::move(o.tiles_)), dirtyTiles_(std::move(o.dirtyTiles_)) { o.resetCache(); }
    FrameStore& operator=(FrameStore&& o) noexcept {
        if (this != &o) { w_=o.w_; h_=o.h_; tiles_=std::move(o.tiles_); dirtyTiles_=std::move(o.dirtyTiles_); o.resetCache(); }
        return *this;
    }

    int width() const { return w_; }
    int height() const { return h_; }
    bool inBounds(int x, int y) const { return x>=0 && y>=0 && x<w_ && y<h_; }

    // Source-over blend of `src` with extra alpha multiplier mul in [0,1].
    void blendPixel(int x, int y, Color src, float mul);
    Color pixel(int x, int y) const;          // transparent if tile absent
    void clear();
    size_t tileCount() const { return tiles_.size(); }
    bool dirty() const { return !dirtyTiles_.empty(); }
    void clearDirty() { dirtyTiles_.clear(); }

private:
    struct Tile { std::vector<uint8_t> px; }; // kTile*kTile*4, zero-init
    static int64_t tileKey(int tx, int ty) { return (int64_t(tx) << 32) ^ uint32_t(ty); }
    Tile& tileFor(int x, int y, bool create);
    const Tile* tileFor(int x, int y) const;

    void resetCache() const { lastValid_ = false; lastTile_ = nullptr; }
    int w_, h_;
    std::unordered_map<int64_t, Tile> tiles_;
    std::unordered_map<int64_t, char> dirtyTiles_;
    // Single-entry tile cache: sequential pixel access (row scans, dab
    // stamps) mostly hits one tile, avoiding a hash lookup per pixel.
    mutable bool lastValid_ = false;
    mutable int64_t lastKey_ = 0;
    mutable Tile* lastTile_ = nullptr;
};

} // namespace utdraw
