# Kurt's fork of Nuvio Native Legacy: Nuvio Legacy+

This file records what this fork is, what it adds, how it is built and tested, and how it stays aligned with the two repos it comes from. Read it first when starting a new session.

Last updated: 2026-12-12 (batch 4 guide).
Last updated: 2026-12-12 (batch 4 LegacyMusic).
Last updated: 2026-12-12 (Nuvio Legacy+ rebrand, `feat/legacyplus`).

## 1. The three repos

| Repo | Who | Role | Remote here |
|---|---|---|---|
| [iqui27/nuvio-native-legacy](https://github.com/iqui27/nuvio-native-legacy) | iqui27 | Main developer. Last official release v2.0.8 (2026-10-21). Daily work goes to the branch `integracao/2.1`, not `master`. | `upstream` (read only) |
| [Namer03/NuvioLN-prebuilds](https://github.com/Namer03/NuvioLN-prebuilds) | Namer03 | Community fork, more active between iqui27's releases. Publishes v2.0.9 (2026-11-27) with built APK/TPK/IPK. | `namer03` (read only) |
| [kurtramos/nuvio-native-legacy](https://github.com/kurtramos/nuvio-native-legacy) | us | Namer's 2.0.9 + iqui27's `master` + our features and fixes. | `origin` |

Branches in our repo:

- `master`: follows Namer03's release tags (`git merge <tag>`), nothing of ours.
- `kurt/main`: what every beta is built from. Each feature or fix lives on its own `feat/*` or `fix/*` branch and is merged here with a "Merge feat/...: summary" commit.
- `preview/2.1`: a one-off build of iqui27's `integracao/2.1` from 2026-12-10 (now 471 commits behind). Not maintained.

## 2. Building and installing betas

- The workflow `.github/workflows/build-apk.yml` builds `kurt/main` and publishes a GitHub release "Nuvio Legacy+ Beta 2.0.9.N" (tag `v2.0.9.N`) with the asset `NuvioLegacyPlus-2.0.9.N-android.apk` (no "+" in file names). Before the rebrand: "Beta 2.0.9.N" with `Nuvio-2.0.9.N-android.apk`, latest **v2.0.9.37**.
- **Name and app id (since `feat/legacyplus`):** the app is **Nuvio Legacy+**, package `space.nuvio.legacyplus` in release AND debug (no `.strictdebug` suffix, no `-strictdebug` version suffix). It installs next to iqui27's and Namer03's builds (`space.nuvio.nativelegacy`) and next to our old betas. The Gradle `namespace` stays `space.nuvio.nativelegacy`: the Kotlin package, JNI symbols (`Java_space_nuvio_nativelegacy_*`), the `Icone_*` activity-aliases and the `MiniaturaMotor` lookup use it. FileProvider authority is `${applicationId}.atualizacao` and the code uses `packageName`, so both follow the new id. No C code builds `/data/data/<pkg>` paths or compares package names.
- The in-app "Check for beta version" reads our releases (`src/atualizacao.c`, `AT_URL_BETA`). It takes the asset whose name ENDS in `-android.apk` and has a GitHub digest (`acharApk`), and compares the tag with the compiled version (`NV_VERSAO`). So `NuvioLegacyPlus-<v>-android.apk` is found by Legacy+ itself and by the old `.strictdebug` betas (2.0.9.37 and older): those download it and the system installer installs Nuvio Legacy+ as a NEW app next to them (nothing checks the package name; same fixed debug key). No copy under the old name is needed.
- Keys (TMDB, Trakt, Simkl, Discord, Google Drive, Nuvio account) come from the `LOCAL_PROPERTIES` repo secret. Set it on the GitHub web page. Never print it in a CI log (run 48722330414 leaked keys and was deleted).
- **Signing:** betas up to 2.0.9.30 were signed with a throwaway key per build, so each needed an uninstall. Since 2.0.9.32 every beta is signed with one fixed debug key (secret decoded to `NUVIO_DEBUG_KEYSTORE`), SHA-256 `52540b5c39ea34c92b65f7df8c047595deecc2fe77811957511807526a23760f`. The build fails if the APK's certificate does not match. Betas now install over each other.
- "App not installed / package appears to be invalid" on a phone almost always means an older beta with another key is still installed: uninstall it once.
- Install over the network: `adb connect <ip>:5555`, then `adb install -r NuvioLegacyPlus-2.0.9.N-android.apk`. App log: `adb shell run-as space.nuvio.legacyplus cat files/dados/nuvio.log`.

**Moving from the old beta to Nuvio Legacy+ (once per device):**
1. On the old beta: Settings > About and help > "Check for beta version" (or install the APK by hand). Nuvio Legacy+ installs as a second app.
2. Open Nuvio Legacy+ and sign in to the same Nuvio account. The account and LegaSync bring back add-ons, home rows, Live TV playlists and accounts, settings and the rest of LegaSync's list (on by default).
3. Sign in again where the token stays on the device: Google Drive (LegaSync: Google Drive) and the YouTube account, Trakt, Simkl (and Discord if used).
4. When everything is there, uninstall the old beta ("Nuvio Legacy" with the old icon). Its "update available" card keeps showing until then, because it is still 2.0.9.37.

## 3. Features added in this fork

| Feature | Branch(es) | Notes |
|---|---|---|
| M3U fixes, ClearKey channels | `feat/m3u-fix`, `feat/m3u-clearkey`, `fix/m3u-playback` | Download fallback, `#KODIPROP` license keys, options before `#EXTINF`, VLC/browser user agent retry, live channels on one connection. Uses Namer's then-unreleased `fix/cnc-clearkey`. |
| Sports streams | `feat/sports-streams`, `fix/sports-net-art`, `fix/sports-streams-scope` | Extensionless HLS links, add-on type `sport` kept. |
| Games screen | `feat/sports-hub`, `feat/batch3-jogos`, `feat/batch4-jogos` | Sidebar "Games": finds game streams in the add-ons' own catalogs (not ESPN, which returns 403 here). Hub with filters (live, today, tomorrow, sport), a featured game and Live now / Later / Other rows; one game shows every link of every add-on, grouped by add-on, with quality and language filters. Batch 4 ("Apple TV" makeover, mockup `premium/Main.dc.html` + `GameLinks.dc.html`): team crests (initials, colour from a hash of the name), status chip from the add-on's `Status:` (live minute, kickoff, ended), featured game rotates between up to 3 live games every 5.5 s (paused while focused) with "Watch best link" + "See N links", cards lift 7% with a white outline, a light sweep and a shadow, staggered entry, links panel slides in from the right (TV) or up as a sheet (phone/portrait), auto-jump ring. Low-end: "Reduce animations" or light/minimal GPU effects = fades only, no sweep/scale/slide; minimal also drops shadows, pulses and the hub behind the open panel. Responsive: wide (>= 1500 virtual px) = TV layout; narrow/portrait stacks the hero and puts "Best links" under it (hidden when the screen is short); Mobile mode = sheet panel, touch targets >= 44 dp, finger scroll of rows, page and list. Layout harness (not in repo) checked 9 sizes: TV, TV text 130%, phones 320x568/360x640/412x915 portrait, 568x320/640x360 landscape, tablets 800x1280/1280x800. |
| LegacyTube / LegacyMusic | `feat/legacytube`, `feat/legacytube-plus`, `feat/legacytube-ui` | Android only (NewPipeExtractor 0.27.1). SponsorBlock, library, subscriptions, resume, shelves. `yt:` ids never reach account progress, Trakt or Discord. |
| LegaSync | `feat/legasync`, `feat/legasync-extras`, `feat/legasync-drive`, `fix/box-findings` | Syncs what Nuvio keeps per TV, through the Nuvio account and optionally Google Drive (folder "Nuvio LegaSync"). On by default. See below. |
| LegacyTube premium motion and responsive layout | `feat/batch4-tube` | `src/legacytubeui.c` + shared `src/premium_anim.c/.h` (motion tier `pa_nivel`: reduced animations = nothing moves by itself; weak GPU (Mali-4xx/Midgard) or light/minimal effects = fades and short slides only; otherwise Ken Burns, blurred page glow, focus sheen, shadows). Home: full-bleed hero (maxresdefault, 1280 px decode cap, 960 on weak GPUs, falls back to the card thumbnail) rotating up to 3 videos every 6 s of remote inactivity with a 1.2 s crossfade (RIGHT after the last hero button = next), stretching dots, centered glass tab pill with search as its last item (expands with the mic hint on focus), account avatar; rows rise in a cascade, shimmer skeletons, focused card scales 1.12 and lifts with white outline. Video page: thumbnail flies from the tapped card into the player rect, Up next slides in, countdown ring on the first item, SponsorBlock pill. Mobile mode (`layout_modo_mobile`): portrait hero becomes a 16:9 banner with text below, tabs become icons, ~2 cards per row, video page is one scrolling column with Up next below; touch targets (`ponteiro_alvo`, min 132 layout px tall) and finger scrolling (`rolagemtoque.h`). |
| LegacyMusic premium UI | `feat/batch3-legacymusic-ui` | Own screen (`src/lmusicaui.c`) and player (`src/lmusica.c`): audio plays straight through the video backend, so a mini player stays at the bottom while browsing, plus a Now playing screen with queue, shuffle, repeat and radio (`radioMusica` in `LegacyTube.kt`). Tabs Home / Trending / Moods / Library. Music stops when leaving the screen. |
| LegacyMusic lyrics, auto radio, feed country | `feat/batch3-musica-letras` | Lyrics in Now playing from LRCLIB (`src/lmletra*.c`; only title, artist and duration are sent, only when the lyrics panel is open): synced lines highlight and scroll, OK on a line seeks to it. When the queue ends with repeat off, a radio of the last song is appended and playback continues (songs already played this session are skipped where possible). Settings > Languages: "LegacyTube country" and "LegacyMusic country" (Automatic = TV region) for shelves, search and radio (`forceContentCountry` per call in `LegacyTube.kt`). |
| YouTube account in LegacyTube / LegacyMusic | `feat/batch3-youtube-conta`, `feat/batch4-google` | Its own Settings row "YouTube account" (`AJ_YT_CONTA`, key `-youtubeConta`, Android only), next to "LegaSync: Google Drive" in Live TV > TV guide. Two separate device-flow sign-ins on the same OAuth client: Drive asks only `drive.file` (token `legadrive.txt`), YouTube asks only `youtube` (token `ytconta-token.txt`, `scope` line, per TV, not in LegaSync's list, never logged). Google refuses both scopes in one request. A TV linked with the batch 3 combined sign-in (scope line with `youtube`) gets the same refresh token copied to `ytconta-token.txt` once (marked `yt copiado` in `legadrive.txt`), so both keep working and disconnect separately. The code card (shared with Trakt/Simkl/Discord) now has tappable Back/OK hints and blocks taps behind it. YouTube Data API v3 client in `src/ytconta*.c` (tests in `tests/ytconta.c`): channel name, subscriptions (up to 500), playlists (100), liked videos (200), playlist items on demand (200), subscribe/unsubscribe. Refresh at most every 30 min (OK on the Library tab forces, at most once a minute), cache in `ytconta.txt` (per TV). Account subscriptions merge into the LegacyTube library with a `c` mark (local ones stay; marked ones removed from the account leave on the next full read); subscribing in LegacyTube also calls the API. LegacyTube Library: "Your playlists" (first card = liked videos; OK opens a grid) and "Videos you liked". LegacyMusic Library: "Liked songs" (category 10) and "Your playlists" (OK queues the playlist). Not linked: a one-line hint. Notices: account disconnected, quota used up (once a day), API not enabled (once). **Setup:** enable "YouTube Data API v3" in the same Google Cloud project as the Drive client and add the `youtube` scope to the OAuth consent screen (in "Testing" mode only listed test users can sign in). |
| LegacyMusic premium motion (batch 4) | `feat/batch4-musica` | Apple Music-like presentation of `src/lmusicaui.c`, same features. Home: logo + centered glass tab pill (Listen Now / Explore / Radio / Library + search), "Top picks for you" big cards (art zooms inside the card via `GFX_JANELA`), square cover rows, white focus ring + shadow + one-time sheen, staggered row entrance, drifting colour glow, glass mini player that rises in (EQ bars, play/pause, pink progress line, radio hint). Now playing: background blobs in the cover's 3 dominant colours (`src/lmanim.c`, tested by `tests/lmanim.sh`), breathing cover, zoom-in entrance, Lyrics/Queue pills, lyrics with the current line at 40%. Backgrounds are baked in the 320x180 light channel (`GFX_CANAL_MUSICA`, new third canal in `gfx.c`) and painted in one opaque pass: 30 Hz (full effects), 15 Hz (light effects), frozen (weak GPU, minimal effects or reduced animations). Responsive: TV mode at 1920x1080; Mobile mode draws on a 125% virtual screen with touch targets >= 44 dp, icon-only tabs, 1.25 top-pick cards / 2.5 covers across in portrait, stacked Now playing in portrait and lyrics/queue in place of the cover when there is no side column. Touch: tap focuses + activates, drag scrolls page, rows, lyrics and queue. |
| YouTube account in LegacyTube / LegacyMusic | `feat/batch3-youtube-conta` | The Settings row "Google account (Drive and YouTube)" (same key/position as the old "LegaSync: Google Drive") asks for `drive.file` + `youtube` in one device-flow sign-in. One Google account per TV; the token (`legadrive.txt`, now with a `scope` line) stays on the TV and is not in LegaSync's file list. A TV linked before this (Drive only) shows "Drive only — OK allows YouTube": OK runs the sign-in again and the new token replaces the old one; BACK on the code makes OK disconnect again. YouTube Data API v3 client in `src/ytconta*.c` (tests in `tests/ytconta.c`): channel name, subscriptions (up to 500), playlists (100), liked videos (200), playlist items on demand (200), subscribe/unsubscribe. Refresh at most every 30 min (OK on the Library tab forces, at most once a minute), cache in `ytconta.txt` (per TV). Account subscriptions merge into the LegacyTube library with a `c` mark (local ones stay; marked ones removed from the account leave on the next full read); subscribing in LegacyTube also calls the API. LegacyTube Library: "Your playlists" (first card = liked videos; OK opens a grid) and "Videos you liked". LegacyMusic Library: "Liked songs" (category 10) and "Your playlists" (OK queues the playlist). Not linked: a one-line hint. Notices: account disconnected, quota used up (once a day), API not enabled (once). **Setup:** enable "YouTube Data API v3" in the same Google Cloud project as the Drive client and add the `youtube` scope to the OAuth consent screen (in "Testing" mode only listed test users can sign in). |
| Beta updates | `feat/beta-updates` | In-app update from our GitHub releases. |
| Simkl / Trakt / Discord sign-in | `fix/trakt-sem-segredo`, `fix/box-findings` | Simkl uses the OAuth2 device flow (`/oauth2/device`). Discord needs Public Client ON in its portal. |
| Pause screensaver choice | `fix/box-findings` | Settings: "Descanso com o vídeo pausado", big or small clock. |
| Source text "Do addon" by default | `fix/box-findings` | Shows the add-on's own link names (tells PH from Korean versions apart). |
| Custom subtitle font import | `fix/box-findings` | Avoids the Google TV stub file picker. |
| Live TV guide: faster load, playlists first, hide add-ons at load | `feat/batch4-guia` | See "Live TV guide load (batch 4)" below. |
| Nuvio Legacy+ rebrand and launch animation | `feat/legacyplus` | See "Nuvio Legacy+" below. |

**Live TV guide load (batch 4).** Measured with `tests/guia_carga_bench.c` (includes the real `guia.c`, synthetic network shaped like the TCL log: 9 add-ons with 84k metas, 4 M3U lists of 806 channels).
- Slowness: the loader thread did O(n^2) work per add-on page. Fixed with hash indexes over the staging arrays (channels by source+id, groups, group inventory), an incremental `sCotaCompleta`, `categoriaPorNome` on a lowercased copy with `strstr`, a hash index in `livecat.c`, per-load cache of the chosen groups, and no `ftell`/`fseek` per inventory record. Same published list, same order (dump compared before/after at 30% and 100% scale, suggestions on and off). Loader CPU on a desktop: 30-70 s -> 0.35-0.8 s for 30000 channels. When nothing more can enter (`sCheio`: 30000 candidates, or the visible cap with suggestions off), each remaining add-on reads only its first page: 847 -> 306 requests. A source cut this way shows a smaller "total".
- Partial publish: when the M3U/Xtream/Stalker accounts and the M3U URL list are done, the loader copies the staging (selected and compacted like the final publish, own arena), writes the per-source cache and the index for those sources, and hands the copy to the draw thread through `pendParcial` (release/acquire). The draw thread adopts it only if the screen has no add-on channels yet (so a full cached list is never replaced by a smaller one); focus stays on the same channel id, a pending focus for an add-on channel waits for the final publish. The final publish replaces everything as before. Only in "Fontes dos canais: Todas".
- Hidden add-ons: "hide in guide" (#283, `guia-addons-pN.txt`, synced by LegaSync) is now applied at load: a hidden add-on's catalog is not downloaded or parsed (its manifest still says whether it has channels). Reach the list from the guide's top bar Options > Channel add-ons (TV: left/right hides, OK turns the add-on off app-wide; phone: the "In guide" switch per row) or by holding OK on a source chip > Channel add-ons (focus lands on that add-on). Each row shows "N channels · G groups" from the current list.
- Logs: `[guia] listas de IPTV: ...`, `[guia] parcial ...`, one `[guia] addon <key>/<catalog>: pages, metas, +channels, network ms, parse ms` per add-on catalog, and `[guia] carga: total (IPTV, addons, suggestions)`.

**Nuvio Legacy+** (`feat/legacyplus`). Name "Nuvio Legacy+" in the launcher (phones, tablets, car units, TV; `strings.xml`, the aliases inherit it), window title, update card ("Nuvio Legacy+ 2.0.9.N"), the app-not-responding dialog and Settings > About (version row "Nuvio Legacy+ <v>"; its help line credits "based on Nuvio Native Legacy by iqui27, with Namer03's fork", in all languages). Logo "concept C, echo" (mockups `legacyplus/project/Mark.dc.html` variant C, `FinalC.dc.html`, `LaunchFinal.dc.html`): all PNGs are drawn by `tools/legacyplus_art.py` (Pillow + numpy, 4x supersampling, Montserrat; `--fonte <Montserrat[wght].ttf>` from google/fonts gives the 800/400 weights, without it the repo's Bold/Regular): `mipmap-nodpi/ic_launcher.png` (192, mark + white "LEGACY+" pill), adaptive icon `mipmap-anydpi-v26/ic_launcher.xml` with `drawable-nodpi/ic_launcher_fundo.png` + `ic_launcher_frente.png` (inside the 66/108 safe circle), TV `banner.png` (320x180, mark + "NUVIO LEGACY+"), the gallery's "Original" icon (`art/icones-app/original.png`, hash in `src/iconeapp_arte.h`), and the in-app "Novo" logo files `art/marcas/logo-novo-{simbolo,marca,horizontal}.png` (login/profile marks, About, classic opening). The "Classic" logo and the supporter icons (`Icone_*`) are unchanged. The window background colour before the first frame is now `#090C16`.
- **Launch animation** (Settings > Appearance > Logo and opening > "Animação de abertura", `AJ_ABERTURA_ANIM`, key `aberturaAnimLocal`, this TV only): Automatic (Echo in TV mode, Pop in Mobile mode, following "Interface mode"), Echo, Zoom, Pop, Off. Off = the classic opening (App logo + App opening, as before). Code in `src/abertura.c` (`lp*`), art in one atlas `art/marcas/legacyplus-abertura.png` sliced by `src/legacyplus_atlas.h` (both generated). Echo: glow, triangle pops (.75 -> 1.04 -> 1), echo slides from under it to the left, ring pulse, "NUVIO LEGACY+" rises with letter spacing closing, "+" spins in, loading line. Zoom: whole logo zooms in from .6 / -8 degrees, then the name and the line. Pop: same logo entrance, then the white "LEGACY+" pill; no line. Sizes come from the short side of the virtual screen; the name shrinks to fit narrow portrait phones.
- **Real progress:** `main.c` (`aberturaEtapas`) reports 4 steps each frame: app up, account/add-ons of the profile ready (`sync_home_fontes_prontas`, or no user session), home has rows, no art in flight. Outside the home (login, profile picker) only the art counts. The line shows the steps done plus a slow creep inside the next one. When everything is loaded the animation speeds up to end by 1.6 s; if loading is slower the last frame holds with the line (cap 8 s). Exit = the "App opening" style (fade, Default also grows 9%; max 450 ms). A key or a tap skips it. Reduced animations (also automatic on weak GPUs like the Mali-450 box): only the final frame fades in (300 ms), with the line for Echo/Zoom.
- Desktop harness `tests/abertura_shot.c` (not run here): classic timings with `aberturaAnimLocal 4`, Legacy+ timings for the three styles and a held-frame capture.

**What LegaSync syncs** (per profile): Live TV playlists and accounts (M3U, Xtream, Stalker), guide filters, reminders and manual EPG matches, LegacyTube library, home rows (not the per-TV row limit), source preferences, saved folders, chosen artwork, poster template (`posteres.txt`), and per-TV settings that are not about the hardware (`ajustes-tv-pN.txt`). It never syncs resolution, memory, GPU, audio output, HDR, external player, language or consent choices. Each file carries its own hash and time; a new TV takes the account's copy before it sends anything.

## 4. Bugs fixed

| Bug | Cause | Fix (files) |
|---|---|---|
| M3U playlists lost between devices | A new device sent its empty list before reading the account | LegaSync copy v3 with per-file marks (`src/legasync*.c`) |
| Google Drive "couldn't do that now" | Google refuses `drive.appdata` for TV sign-in | `drive.file` plus a folder (`src/legadrive.c`) |
| Simkl HTTP 400 | Old `/oauth/pin` is refused for OAuth2 apps | `/oauth2/device` + `/oauth2/token` (`src/simklauth.c`) |
| Trakt 401 | Wrong Client ID in the secret | Secret corrected by Kurt |
| "Unsupported audio signal" | Box set to Surround "Always" claims every format | Auto audio decodes to stereo there (`SaidaAudio*.kt`) |
| LegacyTube showed the previous title's subtitles | Add-on subtitle list was kept | `addons_legendas_esquecer()` (`src/addons.c`, `src/legacytube.c`) |
| Voice search lost spaces | Keyboard alphabet had no space | `src/legacytubeui.c`, `src/ajustes.c` |
| Games screen showed one link per add-on | "Where to watch" listed each add-on's catalog entry (deduplicated by title) and OK opened that event's page, which asked only that add-on | Every entry of the game asks its add-on's `/stream/`; all links listed by add-on order, deduplicated by URL, 60 max (`src/jogos.c`, `src/jogosui.c`, `src/app.c`) |
| Dead sports links tried for long | Failover retried sources that returned HTTP errors | Skip refused sources (`src/streams.c`) |
| Pictorium template "incomplete or too large" | `|` was not an allowed character | `src/ajustes.c` |
| Every beta needed an uninstall | CI never used a fixed debug key | Fixed key + fingerprint check (`build.gradle.kts`, `build-apk.yml`) |
| Icons blank (player, episodes, sources, watched check) until restart (TCL, 2.0.9.32) | Upload pump wedged (log: `bomb=8.0(0 tex)` every report, `fila-tex=8`, cache frozen). Most likely cause (URL not in the log): strip upload compared the item path with a 512-byte copy; a full-screen art path of 512+ bytes looped reserve/abort every frame, no other art uploaded, 8 items stuck in flight, so no new texture got a slot. UI icons also queued like posters | `uplPath` full size, no re-pick after abort; `gfx_icone` uses `tex_obter_icone_ui` (icon priority, evicted last) (`src/tex_cache.c`, `src/gfx.c`) |
| Google sign-in "Error 400: invalid_request" (2.0.9.35) | Batch 3 asked `drive.file` and `youtube` in one device-flow request; Google refuses that pair | Two separate sign-ins: Drive only `drive.file`, new "YouTube account" row only `youtube` (`src/legadrive.c`, `src/ytconta*.c`, `src/ajustes.c`) |
| Live TV guide empty for ~12 min on first open (TCL, 2.0.9.35), loader at ~90% CPU | Linear searches per channel in the add-on catalog path (`sCanalPorId` over every accepted channel per meta, `sCatDe`/`sGrupoInfo` over groups, `sCotaCompleta` recounting all channels per add, `livecat_secao` over 3000 cached names); pages kept downloading after the 30000 cap; nothing shown until every source finished | Hash indexes + incremental quota (`src/guia.c`, `src/livecat.c`), stop paging when nothing more can enter, IPTV lists published first. Bench: 30-70 s -> 0.4-0.8 s on a desktop, 847 -> 306 page requests |
| Games: "N add-ons" under the teams overlapped the "See N links" button | Fixed y for meta and a button anchored to the bottom | Hero laid out top-down (`heroLayout`): meta always above the buttons (`src/jogosui.c`) |
| Games: clock pill covered "400 games across N add-ons" | Header text ran to the right edge | Status ends before the clock (`xRelogio`), subtitle shortens or drops (`src/jogosui.c`) |
| Games: league showed "English Championship Category: FOOTBALL Status: L" | The whole `League:` line was kept, cut at 64 bytes | `jogos_liga_limpar` / `jogos_status` strip `Category:`/`Status:` (any case/order, cut values) and turn status into a chip (`src/jogos_texto.c`, tests in `tests/jogos.c`) |
| Games: first "Live now" card cut at the left | Content x was 56 px left of the other screens (under the rail) and the row clip was tight | `ajustes_conteudo_x()` and a wider clip (`src/jogosui.c`) |
| Games: "PenguPlay 4K" twice in Best links | Links were merged only by identical URL (signed URLs differ) | Also merged when same add-on + same name + same first line + same quality; count and auto-jump order use the merged list (`jogos_links_ordem`) |
| Live TV add-ons asked for movie/series subtitles | Subtitle request ignored the `types`/`idPrefixes` the manifest declares for `subtitles` | `aceitaLegenda` (`src/addons.c`) |

## 5. Test devices and results

| Device | Details | Address | Status |
|---|---|---|---|
| TCL TV | Android/Google TV, main test device | 192.168.5.248:5555 (home Wi-Fi) | 2.0.9.32 installed 2026-12-12. LegaSync worked: settings, poster template and the 4 M3U playlists (re-added on the Poco) arrived. |
| Globe Streamwatch Xtreme SEI-120G | Android 8.0, 32-bit, 1 GB RAM, Mali-450, 720p, ~690 MB free | 192.168.254.171:5555 (Globe Wi-Fi) | 2.0.9.27: ran fine (peak ~265 MB, no kills); LegacyTube only ~15 fps. 2.0.9.32 installed 2026-12-12, testing. |
| Poco X7 Pro | Phone, arm64 | — | 2.0.9.32 installed 2026-12-12 after removing 2.0.9.27 (which deleted its playlists; they were never in the account). |

Checks for 2.0.9.32: sign-ins (Trakt, Simkl, Discord), Google Drive link, M3U playlists syncing between devices, Pictorium template, pause screensaver choice, source names on "Fight for My Way" PH, voice search spaces, font import, LegacyTube subtitles.

## 6. Staying aligned with iqui27 and Namer03

Status on 2026-12-12:

- iqui27 `master` (last commit 2026-12-06): fully merged in `kurt/main`.
- Namer03 v2.0.9 and `master`: fully merged.
- Not yet merged: Namer03 `release/2.0.9` has 2 commits from `fix/android-streamfit-startup` ("Android autoplay: startup windows no longer drop a good source"). Take them in the next build.
- **iqui27 2.1 is expected the weekend of 2026-12-12/13** (iqui27 on Discord: "I'm expecting to release this weekend. No more delays."). It is the branch `integracao/2.1`: about 4,200 commits and 4,800 files ahead of us, mostly performance work. Namer's 2.0.9 is not in it. About 229 files we changed also changed there (settings, translations, sync, sign-ins, streams, player, Live TV).

Check the state any time:

```sh
git fetch upstream; git fetch namer03 --tags
gh release list -R iqui27/nuvio-native-legacy -L 3
gh release list -R Namer03/NuvioLN-prebuilds -L 3
git rev-list --count kurt/main..upstream/master        # 0 = all of iqui27 master is in
git rev-list --count kurt/main..upstream/integracao/2.1
git log --oneline kurt/main..namer03/release/2.0.9     # Namer fixes we don't have
```

How to take a new release:

1. Wait for the actual release tag; don't merge a moving branch.
2. Give Namer03 a few days. If Namer merges 2.1 into their release, merge Namer's version (the iqui27/Namer conflicts are then already solved). Otherwise merge iqui27's tag ourselves.
3. Merge on a new branch (`merge/2.1`), never straight on `kurt/main`. Update `master` the same way (`git merge <tag>`).
4. Re-check every feature in section 3 against the new code. Where 2.1 already does something (for example its own sports hub with ESPN data), prefer theirs and keep only what we add.
5. Translations: run `python -I tools/idiomas.py --sincronizar`, then `python -I tools/idiomas.py`.
6. One beta build, test on all three devices, then merge into `kurt/main`.

## 7. Working rules

- Kurt decides: say what will be done and ask before doing it.
- Batch all fixes, then one build and one test round.
- No AI or Claude attribution lines in commits or PRs.
- New UI text must be translated in all 29 language files.

## 8. Pending

**Batch 3** (branch `feat/batch3`, compile check on GitHub, not built as a beta yet; built only on Kurt's go):
Namer's `fix/android-streamfit-startup`; Sync now; Live TV diagnostics wait for channels; Google redirect links unwrapped; texture upload loop that froze icons; subtitles only from add-ons that declare them; paused screensaver = Showcase/Clock/Dim only; "Addon + selos" source text (default, badges under the text); Games: every link per add-on, auto-jump to the next link, makeover; LegacyTube makeover (video page, Up next, autoplay); LegacyMusic own screen/player, auto radio, lyrics (LRCLIB); feed country per app; YouTube account via the Google sign-in.
Mockups approved by Kurt: https://claude.ai/artifact/E7NedKVCRBeDwcJtcxLYDb

Before testing the YouTube account: in Google Cloud (project of the Drive client) enable YouTube Data API v3, add the `youtube` scope to the consent screen, and set the publishing status to "In production" (in "Testing" Google drops the sign-in every 7 days).

**Batch 4** (branch `feat/batch4-jogos`, not built yet): Games "Apple TV" makeover and the five TV bugs above, responsive for phones/tablets.

Then:
- Merge iqui27 2.1 when released (section 6).
- Optional filter for add-ons that return Korean links for PH titles.
