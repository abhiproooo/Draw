# app/ — Android APK (step-by-step)

## Step 1 APK (current): WebView shell
- `src/main/java/com/utdraw/app/MainActivity.kt` — full-screen WebView
- `src/main/assets/www/index.html` — copy of `../prototype/index.html` (Phase-1, 5 brushes)
- `applicationId`: `com.utdraw.app`, minSdk 26, target/compileSdk 35, version `0.1.0-phase1`
- Debug-signed (sideload test build)

Build (GitHub Actions does this — see `../.github/workflows/android.yml`):
```sh
gradle :app:assembleDebug --no-daemon
# -> app/build/outputs/apk/debug/app-debug.apk
```

## Next step (not yet built)
Replace the WebView with a native `GLSurfaceView` + JNI bridge into the
shared C++ core (`../shared/`, Skia backend). The HTML prototype stays
as a behavioural reference only.
