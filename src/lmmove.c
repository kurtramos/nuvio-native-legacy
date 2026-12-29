// See lmmove.h.
#include "lmmove.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "lmfilme.h"
#include "lmnivel.h"
#include "lmusica.h"
#include "lmvisual.h"
#include "perfiltv.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lmmove_puro.inc"

// --- programs -----------------------------------------------------------------------------------
#define GRADE 32
static const char *const RUIDO =
  "float h(vec2 p){p=fract(p*vec2(123.34,345.45));p+=dot(p,p+34.345);return fract(p.x*p.y);}\n"
  "float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}\n";
// a, m and k are in both halves of the program: GL ES 2 wants the same precision in both, or it does not link
// (Mali-450 refuses; newer drivers let it pass). Hence MEDIO.
// t: seconds. T: t on the 16 s circle. a: strength. m: movement. k: beat. e: the part of the picture that is used.
static const char *const V_VIVA =
  "attribute vec2 p;uniform float t,T,sw;uniform MEDIO float a,m,k;uniform vec2 e;\n"
  "varying vec2 vU,vP,vA,vB;varying float vS;\n"
  "void main(){vec2 q=p-.5;float zm=1.-a*(.040+.024*sin(T));vec2 pan=a*.013*vec2(sin(T+.6),cos(T));\n"
  "if(m>.5){zm=1.-a*(.030+.012*sin(T));pan*=.35;}\n"
  "if(m>2.5){zm=1.-a*(.040+.024*sin(T));pan*=1./.35;}\n"
  "zm-=.030*k;vec2 u=q*zm+pan;\n"
  "if(m<.5||m>2.5)u-=q*a*.05*(1.-smoothstep(0.,.75,length(q)))*(.5+.5*sin(T*2.+1.));\n"
  "if(m>.5&&m<1.5){vec2 w=vec2(n(p*3.2+vec2(t*.16,0.)),n(p*3.2+vec2(7.,t*.14)))-.5;\n"
  "w+=.45*(vec2(n(p*7.5-t*.22),n(p*7.5+vec2(3.,t*.2)))-.5);\n"
  "float ed=smoothstep(0.,.14,min(min(p.x,1.-p.x),min(p.y,1.-p.y)));u+=a*.045*w*ed;}\n"
  "vU=.5+clamp(u,-.499,.499)*e;vP=p;vS=dot(q,vec2(.8762,.4819))-sw;\n"
  "vec2 c=p*4.2+1.6*vec2(n(p*2.6+t*.10),n(p*2.6+4.-t*.09));\n"
  "vA=(c*1.6+vec2(mod(t*.22,64.),-mod(t*.15,64.)))/64.;vB=(c*3.1-vec2(mod(t*.2,64.),mod(t*.13,64.)))/64.;\n"
  "if(m>1.5&&m<2.5)vA=clamp(.5+u+a*.02*vec2(sin(T),cos(T)),0.,1.);\n"
  "gl_Position=vec4(p*2.-1.,0.,1.);}\n";
static const char *const F_VIVA =
  "varying vec2 vU,vP,vA,vB;varying float vS;uniform sampler2D s,b,r;uniform float a,m,g,k;\n"
  "void main(){vec3 c=texture2D(s,vU).rgb;float luz=m>1.5&&m<2.5?1.:.38;\n"
  "if(m>.5&&m<1.5){float x=texture2D(r,vA).r*.6+texture2D(r,vB).r*.4;c=1.-(1.-c)*(1.-(c*.55+.04)*smoothstep(.48,.80,x)*a*.55);}\n"
  "float sg=exp(-vS*vS*(luz>.5?9.:16.))*luz*a;c=1.-(1.-c)*(1.-(c*.62+.05)*sg);\n"
  "if(luz>.5){vec3 l=texture2D(b,vA).rgb;c=1.-(1.-c)*(1.-max(l-.45,0.)*g*.55*a);c*=1.-.10*a*(1.-sg);}\n"
  "c*=1.+.07*k;gl_FragColor=vec4(c,1.);}\n";
static const char *const V_PO =
  "attribute vec2 p;uniform float t,n0,a;varying vec3 vC;varying vec2 vB;\n"
  "void main(){float F=floor(h(p*41.+3.)*3.);float g=5.+F*3.;vec2 o=vec2(h(p*33.+1.),h(p*57.+2.));\n"
  "float y=fract(o.y-t*(.10+.04*F)/g);o=vec2(o.x+.035*sin(t*.3+o.y*40.),y);\n"
  "float w=(.5+.5*sin(t*1.1+o.x*60.+F))*smoothstep(0.,.08,y)*smoothstep(1.,.92,y);\n"
  "vC=vec3(w*a,0.,0.);vB=o;gl_Position=vec4(o*2.-1.,0.,1.);gl_PointSize=n0*.6/g;}\n";
static const char *const F_PO =
  "varying vec3 vC;varying vec2 vB;uniform sampler2D b;\n"
  "void main(){vec2 d=gl_PointCoord-.5;float q=dot(d,d);float e=exp(-q*200.)*1.2+exp(-q*20.)*.10-.0007;\n"
  "gl_FragColor=vec4((texture2D(b,vB).rgb*.7+vec3(.42,.36,.28))*max(e,0.)*vC.x,1.);}\n";
static const char *const V_CO =
  "attribute vec2 p;varying vec2 vU;void main(){vU=p;gl_Position=vec4(p*2.-1.,0.,1.);}\n";
static const char *const F_BO =   // blurred copy: sixteen looks around each point
  "varying vec2 vU;uniform sampler2D s;uniform vec2 o;\n"
  "void main(){vec3 c=vec3(0.);for(int i=0;i<4;i++)for(int j=0;j<4;j++)c+=texture2D(s,vU+(vec2(float(i),float(j))-1.5)*o).rgb;gl_FragColor=vec4(c/16.,1.);}\n";
// A film: `f` is the part of the frame that shows (left, top, width, height), M what the decoder says.
static const char *const V_FI =
  "attribute vec2 p;uniform mat4 M;uniform vec4 f;varying vec2 vU;\n"
  "void main(){vec2 q=f.xy+p*f.zw;vU=(M*vec4(q.x,1.-q.y,0.,1.)).xy;gl_Position=vec4(p*2.-1.,0.,1.);}\n";
#ifdef NV_ANDROID
static const char *const F_FI = "varying vec2 vU;uniform samplerExternalOES s;uniform float a;void main(){gl_FragColor=vec4(texture2D(s,vU).rgb,a);}\n";
#define TEX_FILME 0x8D65   // GL_TEXTURE_EXTERNAL_OES
#else
static const char *const F_FI = "varying vec2 vU;uniform sampler2D s;uniform float a;void main(){gl_FragColor=vec4(texture2D(s,vU).rgb,a);}\n";
#define TEX_FILME GL_TEXTURE_2D
#endif
enum { P_VIVA = 0, P_PO, P_BO, P_FI, P_N };
static GLuint prog[P_N], vbo, ibo, ruido;
static int falhou;
static unsigned ger;

static GLuint compilar(GLenum tipo, const char *antes, const char *a, const char *b) {
  int ext = antes[0] == '#' && antes[1] == 'e';   // an #extension comes before any other line
  const char *f[4] = { ext ? antes : NV_GLSL_PREFIXO, ext ? NV_GLSL_PREFIXO : antes, a, b };
  GLuint s = glCreateShader(tipo);
  GLint ok = 0;
  glShaderSource(s, 4, f, NULL); glCompileShader(s); glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) { char l[400] = ""; glGetShaderInfoLog(s, sizeof l, NULL, l); printf("[movingcover] shader: %.300s\n", l); glDeleteShader(s); return 0; }
  return s;
}
static GLuint montar(int q) {
  const char *pv = "#ifdef GL_ES\nprecision highp float;\n#define MEDIO mediump\n#else\n#define MEDIO\n#endif\n", *pf = "#ifdef GL_ES\nprecision mediump float;\n#endif\n";
  GLuint v, f, p;
  GLint ok = 0;
  if (prog[q]) return prog[q];
  if (falhou & 1 << q) return 0;
  v = q == P_VIVA ? compilar(GL_VERTEX_SHADER, pv, RUIDO, V_VIVA) : q == P_PO ? compilar(GL_VERTEX_SHADER, pv, RUIDO, V_PO)
    : compilar(GL_VERTEX_SHADER, pv, "", q == P_BO ? V_CO : V_FI);
#ifdef NV_ANDROID
  if (q == P_FI) pf = "#extension GL_OES_EGL_image_external : require\nprecision mediump float;\n";
#endif
  f = compilar(GL_FRAGMENT_SHADER, pf, "", q == P_VIVA ? F_VIVA : q == P_PO ? F_PO : q == P_BO ? F_BO : F_FI);
  p = v && f ? glCreateProgram() : 0;
  if (p) {
    glAttachShader(p, v); glAttachShader(p, f); glBindAttribLocation(p, 0, "p"); glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char l[400] = ""; glGetProgramInfoLog(p, sizeof l, NULL, l); printf("[movingcover] link %d: %.300s\n", q, l); glDeleteProgram(p); p = 0; }
  }
  if (v) glDeleteShader(v);
  if (f) glDeleteShader(f);
  if (!p) { falhou |= 1 << q; printf("[movingcover] program %d not available\n", q); }
  return prog[q] = p;
}
static GLint u(GLuint p, const char *n) { return glGetUniformLocation(p, n); }

static int preparar(void) {   // the grid and the small noise picture
  if (ger != gfx_ctx_geracao()) {   // a new GL context: the names of before mean nothing
    memset(prog, 0, sizeof prog); vbo = ibo = ruido = 0; falhou = 0; ger = gfx_ctx_geracao();
  }
  if (!vbo) {
    static GLfloat v[(GRADE + 1) * (GRADE + 1) * 2];
    static GLushort ix[GRADE * GRADE * 6];
    int n = 0;
    for (int j = 0; j <= GRADE; j++) for (int i = 0; i <= GRADE; i++) { v[n++] = (GLfloat)i / GRADE; v[n++] = (GLfloat)j / GRADE; }
    n = 0;
    for (int j = 0; j < GRADE; j++) for (int i = 0; i < GRADE; i++) {
      GLushort a = (GLushort)(j * (GRADE + 1) + i), b = (GLushort)(a + GRADE + 1);
      ix[n++] = a; ix[n++] = (GLushort)(a + 1); ix[n++] = b; ix[n++] = b; ix[n++] = (GLushort)(a + 1); ix[n++] = (GLushort)(b + 1);
    }
    glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STATIC_DRAW);
    glGenBuffers(1, &ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof ix, ix, GL_STATIC_DRAW);
  }
  if (!ruido) {
    static unsigned char px[64 * 64 * 3];
    unsigned s = 2463534242u;
    for (int i = 0; i < 64 * 64; i++) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; px[i * 3] = px[i * 3 + 1] = px[i * 3 + 2] = (unsigned char)(s >> 11); }
    glGenTextures(1, &ruido); glBindTexture(GL_TEXTURE_2D, ruido);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 64, 64, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  }
  return montar(P_VIVA) && montar(P_BO);
}

// --- the pictures ---------------------------------------------------------------------------------
typedef struct { GLuint tex, fbo; int w, h; } Alvo;
typedef struct {
  GLuint src;            // the still one it was made from
  float asp, larg;       // of the still one; how wide it is shown
  int modo, forca;
  unsigned pedido;       // the frame that asked last
  int pronto;            // there is something to show
  float t, vel, entra;   // its own clock; 0..1 how fast it runs; how far the movement has come in
  Alvo a, borr;
  int filme; float filmeEntra, aspSai;   // the last thing drawn was a film
} Peca;
static Peca pc[LMM_N];
static unsigned quadro = 1, antesEm;
static float batida, media, ruim;
static int nivel;        // 0 whole, 1 smaller and every other frame, 2 stopped
static unsigned nivelEm;

static void soltarAlvo(Alvo *a) { if (ger == gfx_ctx_geracao()) { if (a->tex) { glDeleteTextures(1, &a->tex); gfx_tex_esquecer(a->tex); } if (a->fbo) glDeleteFramebuffers(1, &a->fbo); } memset(a, 0, sizeof *a); }
static void soltarPeca(Peca *p) { soltarAlvo(&p->a); soltarAlvo(&p->borr); memset(p, 0, sizeof *p); }
static int alvo(Alvo *a, int w, int h) {   // 1 = ready and bound
  if (a->fbo && a->w == w && a->h == h) { glBindFramebuffer(GL_FRAMEBUFFER, a->fbo); glViewport(0, 0, w, h); return 1; }
  soltarAlvo(a);
  glGenTextures(1, &a->tex); glBindTexture(GL_TEXTURE_2D, a->tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1, &a->fbo); glBindFramebuffer(GL_FRAMEBUFFER, a->fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, a->tex, 0);
  a->w = w; a->h = h;
  gfx_tex_esquecer(a->tex);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) { soltarAlvo(a); falhou |= 1 << P_VIVA; return 0; }
  glViewport(0, 0, w, h);
  glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
  return 1;
}
static void malha(void) { glDrawElements(GL_TRIANGLES, GRADE * GRADE * 6, GL_UNSIGNED_SHORT, (const void *)0); }
static void ligar(int un, GLenum tipo, GLuint t) { glActiveTexture((GLenum)(GL_TEXTURE0 + un)); glBindTexture(tipo, t); }

static void borrar(Peca *p) {   // once per cover: 64, then 32 and soft
  GLuint g = montar(P_BO);
  Alvo meio = { 0 };
  glUseProgram(g); glUniform1i(u(g, "s"), 0);
  if (alvo(&meio, 64, 64)) {
    float ex, ey;
    lmm_corte(p->asp, 1.0f, &ex, &ey);
    ligar(0, GL_TEXTURE_2D, p->src); glUniform2f(u(g, "o"), ex / 256.0f, ey / 256.0f); malha();
    if (alvo(&p->borr, 32, 32)) { ligar(0, GL_TEXTURE_2D, meio.tex); glUniform2f(u(g, "o"), 2.0f / 64.0f, 2.0f / 64.0f); malha(); }
  }
  soltarAlvo(&meio);
}
static void viva(Peca *p, float aspAlvo, float a, int modo, float k) {
  GLuint g = montar(P_VIVA);
  float T = fmodf(p->t, 16.0f) * 6.2831853f / 16.0f, ex, ey;
  lmm_corte(p->asp, aspAlvo, &ex, &ey);
  glUseProgram(g);
  glUniform1f(u(g, "t"), p->t); glUniform1f(u(g, "T"), T); glUniform1f(u(g, "a"), a); glUniform1f(u(g, "m"), (float)modo);
  glUniform1f(u(g, "k"), k); glUniform1f(u(g, "g"), 0.5f + 0.5f * sinf(T * 2.0f)); glUniform2f(u(g, "e"), ex, ey);
  glUniform1f(u(g, "sw"), fmodf(p->t / 16.0f * 2.6f + 0.25f, 1.0f) * 2.6f - 1.3f);
  glUniform1i(u(g, "s"), 0); glUniform1i(u(g, "b"), 1); glUniform1i(u(g, "r"), 2);
  ligar(2, GL_TEXTURE_2D, ruido); ligar(1, GL_TEXTURE_2D, p->borr.tex); ligar(0, GL_TEXTURE_2D, p->src);
  malha();
  if (modo == LMM_POEIRA && a > 0.01f && (g = montar(P_PO)) != 0) {
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    glUseProgram(g); glUniform1f(u(g, "t"), p->t); glUniform1f(u(g, "n0"), (float)p->a.w); glUniform1f(u(g, "a"), a);
    glUniform1i(u(g, "b"), 1);
    glDrawArrays(GL_POINTS, 0, 112);
    glDisable(GL_BLEND);
  }
}
static int filmar(Peca *p, const LmfQuadro *f, int lado, float dt) {   // 1 = the film is in p->a
  GLuint g = montar(P_FI);
  int w = lado, h = lado;
  float a;
  if (!g) return 0;
  if (f->asp > 1.0f) h = (int)((float)lado / f->asp + 0.5f); else if (f->asp < 1.0f) w = (int)((float)lado * f->asp + 0.5f);
  w = (w + 7) & ~7; h = (h + 7) & ~7;
  if (!p->filme) p->filmeEntra = 0.0f;
  p->filmeEntra = fminf(1.0f, p->filmeEntra + dt / 0.6f);
  if (!alvo(&p->a, w, h)) return 0;
  if (p->filmeEntra < 1.0f) { viva(p, f->asp, 0.0f, LMM_DERIVA, 0.0f); a = p->filmeEntra; }
  else a = f->volta;   // the jump back to the start melts: the new frames come over the last one
  glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
  glUseProgram(g); glUniform1i(u(g, "s"), 0); glUniform1f(u(g, "a"), a);
  glUniformMatrix4fv(u(g, "M"), 1, GL_FALSE, f->m); glUniform4f(u(g, "f"), f->corte[0], f->corte[1], f->corte[2], f->corte[3]);
  ligar(0, TEX_FILME, f->tex); malha(); ligar(0, TEX_FILME, 0);
  glDisable(GL_BLEND);
  return 1;
}

static int quieto(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas() || nivel > 1; }
int lmmove_lento(void) { return nivel > 1; }
float lmmove_onda(float *amp) {
  const Peca *p = pc[LMM_ALBUM].pedido + 2 >= quadro ? &pc[LMM_ALBUM] : &pc[LMM_TOCA];
  *amp = p->pedido + 2 >= quadro && p->pronto ? p->entra * lmm_forca(p->forca) : 0.0f;
  return sinf(p->t * 6.2831853f / 16.0f) * *amp;
}

void lmmove_quadro(unsigned agora) {
  float dt = antesEm ? (float)(agora - antesEm) / 1000.0f : 0.0f;
  int ativas = 0, toca = lmus_estado() == LM_TOCANDO, fraca = ptv_gpu_fraca_atual() || gfx_efeitos_minimos() || nivel;
  const LmVisual *v;
  GfxFora fora;
  LmfQuadro fq;
  int temFilme;
  antesEm = agora;
  if (dt > 0.25f || dt < 0.0f) dt = 0.0f;
  for (int i = 0; i < LMM_N; i++) if (pc[i].pedido == quadro) ativas = 1;
  temFilme = lmfilme_passo(agora, ativas && pc[LMM_TOCA].pedido == quadro && !quieto(), pc[LMM_PROVA].pedido == quadro, &fq);
  if (!ativas) {
    if (pc[0].a.tex || pc[LMM_ALBUM].a.tex || pc[LMM_PROVA].a.tex) {   // nobody looks: the memory goes back after a while
      int velho = 1;
      for (int i = 0; i < LMM_N; i++) if (pc[i].pedido && quadro - pc[i].pedido < 120u) velho = 0;
      if (velho) lmmove_soltar();
    }
    quadro++; media = ruim = 0.0f;
    return;
  }
  if (nivel && agora - nivelEm > 300000u) nivel--, nivelEm = agora;   // another chance after five minutes
  if (lmm_vigia(&media, &ruim, dt) && nivel < 2) {
    nivel++; nivelEm = agora; media = ruim = 0.0f;
    printf("[movingcover] slow device: %s\n", nivel > 1 ? "the cover stays still" : "smaller, every other frame"); fflush(stdout);
  }
  v = lmvisual();
  { LmNivel q;
    float g = v->capaBatida && toca && lmnivel_ler(agora, &q) ? q.grave : 0.0f;
    batida = lmm_ritmo(batida, g, dt); }
  gfx_fora_ini(&fora);
  if (preparar() && !quieto()) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);
    for (int i = 0; i < LMM_N; i++) {
      Peca *p = &pc[i];
      int anda = i == LMM_TOCA ? toca : i == LMM_ALBUM ? lmus_estado() != LM_PAUSADO : 1, lado, f;
      if (p->pedido != quadro || !p->src || !glIsTexture(p->src)) continue;
      f = temFilme && (temFilme == 2 ? i == LMM_PROVA : i == LMM_TOCA);
      p->vel += ((anda ? 1.0f : 0.0f) - p->vel) * fminf(1.0f, dt * 2.5f);
      if (p->pronto && !anda && (p->filme || p->vel < 0.004f)) continue;   // paused: the picture of now stays
      p->t += dt * p->vel; if (p->t > 1600.0f) p->t -= 1600.0f;   // a hundred turns
      p->entra = fminf(1.0f, p->entra + dt / 1.6f);
      if (fraca && p->pronto && ((quadro + (unsigned)i) & 1u) && p->entra >= 1.0f && (!f || p->filmeEntra >= 1.0f)) continue;
      lado = (int)(p->larg * gfx_px_por_unidade() + 0.5f);
      { int teto = nivel ? 512 : fraca ? 720 : 1080; if (lado > teto) lado = teto; }
      lado = (lado + 63) & ~63;
      if (p->a.tex && !p->filme && p->a.w > lado - 160 && p->a.w <= lado + 64 && lado != p->a.w) lado = p->a.w;   // it grows a little as a page opens: not a new one each frame
      if (!p->borr.tex) borrar(p);
      if (f && filmar(p, &fq, lado, dt)) { p->filme = 1; p->aspSai = fq.asp; p->pronto = 1; continue; }
      if (p->forca == LMM_PARADA && !f) { p->pronto = 0; p->filme = 0; continue; }
      p->filme = 0;
      if (!alvo(&p->a, lado, lado)) break;
      { float e = p->entra * p->entra * (3.0f - 2.0f * p->entra);
        viva(p, 1.0f, lmm_forca(p->forca) * e, p->modo, i == LMM_TOCA || i == LMM_PROVA ? batida * e : 0.0f); }
      p->aspSai = 1.0f; p->pronto = 1;
    }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    ligar(2, GL_TEXTURE_2D, 0); ligar(1, GL_TEXTURE_2D, 0); ligar(0, GL_TEXTURE_2D, 0);
  }
  gfx_fora_fim(&fora);
  quadro++;
}

unsigned lmmove_amostra(int quem, unsigned tex, float *asp, float larg, int modo, int forca) {
  Peca *p = &pc[quem];
  if (!tex || quieto() || falhou & 1) return tex;
  if (p->src != tex) {
    if (p->pedido == quadro && p->src) return tex;          // two covers crossing: the first one asked moves
    p->src = tex; p->pronto = 0; p->entra = 0.0f; p->filme = 0; soltarAlvo(&p->borr);
  }
  if (p->pedido != quadro) p->larg = larg; else p->larg = fmaxf(p->larg, larg);
  p->asp = *asp > 0.01f ? *asp : 1.0f; p->modo = modo; p->forca = forca; p->pedido = quadro;
  if (!p->pronto) return tex;
  *asp = p->aspSai;
  return p->a.tex;
}
unsigned lmmove_capa(int quem, unsigned tex, float *asp, float larg) {
  const LmVisual *v = lmvisual();
  if (v->capaViva == LMM_PARADA) return tex;   // Off is off: the still cover of always
  return lmmove_amostra(quem, tex, asp, larg, v->capaModo, v->capaViva);
}
void lmmove_soltar(void) {
  for (int i = 0; i < LMM_N; i++) soltarPeca(&pc[i]);
  lmfilme_parar();
}
