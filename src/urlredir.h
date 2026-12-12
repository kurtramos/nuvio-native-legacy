// URL DE REDIRECIONAMENTO NO LUGAR DA LISTA (Live TV, M3U/XMLTV por URL).
//
// POR QUE EXISTE. Uma conta M3U da TCL tinha como URL o link de um resultado do
// Google (https://www.google.com/url?q=<lista>&sa=...). Pedido, o Google
// responde HTTP 200 com uma pagina "Redirecting" de meta refresh, e o app lia
// 0 canais sem dizer por que. Aqui, sem rede nem estado (testado em
// tests/urlredir.c):
//   - urlredir_google: google.<tld>/url?q=... ou ?url=... vira a URL de
//     verdade, decodificada (%3A%2F%2F, %26, %3D...). Qualquer outra URL fica
//     como veio.
//   - urlredir_meta_refresh: o destino de uma pagina HTML curta com
//     <meta http-equiv="refresh" content="0; url=...">.
#ifndef NV_URLREDIR_H
#define NV_URLREDIR_H
#include <stddef.h>

// 1 = `url` e um redirecionamento do Google e `dst` recebe o destino
// (http:// ou https://). 0 = `dst` recebe `url` como veio (cortada se nao
// couber). `dst` pode ser o proprio `url`.
int urlredir_google(const char *url, char *dst, size_t n);

// 1 = `corpo` (`n` bytes, nao precisa de NUL) tem <meta http-equiv="refresh">
// com uma URL http(s) absoluta, que vai para `dst` com &amp; desfeito.
int urlredir_meta_refresh(const char *corpo, size_t n, char *dst, size_t nd);

#endif
