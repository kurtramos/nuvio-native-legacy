#!/bin/bash
# O que nao e texto da interface nunca passa pela traducao: a fala da legenda, o que a pessoa
# digita, a palavra que a busca do guia realca, e os nomes de perfil e de aparelho. text.c
# traduz tudo o que txt_linha e parentes recebem, e uma linha igual a uma chave saia trocada
# (legenda "Agora" -> "Now", "By quality" -> "By Wedlity", perfil "Rosa" -> "Rose").
# As funcoes de desenho e a tabela de ingles sao as de verdade; o texto na tela e anotado.
#
#   bash tests/texto_cru.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-texto-cru.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
corta() { awk -v ini="$2" 'index($0, ini) == 1 { on = 1 } on { print } on && /^}/ { exit }' "$FONTES/$1"; }
{
  corta spotlight.c 'static const char *achaRealce('
  corta spotlight.c 'static float textoRealce('
  grep '^#define PLR_LEG_LINHAS\|^#define PLR_LEG_LARG\|^typedef struct { TxtLinha cor\[PLR_LEG_LINHAS\]' "$FONTES/player.c"
  corta player.c 'static void blocoLinha('
  corta player.c 'static void montarBloco('
  echo 'typedef struct { TxtLinha cor, borda; } Leg2Linha;'
  corta legendasui.c 'static void visualLinha('
  corta legendasui.c 'static int quebrar('
  corta legacytubeui.c 'static void desenharSugestoes(void) {'
} > "$d/cru.inc"
[ "$(wc -l < "$d/cru.inc")" -gt 160 ] || { echo "as funcoes de desenho mudaram de nome nas fontes"; exit 1; }
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DNV_GLES_NO_MAC \
  tests/texto_cru.c src/idioma.c -I"$d" -Itests/falsos -I"$FONTES" -Isrc -lm -o "$d/t" -O1 -g
"$d/t"
# As linhas soltas: estes textos so podem ir para as versoes sem traducao.
python3 - "$FONTES" <<'PY'
import re, sys
CRUS = {
    'spotlight.c': ['consulta', 'antes', 'pal'], 'busca.c': ['consulta', 'antes'], 'teclado.c': ['texto', 'antes'],
    'legacytubeui.c': ['consulta', 'sugV[i]'], 'player.c': ['tent'], 'legendasui.c': ['tent', 'atual'],
    'ajustes_ux_ltfeed_desenho.inc': ['nome'], 'ajustes_ux_cast_desenho.inc': ['p->nome'],
    'perfilsel.c': ['p->nome', 'ini'], 'central.c': ['p->nome'], 'menu.c': ['p->nome', 'ini'],
}
traduz = re.compile(r'\b(txt_linha|txt_linha_corta|txt_linha_corta_familia|txt_linha_corta_enfase|txt_linha_familia|txt_largura|txt_bloco)\(')
ruins = vistos = 0
def argumentos(s, i):
    args, nivel, ini = [], 1, i
    while nivel and i < len(s):
        c = s[i]
        if c == '"':
            i += 1
            while s[i] != '"': i += 2 if s[i] == '\\' else 1
        elif c in '([{': nivel += 1
        elif c in ')]}': nivel -= 1
        if (c == ',' and nivel == 1) or not nivel: args.append(s[ini:i].strip()); ini = i + 1
        i += 1
    return args
for arq, crus in CRUS.items():
    s = open(sys.argv[1] + '/' + arq, encoding='utf-8').read()
    for m in traduz.finditer(s):
        a = argumentos(s, m.end())
        vistos += 1
        if len(a) > 1 and any(re.search(r'(?<![\w>.])' + re.escape(c) + r'(?!\w)', a[1]) for c in crus) and 'i18n(' not in a[1]:
            ruins += 1
            print('%s:%d: %s traduz "%s"' % (arq, s.count('\n', 0, m.start()) + 1, m.group(1), a[1]))
print('textos crus: %d chamadas conferidas, %d traduzidas por engano' % (vistos, ruins))
sys.exit(1 if ruins else 0)
PY
