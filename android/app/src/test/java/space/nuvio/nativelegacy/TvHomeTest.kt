package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test

class TvHomeTest {
    @Test
    fun nextEpisodeClearsPreviousWatchAndPreviewDetails() {
        val finishedEpisode = tvHomeEpisodeColumn(2, "Previous episode")
        val watch = tvHomePlaybackColumns(isNext = false, durationMs = 600_000) { 599_000 }
            .toMap<String, Any?>().toMutableMap()
        watch += finishedEpisode
        val preview = mutableMapOf(finishedEpisode)
        assertEquals(599_000, watch["last_playback_position_millis"])
        assertEquals(600_000, watch["duration_millis"])
        assertEquals("Previous episode", preview["episode_title"])

        val nextEpisode = tvHomeEpisodeColumn(3, "")
        watch.putAll(tvHomePlaybackColumns(isNext = true, durationMs = 600_000) {
            error("Next must ignore the previous position")
        })
        watch += nextEpisode
        preview += nextEpisode
        assertEquals(
            mapOf("last_playback_position_millis" to null, "duration_millis" to null, "episode_title" to null),
            watch
        )
        assertEquals(mapOf("episode_title" to null), preview)
    }

    @Test
    fun titleDesignsAskTmdbForTheRightSizeAndStayInTheCard() {
        assertEquals("https://image.tmdb.org/t/p/w500/a.png", TvHomeArt.sized("https://image.tmdb.org/t/p/original/a.svg", "w500"))
        assertEquals("https://image.tmdb.org/t/p/w1280/b.jpg", TvHomeArt.sized("https://image.tmdb.org/t/p/w780/b.jpg", "w1280"))
        assertEquals("https://images.metahub.space/logo/medium/tt1/img", TvHomeArt.sized("https://images.metahub.space/logo/medium/tt1/img", "w500"))
        for ((w, h) in listOf(500 to 60, 500 to 500, 80 to 400)) {
            val b = TvHomeArt.titleBox(w, h)
            assertEquals(true, b[0] >= 0f && b[1] >= 0f && b[2] <= 960f * .56f && b[3] <= 540f)
            assertEquals(w.toFloat() / h, (b[2] - b[0]) / (b[3] - b[1]), .01f)
        }
        val name = TvHomeArt.titleName("tt123", "a", "b")
        assertEquals(true, Regex("cw-[a-z0-9]{1,24}-[a-z0-9]{1,8}\\.jpg").matches(name))
        assertEquals(false, name == TvHomeArt.titleName("tt123", "a", "c"))
        assertEquals(true, TvHomeArt.darkTitle(7100L, 0, 100))     // dark blue letters: white
        assertEquals(false, TvHomeArt.darkTitle(5300L, 15, 100))   // bright letters on a black disc: as they are
        assertEquals(false, TvHomeArt.darkTitle(11800L, 29, 100))
    }

    @Test
    fun continueWithoutDurationClearsBothPlaybackColumns() {
        val values = tvHomePlaybackColumns(isNext = false, durationMs = 0) {
            error("Position is inapplicable without duration")
        }
        assertEquals(mapOf("last_playback_position_millis" to null, "duration_millis" to null), values.toMap())
    }

    @Test fun picturesOnlyFromYouTube() {
        for (ok in listOf("https://i.ytimg.com/vi/abc/mqdefault.jpg?x=1", "https://lh3.googleusercontent.com/a=w544", "https://yt3.ggpht.com/b"))
            org.junit.Assert.assertEquals(ok, tvHomeImage(ok))
        for (bad in listOf("", "http://i.ytimg.com/a", "https://ytimg.com.evil.net/a", "https://evil.net/i.ytimg.com/a", "https://me@i.ytimg.com/a", "https://192.168.1.2/cover?key=1"))
            org.junit.Assert.assertEquals("", tvHomeImage(bad))
    }
}
