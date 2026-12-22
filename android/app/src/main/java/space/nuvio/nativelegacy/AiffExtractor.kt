package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.MimeTypes
import androidx.media3.extractor.Extractor
import androidx.media3.extractor.ExtractorInput
import androidx.media3.extractor.ExtractorOutput
import androidx.media3.extractor.PositionHolder
import androidx.media3.extractor.SeekMap
import androidx.media3.extractor.SeekPoint
import androidx.media3.extractor.TrackOutput

// AIFF / AIFF-C NA LEGACYMUSIC (Studio 2, Hi-Res: AIFF, MKA e ALAC, 22/12/2026).
// O Media3 1.8 nao tem extrator de AIFF (so WAV), entao a biblioteca achava o
// arquivo e o player nao abria. Este le o FORM/AIFF(C): COMM (canais, quadros,
// bits, taxa em ponto flutuante de 80 bits) e SSND (o PCM), e entrega PCM cru:
// AIFF e AIFF-C "NONE"/"twos" sao big-endian; AIFF-C "sowt" e little-endian.
// 16/24/32 bits; 8 bits (com sinal no AIFF, sem sinal no Media3) e os
// comprimidos do AIFF-C (fl32, ima4...) ficam de fora: o sniff diz nao e outro
// extrator (ou o erro de formato) fica com o arquivo. Seek por quadro.
class AiffExtractor : Extractor {
    private lateinit var saida: ExtractorOutput
    private lateinit var faixa: TrackOutput
    private var pronto = false
    private var canais = 0
    private var taxa = 0
    private var bits = 0
    private var pcm = C.ENCODING_INVALID
    private var bytesQuadro = 0
    private var inicioDados = 0L
    private var fimDados = 0L
    private var amostraIni = -1L   // posicao do primeiro byte da amostra em montagem
    private var pendente = 0       // bytes ja entregues a faixa e ainda sem metadados
    private var alvo = 0           // ~100 ms de audio por amostra

    override fun sniff(input: ExtractorInput): Boolean {
        val b = ByteArray(12)
        if (!input.peekFully(b, 0, 12, true)) return false
        val form = String(b, 0, 4, Charsets.ISO_8859_1)
        val tipo = String(b, 8, 4, Charsets.ISO_8859_1)
        return form == "FORM" && (tipo == "AIFF" || tipo == "AIFC")
    }

    override fun init(output: ExtractorOutput) {
        saida = output
        faixa = output.track(0, C.TRACK_TYPE_AUDIO)
        output.endTracks()
    }

    private fun u32(b: ByteArray, o: Int): Long =
        ((b[o].toLong() and 0xFF) shl 24) or ((b[o + 1].toLong() and 0xFF) shl 16) or
            ((b[o + 2].toLong() and 0xFF) shl 8) or (b[o + 3].toLong() and 0xFF)

    private fun u16(b: ByteArray, o: Int): Int = ((b[o].toInt() and 0xFF) shl 8) or (b[o + 1].toInt() and 0xFF)

    // Ponto flutuante estendido de 80 bits (IEEE 754, big-endian) -> Hz.
    private fun taxaDe(b: ByteArray, o: Int): Int {
        val exp = (((b[o].toInt() and 0x7F) shl 8) or (b[o + 1].toInt() and 0xFF)) - 16383
        var mant = 0L
        for (i in 0 until 8) mant = (mant shl 8) or (b[o + 2 + i].toLong() and 0xFF)
        if (mant == 0L || exp < 0 || exp > 63) return 0
        // So o alto da mantissa importa para taxas de audio (inteiras).
        return ((mant ushr 1).toDouble() * Math.pow(2.0, (exp - 62).toDouble())).toInt()
    }

    private fun lerCabecalho(input: ExtractorInput): Boolean {
        val cab = ByteArray(12)
        input.readFully(cab, 0, 12)
        val aifc = String(cab, 8, 4, Charsets.ISO_8859_1) == "AIFC"
        var compressao = "NONE"
        var comm = false
        val h = ByteArray(8)
        while (true) {
            if (!input.readFully(h, 0, 8, true)) return false
            val id = String(h, 0, 4, Charsets.ISO_8859_1)
            val tam = u32(h, 4)
            when (id) {
                "COMM" -> {
                    val n = tam.toInt().coerceIn(18, 256)
                    val c = ByteArray(n)
                    input.readFully(c, 0, n)
                    if (tam > n) input.skipFully((tam - n).toInt())
                    canais = u16(c, 0)
                    bits = u16(c, 6)
                    taxa = taxaDe(c, 8)
                    if (aifc && n >= 22) compressao = String(c, 18, 4, Charsets.ISO_8859_1)
                    comm = true
                    if (tam % 2 == 1L) input.skipFully(1)
                }
                "SSND" -> {
                    if (!comm) return false
                    val o = ByteArray(8)
                    input.readFully(o, 0, 8)
                    val desloc = u32(o, 0)
                    if (desloc > 0) input.skipFully(desloc.toInt())
                    inicioDados = input.position
                    val tamDados = tam - 8 - desloc
                    fimDados = if (input.length != C.LENGTH_UNSET.toLong() && inicioDados + tamDados > input.length)
                        input.length else inicioDados + tamDados
                    break
                }
                else -> input.skipFully((tam + (tam and 1L)).toInt())
            }
        }
        val le = compressao == "sowt"
        if (compressao != "NONE" && compressao != "twos" && !le) return false
        pcm = when (bits) {
            16 -> if (le) C.ENCODING_PCM_16BIT else C.ENCODING_PCM_16BIT_BIG_ENDIAN
            24 -> if (le) C.ENCODING_PCM_24BIT else C.ENCODING_PCM_24BIT_BIG_ENDIAN
            32 -> if (le) C.ENCODING_PCM_32BIT else C.ENCODING_PCM_32BIT_BIG_ENDIAN
            else -> C.ENCODING_INVALID
        }
        if (pcm == C.ENCODING_INVALID || canais <= 0 || taxa <= 0) return false
        bytesQuadro = canais * bits / 8
        alvo = maxOf(bytesQuadro, (taxa / 10) * bytesQuadro)
        faixa.format(
            Format.Builder()
                .setSampleMimeType(MimeTypes.AUDIO_RAW)
                .setContainerMimeType(MimeTypes.AUDIO_RAW)
                .setChannelCount(canais)
                .setSampleRate(taxa)
                .setPcmEncoding(pcm)
                .setAverageBitrate(taxa * bytesQuadro * 8)
                .setMaxInputSize(alvo)
                .build()
        )
        val quadros = (fimDados - inicioDados) / bytesQuadro
        val duracaoUs = quadros * C.MICROS_PER_SECOND / taxa
        saida.seekMap(object : SeekMap {
            override fun isSeekable() = true
            override fun getDurationUs() = duracaoUs
            override fun getSeekPoints(timeUs: Long): SeekMap.SeekPoints {
                val q = (timeUs * taxa / C.MICROS_PER_SECOND).coerceIn(0L, maxOf(0L, quadros - 1))
                return SeekMap.SeekPoints(SeekPoint(q * C.MICROS_PER_SECOND / taxa, inicioDados + q * bytesQuadro))
            }
        })
        pronto = true
        return true
    }

    override fun read(input: ExtractorInput, seekPosition: PositionHolder): Int {
        if (!pronto) {
            if (!lerCabecalho(input)) throw androidx.media3.common.ParserException.createForUnsupportedContainerFeature("AIFF: formato nao suportado")
            return Extractor.RESULT_CONTINUE
        }
        if (amostraIni < 0) { amostraIni = input.position; pendente = 0 }
        val resta = fimDados - input.position
        if (resta <= 0) { soltar(); return Extractor.RESULT_END_OF_INPUT }
        val n = faixa.sampleData(input, minOf((alvo - pendente).toLong(), resta).toInt(), true)
        if (n == C.RESULT_END_OF_INPUT) { soltar(); return Extractor.RESULT_END_OF_INPUT }
        pendente += n
        if (pendente >= alvo) soltar()
        return Extractor.RESULT_CONTINUE
    }

    // Fecha a amostra em montagem (so quadros inteiros: o resto e da proxima).
    private fun soltar() {
        if (amostraIni < 0 || pendente <= 0) return
        val inteiros = pendente - pendente % bytesQuadro
        if (inteiros > 0) {
            val quadro = (amostraIni - inicioDados) / bytesQuadro
            faixa.sampleMetadata(quadro * C.MICROS_PER_SECOND / taxa, C.BUFFER_FLAG_KEY_FRAME, inteiros, pendente - inteiros, null)
        }
        amostraIni += inteiros
        pendente -= inteiros
    }

    override fun seek(position: Long, timeUs: Long) {
        amostraIni = -1L
        pendente = 0
    }

    override fun release() {}
}
