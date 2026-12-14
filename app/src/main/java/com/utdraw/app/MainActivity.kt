package com.utdraw.app

import android.app.Activity
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.DashPathEffect
import android.graphics.Paint
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.widget.Button
import android.widget.LinearLayout
import android.widget.SeekBar

/**
 * Phase 1C (step 1C-a): native drawing shell.
 * Touch/stylus -> JNI -> shared C++ CanvasEngine (FrameStore + DabGenerator).
 * Frame pixels come back as an ARGB IntArray -> Bitmap. GL texture path
 * (GLSurfaceView) is a later sub-step once 60fps there is measured.
 * Brush ids are the ordinals of shared/brush/BrushPresets.h BrushId.
 */
class MainActivity : Activity() {

    companion object {
        init { System.loadLibrary("utdraw_native") }
    }

    // JNI bridge (implemented in app/src/main/cpp/native-lib.cpp)
    external fun nativeInit(w: Int, h: Int, cx: Int, cy: Int, cw: Int, ch: Int)
    external fun nativeBegin(brushId: Int, r: Int, g: Int, b: Int, sizePx: Float, opacity: Float)
    external fun nativePoint(x: Float, y: Float, pressure: Float)
    external fun nativeEnd()
    external fun nativeClear()
    external fun nativeSnapshotInto(out: IntArray)

    private var brushId = 5 // Brush
    private var brushSize = 8f
    private var drawView: DrawingView? = null

    inner class DrawingView : View(this@MainActivity) {
        private var bmp: Bitmap? = null
        private var pixels: IntArray? = null
        private var dirty = true
        private val framePaint = Paint().apply {
            style = Paint.Style.STROKE
            color = 0xFFFF7043.toInt()
            strokeWidth = 6f
            pathEffect = DashPathEffect(floatArrayOf(24f, 16f), 0f)
        }

        fun markDirty() { dirty = true; invalidate() }

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            if (bmp == null) {
                bmp = Bitmap.createBitmap(960, 640, Bitmap.Config.ARGB_8888)
                pixels = IntArray(960 * 640)
                dirty = true
            }
            if (dirty) {
                val px = pixels!!
                val b = bmp!!
                nativeSnapshotInto(px)
                b.setPixels(px, 0, 960, 0, 0, 960, 640)
                dirty = false
            }
            canvas.drawBitmap(bmp!!, null, android.graphics.Rect(0, 0, width, height), null)
            val sx = width / 960f; val sy = height / 640f
            canvas.drawRect(120f * sx, 80f * sy, (120f + 720f) * sx, (80f + 480f) * sy, framePaint)
        }

        override fun onTouchEvent(e: MotionEvent): Boolean {
            val sx = 960f / width.coerceAtLeast(1)
            val sy = 640f / height.coerceAtLeast(1)
            when (e.actionMasked) {
                MotionEvent.ACTION_DOWN -> {
                    nativeBegin(brushId, 34, 34, 34, brushSize, 1f)
                    nativePoint(e.x * sx, e.y * sy, e.pressure)
                    markDirty()
                }
                MotionEvent.ACTION_MOVE -> {
                    for (i in 0 until e.historySize) {
                        nativePoint(e.getHistoricalX(i) * sx, e.getHistoricalY(i) * sy, e.getHistoricalPressure(i))
                    }
                    nativePoint(e.x * sx, e.y * sy, e.pressure)
                    markDirty()
                }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> nativeEnd()
            }
            return true
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        nativeInit(960, 640, 120, 80, 720, 480)

        val root = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        val controls = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }

        val brushes = listOf(
            31 to "Pencil HB", 5 to "Brush", 1 to "Airbrush", 3 to "Crayon", 6 to "Pixel"
        )
        val brushButtons = mutableListOf<Button>()
        for ((id, label) in brushes) {
            val btn = Button(this).apply {
                text = label
                textSize = 11f
                setOnClickListener {
                    brushId = id
                    brushButtons.forEach { it.setBackgroundColor(0xFF4A4A58.toInt()) }
                    setBackgroundColor(0xFFFFB020.toInt())
                }
            }
            if (id == brushId) btn.setBackgroundColor(0xFFFFB020.toInt())
            brushButtons.add(btn)
            controls.addView(btn)
        }
        val clearBtn = Button(this).apply {
            text = "Clear"; textSize = 11f
            setOnClickListener { nativeClear(); drawView?.markDirty() }
        }
        controls.addView(clearBtn)
        root.addView(controls)

        val seek = SeekBar(this).apply {
            max = 30; progress = 8
            if (android.os.Build.VERSION.SDK_INT >= 26) min = 1
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(s: SeekBar?, p: Int, fromUser: Boolean) { brushSize = p.toFloat() }
                override fun onStartTrackingTouch(s: SeekBar?) {}
                override fun onStopTrackingTouch(s: SeekBar?) {}
            })
        }
        root.addView(seek)

        drawView = DrawingView()
        root.addView(drawView, LinearLayout.LayoutParams(-1, 0, 1f))
        setContentView(root)
    }
}
