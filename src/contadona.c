// Ver contadona.h.
#include "contadona.h"
#include "contacache.h"
#include "dados.h"
#include "legasync.h"
#include <stdio.h>
#include <stdlib.h>

#define ARQ "conta-dona.txt"

// O mesmo hash da linha "conta" das marcas da LegaSync. 0 = ninguem.
static unsigned long long de(const char *usuario) { return usuario && usuario[0] ? legasync_hash(0, usuario) : 0; }

static unsigned long long ler(void) {   // 0 = nao se sabe
  unsigned long long h = 0;
  char *t = dados_ler(ARQ);
  if (t && sscanf(t, "conta\t%llx", &h) != 1) h = 0;
  free(t);
  return h;
}

// Com o disco cheio a marca antiga sai: errada, ela faria a limpeza apagar, a cada
// abertura, as coisas de quem acabou de entrar.
static void gravar(unsigned long long h) {
  char t[40];
  snprintf(t, sizeof t, "conta\t%llx\n", h);
  if (!dados_gravar(ARQ, t)) dados_apagar(ARQ);
}

void contadona_apagar_arquivos(void) {
  static const char *const PRE[] = {
    // Tem o hash da pessoa no nome, e "Sair da conta" apaga os de quem esta na conta: aqui
    // ja e quem entrou.
    "catalogo-", "home-estado-", "plugins-",
    // Vinculo, historico e escolhas por perfil. Os que tem versao antiga, sem o perfil no
    // nome, vao com ela: sem o novo ao lado ela voltava a ser lida.
    "discord-p", "fileirasui", "guia-fav", "notas", "reacoes", "musicas", "selos-",
    "tbburn-memoria-", "audioext-addons-", "audio_match", "legacymusic-studio-hist-",
    "legacymusic-lyrics-offset-", "legacymusic-sinais-", "legacymusic-visual-",
    // As chaves digitadas nesta TV. A copia de seguranca dela (ajustes_device.inc) levava as
    // de um para a conta do outro. As de um perfil so (debrid-<conta>-pN) saem com a conta.
    "debrid.txt", "fanart.txt", "seekr.txt", "animeskip.txt", "arena-apisports-key.txt",
    // O que ainda ia sair daqui em nome de quem esta na conta.
    "atividade-fila", "enquete",
    // O que ela grava sempre, os canais que viu, fixou e trocou, e o que disse ao Sense.
    "dvr-regras-p", "guia-hist", "guia-visto", "guia-troca", "guia-recfixos", "jogo-gol-p", "sense-pedidos", "sense-recusas",
    // Canais e guia dos addons dela (o endereco de um addon pode levar uma chave).
    "ltv-a", "epg-x-",
  };
  for (size_t i = 0; i < sizeof PRE / sizeof *PRE; i++) dados_apagar_prefixo(PRE[i]);
}

void contadona_iniciar(const char *usuario) {
  unsigned long long quem = de(usuario), dona = ler();
  char u[160];
  if (quem ? dona == quem : dona != 0) return;
  if (quem && !dona) { gravar(quem); return; }
  // Ninguem na conta e sem marca, ou a marca de outra pessoa.
  if (!contacache_dono(u, sizeof u)) return;
  if (!quem) gravar(de(u));
  else if (de(u) == quem) gravar(quem);
}

int contadona_entrou(const char *usuario, void (*limpar)(void)) {
  unsigned long long quem = de(usuario), dona = ler();
  if (!quem || dona == quem) return 0;
  if (dona) limpar();
  gravar(quem);
  return dona != 0;
}
