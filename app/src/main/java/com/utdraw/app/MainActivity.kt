package com.utdraw.app

import android.app.Activity
import android.opengl.GLES20
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.util.Log
import android.view.MotionEvent
import android.widget.Button
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.SeekBar
import android.widget.TextView
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.nio.FloatBuffer
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

/**
 * Phase 1C-b: GL present path.
 * Touch/stylus (UI thread) stamps into the C++ engine via JNI and requests
 * a render; the GL thread uploads ONLY the dirty region with
 * glTexSubImage2D and draws one textured quad (960x640 surface texture).
 * Previous builds' behaviour is preserved (see docs/REGRESSION.md):
 * 5 brushes, size/opacity/colour, Undo/Clear, outside-canvas surface,
 * stylus-only pressure. Bitmap present (1C-a.1) remains in JNI as fallback.
 */
class MainActivity : Activity() {

    companion object {
        init { System.loadLibrary("utdraw_native") }
        private const val TAG = "UTDrawGL"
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
    external fun nativeSnapshotRegionRGBA(out: ByteArray, x: Int, y: Int, w: Int, h: Int)
    external fun nativeConsumeDirty(margin: Int): IntArray
    external fun nativeFrameCount(): Int
    external fun nativeCurrentFrame(): Int
    external fun nativeAddFrame()
    external fun nativeSelectFrame(idx: Int)
    external fun nativeDeleteFrame()
    external fun nativeSetOnionEnabled(on: Boolean)
    external fun nativeBeginPlayback()
    external fun nativeShowFrame(frame: Int)
    external fun nativeEndPlayback()

    private var brushId = 5 // Brush (BrushId ordinal in BrushPresets.h)
    private var brushSize = 8f
    private var brushOpacity = 1f
    private var currentColor = 0xFF222222.toInt()
    private var drawView: DrawingGLView? = null
    // Phase 2C playback/timeline state
    private var isPlaying = false
    private var onionOn = true
    private var playhead = 0
    private val playHandler = android.os.Handler(android.os.Looper.getMainLooper())
    private var playRunnable: Runnable? = null
    private var stripLayout: LinearLayout? = null
    private var playBtn: Button? = null

    private fun refreshFrameStrip() {
        val strip = stripLayout ?: return
        strip.removeAllViews()
        val count = nativeFrameCount()
        val current = nativeCurrentFrame()
        for (i in 0 until count) {
            val idx = i
            val b = Button(this).apply {
                text = "F${i + 1}"; textSize = 11f
                setBackgroundColor(if (i == current) 0xFFFFB020.toInt() else 0xFF4A4A58.toInt())
                setOnClickListener {
                    if (isPlaying) return@setOnClickListener
                    nativeSelectFrame(idx)
                    refreshFrameStrip()
                    drawView?.markPresented(full = true)
                }
            }
            strip.addView(b)
        }
    }

    private fun startPlayback() {
        if (isPlaying) return
        isPlaying = true
        playBtn?.text = "⏸ Pause"
        nativeBeginPlayback()
        playhead = nativeCurrentFrame()
        nativeShowFrame(playhead)
        drawView?.markPresented(full = true)
        val r = object : Runnable {
            override fun run() {
                if (!isPlaying) return
                val count = nativeFrameCount().coerceAtLeast(1)
                playhead = (playhead + 1) % count
                nativeShowFrame(playhead)
                drawView?.markPresented(full = true)
                playHandler.postDelayed(this, 1000L / 12L) // project FPS (2C: fixed 12)
            }
        }
        playRunnable = r
        playHandler.postDelayed(r, 1000L / 12L)
    }

    private fun stopPlayback() {
        if (!isPlaying) return
        isPlaying = false
        playRunnable?.let { playHandler.removeCallbacks(it) }
        nativeEndPlayback()
        playBtn?.text = "▶ Play"
        refreshFrameStrip()
        drawView?.markPresented(full = true)
    }

    override fun onDestroy() {
        playHandler.removeCallbacksAndMessages(null)
        super.onDestroy()
    }

    inner class DrawingGLView : GLSurfaceView(this@MainActivity) {
        @Volatile var needFull = true

        init {
            setEGLContextClientVersion(2)
            setRenderer(RendererImpl())
            renderMode = RENDERMODE_WHEN_DIRTY
            requestRender()
        }

        fun markPresented(full: Boolean = false) {
            if (full) this@DrawingGLView.needFull = true
            requestRender()
        }

        private fun stylusPressure(e: MotionEvent, index: Int): Float =
            if (e.getToolType(index) == MotionEvent.TOOL_TYPE_STYLUS) e.getPressure(index) else 1f

        override fun onTouchEvent(e: MotionEvent): Boolean {
            if (isPlaying) return false // editing locked during playback (2C)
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
                    markPresented()
                }
                MotionEvent.ACTION_MOVE -> {
                    val isStylus = e.getToolType(0) == MotionEvent.TOOL_TYPE_STYLUS
                    for (i in 0 until e.historySize) {
                        val p = if (isStylus) e.getHistoricalPressure(i) else 1f
                        nativePoint(e.getHistoricalX(i) * sx, e.getHistoricalY(i) * sy, p)
                    }
                    nativePoint(e.x * sx, e.y * sy, stylusPressure(e, 0))
                    markPresented()
                }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                    nativeEnd(); markPresented()
                }
            }
            return true
        }

        inner class RendererImpl : GLSurfaceView.Renderer {
            private var program = 0
            private var textureId = 0
            private var vbo = 0
            private var posAttr = -1
            private var uvAttr = -1
            private var texUniform = -1

            private fun loadShader(type: Int, code: String): Int {
                val s = GLES20.glCreateShader(type)
                GLES20.glShaderSource(s, code)
                GLES20.glCompileShader(s)
                val status = IntArray(1)
                GLES20.glGetShaderiv(s, GLES20.GL_COMPILE_STATUS, status, 0)
                if (status[0] == 0) {
                    Log.e(TAG, "shader compile failed: " + GLES20.glGetShaderInfoLog(s))
                    GLES20.glDeleteShader(s); return 0
                }
                return s
            }

            override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                GLES20.glClearColor(0.6f, 0.6f, 0.6f, 1f)
                val vs = loadShader(GLES20.GL_VERTEX_SHADER,
                    "attribute vec2 aPos; attribute vec2 aUv; varying vec2 vUv;" +
                    "void main(){ vUv=aUv; gl_Position=vec4(aPos,0.0,1.0); }")
                val fs = loadShader(GLES20.GL_FRAGMENT_SHADER,
                    "precision mediump float; varying vec2 vUv; uniform sampler2D uTex;" +
                    "void main(){ gl_FragColor=texture2D(uTex,vUv); }")
                program = GLES20.glCreateProgram()
                GLES20.glAttachShader(program, vs); GLES20.glAttachShader(program, fs)
                GLES20.glLinkProgram(program)
                val linkStatus = IntArray(1)
                GLES20.glGetProgramiv(program, GLES20.GL_LINK_STATUS, linkStatus, 0)
                if (linkStatus[0] == 0) Log.e(TAG, "program link failed: " + GLES20.glGetProgramInfoLog(program))
                posAttr = GLES20.glGetAttribLocation(program, "aPos")
                uvAttr = GLES20.glGetAttribLocation(program, "aUv")
                texUniform = GLES20.glGetUniformLocation(program, "uTex")

                val tex = IntArray(1); GLES20.glGenTextures(1, tex, 0); textureId = tex[0]
                GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, textureId)
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MIN_FILTER, GLES20.GL_LINEAR)
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MAG_FILTER, GLES20.GL_LINEAR)
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_S, GLES20.GL_CLAMP_TO_EDGE)
                GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_T, GLES20.GL_CLAMP_TO_EDGE)

                // Triangle strip: BL, BR, TL, TR. UV flipped vertically because
                // snapshot row 0 (image top) uploads at GL texture v=0.
                val verts = floatArrayOf(
                    -1f, -1f, 0f, 1f,
                     1f, -1f, 1f, 1f,
                    -1f,  1f, 0f, 0f,
                     1f,  1f, 1f, 0f
                )
                val fb: FloatBuffer = ByteBuffer.allocateDirect(verts.size * 4)
                    .order(ByteOrder.nativeOrder()).asFloatBuffer().apply { put(verts); position(0) }
                val buf = IntArray(1); GLES20.glGenBuffers(1, buf, 0); vbo = buf[0]
                GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER, vbo)
                GLES20.glBufferData(GLES20.GL_ARRAY_BUFFER, verts.size * 4, fb, GLES20.GL_STATIC_DRAW)
                this@DrawingGLView.needFull = true
            }

            override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                GLES20.glViewport(0, 0, width, height)
            }

            private fun uploadRegion(x: Int, y: Int, w: Int, h: Int, full: Boolean) {
                if (w <= 0 || h <= 0) return
                val bytes = ByteArray(w * h * 4)
                this@MainActivity.nativeSnapshotRegionRGBA(bytes, x, y, w, h)
                val bb = ByteBuffer.wrap(bytes)
                GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, textureId)
                GLES20.glPixelStorei(GLES20.GL_UNPACK_ALIGNMENT, 4)
                if (full) {
                    GLES20.glTexImage2D(GLES20.GL_TEXTURE_2D, 0, GLES20.GL_RGBA, w, h, 0,
                        GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, bb)
                } else {
                    GLES20.glTexSubImage2D(GLES20.GL_TEXTURE_2D, 0, x, y, w, h,
                        GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, bb)
                }
            }

            override fun onDrawFrame(gl: GL10?) {
                if (program == 0 || textureId == 0) return
                if (this@DrawingGLView.needFull) {
                    uploadRegion(0, 0, 960, 640, true)
                    this@MainActivity.nativeConsumeDirty(0)
                    this@DrawingGLView.needFull = false
                } else {
                    val r = this@MainActivity.nativeConsumeDirty((this@MainActivity.brushSize + 6).toInt())
                    if (r[2] > 0 && r[3] > 0) uploadRegion(r[0], r[1], r[2], r[3], false)
                }
                GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
                GLES20.glUseProgram(program)
                GLES20.glActiveTexture(GLES20.GL_TEXTURE0)
                GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, textureId)
                GLES20.glUniform1i(texUniform, 0)
                GLES20.glBindBuffer(GLES20.GL_ARRAY_BUFFER, vbo)
                GLES20.glEnableVertexAttribArray(posAttr)
                GLES20.glEnableVertexAttribArray(uvAttr)
                GLES20.glVertexAttribPointer(posAttr, 2, GLES20.GL_FLOAT, false, 16, 0)
                GLES20.glVertexAttribPointer(uvAttr, 2, GLES20.GL_FLOAT, false, 16, 8)
                GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
                GLES20.glDisableVertexAttribArray(posAttr)
                GLES20.glDisableVertexAttribArray(uvAttr)
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        nativeInit(960, 640, 120, 80, 720, 480)

        val root = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }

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
            setOnClickListener { if (!isPlaying) { nativeUndo(); drawView?.markPresented(full = true) } }
        }
        val clearBtn = Button(this).apply {
            text = "Clear"; textSize = 11f
            setOnClickListener { if (!isPlaying) { nativeClear(); drawView?.markPresented(full = true) } }
        }
        brushRow.addView(undoBtn); brushRow.addView(clearBtn)
        root.addView(HorizontalScrollView(this).apply { addView(brushRow) })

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

        // Phase 2C timeline controls + frame strip (previous controls unchanged above)
        val prevBtn = Button(this).apply {
            text = "◀"; textSize = 12f
            setOnClickListener {
                if (isPlaying) return@setOnClickListener
                val t = (nativeCurrentFrame() - 1).coerceAtLeast(0)
                nativeSelectFrame(t); refreshFrameStrip(); drawView?.markPresented(full = true)
            }
        }
        val playButton = Button(this).apply {
            text = "▶ Play"; textSize = 12f
            setOnClickListener { if (isPlaying) stopPlayback() else startPlayback() }
        }
        playBtn = playButton
        val nextBtn = Button(this).apply {
            text = "▶|"; textSize = 12f
            setOnClickListener {
                if (isPlaying) return@setOnClickListener
                val t = (nativeCurrentFrame() + 1).coerceAtMost(nativeFrameCount() - 1)
                nativeSelectFrame(t); refreshFrameStrip(); drawView?.markPresented(full = true)
            }
        }
        val addBtn = Button(this).apply {
            text = "+ Frame"; textSize = 12f
            setOnClickListener {
                if (isPlaying) return@setOnClickListener
                nativeAddFrame(); refreshFrameStrip(); drawView?.markPresented(full = true)
            }
        }
        val delBtn = Button(this).apply {
            text = "Delete"; textSize = 12f
            setOnClickListener {
                if (isPlaying) return@setOnClickListener
                nativeDeleteFrame(); refreshFrameStrip(); drawView?.markPresented(full = true)
            }
        }
        val onionBtn = Button(this).apply {
            text = "Onion: On"; textSize = 12f
            setBackgroundColor(0xFFFFB020.toInt())
            setOnClickListener {
                if (isPlaying) return@setOnClickListener
                onionOn = !onionOn
                nativeSetOnionEnabled(onionOn)
                text = if (onionOn) "Onion: On" else "Onion: Off"
                setBackgroundColor(if (onionOn) 0xFFFFB020.toInt() else 0xFF4A4A58.toInt())
                drawView?.markPresented(full = true)
            }
        }
        root.addView(LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            addView(prevBtn); addView(playButton); addView(nextBtn); addView(addBtn); addView(delBtn); addView(onionBtn)
        })
        stripLayout = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        root.addView(HorizontalScrollView(this).apply {
            addView(stripLayout)
            post { refreshFrameStrip() }
        })

        drawView = DrawingGLView()
        root.addView(drawView, LinearLayout.LayoutParams(-1, 0, 1f))
        setContentView(root)
    }
}
