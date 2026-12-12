#!/usr/bin/env python3
"""ARTE DO NUVIO LEGACY+ (marca "conceito C, eco").

Desenha, de forma reproduzivel, todas as imagens da marca Legacy+ a partir da
geometria aprovada (viewBox 0 0 100 100, so M/L/Q/Z):

  degrade lpG  linear (0,0)->(1,1) na caixa do traco: #22D3FF 0, #4F7BFF .48, #A44DFF 1
  eco          contorno so, atras, traco lpG 4, opacidade .55
  triangulo    preenchido com lpG
  brilho       metade de cima, branco alfa .28 -> 0 em 55% (vertical)
  miolo        #0B0E1A
  play         #FFFFFF

Saidas (todas regeneradas a cada execucao):
  android/app/src/main/res/mipmap-nodpi/ic_launcher.png       192x192, ladrilho cheio
  android/app/src/main/res/drawable-nodpi/ic_launcher_fundo.png  432x432, fundo do icone adaptavel
  android/app/src/main/res/drawable-nodpi/ic_launcher_frente.png 432x432, frente (zona segura 66/108)
  android/app/src/main/res/drawable-nodpi/banner.png          320x180, banner da Android TV
  deploy/app/art/icones-app/original.png                      256x256, a escolha "Original" da galeria
  deploy/app/art/marcas/logo-novo-simbolo.png                 simbolo (miniaturas, telas de entrada)
  deploy/app/art/marcas/logo-novo-marca.png                   simbolo + NUVIO LEGACY+ empilhados
  deploy/app/art/marcas/logo-novo-horizontal.png              simbolo + NUVIO LEGACY+ lado a lado
  deploy/app/art/marcas/legacyplus-abertura.png               atlas da animacao de abertura
  src/legacyplus_atlas.h                                      onde cada peca esta no atlas
  src/iconeapp_arte.h (so a linha do Original)                o hash que o app compara (iconeapp.c),
                                                              mesma conta de tools/icones-app.sh

Fonte: Montserrat. Com --fonte <Montserrat[wght].ttf> (a variavel do
google/fonts) os pesos sao os do design (800 e 400); sem ela, cai nos estaticos
do repo (Bold 700 e Regular 400 em deploy/app/fonts).

Uso:  python -I -X utf8 tools/legacyplus_art.py [--fonte caminho] [--previa pasta]
Requer Pillow e numpy. Superamostragem 4x; curvas quadraticas achatadas em 24 passos.
"""
import argparse, math, pathlib, re, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageChops, ImageFilter

RAIZ = pathlib.Path(__file__).resolve().parent.parent
RES = RAIZ / "android" / "app" / "src" / "main" / "res"
ART = RAIZ / "deploy" / "app" / "art"
SS = 4  # superamostragem

# --- geometria ---------------------------------------------------------------
ECO = "M14 22 Q14 12 23 17.5 L66 43.5 Q73 48 66 52.5 L23 78.5 Q14 84 14 74 Z"
TRI = "M32 20 Q32 9 42 15 L86 43 Q94 48 86 53 L42 81 Q32 87 32 76 Z"
BRILHO = "M32 20 Q32 9 42 15 L86 43 Q90 45.5 89 48 L32 48 Z"
MIOLO = "M46 38 Q46 33 51 36 L66 45.5 Q70 48 66 50.5 L51 60 Q46 63 46 58 Z"
PLAY = "M53 43 L61 48 L53 53 Z"
PARADAS = [(0.0, (0x22, 0xD3, 0xFF)), (0.48, (0x4F, 0x7B, 0xFF)), (1.0, (0xA4, 0x4D, 0xFF))]
FUNDO = (0x0F, 0x12, 0x20)
FUNDO_LUZ = (0x1A, 0x22, 0x44)
BRANCO = (0xF4, 0xF7, 0xFB)
AZUL = (0x4F, 0x7B, 0xFF)
LILAS = (0x8C, 0x9B, 0xFF)


def caminho(d, passos=24):
    """Path SVG (M/L/Q/Z, absolutos) -> lista de pontos achatada."""
    t = re.findall(r"[MLQZ]|-?[0-9]*\.?[0-9]+", d)
    pts, i, cur = [], 0, (0.0, 0.0)
    cmd = None
    while i < len(t):
        if t[i] in ("M", "L", "Q", "Z"):
            cmd = t[i]; i += 1
            if cmd == "Z":
                continue
        if cmd == "M" or cmd == "L":
            cur = (float(t[i]), float(t[i + 1])); i += 2
            pts.append(cur)
        elif cmd == "Q":
            c = (float(t[i]), float(t[i + 1])); p = (float(t[i + 2]), float(t[i + 3])); i += 4
            for k in range(1, passos + 1):
                u = k / passos
                x = (1 - u) ** 2 * cur[0] + 2 * (1 - u) * u * c[0] + u * u * p[0]
                y = (1 - u) ** 2 * cur[1] + 2 * (1 - u) * u * c[1] + u * u * p[1]
                pts.append((x, y))
            cur = p
        else:
            raise ValueError(f"path: {t[i]!r}")
    return pts


def caixa(pts):
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    return min(xs), min(ys), max(xs), max(ys)


def mistura(paradas, u):
    u = max(0.0, min(1.0, u))
    for (a, ca), (b, cb) in zip(paradas, paradas[1:]):
        if u <= b:
            f = (u - a) / (b - a) if b > a else 0.0
            return tuple(round(ca[j] + (cb[j] - ca[j]) * f) for j in range(3))
    return paradas[-1][1]


def degrade_diag(tam, bb, esc, dx=0.0, dy=0.0):
    """lpG em objectBoundingBox: t = (u+v)/2 na caixa bb (unidades do viewBox)."""
    w, h = tam
    x0, y0, x1, y1 = bb
    lut = np.array([mistura(PARADAS, k / 255) for k in range(256)], dtype=np.uint8)
    u = ((np.arange(w) / esc - dx) - x0) / (x1 - x0)
    v = ((np.arange(h) / esc - dy) - y0) / (y1 - y0)
    t = np.clip(((u[None, :] + v[:, None]) * 0.5 * 255 + 0.5).astype(int), 0, 255)
    return Image.fromarray(lut[t], "RGB")


def mascara(pts, tam, esc, dx=0.0, dy=0.0, traco=0.0):
    m = Image.new("L", tam, 0)
    d = ImageDraw.Draw(m)
    q = [((x + dx) * esc, (y + dy) * esc) for x, y in pts]
    if traco > 0:
        w = max(1, round(traco * esc))
        d.line(q + [q[0], q[1]], fill=255, width=w, joint="curve")
    else:
        d.polygon(q, fill=255)
    return m


def marca(lado, eco=True, tri=True, dx=0.0, dy=0.0, alfa_eco=0.55):
    """O simbolo num quadrado de `lado` px que mostra o viewBox 0..100 (deslocado
    por dx, dy unidades). Superamostrado SS vezes, RGBA com fundo transparente."""
    L = lado * SS
    esc = L / 100.0
    img = Image.new("RGBA", (L, L), (0, 0, 0, 0))
    if eco:
        p = caminho(ECO)
        m = mascara(p, (L, L), esc, dx, dy, traco=4.0)
        if alfa_eco < 1:
            m = m.point(lambda a: round(a * alfa_eco))
        cor = degrade_diag((L, L), caixa(p), esc, dx, dy).convert("RGBA")
        cor.putalpha(m)
        img = Image.alpha_composite(img, cor)
    if tri:
        p = caminho(TRI)
        m = mascara(p, (L, L), esc, dx, dy)
        cor = degrade_diag((L, L), caixa(p), esc, dx, dy).convert("RGBA")
        cor.putalpha(m)
        img = Image.alpha_composite(img, cor)
        # brilho: branco com alfa .28 -> 0 em 55% da caixa do proprio brilho
        p = caminho(BRILHO)
        bx0, by0, bx1, by1 = caixa(p)
        m = mascara(p, (L, L), esc, dx, dy)
        v = ((np.arange(L) / esc - dy) - by0) / (by1 - by0)
        col = np.where(v >= 0, 0.28 * np.clip(1.0 - v / 0.55, 0.0, 1.0), 0.28)
        grad = Image.fromarray(np.repeat(np.round(col * 255).astype(np.uint8)[:, None], L, axis=1), "L")
        a = ImageChops.multiply(m, grad)
        branco = Image.new("RGBA", (L, L), (255, 255, 255, 0))
        branco.putalpha(a)
        img = Image.alpha_composite(img, branco)
        for d, c in ((MIOLO, (0x0B, 0x0E, 0x1A)), (PLAY, (255, 255, 255))):
            m = mascara(caminho(d), (L, L), esc, dx, dy)
            camada = Image.new("RGBA", (L, L), c + (0,))
            camada.putalpha(m)
            img = Image.alpha_composite(img, camada)
    return img.resize((lado, lado), Image.LANCZOS)


# --- fontes --------------------------------------------------------------------
class Fontes:
    def __init__(self, var):
        self.var = pathlib.Path(var) if var else None
        self.est = RAIZ / "deploy" / "app" / "fonts"
        if self.var and not self.var.is_file():
            sys.exit(f"fonte nao encontrada: {self.var}")

    def f(self, px, peso):
        if self.var:
            fo = ImageFont.truetype(str(self.var), px)
            fo.set_variation_by_axes([peso])
            return fo
        nome = "Montserrat-Bold.ttf" if peso >= 600 else "Montserrat-Regular.ttf"
        return ImageFont.truetype(str(self.est / nome), px)


def texto_pecas(draw, x, y_base, pecas, esp):
    """Desenha [(texto, fonte, cor)] letra a letra com `esp` px de espaco extra
    depois de cada letra (letter-spacing do CSS). Devolve o x final."""
    for txt, fo, cor in pecas:
        for ch in txt:
            draw.text((x, y_base), ch, font=fo, fill=cor, anchor="ls")
            x += fo.getlength(ch) + esp
    return x


def largura_pecas(pecas, esp):
    return sum(fo.getlength(ch) + esp for txt, fo, cor in pecas for ch in txt)


def wordmark(fontes, px, cor=BRANCO, cor_mais=LILAS, esp_em=0.05, mais_k=1.15):
    """NUVIO (800) LEGACY (400) + (800, lilas, 15% maior), letter-spacing esp_em."""
    b = fontes.f(px * SS, 800); r = fontes.f(px * SS, 400); m = fontes.f(round(px * mais_k) * SS, 800)
    esp = esp_em * px * SS
    pecas = [("NUVIO ", b, cor), ("LEGACY", r, cor), ("+", m, cor_mais)]
    w = largura_pecas(pecas, esp) - esp
    asc = b.getbbox("N", anchor="ls")[1]
    alto = round(-asc * 1.0) + SS * 4
    img = Image.new("RGBA", (math.ceil(w) + SS * 8, alto + SS * 8), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    texto_pecas(d, SS * 4, alto + SS * 2, pecas, esp)
    img = img.crop(img.getbbox())
    return img.resize((max(1, img.width // SS), max(1, img.height // SS)), Image.LANCZOS)


def pilula(fontes, px):
    """Pilula branca "LEGACY+" (texto #0F1220, + em #4F7BFF), 800, espaco .088em."""
    b = fontes.f(px * SS, 800)
    esp = 0.088 * px * SS
    pecas = [("LEGACY", b, FUNDO)]
    w_txt = largura_pecas(pecas, esp) + 0.35 * px * SS * 0.5 + b.getlength("+")
    padx, pady = 1.06 * px * SS, 0.36 * px * SS
    cap = -b.getbbox("L", anchor="ls")[1]
    W = round(w_txt + 2 * padx); H = round(cap + 2 * pady + 0.30 * px * SS)
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((0, 0, W - 1, H - 1), radius=H // 2, fill=BRANCO + (255,))
    base = (H + cap) / 2
    x = texto_pecas(d, padx, base, pecas, esp)
    x += 0.35 * px * SS * 0.5 - esp
    d.text((x, base), "+", font=b, fill=AZUL, anchor="ls")
    return img.resize((max(1, W // SS), max(1, H // SS)), Image.LANCZOS)


def ladrilho(w, h, cx=0.5, cy=0.35, alcance=0.70):
    """radial-gradient(circle at cx cy, #1A2244, #0F1220 alcance): o raio e a
    distancia ao canto mais longe (farthest-corner do CSS)."""
    ox, oy = cx * w, cy * h
    R = max(math.hypot(ox - a, oy - b) for a in (0, w) for b in (0, h)) * alcance
    yy, xx = np.mgrid[0:h, 0:w]
    u = np.clip(np.hypot(xx + 0.5 - ox, yy + 0.5 - oy) / R, 0.0, 1.0)[..., None]
    a, b = np.array(FUNDO_LUZ, float), np.array(FUNDO, float)
    return Image.fromarray(np.round(a + (b - a) * u).astype(np.uint8), "RGB")


def colar(base, img, x, y):
    base.alpha_composite(img, (round(x), round(y))) if base.mode == "RGBA" else base.paste(img, (round(x), round(y)), img)


def apara(img):
    return img.crop(img.getbbox())


# --- pecas ----------------------------------------------------------------------
def icone(fontes, lado, fundo=True):
    """Simbolo + pilula, como no FinalC (ladrilho 220: simbolo 130, pilula 17 px)."""
    k = lado / 220.0
    simb = marca(round(130 * k))
    pil = pilula(fontes, 17 * k)
    gap = 8 * k
    total = simb.height + gap + pil.height
    base = ladrilho(lado, lado).convert("RGBA") if fundo else Image.new("RGBA", (lado, lado), (0, 0, 0, 0))
    y = (lado - total) / 2
    colar(base, simb, (lado - simb.width) / 2, y)
    colar(base, pil, (lado - pil.width) / 2, y + simb.height + gap)
    return base


def banner(fontes, w=320, h=180):
    """C + NUVIO LEGACY+ centrados (FinalC: 352x198, simbolo 78, texto 21 px)."""
    k = w / 352.0
    simb = marca(round(78 * k))
    wm = wordmark(fontes, 21 * k, esp_em=0.8 / 21, mais_k=1.0)
    gap = 12 * k
    base = ladrilho(w, h, 0.25, 0.40).convert("RGBA")
    total = simb.width + gap + wm.width
    x = (w - total) / 2
    colar(base, simb, x, (h - simb.height) / 2)
    colar(base, wm, x + simb.width + gap, (h - wm.height) / 2)
    return base.convert("RGB")


def horizontal(fontes, alto):
    simb = apara(marca(round(alto * 1.25)))
    s = alto / simb.height
    simb = simb.resize((round(simb.width * s), alto), Image.LANCZOS)
    wm = wordmark(fontes, alto * 0.42)
    gap = alto * 0.22
    W = round(simb.width + gap + wm.width) + 2
    img = Image.new("RGBA", (W, alto), (0, 0, 0, 0))
    colar(img, simb, 0, 0)
    colar(img, wm, simb.width + gap, (alto - wm.height) / 2)
    return img


def empilhada(fontes, largura):
    simb = apara(marca(round(largura * 0.62)))
    wm = wordmark(fontes, largura * 0.095)
    gap = largura * 0.07
    m = round(largura * 0.02)
    W = max(simb.width, wm.width) + 2 * m
    H = round(simb.height + gap + wm.height) + 2 * m
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    colar(img, simb, (W - simb.width) / 2, m)
    colar(img, wm, (W - wm.width) / 2, m + simb.height + gap)
    return img


def brilho_radial(lado):
    """radial-gradient(closest-side, rgba(79,123,255,.5), rgba(164,77,255,.16) 55%, transparent)."""
    c = lado / 2.0
    yy, xx = np.mgrid[0:lado, 0:lado]
    u = np.clip(np.hypot(xx + 0.5 - c, yy + 0.5 - c) / c, 0.0, 1.0)
    p0, p1, p2 = np.array([79, 123, 255, 0.5]), np.array([164, 77, 255, 0.16]), np.array([164, 77, 255, 0.0])
    f1 = np.clip(u / 0.55, 0, 1)[..., None]
    f2 = np.clip((u - 0.55) / 0.45, 0, 1)[..., None]
    col = np.where((u <= 0.55)[..., None], p0 + (p1 - p0) * f1, p1 + (p2 - p1) * f2)
    col[..., 3] *= 255
    return Image.fromarray(np.round(col).astype(np.uint8), "RGBA")


def linha_degrade(w, h):
    img = Image.new("RGBA", (w, h))
    px = img.load()
    for x in range(w):
        c = mistura([(0.0, PARADAS[0][1]), (1.0, PARADAS[2][1])], x / (w - 1))
        for y in range(h):
            px[x, y] = c + (255,)
    return img


# --- atlas da abertura ------------------------------------------------------------
GLIFO_PX = 160          # tamanho de referencia das letras no atlas
MARCA_PX = 640          # lado do viewBox 0..100 no atlas


def atlas(fontes):
    pecas = []  # (nome, imagem, metrica)
    pecas.append(("TRI", marca(MARCA_PX, eco=False), None))
    pecas.append(("ECO", marca(MARCA_PX, tri=False, alfa_eco=1.0), None))
    pecas.append(("BRILHO", brilho_radial(256), None))
    pecas.append(("LINHA", linha_degrade(256, 4), None))
    glifos = []
    for peso, letras in ((800, "NUVIOLEGACY+"), (400, "LEGACY")):
        fo = fontes.f(GLIFO_PX * 2, peso)  # 2x e reduz: borda mais limpa
        for ch in letras:
            x0, y0, x1, y1 = fo.getbbox(ch, anchor="ls")
            pad = 6
            im = Image.new("L", (x1 - x0 + 2 * pad, y1 - y0 + 2 * pad), 0)
            ImageDraw.Draw(im).text((pad - x0, pad - y0), ch, font=fo, fill=255, anchor="ls")
            w2, h2 = (im.width + 1) // 2, (im.height + 1) // 2
            im = im.resize((w2, h2), Image.LANCZOS)
            rgba = Image.new("RGBA", im.size, (255, 255, 255, 0))
            rgba.putalpha(im)
            met = ((x0 - pad) / 2.0, (y0 - pad) / 2.0, fo.getlength(ch) / 2.0)
            nome = ("B_" if peso == 800 else "R_") + ("MAIS" if ch == "+" else ch)
            glifos.append((nome, rgba, met))
    espaco = fontes.f(GLIFO_PX * 2, 800).getlength(" ") / 2.0
    tudo = pecas + glifos
    # Empacota em prateleiras, largura 2048.
    W, x, y, alt, pos = 2048, 0, 0, 0, {}
    for nome, im, met in tudo:
        if x + im.width + 2 > W:
            x, y, alt = 0, y + alt + 2, 0
        pos[nome] = (x, y, im.width, im.height)
        x += im.width + 2
        alt = max(alt, im.height)
    H = y + alt
    H2 = 1
    while H2 < H:
        H2 *= 2
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    for nome, im, met in tudo:
        img.alpha_composite(im, pos[nome][:2])
    return img, pos, glifos, espaco


def cabecalho(pos, glifos, espaco):
    L = ["// Gerado por tools/legacyplus_art.py. Nao editar a mao.",
         "// Pecas do atlas art/marcas/legacyplus-abertura.png (x, y, w, h em px).",
         "// Glifos: ox/oy = canto da imagem em relacao a caneta na linha de base,",
         f"// adv = avanco; tudo em px de uma fonte de {GLIFO_PX} px (LP_GLIFO_PX).",
         "#ifndef NV_LEGACYPLUS_ATLAS_H", "#define NV_LEGACYPLUS_ATLAS_H",
         f"#define LP_GLIFO_PX {GLIFO_PX}.0f", f"#define LP_MARCA_PX {MARCA_PX}.0f",
         f"#define LP_ESPACO_ADV {espaco:.2f}f",
         "typedef struct { const char *nome; int x, y, w, h; float ox, oy, adv; } LpPeca;",
         "static const LpPeca LP_PECAS[] = {"]
    met = {n: m for n, im, m in glifos}
    for nome, (x, y, w, h) in pos.items():
        m = met.get(nome) or (0.0, 0.0, 0.0)
        L.append(f'  {{ "{nome}", {x}, {y}, {w}, {h}, {m[0]:.2f}f, {m[1]:.2f}f, {m[2]:.2f}f }},')
    L += ["};", "#define LP_N_PECAS ((int)(sizeof LP_PECAS / sizeof *LP_PECAS))", "#endif", ""]
    return "\n".join(L)


def salvar(img, cam, modo=None):
    cam.parent.mkdir(parents=True, exist_ok=True)
    if modo:
        img = img.convert(modo)
    img.save(cam, optimize=True)
    print(f"{cam.relative_to(RAIZ)}  {img.size[0]}x{img.size[1]} {img.mode}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fonte", help="Montserrat[wght].ttf (google/fonts); sem ela, os estaticos do repo")
    ap.add_argument("--previa", help="pasta para copias ampliadas (conferencia visual)")
    a = ap.parse_args()
    fontes = Fontes(a.fonte)

    salvar(icone(fontes, 192), RES / "mipmap-nodpi" / "ic_launcher.png", "RGB")
    # Icone adaptavel (API 26+): 108 dp, so o circulo de 66 dp e garantido.
    # A frente e o mesmo desenho do ladrilho, encolhido para caber nele.
    salvar(ladrilho(432, 432), RES / "drawable-nodpi" / "ic_launcher_fundo.png", "RGB")
    frente = Image.new("RGBA", (432, 432), (0, 0, 0, 0))
    dentro = icone(fontes, 300, fundo=False)
    dentro = apara(dentro)
    s = min(250 / dentro.width, 250 / dentro.height)  # diagonal <= 264 (66/108 de 432)
    while math.hypot(dentro.width * s, dentro.height * s) > 262:
        s *= 0.98
    dentro = dentro.resize((round(dentro.width * s), round(dentro.height * s)), Image.LANCZOS)
    colar(frente, dentro, (432 - dentro.width) / 2, (432 - dentro.height) / 2)
    salvar(frente, RES / "drawable-nodpi" / "ic_launcher_frente.png")
    salvar(banner(fontes), RES / "drawable-nodpi" / "banner.png", "RGB")

    # Galeria de icones do app (Original), sem o ladrilho (o app desenha o dele).
    orig = apara(icone(fontes, 300, fundo=False))
    s = 256 * 0.86 / max(orig.width, orig.height)
    orig = orig.resize((round(orig.width * s), round(orig.height * s)), Image.LANCZOS)
    g = Image.new("RGBA", (256, 256), (0, 0, 0, 0))
    colar(g, orig, (256 - orig.width) / 2, (256 - orig.height) / 2)
    salvar(g, ART / "icones-app" / "original.png")

    M = ART / "marcas"
    simb = apara(marca(440))
    salvar(simb, M / "logo-novo-simbolo.png")
    salvar(empilhada(fontes, 1000), M / "logo-novo-marca.png")
    salvar(horizontal(fontes, 200), M / "logo-novo-horizontal.png")

    img, pos, glifos, espaco = atlas(fontes)
    salvar(img, M / "legacyplus-abertura.png")
    (RAIZ / "src" / "legacyplus_atlas.h").write_text(cabecalho(pos, glifos, espaco), encoding="utf-8", newline="\n")
    print("src/legacyplus_atlas.h")

    # Mesma impressao digital de tools/icones-app.sh para o Original.
    import hashlib
    h = hashlib.sha256()
    for f in ("deploy/app/art/icones-app/original.png", "deploy/app/icon.png",
              "deploy/app/icon-large.png", "deploy/app/tizen/icon.png"):
        h.update((RAIZ / f).read_bytes())
    cab = RAIZ / "src" / "iconeapp_arte.h"
    linhas = cab.read_text(encoding="utf-8").split("\n")
    i = next(k for k, l in enumerate(linhas) if "ARTE_HASH" in l) + 1
    linhas[i] = f'  "{h.hexdigest()[:12]}",'
    cab.write_text("\n".join(linhas), encoding="utf-8", newline="\n")
    print("src/iconeapp_arte.h  original", h.hexdigest()[:12])

    if a.previa:
        p = pathlib.Path(a.previa); p.mkdir(parents=True, exist_ok=True)
        icone(fontes, 192).convert("RGB").resize((384, 384), Image.NEAREST).save(p / "icone-2x.png")
        banner(fontes).resize((640, 360), Image.NEAREST).save(p / "banner-2x.png")
        adapt = ladrilho(432, 432).convert("RGBA"); adapt.alpha_composite(frente)
        m = Image.new("L", (432, 432), 0); ImageDraw.Draw(m).ellipse((84, 84, 348, 348), fill=255)
        circ = Image.new("RGBA", (432, 432), (255, 255, 255, 255)); circ.paste(adapt, (0, 0), m)
        circ.save(p / "adaptavel-circulo.png")
        fundo = Image.new("RGBA", horizontal(fontes, 200).size, (9, 12, 22, 255))
        fundo.alpha_composite(horizontal(fontes, 200)); fundo.save(p / "horizontal.png")
        f2 = Image.new("RGBA", empilhada(fontes, 1000).size, (9, 12, 22, 255))
        f2.alpha_composite(empilhada(fontes, 1000)); f2.resize((f2.width // 2, f2.height // 2)).save(p / "marca.png")
        f3 = Image.new("RGBA", img.size, (40, 40, 60, 255)); f3.alpha_composite(img)
        f3.resize((f3.width // 2, f3.height // 2)).save(p / "atlas.png")


if __name__ == "__main__":
    main()
