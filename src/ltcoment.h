// OS COMENTARIOS DO VIDEO DO LEGACYTUBE, num lugar so: o menu do player
// (ltmenu.c) e a pagina do video (legacytubeui.c) mostram a MESMA lista. So
// leitura. Busca em fundo (LegacyTube.kt "comentarios" e "respostas"); 40 por
// vez, no maximo LTCOM_MAX por video, e as respostas so quando a pessoa abre.
#ifndef NV_LTCOMENT_H
#define NV_LTCOMENT_H
#include "ltplayer.h"

#define LTCOM_MAX  100
#define LTCOM_RESP 10       // respostas mostradas por comentario

enum { LTCOM_NADA = 0, LTCOM_LENDO = 1, LTCOM_PRONTO = 2, LTCOM_ERRO = -1 };

typedef struct {
  int estado, n, mais, desligados, carregando;   // estado: LTCOM_*
  long long total;                               // < 0 = desconhecido
} LtcEstado;

// O video da vez: outro id esquece os do anterior e pede a primeira pagina. O
// mesmo id nao pede de novo. Chamar a cada quadro nao custa nada.
void ltcom_video(const char *id);
void ltcom_estado(LtcEstado *e);
// Pede a proxima pagina, ou de novo a primeira depois de um erro.
void ltcom_mais(void);
// O comentario i (0..n-1). A memoria e estavel ate o video mudar (so o fio da
// tela troca de video; o de busca so acrescenta no fim).
const LtpComent *ltcom_item(int i);
// RESPOSTAS de um comentario: abrir (pede na primeira vez) / fechar.
int  ltcom_respostas_aberta(int i);
void ltcom_respostas_alternar(int i);
// Estado (LTCOM_*) e as respostas ja lidas.
int  ltcom_respostas(int i, const LtpComent **v, int *n);

#endif
