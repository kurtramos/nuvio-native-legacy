"""The "2.1" badge on the icon and TV banner of the side-by-side test app (merge/2.1).

Reads the real icon files and writes the badged ones to android/selo21/, in the same
folders as android/app/src/main/res. The build of merge/2.1 copies them over; the
everyday Nuvio Legacy+ never changes.

With "catchup" it makes the orange "2.1+" badge of the third app (catchup/2.1: ours joined
with the newest 2.1 work of iqui27) in android/selo21c/.

Use:  python -I -X utf8 tools/legacyplus_selo21.py [catchup]
"""
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

RAIZ = Path(__file__).resolve().parent.parent
RES = RAIZ / "android" / "app" / "src" / "main" / "res"
CATCHUP = "catchup" in sys.argv[1:]
OUT = RAIZ / "android" / ("selo21c" if CATCHUP else "selo21")
LABEL = "2.1+" if CATCHUP else "2.1"
COLOURS = ((255, 159, 28), (239, 68, 68)) if CATCHUP else ((58, 160, 255), (139, 92, 246))
K = 4  # drawn 4x and reduced: smooth edges


def pill(h):
    H = h * K
    font = ImageFont.truetype(str(RAIZ / "deploy/app/fonts/Montserrat-Bold.ttf"), int(H * .62))
    w = int(font.getlength(LABEL) + H * .72)
    g = Image.new("RGB", (w, H))
    d = ImageDraw.Draw(g)
    for x in range(w):
        d.line([(x, 0), (x, H)], fill=tuple(int(a + (b - a) * x / w) for a, b in zip(*COLOURS)))
    m = Image.new("L", (w, H))
    ImageDraw.Draw(m).rounded_rectangle((0, 0, w - 1, H - 1), H // 2, fill=255)
    d.text((w / 2, H / 2), LABEL, font=font, fill="white", anchor="mm")
    g = g.convert("RGBA")
    g.putalpha(m)
    return g


def badge(name, h, right, top, ring=0, rgb=False):
    im = Image.open(RES / name).convert("RGBA")
    big = im.resize((im.width * K, im.height * K), Image.LANCZOS)
    p = pill(h)
    x, y, g = right * K - p.width, top * K, ring * K
    if ring:  # keeps the badge apart from the play symbol
        ImageDraw.Draw(big).rounded_rectangle((x - g, y - g, x + p.width + g, y + p.height + g),
                                              (p.height + 2 * g) // 2, fill=(20, 26, 50, 255))
    big.alpha_composite(p, (x, y))
    out = big.resize(im.size, Image.LANCZOS)
    (OUT / name).parent.mkdir(parents=True, exist_ok=True)
    (out.convert("RGB") if rgb else out).save(OUT / name, optimize=True)


badge("mipmap-nodpi/ic_launcher.png", 40, 184, 8, rgb=True)
badge("drawable-nodpi/banner.png", 34, 308, 12, rgb=True)
badge("drawable-nodpi/ic_launcher_frente.png", 48, 312, 106, ring=5)  # inside the safe circle
