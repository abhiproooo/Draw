#pragma once
#include <string>
#include <vector>

namespace utdraw {

enum class BrushId {
    Sketch, Airbrush, AirbrushDarker, Crayon, Pencil, Brush, Pixel, Stipple,
    RoughPen, Calligraphy, Halftone, HalftoneRight, HalftoneLeft, Gradient,
    Mosaic, Sparkles, Leaves, Hair, Brush3D, CandyCane, Sprinkles, Squares,
    Dash, Gear, Fur, Grunge, Grain, PenChoppy, PenSoft, Pencil6B, PencilH, PencilHB,
    Count
};

enum class BrushFamily { Line, Soft, Textured, Pixel, Pattern };

struct BrushPreset {
    BrushId id;
    std::string name;
    BrushFamily family = BrushFamily::Line;
    float defaultRadius = 6.f;     // px
    float defaultOpacity = 1.f;    // 0..1
    float hardness = 0.8f;         // 0..1 (soft brushes)
    float flow = 1.f;              // airbrush build-up
    float textureStrength = 0.f;   // 0..1 (textured brushes)
    float spacing = 0.25f;         // dab spacing as fraction of radius
    bool pressureToSize = true;
    bool pressureToOpacity = false;
    bool functionalPhase1 = false; // dab generator implemented now
};

// All 32 reference brushes as parameter sets.
// Generators for non-Phase-1 brushes land in Phase 4; until then they
// fall back to a line dab in DabGenerator (documented, tested).
const std::vector<BrushPreset>& allBrushPresets();
const BrushPreset* brushPreset(BrushId id);
const char* brushIdName(BrushId id);

} // namespace utdraw
