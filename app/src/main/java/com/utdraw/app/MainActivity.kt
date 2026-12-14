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
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.TextView

/**
 * Phase 1C-a.1 (lag + parity hotfix over 1C-a):
 * - Present path is dirty-region only: touch stamps update a small rect in
 *   the C++ engine; onDraw copies just that region into the Bitmap
 *   (1C-a copied the full 960x640 frame per move event — the lag).
 * - Pressure is stylus-only. Finger pressure is noisy contact-size data
 *   and made stroke width wobble; finger strokes use pressure = 1.
 * - Options restored to prototype parity: labeled Size + Opacity sliders,
 *   colour palette, Undo (stroke-level, JNI pre-stroke snapshots), Clear.
 *   Brush row is horizontally scrollable so nothing runs off-screen.
 * Project-wide undo, layers etc. remain their roadmap phases (2+).
 */
class MainActivity : Activity() {

    companion object {
        init { System.loadLibrary("utdraw_native") }
    }

    // JNI bridge (app/src/main/cpp/native-lib.cpp)
    external fun nativeInit(w: Int, h: Int, cx: Int, cy: Int, cw: Int, ch: Int)
    external fun nativeBegin(brushId: Int, r: Int, g: Int, b: Int, sizePx: Float, opacity: Float)
    external fun nativePoint(x: Float, y: Float, pressure: Float)
    external fun nativeEnd()
    external fun nativeClear()
    external fun nativeUndo()
    external fun nativeSnapshotInto(out: IntArray)
    external fun nativeSnapshotRegion(out: IntArray, x: Int, y: Int, w: Int, h: Int)
    external fun nativeConsumeDirty(margin: Int): IntArray

    private var brushId = 5 // Brush (BrushId ordinal in BrushPresets.h)
    private var brushSize = 8f
    private var brushOpacity = 1f
    private var currentColor = 0xFF222222.toInt()
    private var drawView: DrawingView? = null

    inner class DrawingView : View(this@MainActivity) {
        private var bmp: Bitmap? = null
        private var fullPixels: IntArray? = null
        private var needsFull = true
        private var needsPresent = false
        private val framePaint = Paint().apply {
            style = Paint.Style.STROKE
            color = 0xFFFF7043.toInt()
            strokeWidth = 6f
            pathEffect = DashPathEffect(floatArrayOf(24f, 16f), 0f)
        }

        fun markDirty(full: Boolean = false) {
            if (full) needsFull = true
            needsPresent = true
            invalidate()
        }

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            val b = bmp ?: Bitmap.createBitmap(960, 640, Bitmap.Config.ARGB_8888).also {
                bmp = it; fullPixels = IntArray(960 * 640); needsFull = true
            }
            if (needsFull) {
                val px = fullPixels!!
                nativeSnapshotInto(px)
                b.setPixels(px, 0, 960, 0, 0, 960, 640)
                needsFull = false; needsPresent = false
            } else if (needsPresent) {
                val r = nativeConsumeDirty((brushSize + 6).toInt())
                val (x, y, w, h) = intArrayOf(r[0], r[1], r[2], r[3])
                if (w > 0 && h > 0) {
                    val region = IntArray(w * h)
                    nativeSnapshotRegion(region, x, y, w, h)
                    b.setPixels(region, 0, w, x, y, w, h)
                }
                needsPresent = false
            }
            canvas.drawBitmap(b, null, android.graphics.Rect(0, 0, width, height), null)
            val sx = width / 960f; val sy = height / 640f
            canvas.drawRect(120f * sx, 80f * sy, 840f * sx, 560f * sy, framePaint)
        }

        private fun stylusPressure(e: MotionEvent, index: Int): Float =
            if (e.getToolType(index) == MotionEvent.TOOL_TYPE_STYLUS) e.getPressure(index) else 1f

        override fun onTouchEvent(e: MotionEvent): Boolean {
            val sx = 960f / width.coerceAtLeast(1)
            val sy = 640f / height.coerceAtLeast(1)
            when (e.actionMasked) {
                MotionEvent.ACTION_DOWN -> {
                    val c = currentColor
                    nativeBegin(
                        brushId,
                        (c shr 16) and 0xFF, (c shr 8) and 0xFF, c and 0xFF,
                        brushSize, brushOpacity
                    )
                    nativePoint(e.x * sx, e.y * sy, stylusPressure(e, 0))
                    markDirty()
                }
                MotionEvent.ACTION_MOVE -> {
                    val isStylus = e.getToolType(0) == MotionEvent.TOOL_TYPE_STYLUS
                    for (i in 0 until e.historySize) {
                        val p = if (isStylus) e.getHistoricalPressure(i) else 1f
                        nativePoint(e.getHistoricalX(i) * sx, e.getHistoricalY(i) * sy, p)
                    }
                    nativePoint(e.x * sx, e.y * sy, stylusPressure(e, 0))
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

        // Brushes + Undo + Clear (scrollable: nothing off-screen)
        val brushRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val brushes = listOf(
            31 to "Pencil HB", 5 to "Brush", 1 to "Airbrush", 3 to "Crayon", 6 to "Pixel"
        )
        val brushButtons = mutableListOf<Pair<Int, Button>>()
        for ((id, label) in brushes) {
            val btn = Button(this).apply {
                text = label; textSize = 11f
                setOnClickListener {
                    brushId = id
                    brushButtons.forEach { (_, b) -> b.setBackgroundColor(0xFF4A4A58.toInt()) }
                    setBackgroundColor(0xFFFFB020.toInt())
                }
            }
            if (id == brushId) btn.setBackgroundColor(0xFFFFB020.toInt())
            brushButtons.add(id to btn)
            brushRow.addView(btn)
        }
        val undoBtn = Button(this).apply {
            text = "Undo"; textSize = 11f
            setOnClickListener { nativeUndo(); drawView?.markDirty(full = true) }
        }
        val clearBtn = Button(this).apply {
            text = "Clear"; textSize = 11f
            setOnClickListener { nativeClear(); drawView?.markDirty(full = true) }
        }
        brushRow.addView(undoBtn); brushRow.addView(clearBtn)
        root.addView(HorizontalScrollView(this).apply { addView(brushRow) })

        // Size slider (labeled)
        val sizeVal = TextView(this).apply { text = "8"; textSize = 13f }
        val sizeSeek = SeekBar(this).apply {
            max = 30; progress = 8
            if (android.os.Build.VERSION.SDK_INT >= 26) min = 1
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(s: SeekBar?, p: Int, fromUser: Boolean) {
                    brushSize = p.toFloat(); sizeVal.text = p.toString()
                }
                override fun onStartTrackingTouch(s: SeekBar?) {}
                override fun onStopTrackingTouch(s: SeekBar?) {}
            })
        }
        root.addView(LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            addView(TextView(this@MainActivity).apply { text = "Size "; textSize = 13f })
            addView(sizeSeek, LinearLayout.LayoutParams(0, -2, 1f)); addView(sizeVal)
        })

        // Opacity slider (labeled) — restored from prototype
        val opVal = TextView(this).apply { text = "100%"; textSize = 13f }
        val opSeek = SeekBar(this).apply {
            max = 100; progress = 100
            if (android.os.Build.VERSION.SDK_INT >= 26) min = 5
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(s: SeekBar?, p: Int, fromUser: Boolean) {
                    brushOpacity = p / 100f; opVal.text = "$p%"
                }
                override fun onStartTrackingTouch(s: SeekBar?) {}
                override fun onStopTrackingTouch(s: SeekBar?) {}
            })
        }
        root.addView(LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            addView(TextView(this@MainActivity).apply { text = "Opacity "; textSize = 13f })
            addView(opSeek, LinearLayout.LayoutParams(0, -2, 1f)); addView(opVal)
        })

        // Colour palette — restored (prototype had a colour picker)
        val palette = listOf(
            0xFF222222.toInt(), 0xFF000000.toInt(), 0xFFE53935.toInt(), 0xFFF57C00.toInt(),
            0xFFF9A825.toInt(), 0xFF43A047.toInt(), 0xFF1E88E5.toInt(), 0xFF8E24AA.toInt()
        )
        val colorRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        colorRow.addView(TextView(this).apply { text = "Color "; textSize = 13f })
        for (col in palette) {
            val db = Button(this).apply {
                text = if (col == currentColor) "✓" else ""
                setBackgroundColor(col)
                val px = (38 * resources.displayMetrics.density).toInt()
                layoutParams = LinearLayout.LayoutParams(px, px)
                setOnClickListener {
                    currentColor = col
                    for (i in 1 until colorRow.childCount) {
                        (colorRow.getChildAt(i) as Button).text =
                            if ((colorRow.getChildAt(i) as Button).tag == col) "✓" else ""
                    }
                }
                tag = col
            }
            colorRow.addView(db)
        }
        root.addView(HorizontalScrollView(this).apply { addView(colorRow) })

        drawView = DrawingView()
        root.addView(drawView, LinearLayout.LayoutParams(-1, 0, 1f))
        setContentView(root)
    }
}
