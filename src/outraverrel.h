// OUTRAS VERSOES DO NUVIO: a parte pura (tests/outraverrel.c).
//
// Este app e o fork; o original (a versao estavel, de iqui27) e o prebuild do
// Namer sao outros dois apps, cada um com o seu pacote, o seu login e os seus
// ajustes: os tres convivem na mesma TV. Aqui se decide, sem rede e sem JNI,
// qual arquivo da lista do GitHub serve ao Android, o que a pagina deles conta
// de novo e o que a linha dos Ajustes oferece. A rede, o disco e o instalador
// moram em outraver.c.
//
// NADA DAQUI AVISA SOZINHO: o aviso de versao nova e so o deste app
// (atualizacao.c). Isto so fala quando a pessoa abre os Ajustes.
#ifndef NV_OUTRAVERREL_H
#define NV_OUTRAVERREL_H
#include <stddef.h>

enum { OV_ESTAVEL = 0, OV_NAMER, OV_N };

typedef struct {
  const char *id;       // para o log e o nome do arquivo baixado
  const char *pacote;
  // A LISTA, e nao /releases/latest: a release mais nova pode vir sem APK (a
  // 2.1.0 do original so trouxe os pacotes da Samsung).
  const char *lista;
  const char *base;     // de onde um arquivo pode vir: so dos anexos desse repositorio
  const char *pagina;   // o endereco que a pessoa digita
  const char *sufixo;   // "Nuvio-<versao><sufixo>"
  // O sha256 do certificado que assina os APKs. A lista vem por conexao
  // verificada e traz o sha256 do arquivo; a assinatura e a segunda prova, a
  // que vale mesmo se alguem tomar a pagina. NULL = quem publica troca de
  // chave a cada versao (o prebuild sai com a chave de teste da maquina que o
  // montou), e entao nao ha o que comparar.
  const char *cert;
} OvFonte;
const OvFonte *ov_fonte(int i);

#define OV_APKS_MAX 8
typedef struct {
  char versao[32];                 // "2.0.8", do NOME do arquivo: as tags do Namer nem sempre dizem a versao
  char url[512];
  char hash[65];                   // sha256 do arquivo, hex minusculo
  long long bytes;
  long long ms;                    // quando o arquivo subiu (ele pode ser trocado sob a mesma tag)
  char irmaos[OV_APKS_MAX][65];    // o sha256 de todo APK da mesma release (as variantes "lite" tambem)
  int nIrmaos;
} OvRel;

// O APK de versao mais alta entre as releases publicadas (nem rascunho nem
// teste); na mesma versao, o que subiu por ultimo. 1 = achou; 0 = a lista veio
// e nenhuma serve; -1 = o texto nao e a lista (erro do GitHub, resposta cortada).
int ov_escolher(int fonte, const char *json, OvRel *r);

// O QUE MUDOU, da mais nova para a mais antiga, uma linha por \n. O primeiro
// byte de cada linha diz o que ela e; o de OV_L_VERSAO e seguido de '1' ou '0'
// (tem arquivo para Android?), do instante em ms, de um \t e do nome. Entram as
// OV_LOG_RELEASES mais novas e, se ficou de fora, a que ov_escolher devolve.
// Listas de commits, de issues e de arquivos nao entram. Devolve o tamanho.
enum { OV_L_VERSAO = 1, OV_L_SECAO, OV_L_ITEM, OV_L_SUBITEM, OV_L_TEXTO };
#define OV_LOG_RELEASES 6
#define OV_LOG_MAX      65536
size_t ov_log(int fonte, const char *json, char *dst, size_t tam);

// "2.0.8" > "2.0.7"? Numero a numero; o que vem depois do ultimo numero nao
// conta ("2.0.7-test2" vale 2.0.7), e "" vale menos que tudo.
int ov_mais_nova(const char *a, const char *b);

// O campo `qual` (0, 1, 2...) de "a\tb\tc". 0 quando nao ha, esta vazio ou nao cabe.
int ov_campo(const char *s, int qual, char *dst, size_t tam);

// O app como esta neste aparelho.
typedef struct {
  int instalado;
  char versao[32];      // "2.0.9" (sem o "-strictdebug")
  char cert[65];        // quem assinou
  long long ms;         // a ultima instalacao por cima
  char arquivo[512];    // o APK instalado
  char hash[65];        // o sha256 dele; "" = ainda nao calculado (ou nao deu para ler)
} OvInst;
// De "versao\tcertificado\tms\tarquivo" (NuvioActivity.appVersao); NULL ou "" =
// nao instalado. Mantem o hash enquanto a instalacao for a mesma.
void ov_ler_instalado(const char *dados, OvInst *i);

// O APK baixado ("pacote\tversao\tcertificado", NuvioActivity.apkDados) e mesmo
// o do app? Copia o certificado dele em `cert` (65).
int ov_apk_certo(int fonte, const char *dados, char *cert);

// O que o botao oferece. *outraBuild = 1 quando a versao e a mesma e o arquivo
// da pagina e outro (o Namer troca o APK sem mudar o numero). OVA_TROCAR: no
// lugar do prebuild esta um beta antigo do Nuvio Legacy+. Ate a 2.0.9.38 eles
// saiam com o mesmo ID de app; continuam na TV de quem passou para o Legacy+, e
// a linha do Namer dizia "Em dia (2.0.9.37)" de um app que nao e o dele.
enum { OVA_NADA = 0, OVA_INSTALAR, OVA_ATUALIZAR, OVA_ABRIR, OVA_TROCAR };
int ov_acao(int fonte, const OvInst *i, const OvRel *r, int *outraBuild);

#endif
