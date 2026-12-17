<p align="center"><img src="Resources/arranger.png" alt="Fase Groove Arranger" width="160"></p>

<h1 align="center">Fase Groove Arranger</h1>

<p align="center">
  <b>A standalone MIDI arranging workstation for the Fase Groove ecosystem.</b><br>
  by <b>Fabio 'Pitch' Serra</b> · Windows, macOS &amp; Linux · free and open source
</p>

<p align="center"><b>🇬🇧 English</b> · <a href="README.it.md">🇮🇹 Italiano</a></p>

<p align="center">
  <a href="docs/GUIDE.md"><b>📖 User guide</b></a> ·
  <a href="CHANGELOG.md">🆕 What's new</a> ·
  <a href="#build-and-run">⬇️ Build and download</a> ·
  <a href="#ecosystem">☕ Support the project</a> ·
  <a href="PRIVACY.md">Privacy</a> · <a href="LICENSE">License</a>
</p>

---

**[Download the latest release](https://github.com/wsx79/fasegroovearranger/releases/latest).** Verified Windows, macOS universal and Linux packages are under **Assets**. This is an initial development application.

Create a complete song with the original Piano, Drums, Guitar and Lead engines: Intro → Main → Breakdown → Build-up → Drop → Outro. Choose from 15 genres, including Techno and Electro House, edit the generated notes, assign sounds per track, and export the mix or individual stems.

By **Fabio 'Pitch' Serra / FS Pitch — DJ & Producer**. Development assistance: **Claude (Anthropic)** and **Codex (OpenAI)**. Free software under **AGPL-3.0-or-later**.

**AI COMPOSER** writes editable MIDI notes and a full arrangement from your request, using your assigned instruments. Choose OpenAI, Claude, Gemini, DeepSeek, Groq, OpenRouter Free or Ollama, review the preview, then APPLY with Undo. Local Ollama is the initial choice: no API key, with automatic installed-model discovery and connection checks. Ollama and a downloaded text model must be available on your computer. Online APIs need your own key; keys stay in memory. Cloud model catalogues can be refreshed from the composer; Groq, OpenRouter Free and some Gemini models offer limited free API access. [AI setup and free APIs](docs/GUIDE.md#ai-services-models-and-free-apis).

Separate instrument windows, a global Lead octave and handwritten MIDI tracks (**+ MIDI**, up to 32 tracks in total). Double-click inspector or mixer names to rename tracks. Piano regeneration selects more distinct rhythmic figures within the same genre.

Click the section-name header to listen from a position; clip selection preserves playback. Drum hits support MIDI length editing and natural sample tails. Instrument and VST windows stay on top and reopen centred.

![Fase Groove Arranger](docs/images/guide_arrangement.png)

The DAW workspace includes a side inspector, eighteen-channel mixer and master, bar ruler and loop locators, independent clip editing (split, cut/copy/paste, duplicate, delete, move/copy and multi-selection), fit-to-song and playback following. The section lane above the tracks is an editable guide; guide edits preserve MIDI positions.

Zoom follows the mouse pointer (ruler wheel or Ctrl/Cmd+wheel); Shift+wheel scrolls horizontally. Z frames the selection and Ctrl/Cmd+L loops it. The MIDI editor also supports arrow-key nudging, octave steps, cut, duplication and paste at the cursor.

## What is implemented

- The original, vendored C++ generation engines run inside the application; no Fase Groove plugin installation is required.
- 18 tracks in musical order: Kick, Snare, Clap, Rim, Closed Hat, Open Hat, Ride, Shaker, Tambourine, Conga, Cowbell, Tom, Crash, Bass, Piano, Strings, Guitar and Lead.
- Lead is a dedicated melodic track with the original monophonic generator and four guide synth sounds; old projects gain an empty Lead track without changing their existing content.
- A compact four-card inspector keeps sound, mix and clip actions readable and preserves the existing actions.
- The guitar stays together as one instrument, preserving its playing lanes internally.
- Full-song, single-track, single-section and single-clip generation, deterministic stored takes, track/clip generation locks, and 40-step undo/redo.
- Genre-specific forms whose length follows the groove and complete harmonic phrases. Musical intro/outro development uses the original engines, without a fixed duration target or forced silent harmonic windows.
- Six musical section types, duplication, ordering, renaming and adjustable bar lengths.
- Key, 13 scales, chord progression library, chord colour, voicing, bass/strings patterns, tempo, density, swing and humanisation.
- Separate instrument panels and large MIDI editors, isolated drum lanes, all guitar lanes together, original guitar-soloist/piano-comping logic, and per-instrument generation settings.
- Editable piano roll: draw, move, resize, delete, change velocity, select multiple notes, quantise, transpose and copy/paste. Import standard PPQ MIDI into a selected clip.
- Native audio playback, seeking and song/section loops; per-track gain, pan, mute, solo and meters; master level.

<p><img src="docs/images/asio-compatible-logo-bw.png" alt="ASIO Compatible" width="110"></p>

- Windows: ASIO® driver support for low-latency audio interfaces (Steinberg ASIO SDK 2.3.4, GPLv3 option). ASIO is a registered trademark of Steinberg Media Technologies GmbH.

- Original synthesized guide sounds, user audio samples with adjustable root note, and one native VST3/AU instrument plus up to eight serial insert effects per track and a separate master insert chain. Plugin editor and state persistence. The plugin browser matches the FaseGroove groove browser: FaseGroove engines first, then manufacturer groups, with search. Startup scans the configured VST3 locations; the known list is a JUCE KnownPluginList. Configure plugin locations in OPTIONS → SETTINGS → PLUGINS.
- **STUDIO**: inspector access for sample tracks, wheel/pinch waveform zoom, transient/equal slicing with an always-visible keyboard and sounding-note display, undoable defaults, descriptive tooltips, portable presets, independent tempo/pitch sync, MIDI note recording, stereo input/master WAV takes with sample-track import and track bounce, two groups and shared reverb/delay sends. Collect & save and relink make sample projects portable. See the [guide](docs/GUIDE.md).
- Mixer output selection M/GA/GB, per-track A/reverb and B/delay toggles, and a dedicated Bus & Send panel with four vertical strips, rotary sends/Pan/effects, aligned dB faders/meters and M/S.
- Studio instrument view: a single full-width waveform, five compact knob/value/caption modules, playback-mode selector and audio drop loading.
- Studio sample audition: isolated Play/Stop and optional repeat, with live sampler edits, MIDI note feedback and an audio tuner showing detected pitch, cents and Hz.
- Sample browser (**B**): saved sample folders and favourites, breadcrumb and history, search, type filter and sorting, file info, preview, and loading into a track's sampler by double-click or drag onto the track.
- Project files (`.fga`), atomic saves, periodic local autosave and missing-instrument relinking.
- Multitrack MIDI and individual MIDI files; stereo 24-bit WAV and 320 kbps stereo MP3, for a mix, one track or all 18 generated-track stems plus any added MIDI tracks. **The MP3 encoder is bundled.**
- Six original interface languages (English, Italian, Spanish, French, German and Portuguese), translated control tooltips with a saved on/off preference, and extended piano controls including step dynamics, inversions, independent riff/feel seeds and sustain/expression MIDI controllers.
- Original piano DNA, Morph, Voicing Coach A/B, Chord Variation Lab and circle of fifths; MIDI harmony/rhythm analysis, opt-in keyboard chord learning and local track presets. Shared half/one/two/four-bar harmonic duration; guide-sound pump rate and tempo/Kick-MIDI source.
- Family SETTINGS / ABOUT overlay, interface-size preference, optional GitHub release checks and the original family icon buttons.
- Italian/English Markdown guides, in-app privacy/permissions and the original ecosystem's credits, artist logo and links.

## Build and run

Requires CMake 3.22+, a C++17 compiler, and JUCE **8.0.18-security** (automatically fetched at build time, or supplied locally with `-DJUCE_DIR=/path/to/JUCE`). The original engines work offline; optional AI uses the selected service. Linux AI networking needs system libcurl (build headers: `libcurl4-openssl-dev`).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j2
ctest --test-dir build -C Release --output-on-failure
```

The standalone application is in `build/FaseGrooveArranger_artefacts/Release/`. Open the application bundle on macOS or the executable on Windows/Linux. This is a **desktop application**, not a website or an embedded web view.

On Ubuntu/Debian install the native development dependencies first:

```sh
sudo apt-get install build-essential cmake libcurl4-openssl-dev libasound2-dev libx11-dev libxext-dev libxinerama-dev libxrandr-dev libxcursor-dev libfreetype6-dev libfontconfig1-dev libgl1-mesa-dev
```

Download from [Releases](https://github.com/wsx79/fasegroovearranger/releases/latest): **FaseGrooveArranger-Windows-Setup.exe** uses the same English/Italian installer as the family, with Start menu shortcuts and uninstall. Portable family ZIPs are available for Windows, universal macOS and Linux, with one ZIP per platform. **OPTIONS → SETTINGS → CHECK NOW** downloads the matching update; **INSTALL NOW** runs the setup or replaces a writable portable copy and reopens the app. Projects and preferences remain. Versions 0.7.0 and earlier need one manual installation. See the [installation/update guide](docs/GUIDE.md#1-installation). Windows setup is unsigned; macOS uses the family's ad-hoc/optional Developer ID signing flow. Development packages are also in Actions → Artifacts.

Distribution targets: Windows 10+, macOS 11+ and Ubuntu 24.04-compatible Linux systems. Build from source for other Linux distributions. Actual external plugins may require a newer OS.

For the portable arranging and MP3 engines alone:

```sh
cmake -S . -B build-core -DFGA_BUILD_APP=OFF
cmake --build build-core -j2
ctest --test-dir build-core --output-on-failure
```

Without CMake, `bash scripts/test-core.sh` runs the arranging tests with g++ (or the compiler in `CXX`). Both build paths read the same source inventory, [`cmake/core-sources.txt`](cmake/core-sources.txt); CI also runs the standalone script and checks its generated MIDI.

`-DFGA_BUILD_TESTS=OFF` disables the separate test executables. `-DFGA_SELF_TESTS=OFF` excludes the application’s CLI/UI test harness independently. Both options default to ON; distribution CI currently packages the same application binary used for native integration tests.

## First song

1. Choose a genre, key, progression and groove. Click **NEW ARRANGEMENT**.
2. Click a track name to select it; the amber gear beside Solo opens its instrument panel. Double-click a clip for its large MIDI editor. Escape returns to the arrangement.
3. Use **NEW TRACK**, **NEW SECTION** or **NEW CLIP** to try another take. Lock parts you want to keep.
4. Assign an internal sound, **LOAD SAMPLE**, or **LOAD VST3 / AU**. Use **OPEN VST** for the plugin's own controls.
5. Save a `.fga` project, then use **EXPORT** for MIDI, WAV or MP3.

Generation settings affect the **next generation**. Existing editable MIDI stays as written when key, harmony or genre controls change. Tempo updates playback immediately. Apply a new harmony to all unlocked tracks together to keep them in tune.

Rotary controls and vector icons refresh the inspector and home view. Double-click a track header to reveal its inspector; use zoom and Fit Song beside Harmony. A compact master meter appears with the mixer closed. Click the transport position to switch bars and elapsed/remaining time without changing musical timing.

## Guides, privacy and scope

- [Guida italiana](docs/GUIDA.md) · [English guide](docs/GUIDE.md)
- [Privacy e permessi](PRIVACY.it.md) · [Privacy](PRIVACY.md)
- [Architecture and source provenance](docs/ARCHITECTURE.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md) · [License](LICENSE)
- [Validation record](docs/VALIDATION.md)

This application is a MIDI arranging workstation in development. It does not yet replace every function of a general-purpose DAW: destructive audio editing, audio-track warping, external bus inserts, external audio sidechain, and controller automation recording are not implemented (plugin delay compensation is). Up to eight insert effects per track are available, with instance names, bypass, reordering and parameter automation. The master has its own insert chain, applied to the complete mix and excluded from individual stems. Native plugins run in the application process and must match the application's architecture. Arbitrary third-party plugin compatibility needs testing with the actual plugins.

The original guide instruments are synthesized audition sounds; they are not sampled commercial libraries. Use your own instruments for the final production. WAV is the lossless export; MP3 is intended for sharing and adds codec delay/padding.

## Ecosystem

[Fase Groove Piano](https://github.com/wsx79/fasegroovepiano) · [Fase Groove Drums](https://github.com/wsx79/fasegroovedrums) · [Fase Groove Guitar](https://github.com/wsx79/fasegrooveguitar)

[Ko-fi](https://ko-fi.com/fabios1979) · [PayPal](https://paypal.me/fabios79) · [Spotify](https://open.spotify.com/artist/29iQGuXML8LEw3xRp1dNRP)

[Club arrangement policy, sources and musical validation](docs/CLUB_ARRANGEMENT.md).

[Inspector preview](docs/images/inspector.png)
