#!/usr/bin/env python3
"""Draws every capture program of the app (tests/*_shot.c) on Linux, without a screen, and compares versions.
  pics.py lib <root> <out>                         every module compiled once, in lib.a
  pics.py draw <root> <lib> <out> <part> <parts>   out/<program>/*.jpg and out/<program>.json
  pics.py compare <all> <out>                      result.txt, pics.json and sheets of what matches neither old version"""
import sys, os, re, glob, json, time, shutil, subprocess, calendar, threading, uuid, concurrent.futures as cf
SKIP = set('gfx_aurora gpu1080 gpunivel cbresenha dina_pisca pisca3 home_scroll homeanim celbotao_log cacheboost'.split())
BASE = ['NV_LINUX_DESKTOP', 'NV_TOUCH_UI', 'NV_SHOT_HOOKS']
PC = ['sdl2', 'SDL2_image', 'SDL2_ttf', 'glesv2', 'egl', 'zlib']
CC = os.environ.get('CC', 'clang')
NOW = calendar.timegm((2026, 12, 30, 20, 0, 0))
WRAP = r'''
#define _GNU_SOURCE
#include <time.h>
#include <sys/time.h>
#include <SDL2/SDL.h>
static double corrido(void) {
  static struct timespec m0; struct timespec m;
  clock_gettime(CLOCK_MONOTONIC, &m);
  if (!m0.tv_sec) m0 = m;
  return (double)(m.tv_sec - m0.tv_sec) + (double)(m.tv_nsec - m0.tv_nsec) * 1e-9;
}
time_t __wrap_time(time_t *t) { time_t v = (time_t)NV_NOW + (time_t)corrido(); if (t) *t = v; return v; }
int __wrap_gettimeofday(struct timeval *tv, void *tz) {
  double d = corrido(); (void)tz;
  if (tv) { tv->tv_sec = (time_t)NV_NOW + (time_t)d; tv->tv_usec = (suseconds_t)((d - (double)(time_t)d) * 1e6); }
  return 0;
}
int __real_SDL_GL_SetAttribute(SDL_GLattr a, int v);
static void es(void) {
  __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  __real_SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
}
int __wrap_SDL_GL_SetAttribute(SDL_GLattr a, int v) {
  if (a == SDL_GL_CONTEXT_MAJOR_VERSION || a == SDL_GL_CONTEXT_MINOR_VERSION || a == SDL_GL_CONTEXT_PROFILE_MASK) { es(); return 0; }
  return __real_SDL_GL_SetAttribute(a, v);
}
SDL_Window *__real_SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 f);
SDL_Window *__wrap_SDL_CreateWindow(const char *t, int x, int y, int w, int h, Uint32 f) { es(); return __real_SDL_CreateWindow(t, x, y, w, h, f); }
'''
def pkg(what): return subprocess.check_output(['pkg-config', what] + PC, text=True).split()
def flags(defs=()): return ['-std=gnu11', '-O1', '-g0', '-w'] + ['-D' + d for d in BASE + list(defs)] + ['-Isrc', '-Itests'] + pkg('--cflags')
def sources(root): return sorted(os.path.relpath(f, root) for f in glob.glob(root + '/src/*.c') + glob.glob(root + '/src/dts/*.c') if not f.endswith('/src/main.c'))
def cc(root, src, obj, defs=(), log=None):
    r = subprocess.run([CC] + flags(defs) + ['-c', src, '-o', obj], cwd=root, capture_output=True, text=True)
    if r.returncode and log is not None: log.append(src + ': ' + '\n'.join([l for l in r.stderr.splitlines() if 'error' in l][:6]))
    return r.returncode == 0
def lib(root, out):
    root, out = os.path.abspath(root), os.path.abspath(out); os.makedirs(out + '/o', exist_ok=True); log = []; t = time.time()
    S = sorted(sources(root), key=lambda s: -os.path.getsize(root + '/' + s)); O = [out + '/o/' + s.replace('/', '__') + '.o' for s in S]
    with cf.ThreadPoolExecutor(os.cpu_count()) as x: ok = list(x.map(lambda p: cc(root, p[0], p[1], (), log), zip(S, O)))
    print(f'{sum(ok)} of {len(S)} modules in {time.time() - t:.0f}s'); print('\n'.join(log))
    open(out + '/wrap.c', 'w').write(WRAP)
    subprocess.run([CC, '-O1', '-w', f'-DNV_NOW={NOW}'] + pkg('--cflags') + ['-c', out + '/wrap.c', '-o', out + '/wrap.o'], check=True)
    if os.path.exists(out + '/lib.a'): os.remove(out + '/lib.a')
    open(out + '/rsp', 'w').write('\n'.join(o for o, k in zip(O, ok) if k)); subprocess.run(['ar', 'rcs', out + '/lib.a', '@' + out + '/rsp'], check=True)
    shutil.rmtree(out + '/o'); sys.exit(0 if all(ok) else 1)
def script(root, prog):
    p = f'{root}/tests/{prog}_shot.sh'; return open(p, encoding='utf-8', errors='replace').read() if os.path.exists(p) else ''
def defines(sh):
    d = set(re.findall(r'-D([A-Z][A-Z0-9_]+)(?=[\s\\"\'])', sh)); return sorted(x for x in d if re.search(r'TESTE|HOOKS|TEST$|SHOT|CAPTURA|DEBUG', x) and x not in BASE)
_txt = {}
def text(root, src):
    if src not in _txt:
        t = open(f'{root}/{src}', encoding='utf-8', errors='replace').read()
        for i in re.findall(r'#include\s+"([\w/]+\.inc)"', t):
            if os.path.exists(f'{root}/src/{i}'): t += open(f'{root}/src/{i}', encoding='utf-8', errors='replace').read()
        _txt[src] = t
    return _txt[src]
LK = threading.Lock()
def exe(root, L, prog, W):
    sh = script(root, prog); defs = defines(sh); log = []; O = []; os.makedirs(W, exist_ok=True)
    t = f'{W}/{prog}.o'
    if not cc(root, f'tests/{prog}_shot.c', t, defs, log): return None, 'BUILD ' + ' '.join(log)[:900], defs
    for d in defs:   # the modules that change with this switch
        with LK: m = [s for s in sources(root) if re.search(r'\b' + d + r'\b', text(root, s))]
        for s in m:
            o = f'{W}/{"_".join(defs)}__{s.replace("/", "__")}.o'
            if o in O: continue
            if not os.path.exists(o) and not cc(root, s, o + f'.{prog}', defs, log): return None, 'BUILD ' + ' '.join(log)[:900], defs
            if os.path.exists(o + f'.{prog}'): os.replace(o + f'.{prog}', o)
            O.append(o)
    wraps = ['time', 'gettimeofday', 'SDL_GL_SetAttribute', 'SDL_CreateWindow'] + re.findall(r'--wrap=([\w]+)', sh)
    ex = []
    for x in dict.fromkeys(re.findall(r'tests/([\w-]+\.c)\b', sh)):
        if x == f'{prog}_shot.c' or not os.path.exists(f'{root}/tests/{x}'): continue
        if re.search(r'\bint\s+main\s*\(', open(f'{root}/tests/{x}', encoding='utf-8', errors='replace').read()): continue
        ex.append(x)
    e = f'{W}/{prog}'
    for extra in ([], ex) if ex else ([],):
        E = []
        for x in extra:
            o = f'{W}/{prog}__{x}.o'
            if cc(root, 'tests/' + x, o, defs, log): E.append(o)
        r = subprocess.run([CC, t] + E + O + [L + '/lib.a', L + '/wrap.o', '-Wl,-z,muldefs'] + ['-Wl,--wrap=' + w for w in dict.fromkeys(wraps)] + pkg('--libs') + ['-pthread', '-lm', '-ldl', '-rdynamic', '-o', e], capture_output=True, text=True)
        if not r.returncode: return e, '', defs
    u = sorted(set(re.findall(r'undefined reference to `([^\']+)', r.stderr))); return None, 'LINK ' + (' '.join(u[:12]) or r.stderr[-600:]), defs
def small(src, dst):
    from PIL import Image
    im = Image.open(src).convert('RGB'); w = min(960, im.size[0]); im.resize((w, max(1, round(im.size[1] * w / im.size[0]))), Image.BILINEAR).save(dst, quality=90)
def one(root, L, out, prog, W):
    t0 = time.time(); R = {'prog': prog}
    try:
        e, err, R['defs'] = exe(root, L, prog, W)
        if not e: R['state'] = err; return R
        sh = script(root, prog); n = 'nuvio-' + prog; m = re.search(r'mktemp -d "?\$\{TMPDIR:-/tmp\}/([\w.-]+?)[.-]?X{4,}', sh); n = m.group(1) if m else n
        tmp = f'{W}/t-{prog}'; raw = f'{W}/r-{prog}'; shutil.rmtree(raw, ignore_errors=True); os.makedirs(raw + '/x'); os.makedirs(tmp + '/run', exist_ok=True)
        dados = f'{tmp}/{n}.{uuid.uuid4().hex[:8]}'; os.makedirs(dados)
        env = dict(os.environ, NUVIO_DADOS=dados, NUVIO_TESTE_DIR=dados, TMPDIR=tmp, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='x11', LIBGL_ALWAYS_SOFTWARE='1', XDG_RUNTIME_DIR=tmp + '/run', TZ='UTC',
                   http_proxy='http://127.0.0.1:9', https_proxy='http://127.0.0.1:9', no_proxy='127.0.0.1,localhost', NUVIO_SHOT_IDIOMA='1', NUVIO_SHOT_EN='1', PESSOAS_IDIOMA='1', NUVIO_SHOT_VIDRO='1')
        log = f'{out}/{prog}.log'; t = time.time()
        with open(log, 'wb') as f: rc = subprocess.run(['timeout', '-k', '5', os.environ.get('SECS', '240'), 'xvfb-run', '-a', '-s', '-screen 0 1920x1920x24', e, raw + '/x'], cwd=root, env=env, stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL).returncode
        R['rc'] = rc; R['secs'] = round(time.time() - t); k = 0; os.makedirs(f'{out}/{prog}', exist_ok=True)
        for r, _, fs in os.walk(raw):
            for q in sorted(fs):
                if not q.lower().endswith(('.bmp', '.png')): continue
                nm = re.sub(r'^x(__|-|_)', '', os.path.relpath(os.path.join(r, q), raw).replace('/', '__').rsplit('.', 1)[0])
                try: small(os.path.join(r, q), f'{out}/{prog}/{nm}.jpg'); k += 1
                except Exception: pass
        R['pictures'] = k; R['state'] = 'ok' if rc == 0 else 'timeout' if rc in (124, 137) else f'exit {rc}'
        s = open(log, encoding='utf-8', errors='replace').read()
        if rc: open(log, 'w', encoding='utf-8').write(s[-5000:])
        else: os.remove(log)
        shutil.rmtree(raw, ignore_errors=True); shutil.rmtree(tmp, ignore_errors=True); os.remove(e)
    except Exception as x: R['state'] = 'script: ' + repr(x)[:300]
    finally: R['total'] = round(time.time() - t0)
    return R
def draw(root, L, out, part, parts):
    root, L, out = map(os.path.abspath, (root, L, out)); os.makedirs(out, exist_ok=True); W = os.path.abspath('work-pics')
    for p in glob.glob(root + '/tests/*_shot.c'):   # sample texts in English
        s = open(p, encoding='utf-8', errors='surrogateescape').read(); n = re.sub(r'\bidioma 0(?=\\n|")', r'idioma 1\\nidiomaAutoLocal 0', s)
        if n != s: open(p, 'w', encoding='utf-8', errors='surrogateescape').write(n)
    P = sorted(os.path.basename(p)[:-7] for p in glob.glob(root + '/tests/*_shot.c')); P = [p for p in P if p not in SKIP]
    if os.environ.get('ONLY'): P = [p for p in P if p in os.environ['ONLY'].split()]
    P = [p for i, p in enumerate(P) if i % parts == part]
    def go(p):
        r = one(root, L, out, p, W); json.dump(r, open(f'{out}/{p}.json', 'w')); print(p, r.get('state'), r.get('pictures', 0), 'pictures', r.get('total'), 's', flush=True)
    with cf.ThreadPoolExecutor(2) as x: list(x.map(go, P))
def compare(al, out):
    from PIL import Image, ImageChops, ImageStat, ImageDraw
    os.makedirs(out + '/sheets', exist_ok=True); T = ('legacy', 'iqui', 'join'); R = {}
    for d in sorted(glob.glob(al + '/pics-*')):
        t = os.path.basename(d).split('-')[1]
        for j in glob.glob(d + '/**/*.json', recursive=True): r = json.load(open(j)); r['dir'] = j[:-5]; R.setdefault(r['prog'], {})[t] = r
    def diff(a, b):
        x, y = Image.open(a), Image.open(b)
        if x.size != y.size: return [999, 999]
        d = ImageChops.difference(x, y).convert('L'); return [round(ImageStat.Stat(d).mean[0], 2), d.resize((48, max(1, round(48 * d.size[1] / d.size[0]))), Image.BOX).getextrema()[1]]
    same = lambda v: v is not None and v[1] <= 12 and v[0] < 1.2
    J = {}; lines = []; mix = {}; cnt = dict(same=0, like219=0, likeiqui=0, neither=0, onlyjoin=0)
    for p in sorted(R):
        r = R[p]; pic = {t: {os.path.basename(f)[:-4]: f for f in glob.glob(glob.escape(r[t]['dir']) + '/*.jpg')} if t in r else {} for t in T}; D = {}
        for n in sorted(pic['join']):
            v = {t: diff(pic[t][n], pic['join'][n]) if n in pic[t] else None for t in ('legacy', 'iqui')}
            a, b = same(v['legacy']), same(v['iqui']); k = 'onlyjoin' if v['legacy'] is None and v['iqui'] is None else 'same' if a and b else 'like219' if a else 'likeiqui' if b else 'neither'
            cnt[k] += 1; D[n] = [k, v['legacy'], v['iqui']]
            if k == 'neither': mix.setdefault(p, []).append(n)
        lost = {t: sorted(set(pic[t]) - set(pic['join'])) for t in ('legacy', 'iqui')}
        J[p] = {'state': {t: r[t].get('state') if t in r else '-' for t in T}, 'n': {t: len(pic[t]) for t in T}, 'pics': D, 'lost': lost}
        s = J[p]['state']; c = {}
        for v in D.values(): c[v[0]] = c.get(v[0], 0) + 1
        lines.append(f"{p}: " + ' | '.join(f'{t} {str(s[t])[:160]} {J[p]["n"][t]}' for t in T) + ' | ' + ', '.join(f'{v} {k}' for k, v in c.items()))
    bad = [p for p in J if J[p]['state']['join'] not in ('ok',) and 'ok' in (J[p]['state']['legacy'], J[p]['state']['iqui'])]
    head = [f'{len(J)} programs, pictures of the join: ' + ', '.join(f'{v} {k}' for k, v in cnt.items()), '', f'ONLY FAILS IN THE JOIN ({len(bad)}): ' + ' '.join(bad), '', f'MATCHES NEITHER ({sum(map(len, mix.values()))} pictures): ' + ' '.join(f'{p}({len(v)})' for p, v in mix.items()), '']
    open(out + '/result.txt', 'w').write('\n'.join(head + lines) + '\n'); json.dump(J, open(out + '/pics.json', 'w'), indent=0); print('\n'.join(head))
    for p, N in mix.items():
        for k in range(0, len(N), 5):
            rows = []
            for n in N[k:k + 5]:
                c = [Image.open(glob.glob(glob.escape(R[p][t]['dir']) + '/' + glob.escape(n) + '.jpg')[0]) if t in R[p] and os.path.exists(R[p][t]['dir'] + '/' + n + '.jpg') else None for t in T]
                c = [x and x.resize((620, max(1, round(x.size[1] * 620 / x.size[0])))) for x in c]; rows.append((n, c, max(x.size[1] for x in c if x)))
            s = Image.new('RGB', (1880, sum(h + 20 for _, _, h in rows)), (28, 28, 32)); d = ImageDraw.Draw(s); y = 0
            for n, c, h in rows:
                d.text((4, y + 4), f'{p} / {n}     [219 | iqui27 | join]   {J[p]["pics"][n][1:]}', fill=(255, 220, 90))
                for i, x in enumerate(c):
                    if x: s.paste(x, (i * 630, y + 20))
                y += h + 20
            s.save(f'{out}/sheets/{p}-{k // 5}.jpg', quality=82)
if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'lib': lib(a[1], a[2])
    elif a[0] == 'draw': draw(a[1], a[2], a[3], int(a[4]), int(a[5]))
    else: compare(a[1], a[2])
