// DE QUEM SAO AS COISAS GUARDADAS NESTA TV.
//
// "Sair da conta" tira daqui o que era da pessoa (ajustes.c). Mas a sessao tambem
// acaba sem ninguem sair: o servidor recusa a renovacao (sessao.c), o app volta ao
// login e fica tudo no disco, porque quase sempre e a MESMA pessoa que entra de novo.
// Quando entrava OUTRA, ela ficava com as listas, os addons, o Trakt e o Google Drive
// da primeira, e a LegaSync mandava o que faltava na conta dela.
//
// conta-dona.txt guarda de quem sao: o hash do usuario do Nuvio, nunca o id. Fica
// tambem depois de "Sair da conta", porque o que sai so desta TV se for outra pessoa
// (a biblioteca, os favoritos do guia) continua aqui a espera dela.
#ifndef NV_CONTADONA_H
#define NV_CONTADONA_H

// Uma vez, quando o app abre, com a sessao guardada ja lida. `usuario`: quem esta na
// conta ("" = ninguem). Poe em dia a marca que falta ou ficou para tras:
//   - sem marca (versao anterior), com alguem na conta: e dessa pessoa;
//   - sem marca e sem ninguem na conta: de quem e a copia mais nova da conta que ficou
//     no disco (contacache.h). Sem copia nenhuma, continua sem se saber;
//   - a marca de outra pessoa, mas a copia mais nova da conta ja e de quem esta aqui: a
//     marca nao pode ser gravada (disco cheio), ou uma versao antiga foi usada no meio.
//     E de quem esta aqui: na duvida, nada se apaga.
void contadona_iniciar(const char *usuario);

// `usuario` acabou de entrar, ou o app abriu com essa pessoa na conta. Se o que esta nesta
// TV e de outra, chama `limpar` e so depois a marca passa a ser de `usuario`: se o app
// morrer no meio, a abertura seguinte limpa de novo. 1 = limpou.
int  contadona_entrou(const char *usuario, void (*limpar)(void));

// Para `limpar`: tira do disco o que "Sair da conta" deixa e so serve a pessoa anterior,
// fora o que a LegaSync leva (legasync_apagar_arquivos). Quem guarda isso na memoria rele
// depois (outraLimpar, ajustes.c). Ficam os ajustes, as chaves digitadas nesta TV, as contas
// do YouTube, os aparelhos pareados, as gravacoes e o que leva o id da pessoa no nome ou em
// cada linha: nada disso aparece para outra, e serve a ela se voltar.
void contadona_apagar_arquivos(void);

#endif
