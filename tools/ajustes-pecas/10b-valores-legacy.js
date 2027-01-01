// O desenho das escolhas do Legacy+, no traco de 10-valores.js (le as ajudas de la).
// Arquivo a parte: as rodadas do iqui27 mexem no dele.
// Pais: as duas letras do codigo, todas iguais (a lista tem mais de cem).
const PAISES_LG={'AE · United Arab Emirates':tx('AE',0,19),'AR · Argentina':tx('AR',0,19),'AT · Österreich':tx('AT',0,19),'AU · Australia':tx('AU',0,19),'AZ · Azərbaycan':tx('AZ',0,19),'BA · Bosna i Hercegovina':tx('BA',0,19),'BD · Bangladesh':tx('BD',0,19),'BE · België / Belgique':tx('BE',0,19),'BG · България':tx('BG',0,19),'BH · Bahrain':tx('BH',0,19),'BO · Bolivia':tx('BO',0,19),'BR · Brasil':tx('BR',0,19),'BY · Беларусь':tx('BY',0,19),'CA · Canada':tx('CA',0,19),'CH · Schweiz / Suisse':tx('CH',0,19),'CL · Chile':tx('CL',0,19),'CO · Colombia':tx('CO',0,19),'CR · Costa Rica':tx('CR',0,19),'CY · Κύπρος':tx('CY',0,19),'CZ · Česko':tx('CZ',0,19),'DE · Deutschland':tx('DE',0,19),'DK · Danmark':tx('DK',0,19),'DO · República Dominicana':tx('DO',0,19),'DZ · Algeria':tx('DZ',0,19),'EC · Ecuador':tx('EC',0,19),'EE · Eesti':tx('EE',0,19),'EG · Egypt':tx('EG',0,19),'ES · España':tx('ES',0,19),'FI · Suomi':tx('FI',0,19),'FR · France':tx('FR',0,19),'GB · United Kingdom':tx('GB',0,19),'GE · Georgia':tx('GE',0,19),'GH · Ghana':tx('GH',0,19),'GR · Ελλάδα':tx('GR',0,19),'GT · Guatemala':tx('GT',0,19),'HK · Hong Kong':tx('HK',0,19),'HN · Honduras':tx('HN',0,19),'HR · Hrvatska':tx('HR',0,19),'HU · Magyarország':tx('HU',0,19),'ID · Indonesia':tx('ID',0,19),'IE · Ireland':tx('IE',0,19),'IL · Israel':tx('IL',0,19),'IN · India':tx('IN',0,19),'IQ · Iraq':tx('IQ',0,19),'IS · Ísland':tx('IS',0,19),'IT · Italia':tx('IT',0,19),'JM · Jamaica':tx('JM',0,19),'JO · Jordan':tx('JO',0,19),'JP · Japan':tx('JP',0,19),'KE · Kenya':tx('KE',0,19),'KH · Cambodia':tx('KH',0,19),'KR · South Korea':tx('KR',0,19),'KW · Kuwait':tx('KW',0,19),'KZ · Kazakhstan':tx('KZ',0,19),'LA · Laos':tx('LA',0,19),'LB · Lebanon':tx('LB',0,19),'LI · Liechtenstein':tx('LI',0,19),'LK · Sri Lanka':tx('LK',0,19),'LT · Lietuva':tx('LT',0,19),'LU · Luxembourg':tx('LU',0,19),'LV · Latvija':tx('LV',0,19),'LY · Libya':tx('LY',0,19),'MA · Morocco':tx('MA',0,19),'ME · Crna Gora':tx('ME',0,19),'MK · Северна Македонија':tx('MK',0,19),'MT · Malta':tx('MT',0,19),'MX · México':tx('MX',0,19),'MY · Malaysia':tx('MY',0,19),'NG · Nigeria':tx('NG',0,19),'NI · Nicaragua':tx('NI',0,19),'NL · Nederland':tx('NL',0,19),'NO · Norge':tx('NO',0,19),'NP · Nepal':tx('NP',0,19),'NZ · New Zealand':tx('NZ',0,19),'OM · Oman':tx('OM',0,19),'PA · Panamá':tx('PA',0,19),'PE · Perú':tx('PE',0,19),'PG · Papua New Guinea':tx('PG',0,19),'PH · Philippines':tx('PH',0,19),'PK · Pakistan':tx('PK',0,19),'PL · Polska':tx('PL',0,19),'PR · Puerto Rico':tx('PR',0,19),'PT · Portugal':tx('PT',0,19),'PY · Paraguay':tx('PY',0,19),'QA · Qatar':tx('QA',0,19),'RO · România':tx('RO',0,19),'RS · Srbija':tx('RS',0,19),'RU · Россия':tx('RU',0,19),'SA · Saudi Arabia':tx('SA',0,19),'SE · Sverige':tx('SE',0,19),'SG · Singapore':tx('SG',0,19),'SI · Slovenija':tx('SI',0,19),'SK · Slovensko':tx('SK',0,19),'SN · Sénégal':tx('SN',0,19),'SV · El Salvador':tx('SV',0,19),'TH · Thailand':tx('TH',0,19),'TN · Tunisia':tx('TN',0,19),'TR · Türkiye':tx('TR',0,19),'TW · Taiwan':tx('TW',0,19),'TZ · Tanzania':tx('TZ',0,19),'UA · Україна':tx('UA',0,19),'UG · Uganda':tx('UG',0,19),'US · United States':tx('US',0,19),'UY · Uruguay':tx('UY',0,19),'VE · Venezuela':tx('VE',0,19),'VN · Việt Nam':tx('VN',0,19),'YE · Yemen':tx('YE',0,19),'ZA · South Africa':tx('ZA',0,19),'ZW · Zimbabwe':tx('ZW',0,19)};
const dsc=(c,l)=>[C(32,20,16,c),O(32,20,16,L,1,.35),O(32,20,12.500,l,.8,.35),O(32,20,9,l,.8,.35),C(32,20,5,l,.9),C(32,20,1.400,c)];
const num=(n,u)=>()=>[T(2,3.500,60,n,20,L,1,700,'center'),T(2,26.500,60,u,9.500,AZ,1,700,'center')];
const cap1=(n,d)=>()=>[R(8,5,15,11,3,L),T(8,6,15,n,8.500,K,1,700,'center'),d];
const onda=a=>()=>a.map((h,i)=>R(32-a.length*2.750+i*5.500,20-h/2,3.400,h,1.700,L));
const volu=n=>()=>seq(4).map(i=>R(15+i*9,29-i*6,6,6+i*6,2,i<n?AZ:L,i<n?1:.25));
const sai={'Mini player':scr([fr(33,19,18,13,AZ)]),'Perguntar':iC('circle-help',AM),'Só áudio':iC('audio-lines',LV),'Parar':iC('circle-stop',VM),'Continuar tocando':iC('circle-play',VE)};
const desc={'Música':iC('music',LV),'Vitrine':iC('images',MAG),'Relógio':iC('clock',AZ),'Só escurecer':iC('moon',CZ)};
const som4={'25%':volu(1),'50%':volu(2),'75%':volu(3),'100%':volu(4)};
const pref=s=>()=>[g('thumbs-up',25,4,14,1,AZ),T(2,20,60,s,14,L,1,700,'center')];
const radio=()=>[l2('M20 11V7A3 3 0 0 1 23 4H41A3 3 0 0 1 44 7V11',.7),B(8,11,48,25,4,L,2,.9),O(19,24,6,L,2),C(19,24,2,MAG),O(45,24,6,L,2),C(45,24,2,MAG),R(28,17,8,4,1.500,L,.7)];
const qh=(s,n)=>qm(s,n,AZ);
Object.assign(VALEM,{
 LT_PAIS:PAISES_LG,LM_PAIS:PAISES_LG,
 PLAYER_DESIGN:{'V1 · Clássico':cap1('1',[R(8,31,48,3,1.500,L,.3),R(8,31,26,3,1.500,MAG),R(29,20,9,7,2,L,.5),R(40,20,7,7,2,L,.5),R(49,20,7,7,2,L,.5)]),'V2 · Ícones':cap1('2',[R(8,31,48,3,1.500,L,.3),R(8,31,26,3,1.500,MAG),seq(3).map(i=>C(33+i*10,22,3.800,L,i?.5:1))])},
 LT_DESIGN:{'V1 · Clássico':cap1('1',[seq(3).map(i=>R(8+i*17,21,14,12,2,L,i?.45:1)),R(27,8,29,5,2.500,L,.35)]),'V2 · Cinema':cap1('2',[R(8,19,48,16,2.500,L,.4),F('M29 22.500L37 27L29 31.500Z',MAG)]),'V3 · Canais':cap1('3',[seq(4).map(i=>C(14+i*12,27,5,i?L:MAG,i?.6:1))])},
 ARENA_DESIGN:{'V1 · Clássico':cap1('1',[R(8,20,48,6,2,L,.9),R(8,29,48,6,2,L,.4)]),'V2 · Estádio':cap1('2',[B(10,19,44,17,3,L,1.800,.8),l2('M32 19V36',.6,L,1.500),C(32,27.500,3.600,MAG)]),'V3 · Capa de jornal':cap1('3',[R(27,6,29,9,2,L),R(8,20,24,15,2,MAG),R(36,20,20,3,1.500,L,.7),R(36,26,20,3,1.500,L,.5),R(36,32,13,3,1.500,L,.5)])},
 LM_DESIGN:{'V1 · Clássico':cap1('1',[R(8,20,15,15,2.500,L),R(28,22,28,4,2,L,.7),R(28,30,18,3,1.500,L,.4)]),'V2 · Studio':cap1('2',[C(40,20,14,L,.35),O(40,20,8,L,1,.5),C(40,20,4,MAG)]),'V3 · Novo visual':cap1('3',[seq(3).map(i=>R(11+i*16,i==1?15:20,13,i==1?20:13,3,i==1?MAG:L,i==1?1:.5))])},
 LM_SKIN:{'Padrão':()=>[R(22,4,20,20,3,L),R(18,29,28,3,1.500,L,.3),R(18,29,14,3,1.500,MAG)],'Vinil':()=>[dsc('#26272E',L),l2('M54 6V15L45 25',1,L,2)],'Pôster':()=>[R(8,4,48,32,3,L,.25),R(13,11,30,5,2.500,L),R(13,20,22,5,2.500,MAG),R(13,29,26,3,1.500,L,.45)],'Fita':iC('cassette-tape',L),'Hardware':radio},
 LM_VINIL:{'Preto clássico':()=>dsc('#15161A',L),'Verde aurora':()=>dsc('#22805C',L),'Roxo meia-noite':()=>dsc('#422670',L),'Âmbar pôr do sol':()=>dsc('#CC7A22',L),'Azul oceano':()=>dsc('#1C5496',L),'Ouro prensado':()=>dsc('#BE9842',L),'Marfim creme':()=>dsc('#E8DEC8',K),'Vermelho rubi':()=>dsc('#861C30',L),'Prismático':()=>[dsc('#3A3A46',L),[[MAG,13],[AZ,10.800],[AM,8.600],[VE,6.600]].map(a=>O(32,20,a[1],a[0],1.800,.95))],'Disco ilustrado':()=>[dsc('#8FB8FF',L),F('M19 26L27 15L33 22L37 18L45 27A15 15 0 0 1 19 26Z','#218649'),C(39,12,2.600,AM),C(32,20,1.600,K)],'Carbono riscado':()=>dsc('#2C2E34',L),'Prata escovado':()=>dsc('#B2B8C2',K),'Menta sálvia':()=>dsc('#96C4A6',L),'Musgo floresta':()=>dsc('#344E30',L),'Expresso':()=>dsc('#482E22',L),'Índigo':()=>dsc('#30348A',L)},
 LM_MAQUINA:{'Toca-fitas':iC('cassette-tape',L),'Gravador de rolo':()=>[B(9,3,46,34,4,L,2,.7),[21,43].map(x=>[O(x,16,8,L,2),C(x,16,2.400,MAG)]),R(24,29,16,3,1.500,L,.7)],'Toca-discos':()=>[B(9,3,46,34,4,L,2,.7),C(28,20,12,L,.4),C(28,20,3.600,MAG),l2('M48 8V20L42 27',1,L,2)],'Rádio portátil':radio},
 LM_ESTILO_LETRA:{'Clássico':()=>[pt(12,7,40,5,.35),pt(12,17.500,40,5,1),pt(12,28,40,5,.35)],'Subir e brilhar':()=>[R(8,22,14,6,3,L,.45),R(25,17,14,6,3,L,.75),R(42,12,14,6,3,MAG)],'Palavra que salta':()=>[R(6,19,14,6,3,L,.45),R(23,14,19,11,4,MAG),R(45,19,13,6,3,L,.45)]},
 LM_LETRAS:{'3 ligadas':iC('layers',AZ),'Só sincronizadas':iC('timer',AM),'Só LRCLIB':iC('text-align-justify',L),'Só legendas do YouTube':iC('captions',L),'Desligadas':ofd},
 LM_QUALIDADE:{'Alta · melhor disponível':iC('gem',LV),'Normal':iC('audio-lines',AZ),'Economia de dados':iC('feather',VE)},
 LM_ENTRE:{'Sem intervalo':iC('link-2',L),'Transição de 2 s':num('2','s'),'Transição de 4 s':num('4','s'),'Transição de 6 s':num('6','s'),'Transição de 8 s':num('8','s'),'Transição de 10 s':num('10','s'),'Transição de 12 s':num('12','s')},
 LM_VELOCIDADE:{'0,5×':tx('0.5×',0,17),'0,75×':tx('0.75×',0,17),'1× · mantém o tom':tx('1×',0,17),'1,25×':tx('1.25×',0,17),'1,5×':tx('1.5×',0,17),'1,75×':tx('1.75×',0,17),'2×':tx('2×',0,17)},
 LT_VELOCIDADE:{'0.25x':tx('0.25×',0,17),'0.5x':tx('0.5×',0,17),'0.75x':tx('0.75×',0,17),'1x':tx('1×',0,17),'1.25x':tx('1.25×',0,17),'1.5x':tx('1.5×',0,17),'1.75x':tx('1.75×',0,17),'2x':tx('2×',0,17)},
 LM_TIMER:{'15 min':num('15','min'),'30 min':num('30','min'),'45 min':num('45','min'),'60 min':num('60','min'),'Fim da música':iC('music-2',LV)},
 LM_AUTOPLAY_ESTILO:{'Familiar':iC('heart',MAG),'Descoberta':iC('compass',AZ)},
 LM_VERSAO:{'A música':iC('music',L),'Vídeo oficial':iC('clapperboard',L),'O que eu escolhi':iC('hand',L)},
 LM_CLIPE_SAIR:{'Só o som':iC('audio-lines',L),'Manter o vídeo pronto':iC('monitor-play',L)},
 LM_SOM_MEC_VOL:som4,SOM_NAV_VOL:som4,
 SOM_NAV:{'Tecla mecânica':iC('keyboard',L),'Tique suave':onda([4,8,4]),'Clique nítido':onda([26,10]),'Tique brilhante':iC('sparkle',L),'Toque de madeira':()=>[R(11,10,42,8,4,L),R(17,22,30,8,4,L,.5)],'Toque grave':onda([10,20,30,20,10]),'Bolha':()=>[O(28,22,11,L,2.400),O(45,11,5,L,2,.7),C(24,18,2.400,L,.8)],'Clique abafado':onda([12,7,4]),'Feltro':iC('feather',L),'Som do sistema':iC('bot',L)},
 LT_QUALIDADE:{'2160p':qh('2160',4),'1440p':qh('1440',4),'360p':qh('360',1)},
 LT_FORMATO:{'Automático · VP9 primeiro':tx('VP9',0,17),'Preferir H.264':pref('H.264'),'Preferir AV1':pref('AV1'),'Só H.264':()=>[B(6,7,52,26,6,MAG,2),cT('H.264',14)]},
 LT_LEGENDAS:{'Como no player':iC('equal',CZ),'Desligadas':ofd,'Idioma do app':iC('captions',L),'Idioma do app · tradução automática':iC('languages',L)},
 LT_AUDIO:{'Idioma do app':iC('languages',L),'Filipino':lg('Ng')},
 LT_REFORCO:{'+3 dB':num('+3','dB'),'+6 dB':num('+6','dB'),'+9 dB':num('+9','dB')},
 LT_SB_CATS:{'Padrão':iC('list-checks',L),'Personalizado':iC('pencil-line',L)},
 SEEK_PASSO:{'1 s':num('1','s'),'5 s':num('5','s'),'10 s':num('10','s'),'15 s':num('15','s'),'30 s':num('30','s'),'1 min':num('1','min'),'5 min':num('5','min'),'30 min':num('30','min'),'2 min':num('2','min')},
 DVR_ESPACO:{'2 GB':num('2','GB'),'5 GB':num('5','GB'),'10 GB':num('10','GB'),'20 GB':num('20','GB')},
 DVR_MARGEM:{'Sem margem':iC('ban',L),'1 min':num('1','min'),'2 min':num('2','min'),'5 min':num('5','min'),'10 min':num('10','min')},
 CEL_PORTA:{'8090':tx('8090',0,17),'8091':tx('8091',0,17),'8092':tx('8092',0,17),'8093':tx('8093',0,17)},
 CEL_MODO:{'Código rápido':()=>[seq(4).map(i=>R(8+i*12.500,11,10,18,3,L,i==3?.4:.95)),seq(3).map(i=>C(13+i*12.500,20,2,K))],'Link de uso único':iC('link',L)},
 SAIR_CANAL:sai,SAIR_LT:sai,SAIR_LM:sai,
 DESCANSO_PAUSA:desc,DESCANSO_MUSICA:desc,
 BAIXO_DEPOIS:{'O que ver depois':scr([fr(13,9,38,10,L,.3),seq(3).map(i=>R(13+i*13,22,11,10,2,i?L:MAG,i?.6:1))]),'Esconder os controles':iC('eye-off',L)},
 TV_HOME_QUEM:{'Só o perfil em uso':iC('user-round',L),'Perfis que eu escolher':iC('users-round',L)},
 QUAL_ESTILO:{'Branco':()=>[R(8,10,22,20,5,L),T(8,14,22,'4K',10,K,1,700,'center'),R(34,10,22,20,5,L),T(34,14,22,'HDR',8,K,1,700,'center')],'Colorido':()=>[R(8,10,22,20,5,AM),T(8,14,22,'4K',10,K,1,700,'center'),R(34,10,22,20,5,AZ),T(34,14,22,'HDR',8,K,1,700,'center')],'Texto':()=>[T(2,12,60,'4K HDR',13,L,1,700,'center')]},
 QUAL_APAGADOS:{'Apagados':()=>[R(8,10,22,20,5,L),T(8,14,22,'4K',10,K,1,700,'center'),B(34,10,22,20,5,L,1.800,.3),T(34,14,22,'DV',10,L,.3,700,'center')],'Escondidos':()=>[R(21,10,22,20,5,L),T(21,14,22,'4K',10,K,1,700,'center')]},
 TRAD_FLUXO:{'A partir da posição atual':()=>[R(8,17,48,6,3,L,.25),R(27,17,29,6,3,AZ),C(27,20,6,L)],'Episódio inteiro':()=>[R(8,17,48,6,3,AZ),C(10,20,6,L)]},
 BIB_FUNDO:{'Preto':tel(K),'Cor de destaque':tel(MAG)},
 MINI_QUALIDADE:{'Alta':()=>pix(16),'Média':()=>pix(8),'Baixa':()=>pix(4)},
 MINI_DECODER:{'CPU':iC('cpu',L),'GPU':iC('gem',L)},
 QUADROS_TAXA:{'Sempre':iC('refresh-cw',L),'Só sem interrupção':iC('waves',L)},
 TB_AUDIO:{'Passthrough':iC('audio-waveform',L),'Áudio do TorBox':iC('box',L)},
 LIVETV_FONTES:{'Só M3U e IPTV':iC('list-video',L),'Só addons':iC('puzzle',L)},
 ABERTURA_ANIM:{'Eco':()=>[6,11,16].map((r,i)=>O(32,20,r,i?L:MAG,2.400,1-i*.3)),'Zoom':iC('zoom-in',L),'Pop':iC('party-popper',L)},
 FONTE_ICONES:{'Estilo padrão':()=>[R(9,9,20,22,6,L,.25),R(35,9,20,22,6,L,.25),C(19,20,5,L),C(45,20,5,MAG)],'Minimalista':()=>[C(19,20,5,L),C(45,20,5,L,.5)]},
 DESCOBRIR:{'Mostrar na Busca':iC('search',L),'Na barra lateral':scr([fr(11,6,7,28),fr(21,8,31,24,L,.2)])},
 RELOGIO_POS:{'Esquerda':scr(fr(13,8,14,6,AZ)),'Direita':scr(fr(37,8,14,6,AZ))},
 DV_AUDIO_FIXO:som51,
 EXT_AUDIO_BUFOR:{'8 MB':num('8','MB'),'16 MB':num('16','MB'),'32 MB':num('32','MB')}
});
COR_PROPRIA.push('LM_VINIL','QUAL_ESTILO','BIB_FUNDO');
