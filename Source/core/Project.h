// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <atomic>
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include "VolumeAutomation.h"
#include "StudioSettings.h"

namespace sgk {struct GrooveSettings;struct GroovePattern;enum class Extension;}
namespace fgg {struct Chord;}
namespace fga {
inline constexpr const char* hostedStatePrefix="FGAHOST1:"; // native state plus queued controller parameter values
constexpr int leadTrack = 17;
constexpr int legacyTrackCount = 17;
constexpr int trackCount = 18; // generated tracks, stable IDs
constexpr int maxTracks = 32;
constexpr double maxClipBeats = 131072.;
constexpr double maxAudioRegionSeconds = maxClipBeats*2.; // timeline extent at the minimum 30 BPM; source files remain sample-memory limited
// Dedicated engine slot: never a MIDI track and never exported as a stem.
constexpr int masterEffectTrack = maxTracks, returnEffectTrack = maxTracks + 1, engineTrackCount = maxTracks + 3;
inline bool isReturnTrack(int track){return track>=returnEffectTrack&&track<engineTrackCount;}
inline bool isManualTrack(int track) { return track >= trackCount && track < maxTracks; }
inline bool isDrumTrack(int track) { return track >= 4 && track < legacyTrackCount; }
inline bool isHarmonicTrack(int track) { return track >= 0 && (track < 4 || track == leadTrack); }
inline int instrumentFamily(int track) { return isDrumTrack(track) ? 4 : track == leadTrack ? 5 : isManualTrack(track) ? 0 : track; }
enum class Section { main, intro, breakdown, buildup, drop, outro };
enum class Scope { song, track, section, clip };
struct Note {
    double start = 0, length = .25;
    int pitch = 60, velocity = 96, lane = 0;bool reverse=false;
    bool articulationKey=false; // owned keyswitch, never inferred from a musical pitch/duration
    bool operator==(const Note& o) const { return start == o.start && length == o.length && pitch == o.pitch && velocity == o.velocity && lane == o.lane && reverse == o.reverse && articulationKey == o.articulationKey; }
};
struct Clip {
    std::vector<Note> notes;
    std::uint32_t seed = 1;
    bool locked = false;
    // A zero span follows the section; explicit spans and loop periods use beats.
    // Preserve the source across shortening so extending can recover its notes.
    double span = 0, loopLength = 0, loopPhase = 0;
    // Source seconds for a recorded audio region; negative offset means ordinary MIDI.
    double audioOffset = -1, audioDuration = 0, clipFadeIn = 0, clipFadeOut = 0;
    std::array<VolumeAutomation,3> expression; // sustain, modulation, pitch bend (0..1)
    // Inherited feel frozen for this take when another scope changes the global knobs.
    std::array<double,3> feel {-1,-1,-1};
    int role = -1;
    double position = 0; // Absolute beat when the track has an independent timeline.
    std::vector<Note> loopSource;
    // Persistent musical take, separate from performance timing. Zero loads legacy motifs.
    std::uint32_t motifSeed = 0;
    // Empty shows the section name. A custom label stays with the clip through edits.
    std::string name;
    // Saved default when this take was rendered; preserves an explicit Strings take
    // while distinguishing a later user change to Off. -1 migrates legacy clips.
    int stringsStyleAtGeneration = -1;
    // Not compared, saved with the project: the engine output the band passes last shaped, and the song it was shaped for.
    // The same again (an unchanged APPLY, today or when the project is opened next) keeps the shaped notes instead of
    // redoing them against a context that another take has meanwhile changed.
    std::uint64_t bandSource = 0;
    std::uint64_t bandResult = 0;   // ...and the notes that shaping produced
    // Runtime only. Set when the engine's take also listened to a neighbour (the Latin guitar answers the montuno): the take as it was
    // before that, so the same take is recognised whatever the neighbour has become since. Zero: the notes speak for themselves.
    std::uint64_t takeSource = 0;
    // VARIATION BETWEEN SECTIONS: the notes this clip was written with, when it is heard otherwise (shown: the print of what is heard; 0, it is heard as written).
    // The same for what KEEP THE PARTS CLEAR took out and for how FEEL plays it (feel: the FEEL it is heard at).
    struct Own {std::vector<Note> notes;VolumeAutomation bend;std::uint64_t shown=0;double feel=-1;};
    Own own;
    double feelWritten = -1;   // FEEL as it was when this take was written: a take is always written at the same FEEL, and played at the one you ask for
    double feelAsked = -2;     // runtime only, while the take is being written: feel[2] as it stood
    std::uint64_t made = 0;    // the print of the notes as the generator wrote them: anything else in the clip is yours
    int job = -1;   // what its player does in this section (a letter of BandJobs.h); 0: as the band writes it, the songs saved before there were jobs; -1: not given yet
    bool stands = false;   // you asked for this take by itself: the variation leaves it alone until the track or the song is written again
    bool operator==(const Clip& o) const { return stringsStyleAtGeneration == o.stringsStyleAtGeneration && notes == o.notes && motifSeed == o.motifSeed && seed == o.seed && job == o.job && locked == o.locked && span == o.span && audioOffset == o.audioOffset && audioDuration == o.audioDuration && clipFadeIn == o.clipFadeIn && clipFadeOut == o.clipFadeOut && expression == o.expression && feel == o.feel && loopPhase == o.loopPhase && loopLength == o.loopLength && loopSource == o.loopSource && position == o.position && role == o.role && name == o.name; }
};
struct ClipId {
    int track = -1, index = -1;
    bool operator<(const ClipId& o) const { return track < o.track || (track == o.track && index < o.index); }
    bool operator==(const ClipId& o) const { return track == o.track && index == o.index; }
};
struct ClipPlacement { int track = -1; double beat = 0; };
// rowDelta is a track-row offset from the anchor. clip.position is relative to the group origin.
struct ClipGroupPiece { int rowDelta = 0; Clip clip; };
struct SectionHarmony {
    bool enabled=false;int key=-1,scale=-1,chordCount=4,chordSteps=16;
    std::array<int,8> degrees{0,3,4,0,0,0,0,0},freeChords{-1,-1,-1,-1,-1,-1,-1,-1};
    std::array<bool,8> manualChords{};
    bool automatic=false;   // written by GENERATE SONG (drop, breakdown, build-up phrases), not by the user: a new song renews it
    bool operator==(const SectionHarmony& o) const {return enabled==o.enabled&&key==o.key&&scale==o.scale&&chordCount==o.chordCount&&chordSteps==o.chordSteps&&degrees==o.degrees&&freeChords==o.freeChords&&manualChords==o.manualChords&&automatic==o.automatic;}
};
struct SongSection { Section type = Section::main; int bars = 8; std::string name = "Main"; SectionHarmony harmony;bool preDropSilence=false,snareRoll=false,reverseCrash=false;
    int dropGap=0; // automatic full-band stop before the next drop, in beats (0 none, up to 8); not an authored edit
    struct OwnChords {SectionHarmony written,heard;};
    std::optional<OwnChords> own; // VARIATION BETWEEN SECTIONS: its chords as written, when it is heard on those of the first of its kind (heard: the ones it took, to see an edit)
    int energy=-1; // -1 auto; 0 low, 1 medium, 2 high, 3 peak: scales how much every part plays in this section
};
// Stable storage IDs preserve existing projects and plugin assignments. The UI and
// MIDI file use musical order through trackAtRow().
int trackAtRow(int row);
int rowForTrack(int track);
double defaultDrumNoteLength(int track);
struct EngineOptions {
    std::uint32_t riffSeed=0,humanizeSeed=0;
    int pumpRate=0,pumpSource=0;
    bool pedalCC=false;
    std::array<int,8> inversions {};
    std::array<int,4> velocityOrder {0,1,2,3};
    std::array<bool,4> segmentLocked {};
    std::array<char,32> userRight {},userLeft {};
    std::array<unsigned char,32> userVelRight {},userVelLeft {};
    int pattern = -1, velocity = 100, grooveBars = 2, fillEvery = 8, fillStyle = -1, variationEvery = 8;
    bool patternAuto = false;   // the pattern is a library groove the generator picked (not one you chose): the arrangement may shape it
    double swing = -1, humanize = -1, density = -1, gate = .55, strum = .15, accent = .85, tone = .5;
    double reverb = .12, chorus = 0, pump = 0, pumpRelease = .2;
    int centre = 64, movement = 1, strumDirection = 0, topLine = 0, approach = 0, evolveBars = 0, humanizeStyle = 0, bassFeel = 0;
    int rangeLow = 24, rangeHigh = 108, midiNote = -1, globalOctave = 0;
    bool octaveTop = false, realism = true, letRing = false, roomForBand = true, pushChanges = true, afterFill = true, genreFeel = true, bassSpace = true;
    std::array<int,4> segments {0,1,2,3};
    std::array<double,12> laneVolume {1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<double,12> laneLevel {1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<double,12> laneSwing {1,1,1,1,1,1,1,1,1,1,1,1};
    std::array<double,12> laneShift {};
    std::array<int,12> laneOctave {};
    std::array<bool,12> laneMute {};
};
inline std::uint64_t nextTrackSessionId(){static std::atomic<std::uint64_t> next{1};return next.fetch_add(1,std::memory_order_relaxed);}
struct EffectSlot {
    int slot=1; // stable automation target, independent of position in the chain
    std::string name,pluginName,path,pluginId,state;
    bool bypassed=false;
    const std::string& displayName() const {return name.empty()?pluginName:name;}
};
struct Track {
    std::uint64_t sessionId=nextTrackSessionId(); // transient identity; copied by Undo, never serialized or used for MIDI routing
    std::string name;
    int kind = 0; // 0 piano, 1 bass, 2 strings, 3 guitar, 4..16 individual drums, 17 lead, 18..31 optional MIDI/vocal parts
    double gain = .75, pan = 0;
    EqSettings eq;
    bool mute = false, solo = false, locked = false;
    int sound = 0, sampleRoot = 60;
    std::string instrument = "internal", instrumentPath, instrumentId, instrumentState;
    std::vector<EffectSlot> effects;
    EffectSlot* effect(int slot){for(auto& e:effects)if(e.slot==slot)return &e;return nullptr;}
    const EffectSlot* effect(int slot)const{for(const auto& e:effects)if(e.slot==slot)return &e;return nullptr;}
    int nextEffectSlot()const{for(int slot=1;slot<=maxTrackEffects;++slot)if(!effect(slot))return slot;return 0;}
    bool removeEffect(int slot){auto it=std::find_if(effects.begin(),effects.end(),[slot](const auto& e){return e.slot==slot;});if(it==effects.end())return false;effects.erase(it);parameters.erase(std::remove_if(parameters.begin(),parameters.end(),[slot](const auto& lane){return lane.slot==slot;}),parameters.end());return true;}
    bool moveEffect(int slot,int position){auto it=std::find_if(effects.begin(),effects.end(),[slot](const auto& e){return e.slot==slot;});if(it==effects.end()||position<0||position>=(int)effects.size())return false;auto saved=std::move(*it);effects.erase(it);effects.insert(effects.begin()+position,std::move(saved));return true;}
    VolumeAutomation volume;
    VolumeAutomation panAutomation;            // 0..1 (see panFromAutomation); replaces `pan` while active
    std::vector<ParameterAutomation> parameters; // hosted plugin parameters, at most maxParameterLanes
    SamplerSettings sampler;
    std::string sampleHash;
    // Analysis of an imported audio file (0 / -1 = not analysed). Kept with the project so
    // "adapt to project" can be offered later; never changes playback by itself.
    double audioBpm=0,audioBpmConfidence=0,audioKeyConfidence=0;int audioKey=-1;bool audioMinor=false;
    int group=-1;
    std::array<double,2> sends{};
    EngineOptions engine;
    bool vocalChops = false; // optional generated sample part; keeps legacy routing IDs
    int part = 0;            // optional generated band part on an added track: 1 sub-bass, 2 counter-melody (0 none)
    int partId = -1;         // which one among its kind (0, 1, ..): it keeps it when another is deleted, so its idea stays its own
    // VST articulation profile, applied to generated clips while the track plays a plugin:
    // 0 off, 1 dynamics on the mod wheel (CC1), 2 keyswitches C0 long / C#0 short, 3 legato overlap.
    int articulation = 0;
    bool freeTimeline = false;
    std::vector<Clip> clips;
};
inline bool sameEffectPlugins(const Track& a,const Track& b){if(a.effects.size()!=b.effects.size())return false;for(const auto& fx:a.effects){auto* old=b.effect(fx.slot);if(!old||old->path!=fx.path||old->pluginId!=fx.pluginId)return false;}return true;}
inline bool hasGenerator(const Track& t){return !isManualTrack(t.kind)||t.vocalChops||t.part>0;}
struct Settings {
    int genre = 1, key = 9, scale = 1, extension = 2, voicing = 0;
    double bpm = 122, swing = .2, density = .55, humanize = .2;
    int bassMode = 3, stringsMode = 1;
    std::uint32_t seed = 1979;
    bool guitarLead = false;
    bool vocalsPresent = false;
    int vocalPhrase = 0;   // where the singer sings: 0 bars 1-2 of 4, 1 bars 3-4 of 4, 2 bars 1-4 of 8, 3 the imported vocal (vocalBars), 4 phrases of varied length
    std::vector<std::uint8_t> vocalBars;   // ARRANGE FROM VOCAL: per song bar, 1 where the imported voice sings   // VOCALS PRESENT: the arrangement leaves room for a lead singer (no voice is generated)
    int chordSteps = 16;
    double harmonyOrigin = 0;   // the song beat where this harmony's chord cycle starts (its section's start); not saved
    int chordCount = 4;
    std::array<int, 8> degrees {0, 3, 5, 4, 0, 3, 5, 4};
    std::array<int, 8> freeChords {-1,-1,-1,-1,-1,-1,-1,-1};
    // Chromatic spelling is independent of a user-authored chord override.
    std::array<bool, 8> manualChords {};
    // Regenerating (song, track, section, clip) also writes musical automation for that scope.
    // Off in projects saved before it existed; new projects start with it on.
    bool randomAutomation = false;
    bool grooveEnabled=false;std::array<double,16> grooveOffsets{},grooveAccents{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    bool freeTempo = false; // AI/imported compositions may use 30..300 BPM beyond genre presets
    bool targetEnabled = false;
    double targetSeconds = 0; // clock target; 0 or disabled leaves the arrangement unchanged
    bool keepForm = false; // a new song keeps these sections and their lengths
    bool producer = true; // a producer gives every part a job in every section (BandJobs.h): who carries the record, who supports, who is silent; off, the band plays as it writes itself
    bool partsClear = true; // the voices of a chord give way where they would hold a semitone against the melody
    std::array<int,3> variationOf {-1,-1,-1}; // the drums, the accompaniment and the lead on their own; -1 as the song
    int variation = 2; // how far a verse or a drop goes from the first of its kind: 0 nearly the same, 2 as the generator writes it, 4 another accompaniment
    double targetToleranceSeconds = 5; // ± seconds; 0 is an exact target and never rewrites the song
};
struct Project {
    // CREATE WITH AI: what was asked, to which model and when, for the takes that were applied. No key is ever stored.
    struct AiRequest {std::string when,service,model,prompt;};
    static constexpr std::size_t maxAiRequests=24;static constexpr int maxAiPrompt=4000;
    std::vector<AiRequest> aiRequests;
    std::string name = "Untitled groove";
    Settings settings;
    std::vector<SongSection> sections;
    std::vector<Track> tracks;
    std::array<BusSettings,4> buses=defaultBuses();
    Track masterEffects;
    void enableReturnChains(){
        if(returnChains)return;
        for(int b=0;b<2;++b){auto& rack=returnEffects[(size_t)b];rack.effects.clear();EffectSlot fx;fx.pluginName=b==0?"Reverb":"Tempo Delay";fx.pluginId=fx.path=b==0?"fga:native-reverb":"fga:native-delay";rack.effects.push_back(fx);}
        returnChains=true;
    }
    bool returnChains=false; // absent in historic projects: preserve the fixed return DSP
    std::array<Track,2> returnEffects;
    Track& effectTarget(int track){return track==masterEffectTrack?masterEffects:isReturnTrack(track)?returnEffects.at((size_t)(track-returnEffectTrack)):tracks.at((size_t)track);}
    const Track& effectTarget(int track)const{return track==masterEffectTrack?masterEffects:isReturnTrack(track)?returnEffects.at((size_t)(track-returnEffectTrack)):tracks.at((size_t)track);}
    double masterGain = .8;
    VolumeAutomation masterAutomation; // gain multiplier on the master, as a track's volume
    // MASTER TEMPO: off (no points) the song plays at settings.bpm, constant. Only the user adds points;
    // values 0..1 map linearly to 30..300 BPM (bpmFromAutomation). Generation never writes it.
    VolumeAutomation tempoAutomation;
    double bpmAt(double beat) const;        // the tempo at a song position
    double secondsAt(double beat) const;    // song time of a position, through the tempo lane
    double beatAtSeconds(double seconds) const;
    // Every automation envelope with its value ceiling (for edits that move or cut time).
    std::vector<std::pair<VolumeAutomation*, double>> envelopes();
    // VOCALS PRESENT: the melody the two drops (the first and the last) have without the singer. The bass and the drums go on answering it.
    struct UnsungDrop {int section=0,bars=0;std::vector<Note> notes;};
    std::vector<UnsungDrop> unsungLead;
    bool loop = false;
    double loopStart = 0, loopEnd = 0;
    // Loop locators. An empty region (start == end) means no loop region at all.
    bool hasLoopRegion() const { return loopEnd - loopStart >= 1. / 960.; }
    bool loopMatches(double from, double to) const;
    void setLoopRegion(double from, double to);   // sets and enables the loop
    bool toggleLoopRegion(double from, double to); // same active region: clears it; returns the new state
    bool toggleLoop();                             // no region: loops the whole song
    void clearLoop();
    double sectionStart(int index) const;
    double length() const;
    double clipLength(int track, int section) const;
    double clipStart(int track, int clip) const;
    int sectionAtBeat(double beat) const;
    int clipAtBeat(int track, double beat) const;
    int detachTrack(int track, int selected = -1);
    int splitClip(int track, int clip, double beat);
    int placeClip(int track, Clip clip, double beat);
    int moveClip(int track, int clip, int targetTrack, double beat, bool copy);
    bool deleteClip(int track, int clip);
    // Group edits keep each clip on its row, shifted by the same time and row delta.
    // A failed edit leaves the project unchanged. Locks travel with the clip.
    // Drum pitches are remapped by normalise when a clip lands on a drum track.
    bool collectClipGroup(const std::vector<ClipId>&, int anchorTrack, std::vector<ClipGroupPiece>&, double& origin, double& endBeat) const;
    bool translateClipGroup(const std::vector<ClipId>&, double timeDelta, int rowDelta, bool copy, double& appliedDelta, std::vector<ClipPlacement>& placed);
    bool removeClipGroup(const std::vector<ClipId>&);
    bool placeClipGroup(int anchorTrack, double anchorBeat, const std::vector<ClipGroupPiece>&, std::vector<ClipPlacement>& placed);
    // Section length, order and removal move clips, automation and loops with the guide.
    bool resizeGuide(int section, int bars);
    void removeGuide(int section);
    void moveGuide(int from, int to);
    // Free-timeline time edits shared by section insert, resize, move and delete.
    bool splitFreeAt(double beat);
    void shiftFreeFrom(double beat, double delta);
    bool deleteFreeRange(double start, double end);
    bool foldFreeTracks();
    void normalise();
    bool deleteMidiTrack(int track); // fixed instrument tracks cannot be removed
    int addVocalChopsTrack();
    int addPartTrack(int part);   // 1 sub-bass, 2 counter-melody: an added track the arranger writes
    int addMidiTrack(); // returns its stable routing ID, or -1 at capacity
    bool withinNoteBudget() const;
    bool insertSection(int index, SongSection section, int copyFrom = -1);
    bool duplicateSection(int index);
    void removeSection(int index);
    void moveSection(int from, int to);
    void resizeSection(int index, int bars, bool shiftAfter = false);
    bool resizeClipLoop(int track, int section, double beats);
    // Free-timeline clips (audio, added MIDI tracks): move the clip's front edge to `start`,
    // keeping its end. Audio keeps playing the same source moments (its file offset moves);
    // MIDI keeps its notes where they were in time (a loop keeps its phase).
    bool trimClipStart(int track, int clip, double start);
    // Audio clips span what their audio plays: with Tempo Sync the source BPM sets the length,
    // without it the project tempo (and varispeed transpose). Call after a tempo change.
    void refitAudioClips();
    void dropUnusedAudioTakeSections();   // trailing empty "Audio take" sections (called by normalise)
    bool resizeSectionLoop(int index, int bars);
};
inline double projectSeconds(const Project& p){return p.settings.bpm>0?p.secondsAt(p.length()):0;}
inline double targetBeat(const Project& p){return p.settings.targetEnabled&&p.settings.targetSeconds>0&&p.settings.bpm>0?p.beatAtSeconds(p.settings.targetSeconds):-1;}
enum class TargetFit { off, within, below, above };
inline TargetFit targetFit(const Project& p){if(!p.settings.targetEnabled||!(p.settings.targetSeconds>0)||!(p.settings.bpm>0))return TargetFit::off;const double delta=projectSeconds(p)-p.settings.targetSeconds;const double tol=std::max(0.,p.settings.targetToleranceSeconds);if(std::abs(delta)<=tol)return TargetFit::within;return delta<0?TargetFit::below:TargetFit::above;}
const char* sectionName(Section);
enum class Genre : int { pianoHouse,soulful,deepHouse,gospel,jackinHouse,pianoJack,ukGarage,afroHouse,discoHouse,ninetiesHouse,neoSoul,chill,danceStabs,techno,electroHouse,latinHouse,count };
constexpr int deepHouseGenre=(int)Genre::deepHouse,technoGenre=(int)Genre::techno,electroHouseGenre=(int)Genre::electroHouse,latinHouseGenre=(int)Genre::latinHouse,afroHouseGenre=(int)Genre::afroHouse,numGenres=(int)Genre::count;
// Invalid legacy IDs retain their old Dance Stabs fallback.
// normaliseGenre -> 0..14: arranger arrays (styles, profiles, forms, extensions) have one row per style.
inline int normaliseGenre(int genre){return genre<0?0:genre>=numGenres?12:genre;}
inline bool isElectronicGenre(int genre){return genre==technoGenre||genre==electroHouseGenre;}
// engineGenre -> 0..12: vendor engines only know the original thirteen styles; Techno and
// Electro House reuse the Dance Stabs engine row but get their own arranger generators.
// Latin House (appended after Afro House split from it) plays the Afro row in the piano,
// guitar and lead engines and its own groove family (13) in the drum engine.
inline int engineGenre(int genre){return isElectronicGenre(genre)?12:genre==latinHouseGenre?afroHouseGenre:normaliseGenre(genre);}
inline int drumGenre(int genre){return genre==latinHouseGenre?13:engineGenre(genre);}
// engineRow -> 0..15: the genre row the engines' generators write in. Past their browsers they know the styles
// the Arranger adds (13 Latin House, 14 Techno, 15 Electro House): new grooves, riffs and beats in those styles,
// while engineGenre keeps choosing the library presets and the Arranger's own tables.
inline int engineRow(int genre){return genre==technoGenre?14:genre==electroHouseGenre?15:genre==latinHouseGenre?13:normaliseGenre(genre);}
bool singerSings(const Project&,int songBar);   // VOCALS PRESENT: whether the singer has this bar of the song (0 the first)
inline bool isAfroLatinGenre(int genre){return genre==afroHouseGenre||genre==latinHouseGenre;}
std::vector<std::string> genres();
// Automatic club-arrangement policy. These are curated working ranges, not
// universal genre definitions.
struct GenreProfile {
    int minBpm, maxBpm, preferredBpm, mixingBars;
    bool rollingBuild;
};
const GenreProfile& genreProfile(int genre);
Project newProject(int genre = 1);
void applyGenre(Project&, int genre);
void arrangeSong(Project&);
// Change structure by reusing stored MIDI takes; locked projects remain unchanged.
bool rearrangeSong(Project&, std::uint32_t seed);
bool applyForm(Project&, const std::vector<SongSection>& form, std::uint32_t seed);   // the song laid out on a structure of yours: its takes are reused, as in NEW ARRANGEMENT
void chooseProgression(Settings&, int preset);
void chooseProgression(Project&, int preset);
void randomiseHarmony(Settings&, std::uint32_t seed);
void randomiseHarmony(Project&, std::uint32_t seed);
std::vector<std::string> chordNames(const Settings&);
// Shared reduction of the piano harmony for generated and hand-entered guitar/lead notes.
fgg::Chord bandChord(int key,int scale,int degree,int free,sgk::Extension extension);
// A zero seed applies settings to stored takes. A nonzero seed draws new genre
// patterns, releasing fixed pattern/riff overrides on targeted tracks. Song scope
// also changes key, tempo, feel and 8-bar section lengths unless notes are locked.
// Handwritten MIDI tracks keep their notes, routing and automation.
void generate(Project&, Scope scope = Scope::song, int track = 0, int section = 0, std::uint32_t seed = 0);
// Instrument-panel edits re-render the stored takes (zero seed) of the edited
// track. Harmony edits (key, scale, chords, voicing...) also re-render the other
// harmonic parts that follow the chords: piano, bass, strings and guitar. Locks hold.
std::vector<int> listeningOrder(const Project&);   // the tracks in the order they are written one by one: the parts others listen to first
void applyInstrumentChange(Project&, int track, bool harmony);
// Header edits explicitly take precedence on unlocked generated tracks.
enum FeelParameter : unsigned { densityFeel=1, swingFeel=2, humanizeFeel=4 };
void rememberMelody(Project&);   // before VOCALS PRESENT is turned on: keeps the melody the bass and the drums answer
void applyVariation(Project&);   // after a change of Settings::variation: the same song, its later sections closer to the first or further from it
void setVocals(Project&,bool present,int phrase);   // VOCALS PRESENT and its phrases: the song with the singer, or without
void applyGlobalFeel(Project&, unsigned parameters);
void rememberFeel(Project&);   // the notes of a clip that does not say at which FEEL they were written are taken to be at the FEEL they have now
bool rebuildClipLoop(Clip&, double duration);
void normaliseExpression(Clip&, double length); // the clip's pedal, modulation and bend curves, cut where the clip (or its loop source) ends

SamplerSettings vocalSamplerSettings();
void generateVocalChops(Project&,Scope,int track,int section,std::uint32_t seed);
void generateVocalChops(Project&, Scope, int track, int section, std::uint32_t seed, int lastClip);
void remapVocalChops(Project&,int track,const SamplerSettings& previous,bool force=false);
// A new clip variation keeps explicit riff/pattern choices and renews its
// performance seed and the visible genre-based Density, Swing and Feel.
// Returns false (and changes nothing) for a locked track or clip.
void generateNewTake(Project&, Scope, int track, int section, std::uint32_t seed);
bool regenerateClip(Project&, int track, int clip, std::uint32_t seed);
// Musical automation for a scope (as generate): build-up sweeps and risers, volume and pan
// movement, plugin parameter sweeps on the lanes a track already has. No fades in intros or
// outros. Locked tracks, clips and lanes are kept; the same seed gives the same lanes.
// `index` is the section (Scope::section) or the clip (Scope::clip). onlyLane: 0 volume,
// 1 pan, 2 + k plugin lane k, -1 every lane of the track(s).
void randomiseAutomation(Project&, Scope scope, int track, int index, std::uint32_t seed, int onlyLane = -1);
inline double takeFeel(double track,double take,double global){return track>=0?track:take>=0?take:global;}
// Section energy as a density factor; auto (or an unknown section) leaves the density as set.
// Low and medium thin the parts out; high and peak keep every note and play it harder.
inline double energyScale(int energy){return energy==0?.55:energy==1?.8:1.;}
inline double energyVelocity(int energy){return energy==0?.9:energy==1?.96:energy==2?1.05:energy==3?1.1:1.;}
Settings resolveSectionHarmony(const Project&,int section);
int progressionPresetNamed(const char* name);   // -1 when missing
int bassLineNamed(const char* name);
const std::vector<const char*>& genrePresetNames();
const std::vector<const char*>& afroPresetNames();
const std::vector<const char*>& genreBassLineNames();
inline bool sectionHarmonyEnabled(const Project& p,int section){return section>=0&&section<(int)p.sections.size()&&p.sections[(size_t)section].harmony.enabled;}
inline Settings activeHarmony(const Project& p,int section){return resolveSectionHarmony(p,section);}   // the section's chords (or the song's), cycling from the section start
inline void storeHarmony(Project& p,int section,const Settings& s){
    if(section>=0&&section<(int)p.sections.size())p.sections[(size_t)section].harmony.automatic=false;   // an edit makes the section's chords the user's
    if(sectionHarmonyEnabled(p,section)){auto& h=p.sections[(size_t)section].harmony;h.key=s.key;h.scale=s.scale;h.chordCount=s.chordCount;h.chordSteps=s.chordSteps;h.degrees=s.degrees;h.freeChords=s.freeChords;h.manualChords=s.manualChords;}
    else{p.settings.key=s.key;p.settings.scale=s.scale;p.settings.chordCount=s.chordCount;p.settings.chordSteps=s.chordSteps;p.settings.degrees=s.degrees;p.settings.freeChords=s.freeChords;p.settings.manualChords=s.manualChords;}
}
std::string chordNameAt(const Project&,double beat);
// Empty when the sounding pitches are not one major, minor or seventh chord.
// Octave duplicates collapse. The lowest note picks the root only when several roots fit.
std::string recognizeChordPitches(const std::vector<int>& midiNotes, int key, int scale);
// Notes are clip-local. Overlapping pitches in [from, to) replace `fallback` only when
// every recognized sonority is the same chord. Melody, silence and mixed chords keep `fallback`.
std::string chordHeardInClip(const std::vector<Note>&, double from, double to, int key, int scale, const std::string& fallback);
std::string chordHeardInClip(const std::vector<Note>&, double from, double to, int key, int scale, const std::string& fallback, const std::string& preferred);
// One chord cell at `beat`, clipped to the section, using the same harmony as chordNameAt.
void chordCell(const Project&, double beat, double& start, double& end, std::string& name);
void chordSpan(const Project&, double beat, double& start, double& end, std::string& name);   // the same, with a chord that lasts several slots as one (two bars at most, so that a drone still shows its name)
sgk::GrooveSettings pianoEngineSettings(const Project&,int track,std::uint32_t seed,std::uint32_t motifSeed=0,const Clip* clip=nullptr);
void setPianoPattern(EngineOptions&,const sgk::GroovePattern&);
void applyPianoIntention(Project&,int track,int intention,bool keepRhythm,bool keepHarmony,std::uint32_t seed);
// Section-aligned clip gestures retain the fixed instrument routing.
bool transferClip(Project&, int track, int from, int to, bool copy);
void tidyNotes(Clip&, double beats);
// The scoops and vibrato the generator writes belong to its notes. After an edit by hand (`before`: the clip's notes
// until then) they follow the note that moved, stop with the one shortened and leave with the one deleted; when the notes
// are replaced by others they go. A bend curve drawn by the user is never touched.
void bendsFollowNotes(Clip&, const std::vector<Note>& before);
void clearGeneratedBends(Clip&);
std::pair<int,int> lastDropMoment(const Project&);   // what the last drop does once, and in which of its bars (0 and -1: nothing); from 10 up, the machines' own
double verseRhyming(const Project&,int section,int track);   // how much of a verse's closing bars rhymes with the opening ones, outside the theme and the turn
double songDropTarget(const Project&);   // the song plan's drop target: attacks a bar of the drops against the verses
std::pair<int,double> verseBudget(int genre);   // the strokes a bar of the lead, the keys, the guitar and the pad in a verse: the most of any bar, the least on average
// the song's character (0 driving, 1 aggressive, 2 relaxed, 3 syncopated, 4 minimal, 5 elegant), drawn from its seed and genre,
// and the 16ths of the bar its band leans on (bit 0 is the downbeat)
int songCharacterIndex(const Project&);
unsigned songAccentCell(const Project&);
unsigned phraseAccentCell(const Project& project,int section,int bar);   // the same, with the turn at the end of a phrase
int sectionPhraseSpan(const Project&,int section);   // the song plan's phrase length of a section, in bars
void applyArticulation(Project&,int track,int clip);   // the track's VST articulation profile on one clip
bool setTrackArticulation(Project&,int track,int profile);
void transpose(Clip&, int semitones);
void quantise(Clip&, double grid, double strength = 1, double limit = 0);
void quantiseAndHumanize(Clip&, double grid, std::uint32_t seed, double beats);   // in one gesture: on the grid, then as a hand would play it
void humanize(Clip&, double amount, std::uint32_t seed, double beats);
struct TimedEvent { double beat; int track, pitch, velocity, lane; int controller=-1; double audioOffset=-1,audioDuration=0,audioBeats=0,fadeIn=0,fadeOut=0;bool reverse=false; };
std::vector<TimedEvent> events(const Project&, int onlyTrack = -1);
// Standard MIDI File type 1, 960 PPQ, tempo, time/key signatures and section markers.
std::vector<std::uint8_t> midiFile(const Project&, int onlyTrack = -1);
}
