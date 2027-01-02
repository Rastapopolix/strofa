<img src="docs/img/logo.svg" width="96" height="96" alt="">

# Strofa

A song or a track grown from your own phrases, for the M-VAVE FM-1. Play a tune, a bass line, chords or a beat; the other parts fit themselves to it.

**State: a test build.** "Strofa" is Italian for a verse.

## Try it

[rastapopolix.github.io/strofa](https://rastapopolix.github.io/strofa/) installs it on an FM-1 (Chrome or Edge) or plays it in the browser.

`make` builds `web/index.html`, one file: open it in a browser. The sound, the screen and the ideas come from the same C as the firmware's. (It needs clang with
wasm-ld, and python3.) `make test` and `node tests/panel.mjs` test it, `python3 tests/page.py` and `tests/words_page.py` try the page in a browser, and `node tests/look.mjs` prints what it
makes of known tunes.

## The idea

Five parts: drums, bass, pads, lead, counter. Play into one and ADD. GROW: 2, 4, 8 bars (phrase, answer, phrase, ending). Make B, C and D from A (contrast, lift,
breakdown), or play them. Chain them, or let a song shape do it.

- What you played is never written over. `song_t` holds phrases, seeds and settings only; every other note is worked out again by `bake()`. So undo is a copy of the
  song, and "use a suggestion" gives your phrase back.
- *Half a phrase* (`mine`, YOURS on ARP's second page): only its rhythm (`own_line`, `own_bass` and `own_pads` take it in place of theirs; it has no say in the key or the chords), or only its notes (`on_a_beat`).
- STRAY, one a part: 0 is what you played, note for note. (Drums: past 8, the last beat of the section is a fill.)
- Until something with pitch is played, only the drums sound.

**How it decides** (`src/compose.c`)

- *Key:* Krumhansl and Kessler's ratings, the last, first and lowest notes counting for more. Major or minor; the other scales by hand.
- *Scale:* `src/scales.h`, made by `tools/scales.py` from Tessera's 77: 40 with steps of their own (SCALE), 37 ways to tune the keys (TUNE). `scale_in()` works out each step's chord: with seven
  steps, thirds as ever; with 5, 6, 8 or 12, the scale's notes nearest a third and a fifth. `tune_in()` gives each key its pitch. *QNT* (`src/keys.c`): how the keys and MIDI notes meet the scale, as Tessera: OFF, SNAP, WHITE, ALL, CHRD, HARM; kept in `own_key` above its first bit. Songs are saved with their numbers, so only add at the end.
- *Chords:* one a bar, the best run of the scale's own over the whole section (Viterbi, two bars back so it doesn't swing between two). It weighs the notes in the bar, common
  moves, home at the start, a question half way, home at the end. B, C and D start away from home. Notes it made up count for .4 of played ones.
- *Answer:* the head of the phrase kept, its tail moved along the scale, turned over or reversed; it doesn't end on the keynote. *Ending:* the tail walks home.
- *Lift* is higher and busier, *contrast* is the second half first, turned over, with longer notes, *breakdown* is the notes on the half bars, held.
- *Counter:* a broken chord, an echo or a long note, in the lead's gaps; in a song it waits until a section comes round again.

**The bars** (`src/bars.c`, `src/bpage.c`): the smallest thing is a bar of a part, never a step. A bar has a *version* (`way`: the part written again from another seed, or this bar turned about by `vary_()`), and it can be
*bent* (`bend_()`: busier, wider, how it ends). A *locked* bar's notes are kept in the song, in a pool of blocks that bars alike share, and so are those you play over it or copy there. While something with a pitch is kept in a bar its chord
stays (`ch`), and the key with it. `bars_of()` puts a part together from all of that; with none of it a song is note for note what it was. Tag 4 in a saved song: older builds play the first version. While one bar is chosen the clock goes round
it alone (`zoom_`).

**RHYME** (`src/rhyme.c`): the lead's four phrases as the lines of a verse, a scheme a section (`g.rhyme`). It comes after `bars_of()`, on the notes as they will be heard: a line takes the last notes of the one it rhymes with, moved along
the scale to the chord of its bar, near where it was going. Never the first line if the phrase is yours, nor a bar that is locked or played over; if only the other can give way, it does. No chance in it, so locking a line that rhymes changes
nothing. Tag 7 in a saved song.

**The travelling phrase** (`src/travel.c`, the same file in Achuma: change it in both; `src/phrase.c` is Strofa's side): a phrase in or out by SysEx, checked value by value, one step of undo. Achuma's `docs/phrase/` carries it from firmware to
firmware. *Rhythm from words* uses the same messages: `web/words.js` splits a line into syllables and lays them on the beat, and it arrives as a phrase with YOURS at BEAT, in the page's engine or on an FM-1 (`web/travel.js`, the same file as
Achuma's).

**ANSWER** (`src/answer.c`), after Tessera's: play a phrase, pause, and a part answers. `think()` puts the call on the grid and writes each answer with the same `grow_unit()` that grows a
section, a little further from the call each time; the last one is an ending (in a loop, one more question). Over the beat the answer falls where the call did in the bar, and the two parts' own lines
rest meanwhile. The interrupt only plays what is due. SAVE + REC keeps call and answer as phrases.

**The progression** (`src/prog.c`, `src/round.c`; SEL's PROGRESSION page, song tag 11): up to eight chords of 1 to 8 bars, counted from PLAY, so a section is on other chords each round. `prog_in()` puts them over the chords Strofa found (kept in `found_`), and the song is written for the bar of the progression a round begins on. What is written is a block a section: the four that play, the next round's, and one to write in. `pr_frame()` (the main loop) writes the next round ahead, `pr_begin()` (the interrupt) puts it in place on the step. The FM-1 has about 10 KB to spare for more. Whoever plays without drawing calls `rounds()`.

**TIED** (`src/tie.c`; the pads' KNOB 4 on PART, song tag 9): `strike()` numbers each pad chord and lists its notes; every way out then looks for a voice of the chord before that can go on (`tie_here()`, `out_note()`, `ii_tie()`). Nothing is written differently.

**The long build** (`src/build.c`; PERFORM's eighth black key, GLO's BUILD page): 4 to 64 bars that run on their own. It only adds notes as they are played (`lb_more()`), so it needs no bake and changes nothing in the song; `lb_step()` counts it and makes the drop. Its four settings are the image's part 7.

**Feel** (`src/feel.c`; GLO's FEEL page): a note's timing is kept in the four bits its record had to spare, in sixteenths of a sixteenth, so it costs no memory: read it with `off_()`, set it with `off_to()`, and build notes with
`EV_()`. `bake()` gives the made-up notes three quarters of the lean yours have at that place in the bar. `strikes()` in `play.c` sends a step's early notes during the step before, and late ones wait in `lt_`. *GRID* (`yours()`) puts a part's own notes on eighths or beats: the phrase is kept as played, and the bake reads it moved; two free bits of the part's first byte in a saved song, which older builds pass over. What LIFE changes is worked out from
the round's number (`new_this()`), so nothing is kept and a song plays the same way every time. In a saved song the four knobs and the timing come after the 255 that ends it, where older builds stop reading.

**Where a note goes** (`caught()` in `src/play.c`): a take that is early or late as a whole has that taken off first (`all_late()`), a note nearly on an empty beat goes to it, and a first note struck just before
the bar is on the one. The timing that is kept is still from when it was struck, so FEEL (0 in a new song) brings it back. GRID stays from one take to the next. **PLACE** (`src/place.c`) moves what was played by hand, a note or
all of it: the one page where a note is chosen and not a bar. A bar played over by itself is moved in the pool.

**CLICK** (`own_click`, `tock_` in `src/play.c`): added after everything else in `mix()`, so it is in no part. The count-in is `count_`, steps still to go and one; `now_()` is below nought in it, and MIDI's Start waits for its end (`began_out`).

**MIDI SETUP** (`src/setup.c`), after Tessera MIDI's: a group of pages with no button, opened by the settings' first row. The drums' lanes are `ln_` in `src/midi.c` (tag 5 in the image); `port_ask` has the host change two devices' places;
`ii_oct` is Just Friends' and W/'s octave for each part, at the end of part 3 if any is set.

`src/move.c` sends the filters' movement (SWEEP, builds, RIDE, BREAK) to the gear: SWEEP CC on each MIDI part's channel, CROW SWEEP as -5 to 5 V. Both are off at first, and kept in the image's part 3.

**GEAR** (`src/gear_cc.c`, tag 6 in the image): with a gear chosen for a part that plays by MIDI, twelve of its knobs send that gear's CCs too. `gc_block()` compares them with what was last sent, in the sound's interrupt, so it
doesn't matter what changed them (with none chosen, the level alone, as CC 7; the drums' on each of their channels); one CC a block at most and 2 ms apart, so they never crowd out a note's end. A song opened or begun (`gc_quiet`), and undoing that (`song_no`), sends nothing. Gears are saved by number: only add at the end.

**Songs** (`src/save.c`): eight in one flash sector (`0xF9000`), written only while stopped, with a CRC. Only what was played and set is kept, 28 bits a note; a song takes about 200 bytes. Other
firmwares of the family use that sector too: what isn't Strofa's is replaced only after a yes. One copy, so a power cut while it writes can lose all eight: the install page backs them up.

**MIDI** (`src/midi.c`, after Achuma's), all in the sound's interrupt: a clock in drives the steps, six pulses each, and is always followed; notes in sound at once and wait in a queue for the screen's loop
to keep. Notes out go from `note()`, so whatever plays a part (the song, an answer, you) is sent. What came in by USB is not sent back there. `src/host.c` names the devices on a hub; it is the same file
in Achuma, Carpincho, Insular and Ferric.

**crow** (`src/crow.c`, after Achuma's): a part can play crow's outputs, Just Friends or W/ in place of the FM-1's sound; crow's inputs can be the clock, the key or a reset. Nothing is sent until a setting uses
it. **Faders** (`src/faders.c`, the same file in Achuma, Carpincho, Insular and Ferric: change it in all): `src/gear.h` lists what a fader can set. Those numbers are saved, so only add to the end.

**Sounds** (`src/sound.c`): thirteen engines, a sound of each for bass, pads, lead and counter (FM twice for pads and counter, so one of the thirteen is missing there), then six chip sounds a part; the pads have four more, on BANK (`src/bank.c`: Unari's bank of harmonics for two sides, kept in two waves that all the voices read, one harmonic of one side worked out again every 128 samples, so a chord costs twice what it does on WARM, a fifth more than on SILK); twelve drum kits: eight of sines and noise, two that are circuits, Tessera's 808 and 909 (`src/kits.c`; `src/kit808.h` and `src/kit909.h` are made by `tools/kits.py` from a checkout of Tessera), and the two chips'. A song
keeps a sound's number: only add at the end of a part's list. TONE, SHAPE and
ROOM are kept for each part. `dip_()` is how far the pads and the bass duck under the kick.

**Another key** (`src/transpose.c`, song tag 12): `key_to()` moves the played notes and the locked bars with the key, never more than six semitones from where they were played (`key_by`), and `base_()` in `compose.c` has everything made up move as far, so it is the same song in every key. `key_is()` (SAVE held) is the key alone.

**The drums by groups** (`src/groups.c`, `src/ways.c`, song tag 13): kick, snare, hats, percussion (`dg_()`). Each has a level (`dr_level()`, in `note()`), and `kit_now()` says who is heard at a step of a song: `kit_plan()` works it out from the chain for the way chosen on NEW, a block's own settings (`dr_own`, three bits a group) go over it, and the fill is heard whoever has the block. The fill and the turn are written over the beat in `drums_more()`. A song without the tag is on ALL: as it was. **MOVE** (`src/spot.c`, song tag 14): `spot_()` finds each section a place on the map near A's, and the patterns of a calmer and a busier spot near by; `energy_()` in `ways.c` says how far a block goes towards either. DENSITY can't do this: on the genres' maps all the hits are in by about 35.

**RIFF** (`src/riff.c`): `riff_()` makes each bar of a line (bass, lead, counter) again on HITS (Euclid, over 16 steps) and WALK (a Markov chain on the chord's notes and their neighbours). Its seed is the section's and the part's, not the bar's, so bars are alike, each on its chord. It comes after WAY and before
BUSY and REACH in `bars_of()`, and passes by bars that are locked or played over. TURN is a thirty-second, and a bar has no such place: `turns_()` strikes it half way through a bar's last step, and `strike()` shortens the note before it. By part, for the whole song; tag 10 in a song, only if it is used.

**An octave up or down** (OCT, KNOB 1 on a part's SOUND page; `g.oct`): `moved_()` shifts a note in `note()`, as it is struck, so for the FM-1's own sound and for MIDI, crow, Just Friends and W/ alike, yours, made up or played now. What is written stays:
locked bars, the chords, the bars' pictures. A voice keeps the note as written, by which it is let go. Just Friends' and W/'s own octaves (`ii_oct`) come on top. Kept in a song's part 8, only if a part is moved.

**The chips** (`src/chip.c`): NES and SID, by what they do and not cycle by cycle. NES: a pulse of 12.5, 25 or 50 percent (TONE picks another), a triangle of 32 stairs, loudness in fifteen steps, noise from a 15-bit shift
register. SID: a pulse whose width wanders, a saw, ring modulation and sync, through Strofa's own resonant filter. Some sounds go round an octave or a chord, a note each 1/60 s (SID 1/50 s): `index` in `SND` says which. Of the pads' `ARP_ALL` sounds
only one voice sounds at a time (`chip_gate()`). Its loops are `ST_LOOP`: they go in the FM-1's low fast memory (`.dsp_text`), since the audio arena has about 2 KB to spare. Put there, they may not call anything that stays in flash.

**PERFORM** (`src/perform.c`, `src/ppage.c`): the keys as buttons. Mutes, solos, the next section, loops, a fill, a break and a build that drops are a few bytes the main loop writes and `tick()` reads; none of them is in the song. While
REC is on, `pf_heard()` writes down each bar: its section, which bar of it, who was heard. `pf_keep()` makes runs of those bars the chain's blocks: `how` is `I_LIVE`, `play` who is heard, `span` which bars. Tag 5 in a saved song. The chain holds
32 blocks; an older build refuses a song with more than 16, or with a performance in it.

**LISTEN** (`src/listen.c`): the song goes with what is played over it. `hark()`, in the main loop, looks once a bar, three steps before the next. What it heard is `hk` (in `compose.c`), never in the song: `chords_found` hears it as it does a phrase of yours, or takes the bar's
chord from it, and `bars.c` gives the bars to one part (`taken_up`). `hk_keep()`, REC on its page, writes them as chosen chords and locked bars. Its four knobs are tag 6 in a saved song.

**The layers** (`src/perc.c`): three Euclidean lines of percussion. They are not baked into a section: each step asks them, counting from PLAY, so 5 or 7 steps run on across sections. Tag 3 in a song.

**The knobs** (`src/synth.c`): a filter, an envelope, two LFOs and sends for each part, then the echo, the reverb and the mix. One table, `KNOB_`, has each one's name, range and words, and the panel,
the faders and the page are made from it. A knob is kept as how far it is from the sound as it comes, so nought costs nothing and older songs sound as they did. `turn_()` works them out every 32
samples. In a saved song each knob that is turned takes two bytes after the settings. Their numbers, and their words' order, are saved: only add at the end.

**Songs and tracks.** A song shape (SHORT, FULL, SLOW) is verses and lifts whose chords come home. A track shape is for electronic music:

- *One loop of chords* (one, two or four bars) under every section, chosen to lead back into its own beginning. The tune asks again and doesn't end. The pads pump
  harder with the kick. LOOP on SEL's CHORDS page, or CHORDS on the web page, turns it on by itself.
- *Eight bars at a time, in layers:* BEATS (drums, for mixing in), GROOVE (bass), RIDE (pads, the filter opening), BREAK (no drums), BUILD (a snare roll and a riser, then
  a beat's silence), DROP (everything), OUT (back to the drums). `LAYER` and `moving()` in `src/play.c`.
- *LAYERS* adds one part at a time (80 bars), *CLUB* has two breaks and builds (112), *DROPS* gets to the drop soonest (80). Drums nobody has touched become techno, house, or drum
  and bass. The tempo stays yours.

## On the FM-1

`app/app.c` puts `src/` on Tessera's platform (pinned at 53e1035); `src/panel.c` is the buttons and knobs. Identity `FM-1_787`, USB bcdDevice `0x0B01`. GitHub builds the
package, puts the one from `main` on the install page and keeps the one built last, from any branch, on the branch `test-build`.

| Button | Its pages | With SAVE held |
|---|---|---|
| SEL | key and scale; the scales, in groups; chords; the tunings, in groups | the songs |
| ENV | the part's envelope | the part on, off |
| LFO | LFO 1; LFO 2 | |
| FX | sends; echo; reverb; mix | redo |
| SEQ | the section (length, tempo, swing); new (a section, song or track, by the white keys); the song's order; the lead's rhyme | |
| ARP | the part's bars; more for the part; PLACE; ANSWER; LISTEN; RIFF, for the drums FILLS | ANSWER on, off |
| EDIT | the sound; its filter (the drums: their map and the percussion layers first) | |
| GLO | PERFORM; the long build; feel; the pine | day or night |
| HOME | the song; held: the settings (`menu_`: MIDI SETUP, USB host, SWEEP CC, CROW SWEEP, CLICK, COUNT-IN, colours, day, knob acceleration, lights, screen off, battery, faders, ABOUT with LOAD) | |
| PLAY, REC | the section; ADD | the whole song; keep the answer |
| OCT-, OCT+ | octave; OCT+ held: help on the page or on what is touched | undo; the colours |

The same doors as Tessera's, Soft Wax's and Reel's (`GROUP` in `src/panel.c`). A button again is its group's next page, after the last the first; SELECT turns the same pages and stops at the ends, and on ARP's first two SAVE + SELECT picks the bar. HOME has the whole screen, as the song is the instrument; every other page is in Tessera's
grammar (`src/pages.c`): header, four dials, a picture of what they do, tabs. `src/boot.c` is the power-on, `src/mark.h` the maker's mark on ABOUT (made by `tools/mark.py` from `docs/img/mark.png` and `mark-day.png`). `src/look.c` has the colours, `src/help.c` the cards: a new page or knob needs its card, and `tests/ui.mjs` reads them all.

A part on Just Friends or W/ is held or plucked (`ii_how` in `src/crow.c`, NOTE on the GEAR page, the image's part 8): held voices get a level of 0 at the end, plucked ones nothing. `ar_mode` is all of W/'s, so beside a held part a plucked one gets a 50 ms gate.

SELECT a section, ALGORITHM a part, PRESETS its sound; KNOB 1 to 4: STRAY, LEVEL, KEEP, TEMPO.

For the whole firmware on a PC, put a checkout of [Tessera](https://github.com/Rastapopolix/tessera) at the pin in `tessera/`, then
`python3 tests/app_host.py tests/app_test.c build/app_test && build/app_test`, and the same with `save_test`. After adding a function, variable or macro to `src/`, run `python3 tools/names.py`.

## Credits

By Theo Dainis (Rastapopolix). Coded by Claude; designed with love and an obsessive attention to detail. The firmware stands on Tessera's FM-1 platform, which comes from Melodee (keremimo) and Felucca (Leo Kuroshita,
Hügelton Instruments). The drum map is from Mutable Instruments' Grids (Emilie Gillet). The 808 kit is Hügelton Instruments' and Kerem Kilic's, by way of Tessera; the 909 kit comes from Charles Vestal's 9W9 (fm1-x0x), which grew out of ER-99 by Matthew Cieplak. No connection with M-VAVE.

GPL-3.0-only: see `LICENSE`.

The CC numbers in `src/gear_cc.c` are from [midi.guide](https://midi.guide) by Pencil Research and contributors ([CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)), by way of Tessera's
`web/midi_guide.json`: twelve picked for each of six devices. Syntakt's DRIVE and Monomachine's CUT are Strofa's choice among several.
