# app/ — Android APK (step-by-step)

## Current APK: Phase 1C-a native shell (v0.2.0-phase1c)
- `src/main/java/com/utdraw/app/MainActivity.kt` — native drawing View (5 brush buttons, size slider, Clear)
- `src/main/cpp/native-lib.cpp` — JNI bridge into `../shared/` C++ core (`libutdraw_native.so`)
- `src/main/assets/www/index.html` — 0.1.0 WebView prototype kept as behavioural reference (no longer loaded)
- `applicationId`: `com.utdraw.app`, minSdk 26, target/compileSdk 35, version `0.2.0-phase1c` (versionCode 2)
- Debug-signed (sideload test build)

Build (GitHub Actions does this — see `../.github/workflows/android.yml`):
```sh
gradle :app:assembleDebug --no-daemon
# -> app/build/outputs/apk/debug/app-debug.apk
```

## Next step (not yet built)
JNI bridge is live (1C-a, Bitmap present path). Next: GLSurfaceView texture
path (1C-b) and Skia GPU backend on Android, per docs/ROADMAP.md.
