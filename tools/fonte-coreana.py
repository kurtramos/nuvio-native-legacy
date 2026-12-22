#!/usr/bin/env python3
# Recorta a Noto Sans KR (OFL, variavel) para deploy/app/fonts/NotoSansKR-Subset.ttf:
# peso 400 estatico e SO os caracteres que src/idioma_ko.h usa (mais o ASCII e a
# pontuacao), para a TV sem fonte CJK de sistema desenhar a interface em coreano
# (text.c, ESC_COREANO). Rodar de novo quando a traducao coreana mudar.
#
#   python3 tools/fonte-coreana.py <NotoSansKR[wght].ttf>
#
# Precisa de fontTools (pip install fonttools).
import sys
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib import instancer
from fontTools import subset

RAIZ = Path(__file__).resolve().parent.parent


def main():
    if len(sys.argv) < 2:
        print(__doc__ or "uso: fonte-coreana.py <NotoSansKR[wght].ttf>")
        return 2
    texto = (RAIZ / "src" / "idioma_ko.h").read_text(encoding="utf-8")
    usados = set(ch for ch in texto if ord(ch) >= 0x1100)
    usados |= set(chr(c) for c in range(0x20, 0x7F))
    usados |= set("·…–—‘’“”•→›‹←↑↓")
    fonte = TTFont(sys.argv[1])
    if "fvar" in fonte:
        fonte = instancer.instantiateVariableFont(fonte, {"wght": 400})
    opc = subset.Options()
    opc.layout_features = ["*"]
    opc.name_IDs = ["*"]
    opc.notdef_outline = True
    sub = subset.Subsetter(opc)
    sub.populate(text="".join(sorted(usados)))
    sub.subset(fonte)
    saida = RAIZ / "deploy" / "app" / "fonts" / "NotoSansKR-Subset.ttf"
    fonte.save(saida)
    print("%s: %d caracteres, %d KB" % (saida.name, len(usados), saida.stat().st_size // 1024))
    return 0


if __name__ == "__main__":
    sys.exit(main())
