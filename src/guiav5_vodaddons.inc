/* Filmes e séries dos ADDONS na pagina VOD do Guia (dados: vodaddons.c).
 *   - fileiras depois das do IPTV, com o nome do addon ao lado do titulo;
 *   - folha «Fontes»: Tudo / Meu IPTV / Addons e um interruptor por addon;
 *   - "vod-addon": a pagina do titulo que so existe no addon, com os links.
 * Perfil infantil: nada daqui aparece (o addon nao diz a idade do titulo). */
#define VAD_ID_SEG    700   /* 700..702 */
#define VAD_ID_IPTV   703
#define VAD_ID_ADDON  704   /* .. 704+VAD_FONTES_MAX-1 */
#define VAD_ID_FORA   799
#define VADT_VER      760
#define VADT_REPETIR  761
#define VADT_VOLTAR   762
#define VADT_LINHA    600000

static int vad_on(void){return !rules.kids&&addons_n()>0;}

/* Um handler de rolagem por lista: o arrasto anda o foco, linha a linha. */
static float vad_rol_soma;
static void (*vad_rol_passo)(int d);static float vad_rol_px=60;
static int vad_rol(const PonteiroRolagem *e){
  if(!e||!e->eixoY||!vad_rol_passo)return 0;
  if(e->fase==PONT_ROL_MOVER||e->fase==PONT_ROL_INERCIA){
    vad_rol_soma+=e->delta;
    while(fabsf(vad_rol_soma)>=vad_rol_px){int d=vad_rol_soma>0?-1:1;vad_rol_soma+=d*vad_rol_px;vad_rol_passo(d);}
  }
  return 1;
}
static void vad_rolagem(void (*passo)(int),float px){vad_rol_passo=passo;vad_rol_px=px;ponteiro_rolagem(vad_rol);}

/* --- fileiras --------------------------------------------------------------- */
static G5Item *vad_titulo_de(int ref){
  static G5Item it[24];static int chave[24],cursor;static unsigned r;
  if(r!=vad_revisao()){memset(chave,0,sizeof chave);r=vad_revisao();}
  for(int i=0;i<24;i++)if(chave[i]==ref)return &it[i];
  int s=cursor++%24;chave[s]=ref;
  if(!vad_item(ref,&it[s])){chave[s]=0;return vod_item(-1);}
  /* "other" nao diz se e filme: vale a aba em que a lista esta. */
  if(!strcmp(screen,"vod-series")&&vad_so_do_addon(ref))it[s].kind=G5_SERIES;
  return &it[s];
}
static int vad_lista_vale(int i,int busca,VadLista *l){
  if(!vad_lista(i,busca,l)||l->estado==VAD_L_FALHOU||(l->estado==VAD_L_PRONTA&&!l->n))return 0;
  if(rules.hide_adult&&adult_group(l->nome))return 0;
  if(busca)return 1;
  if(!(!strcmp(screen,"vod-series")?l->series:l->filmes))return 0;
  return catalog_group[0]?!strcmp(catalog_group,l->chave):!l->soCategoria;
}
/* Lugar em vod_order/vod_layout para as fileiras dos addons. */
static void vad_cabe(void){
  int itens=vod_data.count+vod_data.nrows+1+V21_CW_MAX,linhas=vod_data.nrows+2,busca=!!query[0];VadLista l;
  for(int i=0;i<vad_listas_n();i++)if(vad_lista(i,busca,&l)){itens+=l.n?l.n:1;linhas++;}
  if(itens>vad_ordem_cap){int *v=realloc(vod_order,(size_t)(itens+400)*sizeof *v);if(v){vod_order=v;vad_ordem_cap=itens+400;}}
  if(linhas>vad_layout_cap){
    int antes=vad_layout_cap?vad_layout_cap:vod_data.nrows+1;
    VodRow *v=realloc(vod_layout,(size_t)(linhas+40)*sizeof *v);
    if(v){vod_layout=v;memset(v+antes,0,(size_t)(linhas+40-antes)*sizeof *v);vad_layout_cap=linhas+40;}
  }
}
static void vad_fileiras(void){
  int busca=!strcmp(screen,"vod-busca")&&query[0];VadLista l;
  if(!strcmp(screen,"vod-kids")||(!strcmp(screen,"vod-busca")&&!query[0])||(query[0]&&!busca))return;
  if(catalog_group[0]&&catalog_group[0]!='\x02'&&!busca)return;
  for(int k=0;k<vad_listas_n();k++){
    int i=vad_ordem(k),start=vod_size;
    if(!vad_lista_vale(i,busca,&l)||vod_rows>=vad_layout_cap)continue;
    if(l.estado!=VAD_L_PRONTA){if(vod_size<vad_ordem_cap)vod_order[vod_size++]=-1;}
    else for(int j=0;j<l.n&&vod_size<vad_ordem_cap;j++){
      int ref=vad_ref(i,busca,j);
      if(rules.hide_adult||rules.hide_locked){G5Item it;if(!vad_item(ref,&it)||(rules.hide_adult&&it.adult)||(rules.hide_locked&&restricted(&it)))continue;}
      vod_order[vod_size++]=ref;
    }
    if(vod_size==start)continue;
    VodRow *o=&vod_layout[vod_rows++];float s=o->scroll,v=o->velocity;
    memset(o,0,sizeof *o);
    snprintf(o->id,sizeof o->id,"%s",l.chave);snprintf(o->name,sizeof o->name,"%s",l.chave);
    o->kind=!strcmp(screen,"vod-series")||!l.filmes?G5_SERIES:G5_MOVIE;
    o->vad=i+1;o->start=start;o->count=vod_size-start;o->scroll=s;o->velocity=v;
  }
}
/* Uma lista chegou (ou saiu por vir vazia): o foco segue a fileira dele. */
static struct{int ok,kind,col,linha;char id[64];}vad_ant;
static void vad_foco_antes(void){
  vad_ant.ok=0;
  if(focus<VOD_ITEM||focus>=VOD_ITEM+vod_size||!vod_rows)return;
  int p=focus-VOD_ITEM,r=vod_row_at(p);
  vad_ant.ok=1;vad_ant.linha=r;vad_ant.col=p-vod_layout[r].start;vad_ant.kind=vod_layout[r].kind;
  snprintf(vad_ant.id,sizeof vad_ant.id,"%s",vod_layout[r].id);
}
static void vad_foco_depois(void){
  if(!vad_ant.ok||!vod_rows)return;
  int r=-1,c=vad_ant.col;
  for(int i=0;i<vod_rows&&r<0;i++)if(vod_layout[i].kind==vad_ant.kind&&!strcmp(vod_layout[i].id,vad_ant.id))r=i;
  if(r<0){r=vad_ant.linha<vod_rows?vad_ant.linha:vod_rows-1;c=0;}
  if(c>=vod_layout[r].count)c=vod_layout[r].count-1;
  focus=vod_return_focus=VOD_ITEM+vod_layout[r].start+c;vod_hero=focus-VOD_ITEM;
  if(r!=vad_ant.linha){vod_scroll+=(r-vad_ant.linha)*V21_FILA_PASSO;vod_scroll_v=0;}   /* a tela nao anda sozinha */
}
/* Ha titulo de addon por vir e nada na tela: a pagina mostra o esqueleto. */
static int vad_a_caminho(void){
  if(!vad_on()||vad_modo()==VAD_SO_IPTV||(!strcmp(screen,"vod-busca")&&!query[0]))return 0;
  if(vad_lendo_fontes()&&!(catalog_group[0]&&catalog_group[0]!='\x02'))return 1;
  for(int r=0;r<vod_rows;r++)if(vod_layout[r].vad)return 1;
  return 0;
}
static int vad_estado(V21Estado *e){
  if(!vad_on()||query[0])return 0;
  if(catalog_group[0]!='\x02'&&(vad_modo()==VAD_SO_IPTV||(vad_modo()==VAD_TUDO&&vod_failed)))return 0;
  int tem=0;for(int i=0;i<vad_fontes_n()&&!tem;i++){VadFonte f;tem=vad_fonte(i,&f)&&f.estado==VAD_F_OK;}
  if(!tem&&vad_modo()==VAD_TUDO)return 0;   /* sem addon de filmes: o estado de sempre */
  e->ic="aj_puzzle";e->ci=NV_C_GLASS_FG_66;e->tit=i18n("Nada para mostrar aqui");
  if(catalog_group[0]=='\x02'){
    e->apoio=i18n("A lista veio vazia ou o addon não respondeu.");
    e->acao=805;e->aic="aj_folders";e->atx=i18n("Todas as categorias");
  }else{
    e->apoio=i18n("Escolha em Fontes de onde vêm os filmes e as séries.");
    e->acao=V21_ID_FONTES;e->aic="aj_sliders-horizontal";e->atx=i18n("Fontes");
  }
  return 1;
}
static void vad_tick(void){
  if(!screen[0]){if(vad_titulo())vad_titulo_fechar();return;}
  if(strncmp(screen,"vod-",4)||!vad_on())return;
  vad_passo(profile);
  vad_buscar(!strcmp(screen,"vod-busca")?query:"");
  if(!v21_e_catalogo(screen)||!strcmp(screen,"vod-kids"))return;
  vod_filter();
  if(!vod_rows||!vod_layout)return;
  /* So a fileira em foco e as de baixo que cabem na tela (e a seguinte). */
  int at=vod_row_at(vod_position()),fim=at+2+(int)((NV_TELA_H-1080.0f)/V21_FILA_PASSO);
  for(int r=at;r<vod_rows&&r<=fim;r++)if(vod_layout[r].vad)vad_pedir(vod_layout[r].vad-1,!!query[0]);
}

/* --- abrir ------------------------------------------------------------------ */
static int vad_pagina_pedida;static CatItem *vad_pagina;
int g5ui_pediu_titulo(CatItem *it){
  if(!vad_pagina_pedida||!vad_pagina)return 0;
  vad_pagina_pedida=0;*it=*vad_pagina;free(vad_pagina);vad_pagina=NULL;
  return 1;
}
static int vad_abrir_titulo(int position){
  if(position<0||position>=vod_size||!vad_e_ref(vod_order[position]))return 0;
  int ref=vod_order[position];G5Item it;
  if(!vad_item(ref,&it))return 1;
  if(restricted(&it)){locked_item=it;snprintf(previous,sizeof previous,"%s",screen);go("parental-canal-bloqueado");return 1;}
  if(!vad_so_do_addon(ref)){
    if(!vad_pagina)vad_pagina=malloc(sizeof *vad_pagina);
    if(vad_pagina&&vad_cat_item(ref,vad_pagina)){vad_pagina_pedida=1;return 1;}
  }
  if(vad_titulo_abrir(ref)){go("vod-addon");focus=VADT_VER;nav=-1;}
  return 1;
}

/* --- folha «Fontes» ----------------------------------------------------------- */
static float vad_folha_p,vad_folha_rola;
/* As que tem filmes primeiro, como estavam quando a folha abriu: reordenar a cada
 * addon que responde fazia as linhas trocarem de lugar sob o olho. So muda aberta se
 * a lista de addons mudar. */
static int vad_ordem_fontes(int *o){
  static int fixa[VAD_FONTES_MAX],nf=-1;
  int n=0;VadFonte f;
  if(!vad_folha_aberta||nf!=vad_fontes_n()){
    for(int passe=0;passe<3;passe++)for(int i=0;i<vad_fontes_n();i++)
      if(vad_fonte(i,&f)&&(f.estado==VAD_F_OK?0:f.estado==VAD_F_LENDO?1:2)==passe)fixa[n++]=i;
    nf=n;
  }
  memcpy(o,fixa,(size_t)nf*sizeof *o);
  return nf;
}
static void vad_folha_fechar(void){vad_folha_aberta=0;focus=V21_ID_FONTES;nav=-1;vod_filter();}
static void vad_folha_andar(int d){
  int o[VAD_FONTES_MAX],n=vad_ordem_fontes(o),at=focus>=VAD_ID_SEG&&focus<VAD_ID_IPTV?-2:focus==VAD_ID_IPTV?-1:0;
  if(focus>=VAD_ID_ADDON)for(int i=0;i<n;i++)if(o[i]==focus-VAD_ID_ADDON)at=i;
  at+=d;if(at>=n)at=n-1;
  focus=at<=-2?VAD_ID_SEG+vad_modo():at==-1?VAD_ID_IPTV:VAD_ID_ADDON+o[at];
}
static void vad_linha_fonte(int id,GfxRect r,const char *icone,const char *nome,const char *sub,int apagada,int chave,float on){
  float f=v21_ff_de(gv_ff_dono(id),id,focus==id&&!sem_foco),v=gv_ff_tinta(f),og=gfx_opacidade_grupo;
  if(f>0)v21_cor(r,NV_R_TILE,V21_C_PAPEL_FOCO,f);
  unsigned c1=gd_mistura(NV_C_TEXT_PRIMARY,V21_C_TINTA,v),c2=gd_mistura(NV_C_GLASS_FG_66,V21_C_TINTA,v);
  if(apagada)gfx_opacidade_grupo=og*anim_mistura(.45f,.8f,f);
  gd_icone(icone,r.x+18,r.y+(r.h-26)*.5f,26,c1);
  float fim=r.x+r.w-(chave?92:20)-(r.x+64);
  v21_tx(22,600,nome,c1,r.x+64,r.y+12,fim);
  v21_tx(18,500,sub,c2,r.x+64,r.y+42,fim);
  if(chave)ajustes_ui_interruptor(r.x+r.w-20,r.y+r.h*.5f,on,1);
  gfx_opacidade_grupo=og;
  ponteiro_alvo(r.x,r.y,r.w,r.h,point_focus,point_activate,id,0);
}
static void vad_folha(void){
  float alvo=vad_folha_aberta?1.0f:0.0f,passo=gv_dt*1000.0f/(v21_reduzido()?120.0f:220.0f);
  vad_folha_p=alvo>vad_folha_p?fminf(1,vad_folha_p+passo):alvo<vad_folha_p?fmaxf(0,vad_folha_p-passo):alvo;
  if(vad_folha_p<=0){vad_folha_rola=0;return;}
  float a=v21_reduzido()?vad_folha_p:anim_suave(vad_folha_p),og=gfx_opacidade_grupo;
  gd_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,NV_C_BG_NEUTRAL,.5f*a);
  gfx_opacidade_grupo=og*a;
  float w=fminf(716,NV_TELA_W-96);
  GfxRect p={NV_TELA_W-48-w+(v21_reduzido()?0:40*(1-a)),118,w,NV_TELA_H-118-48};
  if(vad_folha_aberta&&!v21_sem_alvo){
    ponteiro_camada();
    ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,point_activate,VAD_ID_FORA,0);
    ponteiro_alvo(p.x,p.y,p.w,p.h,NULL,NULL,0,0);
    vad_rolagem(vad_folha_andar,76);
  }
  gfx_sombra_caixa(p,NV_R_PANEL,0,16,36,NV_C_FLOW00_SHADOW);
  gd_material(p,NV_R_PANEL,GFX_VIDRO_DENS_MODAL,1);
  float x=p.x+30,iw=p.w-60,y=p.y+32;
  v21_tx(34,700,i18n("Fontes"),NV_C_TEXT_PRIMARY,x,y,iw);y+=v21_caixa(34)+4;
  v21_tx(20,400,i18n("De onde vêm os filmes e as séries daqui"),NV_C_GLASS_FG_66,x,y,iw);y+=v21_caixa(20)+18;
  /* Tudo | Meu IPTV | Addons */
  const char *seg[3]={i18n("Tudo"),i18n("Meu IPTV"),i18n("Addons")};
  GfxRect s={x,y,iw,56};float sw=(iw-8)/3;static const char dono;
  v21_cor(s,28,ajustes_vidro()?NV_C_GLASS_SEG:NV_C_SOLID_SEG,1);
  for(int i=0;i<3;i++){
    GfxRect b={s.x+4+i*sw,s.y+4,sw,48};
    float on=v21_ff_de(&dono,i,vad_modo()==i),f=v21_ff_de(gv_ff_dono(VAD_ID_SEG+i),VAD_ID_SEG+i,focus==VAD_ID_SEG+i&&!sem_foco);
    if(on>0&&f<1)v21_cor(b,24,v21k_acento(1),on);
    if(f>0)v21_cor(b,24,V21_C_PAPEL_FOCO,f);
    unsigned c=gd_mistura(gd_mistura(NV_C_GLASS_FG_66,on>.5f?gd_tinta_foco():NV_C_TEXT_PRIMARY,on),V21_C_TINTA,gv_ff_tinta(f));
    float tw=fminf(v21_larg(20,600,seg[i]),sw-16);
    v21_tx(20,600,seg[i],c,b.x+(sw-tw)*.5f,b.y+(48-v21_caixa(20))*.5f,sw-16);
    ponteiro_alvo(b.x,b.y,b.w,b.h,point_focus,point_activate,VAD_ID_SEG+i,0);
  }
  y+=56+16;
  int o[VAD_FONTES_MAX],n=vad_ordem_fontes(o);
  float lh=76,cab=v21_caixa(18)+14,total=cab+lh+10+cab+n*lh,vis=p.y+p.h-24-y,quer=vad_folha_rola;
  {float q0=0,q1=0;
   if(focus==VAD_ID_IPTV)q1=cab+lh;
   else if(focus>=VAD_ID_ADDON&&focus<VAD_ID_ADDON+VAD_FONTES_MAX)for(int i=0;i<n;i++)if(o[i]==focus-VAD_ID_ADDON){q0=cab+lh+10+cab+i*lh;q1=q0+lh;if(!i)q0-=cab;}
   if(q1-quer>vis)quer=q1-vis;if(q0<quer)quer=q0;
   quer=fmaxf(0,fminf(quer,total-vis));}
  vad_folha_rola=v21_reduzido()?quer:vad_folha_rola+(quer-vad_folha_rola)*(1-expf(-16*gv_dt));
  if(fabsf(vad_folha_rola-quer)<.5f)vad_folha_rola=quer;
  GfxRecorteAnt clip=gfx_recorte_dentro(p.x,y,p.w,vis);
  float ly=y-vad_folha_rola;char t[160],q[64];
  v21_tx(18,500,i18n("Meu IPTV"),NV_C_GLASS_FG_66,x+18,ly+2,iw);ly+=cab;
  if(vod_data.count){idioma_inteiro(ajustes_idioma(),vod_data.count,q,sizeof q);snprintf(t,sizeof t,i18n("%s filmes e séries"),q);}
  else snprintf(t,sizeof t,"%s",i18n("Sem filmes ou séries nelas"));
  vad_linha_fonte(VAD_ID_IPTV,(GfxRect){x,ly,iw,lh-4},"aj_tv",draft.name[0]?draft.name:i18n("Minhas listas"),t,!vod_data.count||vad_modo()==VAD_SO_ADDONS,0,0);
  ly+=lh+10;
  v21_tx(18,500,i18n("Addons"),NV_C_GLASS_FG_66,x+18,ly+2,iw);ly+=cab;
  for(int i=0;i<n;i++,ly+=lh){
    VadFonte f;int id=VAD_ID_ADDON+o[i];static const char donoOn;
    if(!vad_fonte(o[i],&f))continue;
    float on=v21_ff_de(&donoOn,o[i],f.ligada);
    if(ly>y+vis||ly+lh<y)continue;
    if(f.estado==VAD_F_OK){
      snprintf(q,sizeof q,i18n(f.listas==1?"%d lista":"%d listas"),f.listas);
      snprintf(t,sizeof t,"%s · %s",i18n("Filmes e séries"),q);
      if(f.mostradas){size_t k=strlen(t);snprintf(q,sizeof q,i18n("%d à mostra"),f.mostradas);snprintf(t+k,sizeof t-k," · %s",q);}
    }else snprintf(t,sizeof t,"%s",i18n(f.estado==VAD_F_LENDO?"Carregando…":f.estado==VAD_F_MUDO?"Não respondeu":f.estado==VAD_F_DESLIGADO?"Desligado na lista de addons":"Sem filmes ou séries, nada para mostrar aqui"));
    vad_linha_fonte(id,(GfxRect){x,ly,iw,lh-4},"aj_puzzle",f.nome,t,f.estado!=VAD_F_OK||vad_modo()==VAD_SO_IPTV,f.estado==VAD_F_OK,on);
  }
  gfx_recorte_voltar(clip);
  foco_visto=1;
  /* Aberta, a folha e dona do foco: g5ui_draw leva o foco que nao se registrou para o
   * primeiro controle da pagina de tras, a cada quadro, e nenhuma linha acendia. */
  if(vad_folha_aberta&&!v21_sem_alvo){num_focus=0;reg_focus(focus,p.x,p.y,p.w,p.h);}
  gfx_opacidade_grupo=og;
}

/* --- pagina do titulo que so o addon tem --------------------------------------- */
static int vadt_tocar=-1;
int g5ui_pediu_links_vod(CatItem *it,struct Stream **l,int *n,int *escolhida){
  if(vadt_tocar<0)return 0;
  *escolhida=vadt_tocar;vadt_tocar=-1;
  *n=vad_links_tocar(it,l);
  if(*n<1||*escolhida>=*n){free(*l);*l=NULL;return 0;}
  return 1;
}
static int vadt_lista_eps(void){return vad_eps_n()&&vad_ep_atual()<0;}
static int vadt_n(void){return vadt_lista_eps()?vad_eps_n():vad_links_estado()==VAD_L_PRONTA?vad_links_n():0;}
static void vadt_andar(int d){
  int n=vadt_n();if(!n)return;
  int i=focus>=VADT_LINHA?focus-VADT_LINHA+d:0;
  focus=VADT_LINHA+(i<0?0:i>=n?n-1:i);
}
static void vadt_foco_lista(void){
  if(vadt_n())focus=VADT_LINHA;
  else if(!vadt_lista_eps()&&vad_links_estado()>=VAD_L_PRONTA)focus=VADT_REPETIR;
}
static void vadt_tela(void){
  const G5Item *h=vad_titulo();
  static float rola;static int lista_ant=-2,n_ant;
  if(!h){pg_tras();return;}
  G5Item it=*h;int de_pe=NV_TELA_W<1400,eps=vadt_lista_eps(),n=vadt_n(),est=vad_links_estado();
  v21_x0=V21_M;
  v21_heroi(&it,0);
  int chave=vad_ep_atual();
  if(chave!=lista_ant){lista_ant=chave;rola=0;n_ant=0;}
  /* Os links chegaram com a pessoa parada no botao: o foco vai para o primeiro. */
  if(n&&!n_ant&&nav<0&&(focus==VADT_VER||focus==VADT_REPETIR))focus=VADT_LINHA;
  if(focus>=VADT_LINHA+n)focus=n?VADT_LINHA+n-1:VADT_VER;
  if(focus==VADT_REPETIR&&(eps||n||est<VAD_L_PRONTA))focus=VADT_VER;
  n_ant=n;
  float bx=V21_M,by=470;
  v21_pilula(VADT_VER,eps?"aj_layout-list":"aj_play",i18n(eps?"Escolher episódio":"Assistir"),0,bx,by);bx+=v21_pilula_w(i18n(eps?"Escolher episódio":"Assistir"),v21_ff(VADT_VER))+14;
  if(vad_ep_atual()>=0)v21_pilula(VADT_VOLTAR,"aj_layout-list",i18n("Episódios"),0,bx,by);
  {char s[320];snprintf(s,sizeof s,i18n("Este título não está nas listas comuns de filmes. A página usa o nome, a imagem e os links que %s envia."),vad_addon_da_fonte(it.source));
   float lh=20*1.45f;txt_bloco_bruto(txt_papel_vod(20,400),s,GFX_TOK_BYTES(NV_C_GLASS_FG_66),V21_M,by+V21_PIL_H+24,de_pe?NV_TELA_W-2*V21_M:640,lh,GFX_TOK_A(NV_C_GLASS_FG_66),3);}
  GfxRect p=de_pe?(GfxRect){V21_M,by+V21_PIL_H+140,NV_TELA_W-2*V21_M,NV_TELA_H-(by+V21_PIL_H+140)-60}
                 :(GfxRect){NV_TELA_W-V21_M-780,138,780,NV_TELA_H-138-48};
  gfx_sombra_caixa(p,NV_R_PANEL,0,16,36,NV_C_FLOW00_SHADOW);
  gd_material(p,NV_R_PANEL,GFX_VIDRO_DENS_MODAL,1);
  float x=p.x+28,w=p.w-56,y=p.y+30;char t[320],q[64];VadEp e;
  v21_tx(34,700,i18n(eps?"Episódios":"Links"),NV_C_TEXT_PRIMARY,x,y,w);y+=v21_caixa(34)+6;
  if(eps)snprintf(t,sizeof t,i18n("%d episódios"),n);
  else{
    if(!n&&est<VAD_L_PRONTA)snprintf(q,sizeof q,"%s",i18n("Buscando links…"));else snprintf(q,sizeof q,i18n(n==1?"%d link":"%d links"),n);
    if(vad_ep(vad_ep_atual(),&e))snprintf(t,sizeof t,"%s · %s",e.nome,q);
    else snprintf(t,sizeof t,"%s · %s",vad_addon_da_fonte(it.source),q);
  }
  v21_tx(20,500,t,NV_C_GLASS_FG_66,x,y,w);y+=v21_caixa(20)+20;
  float vis=p.y+p.h-24-y,passo=94,alt=86;
  if(!n){
    V21Estado s={0};
    if(!eps&&est<VAD_L_PRONTA){s.ic="aj_loader-circle";s.ci=NV_C_GLASS_FG_66;s.gira=1;s.tit=i18n("Buscando links…");s.apoio=i18n("Alguns addons levam até meio minuto.");}
    else{s.ic="aj_search-x";s.ci=NV_C_GLASS_FG_66;s.tit=i18n(est==VAD_L_FALHOU?"O addon não respondeu":"Nenhum link para este título");s.apoio=i18n("Tente de novo ou escolha outro título.");
      s.acao=VADT_REPETIR;s.aic="aj_rotate-ccw";s.atx=i18n("Tentar novamente");}
    v21_estado_bloco(&s,p.x+p.w*.5f,y,p.y+p.h-40);
    foco_visto=1;return;
  }
  float quer=rola,a=focus>=VADT_LINHA?(focus-VADT_LINHA)*passo:0,b=a+passo;
  if(b-quer>vis)quer=b-vis;
  if(a<quer)quer=a;
  quer=fmaxf(0,fminf(quer,n*passo-vis));
  rola=v21_reduzido()?quer:rola+(quer-rola)*(1-expf(-16*gv_dt));if(fabsf(rola-quer)<.5f)rola=quer;
  if(!v21_sem_alvo)vad_rolagem(vadt_andar,passo);
  GfxRecorteAnt clip=gfx_recorte_dentro(p.x,y-2,p.w,vis+4);
  for(int i=(int)(rola/passo);i<n&&i*passo-rola<vis;i++){
    int id=VADT_LINHA+i;GfxRect r={x,y+i*passo-rola,w,alt};
    float f=v21_ff(id),v=gv_ff_tinta(f);
    v21_cor(r,NV_R_TILE,ajustes_vidro()?NV_C_GLASS_KEY:NV_C_SOLID_KEY,1);
    if(f>0)v21_cor(r,NV_R_TILE,V21_C_PAPEL_FOCO,f);
    unsigned c1=gd_mistura(NV_C_TEXT_PRIMARY,V21_C_TINTA,v),c2=gd_mistura(NV_C_GLASS_FG_66,V21_C_TINTA,v);
    char selo[16]="",nome[200],sub[320];float tx=r.x+22;
    if(eps){
      if(!vad_ep(i,&e))continue;
      snprintf(selo,sizeof selo,"%d",e.episodio);
      snprintf(nome,sizeof nome,"%s",e.nome);snprintf(sub,sizeof sub,i18n("Temporada %d"),e.temporada);
    }else{
      VadLink l;if(!vad_link(i,&l))continue;
      if(l.altura)snprintf(selo,sizeof selo,l.altura>=2160?"4K":"%dp",l.altura);
      snprintf(nome,sizeof nome,"%s",l.nome[0]?l.nome:l.addon);
      snprintf(sub,sizeof sub,"%s",l.detalhe[0]?l.detalhe:l.addon);
    }
    if(selo[0]){
      GfxRect s={r.x+18,r.y+(alt-34)*.5f,84,34};float sw=v21_larg(18,700,selo);
      v21_cor(s,NV_R_BADGE,GD_COM_ALFA(c1,34),1);
      v21_tx(18,700,selo,c1,s.x+(s.w-sw)*.5f,s.y+(s.h-v21_caixa(18))*.5f,s.w);tx=r.x+122;
    }
    float tw=r.x+r.w-56-tx;
    v21_tx(23,600,nome,c1,tx,r.y+15,tw);
    v21_tx(18,500,sub,c2,tx,r.y+48,tw);
    gd_icone("aj_chevron-right",r.x+r.w-44,r.y+(alt-22)*.5f,22,c1);
    if(!v21_sem_alvo){
      float t0=fmaxf(r.y,y),t1=fminf(r.y+r.h,y+vis);
      if(t1-t0>8)ponteiro_alvo(r.x,t0,r.w,t1-t0,point_focus,point_activate,id,0);
      reg_focus(id,r.x,r.y,r.w,r.h);
    }
  }
  gfx_recorte_voltar(clip);
}

/* --- controle remoto ------------------------------------------------------------ */
static int vad_ativar(int id){
  if(vad_folha_aberta){
    if(id==VAD_ID_FORA)vad_folha_fechar();
    else if(id>=VAD_ID_SEG&&id<VAD_ID_IPTV){
      focus=id;vad_modo_definir(id-VAD_ID_SEG);
      if(catalog_group[0]&&(catalog_group[0]=='\x02')==(vad_modo()==VAD_SO_IPTV))catalog_group[0]=0;
      vod_return_focus=VOD_ITEM;vod_hero=0;vod_scroll=vod_scroll_v=0;v21_foco_id.ok=0;
    }else if(id==VAD_ID_IPTV){vad_folha_aberta=0;focus=V21_ID_FONTES;go("fontes-gerenciar");}
    else if(id>=VAD_ID_ADDON&&id<VAD_ID_ADDON+VAD_FONTES_MAX){focus=id;vad_fonte_alternar(id-VAD_ID_ADDON);vod_return_focus=VOD_ITEM;vod_hero=0;vod_scroll=vod_scroll_v=0;}
    return 1;
  }
  if(!strcmp(screen,"vod-addon")){
    if(id==VADT_VER){vadt_foco_lista();return 1;}
    if(id==VADT_REPETIR){vad_links_repetir();focus=VADT_VER;return 1;}
    if(id==VADT_VOLTAR){vad_ep_escolher(-1);focus=VADT_VER;return 1;}
    if(id>=VADT_LINHA&&id<VADT_LINHA+vadt_n()){
      int i=id-VADT_LINHA;
      if(vadt_lista_eps()){vad_ep_escolher(i);focus=VADT_VER;}
      else{focus=id;vadt_tocar=i;}
      return 1;
    }
    return 0;
  }
  if(!vad_on()||!v21_e_catalogo(screen)||!strcmp(screen,"vod-kids"))return 0;
  if(id==V21_ID_FONTES){vod_sidebar=0;vod_return_focus=vod_item_focus(vod_return_focus);{int o[VAD_FONTES_MAX];vad_ordem_fontes(o);}vad_folha_aberta=1;focus=VAD_ID_SEG+vad_modo();nav=-1;return 1;}
  if(id>=VAD_CAT_ID&&id<VAD_CAT_ID+vad_listas_n()){
    VadLista l;if(!vad_lista(id-VAD_CAT_ID,0,&l))return 1;
    snprintf(catalog_group,sizeof catalog_group,"%s",l.chave);
    vod_sidebar=0;focus=vod_return_focus=VOD_ITEM;vod_hero=0;vod_scroll=vod_scroll_v=0;v21_foco_id.ok=0;nav=-1;
    return 1;
  }
  /* Titulo de addon abre mesmo com uma categoria do IPTV a caminho. */
  if(id>=VOD_ITEM&&id<VOD_ITEM+vod_size&&vad_e_ref(vod_order[id-VOD_ITEM]))return vad_abrir_titulo(id-VOD_ITEM);
  return 0;
}
static int vad_evento(SDL_Keycode k,int repeat){
  int volta=k==SDLK_ESCAPE||k==SDLK_AC_BACK||k==SDLK_BACKSPACE,ok=k==SDLK_RETURN||k==SDLK_KP_ENTER;
  if(vad_folha_aberta){
    if(!v21_e_catalogo(screen)){vad_folha_aberta=0;return 0;}
    if(volta){if(!repeat)vad_folha_fechar();}
    else if(ok){if(!repeat)vad_ativar(focus);}
    else if(k==SDLK_UP||k==SDLK_DOWN)vad_folha_andar(k==SDLK_UP?-1:1);
    else if((k==SDLK_LEFT||k==SDLK_RIGHT)&&focus>=VAD_ID_SEG&&focus<VAD_ID_IPTV){
      int i=focus-VAD_ID_SEG+(k==SDLK_LEFT?-1:1);if(i>=0&&i<3)vad_ativar(VAD_ID_SEG+i);
    }
    return 1;
  }
  if(strcmp(screen,"vod-addon"))return 0;
  if(nav>=0){
    if(k==SDLK_DOWN){nav=-1;focus=VADT_VER;return 1;}
    if(volta){if(!repeat){nav=-1;pg_tras();}return 1;}
    return 0;
  }
  if(volta){
    if(repeat)return 1;
    if(vad_ep_atual()>=0){vad_ep_escolher(-1);focus=VADT_VER;}
    else pg_tras();
    return 1;
  }
  if(ok){if(!repeat)vad_ativar(focus);return 1;}
  if(focus>=VADT_LINHA){
    if(k==SDLK_LEFT||(k==SDLK_UP&&focus==VADT_LINHA))focus=VADT_VER;
    else if(k==SDLK_UP||k==SDLK_DOWN)vadt_andar(k==SDLK_UP?-1:1);
  }else if(k==SDLK_UP){if(focus==VADT_REPETIR)focus=VADT_VER;else nav=3;}
  else if(k==SDLK_RIGHT&&focus==VADT_VER&&vad_ep_atual()>=0)focus=VADT_VOLTAR;
  else if(k==SDLK_LEFT)focus=VADT_VER;
  else if(k==SDLK_RIGHT||k==SDLK_DOWN)vadt_foco_lista();
  return 1;
}
