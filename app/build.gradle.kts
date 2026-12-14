plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "com.utdraw.app"
    compileSdk = 35

    defaultConfig {
        applicationId = "com.utdraw.app"
        minSdk = 26
        targetSdk = 35
        versionCode = 1
        versionName = "0.1.0-phase1"
    }

    buildTypes {
        debug {
            // debug-signed APK for sideload testing (step-by-step milestone)
        }
        release {
            isMinifyEnabled = false
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions {
        jvmTarget = "17"
    }
}

// Step 1 APK: pure framework WebView shell (no AndroidX deps).
// Next step: replace WebView with native GLSurfaceView + JNI into shared/ C++ core.
dependencies {
}
