#pragma once
#include "../model/Animation.h"
#include "FrameStore.h"
#include <vector>

namespace utdraw {

struct OnionSettings {
    bool enabled = true;
    bool colored = true;      // previous = red tint, next = green tint
    bool looping = true;      // wrap to start when on last frames (and vice versa)
    int framesBefore = 1;     // mobile cap: 3 (enforced by clampToMobileCaps)
    int framesAfter = 1;      // mobile cap: 3
    int skipping = 1;         // show every Nth frame (high-fps animations)
    float beforeOpacity = 0.35f;
    float afterOpacity = 0.35f;

    void clampToMobileCaps() {
        framesBefore = framesBefore < 0 ? 0 : (framesBefore > 3 ? 3 : framesBefore);
        framesAfter  = framesAfter  < 0 ? 0 : (framesAfter  > 3 ? 3 : framesAfter);
        skipping = skipping < 1 ? 1 : skipping;
        beforeOpacity = beforeOpacity < 0.f ? 0.f : (beforeOpacity > 1.f ? 1.f : beforeOpacity);
        afterOpacity  = afterOpacity  < 0.f ? 0.f : (afterOpacity  > 1.f ? 1.f : afterOpacity);
    }
};

// Phase 2B: composites onion frames UNDER the current frame into a
// surface-sized RGBA buffer (transparent background; caller composites
// over the present background). Order: farthest-next .. nearest-next,
// farthest-prev .. nearest-prev, then current frame on top untinted.
class OnionSkinRenderer {
public:
    static std::vector<Color> composite(const Animation& anim, int currentFrame,
                                        OnionSettings settings);

    // Region variant for present paths: composites only (rx,ry,rw,rh).
    // `currentOverride` (e.g. the live editor frame, not yet saved into
    // the Animation) is painted untinted on top when non-null.
    static std::vector<Color> compositeRegion(const Animation& anim, int currentFrame,
                                              OnionSettings settings,
                                              const FrameStore* currentOverride,
                                              int rx, int ry, int rw, int rh);
};

} // namespace utdraw
