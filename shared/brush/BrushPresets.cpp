#include "BrushPresets.h"

namespace utdraw {

const std::vector<BrushPreset>& allBrushPresets() {
    static const std::vector<BrushPreset> kAll = {
        {BrushId::Sketch,         "Sketch",               BrushFamily::Line,     4,  0.9f,  0.6f,  1,   0.3f, 0.3f,  true,  false, false},
        {BrushId::Airbrush,       "Airbrush",             BrushFamily::Soft,     14, 0.5f,  0.05f, 0.6f,0,    0.15f,true,  false, true},
        {BrushId::AirbrushDarker, "Airbrush (Darker)",    BrushFamily::Soft,     12, 0.9f,  0.1f,  0.9f,0,    0.15f,true,  false, false},
        {BrushId::Crayon,         "Crayon",               BrushFamily::Textured, 6,  0.95f, 0.5f,  1,   0.7f, 0.2f, true,  false, true},
        {BrushId::Pencil,         "Pencil",               BrushFamily::Textured, 4,  0.9f,  0.6f,  1,   0.4f, 0.25f,true,  false, false},
        {BrushId::Brush,          "Brush",                BrushFamily::Line,     7,  1,     0.9f,  1,   0,    0.2f, true,  true,  true},
        {BrushId::Pixel,          "Pixel",                BrushFamily::Pixel,    4,  1,     1,     1,   0,    0.4f, false, false, true},
        {BrushId::Stipple,        "Stipple",              BrushFamily::Pattern,  8,  0.8f,  0.7f,  1,   0.5f, 0.6f, true,  false, false},
        {BrushId::RoughPen,       "Rough Pen",            BrushFamily::Textured, 5,  1,     0.7f,  1,   0.6f, 0.25f,true,  false, false},
        {BrushId::Calligraphy,    "Calligraphy",          BrushFamily::Line,     6,  1,     0.95f, 1,   0,    0.2f, true,  false, false},
        {BrushId::Halftone,       "Halftone",             BrushFamily::Pattern,  10, 0.8f,  0.7f,  1,   0.5f, 0.5f, true,  false, false},
        {BrushId::HalftoneRight,  "Halftone Right Hatch", BrushFamily::Pattern,  10, 0.8f,  0.7f,  1,   0.5f, 0.5f, true,  false, false},
        {BrushId::HalftoneLeft,   "Halftone Left Hatch",  BrushFamily::Pattern,  10, 0.8f,  0.7f,  1,   0.5f, 0.5f, true,  false, false},
        {BrushId::Gradient,       "Gradient",             BrushFamily::Soft,     10, 0.7f,  0.2f,  0.8f,0,    0.2f, true,  false, false},
        {BrushId::Mosaic,         "Mosaic",               BrushFamily::Pixel,    7,  1,     1,     1,   0.3f, 0.4f, false, false, false},
        {BrushId::Sparkles,       "Sparkles",             BrushFamily::Pattern,  9,  0.9f,  0.6f,  1,   0.6f, 0.5f, true,  false, false},
        {BrushId::Leaves,         "Leaves",               BrushFamily::Pattern,  9,  1,     0.7f,  1,   0.4f, 0.5f, true,  false, false},
        {BrushId::Hair,           "Hair",                 BrushFamily::Textured, 5,  0.9f,  0.6f,  1,   0.5f, 0.3f, true,  true,  false},
        {BrushId::Brush3D,        "3D",                   BrushFamily::Line,     7,  1,     0.9f,  1,   0.2f, 0.25f,true,  false, false},
        {BrushId::CandyCane,      "3D Candy Cane",        BrushFamily::Pattern,  7,  1,     0.9f,  1,   0.3f, 0.3f, true,  false, false},
        {BrushId::Sprinkles,      "Sprinkles",            BrushFamily::Pattern,  9,  1,     0.8f,  1,   0.4f, 0.5f, true,  false, false},
        {BrushId::Squares,        "Squares",              BrushFamily::Pattern,  8,  1,     1,     1,   0,    0.5f, true,  false, false},
        {BrushId::Dash,           "Dash",                 BrushFamily::Line,     6,  1,     0.9f,  1,   0,    0.8f, true,  false, false},
        {BrushId::Gear,           "Gear",                 BrushFamily::Pattern,  9,  1,     0.8f,  1,   0.3f, 0.5f, true,  false, false},
        {BrushId::Fur,            "Fur",                  BrushFamily::Textured, 6,  0.9f,  0.6f,  1,   0.7f, 0.25f,true,  false, false},
        {BrushId::Grunge,         "Grunge",               BrushFamily::Textured, 10, 0.9f,  0.5f,  1,   0.8f, 0.3f, true,  false, false},
        {BrushId::Grain,          "Grain",                BrushFamily::Textured, 9,  0.8f,  0.5f,  1,   0.7f, 0.3f, true,  false, false},
        {BrushId::PenChoppy,      "Pen (Choppy)",         BrushFamily::Line,     6,  1,     0.9f,  1,   0.3f, 0.3f, true,  false, false},
        {BrushId::PenSoft,        "Pen (Soft)",           BrushFamily::Soft,     6,  0.95f, 0.4f,  1,   0,    0.2f, true,  true,  false},
        {BrushId::Pencil6B,       "Pencil 6B",            BrushFamily::Textured, 5,  1,     0.6f,  1,   0.5f, 0.25f,true,  false, false},
        {BrushId::PencilH,        "Pencil H",             BrushFamily::Line,     3,  0.85f, 0.8f,  1,   0.2f, 0.25f,true,  false, false},
        {BrushId::PencilHB,       "Pencil HB",            BrushFamily::Textured, 4,  0.95f, 0.65f, 1,   0.35f,0.25f,true,  false, true},
    };
    return kAll;
}

const BrushPreset* brushPreset(BrushId id) {
    for (auto& p : allBrushPresets()) if (p.id == id) return &p;
    return nullptr;
}
const char* brushIdName(BrushId id) {
    const auto* p = brushPreset(id);
    return p ? p->name.c_str() : "Unknown";
}

} // namespace utdraw
