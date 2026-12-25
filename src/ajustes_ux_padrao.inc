  0, 0, 0,          /* qualidade, DV, Atmos */
  0,                /* idioma de legenda: 0 = seguir a conta */
  // AUDIO NO ORIGINAL POR PADRAO (LING_OPC_ORIGINAL, o indice do "~" em
  // OPCOES_COD em linguas.c). Ele NAO e mais o ultimo item: os idiomas novos
  // entram depois dele justamente para este indice nao mudar, porque este
  // arquivo grava o INDICE da opcao e mover o "~" reinterpreta ajustes.txt ja
  // salvo. Ver o comentario em linguas.c.
  // Pedido do dono: "o que eu quero que seja padrao e tocar o audio na
  // linguagem original". Antes era 0 = "Da conta", e uma conta com "Portugues"
  // salvo fazia o app pular para a dublagem sem ninguem ter pedido naquele
  // filme.
  //
  // SO VALE PARA INSTALACAO NOVA: quem ja tem ajustes.txt continua com o que
  // esta gravado la, porque o arquivo ganha do padrao — de proposito, senao
  // toda atualizacao desfaria escolha de usuario.
  LING_OPC_ORIGINAL, /* idioma de audio: Original do titulo */
  0,                /* painel ao pausar: ligado (o default do web) */
  1,                /* escolher a fonte ao reproduzir: DESLIGADO (V_LIGA: 1 = Desligado) */
  0,                /* fonte automatica: melhor fonte (a regra de sempre) */
  2,                /* outra fonte se falhar: ate 2 (eram 7 fixas ate a 1.4.3) */
  3,                /* texto das fontes: addon + selos (o texto do addon e a fileira de selos do Nuvio) */

  0,                /* posteres deitados: LIGADO (perfil do dono; fabrica: desligado) */
  0,                /* fundo em tela cheia: LIGADO (perfil; fabrica: desligado) */
  0,                /* background do hero: seleção automática */
  1,                /* destaque com outra arte: DESLIGADO (mesma foto do card, 19/09) */
  1,                /* trailer no destaque: DESLIGADO (V_LIGA: 1 = Desligado) */

  FIL_LIMITE_PADRAO,/* limite de fileiras: 7, o pedido do dono (espelho de fileiras.c) */
  0,                /* ordenar fileiras: acao */
  // AQUI HAVIA `1, /* resetar foco ao iniciar */`, UMA OPCAO QUE NAO EXISTE
  // no enum (entrou em 876742e so neste vetor). Esta lista e POSICIONAL: cada
  // padrao de AJ_RAIL ate AJ_RESOLUCAO caia na opcao SEGUINTE, e so voltava
  // a alinhar porque faltava o de AJ_TEMA la embaixo. Quem instalava do zero
  // nascia com barra fixa, barra moderna ligada, animacoes reduzidas e o
  // cartao com largura 0 e ARREDONDAMENTO 126 dp — a "pilula" que o dono viu
  // na janela do tests/heroarte_shot.sh (22/09), que roda sem ajustes.txt.
  // Quem ja tem ajustes.txt nao muda: o arquivo ganha do padrao.
  // tests/ajustes_padroes.sh confere os padroes desta faixa um a um.

  0,                /* barra lateral: recolhida (perfil; fabrica: fixa) */
  1,                /* barra lateral moderna: desligada */
  0,                /* desfoque da barra moderna: ligado (perfil) */
  0,                /* mostrar destaque: ligado */
  0,                /* catalogos do destaque: leitura */
  /* fundo da escolha de perfil: automatico (padrao de fabrica, #90) */
  PS_FUNDO_LISTRAS, /* Fluxo00 na 2.1. Os indices persistidos dos cinco fundos continuam iguais. */
  0,                /* local do descobrir: na busca */
  // DESLIGADO por padrao: o cartaz ja traz o titulo impresso na arte, e repetir
  // o nome logo abaixo e a mesma informacao duas vezes ocupando altura de
  // fileira. Continua sendo ajuste — quem quiser o rotulo liga em Ajustes.
  1,                /* rotulos nos posteres: desligado */
  0,                /* nome do addon: ligado */
  0,                /* tipo de conteudo: ligado */
  1,                /* ocultar nao lancados: desligado */
  0,                /* avaliacoes gerais: mostrar (SHOW_ALL) */
  1,                /* gradiente de foco classico: desligado */

  0,                /* continuar assistindo: ligado */
  0,                /* OK no card: retomar (cwOkLocal; 1 = abrir pagina) */
  0,                /* fonte do continuar: ambas (o comportamento de sempre) */
  0,                /* estilo: card */
  0,                /* miniatura do episodio: ligada */
  1,                /* desfocar proximo: desligado */
  0,                /* proximo do episodio mais alto: ligado */
  0,                /* mostrar nao exibidos: ligado */
  0,                /* ordenacao: padrao */

  1,                /* desfocar nao assistidos: desligado */
  0,                /* botao de trailer: ligado */
  1,                /* metadados externos: desligado */
  0,                /* data completa: ligada */
  100,              /* escurecimento do fundo do titulo: vinheta inteira */
  0,                /* trailer automatico na pagina de titulo: ligado */
  0,                /* qualidade do trailer: maxima */
  0,                /* proporcao do trailer: zoom cinema */
  0,                /* fonte do trailer: automatico (Apple -> IMDb -> YouTube) */

  0,                /* expandir poster ao focar: ligado (DEFAULT do web) */
  3,                /* atraso: 3s */
  1,                /* navegacao horizontal rapida: desligada (fabrica) */
  0,                /* borda no cartaz em foco: ligada (o foco de sempre) */

  0,                /* efeito de profundidade: ligado (2.0.5: e o reflexo do foco) */
  28,               /* brilho da borda (sem uso desde a 2.0.5; so a conta) */
  100,              /* reflexo: a intensidade do efeito */
  0,                /* cobertura da borda */
  0, 0, 0, 0, 0,    /* profundidade em posters, cw, episodios, elenco, trailers */

  126,              /* largura do item, dp (fabrica; o perfil do dono usa 120) */
  12,               /* arredondamento, dp */
  1,                /* qualidade da imagem: Padrão (0 Baixa, 1 Padrão, 2 Alta) */

  // Idioma 0 = Automatico: a conta (tmdb_language, depois o idioma de legenda),
  // depois o idioma da TV, depois English. O padrao NAO e o do dono do pacote:
  // quem instala vem do release publico, e ler uma interface em portugues sem
  // ter escolhido e pior do que ler em ingles sem ter escolhido — por isso o
  // ultimo degrau e o ingles. Quem prefere outro troca em Ajustes -> Interface,
  // e a escolha fica gravada (e desliga o automatico).
  0, 2, 0,          /* language, animations Automatic, resolution Automatic */
  AJ_TEMA_DINAMICA, /* tema (cor de destaque): Da arte desde a 2.0 (dono, 05/10/2026: era Imersiva) */
  0,                /* cor da logo (so com tema dinamico): ligada */
  // O COMENTARIO ANTIGO AQUI ESTAVA ERRADO, e o erro so nao machucou por sorte.
  // Ele dizia `0, 0, /* versao, espaco */` logo depois do idioma, mas esta
  // lista e POSICIONAL: entre AJ_ANIM e AJ_VERSAO_I existem SETE opcoes de
  // conta (perfil, sync, addons, onde o + salva, trakt, simkl, sair). Aqueles
  // dois zeros caiam em AJ_PERFIL_ATIVO e AJ_SYNC, nao em versao e espaco — e
  // versao e espaco ficavam com o zero da inicializacao parcial, que por acaso
  // e o valor certo para uma linha de leitura. A primeira opcao com padrao
  // DIFERENTE de zero nesta faixa (a de agora) teria caido no lugar errado.
  // Explicitados um a um, e nao contados de cabeca.
  0, 0, 0,          /* perfil, sincronizacao, addons: linhas de leitura/acao */
  // AS SETE DO STALKER E DO XTREAM FALTAVAM AQUI (#149). Elas entraram no enum
  // entre os addons e "onde o + salva" sem entrar nesta lista, e dali para
  // baixo cada padrao caiu sete casas antes: o 1 de "envio sozinho" pousava em
  // "onde o + salva" (que por acaso tambem nasce 1, e por isso nada se viu), e
  // o envio ficava no 0 da inicializacao parcial. O remendo que forcava o
  // desligado em ajustes_iniciar apagava a escolha da pessoa a cada abertura
  // da tela, que e o #149.
  0, 0, 0,          /* portal Stalker, MAC, remover: acoes */
  0, 0, 0, 0,       /* servidor, usuario, senha Xtream, remover: acoes */
  0, 0,             /* conta Xtream (leitura); grade: automatica */
  1,                /* onde o + salva: watchlist do Trakt (ver V_SALVOS) */
  0, 0, 0,          /* trakt, simkl, sair: acoes */
  // ENVIO SOZINHO LIGADO DE FABRICA (dono, 26/09/2026: "melhor deixar
  // automatico o log, isso que ajuda a gente"). O registro nao leva senha nem
  // chave, e e dele que sai a triagem. No Tizen o cartao de consentimento
  // (telemetria.c) continua perguntando na primeira abertura, e o nao grava.
  0, 0, 0, 0,       /* versao, atualizar, registro, envio sozinho: LIGADO */
  0,                /* espaco */
  0,                /* memoria para imagens: automatico */

  // Integracoes — TMDB. Tudo LIGADO de fabrica neste app: o enriquecimento por
  // TMDB sempre foi incondicional aqui, e nascer desligado removeria da tela
  // dados que o usuario ja ve (elenco com foto, ficha, trailers). A escolha da
  // conta continua mandando quando a chave chega no blob — este e so o ponto
  // de partida de quem nunca abriu o ajuste em lugar nenhum.
  0,                /* tmdb ligado */
  0,                /* idioma: da interface */
  0, 0, 0, 0, 0, 0, 0, /* arte, basico, ficha, datas, elenco, produtoras, redes */
  0, 0, 0, 0,       /* episodios, trailers, mais como este, colecoes */
  0,                /* enriquecer continuar assistindo */
  // MDBList: idem — a conta que traz a chave, e a consulta sempre correu.
  0,                /* mdblist ligado */
  0,                /* chave: leitura */
  0, 0, 0, 0, 0, 0, 0, 0, /* trakt, imdb, tmdb, letterboxd, tomatoes,
                           audiencia, metacritic, mal */
  0,                /* chave do fanart.tv: acao (o valor mora em fanart.txt) */
  0,                /* diagnostico */
  0,                /* teste de velocidade: acao */
  0, 0, 0, 0,       /* explorar, guia, agenda, perfil na barra lateral: ligados */
  0,                /* trailer do cartaz em foco: Desligado (AJ_TRAILER_CARTAZ_*; DEFAULT do web) */
  0,                /* itens por fileira: 12, como sempre foi (ver V_ITENS_FIL) */
  TXT_FAMILIA_INTER,/* fonte da interface: independente da legenda */
  0,                /* efeitos visuais do .tpk: automatico (adaptativo, ate o nivel 1) */
  2,                /* glass interface: Automatic */
  1,                /* servidor P2P: DESLIGADO (V_LIGA: 1 = Desligado) */
  0, 0,             /* endereco, testar: acoes */
  0,                /* posteres personalizados: DESLIGADO (indice 0) */
  0, 0, 0, 0, 0, 0,/* endereco, token, parametros, chave, modelo, testar: acoes */
  0,                /* layout da home: Moderna (a de sempre) */
  0, 0, 0, 0, 0, 0, 0, 0, /* chaves e testes de debrid: acoes */
  1,                /* usar sempre o Cinemeta: DESLIGADO (V_LIGA: 1 = Desligado) -> catalogo primeiro */
  // Notas na linha do titulo: de fabrica so o que a linha ja mostrava antes de
  // existir a escolha (IMDb, Rotten Tomatoes, Trakt). V_LIGA: 0 = Ligado.
  0, 0, 1, 1, 1,   /* imdb, tomates, popcornmeter, metacritic, metacritic usuarios */
  0, 1, 1, 1, 1, 1,/* trakt, tmdb, letterboxd, mal, ebert, nota do mdblist */
  1,                /* perfil pesquisavel: DESLIGADO (V_LIGA: 1 = Desligado). Padrao de todo mundo. */
  0,                /* meu perfil publico: acao */
  1,                /* glass contour: Off (aesthetic, never automatic) */
  1,                /* som do trailer no destaque: DESLIGADO (V_LIGA: 1 = Desligado) */
  22,               /* espera do trailer no destaque: 2,2 s (em decimos de segundo) */
  90,               /* percentual assistido: 90%, o numero fixo de antes */
  1,                /* addons do perfil principal: DESLIGADO (V_LIGA: 1); dono 09/10 */
  0,                /* transicao do destaque: Deslizar */
  // Arte do addon: todas DESLIGADAS (V_LIGA: 1 = Desligado) — o visual de antes.
  1, 1, 1, 1,       /* posteres, fundo, logo do addon; arte das pastas da conta */
  // LIGADO: e o que o oficial mostra com o pacote de selos da wiki importado,
  // e o pedido do #198. Quem prefere a fileira branca de antes desliga.
  1,                /* selos coloridos: DESLIGADO (V_LIGA: 1 = Desligado); Glass UI = todos brancos */
  1,                /* som do trailer na pagina do titulo: DESLIGADO (V_LIGA: 1 = Desligado) */
  0, 0, 0,          /* Live TV: resolucao, formato do Xtream e espera automaticos */
  0,                /* diagnostico da Live TV: acao */
  0,                /* modo do player da Live TV: A, o load de sempre */
  0,                /* proxy de TS da Live TV: LIGADO (V_LIGA: 0 = Ligado) */
  0,                /* relogio na tela: LIGADO (V_LIGA: 0 = Ligado), o de sempre */
  0,                /* posicao do relogio: Automatica, a de sempre */
  0,                /* selo de assistido nos posteres: LIGADO (V_LIGA: 0 = Ligado) */
  // Seekr DESLIGADO (V_LIGA: 1 = Desligado): sem chave nao ha o que mostrar, e
  // cada titulo aberto gasta uma consulta da cota diaria da pessoa.
  1,                /* miniaturas do Seekr */
  0, 0,             /* chave e teste do Seekr: acoes */
  1,                /* fita de miniaturas: DESLIGADA (V_LIGA: 1 = Desligado), uma so */
  0,                /* sincronia da miniatura: 0 s (a documentacao: nada automatico) */
  0,                /* ao sair do player: a home, minimizando na ilha (com o relogio) */
  0,                /* perguntar o que achou nos creditos: LIGADO (V_LIGA: 0 = Ligado) */
  0,                /* espera pelos add-ons: instantaneo (inicio.h) */
  0,                /* ver o registro na tela: acao */
  0,                /* medidor de desempenho: DESLIGADO (V_MEDIDOR: 0 = Desligado) */
  0,                /* guia de uso: acao */
  0, 0, 0,          /* pacote de selos (espelho de selospacote_ativo), adicionar e remover: o embutido */
  UI_SIZE_AUTO,     /* Untouched interface size follows the physical panel. */
  2,                /* fundo: Frost desde a 2.0 (FUNDO_FROST; dono, 05/10/2026) */
  0,                /* glass opacity: 60%, owner default */
  2,                /* frosted glass: Automatic */

  0, /* app icon: Original */

  0, /* Discord action; appended to preserve option indices */
  2, /* Settings size: 100%, independent of global UI zoom */
  1, /* hide corner logo during trailer: Desligado (V_LIGA: 1 = Desligado) */
  0, /* second subtitle language: Da conta (F04) */
  0, /* subtitle sync by audio (Android fallback, Reshaped): Ligado (V_LIGA 0) since 06/11; old Desligado migrates once */
  0, /* seek cache on disk: Desligado (F07; free disk is unknown until the player opens) */
  1, /* experimental trailer zoom, .tpk only: Desligado (V_LIGA: 1 = Desligado) (#241) */
  0, /* plugins: action (state lives in plugins.c, F09) */
  1, 0, 0, 0, /* personal servers (F11): OFF (V_LIGA: 1 = Desligado); actions */
  1, /* show advanced options (R6): Desligado (V_LIGA: 1 = Desligado) */
  0, 0, 0, 0, 0, /* second subtitle (R4): No topo; Automatico; Igual a principal x3 */
  0, 0, 0, 0, 0, 0, /* Emby (address, sign in, sign out) and Plex (sign in, server, sign out): actions */
  0, 0, /* automatic source (R9b): Equilibrio; HDR e Dolby Vision: Preferir */
  0, 0, /* 2.0 (N1): app logo: Novo; app opening: Padrao */
  0, /* receive polls (N3): Ligado (V_LIGA: 0 = Ligado) */
  0, /* search Cinemeta (#231): Ligado (V_LIGA: 0 = Ligado), as before */
  3, /* rest screen delay (OLED): 2 min */
  1, /* player UI brightness (OLED): 80% */
  0, /* 2.0 guide (Sobre e ajuda › Novidades 2.0): action */
  1, /* keep the video ready on exit: Desligado (V_LIGA: 1); retention costs memory */
  0, /* rest screen style: Vitrine */
  0, /* showcase titles: Catalogo */
  0, /* clock format: 24 horas */
  0, 0, /* automatic source size range: max and min, Sem limite */
  0, /* support the project (Sobre e ajuda): action */
  0, /* forced subtitle when the audio is in your language (#287): Ligado (V_LIGA: 0 = Ligado) */
  0, /* content rating in the player: Ligado (V_LIGA: 0) */
  0, /* auto-play scope (#202): Todas as fontes (ALL_SOURCES, the official default) */
  0, 0, /* allowed add-ons / plugins: actions (lists live in fonteregra.c; empty = all) */
  0, /* use the others when the allowed have none: Ligado (V_LIGA: 0 = Ligado) */
  0, /* regex match: Desligada */
  0, 0, /* regex pattern (action) and preset mirror (Personalizado) */
  100, 100, /* Home spacing: between rows and between titles, 100% = as measured */
  0, /* default aspect ratio: Ultimo usado */
  1, /* also in Continue watching (2.0.2): Desligado (V_LIGA: 1 = Desligado) = one title, one place */
  0, /* continue on the profile picker (#303): Ligado (V_LIGA: 0 = Ligado) = as before */
#ifdef NV_TPK
  1, /* DTS/TrueHD on the Samsung .tpk: 5.1 (Dolby Digital) (0 = off, 2 = stereo, Dolby Digital 2.0) */
#else
  1, /* DTS converted to: Estereo (AAC) = the proven path (0 = Original, 2 = 5.1) */
#endif
  1, /* Dolby Vision in MKV (2.0.2, experimental): Desligado */
  0, /* send history to the Nuvio account (2.0.2, per profile): Ligado */
  0, /* social features (2.0.2, per profile): Ligado */
  0, 0, /* add-on order (action; list lives in fonteregra.c) and use of it: Nao */
  0, /* play while verifying the first auto source (2.0.2): Ligado */
  0, /* warm connections when a title opens (2.0.2): Ligado */
  0, /* check several sources at once (2.0.2; only sources ready on the debrid): Ligado */
  1, /* prepare the source when a title opens (2.0.2): Desligado */
  0, /* next episode in Continue watching (#203): Ligado */
  0, 0, /* search (#311): Nuvio results First; show the source on result groups: Ligado */
  0, /* Settings layout (#339): Painel = the card grid and the art beside the list */
  0, /* P2P space limit (#334): Automatico */
  0, /* P2P cache location (#205): Interno */
  0, /* P2P metadata wait (#775): 30 s */
  0, /* folha fontes (#782): ilha nova */
  0, /* fontes carregando (#774): padrao */
  1, /* fonte na ficha (#457): V_LIGA 1=desligado */
  1, /* direct cache USB (#764): V_LIGA 1=desligado */
  0, /* Source display order (#400): Por qualidade, local */
  0, /* Sincronia automática da legenda: Ligado, local */
  0, /* Mostrar no player (#425): Só meus idiomas; sem preferencia, todas */
  0, /* Aviso legal: acao */
  0, /* Brilho da interface em HDR (#205): Automatico, local */
  0, /* Tela de abertura do video (#205): Cinema, local */
  1, /* minimum progress to enter Continue watching (#326): 1% */
  0, /* player buffer size (#338, Android only): Automatico */
  1, 1, /* auto-skip intro and recap (#329): Desligado */
  1, /* owner decision #256: next episode auto-play is off by default */
  1, /* auto-skip credits, only with a real start+end marker: Desligado */
  5, /* owner decision #256: configurable countdown in seconds */
  2, /* interface mode: Auto; saved TV=0 and Mobile=1 retain their meaning */
  0, /* Mic button in search (.tpk): Automatico, local */
  0, /* menu position (#461): Na lateral, the rail as always */
  0, 0, 0, /* achievements (2.1): master, notice after credits, secret hints: all On */
  0, /* collection tabs style (#205): Chips, as always */
  0, /* Android keyboard: Automatico, the IME opens by itself as always */
  0, /* subtitle outline colour (#475): Preto, as always */
  1, 0, /* provider failover off; order action */
  3, 3, 3, 3, /* total links per native provider */
  1, 0, 3, /* addon failover off; instance order action; total links */
  0, 0, /* #492: warm resume ON; keep-alive duration 2 minutes */
  0, /* live statistics size (#338): remember the last one */
  1, /* hide watched movies (#366): Desligado, per profile on this device */
  0, /* live statistics side: Direita */
  0, /* remote tips: action */
  0, /* show genre under the hero logo: Ligado, as always */
  1, /* addon name on the Cinema opening (#205): Desligado, local */
  0, 0, 0, 0, /* hero synopsis/ratings/year/runtime: Ligado, the look as always */
  0, /* curation address (#205): action; the URL lives in curadoria.txt */
  1, /* opening screen backdrop (#508): Arte (sharp + veil, A3), local */
  0, /* hero synopsis size: Normal, the original 22/30 */
  1, /* episode card size (#205): Medio, as always */
  1, /* video preload and next episode buffer: Desligado, independent source setting */
  0, /* provider setup: shared legacy accounts; choice itself belongs to this profile */
  0, /* Mural tile titles (#521): Ligado, as always, local */
  0, /* friends row: Feed (9A) */
  1, /* audio language in the automatic choice: off (V_LIGA 1), behaviour unchanged */
  0, /* second audio language: Da conta */
#ifdef NV_ANDROID
  0, /* Baixar registro: acao local, sem preferencia gravada */
#endif
  0, 0, 0, /* shared exclusions parent, max-size view, release-group editor */
  120, TXT_FAMILIA_JAKARTA, 0, 100, 0, 3, 1, 0, 1, 0, 0, /* primary style views; player.txt is authoritative */
  0, 0, 0, 0, 0, 0, 0, /* secondary appearance inherits primary, manual delay0 */
  0, /* collection default view (#362): Automatic, existing layout */
  0, /* external player (#501): Internal */
  0, /* trailer audio: Automatic */
  0, /* anime player (#205): Same as Player */
  0, /* opening screen style (#205): Center (A3) */
  0, /* poster menu: Full, device-local */
  0, /* row title style (#205): Classic */
  0, /* glass quality: Automatica */
  0, /* Dynamic layout background (#205): Gray */
  12, /* Dynamic layout background colour (#205): Ocean */
  ESCALA_TEXTO_PADRAO, /* text and component scale: 100% */
  0, 0, /* prefer binge group (the hand pick for the whole show + the auto memory) Ligado, across sessions Ligado */
  0, 5, /* reuse last link: Ligado (owner, 16/10), 24 h */
  1, /* title page row spacing: Normal */
  1, /* accent focus: Off (gray plate) */
  0, /* title line rating order: Default */
  0, /* art tone: Vivid, identical to existing art colors */
  0, /* Modern Stage background: Black */
  0, 0, 0, 0, /* URL lists and guides (Guia de TV, M9): choice (none) and three actions */
  0, /* episode card rating: follow the title line */
  0, /* suggest Live TV categories: On, names only */
  0, /* #578: audio presentation offset, unchanged by default */
  0, /* Xtream limited connections: Auto; account storage owns the value. */
  2, /* interface scaling: Automatic */
  0, 0, 0, 0, 0, /* guide source, refresh and M3U actions */

  0, 0, 0, 0, 0, 0, 0, /* native Live TV account registry views/actions */
  0, 0, 0, /* saved accounts by provider type */
  0, 0, 0, 0, /* account actions, confirmation, Save and Cancel */
  0, 0, /* guide category/account order and account reorder action */
  0, 0, /* EPG memory policy and hidden-category editor */
  1, /* #507: Library row on Home: Off */
  0, /* upscaling algorithm: Automatic (default) */
  2, /* upscaling RCAS sharpness, 0..4 */
  0, /* experimental HDR menus: Off */
  0, /* clear cache action */
  0, /* tunneled playback: Off */
  1, /* experimental P7 conversion: Off until explicitly enabled */
  1, /* #605: strip HDR10+ dynamic metadata: Desligado (V_LIGA 1) */
  1, /* log page on the local network (logrede.h): Desligado */
  2, /* player format style: Marks (V_PLR_FORMATO 2), the look the OSD always had */
  1, /* kids profile: Desligado (V_LIGA: 1); the state lives in perfilinfantil.c */
  1, /* save diary to account: mirror of diarionuvem.c, Desligado until the person says yes */
  0, /* Trakt comments on the pause panel: On (V_LIGA 0) */
  0, /* ratings on the pause panel: On (V_LIGA 0) */
  1, /* cast on the pause panel: Off (V_LIGA 1) */
  1, /* player format position: Original, the top corner (V_PLR_FORMATO_POS 1) */
  0, /* show the audio codec in the format row: On (V_LIGA 0) */
  0, /* gradient smoothing: Automatic */
  0, /* #641 display refresh-rate match (AFR): Off */
  0, /* hero logo and information size: Normal */
<<<<<<< 2a6f33c22
  0, /* folder hero details: On (V_LIGA 0) */
  0, /* fixed DV audio experiment: Off (v12) */
  1, /* buffer data in player: Off (V_LIGA) */
  1, /* RAM overlay: Off */
  1, /* green-button RAM shortcut: Off */
  1, /* BD REMUX MP4 test: Off (V_LIGA), device-local opt-in */
  1, /* preserve P7 mapping experiment: Off (V_LIGA), device-local opt-in */
  0, /* ordinary native buffering: Standard / one sequential connection */
  0, /* DTS/TrueHD/DV7: Standard (1), Tizen method (owner, 06/11/2026) */
  1, /* Audio from another source: Off by default (owner, 07/11); webOS converter, .tpk donor server */
#include "doador_plat.h"   /* NV_DOADOR (only #defines: safe inside this initializer) */
#ifdef NV_DOADOR
  1, /* Versions not in cache: Hide (owner 25/11, beta: they mostly fail to load) */
#else
  0, /* Versions not in cache: Show dimmed */
#endif
  1, /* Audio sync step: 50 ms */
  0, /* Warn about large files: On */
#if defined(NV_TPK) || defined(NV_WEBOS)
  1, /* Download of the audio file: Audio only (owner 25/11; MKV is still read whole) */
#else
  0, /* Download of the audio file: Whole file */
#endif
  0, /* Remember for the next episodes: On */
  1, /* Follow through the whole movie (another cut): Off */
  1, /* Sync adjusted message: Off (owner, 16/11 and 25/11) */
  0, /* Match automatically at start: On */
  0, /* Hide duplicates: On */
  1, /* Sort like the addons: Off (V_LIGA) */
  0, /* Other version buffer: 8 MB */
  1, /* DTS via HLS: Off */
  1, /* Dolby Vision P7 via HLS: Off */
  1, /* Experimental HLS mode: Off (V_LIGA) */
  1, /* HLS MPEG-TS segments (test): Off (V_LIGA) */
  1, /* Update notifications: Off by default (Matis94 cc737eea0), device-local */
  1, /* Remember last profile: Off (V_LIGA), device-wide opt-in */
  0, /* Show intro skip button: On */
  0, /* Show recap skip button: On */
  0, /* Show outro / credits skip button: On */
  1, /* chapters in the player: Movies (V_CAP_TIPOS bits: 1 movies, 2 shows, 4 anime; owner 25/11) */
||||||| 20df29935
  0, /* folder hero details: On (V_LIGA 0) */
  0, /* fixed DV audio experiment: Off (v12) */
  1, /* buffer data in player: Off (V_LIGA) */
  1, /* RAM overlay: Off */
  1, /* green-button RAM shortcut: Off */
  1, /* BD REMUX MP4 test: Off (V_LIGA), device-local opt-in */
  1, /* preserve P7 mapping experiment: Off (V_LIGA), device-local opt-in */
  0, /* ordinary native buffering: Standard / one sequential connection */
  0, /* DTS/TrueHD/DV7: Standard (1), Tizen method (owner, 06/11/2026) */
  1, /* Audio from another source: Off by default (owner, 07/11); webOS converter, .tpk donor server */
#if defined(NV_TPK) || defined(NV_WEBOS)
  1, /* Versions not in cache: Hide (owner 25/11, beta: they mostly fail to load) */
#else
  0, /* Versions not in cache: Show dimmed */
#endif
  1, /* Audio sync step: 50 ms */
  0, /* Warn about large files: On */
#if defined(NV_TPK) || defined(NV_WEBOS)
  1, /* Download of the audio file: Audio only (owner 25/11; MKV is still read whole) */
#else
  0, /* Download of the audio file: Whole file */
#endif
  0, /* Remember for the next episodes: On */
  1, /* Follow through the whole movie (another cut): Off */
  1, /* Sync adjusted message: Off (owner, 16/11 and 25/11) */
  0, /* Match automatically at start: On */
  0, /* Hide duplicates: On */
  1, /* Sort like the addons: Off (V_LIGA) */
  0, /* Other version buffer: 8 MB */
  1, /* DTS via HLS: Off */
  1, /* Dolby Vision P7 via HLS: Off */
  1, /* Experimental HLS mode: Off (V_LIGA) */
  1, /* HLS MPEG-TS segments (test): Off (V_LIGA) */
  1, /* Update notifications: Off by default (Matis94 cc737eea0), device-local */
  1, /* Remember last profile: Off (V_LIGA), device-wide opt-in */
  0, /* Show intro skip button: On */
  0, /* Show recap skip button: On */
  0, /* Show outro / credits skip button: On */
  1, /* chapters in the player: Movies (V_CAP_TIPOS bits: 1 movies, 2 shows, 4 anime; owner 25/11) */
=======
  0, /* title hero: Ready version */
  0, /* cast history: On */
  1, /* Guia TV v5: previa grande Desligada — vale o cartao pequeno do mock; ligar volta ao 800x450 de hoje */
  1, /* Prefer original audio: off until explicitly chosen. */
  1, /* PCM normalization: off until explicitly chosen. */
  0, 0, 0, /* Debrid, add-ons and custom subtitle styling: enabled. */
  0, /* Folder hero details: enabled. */
  1, 1, 0, /* Guide: start on OK, audible, one day. */
  2, 2, 2, /* Capability exclusions: automatic defaults, resolved per device; unknown stays off. */
  0, /* Android TV home: enabled. */
  0, /* Servidor Nuvio: acao; o valor mora em nuvio-backend.txt, nao em valor[] */
  1, /* Profile picker avatar size: Medium. */
  0, /* Group channel variants: enabled. */
  0, /* Sports menu entry: enabled. */
  1, /* chapters in the player: Movies (V_CAP_TIPOS bits: 1 movies, 2 shows, 4 anime; owner 25/11, 2.0.9) */
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  0, /* Anime-Skip Client ID: action, value lives in animeskip.txt */
<<<<<<< 2a6f33c22
  0, /* formatter icons (From addon): Standard */
  0, /* From addon badge position: Top */
  1, /* audio sync samples the film on mobile data too: Off (V_LIGA 1) */
  0, /* TorBox plan: Standard (V_TB_PLANO 0) */
  0, /* burn embedded ASS in with TorBox: On (V_LIGA 0); only acts with plan Pro */
  0, /* original audio with burn-in: Passthrough (V_TB_AUDIO 0) */
  0, // frameRateMatchLocal: Always (V_QUADROS_TAXA 0)
  0, // miniaturaQualidadeLocal: Automatic (V_MINI_QUALIDADE 0)
  0, // miniaturaDecoderLocal: CPU (V_MINI_DECODER 0)
  0, // legaSyncLiveTvLocal: On (V_LIGA 0): a TV nova recebe as listas da conta (12/12/2026)
  0, // -legaSyncDrive: action row
  0, // -atualizarBeta: action row (beta channel)
  0, // liveTvFontesLocal: All (V_LIVETV_FONTES 0)
  1, // descansoPausaLocal: Clock (V_DESCANSO_PAUSA 1 = ESM_ESTILO_RELOGIO)
  0, // -legaSyncAgora: action row (sync now)
  0, // legacyTubePaisLocal: Automatic (V_LT_PAIS 0, the TV's region)
  0, // legacyMusicPaisLocal: Automatic (V_LT_PAIS 0, the TV's region)
  0, // -youtubeConta: action row (YouTube account sign-in)
  0, // aberturaAnimLocal: Automatic (Eco in TV mode, Pop in Mobile mode)
  0, // seekPassoLocal: Automatic (the owner-tuned seek gesture, seekpasso.h)
  0, // seekAcelerarLocal: On (V_LIGA 0: the step grows while the key is held)
  0, // -nuvioCodigo: read-only row (Legacy+ hub)
  0, // -liveTvAddons: action row (Legacy+ hub)
  0, // -liveTvContasIr: action row (Legacy+ hub)
  0, // -arenaBreve: read-only row (Legacy+ hub)
  0, // -transmissaoBreve: read-only row (Legacy+ hub)
  0, // lmQualidadeLocal: High, best available (LegacyMusic audio stream)
  0, // lmEntreLocal: Gapless (next song resolved ahead)
  0, // lmNormalizarLocal: On (V_LIGA 0)
  1, // lmPularSilencioLocal: Off (V_LIGA 1)
  2, // lmVelocidadeLocal: 1x, keeps pitch
  0, // -lmTimer: sleep timer Off (not saved)
  0, // lmLetrasLocal: all three lyrics sources
  0, // lmRadioFimLocal: On (radio after the queue)
  0, // ltReforcoLocal: LegacyTube volume boost Off
  0, // -equalizador: action row (opens the Equalizer screen)
  0, // ltSbCategoriasLocal: the default SponsorBlock categories (mask stored as a difference, ltfiltro.h)
  1, // ltSbPerguntarLocal: Off (V_LIGA 1: skip by itself, with Undo)
  0, // ltDearrowTitulosLocal: On
  0, // ltDearrowCapasLocal: On
  0, // ltSemShortsLocal: On (Shorts stay out of the feed, as before)
  1, // ltSemVistosLocal: Off
  0, // -ltPalavras: action row (list in the profile's LegacyTube library)
  0, // -ltCanais: action row (list in the profile's LegacyTube library)
  0, // -ltAbas: action row (tab order in the profile's LegacyTube library)
  0, // ltQualidadeLocal: Automatic (the screen and the decoder decide)
  0, // ltFormatoLocal: Automatic, VP9 first
  0, // ltFracoLocal: Automatic (weak GPU or low RAM)
  0, // ltAutoplayLocal: On (V_LIGA 0)
  3, // ltVelocidadeLocal: 1x (LTP_VEL[3])
  0, // ltLegendasLocal: as the player decides
  0, // ltAudioLocal: Original
  0, // ltDislikeLocal: On (V_LIGA 0)
||||||| 20df29935
  0, /* formatter icons (From addon): Standard */
  0, /* From addon badge position: Top */
  1, /* audio sync samples the film on mobile data too: Off (V_LIGA 1) */
  0, /* TorBox plan: Standard (V_TB_PLANO 0) */
  0, /* burn embedded ASS in with TorBox: On (V_LIGA 0); only acts with plan Pro */
  0, /* original audio with burn-in: Passthrough (V_TB_AUDIO 0) */
  0, // frameRateMatchLocal: Always (V_QUADROS_TAXA 0)
=======
  0, /* seek preview provider: Seekr.tv (existing installs unchanged) */
  0, 0, 0, /* OpenSeek server / pair / status: actions */
  0, 0, 0, 0, 0, 0, 0, 0, 0, /* OpenSeek shared library: info + offset/undo/reject actions */
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

<<<<<<< 2a6f33c22
  0, // castReceberLocal: Automatic (on in the TV interface, off in Mobile mode)
  1, // castPerguntarLocal: Off (V_LIGA 1: a paired phone casts without asking)
  0, // -castPares: action row (the paired devices sheet)
  0, // -castNome: action row (the name lives in transmissao-id.txt)

  1, // arenaEsconderPlacarLocal: Off (V_LIGA 1: show scores by default)
  0, // arenaLembreteSintoniaLocal: On (V_LIGA 0: auto-tune matched channel at kickoff)
  0, // -arenaTimes: action row (followed teams sheet)
  0, // -arenaLigas: action row (favourite leagues sheet)
  0, // -arenaLembretes: action row (game reminders sheet)
  1, // arenaAlertasLocal: 0 = Off, 1 = Followed teams, 2 = All live
  0, // lmDesignLocal: 0 = V1 Classic (default), 1 = V2 Studio
  1, // lmSkinLocal: 0 = Default, 1 = Vinyl, 2 = Poster, 3 = Tape deck, 4 = Hardware
  1, // lmVinilLocal: 1 = Aurora green (0..15)
  0, // lmCoresCapaLocal: 0 = On (V_LIGA 0)
  1, // lmAutoplayEstiloLocal: 0 = Familiar, 1 = Discovery
  1, // lmRomanizarLocal: 1 = Off (V_LIGA 1)
  0, // -lmLicencas: open-source licences action row
  1, // arenaTodasLigasLocal: Off (V_LIGA 1: favourites first, lighter on Globe box)
  0, // -arenaApiSports: action row (per-device key in arena-apisports-key.txt)
  1, // sairCanalLocal: 1 = Ask (never chosen: the first exit shows the original PiP card; pip-modo.txt migrates)
  0, // sairLegacyTubeLocal: 0 = Mini player (Back keeps the video in the corner)
  2, // sairLegacyMusicLocal: 2 = Stop (leaving the app pauses the music, as before)
  0, // celModoLocal: 0 = Quick code (fixed port + 4-digit PIN), 1 = one-time link, 2 = off
  0, // celPareadosLocal: 0 = On (V_LIGA 0): paired phones can type
  0, // celPortaLocal: 0 = 8090
  0, // lmEstiloLetraLocal: 0 = Classic, 1 = Rise and glow, 2 = Word lift
  1, // lmTraduzirLocal: Off (V_LIGA 1)
  1, // lmTrocarTradLocal: Off (V_LIGA 1)
  0, // lmMaquinaLocal: 0 = Cassette deck, 1 = Reel-to-reel, 2 = Turntable, 3 = Boombox
  1, // lmSomMecLocal: Off (V_LIGA 1)
  1, // lmSomMecVolLocal: 1 = 50% (25/50/75/100)
  0, // -iptvOrg: action row (iptv-org free channel lists picker)
  1, // dvrEspacoLocal: 1 = 5 GB (0 = 2 GB, 2 = 10 GB, 3 = 20 GB)
  2, // dvrMargemLocal: 2 = 2 min (0 = none, 1 = 1 min, 3 = 5 min, 4 = 10 min)
  0, // -dvrGravacoes: action row (the recordings list, dvrui.h)
  0, // -lmAddons: action row (the music add-ons page, lmaddontela.h)
  0, // -outraEstavel: action row (the original Nuvio Legacy app, outraver.h)
  0, // -outraNamer: action row (Namer's prebuild app, outraver.h)
||||||| 20df29935
=======
  0, // miniaturaResolutionLocal: Auto
  0, // updateNotificationsLocal: On
  1, // rememberLastProfileLocal: Off
  0, 0, 0, // showSkip{Intro,Recap,Credits}ButtonLocal: On
  1, // diagnosticsQrLocal: Desligado
  0, // sourceBadgePositionLocal: selos no topo do cartao "Do add-on"
  1, // dv7PreserveMappingLocal: Desligado (V_LIGA 1), experimental
  0, // dvAudioFixoLocal: Original
  1, // dvMp4BdTestLocal: Off (V_LIGA 1)
  1, 0, 1, 0, 0, 0, 1, 0, 0, /* External audio: opt-in; 50 ms; follow off. */
  0, // nativeBufferConnectionsLocal: 1, one sequential request
  0, // conversionBufferConnectionsLocal: 1, Standard continuous request (R14)
  1, 1, 1, // bufferDataLocal/ramOverlayLocal/ramGreenLocal: Desligado
  0, // bufferRamReduzLocal: Ligado (reducao automatica mantem a protecao)
  0, // heroListaLocal: 10 titulos no carrossel do destaque (#797)
  1, // showSkipCenaLocal (#342)
  1, // personalizacaoDoPerfilPrincipalLocal: Desligado (#679) — opt-in

  1, // legendaEvitarSdhLocal: Desligado (V_LIGA 1)
  1, /* barrasPretasLocal: Desligado */
  0, /* assMotorNovoLocal: Ligado (V_LIGA 0) — motor novo de ASS de fabrica */
  1, /* farolAvisosLocal: 1 (padrao) = Ligado; 0 = So quando eu abrir (#27) */
  0, /* Farol (Sobre e ajuda): action (#23) */
  0, /* farolRecomendar: 0 = Ligado (#51) */
  0, /* farolAprendeu: acao (#51) */
  0, /* farolZerar: acao (#51) */
  0, /* farolLlmSoEstaTv: 0 = Ligado ("So nesta TV", padrao seguro, #51) */
  0, /* direct account-profile friends action */
  0, // pausaAmbienteLocal: Ligado (V_LIGA 0)
  0, /* legendaTemporariaLocal: Ligado */
  0, /* oQuePerdiLocal: Ligado (sem chave do Gemini o botao nao aparece) */
  0, /* chave do Gemini: acao (o valor mora em gemini.txt) */
  0, /* Kit de Home: acao; o kit mora em kit-home-p<N>.json */
  0, /* legendaAssPesoLocal: Automatico (ASSPESO_AUTO, fora do .tpk) */
  1, /* abrirTocandoLocal: Desligado (opt-in) */
  0, /* sign-in helper code: On (V_LIGA 0) */
  1, /* vaiTocarLocal: Desligado ate o consentimento (4.2) */
  1, /* timeshiftLocal: Desligado (grava no pendrive) */
  0, /* pecaComoFalaLocal: Ligado (nada acontece ate parear o celular) */
  0, /* parear celular: acao */
  0, /* night mode: Off */
  0, /* marcarCenaLocal: Ligado */
  0, // Sessao pelo celular: acao, sem valor
  0, /* Nuvio Casa, use a helper: On */
  1, /* Nuvio Casa, help other TVs: Off */
  1, /* Make beautiful (guiaNomesLimposLocal): Off (0) */
  0, /* Guia transparente sobre o video: On (1) */
  0, /* Tela inicial: Home (0) */
  0, /* TV ao vivo neste perfil: On (1) */
  1, /* Esportes sem spoilers: Off (0) */
  1, /* Esportes troca automatica: Off (0) */
  0, /* Passthrough HDMI de audio: On (1) */
  0, /* Bitstream TrueHD: On (1) */
  0, /* Bitstream DTS-HD: On (1) */
  0, /* Bitstream E-AC-3: On (1) */
  1, /* Tecla Vermelha player: Estatisticas ao vivo */
  2, /* Tecla Verde player: Proporcao de tela */
  4, /* Tecla Amarela player: Faixas de audio e legenda */
  3, /* Tecla Azul player: Mini guia de canais (overlay ou central) */
  4, /* Tecla Vermelha guia: Recarregar guia */
  5, /* Tecla Verde guia: Diagnostico da Live TV */
  2, /* Tecla Amarela guia: Aba Esportes */
  1, /* Tecla Azul guia: Favoritar canal */
  1, /* DVR espelhamento SMB: Off (0) */
  0, 0, 0, 0, 0, /* DVR SMB host, share, user, pass, testar */
  VIDEO_LEG_FUNDO_OPAC_PADRAO, /* leg1FundoOpacLocal: player.txt */
  VIDEO_LEG_ESPACO_PADRAO, /* leg1EspacoLocal: player.txt */
  0, /* senseSegurarIlhaLocal: 0 = Nuvio Sense (falar), 1 = Central de controle */
  0, /* senseByokProvedor (em sense-byok.txt): 0 = Servidor Nuvio */
  0, /* senseByokChave (acao: editor local privado 0600) */
  0, /* senseByokApagar (acao: remover chave local) */
  0, /* Configurar um servidor · Guiado: acao */
  0, /* dormiuLocal: On */
  0, /* Remover kit de Home: acao */
  1, /* Downmix estéreo Android: desligado (V_LIGA: 1 = off) */
  0, /* Progresso da temporada: barras */
  0, /* Estilo de página: Vitrine (17/12/2026; 1 = Órbita) */
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
