// Canais gratuitos do iptv-org: a parte pura (src/iptvorg.c). Ver tests/iptvorg.sh.
#include "iptvorg.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
int main(void){char b[256],c[40];
assert(iptvorg_pais_caminho("PH",c,sizeof c)&&!strcmp(c,"countries/ph"));
assert(iptvorg_pais_caminho("GB",c,sizeof c)&&!strcmp(c,"countries/uk"));
assert(!iptvorg_pais_caminho("P",c,sizeof c));
assert(iptvorg_url("countries/ph",b,sizeof b)&&!strcmp(b,"https://iptv-org.github.io/iptv/countries/ph.m3u"));
assert(iptvorg_url("countries/int",b,sizeof b));
assert(!iptvorg_url("countries/xyz",b,sizeof b));
assert(!iptvorg_url("index",b,sizeof b));
assert(!iptvorg_url("languages/en",b,sizeof b));
assert(iptvorg_caminho("https://iptv-org.github.io/iptv/categories/news.m3u",c,sizeof c)&&!strcmp(c,"categories/news"));
assert(iptvorg_caminho("http://iptv-org.github.io/iptv/languages/kor.m3u",c,sizeof c)&&!strcmp(c,"languages/kor"));
assert(!iptvorg_caminho("https://iptv-org.github.io/iptv/index.m3u",c,sizeof c));
assert(!iptvorg_caminho("https://example.com/iptv/countries/ph.m3u",c,sizeof c));
assert(iptvorg_grande("languages/eng")&&!iptvorg_grande("countries/ph"));
const IptvOrgLista *l;int n=iptvorg_categorias(&l);for(int i=0;i<n;i++)assert(iptvorg_url(l[i].caminho,b,sizeof b));
n=iptvorg_idiomas(&l);for(int i=0;i<n;i++)assert(iptvorg_url(l[i].caminho,b,sizeof b));
puts("ok");return 0;}
