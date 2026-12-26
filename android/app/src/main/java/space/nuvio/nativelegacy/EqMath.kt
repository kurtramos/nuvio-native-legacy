package space.nuvio.nativelegacy

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.cos
import kotlin.math.exp
import kotlin.math.log10
import kotlin.math.pow
import kotlin.math.sin
import kotlin.math.sqrt
import kotlin.math.tanh

// EQUALIZADOR DO LEGACY+ (step 3): a matematica, em Kotlin puro (sem Android),
// testada em EqMathTest. O C (src/someq.c) tem a MESMA conta para a curva que a
// tela desenha; os dois seguem o "Audio EQ Cookbook" (R. Bristow-Johnson).
//
//  - 10 bandas (31 Hz .. 16 kHz, +-12 dB): pico (peaking) com Q de ~1 oitava;
//    as das pontas sao prateleiras (31 Hz grave, 16 kHz aguda).
//  - Graves e Agudos: prateleiras largas a 100 Hz e 10 kHz (os dois botoes).
//  - Pre-amplificacao (-12..+12 dB), reforco de volume do LegacyTube e o ganho
//    da normalizacao: um ganho linear so, suavizado.
//  - Limitador suave: envelope de pico (ataque imediato, soltura de 150 ms)
//    abaixo de -1 dBFS e um joelho tanh por cima (nada passa de 0 dBFS).
//
// COEFICIENTES: (b0, b1, b2, a1, a2), ja divididos por a0. A banda em 0 dB e a
// identidade e NEM ENTRA na cadeia (custo zero). Mudanca de valor nao pula: o
// dB atual anda ate o alvo em passos de 0,5 dB a cada bloco de 128 quadros
// (~3 ms), recalculando so as bandas que andaram (sem estalo, CPU baixa).
object EqMath {
    val FREQ = floatArrayOf(31f, 62f, 125f, 250f, 500f, 1000f, 2000f, 4000f, 8000f, 16000f)
    const val BANDAS = 10
    const val Q_BANDA = 1.41
    const val F_GRAVES = 100.0
    const val F_AGUDOS = 10000.0
    const val MAX_DB = 12.0

    // Os filtros da cadeia: 10 bandas, depois Graves e Agudos.
    const val FILTROS = BANDAS + 2
    const val GRAVES = BANDAS
    const val AGUDOS = BANDAS + 1

    enum class Tipo { PICO, PRAT_GRAVE, PRAT_AGUDA }

    fun tipo(filtro: Int): Tipo = when (filtro) {
        0, GRAVES -> Tipo.PRAT_GRAVE
        BANDAS - 1, AGUDOS -> Tipo.PRAT_AGUDA
        else -> Tipo.PICO
    }

    fun freq(filtro: Int): Double = when (filtro) {
        GRAVES -> F_GRAVES
        AGUDOS -> F_AGUDOS
        else -> FREQ[filtro].toDouble()
    }

    // Uma frequencia que o filtro consegue representar na taxa (abaixo de Nyquist).
    private fun limite(f0: Double, fs: Double) = minOf(f0, fs * 0.45)

    // Escreve os 5 coeficientes do filtro em out[off..off+4].
    fun coeficientes(tipo: Tipo, f0: Double, db: Double, fs: Double, out: DoubleArray, off: Int) {
        val a = 10.0.pow(db / 40.0)
        val w0 = 2.0 * PI * limite(f0, fs) / fs
        val cw = cos(w0)
        val sw = sin(w0)
        var b0: Double; var b1: Double; var b2: Double; var a0: Double; var a1: Double; var a2: Double
        when (tipo) {
            Tipo.PICO -> {
                val alfa = sw / (2.0 * Q_BANDA)
                b0 = 1.0 + alfa * a; b1 = -2.0 * cw; b2 = 1.0 - alfa * a
                a0 = 1.0 + alfa / a; a1 = -2.0 * cw; a2 = 1.0 - alfa / a
            }
            Tipo.PRAT_GRAVE -> {
                // S = 1 (a inclinacao mais ingreme sem ressalto).
                val alfa = sw / 2.0 * sqrt(2.0)
                val ra = 2.0 * sqrt(a) * alfa
                b0 = a * ((a + 1) - (a - 1) * cw + ra)
                b1 = 2.0 * a * ((a - 1) - (a + 1) * cw)
                b2 = a * ((a + 1) - (a - 1) * cw - ra)
                a0 = (a + 1) + (a - 1) * cw + ra
                a1 = -2.0 * ((a - 1) + (a + 1) * cw)
                a2 = (a + 1) + (a - 1) * cw - ra
            }
            Tipo.PRAT_AGUDA -> {
                val alfa = sw / 2.0 * sqrt(2.0)
                val ra = 2.0 * sqrt(a) * alfa
                b0 = a * ((a + 1) + (a - 1) * cw + ra)
                b1 = -2.0 * a * ((a - 1) + (a + 1) * cw)
                b2 = a * ((a + 1) + (a - 1) * cw - ra)
                a0 = (a + 1) - (a - 1) * cw + ra
                a1 = 2.0 * ((a - 1) - (a + 1) * cw)
                a2 = (a + 1) - (a - 1) * cw - ra
            }
        }
        out[off] = b0 / a0; out[off + 1] = b1 / a0; out[off + 2] = b2 / a0
        out[off + 3] = a1 / a0; out[off + 4] = a2 / a0
    }

    // |H(f)| em dB de um biquad.
    fun respostaDb(c: DoubleArray, off: Int, f: Double, fs: Double): Double {
        val w = 2.0 * PI * f / fs
        val c1 = cos(w); val s1 = sin(w); val c2 = cos(2 * w); val s2 = sin(2 * w)
        val nr = c[off] + c[off + 1] * c1 + c[off + 2] * c2
        val ni = -(c[off + 1] * s1 + c[off + 2] * s2)
        val dr = 1.0 + c[off + 3] * c1 + c[off + 4] * c2
        val di = -(c[off + 3] * s1 + c[off + 4] * s2)
        val num = nr * nr + ni * ni
        val den = dr * dr + di * di
        return 10.0 * log10(maxOf(num, 1e-30) / maxOf(den, 1e-30))
    }

    // A curva inteira (sem a pre-amplificacao): bandas[10] + graves + agudos, em dB.
    fun curvaDb(bandas: DoubleArray, graves: Double, agudos: Double, f: Double, fs: Double): Double {
        val c = DoubleArray(5)
        var t = 0.0
        for (i in 0 until FILTROS) {
            val db = when (i) { GRAVES -> graves; AGUDOS -> agudos; else -> bandas[i] }
            if (db == 0.0) continue
            coeficientes(tipo(i), freq(i), db, fs, c, 0)
            t += respostaDb(c, 0, f, fs)
        }
        return t
    }

    fun linear(db: Double): Double = 10.0.pow(db / 20.0)

    // O joelho do limitador (-1 dBFS) e a curva acima dele: continua, com
    // inclinacao 1 no joelho, monotona e sem nunca passar de 1.
    const val JOELHO = 0.8912509f
    fun suave(x: Float): Float {
        val a = abs(x)
        if (a <= JOELHO) return x
        val faixa = 1f - JOELHO
        val c = JOELHO + faixa * tanh((a - JOELHO) / faixa)
        return if (x < 0f) -c else c
    }

    // PREDEFINICOES (a mesma tabela de src/someq.c): bandas, graves, agudos.
    val PRESETS: Array<IntArray> = arrayOf(
        intArrayOf(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),           // Plano
        intArrayOf(7, 6, 5, 3, 1, 0, 0, 0, 0, 0, 7, 0),           // Reforco de graves
        intArrayOf(-2, -2, -1, 1, 3, 4, 4, 2, 0, -1, 0, 2),       // Voz
        intArrayOf(5, 4, 2, -1, -2, -1, 2, 4, 5, 5, 4, 4),        // Rock
        intArrayOf(-1, 1, 3, 4, 3, 0, -1, -1, 1, 2, 1, 1),        // Pop
        intArrayOf(4, 3, 2, 1, 0, 0, -1, 1, 2, 3, 2, 2),          // Classica
        intArrayOf(3, 2, 1, 0, -1, -1, 0, 1, 1, 0, 2, 0),         // Noite
    )

    // Normalizacao: o RMS que a musica busca e o quanto ela pode mexer.
    const val NORM_ALVO = 0.158      // -16 dBFS RMS
    const val NORM_MAX_DB = 6.0
    const val NORM_MIN_DB = -9.0
    const val NORM_INICIO_DB = -6.0  // a song never heard before: where most music lands
    const val NORM_SILENCIO = 0.003  // -50 dBFS: abaixo disso nao mede

    // The gain that brings a song of this level (dBFS RMS) to the target.
    fun normGanho(nivel: Double) = (20.0 * log10(NORM_ALVO) - nivel).coerceIn(NORM_MIN_DB, NORM_MAX_DB)

    // Coeficiente de um filtro de um polo com constante de tempo `seg` a `fs`.
    fun polo(seg: Double, fs: Double): Double = 1.0 - exp(-1.0 / (seg * fs))
}

// O que o C mandou (NvPlayer.som): o estado vale para o player inteiro e e lido
// a cada buffer pelo processador (sem reconfigurar o sink).
object SomAjuste {
    const val EQ = 0
    const val PREAMP = 1
    const val BANDA0 = 2
    const val GRAVES = 12
    const val AGUDOS = 13
    const val LIMITADOR = 14
    const val REFORCO = 15
    const val NORMALIZAR = 16
    const val PULAR_SILENCIO = 17
    const val MUSICA = 18            // which song (0 = none): one volume per song
    const val N = 19

    // Dez avos de dB nos campos de ganho; 0/1 nos demais.
    @Volatile var atual = IntArray(N)
        private set
    @Volatile var geracao = 0
        private set

    fun definir(v: IntArray) {
        val c = IntArray(N)
        for (i in 0 until minOf(N, v.size)) c[i] = v[i]
        for (i in intArrayOf(PREAMP, GRAVES, AGUDOS)) c[i] = c[i].coerceIn(-120, 120)
        for (i in 0 until EqMath.BANDAS) c[BANDA0 + i] = c[BANDA0 + i].coerceIn(-120, 120)
        c[REFORCO] = c[REFORCO].coerceIn(0, 120)
        atual = c
        geracao++
    }

    fun pularSilencio() = atual[PULAR_SILENCIO] != 0

    // Ha algo a fazer com estes valores (fora o ganho F07)?
    fun ativo(c: IntArray): Boolean {
        if (c[REFORCO] != 0 || c[NORMALIZAR] != 0) return true
        if (c[EQ] == 0) return false
        if (c[PREAMP] != 0 || c[GRAVES] != 0 || c[AGUDOS] != 0) return true
        for (i in 0 until EqMath.BANDAS) if (c[BANDA0 + i] != 0) return true
        return false
    }
}

// How loud each song is (dBFS RMS of the whole song), learned while it plays, so
// the next time it starts at its own volume. Only numbers: a hash and a level.
object NivelMusicas {
    private const val MAX = 2000
    const val MIN_SEG = 45          // less than this is not the song yet
    private class Nivel(val db: Double, val seg: Int)
    private val mapa = object : LinkedHashMap<Int, Nivel>(64, 0.75f, true) {
        override fun removeEldestEntry(e: MutableMap.MutableEntry<Int, Nivel>?) = size > MAX
    }
    @Volatile var mudou = false
        private set

    @Synchronized fun ler(musica: Int): Double? {
        if (musica == 0) return null
        val n = mapa[musica] ?: return null
        return if (n.seg >= MIN_SEG) n.db else null
    }
    @Synchronized fun guardar(musica: Int, db: Double, seg: Int) {
        if (musica == 0) return
        val n = mapa[musica]
        if (n != null && n.seg >= seg) return
        mapa[musica] = Nivel(db, seg)
        if (seg >= MIN_SEG) mudou = true
    }
    @Synchronized fun texto(): String {
        mudou = false
        return mapa.entries.filter { it.value.seg >= MIN_SEG }
            .joinToString("\n") { "${it.key} ${(it.value.db * 100).toInt()} ${it.value.seg}" }
    }
    @Synchronized fun carregar(t: String) {
        for (l in t.lineSequence()) {
            val p = l.split(' ')
            if (p.size != 3) continue
            val k = p[0].toIntOrNull() ?: continue
            val d = p[1].toIntOrNull() ?: continue
            val s = p[2].toIntOrNull() ?: continue
            if (!mapa.containsKey(k)) mapa[k] = Nivel(d / 100.0, s)
        }
    }
    @Synchronized fun limpar() { mapa.clear(); mudou = false }
}

// A CADEIA DE UM SINK: estados por canal, valores atuais andando ate o alvo.
// Processa quadros intercalados em float (-1..1), no lugar.
class SomCadeia(val canais: Int, val taxa: Int) {
    private val fs = taxa.toDouble()
    private val coef = DoubleArray(EqMath.FILTROS * 5)
    // Estados TDF-II: [filtro][canal][z1, z2].
    private val z = DoubleArray(EqMath.FILTROS * canais * 2)
    private val dbAtual = DoubleArray(EqMath.FILTROS)
    private val dbAlvo = DoubleArray(EqMath.FILTROS)
    private val ligado = BooleanArray(EqMath.FILTROS)
    private var ganhoAtual = 1.0
    private var ganhoAlvo = 1.0
    private var limitar = false
    private var envLim = 1.0
    private val soltaLim = EqMath.polo(0.15, fs)
    // Normalization: ONE volume per song. A song that was already heard starts and
    // stays at its own gain; a new one starts at NORM_INICIO_DB and may only come
    // down, slowly, when it proves louder. It never follows the song up and down.
    private var normalizar = false
    private var musica = 0
    private var conhecida = false
    private var soma = 0.0          // sum of squares of the audible blocks
    private var medidos = 0L        // frames in that sum
    private var guardadoEm = 0L
    private var normDb = 0.0
    private var normAlvo = 0.0
    private var geracaoVista = -1

    companion object {
        const val BLOCO = 128
        const val PASSO_DB = 0.5
        // Um DC minusculo no estado: o filtro nunca decai ate os subnormais
        // (lentos no VFP de 32 bits sem flush-to-zero).
        const val ANTI_SUB = 1e-25
    }

    // O que o C mandou -> alvos. `extra` = ganho linear de fora (F07, >= 1).
    fun alvos(c: IntArray) {
        val eq = c[SomAjuste.EQ] != 0
        for (i in 0 until EqMath.FILTROS) {
            val d = when (i) {
                EqMath.GRAVES -> c[SomAjuste.GRAVES]
                EqMath.AGUDOS -> c[SomAjuste.AGUDOS]
                else -> c[SomAjuste.BANDA0 + i]
            }
            dbAlvo[i] = if (eq) d / 10.0 else 0.0
        }
        val pre = if (eq) c[SomAjuste.PREAMP] / 10.0 else 0.0
        ganhoAlvo = EqMath.linear(pre + c[SomAjuste.REFORCO] / 10.0)
        limitar = c[SomAjuste.LIMITADOR] != 0 || c[SomAjuste.REFORCO] != 0
        val liga = c[SomAjuste.NORMALIZAR] != 0
        if (liga && (!normalizar || c[SomAjuste.MUSICA] != musica)) {
            val primeira = !normalizar && medidos == 0L && ganhoAtual == 1.0
            musica = c[SomAjuste.MUSICA]
            soma = 0.0; medidos = 0L; guardadoEm = 0L
            val nivel = NivelMusicas.ler(musica)
            conhecida = nivel != null
            normAlvo = if (nivel != null) EqMath.normGanho(nivel) else EqMath.NORM_INICIO_DB
            if (primeira || normalizar) normDb = normAlvo   // between songs, not in the middle of one
        }
        normalizar = liga
    }

    // Ainda ha movimento (ou algo ligado)? Falso = pode voltar ao atalho.
    fun ocupada(): Boolean {
        if (normalizar || normDb != 0.0) return true
        if (ganhoAtual != ganhoAlvo || ganhoAtual != 1.0) return true
        for (i in 0 until EqMath.FILTROS) if (dbAtual[i] != 0.0 || dbAlvo[i] != 0.0) return true
        return false
    }

    fun atualizarSePreciso(c: IntArray, g: Int) {
        if (g != geracaoVista) { geracaoVista = g; alvos(c) }
    }

    // Seek/flush: so os estados (os valores continuam).
    fun zerarEstados() { z.fill(0.0); envLim = 1.0 }

    private fun andar() {
        for (i in 0 until EqMath.FILTROS) {
            val alvo = dbAlvo[i]
            var d = dbAtual[i]
            if (d == alvo) continue
            val dif = alvo - d
            d = if (abs(dif) <= PASSO_DB) alvo else d + (if (dif > 0) PASSO_DB else -PASSO_DB)
            dbAtual[i] = d
            val estava = ligado[i]
            ligado[i] = d != 0.0
            if (ligado[i]) {
                EqMath.coeficientes(EqMath.tipo(i), EqMath.freq(i), d, fs, coef, i * 5)
                if (!estava) { val o = i * canais * 2; for (k in 0 until canais * 2) z[o + k] = 0.0 }
            }
        }
    }

    // Processa `quadros` quadros de `buf` (intercalado). `extra`: ganho F07 (>= 1).
    fun processar(buf: FloatArray, quadros: Int, extra: Float) {
        var q = 0
        while (q < quadros) {
            val n = minOf(BLOCO, quadros - q)
            andar()
            // O ganho deste bloco vai em rampa ate o alvo (+ normalizacao).
            val alvoBloco = ganhoAlvo * EqMath.linear(normDb)
            val g0 = ganhoAtual
            val passo = (alvoBloco - g0) / n
            val lim = limitar || extra > 1f || normDb > 0.0
            var quad = 0.0
            for (k in 0 until n) {
                val base = (q + k) * canais
                val g = g0 + passo * (k + 1)
                var pico = 0.0
                for (ch in 0 until canais) {
                    var x = buf[base + ch].toDouble() + ANTI_SUB
                    for (f in 0 until EqMath.FILTROS) {
                        if (!ligado[f]) continue
                        val o = f * 5
                        val zi = (f * canais + ch) * 2
                        val y = coef[o] * x + z[zi]
                        z[zi] = coef[o + 1] * x - coef[o + 3] * y + z[zi + 1]
                        z[zi + 1] = coef[o + 2] * x - coef[o + 4] * y
                        x = y
                    }
                    if (normalizar) quad += x * x
                    x *= g * extra
                    val ax = abs(x)
                    if (ax > pico) pico = ax
                    buf[base + ch] = x.toFloat()
                }
                if (lim) {
                    // Envelope de pico: ataque imediato, soltura lenta.
                    val alvoEnv = if (pico > EqMath.JOELHO) EqMath.JOELHO / pico else 1.0
                    envLim = if (alvoEnv < envLim) alvoEnv else envLim + (1.0 - envLim) * soltaLim
                    if (envLim < 1.0 || pico > EqMath.JOELHO) {
                        val e = envLim.toFloat()
                        for (ch in 0 until canais) buf[base + ch] = EqMath.suave(buf[base + ch] * e)
                    }
                }
            }
            ganhoAtual = alvoBloco
            if (normalizar) medir(quad / (n * canais), n) else if (normDb != 0.0) {
                // Normalizacao desligada: o ganho dela volta a 0 dB devagar.
                normDb = if (abs(normDb) < 0.05) 0.0 else normDb * 0.97
            }
            q += n
        }
    }

    // Measures the whole song and walks to its gain (3 dB/s at most).
    private fun medir(msBloco: Double, n: Int) {
        val passo = 3.0 * n / fs
        normDb += (normAlvo - normDb).coerceIn(-passo, passo)
        if (msBloco < EqMath.NORM_SILENCIO * EqMath.NORM_SILENCIO) return   // silence does not count
        soma += msBloco * n
        medidos += n
        if (medidos - guardadoEm < taxa * 5L) return                          // every 5 s of music
        guardadoEm = medidos
        val nivel = 10.0 * log10(maxOf(soma / medidos, 1e-12))
        NivelMusicas.guardar(musica, nivel, (medidos / taxa).toInt())
        if (conhecida) return
        val g = EqMath.normGanho(nivel)
        if (g < normAlvo - 1.0) normAlvo = g                                  // louder than expected: down only
    }

    // Para o teste: o dB atual de um filtro e o ganho atual.
    fun dbDe(filtro: Int) = dbAtual[filtro]
    fun normalizacaoDb() = normDb
}
