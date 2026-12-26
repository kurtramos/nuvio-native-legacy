// "ENVIAR PARA A TV": AS TELAS (Nuvio Legacy+ step 4; a rede e o protocolo
// estao em cast.h). Mockups aprovados: CastSheet (celular), CastPrompt (TV),
// CastRemote (celular).
//
// CELULAR: a folha "Enviar para a TV" sobe de baixo (o botao no player, no
// canal ao vivo e no "..." da pagina do titulo): a lista das TVs aparece uma a
// uma conforme respondem, "Continuar de 32:14", a fonte (a TV acha a propria /
// esta fonte exata) e "Tocar em <TV>". Na primeira vez mostra o codigo de 6
// digitos. Aceito, o player do celular para e o CONTROLE ocupa a tela: tocando
// em, titulo, barra de tempo, -10 / play / +10 (o "Passo do avanço"), Legendas,
// Áudio, Fontes, Velocidade (as listas vem da TV), "Trazer de volta para o
// celular" e "Parar transmissão". Voltar recolhe o controle numa pilula
// "Transmitindo para ..." no canto; tocar nela (ou no botao de novo) reabre.
//
// TV: o cartao no meio da tela escurecida ("<celular> quer transmitir"), com o
// codigo na primeira vez, e os botoes Sempre permitir / Só desta vez / Recusar.
// Depois, os avisos e o estado do player para o celular.
//
// Tudo desenha por cima do app (app_desenhar chama por ultimo), com a propria
// escala (piso de 125% no modo Celular, como a LegacyMusic) e os proprios
// alvos de ponteiro. Animacoes reduzidas / GPU fraca: so esvanecer.
#ifndef NV_CASTUI_H
#define NV_CASTUI_H
#include <SDL2/SDL.h>
#include "cast.h"

int  castui_pode_enviar(void);
void castui_abrir_envio(void);     // com transmissao ativa, abre o controle
void castui_abrir_controle(void);
int  castui_aberto(void);
int  castui_teclado(void);   // o teclado aberto e o da folha (ela o move e desenha)
int  castui_evento(const SDL_Event *e);   // 1 = comeu
void castui_atualizar(float dt, Uint32 agora);
void castui_desenhar(Uint32 agora);

// O roteador (app.c): o que toca agora e quem executa um pedido.
int  app_cast_agora(CastPedido *p);
void app_cast_executar(const CastPedido *p);
int  app_cast_executando(void);
#endif
