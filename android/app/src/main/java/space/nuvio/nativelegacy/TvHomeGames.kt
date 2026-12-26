package space.nuvio.nativelegacy

import org.json.JSONArray
import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.TimeZone

internal data class TvHomeGame(
    val id: String, val sport: String, val league: String, val leagueName: String,
    val start: Long, val live: Boolean, val clock: String,
    val home: String, val away: String, val homeShort: String, val awayShort: String,
    val homeId: String, val awayId: String, val homeScore: String, val awayScore: String,
    val homeLogo: String, val awayLogo: String, val homeColor: String, val awayColor: String,
    val leagueLogo: String = ""
)

/**
 * "Live now in sports" on the TV home screen: the followed leagues' scoreboards from the
 * same address Legacy Arena reads. No Android classes here, so it is tested on a computer.
 */
internal object TvHomeGames {
    const val AHEAD_MS = 12 * 3600_000L       // games that start later than this wait
    const val MAX = 15
    private const val SLOW_MS = 3 * 3600_000L // a league with nothing on is read again after this

    /** One address per USA day, two at most: the evening's games there are tomorrow's in Asia.
     *  ESPN refuses a range of days (HTTP 400, 26/12/2026). */
    fun addresses(sport: String, league: String, now: Long): List<String> {
        val day = SimpleDateFormat("yyyyMMdd", Locale.US).apply { timeZone = TimeZone.getTimeZone("America/New_York") }
        return listOf(day.format(Date(now - 6 * 3600_000L)), day.format(Date(now + AHEAD_MS))).distinct()
            .map { "https://site.web.api.espn.com/apis/site/v2/sports/$sport/$league/scoreboard?dates=$it&limit=60" }
    }

    private fun time(value: String): Long {
        for (pattern in arrayOf("yyyy-MM-dd'T'HH:mm'Z'", "yyyy-MM-dd'T'HH:mm:ss'Z'")) try {
            val f = SimpleDateFormat(pattern, Locale.US)
            f.timeZone = TimeZone.getTimeZone("UTC"); f.isLenient = false
            return f.parse(value)?.time ?: continue
        } catch (_: Exception) {}
        return 0
    }

    private fun state(o: JSONObject?): JSONObject? = o?.optJSONObject("status")?.optJSONObject("type")
    private fun JSONObject.objects(key: String): List<JSONObject> {
        val a = optJSONArray(key) ?: JSONArray()
        return (0 until a.length()).mapNotNull { a.optJSONObject(it) }
    }

    /** Live games and those that start within AHEAD_MS; finished ones never. */
    fun parse(json: String, sport: String, league: String, leagueName: String, now: Long): List<TvHomeGame> {
        val out = mutableListOf<TvHomeGame>()
        // The cards are dark: the version drawn for a dark background, when the league has one.
        val root = JSONObject(json)
        val logos = root.objects("leagues").firstOrNull()?.objects("logos").orEmpty()
        val mark = (logos.firstOrNull { it.optJSONArray("rel")?.toString()?.contains("\"dark\"") == true } ?: logos.firstOrNull())
            ?.optString("href").orEmpty()
        for (event in root.objects("events")) {
            val parts = event.objects("competitions")
            val part = parts.firstOrNull { state(it)?.optString("state") == "in" } ?: parts.firstOrNull()
            val type = state(part) ?: state(event) ?: continue
            val live = type.optString("state") == "in"
            val start = time(part?.optString("date").orEmpty().ifEmpty { event.optString("date") })
            if (!live && (type.optString("state") != "pre" || start < now - 3600_000L || start > now + AHEAD_MS)) continue
            val id = event.optString("id")
            if (!id.matches(Regex("[A-Za-z0-9_-]{1,23}"))) continue
            val sides = part?.objects("competitors").orEmpty()
            fun side(where: String, index: Int) =
                sides.firstOrNull { it.optString("homeAway") == where } ?: sides.getOrNull(index)
            val two = sides.size == 2
            val h = if (two) side("home", 0) else null
            val a = if (two) side("away", 1) else null
            fun team(o: JSONObject?) = o?.optJSONObject("team") ?: o?.optJSONObject("athlete")
            fun label(o: JSONObject?) = team(o)?.let { t ->
                t.optString("shortDisplayName").ifEmpty { t.optString("shortName") }.ifEmpty { t.optString("displayName") }
            }.orEmpty()
            val home = label(h).ifEmpty { event.optString("name") }
            if (home.isEmpty()) continue
            out += TvHomeGame(id, sport, league, leagueName, start, live, if (live) type.optString("shortDetail") else "",
                home, label(a), team(h)?.optString("abbreviation").orEmpty(), team(a)?.optString("abbreviation").orEmpty(),
                team(h)?.optString("id").orEmpty(), team(a)?.optString("id").orEmpty(),
                h?.optString("score").orEmpty(), a?.optString("score").orEmpty(),
                team(h)?.optString("logo").orEmpty(), team(a)?.optString("logo").orEmpty(),
                team(h)?.optString("color").orEmpty(), team(a)?.optString("color").orEmpty(), mark)
        }
        return out
    }

    fun write(games: List<TvHomeGame>): JSONArray = JSONArray().apply {
        for (g in games) put(JSONArray(listOf(g.id, g.sport, g.league, g.leagueName, g.start, g.live, g.clock, g.home, g.away,
            g.homeShort, g.awayShort, g.homeId, g.awayId, g.homeScore, g.awayScore, g.homeLogo, g.awayLogo, g.homeColor, g.awayColor, g.leagueLogo)))
    }
    fun read(saved: JSONArray?): List<TvHomeGame> = (0 until (saved?.length() ?: 0)).map { n ->
        val a = saved!!.getJSONArray(n)
        fun s(i: Int) = a.optString(i)
        TvHomeGame(s(0), s(1), s(2), s(3), a.getLong(4), a.getBoolean(5), s(6), s(7), s(8), s(9), s(10),
            s(11), s(12), s(13), s(14), s(15), s(16), s(17), s(18), s(19))
    }

    /** When this league is worth reading again: now while something is on, else near the next start. */
    fun nextRead(games: List<TvHomeGame>, now: Long): Long {
        if (games.any { it.live || it.start <= now }) return now
        val next = games.minOfOrNull { it.start } ?: return now + SLOW_MS
        return minOf(next, now + SLOW_MS)
    }

    fun follows(g: TvHomeGame, teams: Set<String>): Boolean =
        "${g.league}:${g.homeId}" in teams || "${g.league}:${g.awayId}" in teams

    /** Live first, a followed team first inside each half, then by start. */
    fun order(games: List<TvHomeGame>, teams: Set<String>, now: Long): List<TvHomeGame> =
        games.filter { it.live || it.start in (now - 3600_000L)..(now + AHEAD_MS) }
            .distinctBy { it.league + it.id }
            .sortedWith(compareBy({ !it.live }, { !follows(it, teams) }, { it.start })).take(MAX)
}
