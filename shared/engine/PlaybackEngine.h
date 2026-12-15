#pragma once
#include "../model/Animation.h"

namespace utdraw {

// Phase 2B: deterministic playback timing over an Animation.
// frameIndexAtTime is a pure function of seconds (testable, scrub-safe):
// frame = floor(seconds * fps), looped or clamped to the last frame.
class PlaybackEngine {
public:
    explicit PlaybackEngine(const Animation* anim) : anim_(anim) {}

    int fps() const { return anim_ ? anim_->fps : 0; }
    int totalFrames() const { return anim_ ? anim_->totalFrames() : 0; }
    double durationSeconds() const {
        return (fps() > 0) ? double(totalFrames()) / fps() : 0.0;
    }
    double frameDurationSeconds() const {
        return (fps() > 0) ? 1.0 / fps() : 0.0;
    }

    int frameIndexAtTime(double seconds, bool loop = true) const;
    const FrameStore* frameAtTime(double seconds, bool loop = true) const {
        return anim_ ? anim_->payloadAt(frameIndexAtTime(seconds, loop)) : nullptr;
    }

private:
    const Animation* anim_;
};

} // namespace utdraw
