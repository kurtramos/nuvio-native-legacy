package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class TvHomeGamesTest {
    private val now = 1798266600_000L   // 2026-12-26T06:30Z

    private fun event(id: String, state: String, date: String, home: String, away: String, homeId: String) = """
        {"id":"$id","date":"$date","name":"$away at $home","competitions":[{"date":"$date",
         "status":{"type":{"state":"$state","shortDetail":"Q4 2:31"}},
         "competitors":[
          {"homeAway":"home","score":"108","team":{"id":"$homeId","abbreviation":"H","shortDisplayName":"$home","color":"fdb927","logo":"https://a.espncdn.com/h.png"}},
          {"homeAway":"away","score":"116","team":{"id":"7","abbreviation":"A","shortDisplayName":"$away","color":"0e2240","logo":"https://a.espncdn.com/a.png"}}]}]}"""

    private val games = TvHomeGames.parse("""{"events":[
        ${event("1", "post", "2026-12-26T01:00Z", "Celtics", "Heat", "2")},
        ${event("2", "pre", "2026-12-26T09:00Z", "Lakers", "76ers", "13")},
        ${event("3", "in", "2026-12-26T05:00Z", "Suns", "Kings", "21")},
        ${event("4", "in", "2026-12-26T05:30Z", "Warriors", "Nuggets", "9")},
        ${event("5", "pre", "2026-12-28T09:00Z", "Bulls", "Bucks", "4")},
        ${event("bad id/..", "in", "2026-12-26T05:30Z", "X", "Y", "1")}]}""", "basketball", "nba", "NBA", now)

    @Test
    fun onlyLiveAndSoon() {
        assertEquals(listOf("2", "3", "4"), games.map { it.id })
        val g = games.last()
        assertEquals("Warriors", g.home); assertEquals("108", g.homeScore)
        assertEquals("Nuggets", g.away); assertEquals("Q4 2:31", g.clock)
    }

    @Test
    fun followedTeamComesFirstAmongLiveGames() =
        assertEquals(listOf("4", "3", "2"), TvHomeGames.order(games, setOf("nba:9"), now).map { it.id })

    @Test
    fun raceWithoutTwoSidesKeepsItsName() {
        val f1 = TvHomeGames.parse("""{"events":[{"id":"60","name":"Abu Dhabi Grand Prix","date":"2026-12-26T06:00Z",
            "competitions":[{"status":{"type":{"state":"in","shortDetail":"Lap 3"}},"competitors":[{},{},{}]}]}]}""",
            "racing", "f1", "Formula 1", now)
        assertEquals("Abu Dhabi Grand Prix", f1.single().home); assertEquals("", f1.single().away)
    }

    @Test
    fun savedGamesComeBackEqual() =
        assertEquals(games, TvHomeGames.read(org.json.JSONArray(TvHomeGames.write(games).toString())))

    @Test
    fun quietLeagueIsReadLess() {
        assertEquals(now, TvHomeGames.nextRead(games, now))
        assertEquals(now + 3 * 3600_000L, TvHomeGames.nextRead(emptyList(), now))
        assertEquals(games[0].start, TvHomeGames.nextRead(games.take(1), now))
    }

    @Test
    fun oneAddressPerUsaDay() {
        val a = TvHomeGames.addresses("basketball", "nba", now)
        assertEquals(2, a.size)
        assertTrue(a[0].contains("dates=20261225&") && a[1].contains("dates=20261226&"))
        assertEquals(1, TvHomeGames.addresses("basketball", "nba", now + 6 * 3600_000L).size)
    }
}
