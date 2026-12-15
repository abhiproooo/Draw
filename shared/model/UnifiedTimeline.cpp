#include "UnifiedTimeline.h"
#include <algorithm>

namespace utdraw {

int baseDuration(const Node& groupNode) {
    int sum = 0;
    for (const Node& c : groupNode.children) sum += expandedDuration(c);
    return sum;
}

int expandedDuration(const Node& node) {
    if (!node.isGroup) return std::max(1, node.item.durationFrames);
    return baseDuration(node) * std::max(1, node.repeat);
}

static std::optional<ResolvedItem> resolveNode(const Node& node, int localFrame, int parentCycle) {
    if (!node.isGroup) {
        if (localFrame < 0 || localFrame >= std::max(1, node.item.durationFrames)) return std::nullopt;
        return ResolvedItem{&node.item, localFrame, parentCycle};
    }
    int base = baseDuration(node);
    if (base <= 0) return std::nullopt;
    int cycle = localFrame / base;
    int within = localFrame % base;
    int offset = 0;
    for (const Node& child : node.children) {
        int span = expandedDuration(child);
        if (within < offset + span)
            return resolveNode(child, within - offset, cycle);
        offset += span;
    }
    return std::nullopt;
}

std::optional<ResolvedItem> resolveInSequence(const std::vector<Node>& nodes, int frame) {
    if (frame < 0) return std::nullopt;
    int offset = 0;
    for (const Node& node : nodes) {
        int span = expandedDuration(node);
        if (frame < offset + span) return resolveNode(node, frame - offset, 0);
        offset += span;
    }
    return std::nullopt;
}

int TimelineRow::totalFrames() const {
    int sum = 0;
    for (const Node& n : nodes) sum += expandedDuration(n);
    return sum;
}

int UnifiedTimeline::totalFrames() const {
    int mx = 0;
    for (const auto& r : rows) mx = std::max(mx, r.totalFrames());
    return mx;
}

} // namespace utdraw
