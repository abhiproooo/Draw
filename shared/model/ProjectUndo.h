#pragma once
#include "../engine/FrameStore.h"
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace utdraw {

// Phase 2A: project-level undo log.
// One monotonic sequence across ALL layers/frames (not per-frame):
// undo walks entries in true operation order, so a deleted frame or a
// deleted layer (whose snapshot is pushed like any other entry) is
// recoverable. Phase 2B/3 extend entry kinds; popping semantics stay.
class ProjectUndoLog {
public:
    struct Entry {
        int64_t seq = 0;
        std::string label;        // e.g. "stroke", "delete frame", "delete layer"
        int layerId = -1;
        FrameStore frameSnapshot{1, 1}; // pre-op frame state (interim payload)
    };

    explicit ProjectUndoLog(int capacity = 50) : capacity_(capacity < 1 ? 1 : capacity) {}

    // Records the pre-op state. Returns the assigned sequence number.
    int64_t push(std::string label, int layerId, FrameStore preOpFrame) {
        Entry e; e.seq = ++counter_; e.label = std::move(label);
        e.layerId = layerId; e.frameSnapshot = std::move(preOpFrame);
        entries_.push_back(std::move(e));
        if (int(entries_.size()) > capacity_) entries_.erase(entries_.begin());
        return counter_;
    }

    // Pops the most recent op (global order). nullopt when empty.
    std::optional<Entry> undo() {
        if (entries_.empty()) return std::nullopt;
        Entry e = std::move(entries_.back());
        entries_.pop_back();
        return e;
    }

    size_t size() const { return entries_.size(); }
    bool canUndo() const { return !entries_.empty(); }
    int64_t counter() const { return counter_; }

private:
    int capacity_;
    int64_t counter_ = 0;
    std::vector<Entry> entries_;
};

} // namespace utdraw
