package space.nuvio.nativelegacy

import android.app.job.JobInfo
import android.app.job.JobParameters
import android.app.job.JobScheduler
import android.app.job.JobService
import android.content.ComponentName
import android.content.ContentUris
import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.Canvas
import android.media.tv.TvContract.Programs.COLUMN_EPISODE_TITLE
import android.net.Uri
import android.os.Build
import android.util.Log
import androidx.core.content.contentValuesOf
import androidx.tvprovider.media.tv.Channel
import androidx.tvprovider.media.tv.PreviewProgram
import androidx.tvprovider.media.tv.TvContractCompat
import androidx.tvprovider.media.tv.TvContractCompat.PreviewProgramColumns.COLUMN_DURATION_MILLIS
import androidx.tvprovider.media.tv.TvContractCompat.PreviewProgramColumns.COLUMN_LAST_PLAYBACK_POSITION_MILLIS
import androidx.tvprovider.media.tv.WatchNextProgram
import org.json.JSONArray
import org.json.JSONObject
import java.util.concurrent.Executors

internal fun tvHomeEpisodeColumn(episode: Int, title: String): Pair<String, String?> =
    COLUMN_EPISODE_TITLE to title.takeIf { episode > 0 && it.isNotEmpty() }

internal inline fun tvHomePlaybackColumns(isNext: Boolean, durationMs: Int, positionMs: () -> Int):
    Array<Pair<String, Int?>> {
    val hasProgress = !isNext && durationMs > 0
    return arrayOf(
        COLUMN_LAST_PLAYBACK_POSITION_MILLIS to if (hasProgress) positionMs() else null,
        COLUMN_DURATION_MILLIS to durationMs.takeIf { hasProgress }
    )
}

/** The pictures of songs and videos: only from where YouTube keeps them. The launcher loads them itself. */
internal fun tvHomeImage(value: String): String {
    val host = Regex("https://([a-z0-9.-]+)/[^\\s]*").matchEntire(value)?.groupValues?.get(1) ?: return ""
    return if (host == "i.ytimg.com" || host.endsWith(".ytimg.com") || host.endsWith(".googleusercontent.com") || host.endsWith(".ggpht.com")) value else ""
}

internal object TvHome {
    private const val JOB = 2121
    private val MORE = listOf("radio", "music", "tube")       // src/tvhomemais.c
    private val KINDS = listOf("fav", "recent") + MORE
    const val JOB_LIVE = 2122
    private val executor = Executors.newSingleThreadExecutor()
    private val titles = Executors.newSingleThreadExecutor()   // neither do the title designs
    private val failed = java.util.Collections.synchronizedMap(HashMap<String, Long>())   // when each picture last did not come
    private val games = Executors.newSingleThreadExecutor()   // the network never delays Continue watching
    private val watch = TvContractCompat.WatchNextPrograms.CONTENT_URI
    private val preview = TvContractCompat.PreviewPrograms.CONTENT_URI
    private val channels = TvContractCompat.Channels.CONTENT_URI

    fun supported(context: Context): Boolean = try {
        Build.VERSION.SDK_INT >= 26 &&
            context.packageManager.hasSystemFeature(PackageManager.FEATURE_LEANBACK) &&
            context.packageManager.resolveContentProvider(TvContractCompat.AUTHORITY, 0) != null
    } catch (_: Exception) { false }

    // Public image CDNs only: custom poster providers may put API keys in paths.
    private fun artwork(value: String): String {
        val uri = Uri.parse(value)
        val host = uri.host ?: return ""
        return if (uri.scheme == "https" && uri.userInfo == null && uri.query == null && uri.fragment == null &&
            host in setOf(
                "image.tmdb.org",
                "images.metahub.space",
                "live.metahub.space",
                "images.cinemeta.space",
                "assets.fanart.tv",
                "artworks.thetvdb.com"
            )
        ) value else ""
    }

    fun publish(context: Context, json: String) {
        if (!supported(context)) return
        val app = context.applicationContext
        executor.execute {
            try {
                val snapshot = JSONObject(json)
                val clean = JSONArray()
                val source = snapshot.getJSONArray("items")
                for (i in 0 until source.length()) {
                    val item = source.getJSONObject(i)
                    if (!item.getString("id").matches(Regex("tt[0-9]{2,10}"))) continue
                    if (item.getString("type") !in setOf("movie", "series")) continue
                    item.put("poster", artwork(item.optString("poster")))
                    item.put("backdrop", artwork(item.optString("backdrop")))
                    item.put("logo", artwork(item.optString("logo")))
                    if (item.getString("poster").isEmpty() && item.getString("backdrop").isEmpty()) continue
                    clean.put(item)
                }
                snapshot.put("items", clean)
                val prefs = app.getSharedPreferences("tv-home", 0)
                channelArt(app, snapshot, prefs.getString("snapshot", null)?.let {
                    try { JSONObject(it) } catch (_: Exception) { null }
                })
                keepProfiles(snapshot, prefs.getString("snapshot", null)?.let {
                    try { JSONObject(it) } catch (_: Exception) { null }
                })
                prefs.edit().putString("snapshot", snapshot.toString()).commit()
                sync(app, snapshot)
                val scheduler = app.getSystemService(JobScheduler::class.java)
                if (snapshot.optInt("profile") > 0 || (snapshot.optJSONObject("profiles")?.length() ?: 0) > 0) {
                    scheduler.schedule(JobInfo.Builder(JOB, ComponentName(app, TvHomeJob::class.java))
                        .setPeriodic(6 * 60 * 60 * 1000L).build())
                } else scheduler.cancel(JOB)
                // Scores with the app closed: 15 minutes is the shortest Android allows.
                if ((snapshot.optJSONObject("sports")?.optJSONArray("leagues")?.length() ?: 0) > 0) {
                    if (scheduler.getPendingJob(JOB_LIVE) == null)
                        scheduler.schedule(JobInfo.Builder(JOB_LIVE, ComponentName(app, TvHomeJob::class.java))
                            .setPeriodic(15 * 60 * 1000L).setRequiredNetworkType(JobInfo.NETWORK_TYPE_ANY).build())
                } else scheduler.cancel(JOB_LIVE)
                val sports = snapshot.optJSONObject("sports")?.toString().orEmpty()
                val age = System.currentTimeMillis() - prefs.getLong("liveAt", 0)
                if (sports != prefs.getString("sportsWas", null) || age !in 0..15 * 60_000L) {
                    prefs.edit().putString("sportsWas", sports).commit()
                    refreshLive(app) {}
                }
            } catch (e: Exception) { Log.w("nuvio", "[tvhome] ${e.javaClass.simpleName}") }   // denied provider: never break playback
        }
    }

    /**
     * Ticked profiles (Settings > This TV): what each one had when it was last open stays here, so the
     * rows can show them all. Without a ticked list nothing of another profile is kept.
     */
    private fun keepProfiles(snapshot: JSONObject, before: JSONObject?) {
        val shown = snapshot.optJSONArray("shown") ?: return
        val old = before?.optJSONObject("profiles") ?: JSONObject()
        val profile = snapshot.optInt("profile")
        val kept = JSONObject()
        for (i in 0 until shown.length()) {
            val id = shown.getJSONObject(i).getInt("id")
            val was = old.optJSONObject(id.toString())
            if (id != profile) { if (was != null) kept.put(id.toString(), was); continue }
            val mine = JSONArray()
            val items = snapshot.getJSONArray("items")
            for (n in 0 until items.length()) items.getJSONObject(n).let { if (!it.optBoolean("popular")) mine.put(it) }
            val own = JSONObject().put("items", mine)
            for (kind in KINDS)   // guide not loaded yet: its channels stay
                (snapshot.optJSONArray(kind) ?: was?.optJSONArray(kind))?.let { own.put(kind, it) }
            kept.put(id.toString(), own)
        }
        snapshot.put("profiles", kept)
    }

    /** One profile's part of the rows; `name` is written under each title when not empty. */
    private class Part(val profile: Int, val name: String, val data: JSONObject)

    private fun parts(snapshot: JSONObject): List<Part> {
        val shown = snapshot.optJSONArray("shown") ?: return listOf(Part(snapshot.getInt("profile"), "", snapshot))
        val kept = snapshot.optJSONObject("profiles") ?: JSONObject()
        return (0 until shown.length()).mapNotNull { i ->
            val p = shown.getJSONObject(i)
            kept.optJSONObject(p.getInt("id").toString())?.let { Part(p.getInt("id"), p.optString("name"), it) }
        }
    }

    private fun objects(list: JSONArray?): List<JSONObject> =
        if (list == null) emptyList() else (0 until list.length()).map { list.getJSONObject(it) }

    fun refresh(context: Context, finished: () -> Unit) {
        executor.execute {
            try {
                val json = context.getSharedPreferences("tv-home", 0).getString("snapshot", null)
                if (supported(context) && json != null) sync(context, JSONObject(json))
            } catch (_: Exception) { /* Retry on the next scheduled run or app refresh. */ }
            finally { finished() }
        }
    }

    private fun existing(context: Context, uri: Uri): MutableMap<String, Long> {
        val rows = mutableMapOf<String, Long>()
        context.contentResolver.query(uri, arrayOf("_id", "internal_provider_id", "package_name"), null, null, null)?.use { cursor ->
            while (cursor.moveToNext()) if (cursor.getString(2) == context.packageName)
                rows[cursor.getString(1) ?: ""] = cursor.getLong(0)
        }
        return rows
    }

    private fun sync(context: Context, snapshot: JSONObject) {
        if (!supported(context)) return
        val resolver = context.contentResolver
        val profile = snapshot.getInt("profile")
        val parts = parts(snapshot)
        // Several profiles: the newest first, whoever watched it. Home titles come after.
        val items = (if (snapshot.has("shown"))
                parts.flatMap { p -> objects(p.data.optJSONArray("items")).map { p to it } }
                    .sortedByDescending { it.second.optLong("watched") }
            else objects(snapshot.getJSONArray("items")).filter { !it.optBoolean("popular") }.map { parts[0] to it }) +
            objects(snapshot.getJSONArray("items")).filter { it.optBoolean("popular") }.map { Part(profile, "", snapshot) to it }
        val oldWatch = existing(context, watch)
        val oldPreview = existing(context, preview).filterKeys { !it.startsWith("live/") }.toMutableMap()   // syncLive's
        val oldChannels = existing(context, channels)
        val keep = snapshot.optBoolean("keepPopular")
        if (profile <= 0 && parts.none { it.profile > 0 }) {
            for (id in oldWatch.values) resolver.delete(ContentUris.withAppendedId(watch, id), null, null)
            for ((key, id) in oldPreview) if (!keep || !(key.startsWith("popular/") || key.startsWith("fav/") || key.startsWith("radio/")))
                resolver.delete(ContentUris.withAppendedId(preview, id), null, null)
            return
        }
        val names = snapshot.optJSONObject("rows") ?: JSONObject()
        val channelId = row(context, oldChannels, "nuvio", names) ?: return
        // In this order: launchers that list an app's rows use the order they were made.
        row(context, oldChannels, "live", names)
        val popularId = row(context, oldChannels, "popular", names) ?: return
        for (kind in KINDS) {
            val list = parts.flatMap { p -> objects(p.data.optJSONArray(kind)).map { p to it } }
            val more = kind in MORE
            if (more && list.isEmpty() && oldChannels[kind] == null) continue   // never an empty row nobody asked for
            val id = row(context, oldChannels, kind, names) ?: return
            for ((n, entry) in list.withIndex()) {
                val (part, c) = entry
                val art = c.optString("art")
                val image = if (more) tvHomeImage(c.optString("image")) else ""
                if (art.isEmpty() && image.isEmpty()) continue
                val key = "$kind/${part.profile}/${c.getString("id")}"
                upsert(context, preview, oldPreview.remove(key), PreviewProgram.Builder().setChannelId(id)
                    .setInternalProviderId(key).setTitle(c.getString("title")).setWeight(list.size - n)
                    .setDescription(listOf(part.name, c.optString("sub")).filter { it.isNotEmpty() }.joinToString(" · "))
                    .setType(when (kind) {
                        "music" -> TvContractCompat.PreviewProgramColumns.TYPE_TRACK
                        "tube" -> TvContractCompat.PreviewProgramColumns.TYPE_CLIP
                        else -> TvContractCompat.PreviewProgramColumns.TYPE_CHANNEL
                    }).setLive(!more || kind == "radio")
                    .setPosterArtUri(if (image.isNotEmpty()) Uri.parse(image) else TvHomeArt.uri(context, art))
                    .setPosterArtAspectRatio(if (kind == "music" && image.isNotEmpty()) TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_1_1
                        else TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_16_9)
                    .setIntentUri(link(context, "nuvio-legacy://${if (more) "tile" else "channel"}/${c.getString("id")}?tvprofile=${part.profile}"))
                    .build().toContentValues())
            }
        }
        val wanted = mutableListOf<Triple<String, String, String>>()   // title designs still to draw
        val used = mutableSetOf<String>()
        for ((i, entry) in items.withIndex()) {
            val (part, item) = entry
            val popular = item.optBoolean("popular")
            val key = if (popular) "popular/${item.getString("id")}" else "${part.profile}/${item.getString("id")}"
            val under = if (part.name.isEmpty()) "" else
                listOf(part.name, item.optString("left")).filter { it.isNotEmpty() }.joinToString(" · ")
            val season = item.getInt("season")
            val episode = item.getInt("episode")
            val path = if (popular) "nuvio-legacy://meta/${item.getString("type")}/${item.getString("id")}"
                else "nuvio-legacy://play/${item.getString("type")}/${item.getString("id")}" +
                (if (episode > 0 && season > 0) "/$season/$episode" else "") + "?tvprofile=${part.profile}"
            val open = link(context, path)
            val isNext = item.getBoolean("next")
            val durationMs = item.optInt("duration")
            val watchProgram = WatchNextProgram.Builder()
                .setInternalProviderId(key).setTitle(item.getString("title")).setDescription(under)
                .setType(if (episode > 0) TvContractCompat.PreviewProgramColumns.TYPE_TV_EPISODE else TvContractCompat.PreviewProgramColumns.TYPE_MOVIE)
                .setIntentUri(open)
                .setWatchNextType(if (isNext) TvContractCompat.WatchNextPrograms.WATCH_NEXT_TYPE_NEXT
                    else TvContractCompat.WatchNextPrograms.WATCH_NEXT_TYPE_CONTINUE)
                .setLastEngagementTimeUtcMillis(item.getLong("watched"))
            val previewProgram = PreviewProgram.Builder().setChannelId(if (popular) popularId else channelId)
                .setInternalProviderId(key).setTitle(item.getString("title")).setDescription(under).setWeight(items.size - i)
                .setType(if (episode > 0) TvContractCompat.PreviewProgramColumns.TYPE_TV_EPISODE
                    else if (popular && item.getString("type") == "series") TvContractCompat.PreviewProgramColumns.TYPE_TV_SERIES
                    else TvContractCompat.PreviewProgramColumns.TYPE_MOVIE)
                .setIntentUri(open)
            if (episode > 0) {
                watchProgram.setSeasonNumber(season).setEpisodeNumber(episode)
                previewProgram.setSeasonNumber(season).setEpisodeNumber(episode)
            }
            val poster = artwork(item.optString("poster"))
            val backdrop = artwork(item.optString("backdrop"))
            if (backdrop.isNotEmpty()) {
                // With the title design once it is drawn; the plain picture until then, or without one.
                var bdUri = Uri.parse(backdrop)
                val logo = artwork(item.optString("logo"))
                if (logo.isNotEmpty()) {
                    val name = TvHomeArt.titleName(item.getString("id"), backdrop, logo)
                    used += name
                    if (java.io.File(TvHomeArt.folder(context), name).length() > 0) bdUri = TvHomeArt.uri(context, name)
                    else wanted += Triple(item.getString("id"), backdrop, logo)
                }
                watchProgram.setPosterArtUri(bdUri)
                    .setPosterArtAspectRatio(TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_16_9)
                    .setThumbnailUri(bdUri)
                previewProgram.setPosterArtUri(bdUri)
                    .setPosterArtAspectRatio(TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_16_9)
                    .setThumbnailUri(bdUri)
            } else if (poster.isNotEmpty()) {
                val pUri = Uri.parse(poster)
                watchProgram.setPosterArtUri(pUri)
                    .setPosterArtAspectRatio(TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_2_3)
                previewProgram.setPosterArtUri(pUri)
                    .setPosterArtAspectRatio(TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_2_3)
            }
            // The provider updates only supplied columns on the existing profile/title row.
            val episodeColumn = tvHomeEpisodeColumn(episode, item.optString("episodeTitle"))
            val playbackColumns = tvHomePlaybackColumns(isNext, durationMs) { item.getInt("position") }
            val watchValues = watchProgram.build().toContentValues().apply {
                putAll(contentValuesOf(episodeColumn, *playbackColumns))
            }
            val previewValues = previewProgram.build().toContentValues().apply {
                putAll(contentValuesOf(episodeColumn))
            }
            if (!popular) upsert(context, watch, oldWatch.remove(key), watchValues)
            upsert(context, preview, oldPreview.remove(key), previewValues)
        }
        for (id in oldWatch.values) resolver.delete(ContentUris.withAppendedId(watch, id), null, null)
        // An unticked profile is open, or "Who's watching?": the Home titles stay as they were.
        if (profile <= 0 && keep) oldPreview.keys.removeAll { it.startsWith("popular/") }
        for (id in oldPreview.values) resolver.delete(ContentUris.withAppendedId(preview, id), null, null)
        if (!(profile <= 0 && keep)) TvHomeArt.prune(context, "cw-", used)
        draw(context, wanted)
        TvHomeArt.prune(context, "ch-", KINDS.flatMap { kind ->
            parts.flatMap { p -> objects(p.data.optJSONArray(kind)).map { it.optString("art") } }
        }.toSet())
        // Counts only, never titles: tells "we did not send" from "the launcher does not show".
        Log.i("nuvio", "[tvhome] sent=${items.size} profiles=${parts.size} watchNext=${existing(context, watch).size} row=${existing(context, preview).size}")
    }

    /** Draws the missing title designs away from the rows, then shows them all at once. */
    private fun draw(context: Context, wanted: List<Triple<String, String, String>>) {
        val now = android.os.SystemClock.elapsedRealtime()
        val list = wanted.distinct().filter { (id, back, logo) ->
            failed[TvHomeArt.titleName(id, back, logo)]?.let { now - it > 30 * 60_000L } ?: true
        }
        if (list.isEmpty()) return
        titles.execute {
            var made = 0
            for ((id, back, logo) in list) {
                val name = TvHomeArt.titleName(id, back, logo)
                if (java.io.File(TvHomeArt.folder(context), name).length() > 0) continue
                val done = try { TvHomeArt.title(context, id, back, logo) } catch (_: Throwable) { null }   // a weak box may lack memory
                if (done != null) made++ else failed[name] = android.os.SystemClock.elapsedRealtime()
            }
            Log.i("nuvio", "[tvhome] title designs=$made of ${list.size}")
            if (made > 0) refresh(context) {}
        }
    }

    private fun link(context: Context, path: String): Uri =
        Uri.parse(Intent(context, NuvioActivity::class.java).setAction(Intent.ACTION_VIEW).setData(Uri.parse(path))
            .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK or Intent.FLAG_ACTIVITY_CLEAR_TOP).toUri(Intent.URI_INTENT_SCHEME))

    /** The row `key` on the TV home screen: made once, renamed with the language, logo redone with each version. */
    private fun row(context: Context, old: Map<String, Long>, key: String, names: JSONObject): Long? {
        val name = names.optString(key).ifEmpty { context.applicationInfo.loadLabel(context.packageManager).toString() }
        val prefs = context.getSharedPreferences("tv-home", 0)
        old[key]?.let {
            context.contentResolver.update(ContentUris.withAppendedId(channels, it),
                contentValuesOf(TvContractCompat.Channels.COLUMN_DISPLAY_NAME to name), null, null)
        }
        val id = old[key] ?: context.contentResolver.insert(channels,
            Channel.Builder().setType(TvContractCompat.Channels.TYPE_PREVIEW)
                .setDisplayName(name).setInternalProviderId(key)
                .setAppLinkIntentUri(Uri.parse(Intent(context, NuvioActivity::class.java)
                    .setAction(Intent.ACTION_MAIN).toUri(Intent.URI_INTENT_SCHEME)))
                .build().toContentValues())?.let(ContentUris::parseId) ?: return null
        val version = context.packageManager.getPackageInfo(context.packageName, 0).lastUpdateTime
        if (old[key] == null || prefs.getLong("logo-$key", 0) != version) {
            val drawable = context.packageManager.getApplicationIcon(context.packageName)
            val bitmap = Bitmap.createBitmap(128, 128, Bitmap.Config.ARGB_8888)
            drawable.setBounds(0, 0, 128, 128)
            drawable.draw(Canvas(bitmap))
            try { androidx.tvprovider.media.tv.ChannelLogoUtils.storeChannelLogo(context, id, bitmap) }
            finally { bitmap.recycle() }
            prefs.edit().putLong("logo-$key", version).commit()
        }
        val asked = if (key == "nuvio") "requested" else "requested-$key"
        if (old[key] == null || !prefs.getBoolean(asked, false)) {
            // Persist before asking: retries and restarts cannot spam the launcher.
            if (prefs.edit().putBoolean(asked, true).commit())
                TvContractCompat.requestChannelBrowsable(context, id)
        }
        return id
    }

    /** Channel cards are drawn here; the logo's own address stays out of the saved snapshot. */
    private fun channelArt(context: Context, snapshot: JSONObject, before: JSONObject?) {
        val picker = snapshot.optBoolean("keepPopular")   // "Who's watching?": the rows stay as they were
        if (picker && before != null) for (key in arrayOf("sports", "rows")) if (key == "rows" || !snapshot.has(key))
            before.optJSONObject(key)?.let { snapshot.put(key, it) }
        val same = before != null && (picker || before.optInt("guideOf") == snapshot.optInt("profile"))
        snapshot.put("guideOf", if (picker) before?.optInt("guideOf") ?: 0 else snapshot.optInt("profile"))
        for (kind in KINDS) {
            val list = snapshot.optJSONArray(kind)
            if (list == null) {   // the guide was not loaded: this profile's channels stay
                if (same) before!!.optJSONArray(kind)?.let { snapshot.put(kind, it) }
                continue
            }
            for (i in 0 until list.length()) {
                val c = list.getJSONObject(i)
                if (tvHomeImage(c.optString("image")).isEmpty())
                    c.put("art", TvHomeArt.channel(context, c.getString("id").replace('/', '-').replace(':', '-'), c.getString("title"), c.optString("logo")) ?: "")
                c.remove("logo")
            }
        }
    }

    /** The score of the followed leagues, read here so it also moves with the app closed. */
    private fun syncLive(context: Context, snapshot: JSONObject) {
        val resolver = context.contentResolver
        val old = existing(context, preview).filterKeys { it.startsWith("live/") }.toMutableMap()
        val sports = snapshot.optJSONObject("sports")
        val leagues = sports?.optJSONArray("leagues") ?: JSONArray()
        val prefs = context.getSharedPreferences("tv-home", 0)
        if (sports == null) {
            for (id in old.values) resolver.delete(ContentUris.withAppendedId(preview, id), null, null)
            return
        }
        val now = System.currentTimeMillis()
        val teams = (sports.optJSONArray("teams") ?: JSONArray()).let { a ->
            (0 until a.length()).map { a.getJSONObject(it).optString("key") }.toSet()
        }
        val cache = try { JSONObject(prefs.getString("live", "{}")!!) } catch (_: Exception) { JSONObject() }
        val kept = JSONObject()
        val games = mutableListOf<TvHomeGame>()
        for (i in 0 until leagues.length()) {
            val l = leagues.getJSONObject(i)
            val sport = l.getString("sport"); val league = l.getString("league"); val name = l.getString("name")
            val key = "$sport/$league"
            var saved = cache.optJSONObject(key)
            if (saved == null || now >= saved.optLong("next") || saved.optLong("at") > now) {
                val found = try {   // every day must answer: half an answer would hide games
                    TvHomeGames.addresses(sport, league, now).flatMap {
                        TvHomeGames.parse(TvHomeArt.download(it, 6_000_000)!!.toString(Charsets.UTF_8), sport, league, name, now)
                    }
                } catch (_: Exception) { null }
                if (found != null) saved = JSONObject().put("at", now).put("next", TvHomeGames.nextRead(found, now))
                    .put("games", TvHomeGames.write(found))
            }
            if (saved == null) continue
            kept.put(key, saved)
            // An hour without an answer: an old score is worse than none.
            if (now - saved.optLong("at") < 3600_000L || saved.optLong("next") > now)
                games += TvHomeGames.read(saved.optJSONArray("games"))
        }
        prefs.edit().putString("live", kept.toString()).putLong("liveAt", now).commit()
        val list = TvHomeGames.order(games, teams, now)
        val hide = sports.optBoolean("hideScore")
        val word = sports.optString("live", "LIVE")
        val rowId = row(context, existing(context, channels), "live", snapshot.optJSONObject("rows") ?: JSONObject()) ?: return
        val clock = android.text.format.DateFormat.getTimeFormat(context)
        val used = mutableSetOf<String>()
        list.forEachIndexed { i, g ->
            val time = clock.format(java.util.Date(g.start))
            val art = TvHomeArt.game(context, g, hide, word, time) ?: return@forEachIndexed
            used += art
            val key = "live/${g.league}/${g.id}"
            val score = if (hide || g.homeScore.isEmpty() || g.awayScore.isEmpty()) "" else "${g.homeScore} – ${g.awayScore}"
            upsert(context, preview, old.remove(key), PreviewProgram.Builder().setChannelId(rowId)
                .setInternalProviderId(key).setTitle(if (g.away.isEmpty()) g.home else "${g.home} vs ${g.away}")
                .setDescription((if (g.live) listOf(g.leagueName, word, score, g.clock) else listOf(g.leagueName, time))
                    .filter { it.isNotEmpty() }.joinToString(" · "))
                .setWeight(list.size - i).setLive(g.live)
                .setType(TvContractCompat.PreviewProgramColumns.TYPE_EVENT)
                .setPosterArtUri(TvHomeArt.uri(context, art))
                .setPosterArtAspectRatio(TvContractCompat.PreviewProgramColumns.ASPECT_RATIO_16_9)
                .setIntentUri(link(context, "nuvio-legacy://game/${g.sport}/${g.league}/${g.id}"))
                .build().toContentValues())
        }
        for (id in old.values) resolver.delete(ContentUris.withAppendedId(preview, id), null, null)
        TvHomeArt.prune(context, "live-", used)
        Log.i("nuvio", "[tvhome] games=${list.size} live=${list.count { it.live }} leagues=${leagues.length()}")
    }

    /** Leaving the app: the home screen comes next, so its scores should be of now. */
    fun leaving(context: Context) {
        val app = context.applicationContext
        val prefs = app.getSharedPreferences("tv-home", 0)
        if (System.currentTimeMillis() - prefs.getLong("liveAt", 0) in 0..60_000L) return
        if (prefs.getString("snapshot", null)?.contains("\"sports\"") == true) refreshLive(app) {}
    }

    fun refreshLive(context: Context, finished: () -> Unit) {
        games.execute {
            try {
                val json = context.getSharedPreferences("tv-home", 0).getString("snapshot", null)
                if (json != null && supported(context)) syncLive(context, JSONObject(json))
            } catch (e: Exception) { Log.w("nuvio", "[tvhome] ${e.javaClass.simpleName}") }
            finally { finished() }
        }
    }

    private fun upsert(context: Context, uri: Uri, id: Long?, values: ContentValues) {
        if (id == null) context.contentResolver.insert(uri, values)
        else context.contentResolver.update(ContentUris.withAppendedId(uri, id), values, null, null)
    }
}

class TvHomeJob : JobService() {
    override fun onStartJob(params: JobParameters): Boolean {
        if (params.jobId == TvHome.JOB_LIVE) TvHome.refreshLive(this) { jobFinished(params, false) }
        else TvHome.refresh(this) { jobFinished(params, false) }
        return true
    }
    override fun onStopJob(params: JobParameters): Boolean = true
}
