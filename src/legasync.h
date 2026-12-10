// LEGASYNC: o que o Nuvio nao sincroniza, guardado na conta Nuvio pelo mesmo
// blob de ajustes do perfil (sync_pull/push_profile_settings_blob), na chave
// "legasync_v1" (e no Google Drive, legadrive.h). Leva a Live TV inteira do
// perfil — contas M3U, Xtream e Stalker, listas por URL, grupos escolhidos,
// categorias ocultas, favoritos, add-ons escondidos e grades escolhidas do
// guia — e, como EXTRAS (vao enquanto cabem; os que nao cabem seguem na lista
// "fora" e a outra TV nao apaga os dela): a biblioteca do LegacyTube e do
// LegacyMusic, as fileiras da home (sem o limite de memoria da TV), a fonte e
// a arte escolhidas por titulo, as categorias dos Salvos e os lembretes.
//
// Opt-in (Ajustes > Live TV > "LegaSync: Live TV e LegacyTube"), porque endereco
// de lista e conta de IPTV levam usuario e senha, e o blob guarda tudo como
// esta. Numa TV sem nenhuma Live TV configurada, a copia da conta e restaurada
// sozinha e o LegaSync fica ligado nela tambem.
//
// Regra: a copia mais nova vence, inteira. "Mais nova" e o instante da ultima
// mudanca local registrada por quem enviou; uma TV so aplica a copia da conta
// quando ela e mais nova que a ultima mudanca local dela.
#ifndef NV_LEGASYNC_H
#define NV_LEGASYNC_H

// Fio da tela, todo quadro (barato: confere os arquivos a cada 10 s).
void legasync_passo(void);
// O objeto JSON a costurar no blob (chave "legasync_v1"), ou NULL quando
// desligado / nada a enviar. Fio do sync. Quem chama libera.
char *legasync_exportar(void);
// O blob da conta acabou de chegar (fio da tela): aplica a copia da Live TV se
// ela for mais nova. 1 quando trocou alguma coisa.
int  legasync_aplicar_blob(const char *blob);
// O mesmo, com o objeto da copia na mao (aponta para o '{'): o do Google Drive.
int  legasync_aplicar_objeto(const char *obj);
// O ajuste foi ligado/desligado (ajustes.c).
void legasync_ajuste_mudou(void);

// --- puro, exposto para teste ---------------------------------------------
// FNV-1a de 64 bits, continuavel (h = 0 comeca).
unsigned long long legasync_hash(unsigned long long h, const char *s);
// "xtream-p3-s7.txt" com perfil 3 -> "xtream-p{P}-s7.txt" (e o inverso).
void legasync_nome_generico(const char *nome, int perfil, char *dst, unsigned n);
void legasync_nome_local(const char *generico, int perfil, char *dst, unsigned n);

#endif
