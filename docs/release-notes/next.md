<!-- since: v2.0.9.104 -->
## LegacyTube
- Videos play on their page, with Up next, comments and details beside them
- Full screen is a choice, and Down on the remote goes back to the page
- Read comments and their replies while the video plays
## LegacyMusic
- Music add-ons: your own sources, asked before YouTube Music
- My server shows the whole library, not only the newest albums
- Tape deck and Hardware player styles, Audio pipeline
- Lyric styles Rise and glow and Word lift, lyric translation
- AIFF, ALAC and MKA files; Repeat separate from Autoplay
- Now playing island on other tabs; the remote's Pause and Stop keys
## Legacy Arena
- Match centre: links, plays, box score, statistics, info and highlights
- My Arena follows your teams and favourite leagues
- Standings by conference; search by team or league
- Watch plays the best link by itself
## Live TV
- Free channels from iptv-org
- Multiview: 2 to 4 live channels at once
- Recordings: record now or schedule from the guide
## Also new
- Type from phone: 4-digit code, nuvio.local, or a paired phone
- Other versions of Nuvio: install or open them from Settings
- Filipino and Korean; 2-minute seek step; guide chapter "Legacy+"
## Fixed
- Play starts after about 1.5 seconds, without waiting for every add-on
- LegacyTube videos that stopped after a minute or never started
- The on-screen keyboard has a space bar
- Touch screens held sideways: music search works, bigger player buttons
- First letters, lyrics and typed text no longer turn into other words
- Signing out no longer deletes synced lists or freezes the app
- The screen no longer freezes after a system dialog
- TV Guide loads with many add-ons
- Logos in your language, then English

![Match centre](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/arena-match-centre.png)

---

# Nuvio Legacy+ {{VER}}: the details

This release adds a lot at once, so each part below says what it does, where to find it and what it can't do yet. Features marked **Android** are only in the Android build.

> **Update every device you use with the same account before you sign out on any of them.** Version 2.0.9.104 can delete the synced lists of all your devices when you sign out and in again. This version no longer does, but a device still on the old one can.

## LegacyTube (Android)

**The video plays on its own page.** OK on a video opens its page and the video starts there, in a box. Up next, Comments and Details are tabs beside it (below it on an upright phone, where the video stays at the top while they scroll).
- OK or a tap on the box opens full screen. Down on the remote goes back to the page; on touch, swipe up or press **Videos and comments**. The video keeps playing.
- Pick another video and the current one plays on until the new one is ready.
- When you leave the page, the video goes on in a small window in the corner. To change that: Settings › Playback › LegacyTube › When leaving a video. If it was set to Stop, this update changes it to Mini player once.
- Comments are read only: up to 100 for each video, with up to 10 replies each. Emoji are left out.
- Quality, captions, speed and Open channel are in the buttons under the video, or under "…" when there is no room.

**Search on touch screens** held sideways is always within reach, and the tabs can be dragged.

## Legacy Arena

![My Arena](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/arena-my-arena.png)

**Match centre.** Open a game and press **Match centre** (ESPN leagues). Tabs:
- **Links:** every add-on link, grouped by quality, with a PLAYING badge on the one on screen and a signal meter. The playing link is recognised even after the add-on refreshes its address.
- **Plays:** play-by-play, with a switch to show scoring plays only.
- **Box score:** players and team totals.
- **Statistics.**
- **Info:** win probability by quarter, last 5 games, season series, injuries, standings, venue, TV and officials.
- **Highlights:** ESPN clips. A clip plays and the game comes back after it. "More highlights on LegacyTube" searches there.

The left column shows the teams, score, quarter table and last play. While a link plays, the "Now playing" card shows the link number, add-on, resolution, measured frames per second and dropped frames.

**My Arena** now follows what you chose: followed teams first, then favourite leagues, then the rest. The main card shows win probability, quarter scores, the last play, top scorers and a Highlights button; a finished game says Ended. **Coming up for your teams** reads each followed team's own schedule. **Highlights now** is a row of today's ESPN clips; OK plays one. OK on a live score pins that game to the main card. When ESPN has no live game, the live box lists the add-ons' live games instead.

**Standings** show each conference in seed order with headers, and W / L / PCT / GB for NBA-style leagues (soccer keeps GP / W-D-L / GD / PTS). **Hide scores** also hides standings, form and season series.

**Search:** the magnifier beside the settings gear filters Schedule and Live by team or league. On phones, Coming up cards open the game and have their own bell.

**Links:** **Watch** plays the best link by itself once links arrive (any key cancels). Auto-jump follows the order on screen. Links that belong to another game ("Next | Team A vs Team B") go to the bottom. Links this TV can't decode smoothly are skipped. The Pause key works on every tab, and Back from a Guide opened in the Arena returns to the Arena.

## LegacyMusic (Android)

**Music add-ons** (Settings › Playback › LegacyMusic › Music add-ons). Add your own music sources by link. They are a separate list, not the add-ons for movies and series.
- Your add-ons are asked first, in your order. YouTube Music comes last and plays what they don't have.
- Search shows one group for each add-on. **Play from** in Now playing changes the source of one song, and the song keeps its place.
- For each add-on: check it, turn it on or off, choose the quality, move it, remove it. Up to 12.
- The list goes to your other devices through LegaSync. A link can hold a personal key, so screens show only the server's name.
- The list starts empty, and the app recommends none. Add-ons with encrypted streams or a sign-in of their own can't be used.

**My server** (Navidrome and other Subsonic servers) now loads the whole library, up to 6,000 songs, and sorts it by album. Before, it showed only the 16 newest albums.

![Tape deck](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/studio-tape-deck.png)

![Hardware mode](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/studio-hardware.png)

**Player styles** (Now playing › ⋯ › Player style, or Settings › LegacyMusic):
- **Tape deck:** two reels whose tape follows the song's progress, the cover in the hub, big lyrics.
- **Hardware:** a cassette deck, reel-to-reel, turntable or boombox with working keys, VU meters and a display with the quality badge. Choosing Hardware again switches the machine. Optional **mechanical sounds** (off by default) with their own volume.

**Audio pipeline** (⋯ › Audio pipeline) shows the path from Source to Decoder to Processing to Output, with a fidelity score.

![Audio pipeline](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/studio-pipeline.png)

**Lyrics:** new styles **Rise and glow** and **Word lift** next to Classic, and **lyric translation** to the app language, with a switch to show the translation first.

**Playback:** Repeat is now separate from Autoplay. The ⋯ menu opens with the Equalizer first.

**Hi-Res library:** AIFF/AIFF-C (16, 24 and 32-bit), ALAC in .m4a and FLAC/Opus in .mka now play and show in the Library, with the real bit depth and sample rate on the badge (a 24-bit ALAC file used to show 16-bit). Files are kept even when Android doesn't know their length. 24-bit ALAC is played as 16-bit.

![Library](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/studio-library.png)

**Music on other tabs:** while music plays and you browse elsewhere, the cover, title, Pause/Play and Stop stay in view: beside the clock on TV and sideways screens, in a bar at the bottom on an upright phone or tablet. The remote's Stop key stops the music from any tab.

## Live TV

**Free channels from iptv-org** (Settings › Live TV › Free channels (iptv-org), also in Settings › Legacy+). Tick up to 6 lists: your country (first), International, a category or a language, then Confirm. Each list becomes a normal M3U account named "iptv-org · …" and loads like any other playlist, with its own guide when the list has one. Untick to remove it. Big lists are marked; the guide keeps only what fits its channel limit.

![iptv-org lists](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/iptvorg.png)

**Multiview (Android).** Watch 2 to 4 live streams at once. In the TV Guide, hold OK on a channel › Add to multiview; in the Arena links panel, hold OK on a link. One tile has the sound (accent border); OK gives the sound to the focused tile; hold OK or Menu for Full screen, Change channel, Remove, Add channel and Exit. The number of tiles depends on this TV's video decoders and memory (many TVs allow 2); the app says why when it can't add one. Xtream and M3U channels and Arena links can be added directly; add-on and Stalker channels only while they are playing. DRM channels don't play in tiles.

**Recordings (Android).** Record the channel you are watching (Record button in the channel controls, or the remote's REC key), or hold OK on a programme in the TV Guide to record now or schedule it. Recordings stop at the programme's end plus a margin (Settings › Live TV: margin 0–10 min, space limit 2–20 GB). **Settings › Live TV › Recordings** lists what is recording, scheduled and recorded; Watch plays a recording with seek, Delete asks twice. Scheduled recordings run only while the app is open (also in the background). Left/Right with the controls hidden jump 30 s within the provider's time window, and "Back 30 s" is a new button. Recordings stay on this device and are removed if the app is uninstalled.

## Type from phone

**Quick code** is the new default: the phone opens `nuvio.local:8090` (or the TV's address shown on the card) and types a 4-digit code that changes each time the card opens; 5 wrong codes close it. The **one-time link** (random address, 5 minutes) is still there. A phone with Nuvio Legacy+ that is paired through **Send to TV** gets a **Type on TV** button and types straight into the open field. Settings › This TV › Type on your phone: mode (Quick code / One-time link / Off), paired phones, port. Nothing typed is saved or logged. Some Android phone browsers can't open `.local` names; use the address on the card there.

## Other versions of Nuvio (Android)

Settings › About and help › Other versions of Nuvio shows the original Nuvio Legacy and Namer's prebuild: the version you have, the newest one and what changed. You can install, update or open them from there. They are separate apps with their own sign-in and settings, and they never send you a notice.

## Languages

**Filipino** and **Korean** are now app languages (33 in all). Korean uses the TV's own Korean font when it has one, else a small font built into the app.

## Settings, guide and What's new

- **2-minute** seek step (Settings › Playback › Seek and rewind › Seek step).
- Clearer Settings previews for the new features.
- **User guide** chapter 13 "Legacy+": what this edition adds, each entry opening its setting. New installs see it from the 2.0 tour.
- **What's new:** the 2.0.9 card, then the 2.0.9 Legacy+ card with the main additions of this release.

![User guide](https://raw.githubusercontent.com/kurtramos/nuvio-native-legacy/{{SHA}}/docs/release-notes/next/guide-legacy.png)

## Fixes

**Playing**
- **Play** on a movie or episode starts about 1.5 seconds after the first links arrive. It used to wait for every add-on. To wait longer for better links: Settings › Playback › Wait for add-ons.
- **Back, then another film:** the next film, channel or video no longer waits for the one you just left (it could take a minute), and the first film no longer opens over it.
- **A channel, then the film again:** Play no longer starts the channel, and Sources lists the film's own links.
- **LegacyTube:** some videos stopped after about a minute, or never started, because YouTube refused the rest. They play to the end now. A short network drop no longer closes the video, also when it is live.
- **Leaving a LegacyTube video in the middle of a skip** goes to the chosen point and keeps playing. Pressing Home saves your place at once.
- **The remote's Menu key** opens the menu of the screen: in the LegacyTube player, on a video's page and in Multiview.
- **LegacyMusic:** the classic player's Stop key stops instead of pausing. The remote's Pause key works on every tab.

**Typing and text**
- **Space bar:** every field for free text has a wide one. It was missing or very small.
- **Words that changed by themselves:** the app translated short texts that were not its own. A J in a circle or on the keyboard showed GP, "amor" in a song could show "love", and typing "ter" could show "Tue". Subtitles and names had the same fault: a subtitle "Agora" could show "Now", a profile called Rosa could show Rose, and a playlist group called LOCAL showed VENUE. Names of profiles, friends, categories, lists, channels and teams now stay as they were written.
- **A letter typed on a paired phone** never lands in a password field. Jellyfin and Emby names and passwords take spaces, accents and every sign, and a user without a password can sign in.
- **Large text sizes:** what you type stays readable in the search and address fields.
- **Search in Legacy Arena** finds a team with or without its accents, and a space at the end no longer hides every result.
- **My server:** a space at the end of the address no longer breaks the sign-in.
- Five longer texts that always showed in Portuguese are translated.

**Phones, tablets and car screens held sideways**
- LegacyMusic search shows its results.
- The player buttons of LegacyMusic, Live TV and the corner player are the size of a finger. TV sizes did not change.
- The music controls no longer cover anything: tabs, recent searches, the Agenda, posters and names stay free.
- Titles are never translated: the film "Azul" no longer shows as "Blue". The same goes for songs, videos, playlists and collection folders.

**Account and sync**
- Signing out and in again could delete the synced lists on every device.
- Switching LegaSync off and then removing lists on one TV removed them everywhere.
- Signing out while a watched mark was being sent could freeze the app.
- Signing out now also unlinks Google Drive on that device. The copy in your Drive stays; link it again after you sign back in.
- When someone else signs in on the same device, the first person's lists, history, linked accounts and typed keys leave it.

**The rest**
- **Frozen screen after a system dialog:** a permission prompt or any system window could leave the app frozen, and stop Send to TV, until it was closed.
- **TV Guide** with many add-ons loads instead of waiting forever; add-on channels appear as each source finishes.
- **Collections** with many add-ons find their add-on.
- **Movie and show logos** prefer the app language, then English, else the title as text.
- **Android 8:** texts with an accent, "×" or "·" could be cut there, for example the second team of a game was missing.
- **Update pop-up:** the first letter of each heading was cut.
- **Legacy Arena:** finished games said "Finale" instead of Ended, one link said "1 links from 1 add-ons", and in Turkish its two numbers were swapped.

## Known limits

- LegacyTube, LegacyMusic Studio, Multiview, Recordings and Other versions of Nuvio are Android only.
- On some TVs the picture is black for a moment when a video changes size.
- A scheduled recording starts only while the app is open. Channels without a time window from the provider can't be paused.
- On some TVs a 24-bit file is decoded to 16-bit; the Audio pipeline shows when this happens.
- Screenshots of video (multiview, player) are not included: Android does not capture the video layer.
