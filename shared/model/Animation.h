#pragma once
#include "UnifiedTimeline.h"
#include "../engine/FrameStore.h"
#include <map>
#include <optional>

namespace utdraw {

// Phase 2B: a playable animation = unified timeline + keyframe payloads.
// Keyframe items reference payloads by assetId. (Multi-layer compositing
// of several rows arrives in Phase 3; payloadAt uses the n-th layer row.)
struct Animation {
    UnifiedTimeline timeline;
    std::map<int, FrameStore> keyframes; // assetId -> surface-sized tiles
    int fps = 12;

    void setKeyframe(int assetId, FrameStore frame) { keyframes.insert_or_assign(assetId, std::move(frame)); }

    int surfaceWidth() const { return keyframes.empty() ? 0 : keyframes.begin()->second.width(); }
    int surfaceHeight() const { return keyframes.empty() ? 0 : keyframes.begin()->second.height(); }
    int totalFrames() const { return timeline.totalFrames(); }

    // The n-th layer row (default first), or nullptr.
    const TimelineRow* layerRow(size_t layerIndex = 0) const {
        size_t seen = 0;
        for (const auto& r : timeline.rows) {
            if (r.kind != TimelineRow::Kind::Layer) continue;
            if (seen++ == layerIndex) return &r;
        }
        return nullptr;
    }

    std::optional<ResolvedItem> resolveAt(int frame, size_t layerIndex = 0) const {
        const TimelineRow* r = layerRow(layerIndex);
        return r ? r->resolve(frame) : std::nullopt;
    }

    // Frame payload visible at `frame` (holds/groups already resolved).
    // nullptr when the resolved item is not a keyframe or has no payload.
    const FrameStore* payloadAt(int frame, size_t layerIndex = 0) const {
        auto res = resolveAt(frame, layerIndex);
        if (!res || !res->item || res->item->kind != ItemKind::Keyframe) return nullptr;
        auto it = keyframes.find(res->item->assetId);
        return it == keyframes.end() ? nullptr : &it->second;
    }
};

} // namespace utdraw
