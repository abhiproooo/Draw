package com.utdraw.app

import android.app.Activity
import android.os.Bundle
import android.webkit.WebView
import android.webkit.WebViewClient

/**
 * Step 1 (Phase 1 APK milestone): WebView shell hosting the Phase-1
 * prototype (assets/www/index.html — copy of /prototype/index.html).
 * Stylus pressure arrives via Pointer Events (e.pressure) in the page.
 * Next step: native GLSurfaceView + JNI bridge into shared/ C++ core.
 */
class MainActivity : Activity() {
    private var webView: WebView? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val web = WebView(this)
        web.settings.javaScriptEnabled = true
        web.settings.domStorageEnabled = true
        web.settings.allowFileAccess = true
        web.settings.allowContentAccess = false
        web.settings.loadsWithOverviewMode = true
        web.settings.useWideViewPort = true
        web.webViewClient = WebViewClient()
        webView = web
        setContentView(web)
        web.loadUrl("file:///android_asset/www/index.html")
    }

    override fun onDestroy() {
        webView?.destroy()
        webView = null
        super.onDestroy()
    }
}
