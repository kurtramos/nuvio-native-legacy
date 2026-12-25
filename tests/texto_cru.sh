#!/bin/bash
# O que nao e texto da interface nunca passa pela traducao: a fala da legenda, o que a pessoa
# digita, a palavra que a busca do guia realca, e os nomes de perfil, de aparelho, de amigo, de
# lista, de categoria, de canal, de capitulo e de time. text.c traduz tudo o que txt_linha e parentes recebem, e uma linha igual a uma chave saia trocada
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
  corta salvospainel.c 'static void desenhaSecao('
  corta guia.c 'static const char *catRotulo('
  corta guia.c 'static float blocoCru('
  corta biblioteca.c 'static const char *nomeLista('
} > "$d/cru.inc"
[ "$(wc -l < "$d/cru.inc")" -gt 160 ] || { echo "as funcoes de desenho mudaram de nome nas fontes"; exit 1; }
ruim=0   # as duas partes correm sempre: a tabela diz a linha mesmo se a parte em C falhar
{ $CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -DNV_GLES_NO_MAC \
  tests/texto_cru.c src/idioma.c -I"$d" -Itests/falsos -I"$FONTES" -Isrc -lm -lpthread -o "$d/t" -O1 -g &&
"$d/t"; } || ruim=1
# As linhas soltas: estes textos so podem ir para as versoes sem traducao.
python3 - "$FONTES" <<'PY' || ruim=1
import re, sys
CRUS = {
    'spotlight.c': ['consulta', 'antes', 'pal'], 'busca.c': ['consulta', 'antes'], 'teclado.c': ['texto', 'antes'],
    'legacytubeui.c': ['consulta', 'sugV[i]', 'it->canal', 'pag.it.canal', 'menuItem.canal', 'meta',
                       'c->autor', 'rv[k].autor'],
    'player.c': ['tent', 'capituloNome', 'nm'], 'ltmenu.c': ['in->c[k].nome', 'tt', 'it->sub', 'ap', 'meta', 'c->autor'], 'legendasui.c': ['tent', 'atual'],
    'ajustes_ux_ltfeed_desenho.inc': ['nome'], 'ajustes_ux_cast_desenho.inc': ['p->nome'],
    'perfilsel.c': ['p->nome', 'ini'], 'central.c': ['p->nome'], 'menu.c': ['p->nome', 'ini'],
    # Perfil e conta nos Ajustes.
    'ajustes_ux_desenho.inc': ['nb'], 'ajustes_ux_perfil_desenho.inc': ['tit[0]'], 'ajustes_ux_visual.inc': ['p->nome'],
    'ajustes_ux_secoes.inc': ['nm', 'p->nome'], 'ajustes_ux_v2.inc': ['vb'],
    # Pessoas, listas e categorias.
    'amigoperfil.c': ['perf.a.nome'], 'amigosfil.c': ['nome'], 'amigosfil_estilos.inc': ['a->nome'],
    'amigostitulo_ui.c': ['am->nome'], 'perfil.c': ['am->nome', 'nm'], 'pessoas.c': ['l->rot'], 'recenviar.c': ['nome'],
    'ilha.c': ['c->pessoa'], 'home.c': ['cItem->socialNome'],
    'salvospainel.c': ['nome', 'popL[i].rot', 'popTitulo'], 'biblioteca.c': ['l->titulo', 'aberta.titulo', 'nomeLista'],
    # Canais, grupos e contas da TV ao vivo.
    'guia.c': ['c->nome', 'linhaNome', 'F->nome', 'F->gi[g].nome', 'fCatNome', 'catRotulo'],
    'aovivoui.c': ['b->nome', 'nome', 'o->nome'], 'multivisao.c': ['q[foco].f.nome', 'q[i].f.nome'],
    # Times e atletas ("Final" e os outros estados continuam a passar pela traducao).
    'arena_ui.inc': ['g->casa', 'g->fora', 'j->casa', 'j->fora', 'nC', 'nF', 'cl[i].nome', 'tms[i].nome',
                     'arTimeHub.nome', 'arCentralJogo.casa', 'arCentralJogo.fora'],
    'arena2_ui.inc': ['g->casa', 'g->fora', 's->casa', 's->fora', 'cl[i].nome', 'tms[i].nome',
                      'arPhWatchJogo.casa', 'arPhWatchJogo.fora'],
    'arena_central.inc': ['nm', 'mcNomeCurto', 'A->nome', 'mc.lado[s].lidNome[lk]'],
    'jogosui.c': ['nome', 'tb'],
}
traduz = re.compile(r'\b(txt_linha|txt_linha_corta|txt_linha_corta_familia|txt_linha_corta_enfase|txt_linha_familia|txt_largura|txt_bloco|ajTxt|ajTxtC|txtIlha)\(')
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
        # Sem as frases nem o que ja e i18n(...): em `nome[0] ? nome : i18n("Perfil")` o nome conta na mesma.
        solto = re.sub(r'"(?:[^"\\]|\\.)*"|i18n\([^()"]*\)', '', a[1]) if len(a) > 1 else ''
        if any(re.search(r'(?<![\w>.])' + re.escape(c) + r'(?!\w)', solto) for c in crus):
            ruins += 1
            print('%s:%d: %s traduz "%s"' % (arq, s.count('\n', 0, m.start()) + 1, m.group(1), a[1]))
# Nomes que passam por uma variavel usada tambem para textos do app, ou por plrui_*, que traduz.
def leia(a): return open(sys.argv[1] + '/' + a, encoding='utf-8').read().replace('\r\n', '\n')
g, p, av, pf = leia('guia.c'), leia('player.c'), leia('aovivoui.c'), leia('perfil.c')
canto = [p.find('(TXT_G18M, rot,', m.end()) for m in re.finditer(r'itemCanal\.titulo\[0\] \? itemCanal\.titulo : i18n\("Canal"\)\);', p)]
for certo, porque in (
    ('txt_linha_corta(TXT_PG_ROTULO, tit,' not in g, 'guia.c: o nome do canal no cartao das opcoes'),
    (not re.search(r'i18n\("Canal"\), c->cat >= 0 \? cats\[', g), 'guia.c: a secao do app fica em portugues no item do canal'),
    ('plrui_kicker(nome' not in av, 'aovivoui.c: o nome do canal no aviso de erro'),
    (len(canto) >= 2 and all(i > 0 and '_cru' in p[i - 60:i] for i in canto), 'player.c: o nome do canal no canto e na barra'),
    (re.search(r'i18n_pausar\(1\);[^\n]*\n\s*ws = seletorAmigos\([^;]*;\n\s*i18n_pausar\(0\);', pf), 'perfil.c: os nomes do seletor de amigos')):
    vistos += 1
    if not certo: ruins += 1; print('traduz um nome: ' + porque)
print('textos crus: %d chamadas conferidas, %d traduzidas por engano' % (vistos, ruins))
sys.exit(1 if ruins else 0)
PY
exit $ruim
