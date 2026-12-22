// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Project.h"
#include <array>
#include <vector>

namespace fga {
// GENERATE WRITES SEVERAL SONGS AND KEEPS ONE. Every candidate is an ordinary song of an ordinary seed: the choice only decides which
// one the user hears, so the result reopens, exports and APPLYs like any other. MIDI only, nothing is rendered.

// What a listener would compare between two songs: one value from 0 to 1 per trait (rhythm cells, the hook's outline, who leads, how
// the bass sits on the kick, the harmonic rhythm, the form).
struct SongPrint {
    std::array<float,16> keys{}, bass{}, guitar{}, hook{};   // how often each 16th of the bar is struck in the drops
    std::array<float,8> contour{};                           // the hook's steps, up or down, a fifth at most
    float bassOnKick=0, harmonicRhythm=0, dropShare=0, opening=0;
    int leader=-1, bars=0, character=-1, genre=-1;
    bool valid=false;
};
SongPrint songPrint(const Project&);
double songDistance(const SongPrint&,const SongPrint&);   // 0 the same song, 1 nothing in common

// What the song does well, criterion by criterion (0 to 1), and the faults that rule it out.
struct SongReview {
    enum Trait { tune, breath, comp, bassLine, contrast, theme, development, consonance, topLine, pocket, traits };
    std::array<double,traits> value{};
    int faults=0;
    double score=0;   // weighted by the genre: a sung hook, a groove and a machine riff are not judged alike
};
SongReview reviewSong(const Project&);

inline constexpr int songCandidates=6;   // the versions GENERATE writes and reads: its cost is that many songs, a few at a time on half the machine's cores
// The new song: `candidates` seeds drawn from `seed`, the weak and the ones too close to `recent` left aside. The chosen song is what
// generateNewTake(project, song, seed returned) writes. Locked music is written around as always.
std::uint32_t composeSong(Project&,std::uint32_t seed,const std::vector<SongPrint>& recent={},int candidates=songCandidates);
}
