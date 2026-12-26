// O cartao de novidades do Nuvio Legacy+ sobre a 2.0.9 (o da 2.0.9 de cima
// continua em 209.inc). As frases sao as do capitulo Legacy+ do Guia de uso
// (as mesmas chaves de traducao), e as cenas sao as do kit das previas dos
// Ajustes (ajustes_cena_legacy): o mesmo desenho que o guia mostra, sobre uma
// arte do pacote apagada (o fundo desfocado do cartao vem da terceira).
static const int ARTES_209LP[] = { 2, 4, 7, 9 };
static void visualLp(GfxRect p, float a, int qual) {
  float w = p.w - 48.0f, h = w * 9.0f / 16.0f, y = p.y + (p.h - 140.0f - h) * 0.5f;
  if (y < p.y + 24.0f) y = p.y + 24.0f;
  novArte(ARTES_209LP[qual % 4], p, PV_RAIO, .45f * a);
  gfx_rect(p, 0, GFX_VEU_CARD, 0, 0, 0, PV_RAIO / p.h, .025f, .03f, .045f, a);
  ajustes_cena_legacy(qual, p.x + 24.0f, y, w, a);
}
static void visualLpPartida(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_PARTIDA); }
static void visualLpTube(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_TUBE); }
static void visualLpSkins(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_SKINS); }
static void visualLpMaquinas(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_MAQUINAS); }
static void visualLpPipeline(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_PIPELINE); }
static void visualLpCelular(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_CELULAR); }
static void visualLpIdiomas(GfxRect p, float t, float a) { (void)t; visualLp(p, a, AJ_CENA_IDIOMAS); }

#define NOV_LP_ANDROID (NOV_ANDROID | NOV_OUTRAS)
static const NovItem ITENS_209LP[] = {
  { .grupo = "Destaques", .icone = "aj_chart-column", .nome = "Central do jogo",
    .frase = "OK num jogo abre a Central: links para assistir, lances, estatísticas, informações e melhores momentos.", .linhas = 5 },
  { .icone = "aj_list-video", .nome = "Página do vídeo",
    .frase = "O vídeo toca na página dele, com A seguir, comentários e detalhes ao lado. OK abre em tela cheia e Para baixo volta para a página. Na página, Voltar deixa o vídeo no canto.", .linhas = 6, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_music", .nome = "LegacyMusic Studio 2",
    .frase = "Música com fila, rádio e letras sincronizadas. O Tocando agora tem cinco visuais: Padrão, Vinil, Pôster, Fita e Hardware.", .linhas = 5, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_cassette-tape", .nome = "Modo Hardware",
    .frase = "A música toca num aparelho: toca-fitas, gravador de rolo, toca-discos ou rádio portátil. Os ponteiros e os rolos andam com o som.", .linhas = 5, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_audio-lines", .nome = "Caminho do áudio e Hi-Res",
    .frase = "O Caminho do áudio mostra o som da fonte à saída, com uma nota de fidelidade. A biblioteca local toca FLAC, ALAC, AIFF e outros formatos Hi-Res.", .linhas = 5, .plataformas = NOV_LP_ANDROID },
  { .grupo = "Mais novidades", .icone = "aj_puzzle", .nome = "Addons de música",
    .frase = "Mais lugares para procurar uma música. Eles são perguntados primeiro, na sua ordem, e o YouTube Music toca o que eles não têm. Para uma música só, use Tocar de no menu dela.", .linhas = 6, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_layout-dashboard", .nome = "Multiview",
    .frase = "Até quatro canais na tela ao mesmo tempo. Segure OK num canal do guia ou num link da Arena para adicionar. OK escolhe o som, e segurar OK abre as opções.", .linhas = 6, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_circle-dot", .nome = "Gravações",
    .frase = "Grave pelo botão Gravar do player ou segure OK num programa do guia para gravar ou agendar. Os arquivos ficam neste aparelho, e os agendamentos só gravam com o app aberto.", .linhas = 6, .plataformas = NOV_LP_ANDROID },
  { .icone = "aj_server", .nome = "Canais gratuitos (iptv-org)",
    .frase = "Listas públicas e gratuitas por país, categoria ou idioma. Cada lista escolhida vira uma conta M3U no guia, até 6 ao mesmo tempo. Alguns canais podem não abrir.", .linhas = 6 },
  { .icone = "aj_smartphone", .nome = "Código rápido e celular pareado",
    .frase = "O Código rápido usa sempre o mesmo endereço e um PIN novo de 4 dígitos. Um celular pareado digita direto no campo aberto na TV.", .linhas = 5 },
  { .icone = "aj_search", .nome = "Buscar na Arena",
    .frase = "A lupa ao lado dos ajustes filtra a Agenda e o Ao vivo por time ou liga.", .linhas = 4 },
  { .icone = "aj_languages", .nome = "Filipino e coreano",
    .frase = "O app agora também fala filipino e coreano.", .linhas = 3 },
  { .icone = "aj_compass", .nome = "Guia do Legacy+",
    .frase = "Em Ajustes › Sobre e ajuda › Guia de uso, o capítulo Legacy+ explica cada recurso com um exemplo animado.", .linhas = 5 },
};
static const NovCena CENAS_209LP[] = {
  { "Destaques", "Central do jogo", visualLpPartida, 6.0f, 0 },
  { "Destaques", "Página do vídeo", visualLpTube, 6.0f, NOV_LP_ANDROID },
  { "Destaques", "LegacyMusic Studio 2", visualLpSkins, 9.0f, NOV_LP_ANDROID },
  { "Destaques", "Modo Hardware", visualLpMaquinas, 9.0f, NOV_LP_ANDROID },
  { "Destaques", "Caminho do áudio e Hi-Res", visualLpPipeline, 5.5f, NOV_LP_ANDROID },
  { "Mais novidades", "Código rápido e celular pareado", visualLpCelular, 6.0f, 0 },
  { "Mais novidades", "Filipino e coreano", visualLpIdiomas, 6.0f, 0 },
};
static const NovConteudo NOV_ATUAL = {
  .versao = "2.0.9 Legacy+", .arquivo = "novidades-209-legacyplus.txt",
  .subtitulo = NULL,
  .itens = ITENS_209LP, .nItens = (int)(sizeof ITENS_209LP / sizeof *ITENS_209LP),
  .cenas = CENAS_209LP, .nCenas = (int)(sizeof CENAS_209LP / sizeof *CENAS_209LP),
  .artes = ARTES_209LP, .nArtes = 4,
};
