# User guide – Fase Groove Arranger

*🇮🇹 [Versione italiana](GUIDA.md)*

<p align="center"><img src="logo.svg" alt="Fase Groove Arranger" width="560"></p>

Fase Groove Arranger **writes MIDI** arrangements for soulful, deep, jackin’ house and the other
family genres: pick a key, chords and a groove, listen with the guide sounds, then
**export MIDI or audio to your DAW**, or use your own samples and VST3/AU instruments directly.

**Contents**

1. [Installation](#1-installation)
2. [Your first groove in 60 seconds](#2-your-first-groove-in-60-seconds)
3. [The interface, section by section](#3-the-interface-section-by-section)
4. [Exporting MIDI and audio to your DAW](#4-exporting-midi-and-audio-to-your-daw)
5. [Using instruments in real time](#5-using-instruments-in-real-time)
6. [Building a track: intro, break, drop](#6-building-a-track-intro-break-drop)
7. [Soulful and jackin’ house recipes](#7-soulful-and-jackin-house-recipes)
8. [FAQ and troubleshooting](#8-faq-and-troubleshooting)
9. [Listen to my music](#9-listen-to-my-music)

**Quick access:**

- [AI services and free APIs](#ai-services-models-and-free-apis)
- [Sampler and Studio](#studio-sampler-recording-and-media)
- [Mixer and sends](#mixer-groups-and-sends)
- [Automation](#pan-master-and-vst-parameters)
- [Bars and elapsed time](#bars-and-elapsed-time)
- [Export](#4-exporting-midi-and-audio-to-your-daw)
- [Saving and checking plugin presets](#saving-and-checking-plugin-presets)

This guide is current for **0.128.0**. Screenshots accompany the procedures; some use English control names. The app’s **?** icon opens the same manual with search, contents and enlargeable images.

**0.57.0** writes the lead melody per genre: its own rhythms, phrases with motif, answer and cadence, stepwise or repeated or leaping lines in the style's balance. **0.56.0** makes the band play together (in Latin the piano montuno leads and guitar and lead answer in its gaps; in Afro guitar and lead take turns by phrase), voices strings and guitar around the lead and the bass, adds DEVELOP (answers to your own theme), VST articulation profiles, a path bar on every plugin editor, AUTO/TRIM badges, a readable mixer and clickable sources in Bus & Send. **0.55.0** makes the Mix and Mastering Assistants process the sound, not only the levels: per-track EQ, compressors inserted where missing, reverb and delay sends, the kick sidechain, and on the master an EQ, a glue compressor and a lookahead limiter that reaches the LUFS target under the dBTP ceiling (every change selectable, A/B and one Undo). **0.53.0** adds front-edge clip trimming and reads the tempo saved in loops (ACID, Apple loops, file names). **0.52.0** let the Studio edit stems and loops on the timeline: trims, speed and gain follow on the clip. **0.51.0** gave buttons and knobs a 3D hardware look and stops knobs and faders from following the mouse wheel. **0.50.0** brought fluid clip dragging with SNAP on/off and finer grids, audio clips from dropped files with tempo and key detection, section Energy, and a Target duration that builds the song to the requested length.

**0.45.0** adds a short full-band stop before some drops, build-ups that rise into the drop, NEW FEEL that changes only timing and dynamics, and a clearer Mix/Mastering Assistant with measured-value cards.

**0.44.0** adds ASIO® support on Windows (choose **ASIO** in **Audio device / buffer**), redesigned EQ, compressor, reverb, delay and Bus & Send windows, and Vocal Chops patterns for jacking house. ASIO is a registered trademark of Steinberg Media Technologies GmbH.

**0.43.2** updates the piano roll: entering it selects **Select**, while scale highlighting, grid and other view options persist. Use **CURRENT NOTES** to hide active notes and read the reference track, even at overlapping positions. Playback continues; turn the button back on to edit notes. Scale highlighting follows section harmony and chord cells follow the timeline grid. See the [piano roll review](PIANO_ROLL_REVIEW.md).

**0.43.1** fixes harmony when regenerated clips cross different section progressions. Such clips are split at the harmonic change while keeping their loop period and phase; locks and other clips stay protected. Ruler chords follow the played phase, Lead avoids unintended micro-notes, electronic lane controls work consistently and guitar regeneration changes the primary phrase too. Short loops retain an audible source. An explicit Strings take created while the global style is Off survives Apply; Off remains the new-song default. Saved notes stay intact until you edit or regenerate. See the [new harmony check](HARMONY_RECHECK.md).

In **0.43.0**, all 15 genres use more varied, coherent harmonic phrases and arrangements. New full songs vary the section sequence; automatic intro/outro sections provide 16/32 bars with clean eight-bar DJ mixing windows. Lead replies and percussion entrances develop the track, with different lift choices for organic and electronic genres. Authored forms, local harmony and locks are preserved. The parametric EQ adds Frequency/Gain/Q rotary controls, editable values, actual-response filter icons, saved analyzer settings and consistent Undo/Redo. See the [arrangement review](ARRANGEMENT_REVIEW.md), [harmony review](HARMONY_REVIEW.md) and [EQ review](EQ_REVIEW.md).

Changing a section's length, order or presence moves the MIDI, automation and loop with that section. Independent section harmony is what the chord controls, vocal chops and MIDI key signature follow while it is enabled.

The new controls and compatibility notes are listed in the 0.32.0 improvement notes in the repository: audio regions/fades, section harmony, groove, EQ/sidechain/freeze, LUFS, MIDI expression and section-scoped AI.

---

## 1. Installation

This guide covers Fase Groove Arranger. Download your system's package from the [latest release](https://github.com/wsx79/fasegroovearranger/releases/latest).

### Windows installer (recommended)

Open **FaseGrooveArranger-Windows-Setup.exe**, choose English or Italian and follow the same setup wizard as the other Fase Groove apps. It installs the standalone app, guides, privacy/licence notices and Start menu shortcuts; the desktop shortcut is optional. Arranger includes the four Piano, Drums, Guitar and Lead engines, so no Fase Groove plugins or other DAW are required. Windows asks for administrator access for the setup only. Uninstall from Windows Settings; projects, exports and local preferences remain.

### Manual installation (all systems)

| System | Family package | Start |
|---|---|---|
| Windows 10/11 x64 | `FaseGrooveArranger-Windows.zip` | Extract and run `Standalone/Fase Groove Arranger.exe`. |
| macOS 11+, Intel + Apple Silicon | `FaseGrooveArranger-macOS.zip` | Extract, copy the app from Standalone to Applications and open it. |
| Linux | `FaseGrooveArranger-Linux.zip` | Extract and run `Standalone/Fase Groove Arranger`. Preserve executable permissions. |

Builds follow the family layout: one ZIP per platform and the Windows setup, without duplicate versioned archives. Guides, licences and source information are included; validation evidence is kept in a separate Actions artifact. From Actions, extract the artifact ZIP first, then the package inside. Windows setup is unsigned. macOS follows the family signing workflow: ad-hoc signing by default, Developer ID/notarisation when configured. System security prompts may therefore appear, as with the other apps.

### Updates, as in the Fase Groove family

**OPTIONS → SETTINGS → CHECK NOW** checks and downloads the matching package. Automatic checking/downloading is enabled initially; switch it off there to work offline. The family update card shows the downloaded version and release notes, with **INSTALL NOW / LATER / SKIP THIS VERSION**.

Save your project before **INSTALL NOW**. Installed Windows copies run the same setup silently and reopen afterward, preserving the installation folder and preferences. Writable portable copies replace this app in place and reopen; a failed replacement restores the previous files. In a protected folder, the download is shown so you can install it manually. The download is verified against the GitHub release asset's SHA-256 before installation. Nothing is installed without pressing INSTALL NOW; unsaved projects still use the application's normal close confirmation.

Downloads and staging remain in `Downloads/Fase Groove Arranger updates`, or Documents if Downloads is unavailable. Projects, samples, exports and autosaves are not replaced by upgrades. **0.7.0 and earlier:** install this release once manually; their DOWNLOAD button opens the release page. Later versions use the integrated installer/update workflow. On Linux, the network check/download uses system `curl`.

**First launch:** click the **speaker icon** at the top right, then **Audio device / buffer**. Choose your output and buffer. Audio input is enabled from these settings or when you choose to record it in Studio; it is not opened automatically at startup. On macOS, allow microphone access if you want to record an input.

**Windows, ASIO®:** in **Audio device / buffer** choose **ASIO** as the device type to use your audio interface's ASIO driver for low latency. Windows Audio (WASAPI) and DirectSound remain available. ASIO is a registered trademark of Steinberg Media Technologies GmbH.

<p align="center"><img src="images/asio-compatible-logo-bw.png" alt="ASIO Compatible" width="120"></p>

> Start with the guide sound. You can hear and build the whole song before choosing your instruments.

---

**Projects in File Explorer (Windows).** Keep **Associate .fga projects with Fase Groove Arranger** selected in the installer. Projects use the Arranger icon and double-clicking opens the file, including when the app is already running. An existing default app is preserved: choose **Open with → Choose another app → Fase Groove Arranger** and set the default for `.fga`. The ZIP version does not register associations automatically. Uninstalling preserves your projects.

## 2. Your first groove in 60 seconds

1. Choose **Soulful** in the genre menu.
2. Choose the groove: song length follows genre and phrase development, without a fixed minute target.
3. Click **NEW ARRANGEMENT**: the intro, main parts, break and outro appear.
4. Press **PLAY** or the **space bar** and listen.
5. Double-click a **piano clip** in the main part. Its large piano roll opens; move a note or change its velocity.
6. Return with **< ARRANGEMENT**. Select **Piano** and choose **BUILT-IN**, **SAMPLE** or **VST / AU** in the inspector. With a built-in sound, the track gear opens the original musical panel; with a VST instrument it opens its editor; with a sample it opens the sampler in **Studio**. The tooltip identifies the destination.
7. Click **SAVE**, name the project, then **EXPORT** for WAV, MP3 or MIDI.

Want another take? **REGENERATE TRACK** changes just the selected instrument; **REGENERATE CLIP** changes only that track in that section. **UNDO** takes you back to the previous attempt. **GENERATE SONG** writes six versions and keeps the best, preferring the one furthest from the last songs you generated. It works on a copy for about half a second on a recent computer: meanwhile the open song does not change, **Escape** stops it, and the status bar shows how long it took on yours. If you edit the song while GENERATE is writing, yours stays. To hear the versions left aside open the menu beside it and choose **ANOTHER VERSION OF THIS SONG**: it works until you change the song.

**What GENERATE decides by design:**

- **The kick keeps still.** It is a choice, and it holds in every style, also where the rest of the kit is played. Its velocity never changes on its own; it only rests at a few points of the form (intro, breakdown, the end of a build-up, at times one bar of the last drop).
- **Every song belongs to somebody.** Before the band plays, the program decides whose song it is and gives each instrument a role in each section. In one song the piano carries everything; in another it holds a chord and goes silent, plays an arpeggio, answers only in the gaps, plays a line of single notes or waits for the drop. The same goes for the guitar, the bass, the strings and the lead. The possible roles change from style to style.
- **If you don't like a role, change it.** **REGENERATE CLIP** on a verse, a drop or a break gives that instrument another way of playing in that section (the lead changes its melody, not its role); **REGENERATE TRACK** changes it throughout the song. **APPLY** leaves it as it is.
- **The silences are part of the song.** When a track is empty in a section, it is usually on purpose: it comes in later, and you hear it arrive. If you want it in that verse or drop too, **REGENERATE CLIP** makes it play. Bass and drums are not left alone for long: after about eight bars somebody comes in with a plain part. Techno is the exception, and Electro waits longer.
- **Every new part is in tune with the others.** When you regenerate an instrument, its part avoids the notes a semitone away from what the others are playing. The other tracks do not change.
- **Lead on your own plugin: pitch bend at 2 semitones.** Slides and vibrato are written for that range. If your plugin's sound uses 12 or 24 semitones, the lead sounds out of tune: change that value in the plugin.
- **The drop strikes more than the verse,** at least 3% more attacks a bar, in every style and in every new song. When needed the verse lets go of a few ornaments and stops before it goes empty: each style has its minimum. The bars of a verse also have a maximum, which only the accents and the theme may exceed.
- **What you hear is what you export.** FEEL is already in the notes: playback, MIDI and stems use the same ones.
- **Two melodic parts at most strike the same off-beat**, three in Afro and Latin. The limit never goes below two: with a single part the groove would go empty. At a phrase ending, one more part may share the accent. The rule is read again at the end, on the finished parts, in every section.
- **The automatic harmony grows.** From the second verse on, the last chord may change to prepare the return to the first. Deep, Chill, Afro, Latin and the electronic styles keep their chords, and the chords you write in a section stay as you wrote them.
- **The break sings the hook.** The lead says it at half the speed, with held notes, and rises on the last one towards the return. While it sings, the piano, the pad and the guitar go down below it. When it is silent for two bars, in the piano-led styles the drop’s riff answers softly. With **VOCALS PRESENT** the break is left to the voice; Techno and Electro keep their own.
- **The verse has a tune that comes back.** The lead’s first phrase is the theme of the verses: the later phrases, and the second verse, take it up again and change the way it ends. In a long verse the third phrase brings another idea.
- **The build-up grows into the drop.** The keys climb without falling back, in a way that changes from song to song; the bass grows but stays under the drop, which comes in full. The chords of the lift, the way the bass holds its note and the roll of the snare, clap, toms and kick change too. One hand leads at a time: when the roll starts early, the kick and the hat wait. The styles that keep their own drums have four ways up of their own. Two build-ups of a song are never the same. In long build-ups the keys may take breath once, half way.
- **The build-up announces the hook** of the last drop, softly, where the lead rests. Techno, Electro House and Dance Stabs announce it with their pulse instead.
- **A drop may be bare.** The kick that returns, a silence before it, the register, the bass and the chord make it land too, not only more notes.
- **Something happens only once in the last drop.** What it is and in which bar changes from song to song. In Techno and Electro House it takes away: the kick for one bar, the hats or the bass for two, or the riff is left alone.
- **The drums change from song to song.** In Afro House every song chooses where the clap and the snare strike, who plays them, when the open hat opens and the congas’ figure; **REGENERATE TRACK** on one of them gives another. In the house styles the clap and the open hat change around two and four. In Techno and Electro House the snare that closes the phrases changes. In Jackin’ the open hat plays one or two off-beats in the intro, three in the verse and all of them in the drop.
- **Every song comes in and goes out its own way.** In the intro and the outro, which drum arrives first and which stays last changes. The kick and the eight-bar phrases stay regular, for the mix. Afro House and Latin House keep theirs.
- **The last drop plays with the whole band.** The guitar comes in with the others and goes on where it stopped in the first drop. In the club styles some songs open it bare for four bars, on purpose.
- **In the last drop of Deep House and Chill one chord may change** every second time round.
- **The fifth bar of the first drop is not always the lead's.** Without a singer, in some songs the piano or the guitar takes it and the lead answers right after. When the lead keeps it and the chords are the same, it repeats the first bar note for note: the hook is heard twice before it changes. In Techno and Electro the riff comes back every two bars.
- **Where the piano answers the lead, the guitar moves below it** and plays lighter; in the rest of the drop it does not change.
- **In Soulful and Chill the last drop rises** by about a third, then comes back: where it does changes from song to song. In Neo Soul the lead sits slightly behind the beat.
- **Each song has its own players:** piano, guitar and bass each have their own way of sitting on the beat. HUMANIZE sets how free they are; at zero they play the written time. Techno and Electro stay exact.
- **Every style has its own tunes**, and the guitar strums down on the beat, up between the beats. If you set the strum direction yourself, your choice stays.
- **The comp listens to the tune:** under the melody, or under the singer, piano, pad and guitar play softer; in its rests they come forward again. Techno and Electro keep their level.
- **People could really play every part** (played styles): the hi-hat is open or closed, never both at once, in Techno and Electro too; the piano’s chords fit in two hands; the pad goes from one chord to the next by the nearest way; the bass jumps an octave at most. The piano’s inner notes and the pad’s avoid sitting a semitone away from the melody; the piano’s ninth beside the minor third stays, because it is the colour of the chord.
- **The bass turns the phrase with the band:** where the keys lean on a new stroke at the end of a phrase, the bass plays it with them or answers right after. The choice changes from style to style and from phrase to phrase, and the same gesture does not come back for many phrases in a row, not even with a rest in between. In Techno and Electro the second verse and the last drop develop phrase by phrase.
- **The last drop develops the melody and lets it breathe:** the call is still the first drop’s; then the melody goes on, closes with two notes, stops, comes in a bar later, says one bar and waits, or says two, listens and closes. Where it leaves room, the keys or the guitar take up the hook and the other hand steps aside; if the answer cannot play, for example because its clip is empty and locked, the accompaniment stays. In Afro and Latin the congas play the rhythm of that answer. Techno keeps its riff; with **VOCALS PRESENT** the melody leaves the singer room.
- **Every song has its moment** (played styles): once only, in the last drop, the band strikes the hook’s rhythm together, the bass sings the hook with the melody, the bass is silent for two bars and then comes back, the band stops on the first beat of two bars and leaves the melody alone, or the piano or the guitar sings with it a third or a sixth below. Which one, and where, depends on the song and on what the melody does. Afterwards, in many songs, a hand takes up a piece of the hook and carries it into the next phrase. The song needs at least two drops, the last one 16 bars long or more. With **VOCALS PRESENT** it stays, under the singer: bass and drums are the same with and without the voice.
- **The bass line comes back:** verses and drops take up the line of their first time and then develop it. Electro House writes a new one for its last drop. In Techno, for eight bars of the last drop, the bass changes note under a riff that stays the same.
- **Every drop has its own way in:** almost every song has a full one, with kick, bass and chord on the first stroke; in the others the bass or the chord may come in right after. In a song with several drops, two in a row are never reached through the same stop.

> Found a part you like? Open its panel and enable **LOCK TRACK** or **LOCK CLIP** before trying other takes.

---

New piano regenerations compare the previous rhythmic attacks against draws from the genre generator: velocity and humanisation alone do not count as another rhythm. APPLY and project loading retain the saved take; locked segments remain protected.

## 3. The interface, section by section

<p align="center"><img src="screenshot.png" alt="Interface" width="900"></p>

### Current interface

Buttons are raised keys that sink while pressed. Selected choices (sound sources, **LOCK TRACK**, **SNAP**) stay pressed with an amber frame and a soft inner light; nothing keeps an amber border after a click. Main actions such as **GENERATE SONG**, **SEARCH** and **STUDIO** carry a thin **amber** rim along the top; piano, bass, strings, guitar and drums keep their family colours. Every button has its tooltip. Click a track name to select it in the inspector, its gear to open the instrument panel, and double-click a clip to edit its notes.

The top contains project commands, transport and the controls shared by everyone: **tempo, key and scale**. Below are genre, resulting duration and chord progression. The large area is the song, with sections across and instruments down the side.

Changing **key or scale** in the top display immediately updates the chords and regenerates unlocked harmonic parts. **Density**, **Swing** and **Feel** also update generated MIDI; **Undo** restores the previous notes. **SEARCH** or **Ctrl/Cmd+K** opens Quick Search; use its **X** to close it. **EDIT CHORDS** opens the interactive circle of fifths; **Shift-click** opens the chord menu.

| Where | What you find |
|---|---|
| **NEW · OPEN · SAVE · SAVE AS** | Start, open and save your songs. |
| **PLAY · STOP · LOOP** | Listen, return to the beginning and repeat the selected region. The blue cursor shows your position. |
| **Genre and duration** | Genre defines the form. Length follows groove development and complete harmonic phrases; the display shows the result. |
| **PROGRESSION · EDIT CHORDS** | Ready-made progressions and individual chords. HARMONY shows the current progression. |
| **Arrangement** | MIDI clips show their notes, including when playing a sampler. Recorded audio regions show the source fragment's waveform; the full-sample preview is in Studio. |
| **Track name** | Selects the track; its gear opens the loaded plugin, the sample in Studio or the original guide-sound controls. |
| **Double-click clip / E** | Opens the large MIDI editor for just that track and section. |
| **Speaker · gear · ?** | Audio and autosave; options, language and credits; this guide. Icons sit at the top right. |

Colours follow the instruments: **amber** for piano and kick, **cyan** for bass and backbeats, **green** for cymbals, **violet** for percussion and **red** for strings and tom/crash. Guitar playing lanes keep their own colours.

The inspector groups **track**, **sound**, **volume/pan** and **selected clip** into compact cards. Built-in, sample and plugin choices share one row; the keyboard button appears for a loaded external instrument; open effect editors from their own EFFECTS rows. Mute, solo, track/clip locks, MIDI editing, regeneration and clip loop retain their actions and undo behaviour. Drag its edge to resize it; double-click restores the 248 px default.

Drag the **lower edge of a track header** to change that track’s height independently (40–240 pixels). Other tracks keep their heights; MIDI durations stay unchanged. Double-click the edge to restore the default height; **Escape** cancels a drag. Heights are remembered between sessions.

**M** and **S** beside a track name mute and solo it without opening the panel. Click the section-name header to start playback from that point. **ZOOM** changes how much of the song you see.

In the arrangement, **double-click a track name** (for example Kick) to select the track and reveal its inspector. Playback and the cursor stay where they are. The inspector’s compact **X** hides it; **I** or the top-toolbar icon restores it. To rename a track, use the name inside its inspector or mixer, or the right-click menu.

The home screen’s **master volume**, **note density**, **Swing** and **Feel** use rotary controls: drag vertically/horizontally or edit their numeric values. Inspector **Volume** and **Pan** are also rotary, with values below; double-click restores 0 dB or centre. Their units and musical effects remain as described below.

The main **Density**, **Swing** and **Feel** knobs apply your chosen values to unlocked generated parts, including Vocal chops. Density changes automatic note activity, Swing delays offbeats, and Feel changes timing and dynamics; handwritten patterns and the genre’s rhythmic anchors may retain their note count. Updates are heard and displayed during a drag, with the final value always applied on release. Clip loop sources and repetitions are preserved, as is the Techno/Electro House style.

Every **REGENERATE** that draws a new song, section, track or clip variation also chooses new genre-appropriate Density, Swing and Feel values and updates the three knob positions. Manual adjustments do not freeze later regenerations: adjust them again after any new take. APPLY and chord changes keep each take’s effective feel. Parts excluded by a partial regeneration retain their feel even when you apply their unchanged instrument settings later. Moving a header feel knob explicitly applies that parameter to every unlocked generated part. **NEW ARRANGEMENT** reuses existing MIDI; locks continue to protect parts. Undo/Redo includes notes and settings.

### DAW workspace

**+ TRACK → VOCAL CHOPS** adds a separate sparse lead part, especially suited to chopped voices in Jackin’ House. A guide sound plays before a sample is assigned. **LOAD SAMPLE** prepares slices automatically; open **STUDIO** to refine transients with **AUTO SLICE**, markers, tuning and envelopes. MIDI keys select individual slices.

**DENSITY**, **GATE** and **HUMANIZE** control note count, MIDI duration and timing variation. **RND LANE** and the normal regeneration commands write another phrase, with more space in intros, breaks and outros. Slices play to their audio end: shape that duration in Studio; Gate controls the MIDI note length. Track/clip locks preserve notes. Changing the slice count or first key remaps unlocked MIDI and loop sources without changing rhythm, lengths or velocity. Undo restores the edits.

Rename or delete this optional track as usual. Ordinary handwritten MIDI tracks remain protected from automatic generation; Vocal chops follows song regeneration. Existing Lead and instrument routing IDs are preserved.

**DELETE MIDI TRACK** in the inspector, or **right-click → Delete MIDI track**, removes a track added with + TRACK. **UNDO** restores its notes, name, instrument and effect; following tracks keep their data. Generated instrument tracks cannot be deleted.

**+ SECTION** opens a small menu: choose Main, Intro, Breakdown, Build-up, Drop or Outro. The chosen section is inserted after the selected section; UNDO restores the previous form.

After regeneration the zoom fits automatically: the whole song in the arrangement, or the clip duration and generated pitch range in the MIDI editor.


**+ TRACK**, in the corner above the track headers (or right-click a track header), offers a blank **MIDI track**, an **audio track** (choose a file: it starts at bar 1, e.g. the vocal for ARRANGE FROM VOCAL), **VOCAL CHOPS**, **SUB BASS** (a mono sine that plays the bass line's own notes in the lowest octave, held, tight or steady by song; where the bass already lives down there, as in Techno and Electro House, most notes are at its same pitch and the sub holds the floor under the line instead of doubling every attack; ducked by the kick, with pump and sidechain controls in its Instrument Panel) and **COUNTER MELODY** (a second voice with an idea of its own that moves while the lead holds or rests, with density, chorus and clip regeneration in its Instrument Panel; **REGENERATE TRACK** writes another one). Both follow a new bass, lead or accompaniment only in the bars that changed, and leave alone the clips you retouched by hand until you regenerate them. On a blank MIDI track, write notes by hand, assign a guide sound, sample or VST/AU in the inspector, and use clips, loops, effects, automation and exports as on the other tracks. Up to **32 tracks in total** are available. GENERATE SONG, genre changes and harmony changes preserve handwritten MIDI tracks while keeping generated `Vocal chops`, `Sub bass` and `Counter melody` parts in key. Double-click a track’s **name in the inspector or mixer** to rename it; right-click → Rename is also available. The keyboard button opens the assigned VST instrument directly; open each effect from its own row in **EFFECTS**.

The side **INSPECTOR** follows the selected track and clip: volume in dB, pan, mute/solo, generation locks, sample or VST assignment and access to the original instrument panels. The small **close control** at its top right hides it and returns its entire width to the arrangement. Reopen it with the **inspector icon in the top toolbar** or **I**. The toolbar icon remains available while scrolling. Drag the panel’s **right edge** to resize its width; double-click that edge to restore the default width. The chosen size is remembered. **INSPECTOR / I** also works. Scroll the inspector if vertical space is limited.

At the right of the **HARMONY** row, above **BUS & SEND**, use **zoom − / slider / zoom +** and **FIT SONG**. Fit shows the complete song duration within the available timeline width, including with the browser open. These view controls do not change MIDI, snap or Undo. Track heights remain as you set them.

The **MIXER** shows the tracks in musical order with a fixed master at the right. Track names (Kick, Snare, etc.) are at the top; the built-in/sample/VST selector is at the bottom. Faders affect audio only, preserving MIDI velocities. Meters clear on pause. The master **CLIP** indicator latches overloads; click it to reset. **COLLAPSE MIXER**, at the top right of the mixer, folds the faders away to give space back to the tracks. A slim bar keeps **SHOW MIXER** available to restore the previous height. **MIXER / F3** also works. Drag the mixer header to adjust its height; double-click restores the default height. The chosen size is remembered; channels scroll horizontally when needed.

When the mixer is closed, its MIXER/levels caption is replaced by a **stereo master meter**, including a dB reading and peak hold. It follows real output audio. Reopening the mixer removes this compact meter and restores the strips and their master channel.

**Coloured vertical lines at section starts** match each section header. They mark the entry of Intro, Main, Answer and the other parts without filling the whole section.

- **Click a clip or the grid** to select without moving the cursor or interrupting playback. **Click the section-name header** to place the cursor and immediately listen from that position. The numbered ruler still positions the cursor and controls the loop. **Double-click** or **E** opens the full MIDI editor.
- **Right edge of a clip**: drag to shorten or extend just that loop in beat steps; **Shift** allows quarter-beat steps. MIDI repeats with its timing and velocities intact. Shortening retains the source, so extending restores it. You can cross a section boundary; the extended clip takes precedence over covered parts on the same track, preventing doubled notes.
- **Left edge of a clip** (any track; grab it in the lower half of the clip, the upper half moves the clip): drag to move the start of the clip while its end stays put. On a generated track the first front trim frees that track from the sections, as moving a clip does. An audio clip starts later or earlier in its file, so you can cut a silent or unwanted beginning (it cannot go before the start of the file); a MIDI clip keeps the remaining notes where they were in time.
- **Right edge of a section header**: resize the guide in whole bars. Intro, Main, Break and the following guide labels move; clips, locators and volume automation stay at their musical times. Right-click the header to rename it, change its role, insert, duplicate, reorder or delete a guide section. **Escape** cancels a drag; **UNDO** restores it.
- **Drag a clip** to move it along the timeline or onto another track; **Alt-drag** copies it. The original position becomes a gap when moving. Destination overlaps are replaced while outside fragments are retained. The target track keeps its sound; drum MIDI maps to its lane. **Shift-click** selects more clips on the same track; **Ctrl/Cmd+A** selects all its clips.
- **Cut, copy, paste, split, duplicate and delete** are in the clip's right-click menu and on the keyboard. Paste uses the cursor; click the numbered ruler, including after the current ending, to choose its position. Split cuts the selected clip at the cursor; duplicate places copies after the selected range. Delete leaves a gap. Use **Ctrl/Cmd+X / C / V**, **S or Ctrl/Cmd+E**, **Ctrl/Cmd+D**, and **Delete / Backspace**.
- **SNAP** on (lit): moving clips, dragging their edges and the loop locators follow the grid chosen next to it (Bar, 1/2, 1/4 … 1/32, or Auto by zoom). **SNAP** off: move and trim freely by hand. Hold **Shift during a drag** to do the opposite for that drag. Right-click empty track space for **Create empty MIDI clip**. Double-click a clip to edit its notes in the original full instrument editor.
- **Click the bar ruler** to seek precisely, as in the MIDI editor ruler; **Shift-drag** sets the loop range. Both locators remain visible with LOOP off.
- The toolbar above the timeline holds **SNAP**, **ZOOM SELECTION**, **LOOP SELECTION**, **FIT SONG / F** (complete form), **FOLLOW** (scrolls during playback) and **AUTOMATION**; on its right **GUITAR LEADS**, then **INSPECTOR / I**, **BROWSER / B** and **MIXER / F3** toggle the panels.
- Drop a MIDI file or personal sample on a track row to target that track.

Moving a multiple-note selection in the piano roll preserves spacing at clip and MIDI pitch boundaries. Guide edits preserve loop locators and automation. Clip positions, loop sources and gaps save in .fga format 2; format 1 projects still open. Reopen edited timelines with version 0.6.0 or later.

### Compose with AI

<p align="center"><img src="images/guide_ai.png" alt="AI composer: Groq free-tier example" width="900"></p>

The **AI COMPOSER** button, with sparkles in the arrangement toolbar, opens a separate composer window. AI writes MIDI notes and song sections; your **assigned guide sounds, samples and VST/AU instruments** play them. Every note remains editable.

1. Choose **SERVICE**. **Ollama · local, no API key** is the initial choice and needs no key: Ollama must be running on your computer with a downloaded text model. For cloud use choose Groq, OpenRouter Free, Gemini, DeepSeek, OpenAI or Anthropic / Claude; follow [AI services, models and free APIs](#ai-services-models-and-free-apis) to create a key and check quotas and costs.
2. Choose **MODEL**. For Ollama normally leave `http://127.0.0.1:11434` and press **CHECK**: only installed local models appear; **COMPOSE** stays disabled without a connection/models. For cloud services paste the API key, select a suggestion or press **REFRESH** for the current catalogue; you can also enter an exact compatible ID. **API keys / help** opens the official page and shows instructions in the preview; **SETUP GUIDE** opens the manual. Keys stay only in memory for the session.
3. Choose **New song** to replace the entire MIDI arrangement while retaining instruments and mix, or **Edit selected tracks** to rewrite only enabled tracks while preserving the form, tempo and other parts. Tick the instruments to use. Locked tracks cannot be enabled; targeted editing preserves locked clips. Unlock all tracks and clips before creating a new song.
4. Describe the result: “A six-minute techno song at 138 BPM, DJ intro, two drops, hypnotic bass and an evolving lead.” **From the prompt** takes duration from your request; alternatively choose minutes from the menu. AI compositions support 30–300 BPM, beyond the thirteen preset genres. Duration fits the nearest whole bar.
5. Press **COMPOSE**. Generation runs in the background; **Cancel** stops it without changing the project. The preview lists the description, duration, sections and note counts by instrument. Invalid or incomplete responses cannot be applied.
6. Press **APPLY**. **Listen when applied** starts playback; **UNDO / Ctrl+Z** restores the previous version. New-song composition clears old automation so fades from the previous form cannot affect the new song. Targeted editing preserves automation. If the project changed while the model was working, regenerate the preview to include your latest edits.

Before the preview the model’s notes are checked: every part goes back to its range, the sub stays under the bass, and the accompaniment gives way where it would hold a semitone against the lead or the bass. The melody is never touched and locked clips are only listened to. The summary says how many notes were moved or removed.

**PREVIOUS** lists the last 24 requests you applied, with date, service and model; choosing one puts it back in the text field. They are saved in the project: whoever receives the `.fga` file can read them. API keys are never saved.

To ask “change only the bass”, choose **Edit selected tracks**, enable only Bass, and describe the change. Context includes harmony and excerpts of the current MIDI, plus track/section names; file paths, audio and plugin states are never uploaded. API keys are never written to projects, preferences or temporary files.

Quality depends on the model. For authentication errors, check the key and model access; for quota errors, check the service’s limits and billing. Small local models may return invalid MIDI: simplify the request or use a more capable model. Traditional **APPLY/REGENERATE** commands still use the original engines and can overwrite AI notes; lock parts you want to retain.

### AI services, models and free APIs

**SETUP GUIDE** in the composer opens this manual. These instructions cover APIs that write MIDI, rather than chat apps or audio-file generation. Chat subscriptions do not necessarily include API credit. Models are not bundled with Arranger. Services, quotas and availability can change: check the selected model's official console and pricing.

| Service in the menu | Requirements | Free access and initial models |
|---|---|---|
| **Ollama · local, no API key** | Running Ollama and a downloaded text model | No API key or API charges for local models; uses your computer's resources |
| **Groq · free tier** | GroqCloud account and API key | Free plan with limits; `openai/gpt-oss-20b`, `openai/gpt-oss-120b`, `qwen/qwen3.8-27b` |
| **OpenRouter Free** | OpenRouter account and API key | `openrouter/free` and available `:free` variants; limited quotas and availability |
| **Gemini · free tier** | Google account, AI Studio project and API key | Some models offer free quotas, such as `gemini-3.8-flash` and `gemini-3.5-flash-lite`; `gemini-4-argon` is paid |
| **DeepSeek** | API platform account, key and balance/credit | Usage-billed APIs: `deepseek-flash`, `deepseek-v4-pro`; free chat does not make the API free |
| **OpenAI** | Developer account, key and API billing | Usage-billed API; suggestions include GPT-6.1 Sol/Terra, GPT-6 Luna/Astra, GPT-5.5 and GPT-5.4 Mini |
| **Anthropic / Claude** | Developer account, key and API credit | Usage-billed API; Claude Sonnet/Haiku/Opus 5.5 and Fable 5.1 |

#### Set up an online service

1. Choose **SERVICE**, then **API keys / help**. This opens the official key page and shows that service's instructions in the preview. Sign up or sign in on the provider's site. Create and copy an API key; do not use your account password.
2. Paste it into **API KEY · SESSION ONLY**. Arranger masks it and keeps it only in memory. Each service retains its own key during the session; quitting the application requires entering it again. Never paste a key into the song description.
3. Choose **MODEL**, or press **REFRESH** to read the current service catalogue. This does not compose a song or send musical context. For cloud services you can also enter the exact ID of a compatible text model. Listing does not certify access, pricing or output quality; recognisable image, speech, embedding and other unsuitable models are filtered out.
4. If the catalogue fails, suggestions and your existing model ID remain available. Check the key, network and permissions. Do not append `/v1` or web addresses to the key: cloud addresses are already configured. **OLLAMA SERVER** applies only to Ollama.
5. Select duration and instruments, describe the song and press **COMPOSE**. Review the preview before **APPLY**. **Cancel** stops waiting without changing the project; a request already received may still count towards usage.

#### Try Groq for free

Open [GroqCloud / API Keys](https://console.groq.com/keys), create an account and key. In Arranger choose **Groq · free tier**, paste the key and select `openai/gpt-oss-20b`. Keep the **Free** plan in the console to use the free allowance. Check the official [rate limits](https://console.groq.com/docs/rate-limits) and [models](https://console.groq.com/docs/models): both request and token limits apply and may differ by account/model. Arranger requests up to 4096 output tokens, but an arrangement with many tracks can still exceed the quota. For a first test enable only Kick, Bass and Lead and ask “A six-minute techno song with an intro, two drops and an outro, using short patterns with variations.” If needed, compose one track at a time with **Edit selected tracks**.

#### Try OpenRouter for free

Open [OpenRouter / Keys](https://openrouter.ai/settings/keys), create an account and key, then choose **OpenRouter Free** and `openrouter/free`. This router chooses among available free models and may choose a different model on successive requests. **REFRESH** loads text variants ending in `:free` with explicitly zero input/output token prices. Select a specific variant to retain it for subsequent requests. Appending `:free` to an arbitrary ID is not enough: that variant must exist in the catalogue. Arranger rejects paid IDs and does not configure paid fallbacks. See [free variants](https://openrouter.ai/docs/guides/routing/model-variants/free) and [quotas](https://openrouter.ai/docs/api/reference/limits). Availability, daily limits and data policies also depend on the actual model provider: OpenRouter forwards your request to that service. Buying credit is not required to try the available free allowance; a negative balance or account restrictions can still block it.

#### Set up Gemini

Open [Google AI Studio / API Keys](https://aistudio.google.com/apikey), sign in, create or select a project and generate a key. In Arranger choose **Gemini · free tier** and a model with a free tier available to your account, such as `gemini-3.8-flash`. Check [model pricing](https://ai.google.dev/gemini-api/docs/pricing), [supported regions](https://ai.google.dev/gemini-api/docs/available-regions) and project quotas in AI Studio. Do not enable billing assuming that every model remains free: the catalogue includes paid models too. Free usage may have different data-handling conditions; read the [Gemini API terms](https://ai.google.dev/gemini-api/terms) before sending confidential material.

#### Set up DeepSeek, OpenAI and Claude

For **DeepSeek**, create a key in [DeepSeek Platform](https://platform.deepseek.com/api_keys), check [models and pricing](https://api-docs.deepseek.com/quick_start/pricing/), select `deepseek-flash` or `deepseek-v4-pro` and check your API balance. For **OpenAI**, use [API Keys](https://platform.openai.com/api-keys) and check [models](https://developers.openai.com/api/docs/models) and [API pricing](https://openai.com/api/pricing/). For **Anthropic / Claude**, use [Claude Platform / Keys](https://platform.claude.com/settings/keys) and check [models and pricing](https://platform.claude.com/docs/en/about-claude/models/overview). Then paste the selected service's key and choose the model using the common setup steps. Promotional credits do not constitute a permanent free plan. Arranger does not purchase credit or switch providers automatically.

#### No key: local Ollama

Install and open [Ollama](https://ollama.com/download). Download a text model, for example by running `ollama pull qwen2.5:7b` in a terminal; allow about 4.7 GB of disk space and enough RAM. Choose **Ollama · local, no API key**, leave `http://127.0.0.1:11434`, press **CHECK** and select the installed model. Bare addresses such as `127.0.0.1:11434` and addresses ending in `/api` are normalised. If it does not respond, open Ollama or run `ollama serve` and check the address. The first generation may take several minutes. Ollama cloud models are excluded from the local list. A server on a different computer receives the context at that address: use the local server to keep it on your device. No Groq, OpenAI or other service key is needed.

#### Troubleshooting, privacy and third-party rights

**401/403**: incorrect/expired key or unauthorised model; check the selected service. **402**: API credit or spending limit; check the console. **429**: request/token quota reached; wait for reset or reduce instruments. No purchase or paid fallback starts automatically. Truncated output or invalid MIDI cannot be applied: simplify the request or change models. A listed model may not support the required format or be accessible to your account.

Cloud requests contain your prompt, track names/roles and limited musical context, not audio, samples, file paths or plugin states. Catalogue requests send only connection/authentication data. Retention and training policies depend on the service and plan; OpenRouter also involves the upstream provider. Use local Ollama to keep context on your computer.

**Attributions:** OpenAI and GPT belong to OpenAI; Anthropic and Claude to Anthropic; Google, Gemini and AI Studio to Google; DeepSeek, Groq/GroqCloud, OpenRouter and Ollama to their respective owners. Hosted models may have different authors: for example GPT-OSS is by OpenAI and Qwen by the Qwen/Alibaba project. Copyrights, trademarks and licences remain with their respective rights holders. This is an independent integration, without implied affiliation or endorsement. Arranger does not distribute these models or services or license them under its AGPL licence. See **OPTIONS → Licences and attributions**, **Privacy and permissions** and the providers' official terms for details. The [AIREITER free API article](https://aireiter.com/it/blog/best-free-ai-api) is introductory reading; the official sources linked above govern setup, pricing and quotas. These instructions are original.

### Sample browser

**BROWSER / B** opens the sample browser on the right of the arrangement; the mixer and timeline make room for it. It remembers your folders, favourites and the last folder you visited, also after a restart.

- **ADD FOLDER** adds a sample folder to the list at the top. Click a folder to open it, the **star** to make it a favourite (favourites stay first). Right-click a folder to **Change folder…**, **Remove from the list** or show it in the file manager. A folder that is not reachable (unplugged drive) is marked **offline**.
- The **breadcrumb** shows where you are inside the saved folder; click a part to go back up. **◀ ▶** move through the folders you visited, **↑** (or Backspace) goes up one level.
- **Search** filters by name (every word must match). The menus choose the type (all audio, WAV, AIFF, FLAC, OGG or all files) and the order (name, date, size, length); the arrow reverses it. Folders always come first.
- Select a file to see its duration, format, sample rate, channels and size. **▶** plays a preview (up to 30 seconds, it also works with the song stopped); **AUTO** previews every file you select.
- **Double-click**, **Enter** or **LOAD · TRACK** loads the sample into the selected track's sampler. **Drag** a file onto a track row to load it there: the row lights up while you drag. Undo restores the previous sound.
- The arranger's sampler reads WAV, AIFF, FLAC and OGG. Other audio files (MP3, M4A…) are listed with **n/a** and a clear message instead of being loaded.

Folders are read and audio headers measured in the background, so the interface stays responsive even with thousands of files; nothing runs while the browser is idle.

### Studio: sampler, recording and media

**STUDIO**, with its waveform icon next to **AI COMPOSER**, opens an always-on-top window. Close it with X; reopening centres it. When a track uses a **Sample**, its inspector shows **OPEN SAMPLER**. The sampler target menu lists only sample tracks, including samples needing relinking. MIDI recording and media retain access to all tracks; changing tabs during a take cannot change the recording destination.

#### Prepare and edit a sample

<p align="center"><img src="images/guide_sampler.png" alt="Studio sampler" width="980"></p>

Drop an audio file from the browser or operating system onto the waveform, or press **LOAD SAMPLE**. Numbered markers identify slices.

**SAMPLER.** Load WAV, AIFF, FLAC or OGG samples up to 30 minutes and 512 MiB decoded per file. Drag the nearest waveform edge to trim start/end; **mouse wheel** and **trackpad pinch** zoom around the pointer; horizontal gestures or **Shift+wheel** move the view. **Double-click** fits the whole sample. **ZERO CROSSING** snaps an edit to a nearby zero crossing. Start/end values are fractions of the sample, from 0 to 1; fades and envelope times are seconds.

**Stems and loops on the timeline.** Drop an audio file on the timeline and the Studio opens on its new audio track. What you change there updates the clip straight away: move **START** to where the sound begins (or press **TRIM SILENCE**) and the clip starts on the sound in the same place on the timeline; move **END**, and it ends there. **SOURCE BPM** is set when the sample is loaded: from the tempo saved in the file (acidized WAV, Apple loop AIFF), else from its name ("124bpm"), else measured; the status bar says which. **TEMPO SYNC** with **SOURCE BPM** stretches it to the project tempo without changing pitch; without Tempo Sync, **TRANSPOSE** and **FINE** change speed and pitch together, and the clip gets shorter or longer to match. **GAIN (dB)** sets the level of the audio itself, before the track fader. Double-click the clip, or use the track's instrument button or **Edit in Studio** in the clip menu (right-click), to open it again. Every change has one Undo.

**AMPLITUDE ENVELOPE** on the waveform shows or hides the curve, handles and volume shape; initially hidden. This changes only the view. **REVERSE** also updates the waveform: it mirrors the active region or each slice in Slices mode, matching playback.

- **Classic / gate** follows MIDI note-off; **One-shot** plays the complete region even for short notes. Use One-shot for crashes and cymbals.
- **LOOP** repeats the loop region in Classic mode; crossfade softens the seam. **REVERSE** changes playback direction.
- Root note, transpose and fine tuning set pitch; **VOICES = 1** makes the instrument monophonic. Attack, decay, sustain and release shape the envelope. The low-pass filter has cutoff and resonance; **VELOCITY** sets sensitivity to note strength.
- **TEMPO SYNC** separates duration from pitch. Set the sample’s original **SOURCE BPM**; playback then follows project tempo. Without sync, transposition also changes playback speed.
- **AUTO SLICE** immediately maps playable slices. Choose **Transients** or **4 / 8 / 16 / 32 / 64 equal slices**; slicing respects the trimmed region and maps consecutive pitches from **FIRST SLICE NOTE**. Selecting **Slices** with no markers detects them automatically. Shift-click adds a marker; right-click removes the nearest. Pads and keyboard remain visible together; unmapped keys are dimmed. Banks contain 16 pads. **WRITE SLICE MIDI** replaces clip notes with triggers at their original rhythmic positions; Undo restores the clip. Choosing a method or count applies slices immediately; the button repeats the analysis. Drag numbered bars to resize slices without crossing neighbours. Each drag is one Undo action.
- **RESET SAMPLE** restores trim, loop, envelope, filter, pitch and slices to defaults, resets the root and eight-voice limit and fits the waveform. It preserves the sample file, MIDI notes and track mix as one undoable action. Sample instruments on drum tracks preserve played MIDI pitches in every mode.
- The keyboard stays at the bottom when the controls scroll. Play with the mouse or **A W S E D F T G Y H U J K** after focusing it. For a hardware keyboard, select its input and enable **MIDI INPUT**. Song MIDI, keyboard and pad notes light up and their names appear on the right. The indication also follows one-shot tails after key release.
- Controls are grouped into five modules: region/loop, amplitude envelope, tuning/playback, filter and slice/sync. Rotary controls retain the original parameters and their numeric values underneath remain editable. Tooltips explain actions and units when you rest the pointer over a control. They follow the global tooltip preference and work in Studio’s separate window.
- **SAVE PRESET** writes a `.fgs` and a neighbouring sample folder. Move both together. **OPEN PRESET** restores sample, root and settings. Project saving and Undo/Redo also preserve sampler settings.

**Safe scrolling.** In Studio, wheel and trackpad gestures navigate the view without changing levels, parameters or menu choices underneath the pointer. Drag a control or type in its numeric field to edit a value. Waveform zoom and panning remain available.

#### Audition and tune the sample

**Sample audition.** Press **PLAY SAMPLE** to hear only the selected source with the current sampler settings, before track volume, mute, effects and buses. Song playback stops while retaining its position. **AUDITION LOOP** repeats the region for continuous filter, pitch, envelope and trim editing; it does not change the sampler LOOP parameter. **STOP** stops immediately. Without repeat, the region ends naturally; an enabled internal sampler loop continues until STOP. In Slices mode, audition plays the first slice; use pads or the keyboard for the others. The auditioned note is highlighted below. Changing sample or tab, closing Studio, starting the song or recording stops audition. These three controls do not change project data, MIDI or Undo history.

**Sample tuner.** During isolated audition, MIDI keyboard playing or song playback, **DETECTED PITCH** measures the selected sampler audio before track effects and shows its nearest note, cents offset and frequency in Hz. **+** means sharp, **-** means flat; the reference is A = 440 Hz. Adjust **TRANSPOSE** in semitones and **FINE (cents)** for fine tuning: the reading follows the processed sample sound. Octave numbering matches the Studio keyboard. The MIDI NOTE indication remains the MIDI trigger key, which can differ from the sample’s actual pitch. The tuner is intended for stable monophonic sounds, approximately 35–1600 Hz, with a short analysis window; noise, crashes, chords and transients may show **No stable pitch**. The last stable pitch is held for one second after playback ends, labelled **LAST PITCH**, so short samples remain readable; then a dash appears.

**If the kick becomes quiet after an edit.** Try **UNDO** first. For a sample source, select Kick and press **RESET SAMPLE**: it preserves the file, MIDI and mix. If it remains quiet, also check track volume, mute/solo, automation, routing and the assigned group level/mute, since sampler reset preserves the mix. Identifying the exact cause requires the project state; low level alone does not establish an audio-engine defect.

#### Record MIDI

<p align="center"><img src="images/guide_recording.png" alt="Studio recording" width="980"></p>

**MIDI REC.** Select an available MIDI input or use the on-screen keyboard. REFRESH discovers devices connected after opening Studio. **MONITOR** auditions input with transport stopped. Select zero, one or two count-in bars, quantisation off or quarter through thirty-second notes, and overdub or replacement. Millisecond correction compensates recording timing. Press **RECORD**, then **FINISH TAKE** to keep playing or **STOP** to stop. Closing Studio finishes the take. Editing commands are protected during recording; main-window **STOP** and **Space** remain available to finish the take. The Studio button can reopen its window; the take is one undo step. Quantisation moves onsets while preserving durations; sustain pedal becomes note duration. Notes and velocity are recorded; pitch-bend curves and controller automation are not recorded. Locked tracks and clips are protected.

#### Record audio and use a take

1. Open **STUDIO → RECORDING** and choose the target track in the top menu. The **AUDIO RECORDING** card is separate from MIDI recording.
2. Choose **Audio input** or **Master mix**: capture the input device or the audible song output. First configure an audio device using the speaker icon → **Audio device / buffer**; enable the input channels you need.
3. Position the cursor on the ruler, press **RECORD AUDIO**, and choose a WAV destination. Transport starts too. The file is stereo 24-bit at the device sample rate.
4. Press **FINISH TAKE** to complete the WAV; closing Studio also finishes the take. Finishing does not return song position to the beginning.
5. Press **USE AUDIO TAKE** to add a new sample track with a clip at the recorded position. The section guide is extended if needed. **UNDO** removes the track while keeping the WAV on disk.

Splitting a recorded take retains each fragment’s original audio offset and stops it at the fragment boundary. Moving, copying or overwriting fragments preserves the same source audio. Long takes retain their complete duration on the timeline. Splitting a MIDI loop retains its source period and phase, so later extensions continue on the original grid.

Projects containing take feel, audio regions or loop phase use file schema 5 and require this or a later build to reopen. Older schemas remain readable.

**Master mix** takes are imported **muted** to avoid doubling the song. Unmute when you want to hear the take, accounting for the original mix. Its WAV already includes master processing; the imported track then follows the current mix. Recording remains continuous through loop boundaries: disable LOOP to hear a long take linearly.

Alignment includes plugin latency and, for input recording, device latency. Preroll before zero is excluded using sampler trim without cutting the WAV. Takes shorter than the latency preroll or larger than sampler limits remain on disk; Studio explains why **USE AUDIO TAKE** is unavailable. A device/rate change or write failure interrupts the take with a warning. MIDI and audio cannot record together.

**BOUNCE TRACK** saves the selected track’s sound to WAV, with effects, tails and latency compensation. It renders the track rather than recording a new input take.

**Latency and level.** Studio displays compensation and capacity: **262143 samples**, about 5.46 s at 48 kHz. Plugins exceeding the limit trigger a warning. MIDI recording’s millisecond correction fine-tunes your performance timing. Input overflow is reported: check the take without losing unrelated tracks’ playback. Live master output retains float peaks; if **CLIP** lights, lower levels before PCM or MP3 export.

Automatic backup waits for stopped transport and quiet audio. Explicitly saving a VST state can cause a short pause, depending on the plugin. Audio input continues to be captured during that pause; a master recording retains the actually audible output, including silence.

#### Manage samples and portable projects

**MEDIA.** **COLLECT & SAVE**, and **speaker icon → Collect portable project**, write the project into an empty folder with a neighbouring media folder. Samples are copied and checked; the originals stay where they are. Identical samples are stored once, so two files that share a name but differ in content both survive. Move that folder as a whole. If a sample is missing or unreadable, nothing is published. Opening a project lists every missing sample and plugin path in one message. **Locate** searches a folder you choose; cancelling leaves every path unchanged. A match by content is used when the project stored a fingerprint; otherwise only a unique filename is accepted. **RELINK SAMPLES** does the same search from Studio. Installed VST3/AU plugins are never copied. SFZ maps are not a project sample type here, so a `.sfz` file is reported and not treated as a self-contained instrument.

A legacy project relinked by filename alone displays an unverified-content warning: audition the sample before keeping the change. **Cancel** requests a safe stop during collection or search; an interrupted collection preserves the previous project and removes partial copies. Relative project/preset sample paths stay inside their own folder; external samples can use absolute paths.

### Mixer: groups and sends

<p align="center"><img src="images/guide_buses.png" alt="Mixer groups and sends" width="980"></p>

Open **BUS & SEND** from the mixer header. The panel stays on top, closes with X and reopens centred. Studio retains sampling, recording and media management; mixing controls are in the mixer.

- Each channel’s **M / GA / GB** chooses its output: direct master, Group A or Group B. Groups collect routed tracks and have their own level, pan, mute and solo.
- **A** toggles the shared reverb send; **B** toggles the shared delay send. A lit button means its send is above zero. The first activation uses 25%; subsequent activations restore the last level used in that session. The project saves the current level, including zero when off.
- Select any track in the panel and adjust its two percentages independently. **A - REVERB** and **B - DELAY** are effect returns, separate from track Groups A/B. All four buses have editable name, level, pan, mute and solo; returns also expose room/damping and delay time/feedback controls.
- An idle meter reads **Silence**: it is receiving no signal, which does not necessarily mean mute. Other readings are numeric dB. Wheel and trackpad gestures cannot change values accidentally.

Studio and Bus & Send share flat dark surfaces, knobs, chips and a single orange accent. Mapped slice keys carry an orange mark before playback. Recording and Media use the same theme.

Each strip has one editable title, a Pan knob, bottom-aligned vertical fader/meter and **M / S** buttons. Amber identifies effect returns and active values. Returns A and B are always editable effect chains, ready with **Reverb** on A and **Tempo Delay** on B: open an effect to change it, add more with **+**, or replace it. A project saved with the earlier fixed returns is converted the first time you open Bus & Send, with its send and return levels unchanged (Undo restores the old returns). Groups retain the same fader area. Track, output and two rotary sends share the upper source panel.

Faders display dB: **0 dB = unity gain**, bottom = silence; double-click restores 0 dB. Stored values remain linear and are not changed by opening or refreshing the panel. The reading below the meter is the measured signal level, distinct from fader position. Pan displays **C** at centre and **L/R** as percentages: type **L25**, **R25** or **C** in its value. Values below the knobs and faders remain editable.

Sends follow track and group levels; master controls returns too. Use song Play or the track’s MIDI keyboard to hear them: opening Bus & Send stops isolated dry sample audition. Song playback does not start automatically. Routing, sends and bus controls support Undo and preserve MIDI. Playback and export retain the same audio graph; stems include their shared-effect contributions.

### Navigation and selection

- **Wheel on the ruler** or **Ctrl/Cmd + wheel** over clips/notes: zoom around the mouse pointer. The timeline zooms in down to 1/32 steps, the finest SNAP grid. **+ / −** zoom around the centre of the visible area. The MIDI editor also has a ZOOM slider.
- **Wheel** scrolls vertically; **Shift + wheel** scrolls horizontally. Knobs and faders, in the mixer, inspector and instrument panels, ignore the wheel: scrolling over them moves the view, and values change only by clicking and dragging. Horizontal trackpad gestures also scroll horizontally. **Middle-button drag**, in the arrangement, pans both axes. Manual navigation turns FOLLOW off; enable it again to follow playback.
- **ZOOM SELECTION / Z** frames the selected clips; in the MIDI editor, **Z** frames selected notes, or the whole clip if no notes are selected. **FIT SONG / F** restores the complete arrangement view.
- **LOOP SELECTION / Ctrl/Cmd + L** sets both playback locators from the selected clips. In the MIDI editor it uses the selected notes, or the complete clip. This changes playback only and can be undone.

### Transport & tempo (top)

| Control | What it does |
|---|---|
| **⏮ ▶/❚❚ ■** | Return to the start, play / pause, stop. The space bar toggles play / pause. |
| **TEMPO** | Changes song playback speed. Normally follows the genre range; AI songs with free tempo allow 30–300 BPM. Bars and notes remain unchanged while duration in minutes changes. |
| **Position** | Bar : beat / song length in bars, next to the TRANSPORT title. |
| **LOOP** | Repeats the chosen region; LOOP CLIP repeats the selected editor section. |
| **CLICK** | Metronome while playing (live only, never exported); same as **C**. |

### Bars and elapsed time

Click the **position number or the small bar-count legend** next to the metronome. The transport alternates **bars.beats.ticks** and **minutes:seconds.milliseconds**. Time mode shows **remaining time** below in grey; durations above an hour also include hours.

**Target duration** sits in the arrangement bar after the song length and before **NEW ARRANGEMENT**. Type a clock length such as 3:30, or leave that field empty to turn the target off. **Tolerance** is the allowed gap in seconds, five by default; type 0 for an exact length. The song length turns green inside that range, amber when the song is too short and red when it is too long. The transport’s remaining time is only the playhead, not this comparison. A marker on the arrangement shows the target. With a target, **GENERATE SONG** and **NEW ARRANGEMENT** build the form to that length: sections grow or shrink by whole phrases, and the tempo moves slightly, inside the genre range, only when phrases alone cannot reach it. Leave the field empty to let the generator choose the length. Editing the target does not rewrite an existing song. Older projects open with a five-second tolerance and no target.

The **arrangement** ruler switches from bar numbers to song times calculated from the current BPM. Lines still follow bars and beats: **metre, snap, notes, loops and automation stay unchanged**. The piano roll retains its musical references. Time follows song position, so it moves back when a loop restarts. Click again to restore bars; the choice is remembered locally.

Songs use **4/4**, with four beats per bar. The transport indicator is not a time-signature selector.

### Progression, Harmony & Scales and Groove

**The song has one shared key and scale.** Piano, bass, strings, guitar and lead use the same progression. There is no need to LINK the individual instruments.

| Control | What it does |
|---|---|
| **Key / Scale** | The root and mode, at the top beside tempo. |
| **PROGRESSION** | A progression from the Fase Groove Piano library. Some also choose a suitable scale. |
| **NEW CHORDS** | Prepares another degree progression in the selected scale. |
| **EDIT CHORDS** | Change each chord: a scale degree, or major, minor or dominant on a chromatic root. One to eight chords, with a shared harmonic duration. |
| **Extensions / Voicing** | Chord colour and piano note layout; Extensions applies immediately to unlocked harmonic parts. |
| **DENSITY** | From a few notes to a busier groove. |
| **SWING** | Moves alternating sixteenths, from straight towards shuffle. |
| **FEEL / HUMANIZE** | How the notes are played: at 0 % on the grid of the groove, higher with a player’s timing, dynamics and touch. The notes and the kick do not change, and at the value you had before the song is identical. |

**Tempo** changes playback speed immediately. Other choices prepare the next generation; the notes you have written stay in place until you apply them.

Inside an instrument panel, **APPLY TRACK** or **APPLY CLIP** applies its parameters while keeping the current groove take. The **NEW** buttons in the arrangement choose a different take.

> After changing the key or progression, regenerate the relevant harmonic instruments together. A locked part keeps its notes, even when the rest of the song changes harmony.

### Tracks: extended piano, bass, strings and drums

The first thirteen tracks are the drum pieces: **Kick, Snare, Clap, Rim, Closed hat, Open hat, Ride, Shaker, Tambourine, Conga, Cowbell, Tom, Crash**. Then come **Bass, Piano, Strings, Guitar and Lead**. The guitar stays together on one track.

<p align="center"><img src="images/guide_piano.png" alt="Piano" width="900"></p>

**INSTRUMENT PANEL** in the inspector, or the track’s **gear**, opens a separate resizable window. The arrangement or piano roll stays visible and playback continues. Choose how to hear it at the top; below are groove, feel, playing and fills. **EDIT MIDI** opens the notes; **< ARRANGEMENT** returns to the song.

| Instrument | Where to start |
|---|---|
| **Piano** | Groove, gate, register and strum; then movement, top line and range to refine the right hand. |
| **Bass** | A bass line and its feel: classic, sub or sub with gaps on the beat. |
| **Strings** | A strings style, from sustained support to a rhythmic part. |
| **Drums** | Just the selected piece: groove, velocity, MIDI note and pocket. |
| **Guitar** | Strums, let ring, room for band, pushes and the twelve-lane mixer. |
| **Lead** | Monophonic motifs, answers, arpeggios and runs; attack delay, four synth sounds and the twelve-lane mixer. |

**Piano note range (Harmony & Scales):** drag the left handle to set the lowest chord note and the right handle to set the highest. Both handles follow the mouse; the highlighted interval shows the allowed range. The unlocked Piano MIDI updates immediately. Undo restores the previous range and notes.

Guitar-part **VOLUME** faders control the guide sound; the selected part’s **LEVEL** changes MIDI dynamics on generation. Part mutes also affect playback of existing notes. MIDI export preserves the clip’s notes.

**VST** and **INSTRUMENT PANEL** windows stay on top until manually closed. Each reopening centres them on the screen.

#### Lead

<p align="center"><img src="images/guide_lead.png" alt="Lead" width="900"></p>

Lead uses the same melodic engine and four guide synth sounds as [Fase Groove Lead](https://github.com/wsx79/fasegroovelead). Its twelve phrase lanes generate one melodic voice; passing notes follow the shared key and scale, strong beats follow the chord slots, including their shared half/one/two/four-bar duration. Groove, density, new riff/feel, A–D order, fills, variations, lane levels, mutes, timing and octave controls work like the original instrument. ATTACK DELAY is in milliseconds; PLAYING offers held hooks, upper register and anticipated harmony. Lead has its own pitched MIDI editor, sample/VST/AU assignment, effect, automation and stems. Its MIDI export uses melodic channel 5, separate from the drum channel.

**Global octave** shifts the entire Lead melody from −2 to +2 octaves, relative to each lane’s own octave. It is stored in the project and used for MIDI and audio export.

Existing seventeen-track projects load with an empty Lead track appended. Projects with fewer tracks are migrated too: saved parts retain their instrument assignments and missing slots remain empty and muted. Existing track IDs, notes, plugins, mix and automation stay intact. Regenerate Lead explicitly to add a melody to an old song; manual MIDI edits remain editable like the other pitched instruments.

### Genre sound palettes

Genre also prepares the original guide sounds, kit, tone, voicing and band balance. The guide bass stays centred and dry; guitar and strings leave phrase space for the theme. Personal samples and VSTs retain their assignment and mix. Settings prepare the next MIDI generation; audio controls change immediately. Old projects retain their stored presets until a genre is selected again. See [genre sounds and roles](https://github.com/wsx79/fasegroovearranger/blob/main/docs/GENRE_SOUND.md).

#### Piano: extended view

Piano uses the extended editor’s adjacent panels: Harmony & Scales, Circle of Fifths, Groove and Guide Sound. Rhythm/Velocity and Performance are below. Key, scale and transport remain in the DAW toolbar. **ADVANCED** jumps to the panel sections.

It includes **per-chord inversions**, independent riff/feel seeds, **NEW FEEL**, sustain/expression CC64/CC11 (the pedal ties a held chord to the next stroke and lifts where the harmony changes; stabs, rests and stops stay dry), A–D order and locks, a 32-step rhythm grid and individual velocity faders. Click a step to cycle rest, note, accent, ghost, push or hold. Drag a fader for velocity; double-click restores automatic dynamics. **RND PIANO** changes rhythm while respecting locked segments; **RND VELOCITY** changes dynamics only.

**DNA**, **MORPH**, **A/B**, **VARIANTS** and the **CIRCLE OF FIFTHS** use the original musical tools. Results prepare settings: APPLY TRACK / APPLY CLIP writes the notes. A and B also audition a clip with two voicings; UNDO reverses the trial. IMPORT MIDI estimates chords and rhythm; check the result before regenerating. **LEARN** accepts a chord when all keys are released, after you choose a MIDI input.

**EDIT CHORDS → Each chord** sets the shared harmonic duration: half, one, two or four bars. Guide-sound pump provides rate, release and **Tempo / Kick MIDI** source. Kick MIDI follows notes in the Kick track; it is not an external audio input.

**OPTIONS → SETTINGS → Language** selects English, Italian, Spanish, French, German or Portuguese. Control tooltips can be toggled in the same panel. Both preferences stay on this computer; complete manuals are available in Italian and English.

Panels show only controls used by the selected mode: named bass lines and independent string pads hide the piano rhythm grid and its editing tools. Selecting a bass mode or string stabs that follow the grid restores those tools. Tone and guide effects appear only with the built-in instrument; gain, pan, mute, solo and routing stay in the track toolbar.

#### Guide sound, sample or VST

| Button | What you choose |
|---|---|
| **BUILT-IN** | Return to the guide sound. Piano and bass have seven keyboard tones; strings, four guitars and four drum kits have their own sounds. |
| **LOAD SAMPLE** | Your WAV, AIFF, FLAC or OGG, up to 30 minutes and 512 MiB decoded per file. The file stays on disk; the project remembers its path. The sample browser (**B**) does the same with preview and drag & drop. |
| **LOAD VST3 / AU** | Opens the plugin browser. FaseGroove engines are the first group; other plugins are grouped by manufacturer. Search, favourites and recents work as in the groove browser. A click loads an instrument or appends an insert effect. |
| **OPEN VST / keyboard icon** | Opens the loaded instrument’s editor directly. Use the editor button on the effect’s own **EFFECTS** row for an effect. |

**Effect chain.** **+** in the inspector’s **EFFECTS** card opens the browser filtered to VST3/AU effects. Add up to **eight**, processed top to bottom before track volume/pan, groups and sends. Each instance has bypass, an editor, double-click rename, and a menu to replace, move, automate or remove it. Drag the left grip to reorder. The original name remains in its menu; **Use original name** removes the alias. **FX** in the mixer opens the same chain in a compact window, pinned to that track even when selection changes. It stays on top until closed and reopens centred. Loading a new effect opens its editor immediately, centred; restoring a project does not open editors automatically. Bypass and mix Undo/Redo avoid native state snapshots during playback and preserve independent plugin-editor edits. Reordering and renaming preserve automation targets; removal or replacement with a different plugin deletes only that instance’s parameter lanes. Undo restores the plugin, its state and curves. Old projects migrate their single insert to the first slot. Projects with effects, newly captured VST/AU states or native sound automation use format 4 and require this version: keep a copy before overwriting an older project. Declared effect tails are included in export, capped at 120 seconds. The master has its own insert chain, accessed from the mixer or compact master bar. External inserts on group/send buses and external audio sidechain are not available.

**Plugin catalogue.** Open **OPTIONS → SETTINGS → PLUGINS…** to see the standard folders, choose one personal folder, and rescan. Subfolders and linked folders are included, with duplicate and cycle protection. Windows/Linux support VST3; macOS supports VST3/AU. VST2 `.dll` plugins are not included. Windows searches the system Common Files/VST3 and user Programs/Common/VST3 folders; macOS searches the system and user Audio/Plug-Ins/VST3 folders; Linux searches `~/.vst3`, `/usr/lib/vst3` and `/usr/local/lib/vst3`. macOS also lists Audio Units registered with the operating system; install `.component` bundles in its standard Components folders using the vendor installer.

The first launch scans automatically. Every later launch checks the same standard folders and the one custom folder in the background; the saved KnownPluginList is immediately available from **LOAD VST3 / AU**. Names show Instrument or Effect and the format. New or updated VST3 bundles are inspected again; unchanged bundles reuse the catalogue. Removed plugins disappear from the list, while project assignments remain available for relinking. **OPEN VST3 FILE…** still lets you choose a bundle directly.

**RESCAN** in the browser or settings forces a full scan, including unchanged files. Use it after adding plugins to an existing container. Startup still uses the fast cached check; **RETRY FAILED** checks only previously skipped files.

**Waves and WaveShell.** Waves plugins are exposed through a `WaveShell…vst3` file, normally in `C:\Program Files\Common Files\VST3`. The Waves `Plug-Ins V…` folder and individual `.bundle` files are vendor contents: do not move them or load them as standalone VST3 plugins. The scanner enumerates the WaveShell's contained plugins; WaveShells and previously recognised multi-plugin containers get up to 10 minutes rather than the ordinary one-minute limit. You can cancel at any time. Old WaveShell caches are checked once after the update. Waves available only as VST2 `.dll` remain excluded; Waves no longer distributes VST2 from V15. Check installation and licences in Waves Central; [official Waves instructions](https://www.waves.com/support/how-to-use-waves-plugins-when-using-custom-vst-folder). Scanning queries the native container factory even when its manifest describes only the wrapper. Old WaveShell caches are retried once in the background after updating. Startup reuses cached duplicate-file hashes; the worker computes missing hashes without reading entire binaries on the UI thread. Unverified copies may remain listed separately until checked.

**SCAN REPORT** in settings opens recognised containers, their contained plugins and skipped files. For failed scans it distinguishes timeout, process launch failure, cancellation/interruption, exit code and missing compatible descriptions. It also saves a local `ScanReport.txt` copy at the path shown at the bottom of the window, for reporting problems. It does not read another DAW's catalogue or identify plugins installed outside configured search paths. Formats, architectures and duplicate entries can produce different counts between applications. No data is sent to external services.

Plugin inspection runs in a separate process, with a timeout. Failed or interrupted checks are skipped and counted; **RETRY FAILED** checks them again. **CANCEL** stops the current scan. Scanning does not change tracks, MIDI or instrument assignments. The catalogue and folder preferences are local to your user account. Instrument playback continues to use native plugins in the app process; only discovery is isolated.

**GAIN, PAN, MUTE and SOLO** belong to the track. **TONE, REVERB, CHORUS and PUMP** change only the guide sound; use your VST's controls for its sound. The groove controls still write the MIDI sent to it.

A pitched sample starts with root MIDI 60; drums use the piece's note. **Right-click the track name → sample root** changes it. This is a single sample transposed across the track's notes, not a multisample library.

**MIDI Learn:** after eight chords, learning returns to the first slot while retaining the full progression. In **Voicing Coach**, **APPLY A / APPLY B** identifies the current choice; changing either menu updates it immediately, including after an audition.

### Piano roll and rhythm grid

**PLAY CLIP**, with a Play icon in the piano-roll toolbar, loops only the selected clip on its track. Press **STOP CLIP** to stop it. Notes remain editable while listening. This does not change project mute/solo or loop locators; the main Play returns to full-song playback.

With transport stopped, inserting or selecting notes triggers a brief audition through the track’s assigned sound, volume, pan and effects. Audition does not start the song or record another MIDI performance and stops automatically. It is disabled during playback or recording.

Double-click a **clip** to open the full editor. Choose which part to edit in the section menu; **LOOP CLIP** repeats it while you work. Each editor shows only its own track. A drum piece has one row.

| Action | Result |
|---|---|
| **Click empty space** | Add a note on the grid. |
| **Drag a note** | Move it in time; in the pitched piano roll, also change its pitch. |
| **Drag its right edge** | Change the length of pitched notes and drum hits. |
| **Alt + drag vertically** | Change velocity without moving the note. |
| **Shift + click** | Add or remove a note from the selection. |
| **Right-click / DELETE / Backspace** | Delete a note. In the guitar lane view, right-click removes the strum gesture. |
| **Ctrl/Cmd + A** | Select all notes in the clip. |
| **QUANTISE** | Align to the selected grid: 1/4, 1/8, 1/16 or 1/32. |
| **−12 / +12** | Transpose pitched notes by an octave. |
| **VEL** | Change selected-note velocity; with no selection, set it for new notes. |
| **COPY / PASTE, Ctrl/Cmd + C / V** | Copy selected notes, or the whole clip. Paste starts at the cursor on the grid inside this clip; if the cursor is elsewhere, paste starts at zero. Relative note spacing is retained. Extend the clip first if the complete phrase will not fit. |
| **Ctrl/Cmd + X / D** | Cut selected notes / duplicate them directly after the selected phrase, preserving spacing. Duplication needs enough room inside the clip. |
| **Left / Right** | Nudge selected notes by one grid step; Shift uses one bar. The group stops together at the clip boundary. |
| **Up / Down** | Transpose selected pitched notes one semitone; Shift uses an octave. Drum pitch stays fixed. In guitar lane view, move the selection by one lane. |

In **Drums**, drag a hit’s right edge to change its MIDI duration. Handwritten hits start with the generator’s gate lengths: **Crash** uses two beats. Guide drums and drum samples finish their natural tails even with short notes; VST instruments receive the chosen MIDI duration.

Quantise and transpose affect the selection, or the whole clip when nothing is selected. **ZOOM** opens up timing detail. **Escape** returns to the arrangement.

**IMPORT MIDI** replaces notes in the selected clip. Dropping a `.mid` onto a timeline row targets its clip, or creates a clip at the drop position in an empty lane. A sample drop changes the destination row’s instrument. These drops do not seek or stop playback. Project tempo stays as set in the Arranger. In a drum track, imported notes are mapped to just that piece. **UNDO** restores the previous clip.

### Guitar part and mixer

<p align="center"><img src="images/guide_guitar.png" alt="The guitar's twelve playing lanes" width="900"></p>

Edit the guitar as in Fase Groove Guitar: **twelve ways of playing the same chord, all on one track**.

| Lane | What it plays |
|---|---|
| **DOWN / UP** | Down-strums of the chord and up-strums on the high strings. |
| **STAB / CHANK** | Short chords and very short funk chops. |
| **SCRATCH** | A muted percussive hit to fill rhythmic spaces. |
| **SLIDE / SWELL** | Slides into the chord and gradually swelling entries. |
| **ARP / LICK** | One string at a time and phrases over the chord. |
| **OCTAVE / POWER / ROOT** | Octaves, power chords and low-string roots. |

Click a lane to add a gesture on that bar's chord. Its notes select and move together. **NOTES / LANES** switches to the piano roll when you want to edit individual notes.

### Who carries the progression?

**VOCALS PRESENT** in the main arrangement toolbar arranges for a singer you add later in another DAW (no voice is generated): in verses the lead and the solo guitar answer between the vocal phrases (from the second verse the keys, or the guitar, too), in drops the hook plays in the bars left free, keys, strings and guitar re-voice their top notes below the voice's presence range (a top note folds an octave down into the chord, or drops out when that would rub against a note already sounding). While the singer sings, piano and guitar also stay under E5; in the free bars they come back to it. Right-click it to choose where the singer sings: **Phrases of varied length** (the choice of new projects: one to three bars a phrase, then a breath, with the eighth bar always free and the second verse unlike the first; the menu lists the bars to sing in the selected section), **Bars 1-2 of every 4**, **Bars 3-4 of every 4**, **Bars 1-4 of every 8** or **Where the imported vocal sings** (after ARRANGE FROM VOCAL).

**ARRANGE FROM VOCAL** (GENERATE menu ▾) fits the song to a vocal you imported: drop the vocal WAV (a guide or an a cappella, at the song's tempo) on an audio track, select that track and choose it. Each run (and REGENERATE on the vocal track) is a new take: other chords that hold the melody and new parts for the unlocked tracks. The arranger finds the sung notes, the key and the bars the voice sings in, then:
- sets the song's key; in every section where the voice sings at least two bars, writes four chords (one per bar, repeating) that hold the melody: the notes on the beat and the long notes count most, notes a semitone above a chord tone are avoided;
- turns VOCALS PRESENT on following the real phrases: the lead and the solo guitar answer only in the bars the voice leaves free;
- re-renders piano, bass, strings, guitar and lead on the new chords (the drums and locked tracks stay). It is one undo step; the vocal track itself is not changed.
It reads one voice at a time: a mixed song or a doubled vocal gives fewer notes. The message shows the key, the notes found and the sections changed.

The same menu has four more commands for the selected audio track (one undo step each):
- **VOCAL TO MIDI**: the sung melody on a new MIDI track (its own timeline), to export to another DAW or to double with an instrument.
- **GROOVE FROM AUDIO**: the timing and accents of the audio's attacks (a drum loop, a percussion or a whole song) on each 16th of the bar drive the generated parts; the offsets are measured against the audio's own beats. The same groove as EXTRACT GROOVE in the sampler, without slicing first.
- **CHORDS FROM AUDIO**: the key and four chords per section (one per bar, repeating) from the pitches of a harmonic loop or a song; the band is re-rendered on them.
- **SONG FORM FROM REFERENCE**: import a reference song at the project's tempo (detect its BPM first): its key and its form, in 8-bar blocks by energy (intro, main, breakdown, build-up, drop, outro), replace the song's sections and a new song is generated on them.

**GUITAR LEADS** in the main arrangement toolbar changes the roles without opening the engine. The guitar panel and editor offer the same switch. With **SOLISTA** enabled, guitar carries the groove and piano leaves space, playing accompaniment and answers. Piano and guitar update while respecting generation locks. **UNDO** restores the previous roles.

<p align="center"><img src="images/guide_mixer.png" alt="The guitar mixer" width="900"></p>

The twelve lanes sit side by side in the mixer: **level, octave, mute, swing share and push/pull**. Push/pull is in milliseconds: negative is earlier, positive later.

> Try **Room for band** to leave the bass its space. For a more percussive guitar, shorten strums and reduce **Let ring**. Listen with the piano, not only in solo.

### PROJECT, undo and redo

**SAVE / SAVE AS** writes a `.fga` project: sections, notes, parameters, locks, mixer and VST state. The name carries **date and time**, for example `Song_2026-12-23_18-05-42.fga`: if you do not type them, Arranger adds them. **SAVE** keeps updating the same file; **SAVE AS** makes a new one with the current time. Samples and plugins stay at their paths; keep the files used in the song.

After choosing or editing a preset in the VST editor, also use **SAVE** in Arranger to retain it with the song, even if you have already saved the preset inside the plugin.

Autosave becomes due about once a minute after edits. During playback, recording or export it waits for a safe stopped moment, then writes without blocking the controls. The same quiet moment also stores up to three rotating recovery snapshots, separate from the project file. If Arranger did not close normally, the next launch asks whether to restore those edits or discard them. Restore never replaces the original file; save when you want to keep the recovered work. A normal quit does not offer an old recovery. **speaker icon → restore autosave** opens the latest snapshot, or the older autosave, as work to save under another name. UNDO retains up to forty steps during the session.

When closing the app, opening a project or starting a new song, **Cancel** leaves an active take untouched. **Save** asks for a destination when needed; the requested action continues only after a successful save. Cancelling the file selection cancels navigation; a write error leaves your work open.

Projects accept up to **256 MB** and **2 million notes** in total. MIDI import is limited to **64 MB** and the project’s remaining note budget. Overly nested documents and relative sample paths outside their project/preset folder are rejected without replacing your current work.

### Shortcuts

| Keys | Action |
|---|---|
| **Space** | Play / pause. |
| **Escape** | Return from the editor to the arrangement. |
| **Ctrl/Cmd + S** | Save. |
| **Ctrl/Cmd + Shift + S** | Save as. |
| **Ctrl/Cmd + Z** | Undo. |
| **Ctrl/Cmd + Shift + Z / Ctrl/Cmd + Y** | Redo. |
| **Ctrl/Cmd + A**, in the editor | Select the clip's notes. |
| **Delete / Backspace**, in the editor | Delete the selection. |
| **Home** | Playhead to the start. |
| **H** | Humanize the clip. **Shift + H** quantizes and humanizes it in one gesture. |
| **L** | Loop on / off. **Ctrl/Cmd + L** loops the selection. |
| **C** | Metronome on / off (live only, never exported). |
| **B** | Sample browser on / off. |

In this guide, **Ctrl/Cmd + F** focuses search. The arrows beside search move between results; **A− / A+** changes text size. Click a screenshot to open it larger.

### OPTIONS: settings, language and credits

**OPTIONS → SETTINGS** follows the same panel as Piano, Drums and Guitar: language, interface size, tooltips and updates. **ABOUT** contains credits and SOURCE CODE, Ko-fi, PayPal and Spotify buttons. Audio, guide, privacy and licences open from the buttons below the preferences. This Markdown document is the source guide, as in the other family apps.

<p align="center"><img src="options.png" alt="OPTIONS - SETTINGS" width="460"></p>

> This guide uses English or Italian control names; with the interface in the other language,
> the translated label is in the same position. Chord, mode and groove names stay unchanged.

---

## 4. Exporting MIDI and audio to your DAW

| Export | What you get |
|---|---|
| **MIDI** | The multitrack song, one track or separate files for all tracks. Includes tempo and section markers, not the sounds. |
| **WAV** | Mix, one track or all stems, in **16- or 24-bit PCM stereo or 32-bit float** at **44.1 / 48 / 88.2 / 96 / 192 kHz**, selected before the destination. Use this for further mixing. |
| **MP3** | Mix, one track or all stems, stereo 320 kbps / 44.1 kHz. The encoder is included. |

### Export a WAV or stems, step by step

1. Select the track to export, or prepare the complete mix. Check its sound and levels with **PLAY**, then open **EXPORT**.
2. Choose **Complete WAV mix**, **Selected WAV track** or **All WAV stems**.
3. In the encoding window, choose sample rate and bit depth. **48 kHz / 24-bit PCM** is a starting point for a test; the other combinations in the table are available too. Press **EXPORT**.
4. The destination chooser opens. Choose a file for a mix or one track, or a parent folder for all stems. Arranger creates a dedicated subfolder for the aligned files and section timeline TXT. Confirm the destination.
5. Rendering now begins: playback stops and progress appears. Playback may continue while you are only choosing encoding and destination; it is suspended during rendering. Playback stays stopped when export finishes; resume with **PLAY**.
6. Open the WAV in a player or the receiving DAW and check its sound, start and tail. **Cancel** interrupts export; when exporting all stems, completed files remain in the folder.

MIDI and stem filenames include **BPM, key, date and time**, for example `15-Piano_128bpm_Db_2026-12-23_18-05-42.wav` or `Song_128bpm_Db_2026-12-23_18-05-42.mid`. All stems carry the date of their folder. Mixes, presets and recordings have date and time in the name too. Decimal BPM values are retained. Each separate-track export folder also includes `Arrangiamento_128bpm_Db_2026-12-23_18-05-42.txt`, listing BPM, key and section time ranges to the millisecond. Times describe the musical arrangement; audio tails may continue after its end.

The MIDI file also contains tempo, time signature, key, a marker for each section and, as text, **genre, BPM, scale and the chords of each section**. The same information is in the `Arrangiamento` sheet exported with the stems.

Export and project-save folders are remembered separately, along with the last WAV encoding. During WAV/MP3 rendering, playback stops and the song is processed with the **already loaded instruments and effects**. Controls become available again after success, cancellation or failure; playback remains stopped.

WAV files also contain ACID tempo/meter metadata and a tempo/key comment. Full arrangements retain their tails and are marked as **one-shots**, so another DAW is not given an incorrect loop length. Automatic tempo recognition depends on the importing application; filenames and the TXT always provide the tempo.

All WAV stems start at the song's beginning, have the same length and retain natural sample and effect tails. Only tracks with something to play are exported. In the encoding window **Stems** chooses **Dry (no effects)**, which sum to the dry mix, or **With track effects** (each track's inserts and channel strip, no sends, master or normalisation), for mixing in another DAW. **32 bit float** keeps the headroom of the mix; **16 bit** exports are dithered (TPDF), identical on every export. Mix export follows mute/solo; a stem exports even when its track is muted and retains gain, pan and master level.

> Choose WAV to bring stems into a DAW: it retains PCM without lossy compression for further mixing. Use MP3 for listening and sharing.

---

With more than fifteen melodic tracks, multitrack MIDI uses a second port to keep channels separate. Drum lanes share GM channel 10. If the receiving program ignores MIDI ports, export the tracks as separate files.

## 5. Using instruments in real time

The keyboard button below the gear opens the track's instrument directly. Open each effect from its own row. Multiple instrument and effect editors can stay open together; closing one leaves the others visible. Reopening a closed editor centres it again.

Arranger hosts instruments directly: select the track and use **BUILT-IN**, **SAMPLE** or **VST / AU** in the inspector’s **SOUND ASSIGNMENT** card. With **VST / AU**, choose an instrument in the browser; its new editor opens immediately. To reopen it, use the **keyboard** button below the gear. Press **▶** to hear the project notes.

Tempo and position belong to the song; internal engines do not need LINK or SYNC DAW.
To continue in another DAW, use the MIDI or stems in chapter 4.

### Saving and checking plugin presets

When a plugin stores a complete preset in the recognised format, Arranger restores that native state without overwriting it with the additional parameter snapshot. Other state formats retain the existing compatibility fallback.

1. Open the project in the updated version of **Arranger** and select a track with an assigned **VST3 / AU** instrument. Use a project copy for this test.
2. Open the instrument editor with the inspector’s **keyboard** button. Choose a recognisable preset and, to test parameter recall too, optionally change one plugin control. Listen to the part so you can recognise its sound.
3. In **Arranger**, press **SAVE AS** and give the `.fga` project a new name. Saving a preset inside the plugin is separate from saving the project: save the project after your changes too.
4. Close the project and reopen the copy you just saved. Open the plugin editor again, check the preset and edited control, then press **PLAY** to compare the sound.
5. With that track selected, use **EXPORT → Selected WAV track**, choose for example **48 kHz / 24-bit PCM**, confirm the destination and listen to the exported WAV.

This procedure checks preset and parameter recall in your own installation. If the sound differs, keep both the original and the test copy; note whether the displayed preset changes, an edited control changes or the plugin stays silent. A preset absent from an older save cannot be reconstructed from the track name alone: select the intended sound again and save it in the project copy.

---

## 6. Building a track: intro, break, drop

### Techno and Electro House

Techno and Electro House use dedicated drum, bass and lead generators. Regeneration varies rhythmic figures, motifs and responses; Electro offers eight minor progressions and offbeat swing. Techno retains a four-on-the-floor kick and varies tonic drones/two-chord vamps in Dorian, Aeolian and Phrygian. Intro/outro entries adapt to section length. Piano and guitar supply dedicated support parts; strings are omitted from automatic generation. Explicit requests for the original instruments use their shared Dance Stabs vocabulary. Saved notes change only when regenerated.


**NEW ARRANGEMENT** changes the structure by reusing MIDI from matching existing sections. It retains notes, dynamics, sounds, effects, BPM and harmony. Longer sections repeat the stored take; shorter ones keep the loop source. Independent timelines and handwritten MIDI tracks stay at their absolute positions. Use **GENERATE SONG** to write new notes. Song length derives from the genre’s sections, complete harmonic cycles and groove development. Longer evolving motifs have room to unfold; dense grooves may answer sooner. There is no minute target.

**Song structure.** In the menu beside **GENERATE SONG**, **SONG STRUCTURE** has three ready lengths: **Radio** 3:30, **Full song** 6:00 and **Extended** 7:30. They lay the form out again with the notes you have, as NEW ARRANGEMENT does, and set the target duration. **Save this structure...** keeps the kind, name, bars and energy of the sections: you find it in any project under **YOUR STRUCTURES**, without chords or notes. Applying one turns on **KEEP THIS STRUCTURE IN NEW SONGS**: GENERATE SONG writes new music and leaves sections and lengths as they are. You can turn it on for a form you built yourself too. Unlock tracks and clips first.

**Variation between sections.** In the same menu you choose how far later verses and drops go from the first ones. **50 %** is the song as it is written. With **25 %** later sections take up the first of their kind, chords included, and the last drop keeps its own notes; **0 %** takes that one up too. The drums always keep their last phrase, which leads into the next section. **75 %** gives later sections another piano and guitar accompaniment, **100 %** another bass, shaker and conga as well; melody and kick stay. Parts that would hold a semitone against the rest do not change. The song as written always stays in the project: go back to 50 % and you have it note for note. A clip or section you regenerated by itself stays as you chose it, and locked clips do not change.

At the bottom of the same list, **Drums only**, **Accompaniment only** and **Lead only** give each group its own level; **As the song** puts it back with the others. The accompaniment takes up the chords of the first section only if the lead stands on them, and the kick never changes.

**KEEP THE CHORDS CLEAR OF THE LEAD** leaves out or shortens the piano and guitar notes that would hold a semitone, or a minor ninth, against the melody. At least two notes of every chord always stay, and so do suspensions that resolve. It is on in new songs; untick it and the chords play in full again. Notes you wrote are never touched.

| Part | How to use it |
|---|---|
| **Intro** | Rhythmic phrases provide room for the DJ blend; chords, bass and other instruments then enter progressively within the intro. |
| **Main** | The principal groove. Establish the song's progression and sound here. |
| **Breakdown** | Some breathing room, changing the space and the instruments' roles. |
| **Build-up** | A rise towards the return, in styles that call for it. |
| **Drop** | The full groove comes back. It need not sound exactly like the first main part. |
| **Outro** | Instruments leave progressively within the outro. The final rhythmic phrase allows the next blend; no separate mixing passage is appended outside the song. |

The form follows the style. **Deep and Chill** develop through longer passages; **Jackin'** uses short breaks and returns; **Garage & UK** has two drops and a cut; **Soulful and Gospel** use answers and reprises; **Afro House** builds on syncopated toms and bongos over a steady kick, with minor vamps, and every song has its own clap and snare figure; **Latin House** plays clave, cowbell, timbales and a piano montuno with brighter chords that move every bar; **Funky & Disco** moves between verses and choruses.

Tempo is chosen within the genre range: Soulful 118–125, Deep 115–125, Garage & UK 130–135, Afro House 116–124, Latin House 120–127 BPM. The tempo control normally uses the selected style’s range; AI songs with free tempo use 30–300 BPM. Neo Soul / Broken and Chill / Pads retain their slower warm-up character. Duration in seconds is `bars × 240 / BPM`.

The song keeps its base groove across sections, changing performance, density and roles. Generated sections follow eight-bar phrases even with three, five or seven chords; the harmonic cycle continues across section boundaries instead of always restarting at chord one.

### Change only what you need

**Regeneration and sound.** **GENERATE SONG** draws a different key, chord progression and bass figure, a new tempo inside the genre range, density and swing within the style, and new section lengths in 8-bar phrases. Section order and types stay. Genre, assigned instruments and mix remain. Audio clips and handwritten tracks no longer hold the form back: they keep their place in time, and audio clips keep matching their audio at the new tempo. Locked tracks or clips freeze the form. If a locked track or clip contains harmonic notes (piano, bass, strings or guitar), the shared key and progression also stay unchanged; unlock those parts to draw new harmony. Locked drum parts do not prevent harmonic changes.

**REGENERATE TRACK/SECTION/CLIP** changes the selected musical parts within the current key and progression. Regeneration switches targeted tracks to automatic patterns and clears fixed Riff seed overrides, including when a factory preset or hand-edited grid was selected. The piano, guitar, bass and strings are also given a new role (leading, supporting, answering, arpeggio, held chords). Piano figures follow the song genre: house, '90s piano house and dance stabs keep the classic loops, and every other style draws its own riff. String stabs are rewritten with that new figure. Guitar and drums stay in the song genre, each on its own rhythm. Locked piano/bass grid segments are retained. These pattern settings belong to the track; notes outside the selected scope stay intact. A track keeps one motif across its sections, and drum stems generated together share one kit motif. Bass variations change rhythm as well as chord tones; sustained holds and the first pitched anchor in each bar remain.

**APPLY TRACK / APPLY CLIP** writes the current parameters without drawing another take or harmony. Use APPLY to render a chosen preset, edited grid or explicit Riff seed. NEW RIFF prepares another riff; NEW FEEL changes humanisation. **RND LANE** draws a new drum-lane take. Saved `.fga` projects retain musical takes; UNDO restores notes, harmony and pattern settings. Timbre is controlled by Sound, your sample or your assigned plugin.

| Button | What changes |
|---|---|
| **GENERATE SONG** | New key, tempo, progression, bass figure, 8-bar section lengths and patterns. Locks freeze the form; locked harmonic notes keep the harmony. |
| **REGENERATE TRACK** | The selected instrument throughout the song. |
| **REGENERATE SECTION** | This section across all unlocked tracks. |
| **REGENERATE CLIP** | Just the selected track in this section. |
| **NEW ARRANGEMENT** | Rebuilds the form using existing MIDI parts without regenerating notes. Unlock tracks and clips first. |

**Room between the parts (interlock).** On every offbeat of a verse or drop at most two melodic parts play (keys, guitar, strings, lead), three in Afro and Latin; the bass, the kick and, in Afro and Latin, the congas, snare and closed hat take one place, but it never goes below two. It is a declared ceiling, not a target: where two parts or fewer meet, the interlock changes nothing. The floor stays at two because with one, which part keeps the offbeat would depend on what the others had already given up, and regenerating one track would differ from the whole song. The accent the band closes a phrase with is a shared gesture and is exempt. The part leading the section never gives up its attacks.

**Right-click a section:** rename, duplicate with its notes, move, remove, change length or musical role. **+ SECTION** opens a menu to choose the role of the section inserted after the selected one. Dragging a section-header edge changes the guide while preserving clips and automation at their musical positions. To extend the music, resize a clip loop, duplicate parts, write notes or regenerate.

> Try this: duplicate a drop, change only the bass in the second copy, then make the piano sparser. Keep a recognisable idea and change who carries it.

### Track volume automation

During **Play**, the inspector volume, track mixer fader and instrument-panel volume follow the effective **base gain × envelope** value. Both master controls follow the master envelope too. Readback uses the audio position, including seeks and loops. Stop or envelope bypass restores the base gain display. A 200% envelope can show a value above the base control's normal +6 dB limit.

Visual updates do not modify the project, MIDI or Undo history. Readback pauses while you drag a control or edit its numeric field. Manual changes during Play trim the base gain by the change from the displayed value: the envelope stays intact and following resumes after the gesture. This does not write automation.

In the arrangement view, **A** in each track header opens its volume lane. **AUTOMATION** shows or hides the selected track’s lane. Lanes start hidden and automation starts bypassed, leaving the instrument fader in control.

- Click in the lane to add a point and enable automation. The first edit also creates unity-gain endpoints.
- Drag points to change time and level. Timing snaps to one beat; hold **Shift** for free timing. Zoom in for precise editing.
- **Alt-drag a segment between points** to bend its rise or fall; the centre is linear.
- Right-click to delete a point, reset its outgoing curve, clear the envelope, or enable/bypass automation.
- **ON / BYPASS** at the left enables or bypasses the envelope while retaining points. Hiding a lane with **A** does not change playback. Point edits support UNDO/REDO.

Values multiply the track fader: 0% is silence, 100% leaves the level unchanged, and 200% adds about 6 dB. Gain changes continuously, including sustained notes and effect tails. Values hold before the first and after the last point. It works with built-in sounds, samples and VST/AU instruments, during playback and WAV/MP3 mix and stem export.

Envelopes are saved in `.fga` projects, independently of BPM and MIDI regeneration. Inserting, duplicating, deleting or moving sections moves their points too. Changing section length scales its envelope times. NEW ARRANGEMENT copies section-bound track and master envelopes into the reused sections and adapts their duration; independent tracks retain absolute times. Old projects open with automation bypassed. Lane visibility belongs to the current editing session and is not saved in the project.

Volume automation **does not change note velocities or export MIDI CC**: it is DAW audio gain. Original engine dynamics still work; extra arranger velocity ramps previously used to imitate fades are removed. Export audio to carry the curves into another application; MIDI retains musical notes and original CC.

### Pan, master and VST parameters

**Pan** knobs also follow their curves during Play. Guide-sound **Tone, Reverb, Chorus, Pump** and Studio **Cutoff/Resonance** controls show the automated parameter and return to stored settings on Stop or bypass. Plugin windows receive parameter notifications; their visual response also depends on the plugin. Manual gestures adjust the base value without writing points. With absolute automation active (pan and parameters), the curve continues to determine the sound until you edit or bypass it.

Press the track’s **A**, the automation button in **EFFECTS**, or the lane title. Select **Track and master**, **Sound**, **Instrument**, or a numbered **Effect** instance. Search a parameter and double-click it, or press **SHOW AUTOMATION**. Existing lanes are identified and reused instead of duplicated. **Existing automation** lists saved curves; **Remove lane** removes only the selected parameter curve, with Undo. Up to **32 parameter lanes per track**, in addition to volume, pan and master. VST/AU lists contain the automatable parameters actually exposed by that plugin. Guide sounds offer tone, reverb, chorus and pump; samples offer filter cutoff and resonance (automation enables the filter without changing the saved sampler settings). Slice-key mapping remains in Studio.

Draw points and curves as for volume. **Pan** moves from left through centre to right; **Master volume** controls the whole song’s output. The master envelope is shared: selecting it from another track shows the same curve. Plugin parameters use their normalised range. Curves affect audio exports; MIDI files do not transfer them to another instrument.

**Master tempo** (AUTOMATION, in the Volume / Pan list) is the song's tempo lane, as in a professional DAW. Without it the song always plays at the constant BPM of the header: the arranger never writes or changes this lane, only you do. Draw points to change the tempo at a position (a step) or ramp between two points (a ritardando or an accelerando), from 30 to 300 BPM; the value shows in BPM, and the header LCD lights **TEMPO** while the curve is active. Moving, resizing or deleting sections moves the tempo points with them. Playback, target duration, VST3 host playhead time, WAV/MP3 export and stems follow the lane, the clock and ruler show the real time, the MIDI export carries the tempo map (a tempo event every 1/16 where it moves) and the arrangement text file lists the BPM per bar. Track freeze is disabled (and unfrozen automatically) while Master tempo automation is active. **Bypass automation** in the lane's menu, or **Remove lane** in AUTOMATION, returns to the constant BPM. Imported audio and sample loops in sync keep the header's BPM: they are not time-stretched along a tempo change.

The menu also offers **Random automation for this lane/track**, **Lock this lane**, and **Write automation when regenerating**. Check the latter before regenerating if you want to retain hand-drawn curves; lock the lane you need to protect. Edits support Undo. To remove only a plugin lane, choose **Remove this plugin lane**.

---

## 7. Soulful and jackin’ house recipes

| Sound | Settings |
|---|---|
| **Classic '90s deep house** | A Dorian · *Dorian Vamp i – IV* · 9ths · Close · *Classic Offbeat Stabs* · Swing 20% · Gate 40% |
| **Kerri Chandler style** | F Minor (Aeolian) · *Late Night i – VII – VI – VII* · 11ths · Wide · *Deep Chords* · Swing 30% |
| **Gospel / soulful** | Eb Major · *Gospel Lift IV – V – vi – I* · 9ths · Drop 2 · *Gospel Bounce* · Fills every 4 bars |
| **Funky disco house** | C Mixolydian · *Mixo Groove* · 7ths · Close · *Nile Chops* or *Funk Clav Chops* · Bass: Octaves |
| **Jazzy late night** | D Major · *Circle of 5ths vi – ii – V – I* · 11ths · Rootless · *Neo Soul Lazy* · Humanize 40% |
| **Modern / quartal** | G Dorian · *Deep Minor i – v* · 9ths · Quartal · *Broken Beat* · Swing 15% |
| **Soulful grand** | Eb Major · *Soulful Gospel I – iii – IV – V* · 9ths · Drop 2 · Sound: *Soulful Grand* · *Soulful Sunday* · Strum 25% · Reverb 40% |
| **'90s house piano** | C Minor (Aeolian) · *Jackin' Minor i – iv* · 7ths · Close · Top +8va · Sound: *House Piano* · *Classic Offbeat Stabs* |
| **Jackin' organ** | G Dorian · *Deep Dorian i – ii – IV – i* · 7ths · Close · Sound: *House Organ* · *Jack Organ Pump* · Swing 40% |
| **Jackin' house** | A Minor (Aeolian) · *Jackin' Minor i – iv* · 7ths · Close · *Jackin' Stabs* or *Jack Bounce* · Swing 40% · Gate 35% · Bass: Octaves |
| **Gospel slide** | Eb Major · *Turnaround I – vi – ii – V* · 9ths + altered V · Drop 2 · Approach chord: From above · *Gospel Bounce* · Strum 20% |
| **Floating deep sus** | F Dorian · *Dorian Vamp i – IV* · Sus (9sus4) · Wide · *Deep Chords* · Reverb 40% |
| **Lydian dominant funk** | E Lydian Dominant · *Lydian Dom Funk I7#11 – II* · 9ths · Shell · *Funky Upstrokes* · Swing 30% |
| **Dark Afro-deep** | A Phrygian Dominant · *Dark Deep I – II* · 7ths · Drop 2+4 · *Deep Sway* · Gate 70% |
| **Random inspiration** | 🎲 RANDOM + 🎲 NEW RIFF a few times, Density 30–60%, then export what you like |

Apply these settings in the track panels using **APPLY TRACK / APPLY CLIP**.
Then build your song with the examples below.

### Soulful: piano in front, guitar in the spaces

1. Choose **Soulful** and a groove, then **NEW ARRANGEMENT**.
2. Start the piano with **Rhodes (FM)** and seventh or ninth chords.
3. Listen to the main part. If it is too busy, lower piano density and click **APPLY CLIP**.
4. Keep guitar in accompaniment and mute lanes that cover the piano.
5. Lock the piano take you like, then try **REGENERATE TRACK** on bass.

### Deep: fewer notes, more room

1. Choose **Deep** and generate the form.
2. Try a compact piano register, longer gate and fewer notes.
3. Choose a **Sub** bass feel. Keep strings as support and listen to the break.
4. Duplicate a main part and change just one or two instruments in the reprise.

### Jackin': short grooves and strong returns

1. Choose **Jackin'** or **Jackin' Piano**.
2. Start with short piano gate and more swing.
3. Strip back the break to set up the return: a **REGENERATE CLIP** on piano may be enough.
4. Keep the kick recognisable and compare the return with what came before using **LOOP CLIP**.

### Funky & Disco: let guitar lead

1. Choose **Funky & Disco** and generate the song.
2. Open guitar and enable **SOLISTA**.
3. Listen to DOWN, UP, CHANK and OCTAVE in context; lower lanes that overlap too much.
4. Try strings in the chorus and leave more space in the part before it.
5. Check intro and outro: entrances and exits should follow the genre’s phrases; the first and final rhythmic phrases leave room for blending.

---

## 8. FAQ and troubleshooting

**I changed key, but still hear the old chords**

You have prepared a new key while the clips still contain their previous notes. Regenerate the relevant harmonic instruments. Check locks: a locked part keeps its notes.

**I cannot hear anything**

Check the **speaker icon → Audio device / buffer**, output device, PLAY, master level and MUTE/SOLO. Click **BUILT-IN** in the track panel to try the guide sound. If that works, check the assigned sample or VST.

**A VST or sample cannot be found**

The project remembers its path, but the file may have moved or may not be installed here. Relink it with **LOAD SAMPLE** or **LOAD VST3 / AU**. Check the plugin's architecture and its authorisation. Missing instruments must be relinked before audio export.

**How do I keep edited notes while trying other takes?**

Enable **LOCK CLIP** for that part, or **LOCK TRACK** for the instrument. Use NEW on other elements. You can still edit locked material manually.

**The plugin returns to its factory preset when I reopen a project**

Follow [Saving and checking plugin presets](#saving-and-checking-plugin-presets): choose the sound, save the project in Arranger too, and reopen that exact file. The plugin’s own save command stores its preset but does not update the `.fga` by itself. Test with a copy and retain the original.

**I press EXPORT in the encoding window but no destination appears**

Check the version in **OPTIONS → ABOUT**. The file/folder chooser should follow encoding selection; rendering and playback suspension begin after confirming the destination. If the transition stops, note which window remained open and the app version.

**What determines the duration?**

Genre sets the musical form; the groove and harmonic cycle determine its development in complete phrases. Changing BPM changes the resulting duration without forcing a new bar count.

**Where are recording, automation and effect chains?**

**STUDIO → RECORDING** provides MIDI and input/master audio takes, take import and track bounce. The mixer provides groups A/B and reverb/delay sends; arrangement lanes automate volume, pan, master and VST/AU parameters. Each track has an instrument and up to eight serial effects, with latency compensation. The master also has a dedicated insert chain. External bus inserts, external audio sidechain, destructive audio editing, audio-track warping and MIDI controller automation recording are not implemented.

**RECORD AUDIO is disabled, or no input is captured**

Configure an audio device using the speaker icon. For **Audio input**, check the device, channels and system permissions; **Master mix** captures the audible song output instead. Finish any MIDI take or export first. If **USE AUDIO TAKE** stays disabled, read Studio’s message: the take may lack audio after latency preroll or exceed sampler limits.

**I cannot hear an imported take**

Master takes start muted to avoid doubling the mix. Select the new track and check Mute, Solo, clip position and the song loop. Its WAV remains on disk after Undo.

**A Crash or another sample stops too soon**

Choose **One-shot** in Studio to play to the end with a short MIDI trigger. In **Classic / gate**, note length controls release: drag the note’s right edge in the piano roll. Also check the region end and envelope.

**My MIDI file will not import**

Use a PPQ MIDI file; SMPTE files are not supported. Import fills the selected clip up to its section length; it does not reconstruct an entire external song automatically.

**What’s new in the latest version?**
Find version-by-version changes in the [changelog](../CHANGELOG.md) and on the
[Releases](https://github.com/wsx79/fasegroovearranger/releases) page.

**Does the app connect to the internet or collect data?**

Release checks use GitHub and can be disabled. AI composition connects only when you press COMPOSE, sending your request, track/section names and musical context to the chosen service. Audio, paths and plugin states stay local; keys stay in memory. See Privacy for details.

---

## 9. Listen to my music

Fase Groove Arranger is made by **Fabio 'Pitch' Serra**, DJ and producer. If you like the sound of
this app, you'll probably like my tracks too:

- 🎧 **Listen to my productions on Spotify:** [Fabio 'Pitch' Serra on Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)
- 🛒 **Download my tracks** from all the major digital music stores: just search for
  **Fabio 'Pitch' Serra**.

Thanks for listening and for supporting independent music! 🎹🔥

### Credits, support and privacy

**Fase Groove Arranger is by Fabio 'Pitch' Serra / FS Pitch, DJ & Producer.**

[Listen to Fabio 'Pitch' Serra on Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)

[Buy me a coffee on Ko-fi](https://ko-fi.com/fabios1979)

[Support the project with PayPal](https://paypal.me/fabios79)

Development assistance: **Claude (Anthropic)** and **Codex (OpenAI)**, AI coding assistants. Open credits, licences and privacy through **OPTIONS**.

[Source code and the Fase Groove family](https://github.com/wsx79/fasegroovearranger)

The app is free and open source, **GNU AGPL v3 or later**, built with JUCE and the Inter typeface. Its original engines work offline, with no analytics or automatic uploads. AI composition is optional and sends only the disclosed musical context to your chosen service. External links open your browser only when you choose them. Your samples and plugins keep their own licences and terms; Privacy and Licences are included in the package.


## Selection, snapping and interface memory

In the piano roll, **Select** chooses a group of notes. Play (or Space) auditions only those notes and stops at their end. Enabling Loop repeats that selection without changing clips, mute/solo states or project loop locators. With no notes selected, ordinary project playback remains available; the clip audition button retains its function. Repeated **+12 / −12** edits retain the note selection.

The **Grid/Snap** menu above the tracks snaps clip moves, clip edges and loop locators: one bar is four beats; one beat is a quarter note in 4/4. Turn **SNAP** off for free positioning; Shift does the opposite of SNAP during a drag. It does not quantise existing MIDI notes; use Quantise in the piano roll for that.

Closing the app saves mixer/inspector visibility, panel dimensions, zoom and window state. The X beside Full Screen uses the normal unsaved-changes close flow. Clicking the Fase Groove Arranger name/logo opens credits. The first launch opens Info with an invitation to support the project.

## Pitch readout and sample note map

Click the pitch readout to cycle **last pitch**, **time-weighted average** and **dominant note**. Average uses stable readings and also displays the most frequent note. Statistics belong to the current sample/track and reset when the monitored source changes. Noise, transients and polyphonic audio may not have a stable pitch.

**Notes**, beside the pitch readout, toggles an estimated note/chord map on the original sample waveform. Analysis runs in the background and changes neither the sample nor slices or MIDI. This is an advisory visual estimate, not MIDI transcription or guaranteed chord recognition; long recordings use coarser time resolution. The Samples browser opened from the upper toolbar has its own X in the header. Studio has an internal X close button, available even when the system title bar is hidden.

## Automation scope and master effects

Click **Automation** to open the picker: inside it, **Track** (default) shows the selected track’s lane and **All tracks** shows every track’s lane. **Hide automation** hides the lanes. The scope controls stay inside the picker, leaving the main toolbar uncluttered. The parameter picker has an explicit X close button. The Progression menu displays the preset recognised from the current harmony; custom progressions are not assigned an incorrect preset name.

**Effects** on the mixer master, or beside Bus & Send in the compact lower bar, opens the master insert chain. Add multiple VST3/AU effects, open editors, rename, reorder, bypass and remove instances. The chain and native plugin states persist with the project. Complete mix exports include master inserts; individual stems exclude them.

## Techno and electro house: hooks and support parts

Only **Techno** and **Electro House** use the revised lead: repeatable small-note motifs, phrase responses and controlled registers. Piano and guitar can supply sparse stabs, intervals and supporting parts. Their track names identify the MIDI generators: **customise these parts with external synths or sounds appropriate to the genre**. Internal sounds are listening guides. Other genres and rhythmic parts remain unchanged.

Electro House uses **natural minor (Aeolian)**, eight progressions and one or two bars per chord. Offbeat or syncopated drop stabs use complete triads with an octave doubling; nearby inversions reduce voice movement. Two-bar lead motifs use the nearest octave and weak-beat sevenths/ninths.

Techno varies Dorian, Aeolian and Phrygian tonic drones/two-chord vamps. Sparse fifths develop into octave, seventh or suspended voicings. A native Tone build envelope is added when no user-owned Tone lane exists and the track is unlocked; map external synth filters using their own parameters. **Random Chords** retains manually authored chromatic slots and uses the electronic genre pool for the remaining slots. Saved MIDI only changes when regenerated. UK Garage starts with minor harmony while retaining its broader regeneration vocabulary.

AI compositions with notes extending beyond their pattern have those tails trimmed. Simultaneous Lead notes keep the strongest voice (highest pitch on velocity ties), with overlapping tails shortened; the summary reports the adjustments. Invalid structure, disabled tracks and out-of-range MIDI notes remain errors.

Generated chromatic chords remain eligible for repeated **Random Chords**; selecting a custom chromatic chord protects that position. Selecting a progression preset clears those manual overrides. Projects saved before 0.31.11 did not distinguish the two origins: their chromatic slots are conservatively treated as manual. Select a preset again to start a freely regenerating progression.

The generated native Techno Tone build follows the current song structure when you regenerate the song, even with random automation disabled. Changing genre removes that generated lane. Track, clip and lane locks protect it; editing its points, bypass or randomisation directly makes it a user-owned lane. Existing user Tone lanes are preserved. Older projects have no Tone provenance: to opt into the refreshed generated envelope, remove the old Tone lane and regenerate a Techno song. The electronic generators start at Close/triads; their audible section inversions and voice leading are generated by the dedicated genre patterns.

Structural Undo checkpoints refresh the last active visible plugin editor, including edits that send no JUCE notification. Losing editor focus also marks its state for refresh. Other instances retain their caches; mixer gestures avoid state reads and explicit project saves read all states. This fallback is covered by the native test plugin; Serum/Vital native-editor compatibility still requires testing with those products.

## Harmony consistency and MIDI key names

**A song develops its harmony.** GENERATE SONG gives the drop (the chorus) its own phrase, chosen among the genre's progressions and others in the same scale, in the same key and starting on the tonic. In one song out of three the phrase is twice as long: its first two chords return and the ending changes. A later drop takes another one, in many songs with the same two opening chords. Chords do not always last one bar: the first may hold for two, a long one may lean on a short one, the last bar may have two. In some songs the verse stays on two long chords and the chorus moves twice as fast; the breakdown takes two of the drop's chords at half the speed; the build-up reaches the dominant (a major V, in minor keys too) by a road chosen song by song: two chords, the main loop opening at its end, a different chord before the dominant, or four chords that rise. A second build-up takes another one. The bass holds the fifth of the key; where that would clash with the chord it waits on the tonic. Deep House, Afro House and Chill keep the main loop in the drop (only the breakdown and the build-up change); Techno and Electro keep one loop. These section chords are automatic: a new song renews them, and the ones you edit in a section stay yours.

**Parts that sound as one band.** After generation the arranger also:
- keeps the bass on chord tones (root, third, fifth, seventh) on beats 1 and 3, and on 2 and 4 when a held note would sit a semitone from the root; chromatic approach notes on the weak 16ths stay;
- moves a strings or guitar note that would sit a minor second or ninth from a piano or lead note an octave away (or leaves it out of the chord);
- keeps piano, strings and guitar out of the bass register while the bass plays (nothing under the bass note, no strings or guitar under E3);
- brings back the lead's motif: in each 8-bar phrase the third pair of bars returns to the first pair's rhythm and shape and the fourth to the second, moved to fit the chords, the last note resolving on a chord tone (A B A′ B′);
- plays piano, strings and lead in a pocket: each part keeps its own placement (behind, ahead, swung) within about 6 ms instead of scattering, and the lead's dynamics follow the phrase;
- in songs with drops, thins the band (not the drums) in the main parts, so the drop is the fuller section;
- outside the drops gives the piano and the guitar two roles: when the guitar is busy (3 strums a bar or more), every other strum on the same 16th as a piano chord goes (at most a third), so they answer each other.

**The form follows the genre.** A new song's form is built the way these genres are: Afro House and Deep House go from the intro into the groove (the breakdown comes later); every drop is prepared by a build-up (the last 8 bars of a section of 16 or more before it, or an 8-bar breakdown turned into one; it usually stops before the drop, one in eight runs straight in), except in Neo Soul and Chill (song forms) and the jackin styles (groove to groove); an intro drops straight into the groove, and a drop that follows a drop continues it. Every song has two drops at least: the hook returns after the verse comes back or a second break. A form you wrote stays as written.


Generated guitar/lead parts and hand-entered guitar lanes use the same chord adapter. Supported minor-major sevenths, diminished sevenths and dominant flat ninths retain their quality; a 7ths dominant does not gain a flat ninth simply from manual insertion. The smaller guitar/lead vocabulary can still omit unsupported upper extensions.

AI progressions contain 1–8 entries, each a zero-based degree from 0 (tonic) to 6 (seventh). A valid progression without degree 0 keeps its numbering. Invalid indices are rejected with a range error; they are neither clamped nor guessed to be one-based.

The key selector, export names and MIDI signatures use consistent sharp/flat spelling, including Gb major and Eb minor. Standard MIDI key-signature events encode only major/minor: modes retain their parent signature, while a readable text event records the actual tonic and mode. Natural, harmonic and melodic minor retain the minor flag. Existing stored notes change only when you regenerate or edit them.

The .fga project icon is a white folded-corner document with the Arranger logo in its centre, distinguishing projects from the application. Windows installers register the dedicated project icon; macOS bundles include it in the document-type declaration.


Fullscreen retains **Options** and the exit **X**. The outlined sound-source button identifies Built-in, Sample or VST/AU; click it again to choose another sound. The converging-input arrow opens **Bus & Send**.

Startup shows a loading screen. Opening a project displays progress as plugins are restored, closing the indicator when restoration finishes, including missing plugins. A plugin that temporarily blocks its own initialization can pause visual updates.

In **Studio**, a single sample audition finishes automatically and enables **Play sample** again. **Notes**, **Amplitude envelope** and **Audition loop** retain their choices across instrument changes and application restarts. Sound parameters remain track-specific. Resize the window using its borders or lower corner; closing and reopening restores the standard size.

New arrangements and regeneration develop later Main/Drop sections with stronger dynamics and, in non-electronic genres, more guitar answers and percussion. Kick and bass retain their foundation. User patterns and locked parts are respected; intro/outro retain their mixing roles. Existing projects keep their stored notes until regeneration.

### Return and master insert automation (0.57.12)

Open master FX or return A/B’s chain in Bus & Send. Choose Automation, the insert and its parameter, then show the lane. This reuses the selected track’s existing timeline lane: its title explicitly names **Master / effect / parameter** or **Return A/B / effect / parameter**; the track’s routing is unchanged. Add and drag points as with track automation; bypass, curves and Undo/Redo work the same way. Use the track’s own automation selector to return to its lanes.

The new data is optional in format 7. Existing projects remain readable; use 0.57.12 or newer to retain rack automation and new loop-note flags, and save a copy before opening older versions. Historical keyswitches without ownership metadata are not guessed and deleted: they may be real musical notes.

Insert numbers show serial order; arrows and the path row identify groups, master and active sends. Freeze uses the shared sample-memory budget and can be rejected when insufficient space remains.
