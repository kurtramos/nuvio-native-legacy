package space.nuvio.nativelegacy

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class FocoSomTest {
    @Test fun aSongWithSoundTakesIt() = assertTrue(FocoSom.precisa(true, 1f, false, false))
    @Test fun aSilentTrailerDoesNot() = assertFalse(FocoSom.precisa(true, 0f, false, false))
    @Test fun aPausedSongDoesNot() = assertFalse(FocoSom.precisa(false, 1f, false, false))
    @Test fun keepPlayingLeavesItToThePlayer() = assertFalse(FocoSom.precisa(true, 1f, true, false))
    @Test fun notAskedTwice() = assertFalse(FocoSom.precisa(true, 1f, false, true))
}
