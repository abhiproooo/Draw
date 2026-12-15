#include <jni.h>
#include <mutex>
#include <vector>
#include <algorithm>
#include "engine/CanvasEngine.h"
#include "engine/OnionSkin.h"
#include "model/Animation.h"

using namespace utdraw;

// Phase 2C state: single-layer multi-keyframe editing over the Phase-2
// Animation model. The editor CanvasEngine holds the LIVE frame;
// switching frames saves it into gAnim.keyframes and loads the target.
// Playback display mode shows payloadAt(frame) without touching the
// editor frame. All previous JNI entry points keep their signatures.
static std::mutex gMutex;
static CanvasEngine* gEngine = nullptr;
static int gW = 960, gH = 640;
static Animation gAnim;
static std::vector<int> gFrameAssets{1};
static int gCurrentIdx = 0;
static int gNextAsset = 2;
static bool gDisplayMode = false;
static int gDisplayFrame = 0;
static bool gOnionEnabled = true;

static CanvasEngine& engine() {
    if (!gEngine) gEngine = new CanvasEngine(gW, gH, Rect{120, 80, 720, 480});
    return *gEngine;
}

// Stroke-level undo (pre-stroke editor snapshots, per current frame).
static std::vector<FrameStore> gUndo;
static void pushUndoLocked() {
    gUndo.push_back(engine().frame());
    if (gUndo.size() > 20) gUndo.erase(gUndo.begin());
}

static int currentAssetLocked() { return gFrameAssets[size_t(gCurrentIdx)]; }

static void rebuildTimelineLocked() {
    TimelineRow row{TimelineRow::Kind::Layer, 1, {}};
    for (int a : gFrameAssets) row.nodes.push_back(Node::makeItem(ItemKind::Keyframe, a, 1));
    gAnim.timeline.rows = {row};
    gAnim.fps = 12;
}

static void saveEditorLocked() {
    if (!gFrameAssets.empty()) gAnim.setKeyframe(currentAssetLocked(), engine().frame());
}

static void loadCurrentLocked() {
    int asset = currentAssetLocked();
    auto it = gAnim.keyframes.find(asset);
    engine().setFrame(it != gAnim.keyframes.end() ? it->second : FrameStore(gW, gH));
    gUndo.clear();
}

// Pixel shown on screen: playback payload in display mode, else the
// live editor frame composited over the present background.
static Color sourceCompositePixel(int x, int y) {
    CanvasEngine& e = engine();
    if (!gDisplayMode) return e.compositePixel(x, y);
    Color bg = e.insideCanvas(x, y) ? Color{255, 255, 255, 255} : Color{154, 154, 154, 255};
    const FrameStore* f = gAnim.payloadAt(gDisplayFrame);
    Color p = f ? f->pixel(x, y) : Color{};
    float a = p.a / 255.f, ia = 1.f - a;
    return {uint8_t(p.r * a + bg.r * ia + 0.5f),
            uint8_t(p.g * a + bg.g * ia + 0.5f),
            uint8_t(p.b * a + bg.b * ia + 0.5f), 255};
}

static Color withBorder(Color p, int x, int y, const Rect& c) {
    bool onBorder = (x >= c.x && x < c.x + c.w && y >= c.y && y < c.y + c.h) &&
                    (x == c.x || x == c.x + c.w - 1 || y == c.y || y == c.y + c.h - 1);
    if (onBorder && ((x + y) / 10) % 2 == 0) return Color{255, 112, 67, 255};
    return p;
}

extern "C" {

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeInit(
        JNIEnv*, jobject, jint w, jint h, jint cx, jint cy, jint cw, jint ch) {
    std::lock_guard<std::mutex> lock(gMutex);
    gW = w; gH = h;
    delete gEngine;
    gEngine = new CanvasEngine(w, h, Rect{cx, cy, cw, ch});
    gAnim = Animation{};
    gFrameAssets = {1}; gCurrentIdx = 0; gNextAsset = 2;
    gDisplayMode = false; gDisplayFrame = 0; gOnionEnabled = true;
    gUndo.clear();
    gAnim.setKeyframe(1, FrameStore(w, h));
    rebuildTimelineLocked();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeBegin(
        JNIEnv*, jobject, jint brushId, jint r, jint g, jint b, jfloat sizePx, jfloat opacity) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode) return;
    pushUndoLocked();
    engine().beginStroke(static_cast<BrushId>(brushId),
                         Color{uint8_t(r), uint8_t(g), uint8_t(b), 255}, sizePx, opacity);
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativePoint(
        JNIEnv*, jobject, jfloat x, jfloat y, jfloat pressure) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode) return;
    engine().addPoint(x, y, pressure);
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeEnd(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    engine().endStroke();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeClear(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode) return;
    pushUndoLocked();
    engine().clearFrame();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeUndo(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode || gUndo.empty()) return;
    FrameStore prev = std::move(gUndo.back());
    gUndo.pop_back();
    engine().setFrame(std::move(prev));
}

// ---- Phase 2C frame operations ----
JNIEXPORT jint JNICALL Java_com_utdraw_app_MainActivity_nativeFrameCount(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    return jint(gFrameAssets.size());
}

JNIEXPORT jint JNICALL Java_com_utdraw_app_MainActivity_nativeCurrentFrame(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    return jint(gCurrentIdx);
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeAddFrame(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode) return;
    saveEditorLocked();
    int id = gNextAsset++;
    gFrameAssets.insert(gFrameAssets.begin() + gCurrentIdx + 1, id);
    gAnim.setKeyframe(id, FrameStore(gW, gH));
    gCurrentIdx += 1;
    rebuildTimelineLocked();
    loadCurrentLocked();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSelectFrame(JNIEnv*, jobject, jint idx) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode || idx < 0 || idx >= int(gFrameAssets.size()) || idx == gCurrentIdx) return;
    saveEditorLocked();
    gCurrentIdx = idx;
    loadCurrentLocked();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeDeleteFrame(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gDisplayMode || gFrameAssets.size() <= 1) return;
    gAnim.keyframes.erase(currentAssetLocked());
    gFrameAssets.erase(gFrameAssets.begin() + gCurrentIdx);
    gCurrentIdx = std::min(gCurrentIdx, int(gFrameAssets.size()) - 1);
    rebuildTimelineLocked();
    loadCurrentLocked();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSetOnionEnabled(JNIEnv*, jobject, jboolean on) {
    std::lock_guard<std::mutex> lock(gMutex);
    gOnionEnabled = on;
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeBeginPlayback(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    saveEditorLocked();
    gDisplayMode = true;
    gDisplayFrame = gCurrentIdx;
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeShowFrame(JNIEnv*, jobject, jint frame) {
    std::lock_guard<std::mutex> lock(gMutex);
    int total = std::max(1, gAnim.totalFrames());
    gDisplayFrame = std::clamp(int(frame), 0, total - 1);
    gDisplayMode = true;
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeEndPlayback(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    gDisplayMode = false;
    loadCurrentLocked();
}

// Returns {x, y, w, h} stamped since last present (expanded by margin).
JNIEXPORT jintArray JNICALL Java_com_utdraw_app_MainActivity_nativeConsumeDirty(
        JNIEnv* env, jobject, jint margin) {
    std::lock_guard<std::mutex> lock(gMutex);
    Rect r = engine().consumeDirtyRect(margin);
    jintArray out = env->NewIntArray(4);
    jint vals[4] = {r.x, r.y, r.w, r.h};
    env->SetIntArrayRegion(out, 0, 4, vals);
    return out;
}

// Fills compact w*h ARGB for the given surface region (dirty present path).
JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSnapshotRegion(
        JNIEnv* env, jobject, jintArray out, jint rx, jint ry, jint rw, jint rh) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (rw <= 0 || rh <= 0 || env->GetArrayLength(out) < rw * rh) return;
    std::vector<jint> buf(static_cast<size_t>(rw) * rh);
    for (int y = 0; y < rh; ++y)
        for (int x = 0; x < rw; ++x) {
            Color p = sourceCompositePixel(rx + x, ry + y);
            buf[size_t(y) * rw + x] = jint((0xFF << 24) | (int(p.r) << 16) | (int(p.g) << 8) | int(p.b));
        }
    env->SetIntArrayRegion(out, 0, jint(buf.size()), buf.data());
}

// GL path: compact w*h*4 RGBA for glTexSubImage2D. With onion skin on
// (editing mode), onion neighbours composite under the live editor frame.
JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSnapshotRegionRGBA(
        JNIEnv* env, jobject, jbyteArray out, jint rx, jint ry, jint rw, jint rh) {
    std::lock_guard<std::mutex> lock(gMutex);
    CanvasEngine& e = engine();
    if (rw <= 0 || rh <= 0 || env->GetArrayLength(out) < rw * rh * 4) return;
    std::vector<uint8_t> buf(static_cast<size_t>(rw) * rh * 4);
    Rect c = e.canvas();
    if (gOnionEnabled && !gDisplayMode) {
        OnionSettings s; // defaults: 1 before/after, coloured, looping, 0.35 opacity
        auto img = OnionSkinRenderer::compositeRegion(
            gAnim, gCurrentIdx, s, &e.frame(), rx, ry, rw, rh);
        for (int y = 0; y < rh; ++y)
            for (int x = 0; x < rw; ++x) {
                Color p = withBorder(img[size_t(y) * rw + x], rx + x, ry + y, c);
                // composite over present background (onion buffer is transparent-based)
                Color bg = e.insideCanvas(rx + x, ry + y) ? Color{255,255,255,255} : Color{154,154,154,255};
                float a = p.a / 255.f, ia = 1.f - a;
                size_t i = (size_t(y) * rw + x) * 4;
                buf[i]   = uint8_t(p.r * a + bg.r * ia + 0.5f);
                buf[i+1] = uint8_t(p.g * a + bg.g * ia + 0.5f);
                buf[i+2] = uint8_t(p.b * a + bg.b * ia + 0.5f);
                buf[i+3] = 255;
            }
    } else {
        for (int y = 0; y < rh; ++y)
            for (int x = 0; x < rw; ++x) {
                Color p = withBorder(sourceCompositePixel(rx + x, ry + y), rx + x, ry + y, c);
                size_t i = (size_t(y) * rw + x) * 4;
                buf[i] = p.r; buf[i+1] = p.g; buf[i+2] = p.b; buf[i+3] = 255;
            }
    }
    env->SetByteArrayRegion(out, 0, jsize(buf.size()), reinterpret_cast<jbyte*>(buf.data()));
}

// Full ARGB snapshot (Bitmap fallback path; kept for regression parity).
JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSnapshotInto(
        JNIEnv* env, jobject, jintArray out) {
    std::lock_guard<std::mutex> lock(gMutex);
    CanvasEngine& e = engine();
    int w = e.frame().width(), h = e.frame().height();
    jsize need = jsize(w * h);
    if (env->GetArrayLength(out) < need) return;
    std::vector<jint> buf(static_cast<size_t>(need));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            Color p = sourceCompositePixel(x, y);
            buf[size_t(y) * w + x] = jint((0xFF << 24) | (int(p.r) << 16) | (int(p.g) << 8) | int(p.b));
        }
    env->SetIntArrayRegion(out, 0, need, buf.data());
}

} // extern "C"
