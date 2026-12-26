// CANAIS GRATUITOS DO IPTV-ORG (https://github.com/iptv-org/iptv).
//
// O projeto publica listas M3U publicas em iptv-org.github.io/iptv/:
// countries/<iso2>.m3u, categories/<id>.m3u e languages/<iso639-3>.m3u. Cada
// lista que a pessoa escolhe nos Ajustes vira uma conta M3U comum
// ("iptv-org · Philippines"): o mesmo parser, cache e tetos das outras (m3u.c).
//
// Nada de URL de stream aqui: so o endereco das listas. A lista completa
// (index.m3u, ~10 mil canais) nunca e oferecida: numa TV de 1 GB as listas por
// pais, categoria ou idioma sao o tamanho certo.
//
// Modulo puro: sem SDL, sem rede, sem disco.
#ifndef NV_IPTVORG_H
#define NV_IPTVORG_H
#include <stddef.h>

#define IPTVORG_BASE "https://iptv-org.github.io/iptv/"
// Quantas listas do iptv-org podem estar ligadas ao mesmo tempo (memoria e
// tempo de carga do guia numa TV de 1 GB).
#define IPTVORG_MAX_LISTAS 6
#define IPTVORG_CAMINHO 32

// Uma lista do catalogo: caminho sem ".m3u" ("categories/news"), o nome em
// portugues (chave do i18n) e se a lista e grande (milhares de canais: o guia
// mostra so a parte que cabe no teto de canais).
typedef struct { const char *caminho, *nome; int grande; } IptvOrgLista;

// As categorias e os idiomas oferecidos, na ordem da tela.
int iptvorg_categorias(const IptvOrgLista **out);
int iptvorg_idiomas(const IptvOrgLista **out);

// "countries/ph" a partir do codigo ISO de duas letras ("PH"). O iptv-org usa
// "uk" para o Reino Unido (GB). 0 se o codigo nao for duas letras.
int iptvorg_pais_caminho(const char *iso2, char *dst, size_t n);
// Endereco da lista: IPTVORG_BASE + caminho + ".m3u". 0 se nao couber ou se o
// caminho nao for um dos formatos aceitos.
int iptvorg_url(const char *caminho, char *dst, size_t n);
// O caminho de uma URL que e lista do iptv-org (o inverso de iptvorg_url).
// 0 para qualquer outra URL.
int iptvorg_caminho(const char *url, char *dst, size_t n);
// 1 se a lista do caminho e grande (ver IptvOrgLista.grande).
int iptvorg_grande(const char *caminho);

#endif
