#include <jni.h>
#include <mutex>
#include <vector>
#include "engine/CanvasEngine.h"

using namespace utdraw;

static std::mutex gMutex;
static CanvasEngine* gEngine = nullptr;
static int gW = 960, gH = 640;

static CanvasEngine& engine() {
    if (!gEngine) gEngine = new CanvasEngine(gW, gH, Rect{120, 80, 720, 480});
    return *gEngine;
}

// Stroke-level undo (parity with prototype): pre-stroke frame snapshots.
// Project-wide undo log is Phase 2; this is the 1C-a.1 interim.
static std::vector<FrameStore> gUndo;
static void pushUndoLocked() {
    gUndo.push_back(engine().frame());
    if (gUndo.size() > 20) gUndo.erase(gUndo.begin());
}

extern "C" {

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeInit(
        JNIEnv*, jobject, jint w, jint h, jint cx, jint cy, jint cw, jint ch) {
    std::lock_guard<std::mutex> lock(gMutex);
    gW = w; gH = h;
    delete gEngine;
    gEngine = new CanvasEngine(w, h, Rect{cx, cy, cw, ch});
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeBegin(
        JNIEnv*, jobject, jint brushId, jint r, jint g, jint b, jfloat sizePx, jfloat opacity) {
    std::lock_guard<std::mutex> lock(gMutex);
    pushUndoLocked();
    engine().beginStroke(static_cast<BrushId>(brushId),
                         Color{uint8_t(r), uint8_t(g), uint8_t(b), 255}, sizePx, opacity);
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativePoint(
        JNIEnv*, jobject, jfloat x, jfloat y, jfloat pressure) {
    std::lock_guard<std::mutex> lock(gMutex);
    engine().addPoint(x, y, pressure);
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeEnd(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    engine().endStroke();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeClear(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    pushUndoLocked();
    engine().clearFrame();
}

JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeUndo(JNIEnv*, jobject) {
    std::lock_guard<std::mutex> lock(gMutex);
    if (gUndo.empty()) return;
    FrameStore prev = std::move(gUndo.back());
    gUndo.pop_back();
    engine().setFrame(std::move(prev));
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
    CanvasEngine& e = engine();
    if (rw <= 0 || rh <= 0 || env->GetArrayLength(out) < rw * rh) return;
    std::vector<jint> buf(static_cast<size_t>(rw) * rh);
    Rect c = e.canvas();
    for (int y = 0; y < rh; ++y) {
        for (int x = 0; x < rw; ++x) {
            int sx = rx + x, sy = ry + y;
            bool in = sx >= c.x && sy >= c.y && sx < c.x + c.w && sy < c.y + c.h;
            Color bg = in ? Color{255, 255, 255, 255} : Color{154, 154, 154, 255};
            Color p = e.frame().pixel(sx, sy);
            float a = p.a / 255.f, ia = 1.f - a;
            int r = int(p.r * a + bg.r * ia + 0.5f);
            int g = int(p.g * a + bg.g * ia + 0.5f);
            int b = int(p.b * a + bg.b * ia + 0.5f);
            buf[size_t(y) * rw + x] = jint((0xFF << 24) | (r << 16) | (g << 8) | b);
        }
    }
    env->SetIntArrayRegion(out, 0, jint(buf.size()), buf.data());
}

// Phase 1C-b GL path: compact w*h*4 RGBA bytes for glTexSubImage2D.
// Dashed orange canvas border is baked into the snapshot (it is present
// chrome, not frame data) so the GL quad needs no line rendering.
JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSnapshotRegionRGBA(
        JNIEnv* env, jobject, jbyteArray out, jint rx, jint ry, jint rw, jint rh) {
    std::lock_guard<std::mutex> lock(gMutex);
    CanvasEngine& e = engine();
    if (rw <= 0 || rh <= 0 || env->GetArrayLength(out) < rw * rh * 4) return;
    std::vector<uint8_t> buf(static_cast<size_t>(rw) * rh * 4);
    Rect c = e.canvas();
    for (int y = 0; y < rh; ++y) {
        for (int x = 0; x < rw; ++x) {
            int sx = rx + x, sy = ry + y;
            Color p = e.compositePixel(sx, sy);
            bool onBorder = (sx >= c.x && sx < c.x + c.w && sy >= c.y && sy < c.y + c.h) &&
                            (sx == c.x || sx == c.x + c.w - 1 || sy == c.y || sy == c.y + c.h - 1);
            if (onBorder && ((sx + sy) / 10) % 2 == 0) p = Color{255, 112, 67, 255};
            size_t i = (size_t(y) * rw + x) * 4;
            buf[i] = p.r; buf[i+1] = p.g; buf[i+2] = p.b; buf[i+3] = 255;
        }
    }
    env->SetByteArrayRegion(out, 0, jsize(buf.size()), reinterpret_cast<jbyte*>(buf.data()));
}

// Fills the provided IntArray (w*h ARGB) with surface composited over:
// grey outside canvas, white inside canvas. Dashed frame drawn by UI layer.
JNIEXPORT void JNICALL Java_com_utdraw_app_MainActivity_nativeSnapshotInto(
        JNIEnv* env, jobject, jintArray out) {
    std::lock_guard<std::mutex> lock(gMutex);
    CanvasEngine& e = engine();
    int w = e.frame().width(), h = e.frame().height();
    jsize need = jsize(w * h);
    if (env->GetArrayLength(out) < need) return;
    std::vector<jint> buf(static_cast<size_t>(need));
    Rect c = e.canvas();
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            bool in = x >= c.x && y >= c.y && x < c.x + c.w && y < c.y + c.h;
            Color bg = in ? Color{255, 255, 255, 255} : Color{154, 154, 154, 255};
            Color p = e.frame().pixel(x, y);
            float a = p.a / 255.f, ia = 1.f - a;
            int r = int(p.r * a + bg.r * ia + 0.5f);
            int g = int(p.g * a + bg.g * ia + 0.5f);
            int b = int(p.b * a + bg.b * ia + 0.5f);
            buf[size_t(y) * w + x] = jint((0xFF << 24) | (r << 16) | (g << 8) | b);
        }
    }
    env->SetIntArrayRegion(out, 0, need, buf.data());
}

} // extern "C"
