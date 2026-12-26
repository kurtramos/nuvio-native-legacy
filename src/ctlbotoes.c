// See ctlbotoes.h.
#include "ctlbotoes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int rem, ctx, tecla, segurar, acao; } Mapa;
static BtRemoto rem[BT_REMOTOS];
static int nRem;
static Mapa mapa[360];
static int nMapa, mudou;
static struct { int viva, dono, tecla, crua, ctx, feita, espera, adiada; unsigned em; } p;   // the button being held

// The key is what goes to the file: never rename, only append.
static const struct { const char *chave, *nome, *icone, *sobre; unsigned ctx; } ACAO[BA_N] = {
#define H 1u
#define P 2u
#define G 4u
  [BA_PADRAO]     = { "padrao", "Padrão", "aj_rotate-ccw", "O que este botão sempre fez.", H | P | G },
  [BA_NADA]       = { "nada", "Nada", "aj_ban", "O botão não faz nada.", H | P | G },
  [BA_CONTINUAR]  = { "continuar", "O que ver depois", "aj_play", "Abre o Continuar assistindo por cima do vídeo. O que está passando guarda o ponto.", P },
  [BA_FAIXAS]     = { "faixas", "Áudio e legendas", "aj_captions", "Troca o áudio ou as legendas sem sair do vídeo.", P | G },
  [BA_CENA]       = { "cena", "Marcar esta cena", "aj_bookmark", "Guarda este momento para achar depois.", P },
  [BA_PROXIMO]    = { "proximo", "Próximo episódio", "aj_skip-forward", "Vai para o próximo episódio.", P },
  [BA_ESTAT]      = { "estat", "Dados do vídeo", "aj_activity", "Mostra resolução, formato e memória do vídeo.", P | G },
  [BA_ASPECTO]    = { "aspecto", "Proporção da imagem", "aj_maximize", "Troca entre imagem inteira, com zoom e esticada.", P | G },
  [BA_OPCOES]     = { "opcoes", "Controles do player", "aj_sliders-horizontal", "Mostra os controles do vídeo.", P | G },
  [BA_PAUSA]      = { "pausa", "Pausar e continuar", "aj_pause", "Pausa o vídeo e continua.", H | P | G },
  [BA_SALTO]      = { "salto", "Pular para 10% a 90%", "aj_fast-forward", "O 5 leva ao meio do filme e o 9 quase ao fim.", P },
  [BA_BUSCA]      = { "busca", "Busca", "aj_search", "Abre a busca.", H | G },
  [BA_VOZ]        = { "voz", "Busca por voz", "aj_mic", "Abre a busca já ouvindo você.", H | G },
  [BA_INICIO]     = { "inicio", "Início", "aj_house", "Volta para o Início.", H | G },
  [BA_BIBLIOTECA] = { "biblioteca", "Biblioteca", "aj_library", "Abre a sua biblioteca.", H },
  [BA_EXPLORAR]   = { "explorar", "Explorar", "aj_compass", "Abre o Explorar.", H },
  [BA_GUIA]       = { "guia", "Guia de TV", "aj_tv-minimal-play", "Abre o Guia de TV.", H | G },
  [BA_ARENA]      = { "arena", "Legacy Arena", "aj_trophy", "Abre os jogos do dia.", H },
  [BA_TUBE]       = { "tube", "LegacyTube", "aj_video", "Abre o LegacyTube.", H },
  [BA_MUSICA]     = { "musica", "LegacyMusic", "aj_music", "Abre a LegacyMusic.", H },
  [BA_AVISOS]     = { "avisos", "Salvos e avisos", "aj_bell", "Abre os seus salvos e os avisos.", H },
  [BA_AJUSTES]    = { "ajustes", "Ajustes", "aj_settings", "Abre os Ajustes.", H },
  [BA_MINIGUIA]   = { "miniguia", "Mini guia de canais", "aj_list-video", "Mostra os canais por cima do vídeo.", G },
  [BA_ULTIMO]     = { "ultimo", "Último canal", "aj_undo-2", "Volta para o canal de antes.", G },
  [BA_GRAVAR]     = { "gravar", "Gravar", "aj_circle-dot", "Começa e para a gravação do canal.", G },
  [BA_FAVORITO]   = { "favorito", "Favoritar canal", "aj_star", "Põe ou tira o canal dos favoritos.", G },
  [BA_ESPORTES]   = { "esportes", "Esportes", "aj_trophy", "Abre a aba Esportes do Guia de TV.", G },
  [BA_MULTIVIEW]  = { "multiview", "Multiview", "aj_layout-grid", "Abre vários canais ao mesmo tempo.", G },
  [BA_RECARREGAR] = { "recarregar", "Recarregar guia", "aj_refresh-cw", "Baixa a lista de canais de novo.", G },
  [BA_CENTRAL]    = { "central", "Central de controle", "aj_panel-right", "Abre a central de controle.", H | P | G },
  [BA_REGISTRO]   = { "registro", "Abrir o registro", "aj_scroll-text", "Mostra o registro do app, para achar problemas.", H | P | G },
#undef H
#undef P
#undef G
};
const char *bt_acao_nome(int a) { return a >= 0 && a < BA_N ? ACAO[a].nome : ""; }
const char *bt_acao_icone(int a) { return a >= 0 && a < BA_N ? ACAO[a].icone : ""; }
const char *bt_acao_sobre(int a) { return a >= 0 && a < BA_N ? ACAO[a].sobre : ""; }
int bt_acao_serve(int a, int ctx, int tecla) {
  if (a < 0 || a >= BA_N || ctx < 0 || ctx >= BT_CTX_N || !(ACAO[a].ctx & (1u << ctx))) return 0;
  return a != BA_SALTO || tecla == BT_NUM;
}
static int acaoDe(const char *s) { for (int i = 0; i < BA_N; i++) if (!strcmp(ACAO[i].chave, s)) return i; return -1; }

// Android's key codes. The order is the order of the page.
static const struct { int k; const char *nome; short faz[BT_CTX_N]; } TECLA[] = {
  { 183, "Vermelho", { BA_REGISTRO, BA_REGISTRO, BA_REGISTRO } }, { 184, "Verde", { BA_REGISTRO, BA_REGISTRO, BA_REGISTRO } },
  { 185, "Amarelo", { BA_BUSCA, BA_CENA, BA_BUSCA } }, { 186, "Azul", { BA_AVISOS, BA_NADA, BA_MINIGUIA } },
  { 82, "Menu", { BA_GUIA, BA_NADA, BA_GUIA } }, { 172, "Guia", { BA_GUIA, BA_NADA, BA_GUIA } }, { 165, "Info", { BA_NADA, BA_ESTAT, BA_ESTAT } },
  { 174, "Marcador", { BA_AVISOS, BA_NADA, BA_MINIGUIA } }, { 170, "TV", { BA_NADA, BA_NADA, BA_NADA } }, { 232, "TV / Rádio", { BA_NADA, BA_NADA, BA_NADA } },
  { 130, "Gravar", { BA_NADA, BA_NADA, BA_GRAVAR } }, { 85, "Play / Pausa", { BA_PAUSA, BA_PAUSA, BA_PAUSA } }, { 126, "Play", { BA_PAUSA, BA_PAUSA, BA_PAUSA } },
  { 127, "Pausa", { BA_PAUSA, BA_PAUSA, BA_PAUSA } }, { 86, "Parar", { -1, -1, -1 } }, { 89, "Voltar vídeo", { -1, -1, -1 } }, { 90, "Avançar vídeo", { -1, -1, -1 } },
  { 88, "Anterior", { -1, -1, -1 } }, { 87, "Próximo", { -1, -1, -1 } }, { 166, "Canal +", { BA_AVISOS, -1, -1 } }, { 167, "Canal –", { BA_BUSCA, -1, -1 } },
  { 84, "Busca", { BA_VOZ, BA_NADA, BA_VOZ } }, { BT_NUM, "Números", { BA_NADA, -1, -1 } },
  { 175, "Legendas", { BA_NADA, BA_NADA, BA_NADA } }, { 222, "Áudio", { BA_NADA, BA_NADA, BA_NADA } }, { 176, "Ajustes", { BA_NADA, BA_NADA, BA_NADA } },
  { 178, "Entrada", { BA_NADA, BA_NADA, BA_NADA } }, { 229, "Último canal", { BA_NADA, BA_NADA, BA_NADA } }, { 173, "DVR", { BA_NADA, BA_NADA, BA_NADA } },
};
#define N_TECLA (int)(sizeof TECLA / sizeof *TECLA)
static int ordem(int k) { for (int i = 0; i < N_TECLA; i++) if (TECLA[i].k == k) return i; return N_TECLA + (k > BT_SEM_NOME ? 1 : 0); }
const char *bt_tecla_nome(int k, char *d, size_t n) {
  int i = ordem(k);
  if (i < N_TECLA) return TECLA[i].nome;
  if (k >= 131 && k <= 142) snprintf(d, n, "F%d", k - 130);
  else snprintf(d, n, "#%d", k >= BT_SEM_NOME ? k - BT_SEM_NOME : k);
  return d;
}
int bt_acao_padrao(int k, int ctx) { int i = ordem(k); return i < N_TECLA && ctx >= 0 && ctx < BT_CTX_N ? TECLA[i].faz[ctx] : BA_NADA; }
int bt_digito(int k) { return k >= 7 && k <= 16 ? k - 7 : k >= 144 && k <= 153 ? k - 144 : -1; }
int bt_grupo(int k) { return bt_digito(k) >= 0 ? BT_NUM : k; }

int bt_n(void) { return nRem; }
const BtRemoto *bt_remoto(int i) { return i >= 0 && i < nRem ? &rem[i] : NULL; }
int bt_achar(const char *nome) { for (int i = 0; nome && i < nRem; i++) if (!strcmp(rem[i].nome, nome)) return i; return -1; }
int bt_mudou(void) { int v = mudou; mudou = 0; return v; }
static void copia(char *d, size_t n, const char *s) {      // no tab or line end reaches the file
  size_t u = 0;
  for (; s && *s && u + 1 < n; s++) d[u++] = (unsigned char)*s < 32 ? ' ' : *s;
  d[u] = 0;
}
static int novo(const char *nome) {
  char limpo[64];
  int i;
  copia(limpo, sizeof limpo, nome);
  if (!limpo[0]) return -1;
  i = bt_achar(limpo);
  if (i >= 0) return i;
  if (nRem >= BT_REMOTOS) return -1;
  memset(&rem[nRem], 0, sizeof *rem);
  memcpy(rem[nRem].nome, limpo, sizeof limpo);
  return nRem++;
}
static void porTecla(int i, int k) {
  BtRemoto *r = &rem[i];
  int j;
  for (j = 0; j < r->nTeclas; j++) if (r->teclas[j] == k) return;
  if (r->nTeclas >= BT_TECLAS) return;
  for (j = r->nTeclas++; j > 0 && (ordem(r->teclas[j - 1]) > ordem(k) || (ordem(r->teclas[j - 1]) == ordem(k) && r->teclas[j - 1] > k)); j--) r->teclas[j] = r->teclas[j - 1];
  r->teclas[j] = k;
  mudou = 1;
}
int bt_ver(const char *nome, int k) {
  int antes = nRem, i = novo(nome);
  if (i < 0) return -1;
  if (nRem != antes) mudou = 1;
  if (k > 0) porTecla(i, bt_grupo(k));
  return i;
}
int bt_dono(int i) {
  for (int volta = 0; volta < 4 && i >= 0 && i < nRem; volta++) {
    int j;
    if (rem[i].modo != BT_IGUAL) return i;
    j = bt_achar(rem[i].igual);
    if (j < 0 || j == i) return i;
    i = j;
  }
  return i;
}
void bt_modo(int i, int modo, const char *igual) {
  int d;
  if (i < 0 || i >= nRem) return;
  if (modo == BT_IGUAL) {
    d = bt_achar(igual);
    if (d < 0 || d == i) return;
    // The other one followed this one: it stops, or both would point at each other.
    if (bt_dono(d) == i || rem[d].modo == BT_IGUAL) { rem[d].modo = BT_PROPRIO; rem[d].igual[0] = 0; }
    copia(rem[i].igual, sizeof rem[i].igual, igual);
  } else rem[i].igual[0] = 0;
  rem[i].modo = modo;
  mudou = 1; bt_soltar();
}
static int achar(int i, int ctx, int k, int s) {
  for (int m = 0; m < nMapa; m++) if (mapa[m].rem == i && mapa[m].ctx == ctx && mapa[m].tecla == k && mapa[m].segurar == s) return m;
  return -1;
}
int bt_job(int i, int ctx, int k, int s) { int m = achar(bt_dono(i), ctx, bt_grupo(k), !!s); return m < 0 ? BA_PADRAO : mapa[m].acao; }
void bt_definir(int i, int ctx, int k, int s, int a) {
  int m;
  i = bt_dono(i); k = bt_grupo(k); s = !!s;
  if (i < 0 || i >= nRem || k <= 0 || !bt_acao_serve(a, ctx, k)) return;
  // On hold "nothing" and "as always" are the same: a button nobody holds waits for nothing.
  if (s && a == BA_NADA) a = BA_PADRAO;
  m = achar(i, ctx, k, s);
  if (a == BA_PADRAO) { if (m >= 0) mapa[m] = mapa[--nMapa]; }
  else if (m >= 0) mapa[m].acao = a;
  else if (nMapa < (int)(sizeof mapa / sizeof *mapa)) mapa[nMapa++] = (Mapa){ i, ctx, k, s, a };
  porTecla(i, k);
  mudou = 1; bt_soltar();
}
int bt_mudados(int i, int k) {
  int n = 0, d = i < 0 ? -1 : bt_dono(i);
  for (int m = 0; m < nMapa; m++) n += (i < 0 || mapa[m].rem == d) && (k <= 0 || mapa[m].tecla == bt_grupo(k));
  return n;
}
void bt_repor(int i, int k) {
  int d = i < 0 ? -1 : bt_dono(i);
  for (int m = nMapa - 1; m >= 0; m--)
    if ((i < 0 || mapa[m].rem == d) && (k <= 0 || mapa[m].tecla == bt_grupo(k))) mapa[m] = mapa[--nMapa];
  if (k <= 0) for (int r = 0; r < nRem; r++) if (i < 0 || r == i) { rem[r].modo = BT_PROPRIO; rem[r].igual[0] = 0; }
  mudou = 1; bt_soltar();
}

void bt_ler(const char *t) {
  char l[400];
  nRem = nMapa = 0; memset(&p, 0, sizeof p);
  while (t && *t) {
    size_t k = strcspn(t, "\n");
    char *c[7], *q = l;
    int n = 0;
    snprintf(l, sizeof l, "%.*s", (int)k, t);
    t += k; if (*t) t++;
    l[strcspn(l, "\r")] = 0;
    while (n < 7) { c[n++] = q; q = strchr(q, '\t'); if (!q) break; *q++ = 0; }
    if (!strcmp(c[0], "R") && n >= 4) {
      int i = novo(c[1]), m = atoi(c[2]);
      if (i >= 0) { rem[i].modo = m == BT_IGUAL || m == BT_BASICO ? m : BT_PROPRIO; copia(rem[i].igual, sizeof rem[i].igual, c[3]); }
    } else if (!strcmp(c[0], "T") && n >= 3) {
      int i = bt_achar(c[1]);
      for (char *s = c[2]; i >= 0 && *s; ) { int v = (int)strtol(s, &s, 10); if (v > 0) porTecla(i, bt_grupo(v)); if (*s == ',') s++; else break; }
    } else if (!strcmp(c[0], "M") && n >= 6) {
      int i = bt_achar(c[1]), ctx = atoi(c[2]), v = atoi(c[3]), a = acaoDe(c[5]);
      if (i >= 0 && v > 0 && a > BA_PADRAO && bt_acao_serve(a, ctx, v) && achar(i, ctx, v, c[4][0] == 's') < 0 && nMapa < (int)(sizeof mapa / sizeof *mapa)) {
        mapa[nMapa++] = (Mapa){ i, ctx, v, c[4][0] == 's', a };
        porTecla(i, v);
      }
    }
  }
  for (int i = 0; i < nRem; i++) if (rem[i].modo == BT_IGUAL && bt_dono(i) == i) rem[i].modo = BT_PROPRIO;
  mudou = 0;
}
#define POR(...) do { int n_ = snprintf(d + u, n - u, __VA_ARGS__); if (n_ < 0 || (size_t)n_ >= n - u) { d[u] = 0; return 0; } u += (size_t)n_; } while (0)
int bt_escrever(char *d, size_t n) {
  size_t u = 0;
  if (!n) return 0;
  d[0] = 0;
  POR("V\t1\n");
  for (int i = 0; i < nRem; i++) {
    POR("R\t%s\t%d\t%s\n", rem[i].nome, rem[i].modo, rem[i].igual);
    if (!rem[i].nTeclas) continue;
    POR("T\t%s\t", rem[i].nome);
    for (int j = 0; j < rem[i].nTeclas; j++) POR("%s%d", j ? "," : "", rem[i].teclas[j]);
    POR("\n");
  }
  for (int m = 0; m < nMapa; m++) POR("M\t%s\t%d\t%d\t%c\t%s\n", rem[mapa[m].rem].nome, mapa[m].ctx, mapa[m].tecla, mapa[m].segurar ? 's' : 'p', ACAO[mapa[m].acao].chave);
  return 1;
}
void bt_presos(char *d, size_t n) {
  size_t u = 0;
  if (!n) return;
  d[0] = 0;
  for (int i = 0; i < nRem; i++) {
    int w = bt_dono(i);
    if (rem[i].modo == BT_BASICO || rem[w].modo == BT_BASICO) { int k = snprintf(d + u, n - u, "%s\t*\n", rem[i].nome); if (k < 0 || (size_t)k >= n - u) { d[u] = 0; return; } u += (size_t)k; continue; }
    for (int m = 0; m < nMapa; m++) {
      int ja = 0, num = mapa[m].tecla == BT_NUM;
      if (mapa[m].rem != w) continue;
      for (int j = 0; j < m; j++) ja |= mapa[j].rem == w && mapa[j].tecla == mapa[m].tecla;
      if (ja) continue;
      for (int j = 0; j < (num ? 20 : 1); j++) {             // the digits, then the number pad
        int k = num ? (j < 10 ? 7 + j : 134 + j) : mapa[m].tecla, c = snprintf(d + u, n - u, "%s\t%d\n", rem[i].nome, k);
        if (c < 0 || (size_t)c >= n - u) { d[u] = 0; return; }
        u += (size_t)c;
      }
    }
  }
}

void bt_soltar(void) { memset(&p, 0, sizeof p); }
static BtSaida sai(int tipo, int acao, int tecla, int rep) { BtSaida s = { tipo, acao, tecla, rep }; return s; }
static BtSaida fazer(int acao, int crua, int rep) {
  if (acao == BA_PADRAO) return sai(BS_PADRAO_BAIXO, 0, crua, rep);
  return acao == BA_NADA || rep ? sai(BS_NADA, 0, crua, rep) : sai(BS_ACAO, acao, crua, 0);
}
BtSaida bt_evento(const char *nome, int crua, int baixo, int rep, int ctx, unsigned agora) {
  int i = bt_achar(nome), d = bt_dono(i), k = bt_grupo(crua), curto, longo;
  if (i < 0) return sai(baixo ? BS_PADRAO_BAIXO : BS_PADRAO_SOLTA, 0, crua, rep);
  if (rem[i].modo == BT_BASICO || rem[d].modo == BT_BASICO) return sai(BS_NADA, 0, crua, 0);
  if (!baixo) {
    BtSaida s = sai(BS_NADA, 0, crua, 0);
    if (!p.viva || p.crua != crua || p.dono != d) return s;
    if (p.espera && !p.feita) { s = fazer(bt_job(i, p.ctx, k, 0), crua, 0); if (s.tipo == BS_PADRAO_BAIXO) { p.espera = 0; p.adiada = 1; return s; } }
    else if (!p.espera) s = sai(BS_PADRAO_SOLTA, 0, crua, 0);
    p.viva = 0;
    return s;
  }
  if (rep && p.viva && p.crua == crua && (p.espera || p.feita)) return sai(BS_NADA, 0, crua, 1);
  curto = bt_job(i, ctx, k, 0); longo = bt_job(i, ctx, k, 1);
  if (!rep) { memset(&p, 0, sizeof p); p.viva = 1; p.dono = d; p.tecla = k; p.crua = crua; p.ctx = ctx; p.em = agora; }
  if (longo != BA_PADRAO) { p.espera = 1; return sai(BS_NADA, 0, crua, 0); }
  { BtSaida s = fazer(curto, crua, rep);
    if (s.tipo != BS_PADRAO_BAIXO) p.feita = 1, p.espera = 1;   // its release belongs to nobody
    return s; }
}
BtSaida bt_passo(int ctx, unsigned agora) {
  (void)ctx;
  // A short press that waited for a possible hold: the release follows one step later.
  if (p.viva && p.adiada) { int c = p.crua; p.viva = 0; return sai(BS_PADRAO_SOLTA, 0, c, 0); }
  if (p.viva && p.espera && !p.feita && agora - p.em >= BT_SEGURAR_MS) {
    int m = achar(p.dono, p.ctx, p.tecla, 1);
    p.feita = 1;
    if (m >= 0) return sai(BS_ACAO, mapa[m].acao, p.crua, 0);
  }
  return sai(BS_NADA, 0, 0, 0);
}
