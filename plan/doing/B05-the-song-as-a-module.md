# B05 The song as a module of single instruments

**Goal:** `badapple.mod`, 4 channels, 1 to 2 MB at most, that sounds like the song and stays in step with it for 219.5 s. Paul: "use the experience of making efficient and good sounding mods".

**What we know** (the Gravity song, 2026-12-30; scripts in `../still-beta-b01/build/modtest/ig`: `instruments5.py`, `common.py`, `unmix.py`, `see.py`, `p5.py`, `tonecmp.py`, `clicks.py`, `holes.py`, `pl/onset.py`)
- By instrument, not by slices: slices score better and sound worse (Paul's ear).
- Find where an instrument plays alone and cut it there. Drums repeat to the sample: medians over equal bars give clean hits.
- Judge by NOTES: original and module side by side in half tones for every part. The first try at Gravity lost a whole tune while its band levels looked good. What is left after a layer is taken off is music until proven otherwise.
- Quiet is as wrong as a wrong note; no reverb cut off; no clicks (`clicks.py`): start samples at zero, pitch slides or Axy in place of a new note or Cxx.
- Every hit within 1 ms of its row in the demo's own player, no drift.
- Chords in one sample; two voices on alternating channels let a tail ring; the drum inside the bass sample frees a channel.

**The voice** is new: it is no instrument. The backing repeats, so it can be taken off, and what is left is cut in phrases, 8 bits, at the rate that it needs. Phrases that are sung again are one sample. 31 samples and the 128 KB a sample are ProTracker's limits; the player is ours, so if they are in the way, say what it would take.

**Acceptance**
- The module, its script, and a listening file with the original for comparison: `~/.cache/badapple/module.m4a`, `original.m4a`. Rendered by the demo's own player.
- Tables: notes, onsets, clicks, size by instrument.
- In the player no effect that is not tested; the player's changes with a test.
- Paul's ear decides.
