# Arranger changes to the vendored engines

`ThirdParty/fasegroove{piano,drums,guitar}/Source` holds `Source/engine/*` and `Source/Guide*.h` of each plugin, at the commit in `ThirdParty/ENGINE_VERSIONS`, plus the Arranger's own changes listed here. The exact changes are in `ThirdParty/engine-patches/<plugin>.diff` (written by the script, do not edit them).

`scripts/sync-engines.py` keeps them in step with the plugin repos (siblings of this one):

- `scripts/sync-engines.py --check`: exit 1 when a plugin has engine changes not vendored yet, a conflict with the changes below, or a vendored file was edited without recording it.
- `scripts/sync-engines.py [plugin ...]`: three-way merge (last sync, Arranger, plugin HEAD) of every engine file; the changes below are kept. A plugin with a conflict is left as it is and its files are listed: port that change by hand, then `--record --synced <plugin>`. After applying, rebuild and run `ctest` (core MIDI, `scripts/verify-midi.py`) and the smoke test before committing: plugin changes can change the Arranger's MIDI.
- After changing a vendored file on purpose: describe it below, then `scripts/sync-engines.py --record <plugin>`.

## Piano (`sgk`)

- `GrooveSettings::separateBass`: the bass plays on its own track. `GrooveEngine::trackIndex` tracks bass notes apart (`numTracked` 384), so the bass never cuts or steals a piano note.
- `GrooveSettings::bassLineOverride`: a bass figure developed by the Arranger for a regenerated take; the renderer and the resolved grid (`cachedBassLineOverride`) use it, empty keeps the selected library line.
- `Comping.cpp` (the comping under a leading guitar, shared with the plugin): its `roundToInt` rounds a half away from zero (`std::lround`), as the Arranger's own copy did; the plugin rounds a half to even (as `juce::roundToInt`). Only the answers' velocities on an exact .5 differ; this keeps the Arranger's MIDI as it was.
- Until the plugin commit with `Comping.{h,cpp}` is the recorded one, the two files count as Arranger additions in `engine-patches/fasegroovepiano.diff`; after that commit, `scripts/sync-engines.py --record --synced piano` (the merge of a file added on both sides reports a conflict until then).
- `GuideVoice`: optional centred-output constructor argument, used only by the bass track (the plugin's callers keep the keyboard spread).
- Not vendored (only the plugin's processor and editor use them; `sameSettings` would not compile here): the piano-roll edited loop (`LoopNote`, `editedLoop`, `playsEditedLoop`, `carryEdits`), `stabBassLine`, `bassGate`, `bassFeelName`, `GrooveEngine::sameSettings`.
- Comments: `riffGenre`, the genre preset in `Generators.h`.
- Chord names follow the key signature (`spelledNote`, `chordName` takes the key). Altered V only when the scale's fifth is perfect. Chromatic numerals mark augmented chords. `pentatonicNotes` is an explicit five-note set per scale. Voicings are clamped to MIDI 0–127. `grooveFromNotes` is unused by the arranger and marked as such.
- `bestChord` also matches diminished, half-diminished, augmented and suspended chords.
- Progression names and chords: "Dorian Circle i - IV - VII - III" (Dorian's IV is major); "Funky Dominant I7 - IV7" plays explicit dominant sevenths (free chords 24, 29) instead of Mixolydian's IVmaj7.

## Drums (`fgd`)

- Jackin' house keeps a four-on-the-floor shuffle: `reinforceJackinHouse` after the dice, section variations and presets (main and drop); the swung "a" stays an accent in the humanizer; cowbell and tom from the first bar of the main part.
- Afro House and Latin House are separate genres: `grooveCategories` appends "Latin House" (category 13, own swing in `genreSwing`); the earlier Latin/clave grooves move to it, Afro House gets modern grooves appended at the end of `drumPatterns` (earlier pattern numbers stay; the random/user sentinels move, the Arranger remaps them when loading older projects). `makeRandomPattern` has a `latin` genre (son clave, cowbell, tumbao congas) and a modern afro house one (straight four with small kick pushes, offbeat open hat, syncopated tom/rim loop, understated or syncopated clap and light snare, no 12/8 bell).
- Clave (`makeRandomPattern`): Latin House plays the son clave 3-2 or 2-3 (chosen from the seed, so no extra dice draw); Afro House no longer sets the rim figure once labelled "3:2 son clave" (four strokes in its first bar, so not a clave). Its `accent.chance` draw is kept so the layers after it stay the same.
- Afro House (the Arranger's modern afro block): eight backbeats, three of them from the first kick (clap on all four with a soft snare, on 1 and 3 with a rim, the one accent every other bar); the plugin's older afro block gets the same three as its own variants.
- Not vendored (unused here): `generalMidiDrumName`, `makeRandomLane`, `defaultArrangement`.
- Genre 7 is named "Afro House" here (the Arranger's genre list and `Menus.cpp` use that name); the plugin keeps "Afro & Latin" for it, the name its LINK with Piano and Guitar knows. The grooves are the same, in the same order.

## Guitar (`fgg`)

- `GrooveSettings::stepsPerChord`: shared harmonic duration (8/16/32/64 steps per chord); the chord, its voicing, the push to the next chord and the loop length follow it. 16 is the plugin's one chord per bar.
- Scale table, `diatonicChord`, `codeChord`, `circleOfFifthsProgression` and `transitionScore` live in `ThirdParty/engine-theory/BandTheory.inl` (same text as lead). Chord types `mMaj7`, `dim7` and `dom7b9` are appended so minor-major sevenths, diminished sevenths and flat nines are not collapsed.
- Not vendored (unused here): `makeRandomLane`, `defaultArrangement`.

## All

- Shared with the plugins (no longer Arranger changes): seeded guide notes (piano, guitar), the piano's partial culling and Sub Sine voice (the Piano plugin does not list it), the drums' table sine.
- Shared with the plugins (upstream, not patches): the genre rows past the browsers (13 Latin House, 14 Techno, 15 Electro House in Piano, Guitar and Lead; 14 and 15 in Drums, where Latin House is a category). The Arranger picks them with `engineRow`; `engineGenre` still chooses the library presets and its own tables.

- Every file ends with an extra empty line.

## Lead (`fgl`)

- `LeadSettings::stepsPerChord`: shared harmonic duration (8/16/32/64 sixteenth steps). The current harmonic slot, anticipation and loop length follow it; standalone defaults to 16. All melodic phrase generation and the guide synth are vendored from Lead.
- The same shared `BandTheory.inl` and the appended `mMaj7`, `dim7` and `dom7b9` chord types as the guitar.
- A note out of range folds by octaves (it kept its pitch class) instead of being clamped to 36/108, which turned every high note into the same pitch outside the chord.
- A build-up plays at the section's level: `sectionVelocityScale(buildup)` is 1.0 (0.95) and the build-up gain a slight crescendo 0.97 to 1.03 (it ramped from 0.65), as in Piano, Guitar and Drums: a lift lowers the energy, never the level.
