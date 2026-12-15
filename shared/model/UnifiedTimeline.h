#pragma once
#include <optional>
#include <vector>

namespace utdraw {

// Phase 2A: unified timeline data model (one model for Classic + Studio).
// Drawings, images, videos and audio live in the same timing space.
// Rows are in display order: an audio row may sit BETWEEN layer rows.

enum class ItemKind { Keyframe, Image, Video, Audio };

struct TimelineItem {
    ItemKind kind = ItemKind::Keyframe;
    int startFrame = 0;        // nominal position (sequence order is authoritative)
    int durationFrames = 1;    // keyframe: hold length (holdUntil = start+duration)
    int assetId = 0;           // image/video/audio asset, or keyframe slot index
    bool audioIncluded = false; // VideoItem imported with its audio

    int holdUntil() const { return startFrame + durationFrames; }
};

// Recursive node: either an item, or a group of nodes (groups may nest).
struct Node {
    bool isGroup = false;
    TimelineItem item;                 // valid when !isGroup
    std::vector<Node> children;        // valid when isGroup
    int repeat = 1;                    // group stretch/repeat factor (loop)

    static Node makeItem(ItemKind kind, int assetId, int durationFrames, bool audioIncluded = false) {
        Node n; n.isGroup = false;
        n.item.kind = kind; n.item.assetId = assetId;
        n.item.durationFrames = durationFrames < 1 ? 1 : durationFrames;
        n.item.audioIncluded = audioIncluded;
        return n;
    }
    static Node makeGroup(std::vector<Node> children, int repeat = 1) {
        Node n; n.isGroup = true;
        n.children = std::move(children);
        n.repeat = repeat < 1 ? 1 : repeat;
        return n;
    }
};

// Frames a node occupies when fully expanded (groups multiplied by repeat).
int expandedDuration(const Node& node);
// Sum of children durations before repeat is applied (group base span).
int baseDuration(const Node& groupNode);

struct ResolvedItem {
    const TimelineItem* item = nullptr; // points into the timeline tree
    int localTime = 0;                  // frame offset inside the item
    int groupCycle = 0;                 // 0-based repeat iteration (0 for plain items)
};

// Resolve what is visible at `frame` in a node sequence (sequential timing).
std::optional<ResolvedItem> resolveInSequence(const std::vector<Node>& nodes, int frame);

struct TimelineRow {
    enum class Kind { Layer, Audio } kind = Kind::Layer;
    int id = 0;
    std::vector<Node> nodes;
    int totalFrames() const; // expanded duration of the whole row
    std::optional<ResolvedItem> resolve(int frame) const { return resolveInSequence(nodes, frame); }
};

struct UnifiedTimeline {
    std::vector<TimelineRow> rows; // display order; audio rows may be between layer rows
    int totalFrames() const;       // max row duration
    const TimelineRow* rowAt(size_t i) const { return i < rows.size() ? &rows[i] : nullptr; }
};

} // namespace utdraw
