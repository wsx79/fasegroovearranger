// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Project.h"
#include <array>
#include <atomic>
#include <vector>

namespace fga {
// GENERATE WRITES SEVERAL SONGS AND KEEPS ONE. Every candidate is an ordinary song of an ordinary seed: the choice only decides which
// one the user hears, so the result reopens, exports and APPLYs like any other. MIDI only, nothing is rendered.

// WHAT IS HEARD IN A SONG, measured on the written notes. Each reading keeps apart things that look alike on a grid.

// The room the keys and the guitar leave in a section. A chord held for the bar and a chord struck short attack alike and leave
// opposite silences: attacks, silence and the melody's register are three numbers.
struct CompSpace {
    double attackHoles=0;   // the share of bars with a beat and a half between two attacks
    double silence=0;       // the share of the time neither part sounds
    double covered=0;       // the share of the melody's time (or of the singer's bars) with a chord note within a third of it
    double strokes=0;       // attacks a bar
};
CompSpace compSpace(const Project&,int section);

// The voices sounding together under the lead, with what becomes of each semitone between them.
struct VoiceClashes {
    int notes=0;            // the lead's notes that are long or strong enough to be heard as harmony
    int expressive=0;       // a rub that moves by step to a consonance: an appoggiatura, a suspension
    int persistent=0;       // half a beat or more against a held voice, and nobody resolves
    double longest=0;       // the longest of those, in beats
};
VoiceClashes voiceClashes(const Project&);

// How the bass is played against the kick, not only where it starts.
struct BassTouch {
    double onKick=0;        // attacks on a kick
    double gate=0;          // how much of the way to its next note it sounds: .3 staccato, .9 legato
    double crossing=0;      // notes held on purpose through a kick (a beat's third or more past it)
    double smear=0;         // notes that end just after a kick: they blur its return
    double lay=0;           // beats after the grid, on the even 16ths (swing apart)
    int notes=0;
};
BassTouch bassTouch(const Project&);

// The drums as a conversation, by four-bar phrases.
struct DrumTalk {
    double smothered=0;     // the bass's syncopations that a loud percussion covers
    double answered=-1;     // the strokes of the second percussion that fall in the gaps of the first (-1 when only one speaks)
    double phrased=0;       // the phrase holds together and its last bar says so
    double linked=-1;       // the replies that keep one or two distances from the stroke before them: an answer, not only a gap (-1 when unknown)
    double imitation=0;     // how much of the first percussion the second says again, some 16ths later
    double accents=0;       // the second's strokes that are a strong accent of both
    double evolution=0;     // how far the reply of the last drop is from the first one's
    double dynamics=0;      // how much hats and shaker breathe: velocity spread over mean
};
DrumTalk drumTalk(const Project&);

// What makes the drop arrive, each from 0 to 1. A drop may be sparse and still land: the kick, a silence, the register and the
// harmony lift it as well as more notes do.
struct DropLift {
    double attacks=0;       // melodic attacks a bar against the verses (a ratio)
    double kick=0,pause=0,reach=0,bass=0,resolution=0;
    bool present=false;
};
DropLift dropLift(const Project&);

// What a listener would compare between two songs, whatever their key: the cells and the touch of the drops, the hook over eight bars,
// the harmony's path, the break, who enters when, and what the last drop makes of the first.
struct SongPrint {
    std::array<float,16> keys{},bass{},guitar{},hook{},drums{};   // how often each 16th of the bar is struck in the drops
    std::array<float,24> contour{};                               // the hook's steps, up or down, a fifth at most
    std::array<int,16> harmony{};                                 // four chords of the verse, the break, the first and the last drop, from the home key (-1 none)
    std::array<float,4> touch{};                                  // the bass: on the kick, gate, crossing, lay
    std::array<float,8> entries{};                                // where each part of the band comes in, over the song
    std::array<float,6> pause{};                                  // how much each part plays in the break
    std::array<float,5> growth{},late{};                          // how far each part of the last drop is from the first: as it opens, then in its middle and at its cadence
    float harmonicRhythm=0,dropShare=0;
    int leader=-1,bars=0,character=-1,genre=-1,hookForm=-1;
    bool valid=false;
};
double songDistance(const SongPrint&,const SongPrint&);   // 0 the same song, 1 nothing in common

// A FAULT is something broken whatever the style; a TRAIT is a preference, weighed by the style and by what the song sets out to do
// (a minimal song may leave the band out, an aggressive one may insist). A preference never rules a song out.
struct SongReview {
    enum Trait { tune, breath, comp, bassLine, contrast, theme, development, consonance, topLine, pocket, dialogue, traits };
    enum Fault { noHook, noBass, emptyBar, collision, faultKinds };
    enum HookForm { riff, open, sung, hookForms };   // an insistent figure, a phrase left open, a line one can sing: three good hooks, three measures
    std::array<double,traits> value{};
    enum Cause { none, written, imposed };           // a fault of this version, or one the project's own locks bring back in every version
    std::array<int,faultKinds> fault{},cause{};
    int hookForm=sung,faults=0;                      // faults: how many kinds this version wrote (the imposed ones are told apart and never count)
    // where the hook was found: the track, the section and the bar of the drop it starts at (-1 nowhere). With a singer, the first bar of the first
    // drop left to the lead, and the lead's notes in it.
    int hookTrack=-1,hookSection=-1,hookBar=-1,leadRoom=-1,leadNotes=0;long hookStep=-1;
    double themeBeat=.5;   // the theme by its rhythm alone, for comparison
    double score=0;
};
SongReview reviewSong(const Project&);
SongPrint songPrint(const Project&,const SongReview* known=nullptr);   // `known`: its review, when it is already read

inline constexpr int songCandidates=6;   // the versions GENERATE writes and reads: its cost is that many songs, a few at a time on half the machine's cores

// Everything the choice saw, best first: entry 0 is the song kept, entry 1 the runner-up.
struct SongChoice {
    struct Entry { std::uint32_t seed=0;SongReview review;SongPrint print;double novelty=1,value=0; };
    std::vector<Entry> entries;
    int clean=0;   // the versions without a fault of their own. None: the least broken was kept, and whoever asks can be told
};
// What GENERATE remembers, the same for the window and for the song lab: the song that was open first, then the last ones kept.
inline constexpr std::size_t songsRemembered=8;
void rememberOpenSong(std::vector<SongPrint>& heard,const Project& open);
void rememberSong(std::vector<SongPrint>& heard,const SongPrint& song);
// The new song: `candidates` seeds drawn from `seed`, the broken and the ones too close to `recent` left aside. The chosen song is what
// generateNewTake(project, song, seed returned) writes. Locked music is written around as always. `cancel` leaves the project as it was
// and returns 0.
std::uint32_t composeSong(Project&,std::uint32_t seed,const std::vector<SongPrint>& recent={},int candidates=songCandidates,SongChoice* report=nullptr,const std::atomic<bool>* cancel=nullptr);
// A copy of the project without the hosted instruments' and effects' states, which can weigh megabytes and never touch a note: they are moved
// aside while the copy is made, and the project is as it was afterwards. adoptPluginStates gives a song written on such a copy the states of the
// project it replaces (and empties them there).
Project songDraft(Project&);
void adoptPluginStates(Project& song,Project& from);
}
