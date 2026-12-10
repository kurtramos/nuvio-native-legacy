// CHAVES CLEARKEY DAS LISTAS M3U (#646). Listas de IPTV mandam a chave de cada
// canal DASH cifrado em #KODIPROP:inputstream.adaptive.license_key. O guia
// guarda aqui (memoria, URL em hash) ao carregar a lista, e na hora de tocar
// o canal registra as chaves dele no registro do ClearKey (clearkey.h), que e
// onde o proxy (Samsung/LG) e o NvPlayer (Android) procuram. O registro tem
// so 32 lugares: por isso a lista inteira fica aqui e so o canal tocado vai.
#ifndef NV_M3UCHAVES_H
#define NV_M3UCHAVES_H

// pares: "kid:chave,..." (ltv_m3u_chaves). SEGREDO: nunca vai a log ou disco.
void m3uchaves_guardar(const char *url, const char *pares);
// Registra no ClearKey as chaves guardadas para `url`. Devolve quantos pares.
int  m3uchaves_registrar(const char *url);

#endif
