package space.nuvio.nativelegacy

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.opengl.EGL14
import android.opengl.EGLConfig
import android.opengl.GLES20
import android.opengl.GLUtils
import android.util.Log
import androidx.annotation.OptIn
import androidx.media3.common.VideoFrameProcessingException
import androidx.media3.common.util.GlProgram
import androidx.media3.common.util.GlUtil
import androidx.media3.common.util.Size
import androidx.media3.common.util.UnstableApi
import androidx.media3.effect.BaseGlShaderProgram
import androidx.media3.effect.GlEffect
import androidx.media3.effect.GlShaderProgram
import org.json.JSONObject
import java.io.File
import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * Sharper anime: one pass on the GPU, only for anime in SDR up to 1080p. Flat colours with thin dark
 * lines are easy to clean: where a small square has two clear colours, the pixel goes to one of
 * them, so an edge gets steep without the white rim of a usual sharpening. Written for this app.
 * Level 1 looks at 5 points, level 2 at 9 and thickens the faint lines a little.
 */
@OptIn(UnstableApi::class)
class AnimeNitido(private val nivel: Int, private val alvoH: Int) : GlEffect {
    override fun toGlShaderProgram(context: Context, useHdr: Boolean): GlShaderProgram = Programa(useHdr, nivel, alvoH)
    override fun isNoOp(inputWidth: Int, inputHeight: Int): Boolean = false

    private class Programa(hdr: Boolean, private val nivel: Int, private val alvoH: Int) : BaseGlShaderProgram(hdr, 1) {
        private val prog = try { GlProgram(VERTICE, pixel(nivel)) } catch (e: Exception) { throw VideoFrameProcessingException(e) }
        override fun configure(inputWidth: Int, inputHeight: Int): Size {
            prog.setBufferAttribute("aPos", GlUtil.getNormalizedCoordinateBounds(), GlUtil.HOMOGENEOUS_COORDINATE_VECTOR_SIZE)
            prog.setFloatsUniform("uPx", floatArrayOf(1f / inputWidth, 1f / inputHeight))
            return saida(inputWidth, inputHeight, alvoH).let { Size(it.first, it.second) }
        }
        override fun drawFrame(inputTexId: Int, presentationTimeUs: Long) {
            try {
                prog.use()
                prog.setSamplerTexIdUniform("uTex", inputTexId, 0)
                prog.bindAttributesAndUniforms()
                GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
                GlUtil.checkGlError()
            } catch (e: GlUtil.GlException) { throw VideoFrameProcessingException(e, presentationTimeUs) }
        }
        override fun release() {
            super.release()
            try { prog.delete() } catch (e: GlUtil.GlException) { throw VideoFrameProcessingException(e) }
        }
    }

    companion object {
        /** Up to twice the size, never more lines than the screen shows: the clean edge is drawn at the final size. */
        @JvmStatic fun saida(w: Int, h: Int, alvoH: Int): Pair<Int, Int> {
            val f = (alvoH.toFloat() / h).coerceIn(1f, 2f)
            return Pair((w * f / 2f + 0.5f).toInt() * 2, (h * f / 2f + 0.5f).toInt() * 2)
        }
        const val VERTICE = "attribute vec4 aPos; varying vec2 v; void main(){ gl_Position = aPos; v = aPos.xy * 0.5 + 0.5; }"
        fun pixel(nivel: Int): String {
            val s = StringBuilder()
            s.append("#ifdef GL_FRAGMENT_PRECISION_HIGH\nprecision highp float;\n#else\nprecision mediump float;\n#endif\n")
            s.append("uniform sampler2D uTex; uniform vec2 uPx; varying vec2 v;\n")
            s.append("float L(vec3 c){ return dot(c, vec3(0.299, 0.587, 0.114)); }\n")
            s.append("void P(vec2 d, inout vec3 a, inout float la, inout vec3 b, inout float lb, inout float m){ vec3 c = texture2D(uTex, v + d * uPx).rgb; float l = L(c); if (l < la) { la = l; a = c; } if (l > lb) { lb = l; b = c; } m += l; }\n")
            s.append("void main(){ vec4 t = texture2D(uTex, v); vec3 c = t.rgb, a = c, b = c; float l = L(c), la = l, lb = l, m = l;\n")
            for (d in arrayOf("1.0,0.0", "-1.0,0.0", "0.0,1.0", "0.0,-1.0")) s.append("P(vec2($d), a, la, b, lb, m);\n")
            if (nivel > 1) for (d in arrayOf("0.8,0.8", "-0.8,0.8", "0.8,-0.8", "-0.8,-0.8")) s.append("P(vec2($d), a, la, b, lb, m);\n")
            val k = if (nivel > 1) "2.4" else "1.8"
            val f = if (nivel > 1) "0.90" else "0.70"
            s.append("float r = lb - la, q = clamp(((l - la) / max(r, 0.004) - 0.5) * $k + 0.5, 0.0, 1.0);\n")
            s.append("vec3 o = mix(c, mix(a, b, q), $f * smoothstep(0.035, 0.16, r));\n")          // noise and soft skies stay as they are
            if (nivel > 1) s.append("o *= 1.0 - 0.30 * smoothstep(0.015, 0.16, m / 9.0 - l);\n")
            s.append("gl_FragColor = vec4(o, t.a); }\n")
            return s.toString()
        }

        fun chamar(c: Context, acao: String, arg: String): String = when (acao) {
            "teste" -> try { teste(c, arg) } catch (e: Exception) { Log.w("nuvio", "anime: ${e.message}"); "{\"erro\":\"gl\"}" }
            else -> "{}"
        }

        /** The same programs on a picture of ours (`arg`), on a screen of their own: how long a 1080p frame takes, and what comes out. */
        private fun teste(c: Context, arg: String): String {
            val d = EGL14.eglGetDisplay(EGL14.EGL_DEFAULT_DISPLAY)
            EGL14.eglInitialize(d, IntArray(1), 0, IntArray(1), 0)
            val cfg = arrayOfNulls<EGLConfig>(1)
            EGL14.eglChooseConfig(d, intArrayOf(EGL14.EGL_RENDERABLE_TYPE, EGL14.EGL_OPENGL_ES2_BIT, EGL14.EGL_SURFACE_TYPE, EGL14.EGL_PBUFFER_BIT,
                EGL14.EGL_RED_SIZE, 8, EGL14.EGL_GREEN_SIZE, 8, EGL14.EGL_BLUE_SIZE, 8, EGL14.EGL_ALPHA_SIZE, 8, EGL14.EGL_NONE), 0, cfg, 0, 1, IntArray(1), 0)
            val ctx = EGL14.eglCreateContext(d, cfg[0] ?: throw IllegalStateException("config"), EGL14.EGL_NO_CONTEXT, intArrayOf(EGL14.EGL_CONTEXT_CLIENT_VERSION, 2, EGL14.EGL_NONE), 0)
            val sup = EGL14.eglCreatePbufferSurface(d, cfg[0], intArrayOf(EGL14.EGL_WIDTH, 16, EGL14.EGL_HEIGHT, 16, EGL14.EGL_NONE), 0)
            try {
                check(EGL14.eglMakeCurrent(d, sup, sup, ctx)) { "contexto" }
                val foto = BitmapFactory.decodeFile(arg) ?: throw IllegalStateException("foto")
                val ent = textura(); GLUtils.texImage2D(GLES20.GL_TEXTURE_2D, 0, foto, 0)
                val r = JSONObject()
                for (n in 1..2) {
                    val p = programa(n)
                    val ms = tempo(p, ent, foto.width, foto.height)
                    r.put("ms$n", Math.round(ms * 10) / 10.0)
                    val f = File(c.cacheDir, "anime-$n.png")
                    amostra(p, ent, foto.width, foto.height, f)
                    r.put("f$n", f.absolutePath)
                    GLES20.glDeleteProgram(p)
                }
                return r.toString()
            } finally {
                EGL14.eglMakeCurrent(d, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_SURFACE, EGL14.EGL_NO_CONTEXT)
                EGL14.eglDestroySurface(d, sup); EGL14.eglDestroyContext(d, ctx)
            }
        }
        private fun textura(): Int {
            val t = IntArray(1)
            GLES20.glGenTextures(1, t, 0); GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, t[0])
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MIN_FILTER, GLES20.GL_LINEAR); GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MAG_FILTER, GLES20.GL_LINEAR)
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_S, GLES20.GL_CLAMP_TO_EDGE); GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_T, GLES20.GL_CLAMP_TO_EDGE)
            return t[0]
        }
        private fun programa(n: Int): Int {
            fun parte(tipo: Int, s: String): Int {
                val id = GLES20.glCreateShader(tipo); GLES20.glShaderSource(id, s); GLES20.glCompileShader(id)
                val ok = IntArray(1); GLES20.glGetShaderiv(id, GLES20.GL_COMPILE_STATUS, ok, 0)
                check(ok[0] != 0) { GLES20.glGetShaderInfoLog(id) }
                return id
            }
            val p = GLES20.glCreateProgram()
            GLES20.glAttachShader(p, parte(GLES20.GL_VERTEX_SHADER, VERTICE)); GLES20.glAttachShader(p, parte(GLES20.GL_FRAGMENT_SHADER, pixel(n)))
            GLES20.glLinkProgram(p)
            return p
        }
        private fun alvo(w: Int, h: Int): IntArray {
            val t = textura(); GLES20.glTexImage2D(GLES20.GL_TEXTURE_2D, 0, GLES20.GL_RGBA, w, h, 0, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, null)
            val f = IntArray(1); GLES20.glGenFramebuffers(1, f, 0); GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, f[0])
            GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0, GLES20.GL_TEXTURE_2D, t, 0)
            GLES20.glViewport(0, 0, w, h)
            return intArrayOf(t, f[0])
        }
        private fun desenhar(p: Int, ent: Int, w: Int, h: Int) {
            val b = ByteBuffer.allocateDirect(32).order(ByteOrder.nativeOrder()).asFloatBuffer().put(floatArrayOf(-1f, -1f, 1f, -1f, -1f, 1f, 1f, 1f)); b.position(0)
            val a = GLES20.glGetAttribLocation(p, "aPos")
            GLES20.glUseProgram(p); GLES20.glActiveTexture(GLES20.GL_TEXTURE0); GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, ent)
            GLES20.glUniform1i(GLES20.glGetUniformLocation(p, "uTex"), 0); GLES20.glUniform2f(GLES20.glGetUniformLocation(p, "uPx"), 1f / w, 1f / h)
            GLES20.glEnableVertexAttribArray(a); GLES20.glVertexAttribPointer(a, 2, GLES20.GL_FLOAT, false, 0, b)
            GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
        }
        private fun tempo(p: Int, ent: Int, w: Int, h: Int): Double {
            val o = alvo(1920, 1080)
            val px = ByteBuffer.allocateDirect(4)
            fun volta(n: Int): Long { val t = System.nanoTime(); for (i in 0 until n) { desenhar(p, ent, w, h); GLES20.glReadPixels(0, 0, 1, 1, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, px) }; return System.nanoTime() - t }   // reading one point makes the GPU really finish
            volta(8)
            var n = 0; var t = 0L
            while (n < 240 && t < 1_500_000_000L) { t += volta(8); n += 8 }
            GLES20.glDeleteFramebuffers(1, o, 1); GLES20.glDeleteTextures(1, o, 0)
            return t / 1e6 / n
        }
        private fun amostra(p: Int, ent: Int, w: Int, h: Int, f: File) {
            val (sw, sh) = saida(w, h, 1080)
            val o = alvo(sw, sh)
            desenhar(p, ent, w, h)
            val px = ByteBuffer.allocateDirect(sw * sh * 4).order(ByteOrder.nativeOrder())
            GLES20.glReadPixels(0, 0, sw, sh, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, px)
            val b = Bitmap.createBitmap(sw, sh, Bitmap.Config.ARGB_8888); px.position(0); b.copyPixelsFromBuffer(px)   // the picture went up top first, so it comes down top first
            f.outputStream().use { b.compress(Bitmap.CompressFormat.PNG, 100, it) }
            b.recycle(); GLES20.glDeleteFramebuffers(1, o, 1); GLES20.glDeleteTextures(1, o, 0)
        }
    }
}
