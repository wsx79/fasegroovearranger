// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Project.h"
#include "GenreSound.h"
#include <set>
#include <optional>
#include <map>
#include <functional>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "ElectronicStyles.h"
#include "GrooveFeels.h"
#include "PlayedDrums.h"
#include "../../ThirdParty/fasegroovepiano/Source/engine/Comping.h"
#include "../../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include "../../ThirdParty/fasegroovedrums/Source/engine/GrooveEngine.h"
#include "../../ThirdParty/fasegrooveguitar/Source/engine/GrooveEngine.h"
#include "../../ThirdParty/fasegroovelead/Source/engine/GrooveEngine.h"
#include <cmath>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>
#include <type_traits>

namespace fga {
namespace {
std::uint32_t mix(std::uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); }
// ROOM ABOVE THE ACCENTS: every pass that leans on a note used to cut it at 127. The parts of a last drop reached the ceiling together and there an
// accent is worth as much as the note beside it. The band (keys, bass, strings, guitar, lead) bends towards 120 instead: up to 100 nothing
// changes, above it louder stays louder. The drums keep their written weights.
int bandLevel(double v,int track){return std::clamp((int)std::lround(track>=4&&track<16||v<=100.?v:100.+20.*std::tanh((v-100.)/20.)),1,127);}
// Shared by the band passes: notes in time order (a chord low to high), and one roll of a pass's dice.
static bool byStartPitch(const Note& a,const Note& b){return a.start==b.start?a.pitch<b.pitch:a.start<b.start;}
static double nextDice(std::uint32_t& r){r=mix(r+0x9e3779b9U);return (r&0xffffff)/16777216.;}
double finite(double x, double fallback, double lo, double hi) { return std::isfinite(x) ? std::clamp(x, lo, hi) : fallback; }
bool sameHarmony(const Settings& a,const Settings& b){
    if(a.chordCount!=b.chordCount)return false;
    for(int i=0;i<a.chordCount;++i){
        auto a0=a,b0=b;a0.harmonyOrigin=b0.harmonyOrigin=0;const auto x=chordAtBeat(a0,i*a.chordSteps*.25),y=chordAtBeat(b0,i*b.chordSteps*.25);
        if(x.rootPc!=y.rootPc||x.tones.size!=y.tones.size)return false;
        for(int n=0;n<x.tones.size;++n)if(x.tones[n]!=y.tones[n])return false;
    }
    return true;
}
}   // (out of the anonymous namespace: ElectronicStyles uses it too)
// HARMONY: each chord its own colour. The song's extension stays on the tonic; the other chords take the
// colour their function asks for: a 13 (or a sus, in the add9 styles) on a major V or a dominant, an 11 on
// the ii, a 6/9 on the IV of a ninth song, plain sevenths on the iii and the vi. -1: the song's extension.
// Electronic genres and triad songs keep one colour.
int slotExtension(const Settings& s,int slot){
    if(isElectronicGenre(s.genre))return -1;const size_t i=(size_t)std::clamp(slot,0,7);const int e=s.extension,free=s.freeChords[i],degree=s.degrees[i];
    const bool lush=e==1||e==2||e==3||e==4||e==8||e==9,dance=e==5;if(!lush&&!dance)return -1;
    if(free>=24)return lush?9:-1;   // a dominant keeps its third (the build-up turns on it)
    if(free>=0||degree==0)return -1;
    const auto triad=sgk::buildChord(s.key,s.scale,degree,sgk::Extension::triad);const bool major=triad.third==4,minor=triad.third==3;
    if(degree==4&&major&&triad.fifth==7)return lush?9:6;
    if(!lush)return -1;
    if(degree==1&&minor&&triad.fifth==7)return e==1?-1:8;
    if(degree==3&&major&&e==2)return 4;
    if((degree==2||degree==5)&&minor)return 1;
    return -1;
}
namespace {
sgk::GrooveSettings pianoSettings(const Settings& s, std::uint32_t seed) {
    sgk::GrooveSettings p;
    p.keyRoot=s.key; p.scale=s.scale; p.extension=(sgk::Extension)s.extension; p.voicing=(sgk::Voicing)s.voicing;
    p.progressionLength=s.chordCount; p.progression=s.degrees; p.freeChords=s.freeChords;
    for(int i=0;i<8;++i)p.slotExtensions[(size_t)i]=slotExtension(s,i);
    p.bpm=s.bpm; p.swing=(float)s.swing; p.riffDensity=(float)s.density; p.humanize=(float)s.humanize;
    p.bass=(sgk::BassMode)s.bassMode; p.strings=(sgk::StringsMode)s.stringsMode;
    p.realism=true; p.variationEvery=4; p.fillEveryBars=4; p.fillStyle=sgk::FillStyle::mix;
    p.humanizeSeed=seed; p.riffSeed=seed; p.strum=.15f;
    // The groove family shapes the opening, preserving the generated answer. A saved library preset or hand-edited grid still replaces this below.
    const float density=(float)std::clamp(s.density,0.0,1.0);
    p.riffGenre=engineRow(s.genre);
    auto pattern=sgk::makeRandomPattern(seed,density,engineRow(s.genre));
    if(s.genre==int(Genre::pianoHouse)||s.genre==int(Genre::ninetiesHouse)||s.genre==int(Genre::danceStabs)){
        static const char* const attacks[][3]{
            {"x..x..x.","..x.x..x","x...x.x."},
            {"x..xx...","x.x...x.","..x.x.x."},
            {".x.x..x.","..x...xx","x..x.x.."}
        };
        const int row=s.genre==int(Genre::pianoHouse)?0:s.genre==int(Genre::ninetiesHouse)?1:2;
        for(size_t i=0;i+8<=pattern.rightHand.size();i+=16)
            for(int j=0;j<8;++j)pattern.rightHand[i+j]=attacks[row][mix(seed+unsigned(i))%3][j];
    }
    if(s.genre==latinHouseGenre){
        // Latin House plays a montuno over a tumbao left hand, never the Afro tresillo figure.
        static const char* const right[]{
            "x.x..x.x.x.x.x.x..x..x.x.x.x.x.x","x..x..x.x.x..x.x..x.x..x.x..x.x.",".x.x.xx..x.x.xx..x.x.xx..x.x.x.x",
            "x.x.x..x.x.x..x..x.x..x.x.x..x.x","x..x..x...x.x.....x..x..x.x.x...","x.x..x.x.x..x.x.x.x..x.x..x.x.x."};
        static const char* const left[]{
            "......x=....x=........x=....x=..","x.....x.....x...x.....x.....x...","x.....x...x.......x...x.....x...","......x=...x..x.......x=...x..x."};
        pattern.rightHand=right[mix(seed+41U)%6];pattern.leftHand=left[mix(seed+59U)%4];
        // Let the two sides of the clave answer with different montuno cells.
        const auto side=mix(seed+719u);
        if(side&1)pattern.rightHand.replace(16,16,right[(side>>1)%6],16);
        // Leave alternate beats to the tumbao. A clave side can also
        // answer with a longer tied chord instead of continuous eighths.
        for(int i=0;i<8;++i){
            const int pos=i*4;
            if((side>>(8+i))&1u){
                const auto attack=pattern.rightHand.find('x',pos);
                if(attack<pos+4)for(int j=int(attack)+1;j<pos+4;++j)pattern.rightHand[j]='=';
            }
        }
        if(side&2)for(int bar:{0,16}){
            const int k=bar+int((side>>4)%4)*4;
            std::rotate(pattern.rightHand.begin()+k,pattern.rightHand.begin()+k+1,pattern.rightHand.begin()+k+4);
        }
    }
    if(s.genre==afroHouseGenre){
        // The Afro piano no longer always opens on the tresillo: the take picks the head of each bar
        // (the tresillo stays one of four), the engine's tail answers it.
        static const char* const heads[]{"x..x..x.","..x..x.x","x...x.x.",".x..x..x"};const char* head=heads[mix(seed+83U)%4];
        auto& rh=pattern.rightHand;for(size_t bar=0;bar+8<=rh.size();bar+=16)for(size_t k=0;k<8;++k)rh[bar+k]=head[k];
    }
    if(s.density<.35) pattern=sgk::applyIntention(pattern,sgk::Intention::minimal,seed);
    if(s.density>.72) pattern=sgk::addGhostNotes(pattern,seed);
    sgk::repairHolds(pattern.rightHand);sgk::repairHolds(pattern.leftHand);
    if(pattern.rightHand.empty())pattern.rightHand="x...";
    if(pattern.leftHand.empty())pattern.leftHand="x...";
    p.pattern=sgk::userPatternIndex();
    for(int i=0;i<sgk::userPatternLength;++i) {
        p.userRight[(size_t)i]=pattern.rightHand[(size_t)i%pattern.rightHand.size()];
        p.userLeft[(size_t)i]=pattern.leftHand[(size_t)i%pattern.leftHand.size()];
    }
    return p;
}
// Compare attacks, not accents, held ticks or humanisation: another take should
// be a recognisably different rhythmic figure from the same genre vocabulary.
std::uint32_t pianoAttacks(const sgk::GroovePattern& pattern) {
    std::uint32_t bits=0;if(pattern.rightHand.empty())return bits;
    for(int i=0;i<32;++i){const char c=pattern.rightHand[(size_t)i%pattern.rightHand.size()];if(c!='.'&&c!='='&&c!='g')bits|=1U<<i;}
    return bits;
}
int bitCount(std::uint32_t bits){int count=0;for(;bits;bits&=bits-1)++count;return count;}
std::uint32_t freshPianoMotif(const Settings& settings,const sgk::GroovePattern& previous,std::uint32_t seed){
    const auto old=pianoAttacks(previous);if(!old)return seed;
    auto best=seed;double bestScore=-1;
    // Draw only from the plugin's own genre generator. Keep its timing cells,
    // harmonic anchors and density, rather than scattering arbitrary extra hits.
    for(unsigned attempt=0;attempt<32;++attempt){
        const auto candidate=attempt?mix(seed+attempt*0x9e3779b9U):seed;
        const auto attacks=pianoAttacks(sgk::GrooveEngine::basePattern(pianoSettings(settings,candidate)));
        const int changes=bitCount(old^attacks),all=bitCount(old|attacks);
        const double contrast=all?(double)changes/all:0;
        const double score=changes+contrast;
        if(score>bestScore){best=candidate;bestScore=score;}
        if(changes>=6&&contrast>=.35)return candidate;
    }
    return best;
}
// Competing lanes can humanize the same attack a few milliseconds apart.
// Keep one attack even when the vendor already cut the preceding voice short.
void monophonicLead(Clip& clip){
    constexpr double minimumAttack=1./64.;size_t written=0;
    for(size_t read=0;read<clip.notes.size();++read){const Note note=clip.notes[read];
        while(written>0){
            auto& previous=clip.notes[written-1];const double length=note.start-previous.start;
            if(length<minimumAttack){--written;continue;}
            if(previous.start+previous.length>note.start)previous.length=length;break;
        }
        clip.notes[written++]=note;
    }
    clip.notes.resize(written);
}
template<class E, class Filter> std::vector<Note> notesFrom(const std::vector<E>& stream, double beats, Filter filter) {
    // Note-offs pair per engine voice (piano part, guitar/drum lane): the same pitch in two
    // voices (a fill over a held chord) must not let one voice's note-off cut the other's
    // note to a millisecond stub. tidyNotes() then coalesces overlaps for the one MIDI channel.
    constexpr bool laned=std::is_same_v<E,fgl::NoteEvent>||std::is_same_v<E,fgg::NoteEvent>||std::is_same_v<E,fgd::NoteEvent>;
    constexpr int voices=32;
    constexpr double stub=1./32.;
    std::array<int,128*voices> active; active.fill(-1);
    std::array<int,128> latest; latest.fill(-1);
    std::vector<Note> notes;notes.reserve(stream.size()/2);std::vector<char> closed;closed.reserve(stream.size()/2);
    auto close=[&](int index,double length){auto& n=notes[(size_t)index];n.length=closed[(size_t)index]?std::max(n.length,length):length;closed[(size_t)index]=1;};
    for(const auto& e:stream) {
        if(!filter(e)||e.note<0||e.note>127) continue;
        int voice=0;if constexpr(laned)voice=e.lane;else voice=(int)e.part;
        auto& index=active[(size_t)e.note*voices+(size_t)std::clamp(voice,0,voices-1)];
        if(e.isNoteOn()) {
            // A unison inside a strum (another string or lane, the chord and a fill) lands a few ms
            // after the first one: one attack, not a flam or a millisecond stub. Drum flams stay.
            if constexpr(!std::is_same_v<E,fgd::NoteEvent>&&!std::is_same_v<E,fgl::NoteEvent>){const int last=latest[(size_t)e.note];
                if(last>=0&&e.ppq>=notes[(size_t)last].start&&e.ppq-notes[(size_t)last].start<stub){
                    auto& n=notes[(size_t)last];n.velocity=std::max(n.velocity,std::clamp(e.velocity,1,127));
                    if(index>=0&&index!=last)close(index,std::max(.001,e.ppq-notes[(size_t)index].start));
                    index=last;continue;}}   // its note-off now ends the merged note
            if(index>=0) close(index,std::max(.001,e.ppq-notes[(size_t)index].start));
            const double start=std::clamp(e.ppq,0.0,beats);
            if(start>=beats) {index=-1;continue;}
            int lane=0;if constexpr(laned)lane=e.lane;
            notes.push_back({start,.25,e.note,std::clamp(e.velocity,1,127),lane});closed.push_back(0);index=(int)notes.size()-1;latest[(size_t)e.note]=index;
        } else if(index>=0) {
            // A note humanised a hair before the section end belongs to the next bar: clipped
            // there it would only be a millisecond click, so it is dropped.
            const auto& n=notes[(size_t)index];
            close(index,e.ppq>=beats-1e-9&&n.start>beats-stub?-1.:std::max(.001,std::min(beats,e.ppq)-n.start)); index=-1;
        }
    }
    for(int i:active) if(i>=0&&!closed[(size_t)i]) {auto& n=notes[(size_t)i];n.length=n.start>beats-stub?-1.:std::max(.001,beats-n.start);closed[(size_t)i]=1;}
    notes.erase(std::remove_if(notes.begin(),notes.end(),[](const Note& n){return n.length<0;}),notes.end());
    return notes;
}
}
// Library entries by name, not by index: a preset added in the middle of a library moves the indices, never
// the names. -1 when a name is missing (tests/CoreTests.cpp checks every name used here resolves).
int progressionPresetNamed(const char* name){const auto& all=sgk::progressionPresets();for(int i=0;i<(int)all.size();++i)if(std::string(all[(size_t)i].name)==name)return i;return -1;}
int bassLineNamed(const char* name){const auto& all=sgk::bassLines();for(int i=0;i<(int)all.size();++i)if(std::string(all[(size_t)i].name)==name)return i;return -1;}
const std::vector<const char*>& genrePresetNames(){static const std::vector<const char*> n{"Turnaround  I - vi - ii - V","Soulful Descent  IV - iii - ii - I","Dorian Vamp  i - IV","Gospel Lift  IV - V - vi - I","Jackin' Minor  i - iv","Jackin' Dorian  i - IV - i - v","Deep Dorian  i - ii - IV - i","Dorian Vamp  i - IV","Disco Jack  ii - V - I - vi","Deep House Classic  vi - IV - I - V","Neo Soul  ii - iii - IV - V","Minor Flow  i - VI - III - VII","Turnaround  I - vi - ii - V",/* Techno, Electro, Latin: their own rows */"Phrygian Deep  i - bII - i - bvii","Late Night  i - VII - VI - VII","Latin Harmonic  i - iv - V - i"};return n;}
const std::vector<const char*>& afroPresetNames(){static const std::vector<const char*> n{"Dorian Vamp  i - IV","Deep Minor  i - v","Minor Flow  i - VI - III - VII","Late Night  i - VII - VI - VII","Jackin' Minor  i - iv","Phrygian Deep  i - bII - i - bvii","Phrygian Jack  i - bII","Deep Minor Vamp  i - VI","Minor Two  i - ii","Deep Soul Minor  i - iv - VII - VI","Jackin' Two  i - VII","Dorian Sway  i - VII - VII - IV"};return n;}
const std::vector<const char*>& genreBassLineNames(){static const std::vector<const char*> n{"Offbeat House","Soulful Hold & Push","Deep Sub Hold","Gospel Walk","Funky Octave Skip","Chicago Root Drive","Garage 2-Step Bounce","Afro House Groove","Disco Walk Up","Pumping Offbeat Octaves","Soulful Walk","Deep Sub Hold","Pumping Offbeat Octaves","Deep House Root","Speed Garage Octaves","Garage Skip"};return n;}
Settings resolveSectionHarmony(const Project& p,int section){
    auto s=p.settings;if(section<0||section>=(int)p.sections.size())return s;s.harmonyOrigin=p.sectionStart(section);const auto& h=p.sections[(size_t)section].harmony;
    if(h.enabled){
        if(h.key>=0)s.key=std::clamp(h.key,0,11);
        if(h.scale>=0)s.scale=std::clamp(h.scale,0,12);
        // Defensive: callers divide by chordSteps and take modulo chordCount.
        s.chordCount=std::clamp(h.chordCount,1,8);
        s.chordSteps=(h.chordSteps==8||h.chordSteps==16||h.chordSteps==32||h.chordSteps==64)?h.chordSteps:16;
        for(size_t i=0;i<s.degrees.size();++i){
            s.degrees[i]=std::clamp(h.degrees[i],0,6);
            s.freeChords[i]=std::clamp(h.freeChords[i],-1,35);
            s.manualChords[i]=h.manualChords[i]&&s.freeChords[i]>=0;
        }
    }
    return s;
}
sgk::GrooveSettings pianoEngineSettings(const Project& p,int track,std::uint32_t seed,std::uint32_t take,const Clip* clip){
    auto s=p.settings;const auto& t=p.tracks[(size_t)track];const auto& e=t.engine;
    if(clip){int section=p.sectionAtBeat(clip->position);if(!t.freeTimeline)for(size_t i=0;i<t.clips.size();++i)if(&t.clips[i]==clip){section=(int)i;break;}s=resolveSectionHarmony(p,section);}
    if(clip){s.density=takeFeel(e.density,clip->feel[0],s.density);s.swing=takeFeel(e.swing,clip->feel[1],s.swing);s.humanize=takeFeel(e.humanize,clip->feel[2],s.humanize);}
    double energy=1;if(clip){const int section=t.freeTimeline?p.sectionAtBeat(clip->position):[&]{for(size_t i=0;i<t.clips.size();++i)if(&t.clips[i]==clip)return (int)i;return -1;}();if(section>=0&&section<(int)p.sections.size()){const auto& sec=p.sections[(size_t)section];
        // Auto energy: in a song with drops the main part (the verse) leaves room, so the drop is the fuller one.
        const bool drops=std::any_of(p.sections.begin(),p.sections.end(),[](const SongSection& x){return x.type==Section::drop;});
        energy=sec.energy>=0?energyScale(sec.energy):sec.type==Section::main&&drops&&!isElectronicGenre(p.settings.genre)&&!isDrumTrack(track)?.82:1.;}}   /* the groove stays: only the band thins */
    s.density=std::clamp(s.density*energy,0.,1.);
    auto trackSettings=s;if(e.density>=0)trackSettings.density=std::clamp(e.density*energy,0.,1.);
    // A regenerated track/song shares its musical take across sections. Legacy
    // projects retain the song motif until explicitly regenerated.
    const auto motifSeed=take?take:mix(s.seed+(std::uint32_t)track*131U);
    auto ps=pianoSettings(trackSettings,e.riffSeed?e.riffSeed:motifSeed);
    // Develop the selected bass figure without replacing its groove or its strong anchors.
    // Root/fifth/octave substitutions stay inside the current chord; pickups never
    // overwrite held notes. A take loops coherently through the song's sections.
    // Latin House: a real tumbao under the montuno, the bass anticipating the harmony (the fifth on the and of two,
    // the root on four, tied over the bar line, never on the one) instead of the Afro line it used to borrow.
    // Four tumbao figures (the take or the seed picks one), all anticipating: pickups and octave answers vary.
    static const std::string tumbaos[]{"......5=====R===......O=====R=.A","...R..5=....R===...R..5=...5R=.A","......5===.5R===......5===.OR===","..R...5=====R===..O...5=====R=.A",
        "R.....5=..R.5===R.....5=...O=.A.","......5=.R..O===......5=.R..5=.A","...5..R=....5===...O..R=....5=.A","R..R..5=....R=.AR..R..5=..O.R==="};
    const std::string& tumbao=tumbaos[mix((take?take:e.riffSeed?e.riffSeed:seed)^0x7b3c2a19U)%8];
    if(track==1&&s.genre==latinHouseGenre&&sgk::isBassLine(ps.bass)&&!(take||e.riffSeed))ps.bassLineOverride=tumbao;
    if(track==1&&(take||e.riffSeed)&&sgk::isBassLine(ps.bass)){
        auto line=s.genre==latinHouseGenre?tumbao:sgk::bassLines()[(size_t)sgk::bassLineIndex((int)ps.bass)].line;
        const auto source=line;
        for(size_t i=1;i<line.size();++i){
            const auto choice=mix((e.riffSeed?e.riffSeed:take)+(std::uint32_t)i*7919U);
            const auto barStart=source.begin()+(i/16)*16;
            const bool firstTone=std::none_of(barStart,source.begin()+i,[](char c){return c!='.'&&c!='='&&c!='G';});
            if(firstTone||i%8==0||e.segmentLocked[(i/8)%4]||source[i]=='=')continue;
            if(source[i]=='R'||source[i]=='O'||source[i]=='5'){
                static constexpr char tones[]{'R','O','5'};
                line[i]=tones[choice%3];
                if(i%4!=0&&source[(i+1)%source.size()]!='='&&choice%3==0)line[i]='.';
            }else if(source[i]=='.'&&s.genre!=afroHouseGenre&&source[i-1]!='='&&source[(i+1)%source.size()]!='='&&choice%4==0)line[i]=(choice&8)?'R':'5';   // Afro stays dry: no extra pickups
        }
        ps.bassLineOverride=std::move(line);
    }
    // BASS PHRASES: a library line (two bars) becomes a four-bar phrase, the way a bass player shapes it: the line,
    // its first bar again, then a turnaround bar of the genre's idiom (a walk up the chord, an octave run, a held
    // root and a push) that leads into the next phrase. Not Latin (the tumbao),
    // Afro (the dry line that leaves the kicks free) or the electronic genres.
    if(track==1&&sgk::isBassLine(ps.bass)&&s.genre!=latinHouseGenre&&s.genre!=afroHouseGenre&&!isElectronicGenre(s.genre)){
        static const std::vector<std::string> house{"..R..5..O..5..A.","R..R..O..5..3.A.","..R.5.O.5.3...A.","R.R.O.5.7.5.3.A.","..R...R.5.O.5.SA"},
            soul{"R..3..5.6.5.3.A.","R.3.5.6.7.6.5.SA","R=.3.5.6.O.7.5A.","R...3...5...6.A.","R=..3=..5=..6.A."},
            deep{"R=====..7...5.A.","R.....R...5..OA.","R==.....3...5.A.","R=====....5.7.A."},
            disco{"R.O.3.O.5.O.6.SA","R..R.3.5.6.7.OSA","R.O.R.O.5.6.7.A.","R.3.5.O.7.5.3.SA"},
            garage{"R..O.R..5..O.7A.","R..R..O..5.R.7A.","R.R...O.R..5..A."},
            jack{"R..R.O.R..5.O.SA","R.R.O.R.5.R.7.A.","..R..ORO..5..5A."},
            neo{"R=...3.5..6..7A.","R..3.5..7..6..A.","R==...3.5==..6A."};
        const auto g=(Genre)s.genre;
        const auto& turns=g==Genre::soulful||g==Genre::gospel?soul:g==Genre::deepHouse||g==Genre::chill?deep:g==Genre::discoHouse?disco:g==Genre::ukGarage?garage:g==Genre::jackinHouse||g==Genre::pianoJack?jack:g==Genre::neoSoul?neo:house;
        const std::string base=ps.bassLineOverride.empty()?sgk::bassLines()[(size_t)sgk::bassLineIndex((int)ps.bass)].line:ps.bassLineOverride;
        if(base.size()==32){const auto pick=mix((take?take:e.riffSeed?e.riffSeed:motifSeed)^0x1f83d9abU);
            ps.bassLineOverride=base+base.substr(0,16)+turns[pick%turns.size()];}
    }
    ps.humanizeSeed=seed;   // NEW FEEL (e.humanizeSeed) is applied after generation: it must never change the notes
    ps.swing=(float)(e.swing<0?s.swing:e.swing);ps.humanize=(float)(e.humanize<0?s.humanize:e.humanize);ps.riffDensity=(float)(e.density<0?s.density:std::clamp(e.density*energy,0.,1.));
    ps.velocity=e.velocity;ps.gate=(float)e.gate;ps.strum=(float)e.strum;ps.centre=e.centre;ps.movement=e.movement;ps.octaveTop=e.octaveTop;
    ps.strumDirection=e.strumDirection;ps.topLine=(sgk::TopLine)e.topLine;ps.approach=(sgk::ApproachStyle)e.approach;ps.evolveBars=e.evolveBars;ps.humanizeStyle=e.humanizeStyle;ps.bassFeel=e.bassFeel;
    ps.rangeLow=e.rangeLow;ps.rangeHigh=e.rangeHigh;ps.realism=e.realism;ps.grooveBars=e.grooveBars;
    // COMPING PHRASES: a two-bar keys groove plays as four bars (the groove, then the engine's variation of it as the answer),
    // not one cell looped; the arrangement still counts it as two. The electronic genres keep their loop.
    if(track==0&&e.grooveBars==2&&!isElectronicGenre(s.genre))ps.grooveBars=4;ps.segmentOrder=e.segments;
    ps.fillEveryBars=e.fillEvery;ps.fillStyle=(sgk::FillStyle)(e.fillStyle<0?(int)sgk::FillStyle::mix:std::min(e.fillStyle,sgk::numFillStyles-1));ps.variationEvery=e.variationEvery;
    ps.stepsPerChord=s.chordSteps;ps.inversions=e.inversions;ps.velocityOrder=e.velocityOrder;
    // Piano and bass are separate tracks: a shared pitch must not cut or steal the other's note.
    ps.separateBass=true;
    if(e.riffSeed)ps.riffSeed=e.riffSeed;
    if(e.pattern>=0&&e.pattern<=sgk::userPatternIndex())ps.pattern=e.pattern;
    if(e.pattern==sgk::userPatternIndex()){ps.userRight=e.userRight;ps.userLeft=e.userLeft;ps.userVelRight=e.userVelRight;ps.userVelLeft=e.userVelLeft;}
    return ps;
}
void setPianoPattern(EngineOptions& e,const sgk::GroovePattern& pattern){
    e.pattern=sgk::userPatternIndex();e.patternAuto=false;
    for(size_t i=0;i<32;++i){e.userRight[i]=pattern.rightHand.empty()?'.':pattern.rightHand[i%pattern.rightHand.size()];e.userLeft[i]=pattern.leftHand.empty()?'.':pattern.leftHand[i%pattern.leftHand.size()];}
}
void applyPianoIntention(Project& p,int track,int intention,bool keepRhythm,bool keepHarmony,std::uint32_t seed)
{
    const auto which = (sgk::Intention) std::clamp (intention,0,sgk::numIntentions-1);
    const auto s = pianoEngineSettings(p,track,seed);auto& e=p.tracks[(size_t)track].engine;
    if(e.swing<0)e.swing=p.settings.swing;
    if(e.humanize<0)e.humanize=p.settings.humanize;
    auto nudge=[](auto& value,double delta,double lo,double hi){value=(std::decay_t<decltype(value)>)std::clamp((double)value+delta,lo,hi);};

    if (! keepRhythm)
    {
        const auto source = sgk::applySegmentOrder (sgk::GrooveEngine::basePattern (s), s.segmentOrder);
        if (source.length() == sgk::userPatternLength)
        {
            auto result = sgk::applyIntention (source, which, seed);
            for (int seg = 0; seg < sgk::numSegments; ++seg)
                if (e.segmentLocked[(size_t) seg])
                    sgk::copySegment (result, source, seg);   // locked parts stay
            sgk::repairHolds (result.rightHand);
            sgk::repairHolds (result.leftHand);
            e.segments={0,1,2,3};
            setPianoPattern(e,result);
        }

        // The feel goes with the rhythm.
        switch (which)
        {
            case sgk::Intention::soulful:   nudge (e.swing, 0.05f, 0.0f, 0.5f); nudge (e.gate, 0.08f, 0.1f, 1.0f); nudge (e.humanize, 0.05f, 0.0f, 0.6f); break;
            case sgk::Intention::funky:     nudge (e.swing, 0.08f, 0.0f, 0.55f); nudge (e.gate, -0.12f, 0.2f, 1.0f); nudge (e.velocity, 4.0f, 1.0f, 127.0f); break;
            case sgk::Intention::minimal:   nudge (e.gate, 0.08f, 0.1f, 1.0f); e.fillEvery = (std::decay_t<decltype(e.fillEvery)>)(0.0f); break;
            case sgk::Intention::energetic: nudge (e.velocity, 6.0f, 1.0f, 127.0f); nudge (e.gate, -0.05f, 0.2f, 1.0f);
                                            if ((int)e.fillEvery == 0) e.fillEvery = (std::decay_t<decltype(e.fillEvery)>)(2.0f);
                                            e.octaveTop = (std::decay_t<decltype(e.octaveTop)>)(1.0f); break;
            case sgk::Intention::sophisticated: nudge (e.strum, 0.08f, 0.0f, 1.0f); break;
            case sgk::Intention::straighter: nudge (e.swing, -0.1f, 0.0f, 0.55f); nudge (e.humanize, -0.05f, 0.0f, 0.6f); break;
        }
    }

    if (! keepHarmony)
    {
        // Only colours and voicings: the chords of the progression never change.
        const int ext = (int)p.settings.extension;
        const int voicing = (int)p.settings.voicing;
        switch (which)
        {
            case sgk::Intention::soulful:
                if (ext < 2) p.settings.extension = (std::decay_t<decltype(p.settings.extension)>)(2.0f);                     // 9ths
                if (voicing == (int) sgk::Voicing::close) p.settings.voicing = (std::decay_t<decltype(p.settings.voicing)>)((float) sgk::Voicing::rootless);
                if ((int)e.approach == 0) e.approach = (std::decay_t<decltype(e.approach)>)(1.0f);
                break;
            case sgk::Intention::funky:
                if (ext == 0) p.settings.extension = (std::decay_t<decltype(p.settings.extension)>)(1.0f);                    // 7ths
                if (voicing == (int) sgk::Voicing::wide) p.settings.voicing = (std::decay_t<decltype(p.settings.voicing)>)((float) sgk::Voicing::close);
                break;
            case sgk::Intention::minimal:
                if (ext > 2) p.settings.extension = (std::decay_t<decltype(p.settings.extension)>)(1.0f);
                p.settings.voicing = (std::decay_t<decltype(p.settings.voicing)>)((float) sgk::Voicing::shell);
                break;
            case sgk::Intention::energetic:
                if (voicing == (int) sgk::Voicing::shell) p.settings.voicing = (std::decay_t<decltype(p.settings.voicing)>)((float) sgk::Voicing::close);
                break;
            case sgk::Intention::sophisticated:
                p.settings.extension = (std::decay_t<decltype(p.settings.extension)>)(ext == 3 ? 4.0f : 3.0f);                // 11ths / 13ths, or 6/9
                p.settings.voicing = (std::decay_t<decltype(p.settings.voicing)>)((float) (voicing == (int) sgk::Voicing::drop2 ? sgk::Voicing::drop24 : sgk::Voicing::drop2));
                if ((int)e.approach == 0) e.approach = (std::decay_t<decltype(e.approach)>)(2.0f);
                break;
            case sgk::Intention::straighter:
                break;   // a rhythm move only
        }
    }
}

int trackAtRow(int row) { static constexpr int order[]{4,5,6,7,8,9,10,11,12,13,14,15,16,1,0,2,3,leadTrack}; return row>=trackCount?std::clamp(row,trackCount,maxTracks-1):order[std::clamp(row,0,trackCount-1)]; }
double defaultDrumNoteLength(int track){
    // Same gates as fasegroovedrums::GrooveEngine::noteLength (in beats).
    if(!isDrumTrack(track))return .25;
    switch((fgd::Lane)(track-4)){
        case fgd::Lane::closedHat:case fgd::Lane::shaker:case fgd::Lane::tambourine:return .225;
        case fgd::Lane::openHat:return .5;
        case fgd::Lane::crash:return 2.;
        default:return 1.;
    }
}
int rowForTrack(int track) { if(isManualTrack(track))return track;for(int i=0;i<trackCount;++i)if(trackAtRow(i)==track)return i;return 0; }
const char* sectionName(Section s) {
    static const char* names[]{"Main","Intro","Breakdown","Build-up","Drop","Outro"};
    return names[std::clamp((int)s,0,5)];
}
const GenreProfile& genreProfile(int genre) {
    static constexpr GenreProfile profiles[]{
        {120,128,124,32,true},  // Piano House
        {118,125,122,32,false}, // Soulful: a musical lift, not a rave roll
        {115,125,120,32,false}, // Deep: gradual development
        {118,125,123,16,false}, // Gospel: soulful-house working range
        {122,128,125,32,false}, // Jackin' House: 122–128, centre 125, shuffle not speed garage
        {124,130,126,32,true},  // Jackin' Piano
        {130,135,132,32,true},  // Garage / UK
        {120,124,121,32,false}, // Afro House: percussion-led, swung, deep lift (120-124)
        {112,124,120,32,false}, // Funky / Disco
        {120,130,126,32,true},  // 90s Piano
        { 92,112, 98,16,false}, // Neo Soul / Broken: warm-up/broken-groove policy
        { 90,115,100,16,false}, // Chill / Pads: downtempo warm-up policy
        {124,130,128,32,true},  // Dance Stabs
        {126,145,132,32,true},  // Techno
        {124,132,128,32,true},  // Electro House
        {120,127,124,32,false}  // Latin House: clave, cowbell and congas, straighter
    };
    static_assert(std::size(profiles)==numGenres);
    return profiles[normaliseGenre(genre)];
}
std::vector<std::string> genres() { std::vector<std::string> out; for(auto s:sgk::grooveCategories()) out.emplace_back(s);out[(size_t)deepHouseGenre]="Deep House";out[(size_t)afroHouseGenre]="Afro House";out.emplace_back("Techno");out.emplace_back("Electro House");out.emplace_back("Latin House");return out; }
double Project::sectionStart(int index) const { double p=0; for(int i=0;i<std::clamp(index,0,(int)sections.size());++i) p+=sections[(size_t)i].bars*4.0; return p; }
double Project::clipLength(int track,int section) const {
    if(track>=0&&track<(int)tracks.size()&&tracks[(size_t)track].freeTimeline){const auto& clips=tracks[(size_t)track].clips;return section>=0&&section<(int)clips.size()?clips[(size_t)section].span:0;}
    if(section<0||section>=(int)sections.size())return 0;
    if(track>=0&&track<(int)tracks.size()&&section<(int)tracks[(size_t)track].clips.size()){
        const double span=tracks[(size_t)track].clips[(size_t)section].span;if(std::isfinite(span)&&span>0)return std::clamp(span,.25,maxClipBeats);
    }
    return sections[(size_t)section].bars*4.;
}
double Project::bpmAt(double beat) const{return tempoAutomation.active()?bpmFromAutomation(tempoAutomation.valueAt(beat)):settings.bpm;}
double Project::secondsAt(double beat) const{
    if(!tempoAutomation.active())return beat*60./settings.bpm;
    // Segment by segment between the lane's points (Simpson's rule, 16 steps each): the time of a position costs
    // a few dozen evaluations per point, not one per 1/64 beat from the song start (the ruler asks it per label).
    const double end=std::max(0.,beat);auto inv=[&](double b){return 60./bpmAt(b);};
    auto simpson=[&](double a,double z){if(z<=a)return 0.;constexpr int n=16;const double h=(z-a)/n;double sum=inv(a)+inv(z);for(int i=1;i<n;++i)sum+=inv(a+i*h)*(i%2?4:2);return sum*h/3;};
    double seconds=0,from=0;for(const auto& point:tempoAutomation.points){if(point.beat<=from)continue;if(point.beat>=end)break;seconds+=simpson(from,point.beat);from=point.beat;}
    return seconds+simpson(from,end);
}
double Project::beatAtSeconds(double target) const{
    if(!(target>0))return 0.;
    if(!tempoAutomation.active())return target*settings.bpm/60.;
    double lo=0.,hi=std::max(length(),target*5.);while(secondsAt(hi)<target)hi*=2.;
    for(int i=0;i<36;++i){const double mid=.5*(lo+hi);if(secondsAt(mid)<target)lo=mid;else hi=mid;}
    return .5*(lo+hi);
}
double Project::length() const {
    // Running section starts: length() runs on every timer tick and paint.
    std::vector<double> starts(sections.size()+1,0.);for(size_t i=0;i<sections.size();++i)starts[i+1]=starts[i]+sections[i].bars*4.0;
    double end=starts.back();
    for(size_t ti=0;ti<tracks.size();++ti)for(size_t si=0;si<tracks[ti].clips.size();++si)
        if(tracks[ti].clips[si].span>0)end=std::max(end,(tracks[ti].freeTimeline?tracks[ti].clips[si].position:starts[std::min(si,sections.size())])+clipLength((int)ti,(int)si));
    return end;
}
namespace {
bool repeatLoop(const std::vector<Note>& source,double period,double duration,std::vector<Note>& notes,double phase=0){
    if(!std::isfinite(period)||period<=0||!std::isfinite(duration)||duration<=0||!std::isfinite(phase)||phase<0||phase>=period)return false;
    if(source.empty()){notes.clear();return true;}
    const double cycles=std::ceil((duration+phase)/period);
    if(!std::isfinite(cycles)||cycles>2000000/source.size())return false;
    const auto repeats=(size_t)cycles;
    Clip rendered;
    for(size_t repeat=0;repeat<repeats;++repeat)for(auto n:source){n.start+=repeat*period-phase;const double end=std::min(n.start+n.length,duration);n.start=std::max(0.,n.start);if(end-n.start>=1./960.){n.length=end-n.start;rendered.notes.push_back(n);}}
    tidyNotes(rendered,duration);notes=std::move(rendered.notes);return true;
}
bool resizedLoop(Clip& clip,double previous,double duration){
    if(clip.audioOffset>=0){clip.audioDuration*=duration/previous;clip.loopLength=clip.loopPhase=0;clip.loopSource.clear();if(!clip.notes.empty()){clip.notes.resize(1);clip.notes[0].start=0;clip.notes[0].length=duration;}return true;}
    std::vector<Note> expected;
    const bool unchanged=clip.loopLength>0&&repeatLoop(clip.loopSource,clip.loopLength,previous,expected,clip.loopPhase)&&expected.size()==clip.notes.size()&&std::equal(expected.begin(),expected.end(),clip.notes.begin(),[](const Note& a,const Note& b){return a==b;});
    if(!unchanged){
        if(clip.loopLength>previous){
            // Edits in a shortened view must retain the hidden part of the source.
            std::vector<Note> source;for(auto n:clip.loopSource)if(n.start>=previous)source.push_back(n);
            for(auto n:clip.notes){auto it=std::lower_bound(clip.loopSource.begin(),clip.loopSource.end(),n,byStartPitch);
                if(it!=clip.loopSource.end()&&it->start==n.start&&it->pitch==n.pitch&&it->lane==n.lane&&n.length==std::min(it->length,previous-n.start))n.length=it->length;
                source.push_back(n);}
            Clip clean;clean.notes=std::move(source);tidyNotes(clean,clip.loopLength);clip.loopSource=std::move(clean.notes);
        }else{clip.loopSource=clip.notes;clip.loopLength=previous;clip.loopPhase=0;}
    }
    return repeatLoop(clip.loopSource,clip.loopLength,duration,clip.notes,clip.loopPhase);
}
}
bool rebuildClipLoop(Clip& clip,double duration){
    return repeatLoop(clip.loopSource,clip.loopLength,duration,clip.notes,clip.loopPhase);
}
void Project::refitAudioClips(){
    for(auto& t:tracks){if(t.instrument!="sample")continue;const auto& s=t.sampler;
        const double beatsPerSecond=(s.sync?s.sourceBpm:settings.bpm/std::pow(2.,(s.transpose+s.fine*.01)/12.))/60.;
        for(auto& c:t.clips)if(c.audioOffset>=0&&c.audioDuration>0){c.span=c.audioDuration*beatsPerSecond;c.loopLength=c.loopPhase=0;c.loopSource.clear();if(!c.notes.empty()){c.notes.resize(1);c.notes[0].start=0;c.notes[0].length=c.span;}}}
    normalise();
}
bool Project::trimClipStart(int track,int index,double start){
    if(track<0||track>=(int)tracks.size()||!tracks[(size_t)track].freeTimeline||index<0||index>=(int)tracks[(size_t)track].clips.size()||!std::isfinite(start))return false;
    auto& t=tracks[(size_t)track];auto& c=t.clips[(size_t)index];const double from=c.position,length=c.span,end=from+length;
    double lowest=0;if(index>0)lowest=t.clips[(size_t)index-1].position+t.clips[(size_t)index-1].span;
    start=std::clamp(std::round(start*960)/960.,lowest,end-.25);
    if(c.audioOffset>=0&&c.audioDuration>0&&length>0){const double secondsPerBeat=c.audioDuration/length;start=std::max(start,from-c.audioOffset/secondsPerBeat);
        const double delta=start-from;c.audioOffset=std::max(0.,c.audioOffset+delta*secondsPerBeat);c.audioDuration=(end-start)*secondsPerBeat;c.position=start;c.span=end-start;
        c.loopLength=c.loopPhase=0;c.loopSource.clear();if(c.notes.empty())c.notes.push_back({0,c.span,t.sampleRoot,127,0});c.notes.resize(1);c.notes[0].start=0;c.notes[0].length=c.span;normalise();return true;}
    const double delta=start-from;if(std::abs(delta)<1e-9)return true;const double newLength=end-start;
    std::vector<Note> expectedLoop;
    const bool pureLoop=c.loopLength>0&&repeatLoop(c.loopSource,c.loopLength,length,expectedLoop,c.loopPhase)&&expectedLoop==c.notes;
    if(pureLoop){c.loopPhase=std::fmod(std::fmod(c.loopPhase+delta,c.loopLength)+c.loopLength,c.loopLength);if(!rebuildClipLoop(c,newLength))return false;}
    else{c.loopLength=c.loopPhase=0;c.loopSource.clear();std::vector<Note> kept;for(auto n:c.notes){n.start-=delta;const double noteEnd=n.start+n.length;if(noteEnd<=1./960.)continue;if(n.start<0){n.length=noteEnd;n.start=0;}if(n.start>=newLength)continue;n.length=std::min(n.length,newLength-n.start);kept.push_back(n);}c.notes=std::move(kept);}
    c.position=start;c.span=newLength;normalise();return true;
}
bool Project::resizeClipLoop(int track,int section,double beats){
    if(track<0||track>=(int)tracks.size()||section<0||section>=(int)tracks[(size_t)track].clips.size()||!std::isfinite(beats))return false;
    beats=std::clamp(std::round(beats*960)/960.,.25,maxClipBeats);auto candidate=tracks[(size_t)track].clips[(size_t)section];
    if(candidate.audioOffset>=0){const double previous=clipLength(track,section);candidate.audioDuration*=beats/previous;candidate.loopLength=0;candidate.loopPhase=0;candidate.loopSource.clear();if(!candidate.notes.empty()){candidate.notes.resize(1);candidate.notes[0].start=0;candidate.notes[0].length=beats;}}
    else if(!resizedLoop(candidate,clipLength(track,section),beats))return false;
    size_t count=candidate.notes.size()+candidate.loopSource.size();if(count>2000000)return false;
    for(size_t ti=0;ti<tracks.size();++ti)for(size_t si=0;si<tracks[ti].clips.size();++si)if((int)ti!=track||(int)si!=section){const auto& c=tracks[ti].clips[si];count+=c.notes.size()+c.loopSource.size();if(count>2000000)return false;}
    const double before=length();const bool wholeLoop=loopStart==0&&loopEnd==before;
    candidate.span=tracks[(size_t)track].freeTimeline?beats:std::abs(beats-sections[(size_t)section].bars*4.)<1./960.?0:beats;
    if(tracks[(size_t)track].freeTimeline){auto edited=*this;const double at=candidate.position;edited.tracks[(size_t)track].clips.erase(edited.tracks[(size_t)track].clips.begin()+section);const int placed=edited.placeClip(track,std::move(candidate),at);if(placed<0)return false;if(wholeLoop)edited.loopEnd=edited.length();*this=std::move(edited);return true;}
    tracks[(size_t)track].clips[(size_t)section]=std::move(candidate);if(wholeLoop)loopEnd=length();normalise();return true;
}
bool Project::resizeSectionLoop(int index,int bars){
    if(index<0||index>=(int)sections.size()||std::any_of(tracks.begin(),tracks.end(),[](const Track& t){return t.freeTimeline;}))return false;bars=std::clamp(bars,1,128);
    std::vector<Clip> clips;for(size_t ti=0;ti<tracks.size();++ti){if(index>=(int)tracks[ti].clips.size())return false;auto candidate=tracks[ti].clips[(size_t)index];
        if(!resizedLoop(candidate,clipLength((int)ti,index),bars*4.))return false;candidate.span=0;clips.push_back(std::move(candidate));}
    size_t count=0;for(size_t ti=0;ti<tracks.size();++ti)for(size_t si=0;si<tracks[ti].clips.size();++si){const auto& c=(int)si==index?clips[ti]:tracks[ti].clips[si];count+=c.notes.size()+c.loopSource.size();if(count>2000000)return false;}
    resizeSection(index,bars);for(size_t ti=0;ti<tracks.size();++ti)tracks[ti].clips[(size_t)index]=std::move(clips[ti]);normalise();return true;
}
// Sections named "Audio take" are added only to make room for a long dropped or recorded take.
// Once the audio there is trimmed away, the empty ones at the end go, so the song (and its
// export) ends with the music instead of with silence.
void Project::dropUnusedAudioTakeSections(){
    if(sections.empty()||sections.back().name!="Audio take")return;
    std::vector<double> starts(sections.size()+1,0.);for(size_t i=0;i<sections.size();++i)starts[i+1]=starts[i]+sections[i].bars*4.;
    double used=0;
    for(const auto& t:tracks)for(size_t ci=0;ci<t.clips.size();++ci){const auto& c=t.clips[ci];
        const bool content=!c.notes.empty()||c.audioOffset>=0;if(!content)continue;
        const double from=t.freeTimeline?c.position:starts[std::min(ci,sections.size())];
        const double to=t.freeTimeline?c.position+c.span:ci<sections.size()?(c.span>0?from+c.span:starts[ci+1]):from;used=std::max(used,to);}
    while(sections.size()>1&&sections.back().name=="Audio take"){
        const size_t last=sections.size()-1;if(starts[last]<used-1e-9){const int bars=(int)std::ceil((used-starts[last])/4.-1e-9);if(bars<sections.back().bars)sections.back().bars=std::max(1,bars);break;}
        sections.pop_back();for(auto& t:tracks)if(!t.freeTimeline&&t.clips.size()>sections.size())t.clips.resize(sections.size());}
    const double end=[&]{double e=0;for(const auto& x:sections)e+=x.bars*4.;return e;}();if(loopEnd>end)loopEnd=end;if(loopStart>loopEnd)loopStart=0;
}
void Project::normalise() {
    dropUnusedAudioTakeSections();
    for(int b=0;b<2;++b){auto& rack=returnEffects[(size_t)b];rack.name=b==0?"Return A":"Return B";if(rack.effects.size()>maxTrackEffects)rack.effects.resize(maxTrackEffects);}
    masterEffects.name="Master";if(masterEffects.effects.size()>maxTrackEffects)masterEffects.effects.resize(maxTrackEffects);
    auto& s=settings;
    s.genre=normaliseGenre(s.genre); s.key=std::clamp(s.key,0,11); s.scale=std::clamp(s.scale,0,12);
    if(s.chordSteps!=8&&s.chordSteps!=16&&s.chordSteps!=32&&s.chordSteps!=64)s.chordSteps=16;
    s.extension=std::clamp(s.extension,0,10); s.voicing=std::clamp(s.voicing,0,10);
    const auto& tempo=genreProfile(s.genre);
    s.bpm=finite(s.bpm,tempo.preferredBpm,s.freeTempo?30:tempo.minBpm,s.freeTempo?300:tempo.maxBpm); s.swing=finite(s.swing,.2,0,1.5); s.density=finite(s.density,.55,0,1); s.humanize=finite(s.humanize,.2,0,1);
    s.targetSeconds=finite(s.targetSeconds,0,0,24*3600);if(!(s.targetSeconds>0))s.targetEnabled=false;s.targetToleranceSeconds=finite(s.targetToleranceSeconds,5,0,600);
    s.chordCount=std::clamp(s.chordCount,1,8); s.bassMode=std::clamp(s.bassMode,0,sgk::numBassModes-1); s.stringsMode=std::clamp(s.stringsMode,0,10);
    for(auto& d:s.degrees) d=std::clamp(d,0,6);
    for(auto& c:s.freeChords) c=std::clamp(c,-1,35);
    for(size_t i=0;i<s.manualChords.size();++i)if(s.freeChords[i]<0)s.manualChords[i]=false;
    if(sections.empty()) sections.push_back({Section::main,8,"Main"});
    if(sections.size()>64) sections.resize(64);
    for(auto& p:sections) {p.bars=std::clamp(p.bars,1,128); p.type=(Section)std::clamp((int)p.type,0,5);}
    if(tracks.size()>maxTracks) tracks.resize(maxTracks);
    while(tracks.size()<trackCount) { Track t; t.kind=(int)tracks.size(); t.name=t.kind==leadTrack?"Lead":t.kind<4?std::array<const char*,4>{"Piano","Bass","Strings","Guitar"}[(size_t)t.kind]:fgd::laneName(t.kind-4); if(t.kind==leadTrack){t.gain=.22;t.engine.density=.42;t.engine.roomForBand=false;t.engine.fillEvery=8;} tracks.push_back(t); }
    const double songLength=length();   /* once for the whole normalisation pass */
    for(size_t i=0;i<tracks.size();++i) {
        auto& t=tracks[i]; t.kind=(int)i; if(!isManualTrack(t.kind)){t.vocalChops=false;t.part=0;}if(t.vocalChops)t.part=0; if(!t.freeTimeline)t.clips.resize(sections.size());else if(t.clips.size()>4096)t.clips.resize(4096);
        t.sampler.normalise();t.group=std::clamp(t.group,-1,1);for(auto& send:t.sends)send=finite(send,0,0,1);if(t.sampleHash.size()>64)t.sampleHash.clear();
        t.gain=finite(t.gain,.75,0,2); t.pan=finite(t.pan,0,-1,1); t.sampleRoot=std::clamp(t.sampleRoot,0,127); t.sound=std::clamp(t.sound,0,7)   /* 8 guide sounds (Sub Sine is 7) */;
        std::array<bool,maxTrackEffects> usedEffects{};
        t.effects.erase(std::remove_if(t.effects.begin(),t.effects.end(),[&](const auto& fx){if(fx.slot<1||fx.slot>maxTrackEffects||usedEffects[(size_t)(fx.slot-1)])return true;usedEffects[(size_t)(fx.slot-1)]=true;return false;}),t.effects.end());
        for(auto& fx:t.effects){if(fx.name.size()>384)fx.name.resize(384);if(fx.pluginName.empty())fx.pluginName="Effect";}
        t.volume.normalise(songLength);t.panAutomation.normalise(songLength,1.);
        if(t.parameters.size()>(size_t)maxParameterLanes)t.parameters.resize((size_t)maxParameterLanes);
        for(auto& lane:t.parameters){if(lane.slot< -1||lane.slot>maxTrackEffects){lane.slot=0;lane.index=-1;}lane.index=std::max(-1,lane.index);if(t.kind!=0||lane.slot!=-1||lane.index!=0)lane.generatedTone=false;if(lane.name.size()>128)lane.name.resize(128);lane.curve.normalise(songLength,1.);}
        auto& e=t.engine;
        e.globalOctave=std::clamp(e.globalOctave,-2,2);e.pattern=std::clamp(e.pattern,-1,10000);e.velocity=std::clamp(e.velocity,1,127);e.grooveBars=std::clamp(e.grooveBars,1,4);
        e.swing=finite(e.swing,-1,-1,1.5);e.humanize=finite(e.humanize,-1,-1,1);e.density=finite(e.density,-1,-1,1);
        e.gate=finite(e.gate,.55,.02,2);e.strum=finite(e.strum,.15,0,1);e.accent=finite(e.accent,.85,0,1);e.tone=finite(e.tone,.5,0,1);
        e.reverb=finite(e.reverb,.12,0,1);e.chorus=finite(e.chorus,0,0,1);e.pump=finite(e.pump,0,0,1);e.pumpRelease=finite(e.pumpRelease,.2,.05,1);
        e.centre=std::clamp(e.centre,24,108);e.rangeLow=std::clamp(e.rangeLow,0,126);e.rangeHigh=std::clamp(e.rangeHigh,e.rangeLow+1,127);
        e.fillEvery=std::clamp(e.fillEvery,0,32);e.fillStyle=std::clamp(e.fillStyle,-1,20);e.variationEvery=std::clamp(e.variationEvery,0,32);e.midiNote=std::clamp(e.midiNote,-1,127);
        e.topLine=std::clamp(e.topLine,0,5);e.approach=std::clamp(e.approach,0,2);e.movement=std::clamp(e.movement,0,2);e.strumDirection=std::clamp(e.strumDirection,0,2);e.evolveBars=std::clamp(e.evolveBars,0,32);e.humanizeStyle=std::clamp(e.humanizeStyle,0,3);e.bassFeel=std::clamp(e.bassFeel,0,2);
        e.pumpRate=std::clamp(e.pumpRate,0,3);e.pumpSource=std::clamp(e.pumpSource,0,1);
        for(auto& v:e.inversions)v=std::clamp(v,-3,3);
        for(auto& v:e.velocityOrder)v=std::clamp(v,0,3);
        for(auto* row:{&e.userRight,&e.userLeft})for(auto& v:*row)if(std::string(".xXg>=ud").find(v)==std::string::npos)v='.';
        for(auto* row:{&e.userVelRight,&e.userVelLeft})for(auto& v:*row)v=std::min((unsigned char)127,v);
        for(auto& v:e.segments)v=std::clamp(v,0,3);
        for(int lane=0;lane<12;++lane){auto i=(size_t)lane;e.laneVolume[i]=finite(e.laneVolume[i],1,0,2);e.laneLevel[i]=finite(e.laneLevel[i],1,0,2);e.laneSwing[i]=finite(e.laneSwing[i],1,0,1.5);e.laneShift[i]=finite(e.laneShift[i],0,-100,100);e.laneOctave[i]=std::clamp(e.laneOctave[i],-2,2);}
        for(size_t k=0;k<t.clips.size();++k){auto& c=t.clips[k];c.stringsStyleAtGeneration=std::clamp(c.stringsStyleAtGeneration,-1,10);if(i==2&&c.stringsStyleAtGeneration<0)c.stringsStyleAtGeneration=settings.stringsMode;c.role=std::clamp(c.role,-1,5);if(t.freeTimeline){c.position=finite(c.position,0,0,131072);if(c.role<0)c.role=(int)sections[(size_t)sectionAtBeat(c.position)].type;c.span=finite(c.span,4,1./960.,maxClipBeats);}c.span=finite(c.span,0,0,maxClipBeats);if(c.span>0)c.span=std::max(t.freeTimeline?1./960.:.25,c.span);c.loopLength=finite(c.loopLength,0,0,maxClipBeats);if(c.loopLength>0)c.loopLength=std::max(.25,c.loopLength);
            c.loopPhase=c.loopLength>0?std::fmod(finite(c.loopPhase,0,0,maxClipBeats),c.loopLength):0;
            c.clipFadeIn=finite(c.clipFadeIn,0,0,30);c.clipFadeOut=finite(c.clipFadeOut,0,0,30);for(auto& lane:c.expression)lane.normalise(clipLength((int)(&t-tracks.data()),(int)(&c-t.clips.data())),1);
            c.audioOffset=finite(c.audioOffset,-1,-1,maxAudioRegionSeconds);c.audioDuration=finite(c.audioDuration,0,0,maxAudioRegionSeconds);
            if(c.audioOffset<0||c.audioDuration<=0){c.audioOffset=-1;c.audioDuration=0;}
            for(size_t f=0;f<3;++f)c.feel[f]=finite(c.feel[f],-1,-1,f==1?1.5:1.);
            {std::string cleaned;cleaned.reserve(c.name.size());for(unsigned char ch:c.name)if(ch>=32)cleaned.push_back((char)ch);while(!cleaned.empty()&&cleaned.front()==' ')cleaned.erase(cleaned.begin());while(!cleaned.empty()&&cleaned.back()==' ')cleaned.pop_back();if(cleaned.size()>128)cleaned.resize(128);c.name=std::move(cleaned);}
            if(isDrumTrack((int)i))for(auto* notes:{&c.notes,&c.loopSource})for(auto& n:*notes){if(t.instrument!="sample"){const int base=e.midiNote>=0?e.midiNote:fgd::defaultNote((int)i-4);n.pitch=(int)i-4==(int)fgd::Lane::conga&&std::abs(n.pitch-base)<=3?n.pitch:base;}n.lane=(int)i-4;}   /* the congas keep their three drums (base, one above, two below) */
            tidyNotes(c,clipLength((int)i,(int)k));if(c.loopLength>0){Clip source;source.notes=std::move(c.loopSource);tidyNotes(source,c.loopLength);c.loopSource=std::move(source.notes);}else c.loopSource.clear();}
        if(t.freeTimeline)std::stable_sort(t.clips.begin(),t.clips.end(),[](const Clip& a,const Clip& b){return a.position<b.position;});
    }
    for(auto& section:sections){auto& h=section.harmony;h.key=std::clamp(h.key,-1,11);h.scale=std::clamp(h.scale,-1,12);h.chordCount=std::clamp(h.chordCount,1,8);h.chordSteps=std::clamp(h.chordSteps,8,64);if(h.chordSteps!=8&&h.chordSteps!=16&&h.chordSteps!=32&&h.chordSteps!=64)h.chordSteps=16;for(auto& d:h.degrees)d=std::clamp(d,0,6);for(auto& f:h.freeChords)f=std::clamp(f,-1,35);}for(auto& t:tracks)t.eq.normalise();
    for(auto& bus:buses){bus.normalise();if(bus.sidechainSource>=(int)tracks.size())bus.sidechainSource=4;}
    for(auto* rack:{&masterEffects,&returnEffects[0],&returnEffects[1]}){
        if(rack->parameters.size()>(size_t)maxParameterLanes)rack->parameters.resize(maxParameterLanes);
        for(auto& lane:rack->parameters){lane.generatedTone=false;lane.curve.normalise(songLength,1.);}
    }
    masterGain=finite(masterGain,.8,0,2); masterAutomation.normalise(songLength);tempoAutomation.normalise(songLength,1.); loopStart=finite(loopStart,0,0,songLength); loopEnd=finite(loopEnd,songLength,loopStart,songLength);
    if(loopEnd-loopStart<1./960.)loop=false;
}
bool Project::deleteMidiTrack(int track) {
    if(!isManualTrack(track)||track>=(int)tracks.size())return false;
    for(int b=0;b<2;++b){auto& src=buses[(size_t)b].sidechainSource;if(src==track)src=4;else if(src>track)--src;}
    tracks.erase(tracks.begin()+track);normalise();return true;
}
int Project::addMidiTrack() {
    normalise();if(tracks.size()>=maxTracks)return -1;
    Track t;t.kind=(int)tracks.size();int number=t.kind-trackCount+1;
    do{t.name="MIDI "+std::to_string(number++);}while(std::any_of(tracks.begin(),tracks.end(),[&](const Track& existing){return existing.name==t.name;}));
    t.freeTimeline=true;t.gain=.6;
    Clip c;c.position=0;c.span=sections.front().bars*4.;c.role=(int)sections.front().type;
    t.clips.push_back(c);tracks.push_back(std::move(t));normalise();return (int)tracks.size()-1;
}
bool Project::loopMatches(double from,double to) const {
    const double a=std::clamp(std::min(from,to),0.,length()),b=std::clamp(std::max(from,to),0.,length());
    return std::abs(loopStart-a)<1e-6&&std::abs(loopEnd-b)<1e-6;
}
void Project::setLoopRegion(double from,double to) {
    loopStart=std::clamp(std::min(from,to),0.,length());loopEnd=std::clamp(std::max(from,to),loopStart,length());
    loop=hasLoopRegion();if(!loop)loopStart=loopEnd=0;
}
bool Project::toggleLoopRegion(double from,double to) {
    if(loop&&loopMatches(from,to)){clearLoop();return false;}
    setLoopRegion(from,to);return loop;
}
bool Project::toggleLoop() {
    if(!hasLoopRegion()){loopStart=0;loopEnd=length();}
    loop=!loop&&hasLoopRegion();return loop;
}
void Project::clearLoop() {loop=false;loopStart=loopEnd=0;}
std::vector<std::pair<VolumeAutomation*,double>> Project::envelopes(){
    std::vector<std::pair<VolumeAutomation*,double>> all{{&masterAutomation,2.},{&tempoAutomation,1.}};
    for(auto& t:tracks){all.push_back({&t.volume,2.});all.push_back({&t.panAutomation,1.});for(auto& lane:t.parameters)all.push_back({&lane.curve,1.});}
    for(auto* rack:{&masterEffects,&returnEffects[0],&returnEffects[1]})for(auto& lane:rack->parameters)all.push_back({&lane.curve,1.});
    return all;
}
bool Project::withinNoteBudget()const{size_t count=0;for(const auto& t:tracks)for(const auto& c:t.clips){count+=c.notes.size()+c.loopSource.size();if(count>2000000)return false;}return true;}
bool Project::insertSection(int index,SongSection section,int copyFrom) {
    if(sections.size()>=64) return false;
    size_t budget=0;for(const auto& t:tracks){for(const auto& c:t.clips)budget+=c.notes.size()+c.loopSource.size();if(!t.freeTimeline&&copyFrom>=0&&copyFrom<(int)t.clips.size()){const auto& c=t.clips[(size_t)copyFrom];budget+=c.notes.size()+c.loopSource.size();}if(budget>2000000)return false;}
    index=std::clamp(index,0,(int)sections.size());
    const bool wholeSong=loopStart==0&&loopEnd==length();
    std::vector<Clip> copies;
    for(auto& t:tracks) copies.push_back(copyFrom>=0&&copyFrom<(int)t.clips.size()?t.clips[(size_t)copyFrom]:Clip{});
    const double start=sectionStart(index),duration=std::clamp(section.bars,1,128)*4.;
    if(!splitFreeAt(start))return false;shiftFreeFrom(start,duration);
    for(auto [envelope,ceiling]:envelopes()){auto& points=envelope->points;auto original=points;for(auto& point:points)if(point.beat>=start)point.beat+=duration;
        if(copyFrom>=0&&copyFrom<(int)sections.size()){const double from=sectionStart(copyFrom),end=sectionStart(copyFrom+1);for(auto point:original)if(point.beat>=from&&point.beat<end&&point.beat-from<duration){point.beat=start+point.beat-from;points.push_back(point);}}
    }
    if(loopStart>=start)loopStart+=duration;
    if(loopEnd>start)loopEnd+=duration;
    sections.insert(sections.begin()+index,std::move(section));
    for(size_t i=0;i<tracks.size();++i) if(!tracks[i].freeTimeline)tracks[i].clips.insert(tracks[i].clips.begin()+index,copies[i]);
    if(wholeSong){loopStart=0;loopEnd=length();}
    normalise();return true;
}
void Project::removeSection(int index) {
    if(sections.size()<2||index<0||index>=(int)sections.size()) return;
    const double start=sectionStart(index),end=sectionStart(index+1);
    for(auto [envelope,ceiling]:envelopes()){auto& points=envelope->points;points.erase(std::remove_if(points.begin(),points.end(),[&](const VolumePoint& p){return p.beat>=start&&p.beat<end;}),points.end());for(auto& point:points)if(point.beat>=end)point.beat-=end-start;}
    auto shift=[&](double b){return b<=start?b:b>=end?b-(end-start):start;};
    loopStart=shift(loopStart);loopEnd=shift(loopEnd);
    sections.erase(sections.begin()+index); for(auto& t:tracks)if(!t.freeTimeline)t.clips.erase(t.clips.begin()+index); normalise();
}
void Project::moveSection(int from,int to) {
    if(from<0||to<0||from>=(int)sections.size()||to>=(int)sections.size()||from==to) return;
    const bool wholeSong=loopStart==0&&loopEnd==length();
    const double oldStart=sectionStart(from),oldEnd=sectionStart(from+1),destination=from<to?sectionStart(to+1)-(oldEnd-oldStart):sectionStart(to);
    for(auto [envelope,ceiling]:envelopes()){for(auto& point:envelope->points){if(point.beat>=oldStart&&point.beat<oldEnd)point.beat+=destination-oldStart;else if(from<to&&point.beat>=oldEnd&&point.beat<destination+oldEnd-oldStart)point.beat-=oldEnd-oldStart;else if(from>to&&point.beat>=destination&&point.beat<oldStart)point.beat+=oldEnd-oldStart;}envelope->normalise(length(),ceiling);}
    auto moveMarker=[&](double beat,bool ending){
        const double probe=ending?std::nextafter(beat,-INFINITY):beat;
        if(probe>=oldStart&&probe<oldEnd)return beat+destination-oldStart;
        if(from<to&&probe>=oldEnd&&probe<destination+oldEnd-oldStart)return beat-(oldEnd-oldStart);
        if(from>to&&probe>=destination&&probe<oldStart)return beat+oldEnd-oldStart;
        return beat;
    };
    loopStart=moveMarker(loopStart,false);loopEnd=moveMarker(loopEnd,true);
    auto s=sections[(size_t)from]; sections.erase(sections.begin()+from); sections.insert(sections.begin()+to,s);
    for(auto& t:tracks) {if(t.freeTimeline)continue;auto c=std::move(t.clips[(size_t)from]); t.clips.erase(t.clips.begin()+from); t.clips.insert(t.clips.begin()+to,std::move(c));}
    if(wholeSong){loopStart=0;loopEnd=length();}
    normalise();
}
void Project::resizeSection(int index,int bars,bool shiftAfter){
    if(index<0||index>=(int)sections.size())return;
    bars=std::clamp(bars,1,128);const double start=sectionStart(index),end=sectionStart(index+1);
    const double duration=bars*4.,delta=duration-(end-start);
    // Guide edits only move what follows the section; proportional scaling belongs
    // to resizeSectionLoop, where the aligned loop is actually re-timed.
    auto map=[&](double beat){if(shiftAfter)return beat>=end?beat+delta:beat;return beat>=end?beat+delta:beat>start?start+(beat-start)*duration/(end-start):beat;};
    for(auto [envelope,ceiling]:envelopes())for(auto& point:envelope->points)point.beat=map(point.beat);
    loopStart=map(loopStart);loopEnd=map(loopEnd);sections[(size_t)index].bars=bars;normalise();
}
bool transferClip(Project& p,int track,int from,int to,bool copy){
    if(track<0||track>=(int)p.tracks.size()||from<0||to<0||from>=(int)p.sections.size()||to>=(int)p.sections.size()||from==to)return false;
    auto& clips=p.tracks[(size_t)track].clips;
    if(from>=(int)clips.size()||to>=(int)clips.size())return false;
    if(copy)clips[(size_t)to]=clips[(size_t)from];else std::swap(clips[(size_t)from],clips[(size_t)to]);
    tidyNotes(clips[(size_t)to],p.clipLength(track,to));
    if(!copy)tidyNotes(clips[(size_t)from],p.clipLength(track,from));
    return true;
}
// The harmonic rhythm of a genre: Latin and Afro change chords twice a bar, Deep and Chill every two bars, the others every bar.
static int genreChordSteps(int genre){return genre==latinHouseGenre||genre==afroHouseGenre?8:genre==int(Genre::deepHouse)||genre==int(Genre::chill)?32:16;}
void chooseProgression(Settings& s,int preset) {
    const auto& all=sgk::progressionPresets(); const auto& pr=all[(size_t)std::clamp(preset,0,(int)all.size()-1)];
    s.manualChords.fill(false);s.freeChords.fill(-1);
    s.scale=pr.scale; auto slots=sgk::presetSlots(pr,s.extension);
    s.chordCount=std::clamp((int)slots.size(),1,8);
    for(int i=0;i<s.chordCount;++i) {s.degrees[(size_t)i]=std::max(0,slots[(size_t)i].degree);s.freeChords[(size_t)i]=slots[(size_t)i].freeCode;}
}
void chooseProgression(Project& p,int preset) {chooseProgression(p.settings,preset);}
namespace { static const std::vector<int>& genreProgressions(int genre); }   // defined with the song harmony below
static void drawHarmony(Settings& s,std::uint32_t seed) {
    if(isElectronicGenre(s.genre)){
        const auto before=s;const int count=std::clamp(before.chordCount,1,8);applyElectronicHarmony(s,seed);
        // Explicitly authored chromatic chords keep their slots and progression length.
        if(std::any_of(before.manualChords.begin(),before.manualChords.begin()+count,[](bool manual){return manual;})){
            s.chordCount=count;
            for(int i=0;i<count;++i)if(before.manualChords[(size_t)i]){s.freeChords[(size_t)i]=before.freeChords[(size_t)i];s.degrees[(size_t)i]=before.degrees[(size_t)i];s.manualChords[(size_t)i]=true;}
        }
        return;
    }
    // Keep the progression length and explicit manual chords; reroll automatic
    // slots from the genre vocabulary, including generated chromatic chords.
    const int count=std::clamp(s.chordCount,1,8);
    const auto& all=sgk::progressionPresets();
    std::vector<int> candidates,exact,complete;
    for(int i=0;i<(int)all.size();++i)if(all[(size_t)i].scale==s.scale){
        candidates.push_back(i);const auto size=(int)sgk::presetSlots(all[(size_t)i],s.extension).size();
        if(size==count)exact.push_back(i);
        if(size>0&&count%size==0)complete.push_back(i);
    }
    // Preserve a written phrase and its cadence. Cutting an arbitrary rotated
    // window out of a longer progression used to leave half a harmonic sentence.
    // With few exact matches, shorter phrases that repeat whole inside the length join them.
    if(exact.size()>=8)candidates=std::move(exact);
    else if(!complete.empty())candidates=std::move(complete);
    else if(!exact.empty())candidates=std::move(exact);
    // Latin House draws from its own phrases (montuno turnarounds, ii-V, the Andalusian cadence).
    // One of its phrases, in the song's key, starting on any of its chords (a montuno turns around well).
    if(s.genre==latinHouseGenre&&std::none_of(s.manualChords.begin(),s.manualChords.begin()+count,[](bool m){return m;})){
        const auto& latin=genreProgressions(latinHouseGenre);std::vector<int> same;for(int id:latin){Settings probe=s;chooseProgression(probe,id);if(probe.scale==s.scale)same.push_back(id);}   // the song's mode stays
        if(!same.empty()){const int key=s.key;chooseProgression(s,same[(size_t)(mix(seed^0x6a09e667U)%same.size())]);s.key=key;
        const int n=std::clamp(s.chordCount,1,8),rot=n>1?(int)(mix(seed^0xbb67ae85U)%(unsigned)n):0;
        if(rot){std::rotate(s.degrees.begin(),s.degrees.begin()+rot,s.degrees.begin()+n);std::rotate(s.freeChords.begin(),s.freeChords.begin()+rot,s.freeChords.begin()+n);}
        return;}}
    // Afro House stays hypnotic: its own written vamps, or a two-chord vamp repeated over the
    // length; never a diminished or half-diminished degree (audit M7, Afro only).
    if(s.genre==afroHouseGenre){
        static const std::vector<int> afroPresets=[]{std::vector<int> v;for(const char* n:afroPresetNames())v.push_back(progressionPresetNamed(n));return v;}();
        std::vector<int> own;for(int i:candidates)if(std::find(afroPresets.begin(),afroPresets.end(),i)!=afroPresets.end())own.push_back(i);
        if(!own.empty()&&mix(seed^0x2545f491U)%10<6){candidates=std::move(own);}
        else{
            auto diminished=[&](int d){const auto c=sgk::buildChord(s.key,s.scale,d,sgk::Extension::triad);return c.third==3&&c.fifth==6;};
            static constexpr int vamps[][2]{{0,3},{0,6},{0,4},{0,2},{3,0},{6,0},{4,0},{2,0},{3,4},{3,6},{2,6},{2,3},{6,3},{4,3},{6,2},{0,5},{5,6},{5,0},{5,4},{5,3},{3,5},{2,5},{0,1},{1,4},{1,0},{3,1}};
            std::vector<int> usable;for(int i=0;i<(int)std::size(vamps);++i)if(!diminished(vamps[i][0])&&!diminished(vamps[i][1]))usable.push_back(i);
            if(!usable.empty()){const auto& pair=vamps[usable[(size_t)(mix(seed^0x3c6ef372U)%usable.size())]];
                for(int i=0;i<count;++i)if(!s.manualChords[(size_t)i]){s.degrees[(size_t)i]=pair[i%2];s.freeChords[(size_t)i]=-1;}
                return;}
        }
    }
    // Techno and Electro never take the generic random walk: when their own written progressions do not fit (another
    // length, another mode), they draw from their own vamps: Techno hypnotic one- and two-chord vamps on the tonic,
    // Electro four-chord minor turns. Never a diminished degree.
    if(isElectronicGenre(s.genre)){
        const auto& vocabulary=genreProgressions(s.genre);
        const bool own=std::any_of(candidates.begin(),candidates.end(),[&](int id){return std::find(vocabulary.begin(),vocabulary.end(),id)!=vocabulary.end();});
        if(!own){auto diminished=[&](int d){const auto c=sgk::buildChord(s.key,s.scale,d,sgk::Extension::triad);return c.third==3&&c.fifth==6;};
            static constexpr int techno[][4]{{0,0,0,0},{0,6,0,6},{0,5,0,5},{0,1,0,1},{0,3,0,3},{0,0,5,5},{0,0,6,6},{0,4,0,4}};
            static constexpr int electro[][4]{{0,5,2,6},{0,6,5,6},{0,3,4,0},{5,3,0,4},{0,4,5,3},{0,2,5,6},{0,5,3,4},{5,6,0,0}};
            const auto& rows=s.genre==technoGenre?techno:electro;std::vector<int> usable;
            for(int i=0;i<8;++i)if(std::none_of(rows[i],rows[i]+4,diminished))usable.push_back(i);
            if(!usable.empty()){const auto& row=rows[usable[(size_t)(mix(seed^0x510e527fU)%usable.size())]];
                for(int i=0;i<count;++i)if(!s.manualChords[(size_t)i]){s.degrees[(size_t)i]=row[i%4];s.freeChords[(size_t)i]=-1;}
                return;}}
    }
    // A scale with only a handful of written progressions of this length would repeat
    // itself after a few rolls: share the draw with the genre's progression generator.
    const auto& vocabulary=genreProgressions(s.genre);
    std::vector<int> matching;
    for(int id:candidates)if(std::find(vocabulary.begin(),vocabulary.end(),id)!=vocabulary.end())matching.push_back(id);
    const bool idiomatic=!matching.empty() && s.genre!=afroHouseGenre;
    if(idiomatic){
        // Keep complete borrowed cadences and compatible rotations in small pools.
        for(int id:candidates){
            const auto slots=sgk::presetSlots(all[id],s.extension);
            const bool colour=std::any_of(slots.begin(),slots.end(),[](const auto& x){return x.freeCode>=0;});
            if(std::find(matching.begin(),matching.end(),id)!=matching.end())continue;   // once each: a progression counted twice weighed double
            if(colour || (matching.size()<16 && !slots.empty() &&
                std::any_of(vocabulary.begin(),vocabulary.end(),[&](int other){
                    const auto v=sgk::presetSlots(all[other],s.extension);
                    return !v.empty() && v.front().degree==slots.front().degree;
                })))matching.push_back(id);
        }
        candidates=std::move(matching);
    }
    const size_t pool=std::max<size_t>(candidates.size()*2,32);
    if(candidates.empty()||(count==2 && idiomatic && candidates.size()<12 && mix(seed+883u)%4!=0)||(!idiomatic && s.genre!=afroHouseGenre&&s.genre!=latinHouseGenre&&mix(seed^0x51ed270bU)%pool>=candidates.size())){
        auto degrees=sgk::randomProgression(seed,count,s.scale,engineGenre(s.genre));
        // Two-chord vamps (Deep, Jackin', Afro) leave the walk only one move, so it kept
        // returning the same dozen pairs. Dorian and Aeolian draw from the full set of
        // idiomatic house vamps instead; each mode skips its own diminished degree.
        if(count==2&&(s.scale==1||s.scale==2)){
            static constexpr int vamps[][2]{{0,3},{0,6},{0,4},{0,2},{3,0},{6,0},{4,0},{2,0},{3,4},{3,6},{2,6},{2,3},{6,3},{4,3},{6,2},{0,5},{5,6},{5,0},{5,4},{5,3},{3,5},{2,5},{0,1},{1,4},{1,0},{3,1}};
            const int avoid=s.scale==1?5:1;std::vector<int> usable;
            for(int i=0;i<(int)std::size(vamps);++i)if(vamps[i][0]!=avoid&&vamps[i][1]!=avoid)usable.push_back(i);
            const auto& pair=vamps[usable[(size_t)(mix(seed^0x3c6ef372U)%usable.size())]];degrees[0]=pair[0];degrees[1]=pair[1];
        }
        for(int i=0;i<count;++i)if(!s.manualChords[(size_t)i]){s.degrees[(size_t)i]=degrees[(size_t)i];s.freeChords[(size_t)i]=-1;}
        return;
    }
    const int preset=candidates[(size_t)(mix(seed)%candidates.size())];
    const auto slots=sgk::presetSlots(all[(size_t)preset],s.extension);
    if(slots.empty())return;
    for(int i=0;i<count;++i){
        if(s.manualChords[(size_t)i])continue;
        const auto& slot=slots[(size_t)(i%(int)slots.size())];
        s.degrees[(size_t)i]=std::max(0,slot.degree);s.freeChords[(size_t)i]=slot.freeCode;
    }
}
void randomiseHarmony(Settings& s,std::uint32_t seed) {
    const auto before=s;
    for(unsigned attempt=0;attempt<32;++attempt){
        s=before;drawHarmony(s,attempt?mix(seed+attempt*0x9e3779b9U):seed);
        if(!sameHarmony(s,before))return;
    }
}
void randomiseHarmony(Project& p,std::uint32_t seed) {randomiseHarmony(p.settings,seed);}
namespace { void renameFactorySections(Project&); }
void applyGenre(Project& p,int genre) {
    p.settings.freeTempo=false;
    p.normalise();
    p.settings.genre=normaliseGenre(genre);
    static const std::vector<int> presets=[]{std::vector<int> v;for(const char* n:genrePresetNames())v.push_back(std::max(0,progressionPresetNamed(n)));return v;}();
    const auto& profile=genreProfile(p.settings.genre);
    const int feelOffset=(int)std::lround((finite(p.settings.density,.55,0,1)-.55)*4);
    const int takeOffset=(int)(mix(p.settings.seed+(std::uint32_t)p.settings.genre)%3)-1;
    p.settings.bpm=std::clamp(profile.preferredBpm+feelOffset+takeOffset,profile.minBpm,profile.maxBpm);
    p.settings.swing=fgd::genreSwing(engineRow(p.settings.genre));   // Techno and Electro their own rows (near straight), not Dance Stabs'
    p.settings.density=genreSound(p.settings.genre).density;
    p.settings.humanize=p.settings.genre==(int)Genre::neoSoul?.32:p.settings.genre==(int)Genre::chill?.28:.18;
    // A named factory groove from the previous genre must not override the new
    // style. Preserve explicitly authored user patterns and all other controls.
    for(size_t ti=0;ti<p.tracks.size();++ti){
        if(!p.tracks[ti].locked)for(auto& clip:p.tracks[ti].clips)if(!clip.locked)clip.feel={-1,-1,-1};
        auto& pattern=p.tracks[ti].engine.pattern;
        const int factoryCount=ti<3?(int)sgk::groovePatterns().size():ti==3?(int)fgg::guitarPatterns().size():ti==leadTrack?(int)fgl::leadPatterns().size():(int)fgd::drumPatterns().size();
        if(pattern>=0&&pattern<factoryCount)pattern=-1;
    }
    chooseProgression(p,presets[(size_t)normaliseGenre(p.settings.genre)]);   // every genre its own row: Techno, Electro and Latin no longer start on Dance Stabs' or Afro's
    // every genre sets its own harmonic rhythm (Deep and Chill two-bar chords, Afro and Latin half bars, a bar elsewhere):
    // a new project starts on it and another genre's never leaks in
    if(!isElectronicGenre(p.settings.genre))p.settings.chordSteps=genreChordSteps(p.settings.genre);
    for(auto& section:p.sections){auto& h=section.harmony;if(h.enabled&&h.automatic){h.enabled=false;h.automatic=false;}}   // the old style's section chords (its harmonic rhythm included) go with it; the user's own stay
    // Match each style to an actual named bass line in the original library.
    static const std::vector<int> bassLines=[]{std::vector<int> v;for(const char* n:genreBassLineNames())v.push_back(std::max(0,bassLineNamed(n)));return v;}();
    p.settings.bassMode=sgk::bassModeForLine(bassLines[(size_t)normaliseGenre(p.settings.genre)]);
    // Latin shares the Afro rows of these tables: a new Latin project starts on a Latin progression and on a
    // bass line the tumbao is written over (before, only a seeded GENERATE reached the Latin tables).
    if(p.settings.genre==latinHouseGenre){int first=3;for(int id:genreProgressions(latinHouseGenre)){const auto& all=sgk::progressionPresets();if(id<(int)all.size()&&sgk::presetSlots(all[(size_t)id],p.settings.extension).size()==4){first=id;break;}}
        chooseProgression(p,first);p.settings.bassMode=sgk::bassModeForLine(8);}   // a four-chord Latin phrase, not the two-chord ii-V
    applyGenreSound(p);
    // ARTICULATION: the piano of the sung styles plays with the sustain pedal (lifted on each chord change) and a longer
    // touch, the bass leans legato; the dance styles keep their short, dry stabs
    {const auto g=(Genre)p.settings.genre;const bool sung=g==Genre::soulful||g==Genre::gospel||g==Genre::deepHouse||g==Genre::neoSoul;
     if(!p.tracks.empty()&&!p.tracks[0].locked){p.tracks[0].engine.pedalCC=sung;p.tracks[0].engine.gate=sung&&g!=Genre::neoSoul?.8:g==Genre::chill?.75:.55;/* (Neo Soul: the pedal sustains its short touch) */}
     if(p.tracks.size()>1&&!p.tracks[1].locked)p.tracks[1].engine.gate=(sung&&g!=Genre::neoSoul)||g==Genre::chill?.75:.55;}
    if(isElectronicGenre(p.settings.genre)){
        applyElectronicHarmony(p.settings,p.settings.seed);applyElectronicFeel(p.settings);
        if(p.settings.genre==electroHouseGenre&&!p.tracks[0].locked)p.tracks[0].engine.pump=.3;
        auto& lead=p.tracks[(size_t)leadTrack];if(!lead.locked){lead.engine.density=p.settings.genre==technoGenre?.36:.62;lead.engine.gate=.45;if(lead.instrument=="internal"){lead.sound=p.settings.genre==technoGenre?3:2;lead.gain=p.settings.genre==technoGenre?.18:.24;lead.engine.tone=p.settings.genre==technoGenre?.5:.78;}}
        auto& bass=p.tracks[1];if(!bass.locked){bass.engine.gate=.65;bass.engine.humanize=.3;bass.engine.pump=.3;}
    }
    addElectronicToneAutomation(p);   /* every genre, as generate() does (Techno starts its filter darker) */
    renameFactorySections(p);
}
namespace {
// `former`: the forms as they were drawn before the hook was given its return, still recognised as the genre's own in a saved project.
std::vector<SongSection> genreForm(int genre,int variant=0,bool former=false) {
    static const std::vector<SongSection> forms[]{
        {{Section::intro,32,"Intro"},{Section::main,32,"Piano theme"},{Section::breakdown,16,"Piano break"},{Section::buildup,8,"Lift"},{Section::drop,32,"Piano drop"},{Section::main,16,"Reprise"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"Soulful verse"},{Section::main,16,"Answer"},{Section::breakdown,16,"Soul break"},{Section::buildup,8,"Lift"},{Section::drop,32,"Soulful chorus"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"Deep groove"},{Section::breakdown,16,"Atmosphere"},{Section::main,32,"Evolution"},{Section::drop,32,"Deep return"},{Section::outro,32,"Outro"}},
        {{Section::intro,16,"Intro"},{Section::main,32,"Gospel verse"},{Section::drop,16,"Response"},{Section::breakdown,16,"Gospel break"},{Section::buildup,8,"Choir lift"},{Section::drop,32,"Final response"},{Section::outro,16,"Outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"Jackin groove"},{Section::breakdown,8,"Quick break"},{Section::drop,32,"Jackin drop"},{Section::main,16,"Drum workout"},{Section::buildup,8,"Lift"},{Section::drop,32,"Final jack"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"Piano jack"},{Section::breakdown,8,"Piano cut"},{Section::buildup,8,"Build"},{Section::drop,32,"Piano drop"},{Section::main,16,"Variation"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"UK shuffle"},{Section::breakdown,16,"Bass break"},{Section::buildup,8,"Reload"},{Section::drop,32,"Garage drop"},{Section::breakdown,8,"Cut"},{Section::drop,32,"Second drop"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Percussion intro"},{Section::main,32,"Afro groove"},{Section::main,16,"Call and response"},{Section::breakdown,16,"Percussion break"},{Section::buildup,8,"Rise"},{Section::drop,32,"Tribal return"},{Section::outro,32,"Percussion outro"}},
        {{Section::intro,32,"Disco intro"},{Section::main,32,"Funk verse"},{Section::drop,16,"Disco chorus"},{Section::breakdown,16,"Strings break"},{Section::main,32,"Funk reprise"},{Section::drop,16,"Final chorus"},{Section::outro,32,"Disco outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"90s theme"},{Section::breakdown,16,"Piano breakdown"},{Section::buildup,16,"Rave build"},{Section::drop,32,"Anthem drop"},{Section::outro,32,"Outro"}},
        {{Section::intro,16,"Broken intro"},{Section::main,24,"Neo soul verse"},{Section::drop,16,"Chorus"},{Section::breakdown,8,"Bridge"},{Section::main,24,"Second verse"},{Section::drop,16,"Final chorus"},{Section::outro,16,"Broken outro"}},
        {{Section::intro,16,"Chill intro"},{Section::main,24,"First landscape"},{Section::breakdown,16,"Space"},{Section::main,24,"Second landscape"},{Section::drop,16,"Warm return"},{Section::outro,16,"Chill outro"}},
        {{Section::intro,32,"Intro"},{Section::main,32,"Stab theme"},{Section::breakdown,16,"Breakdown"},{Section::buildup,16,"Tension"},{Section::drop,32,"Stab drop"},{Section::main,16,"Reprise"},{Section::outro,32,"Outro"}},
        {{Section::intro,32,"Drum intro"},{Section::main,32,"Hypnotic groove"},{Section::breakdown,16,"Atmosphere"},{Section::buildup,16,"Pressure build"},{Section::drop,32,"Techno drop"},{Section::main,32,"Evolution"},{Section::outro,32,"Drum outro"}},
        {{Section::intro,32,"Drum intro"},{Section::main,16,"Electro hook"},{Section::breakdown,16,"Filter break"},{Section::buildup,16,"Pressure build"},{Section::drop,32,"Electro drop"},{Section::breakdown,8,"Filter break"},{Section::buildup,8,"Pressure build"},{Section::drop,32,"Final drop"},{Section::outro,32,"Drum outro"}},
        {{Section::intro,16,"Percussion intro"},{Section::main,32,"Latin groove"},{Section::drop,16,"Montuno"},{Section::breakdown,16,"Timbales break"},{Section::buildup,8,"Rise"},{Section::drop,32,"Fiesta"},{Section::outro,16,"Percussion outro"}}
    };

    static_assert(std::size(forms)==numGenres);
    auto form=forms[normaliseGenre(genre)];
    // Curated alternatives develop the same genre vocabulary into different
    // arcs. Mix-in/out remain the actual first and last sections.
    if(variant==1){
        auto at=form.end()-1;at=form.insert(at,{Section::breakdown,8,"Second break"});++at;
        if(genreProfile(genre).rollingBuild){at=form.insert(at,{Section::buildup,8,"Closing lift"});++at;}
        form.insert(at,{Section::drop,16,"Closing return"});
    }else if(variant==2){
        bool removed=false,seenMain=false;
        for(size_t i=1;i+1<form.size();++i)if(form[i].type==Section::main){if(seenMain){form.erase(form.begin()+(int)i);removed=true;break;}seenMain=true;}
        if(!removed){
            const auto first=std::find_if(form.begin(),form.end(),[](const SongSection& sec){return sec.type==Section::drop;});
            if(first!=form.end()&&std::count_if(form.begin(),form.end(),[](const SongSection& sec){return sec.type==Section::drop;})>(former?1:2)){
                auto from=first;
                if(from!=form.begin()&&(from-1)->type==Section::buildup){--from;if(from!=form.begin()&&(from-1)->type==Section::breakdown)--from;}
                form.erase(from,first+1);removed=true;
            }
        }
        const auto chorus=std::find_if(form.begin(),form.end(),[](const SongSection& sec){return sec.type==Section::drop;});
        if(!removed&&!former&&chorus!=form.end())form.insert(chorus+1,{Section::main,8,"Theme response"});   // the verse answers the first drop
        else if(!removed){const auto before=std::find_if(form.begin()+1,form.end(),[](const SongSection& sec){return sec.type==Section::breakdown;});form.insert(before,{Section::main,8,"Theme response"});}
    }else if(variant==3)form.insert(form.begin()+1,{Section::main,8,"Theme preview"});   // a short main: a drop right after the intro gave the climax away
    // THE HOOK COMES BACK: a form with one drop said the tune once and left (most Afro, Soulful and Chill songs, half of the Piano House and
    // Gospel ones). Every song has a second arc before the outro, the way its variant tells it: the verse returns and lifts into the
    // last drop, or a second break empties the floor first.
    if(!former&&std::count_if(form.begin(),form.end(),[](const SongSection& sec){return sec.type==Section::drop;})==1){
        const bool verse=variant!=2,sung=form[form.size()-2].type==Section::main;std::vector<SongSection> arc;
        for(auto& sec:form)if((sec.type==Section::main||sec.type==Section::drop)&&sec.bars>=32)sec.bars=24;   // two arcs in the time of one long one
        if(verse&&!sung)arc.push_back({Section::main,8,"Reprise"});
        if(!verse)arc.push_back({Section::breakdown,8,"Second break"});
        if(genreProfile(genre).rollingBuild)arc.push_back({Section::buildup,8,"Closing lift"});
        arc.push_back({Section::drop,24,"Closing return"});form.insert(form.end()-1,arc.begin(),arc.end());
    }
    // After the intro the track does not start at once: a short break (no kick, the harmony alone)
    // comes first, and the groove lands after it.
    // Genres built on a driving groove (Jackin', Piano Jack, UK Garage, Techno, Electro House) go straight in.
    const auto g=(Genre)normaliseGenre(genre);const bool driving=g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::ukGarage||g==Genre::techno||g==Genre::electroHouse;
    // Song genres (Gospel, Neo Soul, Chill) go from the intro into the verse: no DJ break before it.
    const bool song=g==Genre::gospel||g==Genre::neoSoul||g==Genre::chill;
    if(!driving&&!song&&form.size()>2&&form[0].type==Section::intro&&form[1].name!="Theme preview"&&form[1].type!=Section::breakdown&&form[1].type!=Section::buildup)form.insert(form.begin()+1,{Section::breakdown,8,"First break"});
    return form;
}
// A form nobody restructured: the factory section sequence of some genre.
bool factoryForm(const Project& p,int genre) {
    for(int kind=0;kind<8;++kind){const auto form=genreForm(genre,kind%4,kind>3);if(form.size()!=p.sections.size())continue;
        bool same=true;for(size_t i=0;i<form.size();++i)if(form[i].type!=p.sections[i].type||form[i].name!=p.sections[i].name){same=false;break;}
        if(same)return true;
    }
    // ...or that form as GENERATE SONG shaped it (naturalForm): a "Rise" build-up inserted before a drop or made
    // of an 8-bar breakdown, an opening breakdown become the "Groove" (with the main after it merged in)
    for(int kind=0;kind<8;++kind){const auto form=genreForm(genre,kind%4,kind>3);const auto& s=p.sections;size_t i=0,j=0;bool same=true;
        while(same&&i<s.size()){
            if(s[i].type==Section::buildup&&s[i].name=="Rise"&&!(j<form.size()&&form[j].type==Section::buildup&&form[j].name=="Rise")){if(j<form.size()&&form[j].type==Section::breakdown&&j+1<form.size()&&form[j+1].type==Section::drop)++j;++i;continue;}
            if(j>=form.size()){same=false;break;}
            if(s[i].type==Section::main&&s[i].name=="Groove"&&form[j].type==Section::breakdown){++i;++j;if(j<form.size()&&form[j].type==Section::main&&!(i<s.size()&&s[i].type==Section::main&&s[i].name==form[j].name))++j;continue;}
            if(form[j].type!=s[i].type||form[j].name!=s[i].name)same=false;++i;++j;}
        if(same&&j==form.size())return true;}
    return false;
}
// A section still named by some genre's factory form takes the new genre's name for its type (the k-th
// such section the k-th name): a form kept for a vocal or a hand-made harmony no longer reads "Jackin drop"
// in a Deep House song. Names the user typed, and the shared ones ("Intro", "Outro"...), stay.
void renameFactorySections(Project& p){
    if(std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});}))return;   // a lock keeps the form as it is
    static const std::vector<std::set<std::string>> names=[]{std::vector<std::set<std::string>> v((size_t)numGenres);
        for(int g=0;g<numGenres;++g)for(int variant=0;variant<4;++variant)for(const auto& s:genreForm(g,variant))v[(size_t)g].insert(s.name);return v;}();
    const int genre=normaliseGenre(p.settings.genre);const auto& own=names[(size_t)genre];
    std::map<int,std::vector<std::string>> byType;
    for(int variant=0;variant<4;++variant)for(const auto& s:genreForm(genre,variant)){auto& list=byType[(int)s.type];if(std::find(list.begin(),list.end(),s.name)==list.end())list.push_back(s.name);}
    std::map<int,size_t> used;
    for(auto& sec:p.sections){if(own.count(sec.name))continue;
        bool factory=false;for(const auto& set:names)factory=factory||set.count(sec.name)>0;if(!factory)continue;
        const auto it=byType.find((int)sec.type);if(it==byType.end()||it->second.empty())continue;
        sec.name=it->second[used[(int)sec.type]++%it->second.size()];}
}
int freshFormVariant(const Project& p,std::uint32_t seed){
    const int first=(int)(mix(seed+(unsigned)p.settings.genre*733U+307U)%4);
    for(int attempt=0;attempt<4;++attempt){const int variant=(first+attempt)%4;const auto next=genreForm(p.settings.genre,variant);
        bool same=next.size()==p.sections.size();for(size_t i=0;same&&i<next.size();++i)same=next[i].type==p.sections[i].type;
        if(!same)return variant;
    }return first;
}
}
// About half the sections that lead into a drop end with a short full-band stop: one beat or
// two. The choice belongs to the form, so it is drawn when the form is drawn.
static void anotherDoor(Project& p,std::uint32_t seed){
    // THE SAME DOOR TWICE IS NO SURPRISE: in Deep, Afro and Latin every drop of a song came after the same stop. Where several drops are reached through silence,
    // every other one is reached another way: by running straight in, the fill leading over the bar line, or (one song in three) by the fill first and one beat of
    // silence after it. Whether the last one stops or runs is the song's own.
    std::vector<int> doors;for(int i=0;i+1<(int)p.sections.size();++i)if(p.sections[(size_t)i+1].type==Section::drop&&p.sections[(size_t)i].type!=Section::drop&&p.sections[(size_t)i].type!=Section::intro)doors.push_back(i);
    if(doors.size()<2)return;const auto way=mix(seed^0x510e527fU);const int last=(int)doors.size()-1,runs=way%3?0:1;const bool fillThenStop=(way>>8)%3==0;
    for(int k=last;k>0;--k)if(p.sections[(size_t)doors[(size_t)k]].dropGap>0&&p.sections[(size_t)doors[(size_t)k-1]].dropGap>0){
        auto& a=p.sections[(size_t)doors[(size_t)k]];auto& b=p.sections[(size_t)doors[(size_t)k-1]];auto& moved=(last-k)%2==runs?a:b;auto& kept=(last-k)%2==runs?b:a;
        if(!fillThenStop)moved.dropGap=0;else if(moved.dropGap==kept.dropGap||moved.dropGap!=1){moved.dropGap=1;if(kept.dropGap==1)kept.dropGap=2;}}
}
static void chooseDropGaps(Project& p,std::uint32_t seed){
    for(size_t si=0;si<p.sections.size();++si){auto& s=p.sections[si];s.dropGap=0;
        if(si==1&&si+1<p.sections.size()&&s.type==Section::breakdown&&p.sections[0].type==Section::intro&&p.sections[si+1].type!=Section::drop){s.dropGap=(mix(seed^0x3c6ef372U)&1)?4:2;continue;}   // the first break stops, then the track starts
        if(si+1>=p.sections.size()||p.sections[si+1].type!=Section::drop||s.type==Section::drop||s.type==Section::intro||s.bars<2)continue;
        const auto r=mix(seed^(0x68e31da4U+(std::uint32_t)si*0x1b873593U));const bool build=s.type==Section::buildup;const int roll=(int)((r>>8)%100);
        // A build-up nearly always empties before the drop lands: half a bar, a whole bar, or (a long build) two bars
        // of nothing. Other sections stop less often and for less.
        if(build)s.dropGap=roll>=88?0:roll<62?2:1;   // one build in eight runs straight into the drop; the stop is a breath (a beat or two), the lead's pickup inside it
        else if(s.type==Section::main&&s.bars>=16)s.dropGap=roll<50?2:1;   // a verse that runs straight into a drop lifts and stops like a build
        else if((int)(r%100)<55)s.dropGap=roll<40?4:roll<80?2:1;}
    anotherDoor(p,seed);
}
static void arrangeSongVariant(Project& p,int variant) {
    p.normalise();
    // Each style has its own phrase lengths and dramatic arc.
    // Transitions belong to the musical form; the instrument engines shape intro/outro.
    // Mix-in/out development is part of these sections, never appended elsewhere.
    const int genre=normaliseGenre(p.settings.genre);
    auto sections=genreForm(genre,variant);
    // A phrase resolves both the harmonic cycle and the selected groove. Longer
    // evolving motifs need more room; dense material answers sooner. This changes
    // musical repeats, never stretches a form to an arbitrary clock duration.
    const auto& piano=p.tracks[0].engine;
    const auto& kit=p.tracks[4].engine;
    const auto& guitar=p.tracks[3].engine;
    int motif=std::max({piano.grooveBars,kit.grooveBars,guitar.grooveBars});
    double activity=piano.density>=0?piano.density:p.settings.density;
    // Resolve automatic, named and user grooves through the same original
    // pattern used for rendering, including custom step edits and groove length.
    const auto pattern=sgk::GrooveEngine::basePattern(pianoEngineSettings(p,0,p.settings.seed));
    motif=std::max(motif,(pattern.length()+15)/16);
    int hits=0;for(char c:pattern.rightHand)if(c!='.'&&c!='=')++hits;
    activity=.5*activity+.5*hits/std::max(1,pattern.length());
    if(kit.pattern>=0&&kit.pattern<(int)fgd::drumPatterns().size())
        motif=std::max(motif,(fgd::drumPatterns()[(size_t)kit.pattern].length()+15)/16);
    if(guitar.pattern>=0&&guitar.pattern<(int)fgg::guitarPatterns().size())
        motif=std::max(motif,(fgg::guitarPatterns()[(size_t)guitar.pattern].length()+15)/16);
    // Bass/strings and the individual drum stems can also carry a longer motif;
    // the form must not listen only to Piano, Guitar and Kick.
    int evolution=piano.evolveBars;
    for(size_t ti=0;ti<p.tracks.size();++ti){
        const auto& engine=p.tracks[ti].engine;
        motif=std::max(motif,engine.grooveBars);
        if(ti<3){
            evolution=std::max(evolution,engine.evolveBars);
            if(engine.pattern>=0&&engine.pattern<(int)sgk::groovePatterns().size())
                motif=std::max(motif,(sgk::groovePatterns()[(size_t)engine.pattern].length()+15)/16);
        }else if(ti==leadTrack&&engine.pattern>=0&&engine.pattern<(int)fgl::leadPatterns().size())
            motif=std::max(motif,(fgl::leadPatterns()[(size_t)engine.pattern].length()+15)/16);
        else if(isDrumTrack((int)ti)&&engine.pattern>=0&&engine.pattern<(int)fgd::drumPatterns().size())
            motif=std::max(motif,(fgd::drumPatterns()[(size_t)engine.pattern].length()+15)/16);
    }
    const int harmonicBars=std::max(1,(p.settings.chordCount*p.settings.chordSteps+15)/16);
    // A DJ phrase must remain a multiple of eight bars, even with five/seven
    // chords or a three-bar groove. The old fallback used harmonicBars alone
    // and produced e.g. 35-bar sections. Large common cycles continue across
    // section boundaries instead of turning every intro into a huge section.
    const int common=std::lcm(std::lcm(8,harmonicBars),motif);
    const int phrase=common<=64?common:8;
    const int development=(motif>=4?1:0)+(evolution>=16?1:0)+(activity<.35?1:0);
    const auto& profile=genreProfile(genre);
    for(auto& section:sections){
        if(section.type==Section::main||section.type==Section::drop){
            const int repeats=(section.bars+phrase-1)/phrase+development;
            section.bars=std::clamp(repeats*phrase,phrase,(128/phrase)*phrase);
        }else if(section.type==Section::intro||section.type==Section::outro){
            // Enough rhythmic runway, sized in phrases, not to a clock target.
            section.bars=profile.mixingBars==16&&motif>=4?32:profile.mixingBars;
        }
    }
    std::vector<SongSection> bounded;
    // The break after the intro is a different length from song to song: eight or sixteen bars.
    if(sections.size()>2&&sections[1].type==Section::breakdown&&sections[1].name=="First break"){static constexpr int lengths[]{8,16,8,16,8,8};sections[1].bars=lengths[mix(p.settings.seed^0x5bd1e995U^((std::uint32_t)variant*0x27d4eb2fU))%6];   /* whole 8-bar phrases: the DJ grid holds */}
    for(auto section:sections){int part=1;while(section.bars>128){bounded.push_back({section.type,128,section.name+" "+std::to_string(part++)});section.bars-=128;}if(part>1)section.name+=" "+std::to_string(part);bounded.push_back(std::move(section));}
    p.sections=std::move(bounded);for(auto& t:p.tracks)if(!isManualTrack(t.kind)){t.freeTimeline=false;t.clips.assign(p.sections.size(),{});}
    chooseDropGaps(p,p.settings.seed^((std::uint32_t)variant*0x9e3779b9U));
    p.normalise();p.loopStart=0;p.loopEnd=p.length();
}
void arrangeSong(Project& p){
    // Preserve the established factory default; explicit new seeds also vary form.
    const int variant=p.settings.seed==Settings{}.seed?0:(int)(mix(p.settings.seed+(unsigned)normaliseGenre(p.settings.genre)*733U+307U)%4);
    arrangeSongVariant(p,variant);
}
Project newProject(int genre) {
    Project p;
    // Balanced genre-specific guide levels leave summing headroom. Saved
    // projects keep their own master and mix; new songs use the curated balance.
    p.masterGain=.45;
    applyGenre(p,genre);arrangeSong(p);generate(p);p.settings.randomAutomation=true;
    randomiseAutomation(p,Scope::song,0,0,p.settings.seed?p.settings.seed:1u);   // a new song already moves
    return p;
}
std::vector<std::string> chordNames(const Settings& s) {
    auto settings=pianoSettings(s,s.seed); std::vector<std::string> out;
    for(int i=0;i<s.chordCount;++i) out.push_back(sgk::chordName(sgk::GrooveEngine::chordForSlot(settings,i),s.key,s.scale));
    return out;
}
static std::string recognizeChordPitchesContext(const std::vector<int>& midiNotes,int key,int scale,const std::string& preferred,bool sixths){
    unsigned pcs=0;int bass=128;for(int note:midiNotes)if(note>=0&&note<=127){pcs|=1U<<(note%12);bass=std::min(bass,note);}
    // Exact pitch-class sets, including octave doubles and inversions. Never
    // invent a missing root/third from a melody or an incomplete dyad.
    struct Shape{const char* suffix;int count;int tones[6];bool sixth=false;};
    static constexpr Shape shapes[]{
        {"maj7",4,{0,4,7,11}},{"7",4,{0,4,7,10}},{"m(maj7)",4,{0,3,7,11}},{"m7",4,{0,3,7,10}},
        {"m7b5",4,{0,3,6,10}},{"dim7",4,{0,3,6,9}},{"",3,{0,4,7}},{"m",3,{0,3,7}},
        {"dim",3,{0,3,6}},{"aug",3,{0,4,8}},{"sus2",3,{0,2,7}},{"sus4",3,{0,5,7}},
        {"add9",4,{0,2,4,7}},{"m(add9)",4,{0,2,3,7}},{"maj9",5,{0,2,4,7,11}},
        {"9",5,{0,2,4,7,10}},{"m9",5,{0,2,3,7,10}},{"m(maj9)",5,{0,2,3,7,11}},
        {"7sus4",4,{0,5,7,10}},{"maj7sus4",4,{0,5,7,11}},
        {"9sus4",5,{0,2,5,7,10}},{"maj9sus4",5,{0,2,5,7,11}},
        {"6/9",5,{0,2,4,7,9}},{"m6/9",5,{0,2,3,7,9}},
        {"7(b9)",5,{0,1,4,7,10}},{"7(#9)",5,{0,3,4,7,10}},
        {"7#5",4,{0,4,8,10}},{"maj7#5",4,{0,4,8,11}},{"7b5",4,{0,4,6,10}},
        {"11",6,{0,2,4,5,7,10}},{"m11",6,{0,2,3,5,7,10}},
        {"13",6,{0,2,4,7,9,10}},{"maj13",6,{0,2,4,7,9,11}},{"m13",6,{0,2,3,7,9,10}},
        {"6",4,{0,4,7,9},true},{"m6",4,{0,3,7,9},true}
    };
    struct Hit{int root;const char* suffix;};std::vector<Hit> hits;
    for(const auto& shape:shapes){if(shape.sixth&&!sixths)continue;for(int root=0;root<12;++root){unsigned mask=0;for(int i=0;i<shape.count;++i)mask|=1U<<((root+shape.tones[i])%12);if(mask==pcs)hits.push_back({root,shape.suffix});}}
    auto name=[&](const Hit& hit){return std::string(key<0?sgk::noteName(hit.root):sgk::spelledNote(hit.root,key,scale))+hit.suffix;};
    // C6 and Am7 (or Cm6 and Am7b5) can be the same sounding set.
    // Keep the written harmony only when every pitch actually matches it.
    if(!preferred.empty())for(const auto& hit:hits)if(name(hit)==preferred)return preferred;
    if(hits.size()==1)return name(hits.front());
    if(bass<128){const Hit* chosen=nullptr;for(const auto& hit:hits)if(hit.root==bass%12){if(chosen)return {};chosen=&hit;}if(chosen)return name(*chosen);}
    return {};
}
std::string recognizeChordPitches(const std::vector<int>& midiNotes,int key,int scale){
    // Context-free callers retain the conventional seventh interpretation.
    return recognizeChordPitchesContext(midiNotes,key,scale,{},false);
}
std::string chordHeardInClip(const std::vector<Note>& notes,double from,double to,int key,int scale,const std::string& fallback){
    return chordHeardInClip(notes,from,to,key,scale,fallback,fallback);
}
std::string chordHeardInClip(const std::vector<Note>& notes,double from,double to,int key,int scale,const std::string& fallback,const std::string& preferred){
    if(!std::isfinite(from)||!std::isfinite(to)||!(to>from))return fallback;
    struct Event{double time;int pitch,delta;};std::vector<Event> events;
    for(const auto& n:notes)if(n.pitch>=0&&n.pitch<=127&&n.velocity>0&&std::isfinite(n.start)&&std::isfinite(n.length)&&n.length>0&&n.start<to&&n.start+n.length>from){events.push_back({std::max(from,n.start),n.pitch,1});events.push_back({std::min(to,n.start+n.length),n.pitch,-1});}
    std::stable_sort(events.begin(),events.end(),[](const Event& a,const Event& b){return a.time<b.time;});
    std::array<int,128> active{};std::vector<std::pair<std::string,double>> heard;double polyphonic=0;
    const double minimumSlice=std::min(1./16.,(to-from)/8.);
    for(size_t i=0;i<events.size();){const double at=events[i].time;do{active[(size_t)events[i].pitch]+=events[i].delta;++i;}while(i<events.size()&&events[i].time<=at+1e-9);
        if(i==events.size())break;const double duration=events[i].time-at;if(duration<minimumSlice)continue;
        std::vector<int> sounding;unsigned pcs=0;for(int pitch=0;pitch<128;++pitch)if(active[(size_t)pitch]>0){sounding.push_back(pitch);pcs|=1U<<(pitch%12);}
        if((pcs&(pcs-1))==0)continue;int count=0;for(unsigned mask=pcs;mask;mask&=mask-1)++count;if(count<3)continue;
        polyphonic+=duration;const auto name=recognizeChordPitchesContext(sounding,key,scale,preferred,true);if(name.empty())continue;
        auto found=std::find_if(heard.begin(),heard.end(),[&](const auto& h){return h.first==name;});if(found==heard.end())heard.emplace_back(name,duration);else found->second+=duration;
    }
    std::string agreed;for(const auto& h:heard)if(h.second>=std::min(1./8.,(to-from)/4.)){if(!agreed.empty())return fallback;agreed=h.first;}
    if(agreed.empty())return fallback;const auto chosen=std::find_if(heard.begin(),heard.end(),[&](const auto& h){return h.first==agreed;});
    return chosen->second>=polyphonic*.5?agreed:fallback;
}
std::string chordNameAt(const Project& p,double beat){
    beat=std::max(0.,beat);const auto s=resolveSectionHarmony(p,p.sectionAtBeat(beat));
    return sgk::chordName(chordAtBeat(s,beat),s.key,s.scale);
}
void chordCell(const Project& p,double beat,double& start,double& end,std::string& name){
    beat=std::max(0.,beat);const int sec=p.sectionAtBeat(beat);const auto harmony=resolveSectionHarmony(p,sec);
    const double chordBeats=std::max(.25,harmony.chordSteps*.25);const double secStart=p.sectionStart(sec);
    const double cell=std::floor((beat-secStart)/chordBeats);start=std::max(secStart,secStart+cell*chordBeats);   // cells from the section start, as the chords cycle
    const double secEnd=p.sectionStart(sec+1);const double next=secStart+(cell+1)*chordBeats;end=secEnd>start?std::min(next,secEnd):next;
    if(end<=start)end=start+chordBeats;name=chordNameAt(p,start);
}
namespace {
// Entrances measured on a 32-bar club intro. The outro reverses these layers.
// Shorter intros scale in complete eight-bar phrases. Rhythmic identities still
// come exclusively from the four original genre engines.
int phraseEntry(int genre,int track,int bars) {
    static constexpr int harmony[13][4]{
        {16,24,24,24},{16,24,24,24},{24,16,16,24},{16,32,24,24},
        {24,16,32,24},{16,24,32,24},{24,24,16,24},{24,24,16,24},
        {24,16,24,16},{16,24,24,24},{16,32,24,24},{16,32,16,24},
        {24,24,32,24}
    };
    static_assert(std::size(harmony)==(int)Genre::danceStabs+1);
    // Afro House intros and outros are the DJ's 32 bars of drums and percussion: no harmony in them.
    if(genre==(int)Genre::afroHouse&&(track<4||track==leadTrack))return bars;   // (an outro still hands over: shapeMixSection keeps its first bars)
    // Song genres (Gospel, Neo Soul, Chill) are songs, not DJ tools: keys and bass from the first bar of the
    // intro (the bass was missing from intros and outros), the strings halfway.
    if((genre==(int)Genre::gospel||genre==(int)Genre::neoSoul||genre==(int)Genre::chill)&&track<4)return track==2?((bars/2+7)/8)*8:0;
    int entry=0;
    if(track==leadTrack)entry=24;
    // Techno, Electro and Latin enter on their own rows (they used to borrow Dance Stabs and Afro): Techno lets the bass
    // groove in early and holds the harmony back, Electro brings its stabs in early, Latin starts the montuno with the bass
    else if(track<4){static constexpr int techno[4]{32,16,32,32},electro[4]{16,16,24,16},latin[4]{16,16,16,24};
        const int* row=genre==technoGenre?techno:genre==electroHouseGenre?electro:genre==latinHouseGenre?latin:harmony[engineGenre(genre)];
        entry=row[isAfroLatinGenre(genre)&&track==2?1:track];}   // Afro/Latin: the strings come in with the bass, never a pad over drums alone
    else{
        const int lane=track-4;
        // Kick, closed hats and shaker provide a countable pulse from bar one.
        static constexpr int drums[]{0,16,8,16,0,8,16,0,8,8,16,24,32};
        entry=drums[lane];
        if(isAfroLatinGenre(genre)&&(lane==7||lane==9))entry=0; // Afro/Latin shaker and congas lead
    }
    if(isElectronicGenre(genre)&&track==1)entry=genre==technoGenre?8:16;
    if(genre==technoGenre&&track==leadTrack)entry=16;
    int at=std::clamp(((entry*bars/32+7)/8)*8,0,bars);
    // A short Afro or Latin intro/outro (16 bars or less): its first 8 bars stay rhythm only (the DJ's blend),
    // then bass and strings come in together (never a pad alone over the drums); keys, guitar and lead
    // arrive with the main part.
    if(isAfroLatinGenre(genre)&&bars<=16&&(track<4||track==leadTrack))return (track==1||track==2)&&bars>=16?8:bars;
    // Strings scheduled on the final bar never sound: a 32-bar cue scaled onto
    // a shorter intro lands on the last bar and the whole part is removed.
    // Keep at least eight bars, and half of a longer intro or outro.
    if((track==2||(track==1&&isAfroLatinGenre(genre)))&&bars>=8&&at>bars-8){   // Afro/Latin: the bass moves with the strings (same entry)
        const int keep=std::min(bars,std::max(8,(bars/2/8)*8));
        at=bars-keep;
    }
    return at;
}
// THE OPENING IS THE SONG'S OWN. Every song used to start on the full kick and bring the whole band in on one bar line. Now, by seed:
// - the kick is there from the one or comes in (lateKick) after 4, 8 or 16 bars over the hats and percussion, as often as its genre does it
//   (Jackin' and Dance Stabs seldom, Afro, Latin and Disco mostly, Techno and Electro always from the one);
// - harmony never enters all together where there is room: the second part to share a bar line comes in four bars later;
// - the clap or the open hat may announce the band, four bars before it.
// Read from seed, genre and length only, so one clip regenerated alone agrees with the song.
int openingKick(std::uint32_t seed,int genre,int bars) {
    static constexpr int late[16]{40,50,50,50,15,30,50,80,65,40,65,50,20,0,0,80};
    const auto r=mix(seed^0x0be91a6dU);if(bars<8||(int)(r%100)>=late[normaliseGenre(genre)])return 0;
    return bars>=32?((r>>8)%3?8:16):bars>=16?((r>>8)%3?8:4):4;
}
int mixEntry(std::uint32_t seed,int genre,int track,int bars,bool intro) {
    const int base=phraseEntry(genre,track,bars);if(bars<8)return base;
    // an opening without the kick has a body: the keys play from the one (Afro and Latin: the hand drums carry it)
    if(intro&&track==0&&!isAfroLatinGenre(genre)&&openingKick(seed,genre,bars)>0)return 0;
    const auto r=mix(seed^0x517cc1b7U);
    if(track==4)return 0;   // (lateKick, once the rest of the kit is written)
    if((track==6||track==9)&&base==8&&bars>=16&&(int)(r%3)==(track==6?0:1))return 4;
    if(track<4&&bars>=16){
        // who holds the bar line: the bass, then a seeded order of the others (Afro and Latin: the strings right after the bass)
        int order[4]{1,2,0,3};if(!isAfroLatinGenre(genre)){std::swap(order[1+(r>>8)%3],order[1]);if((r>>12)%2)std::swap(order[2],order[3]);}
        std::vector<int> taken;for(int other:order){int at=phraseEntry(genre,other,bars);
            while(at>0&&at+4<=bars-4&&std::find(taken.begin(),taken.end(),at)!=taken.end())at+=4;
            if(other==track)return at;taken.push_back(at);}
    }
    return base;
}
void shapeBandRoles(Clip& clip,const Project& p,int track,int section) {
    const auto& sec=p.sections[(size_t)section];const int genre=p.settings.genre;
    const auto& e=p.tracks[(size_t)track].engine;
    const int user=track<3?sgk::userPatternIndex():track==3?fgg::userPatternIndex():track==leadTrack?fgl::userPatternIndex():fgd::userPatternIndex();
    if(e.pattern==user)return;
    if(sec.type==Section::buildup&&genreProfile(genre).rollingBuild&&section+1<(int)p.sections.size()&&p.sections[(size_t)section+1].type==Section::drop&&(track==1||track==4)){
        const double end=sec.bars*4.-1.;
        // Treat an early humanised attack as belonging to the silent beat,
        // rather than leaving a millisecond fragment before the boundary.
        clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start>=end-1./32.;}),clip.notes.end());
        for(auto& n:clip.notes)n.length=std::min(n.length,end-n.start);
    }
    if(sec.bars<8||(sec.type!=Section::main&&sec.type!=Section::drop))return;
    // A short explicit source must contain its phrase before it is repeated.
    // Applying a full-section entry mask here could loop silence indefinitely.
    if(clip.loopLength>0&&clip.loopLength<32)return;
    // A long verse or drop moves in waves instead of holding one level: it opens a little lighter,
    // climbs, empties out in the middle (the kick rests for a few bars, the answering parts leave,
    // then everything comes back) and ends on its loudest eight bars.
    if(const int blocks=sec.bars/8;blocks>=3&&clip.loopLength<=0){
        // The empty middle is a choice, not a rule (every long drop had it, always in the same place): about half of
        // the long sections in the genres that breathe (Piano House, Soulful, Gospel, Disco, '90s...), one in seven
        // where the kick is the groove (Jackin', Garage, Afro, Techno, Electro), never in the song's first main or drop.
        // Drawn per song and section, so every track agrees.
        const auto g=(Genre)normaliseGenre(genre);
        const bool groove=g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::ukGarage||g==Genre::afroHouse||g==Genre::techno||g==Genre::electroHouse;
        bool firstBody=true;for(int i=0;i<section;++i)if(p.sections[(size_t)i].type==Section::main||p.sections[(size_t)i].type==Section::drop){firstBody=false;break;}
        const bool breathe=!firstBody&&(int)(mix(p.settings.seed^(0x2f6b1d3dU+(std::uint32_t)section*0x9e3779b9U))%100)<(groove?14:50);
        const int dip=blocks>=4&&breathe?blocks/2:-1;const double kickRest=blocks>=6?16.:8.;
        clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),[&](const Note& n){const int block=(int)(n.start/32+1e-6);const double in=n.start-block*32.;
            if(block==dip){if(track==4)return in<kickRest-1./32.;if(track==leadTrack||track==3||track==10||track==12||track==14||track==15)return true;if(track==5||track==6)return in<kickRest-1./32.;}
            if(block==dip-1&&(track==4||track==1))return in>=32.-2.-1./32.;   // the last two beats before the dip: the floor drops away
            if(block==0&&blocks>=3&&sec.type==Section::main&&(track==12||track==14||track==15))return true;
            return false;}),clip.notes.end());
        if(track!=4&&track!=1)for(auto& n:clip.notes){const int block=std::min(blocks-1,(int)(n.start/32+1e-6));
            const double level=block==dip?.88:block==blocks-1?1.07:block==0?.95:block==dip-1?1.03:1.;n.velocity=bandLevel(n.velocity*level,track);}
        for(auto& n:clip.notes){const int block=(int)(n.start/32+1e-6);if(block==dip-1&&(track==4||track==1)&&n.start+n.length>(block+1)*32.-2.)n.length=std::max(1./64.,(block+1)*32.-2.-n.start);}
    }
    // Repeated verses/drops develop across the song, independently of seed
    // variation. Preserve the kick/bass foundation and explicit user patterns.
    int preceding=0,total=0;
    for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::main||p.sections[(size_t)i].type==Section::drop){++total;if(i<section)++preceding;}
    const double development=total>1?double(preceding)/(total-1):0.;
    if(track!=1&&track!=4)for(auto& n:clip.notes)n.velocity=bandLevel(n.velocity*(1.+.12*development),track);
    // Phrases, not loops: every fourth bar the bass plays its way out (a fifth, the octave, a chromatic step into the next
    // root), every eighth a longer fill; the song picks one of three idioms (fifth-octave-approach, octave pumps, a
    // syncopated push). The bass repeated one bar up to ninety times in a song.
    if(track==1&&(sec.type==Section::main||sec.type==Section::drop)&&!isElectronicGenre(genre)&&clip.loopLength<=0&&!clip.notes.empty()){
        const int style=(int)(mix(p.settings.seed^0x5bd1e995U)%3);const int bars=sec.bars;
        auto firstIn=[&](int bar)->const Note*{const Note* f=nullptr;for(const auto& n:clip.notes)if(n.start>=bar*4.-1./32.&&n.start<bar*4.+4.-1./32.&&(!f||n.start<f->start))f=&n;return f;};
        std::vector<Note> added;
        for(int b=3;b<bars;b+=4){const Note* root=firstIn(b);if(!root)continue;const int R=root->pitch,vel=root->velocity;const Note* nx=b+1<bars?firstIn(b+1):nullptr;const int next=nx?nx->pitch:R;const bool big=b%8==7;
            const double from=b*4.+(big?2.:3.);
            clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start>=from-1./32.&&n.start<b*4.+4.-1./32.;}),clip.notes.end());
            for(auto& n:clip.notes)if(n.start<from&&n.start+n.length>from)n.length=std::max(1./16.,from-n.start);
            struct Step{double at;int pitch;double len;};std::vector<Step> fill;
            if(style==0){if(big)fill={{2.,R,.45},{2.5,R+7,.45},{3.,R+12,.45},{3.5,R+7,.2},{3.75,next-1,.2}};else fill={{3.,R+7,.45},{3.5,R+12,.2},{3.75,next-1,.2}};}
            else if(style==1){if(big)fill={{2.,R+12,.2},{2.25,R,.2},{2.5,R+12,.2},{2.75,R,.2},{3.,R+12,.2},{3.25,R,.2},{3.5,R+12,.2},{3.75,R+7,.2}};else fill={{3.,R+12,.2},{3.25,R,.2},{3.5,R+12,.2},{3.75,R,.2}};}
            else{if(big)fill={{2.75,R+7,.2},{3.25,R+12,.2},{3.75,next,.2}};else fill={{3.25,R,.2},{3.75,next,.2}};}
            for(const auto& f:fill){int q=f.pitch;while(q>55)q-=12;while(q<28)q+=12;added.push_back({b*4.+f.at,f.len,q,std::clamp(vel-(f.at>=3.5?6:0),1,127),0});}}
        clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
    // The keys answer in the second half of each eight-bar phrase: every other bar there pushes the next bar's chord
    // a 16th early (a phrase B, where the keys repeated their two-bar figure for the whole section)
    if(track==0&&(sec.type==Section::main||sec.type==Section::drop)&&!isElectronicGenre(genre)&&clip.loopLength<=0&&sec.bars>=8){
        std::vector<Note> added;
        for(int b=5;b+1<sec.bars;b+=2){if(b%8<4)continue;
            if(std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start>=b*4.+3.5-1./32.&&n.start<b*4.+4.-1./32.;}))continue;
            double first=1e9;for(const auto& n:clip.notes)if(n.start>=(b+1)*4.-1./32.&&n.start<(b+1)*4.+4.)first=std::min(first,n.start);if(first>(b+1)*4.+.1)continue;
            for(const auto& n:clip.notes)if(n.start>=first-1e-6&&n.start<first+1./24.){Note o=n;o.start=b*4.+3.75;o.length=.2;o.velocity=std::max(1,n.velocity-8);added.push_back(o);}}
        clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
    // ...and the bass moves: in a drop every other short note on an upbeat 8th jumps the octave (the drop played the
    // verse's line again), as long as it stays in the bass register
    if(track==1&&(sec.type==Section::drop||sec.type==Section::main)&&!isElectronicGenre(genre)&&clip.loopLength<=0){int k=0;
        // (in a verse only in the second half of each eight-bar phrase, every third such note: the phrase breathes)
        for(auto& n:clip.notes){const double half=n.start*2;const int bar=(int)std::floor(n.start/4+1e-9);if(sec.type==Section::main&&(bar%8<4||bar%4==3))continue;
            if(n.length<.5&&std::abs(half-std::round(half))<.06&&((long long)std::llround(half)&1)&&(k++%(sec.type==Section::drop?2:3)==0)&&n.pitch+12<=55)n.pitch+=12;}}
    // The chorus opens up: in a drop the keys double the top of their on-beat and 8th chords an octave higher, so
    // the drop is not the verse's loop on other chords (not under a singer, not into the voice's range)
    if(track==0&&sec.type==Section::drop&&!isElectronicGenre(genre)&&!p.settings.vocalsPresent&&clip.loopLength<=0){
        std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start||(a.start==b.start&&a.pitch<b.pitch);});
        std::vector<Note> added;
        for(size_t i=0;i<clip.notes.size();){size_t j=i+1;while(j<clip.notes.size()&&clip.notes[j].start-clip.notes[i].start<1./24.)++j;
            if(j-i>=2&&std::abs(clip.notes[i].start*2-std::round(clip.notes[i].start*2))<.06){size_t top=i;for(size_t k=i;k<j;++k)if(clip.notes[k].pitch>clip.notes[top].pitch)top=k;
                Note o=clip.notes[top];o.pitch+=12;o.velocity=std::max(1,o.velocity-12);
                if(o.pitch<=81&&std::none_of(clip.notes.begin()+(long)i,clip.notes.begin()+(long)j,[&](const Note& x){return x.pitch==o.pitch;}))added.push_back(o);}
            i=j;}
        clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start||(a.start==b.start&&a.pitch<b.pitch);});}
    // Section B: the second eight bars of every sixteen answer the first (the band played one figure for 32 bars).
    // The keys change inversion (each chord's lowest note goes up an octave), the bass adds a soft push on the "and"
    // of two, an open hat that plays fills the offbeats it left free.
    if((sec.type==Section::main||sec.type==Section::drop)&&sec.bars>=16&&clip.loopLength<=0&&!clip.notes.empty()){
        bool lastDrop=sec.type==Section::drop;for(int k=section+1;k<(int)p.sections.size();++k)lastDrop=lastDrop&&p.sections[(size_t)k].type!=Section::drop;
        auto inB=[](double start){return ((int)std::floor(start/4+1e-9)/8)%2==1;};const bool band=!isElectronicGenre(genre);
        if(track==0&&band){std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start||(a.start==b.start&&a.pitch<b.pitch);});
            for(size_t i=0;i<clip.notes.size();){size_t j=i+1;while(j<clip.notes.size()&&clip.notes[j].start-clip.notes[i].start<1./24.)++j;
                if(j-i>=3&&inB(clip.notes[i].start)){size_t low=i,top=i;for(size_t k=i;k<j;++k){if(clip.notes[k].pitch<clip.notes[low].pitch)low=k;if(clip.notes[k].pitch>clip.notes[top].pitch)top=k;}
                    const int up=clip.notes[low].pitch+12;if(up<=clip.notes[top].pitch+5&&up<=81&&std::none_of(clip.notes.begin()+(long)i,clip.notes.begin()+(long)j,[&](const Note& x){return x.pitch==up;}))clip.notes[low].pitch=up;}
                i=j;}}
        if(track==1&&band){std::vector<Note> added;
            for(int b=8;b<sec.bars;++b){if(!inB(b*4.+.01)||b%4==3)continue;const Note* root=nullptr;for(const auto& n:clip.notes)if(n.start>=b*4.-1./32.&&n.start<b*4.+1.&&(!root||n.start<root->start))root=&n;if(!root)continue;
                if(std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start<b*4.+2.75&&n.start+n.length>b*4.+2.3;}))continue;
                added.push_back({b*4.+2.5,.2,root->pitch,std::max(1,root->velocity-22),root->lane});}
            clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
        if(track==4+(int)fgd::Lane::openHat&&!isAfroLatinGenre(genre)){const Note model=clip.notes.front();std::vector<Note> added;
            for(int b=lastDrop?0:8;b<sec.bars;++b){if(!lastDrop&&!inB(b*4.+.01))continue;for(int k=0;k<4;++k){const double at=b*4.+k+.5;   // the last chorus opens its hats throughout
                if(std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return std::abs(n.start-at)<.2;}))continue;Note o=model;o.start=at;o.length=std::min(model.length,.4);o.velocity=std::max(1,model.velocity-(k%2?0:14));added.push_back(o);}}
            clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
    }
    // the bar before the chorus: about half the verses that lead straight into a drop (no stop there) take the kick and
    // the bass out for their last bar, and the bass walks in on beats 3 and 4 (every section changed on the one at full weight)
    if(sec.type==Section::main&&section+1<(int)p.sections.size()&&p.sections[(size_t)section+1].type==Section::drop&&sec.dropGap==0&&sec.bars>=8&&(track==1||track==4)&&clip.loopLength<=0
       &&mix(p.settings.seed^(0x1b873593U+(std::uint32_t)section*0x85ebca6bU))%100<50){
        const double from=(sec.bars-1)*4.;int root=-1,vel=90;for(const auto& n:clip.notes)if(n.start>=from-4-1./32.&&n.start<from-3.){root=n.pitch;vel=n.velocity;break;}
        clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start>=from-1./32.;}),clip.notes.end());
        for(auto& n:clip.notes)if(n.start+n.length>from)n.length=std::max(1./16.,from-n.start);
        if(track==1&&root>=0){int fifth=root+7;while(fifth>55)fifth-=12;clip.notes.push_back({from+2.,.45,root,std::max(1,vel-10),0});clip.notes.push_back({from+2.5,.45,fifth,std::max(1,vel-6),0});clip.notes.push_back({from+3.,.45,root+12<=55?root+12:root,vel,0});clip.notes.push_back({from+3.5,.4,fifth,std::min(127,vel+4),0});}}
    // The remaining writing (verses and drops):
    // - the bass sings over two bars: in the second bar of each four, its repeated roots after beat two climb through
    //   the fifth, the octave and the tenth into the next bar (one root line, bar after bar);
    // - a drop's closed hat runs 16ths where the engine left them out, soft, on the clip's swing (not Afro, Latin, Jackin');
    // - the keys drop a soft ghost of their chord on the last 16th of a beat, twice a bar at most.
    // a drop with no closed hat at all (an off-beat open hat alone) gets a soft one under it: 16ths, the 8ths a little
    // louder, the off-beat left to the open hat (8ths in Afro and Latin), on the clip's swing; the Lift's hats no longer
    // fell from 16ths to four hits a bar on the drop
    if(track==8&&sec.type==Section::drop&&clip.loopLength<=0&&clip.notes.empty()&&!isElectronicGenre(genre)&&genre!=(int)Genre::jackinHouse&&genre!=(int)Genre::pianoJack){
        const auto& he=p.tracks[8].engine;const int pitch=he.midiNote>=0?he.midiNote:fgd::defaultNote(4);const bool eighths=isAfroLatinGenre(genre);
        const double swing=.25/3.*takeFeel(he.swing,clip.feel[1],p.settings.swing);
        for(int b=0;b<sec.bars;++b)for(int k=0;k<16;++k){if(k%4==2||(eighths&&k%2))continue;const double at=b*4.+k*.25+(k%2?swing:0.);clip.notes.push_back({at,.1,pitch,k%2?36+(b%2)*3:52+(k==0?6:0),4});}
        std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
    if((sec.type==Section::main||sec.type==Section::drop)&&clip.loopLength<=0&&!clip.notes.empty()){const double s0=p.sectionStart(section);const auto hh=activeHarmony(p,section);
        if(track==1&&!isElectronicGenre(genre)){std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
            for(int b=1;b<sec.bars;b+=4){const Note* first=nullptr;for(const auto& n:clip.notes)if(n.start>=b*4.-.125&&n.start<b*4.+1.){first=&n;break;}if(!first)continue;const int R=first->pitch;
                const auto ch=chordAtBeat(hh,s0+b*4.+.01);const int third=ch.third>=0?ch.third:4;const int line[]{R+7,R+12,R+12+third,R+7};int k=0;
                for(auto& n:clip.notes){if(n.start<b*4.+2.-.125||n.start>=b*4.+4.-.125||n.pitch!=R)continue;int q=line[std::min(k,3)];while(q>55)q-=12;while(q<28)q+=12;n.pitch=q;++k;}}}
        if(track==8&&sec.type==Section::drop&&!isAfroLatinGenre(genre)&&genre!=(int)Genre::jackinHouse&&genre!=(int)Genre::pianoJack){
            const double swing=.25/3.*takeFeel(p.tracks[8].engine.swing,clip.feel[1],p.settings.swing);std::vector<Note> added;
            for(int b=0;b<sec.bars;++b){std::vector<const Note*> in;for(const auto& n:clip.notes)if(n.start>=b*4.-1./32.&&n.start<b*4.+4.-1./32.)in.push_back(&n);if(in.size()<2)continue;
                const bool has16=std::any_of(in.begin(),in.end(),[&](const Note* n){const double q=n->start*4;const long st=std::lround(q-swing*4);return (st&1)!=0;});if(has16)continue;
                int top=0;for(auto* n:in)top=std::max(top,n->velocity);const Note model=*in.front();
                for(int beat=0;beat<4;++beat)for(double o:{.25,.75}){const double at=b*4.+beat+o+swing;if(std::any_of(in.begin(),in.end(),[&](const Note* n){return std::abs(n->start-at)<.1;}))continue;
                    Note x=model;x.start=at;x.length=.1;x.velocity=std::max(1,(int)std::lround(top*.5));added.push_back(x);}}
            clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
        if(track==0&&!isElectronicGenre(genre)){std::stable_sort(clip.notes.begin(),clip.notes.end(),byStartPitch);std::vector<Note> added;
            for(int b=0;b<sec.bars;++b){int made=0;
                for(size_t i=0;i<clip.notes.size()&&made<2;){size_t j=i;while(j<clip.notes.size()&&clip.notes[j].start-clip.notes[i].start<1./24.)++j;const double at=clip.notes[i].start;
                    if(at>=b*4.-1./32.&&at<b*4.+3.&&j-i>=2&&std::abs(at-std::round(at))<.06&&clip.notes[i].length<.6){const double g=std::round(at)+.75;
                        if(std::none_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return std::abs(n.start-g)<.2;})){for(size_t k=i;k<std::min(j,i+2);++k){Note x=clip.notes[k];x.start=g;x.length=.1;x.velocity=std::max(1,std::min(38,x.velocity/3));added.push_back(x);}++made;}}
                    i=j;}}
            clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),byStartPitch);}
    }
    // Dynamics inside the bar: the kick leans on one and three, the closed hat accents its offbeats and lightens the
    // 16ths between (the kick sat at 107-108 on every beat); the bass drops a ghost (a muted 16th) before three every
    // other bar
    if((sec.type==Section::main||sec.type==Section::drop)&&clip.loopLength<=0){
        if(track==4)for(auto& n:clip.notes){const double in=std::fmod(n.start+1./32.,4.)-1./32.;const double f=std::abs(in)<.06?1.04:std::abs(in-2)<.06?1.:std::abs(in-1)<.06||std::abs(in-3)<.06?.93:1.;n.velocity=std::clamp((int)std::lround(n.velocity*f),1,127);}
        if(track==8&&genre!=(int)Genre::jackinHouse&&genre!=(int)Genre::pianoJack)for(auto& n:clip.notes){const double q=n.start*4;const long st=std::lround(q);if(std::abs(q-st)>.35)continue;const int pos=(int)(((st%4)+4)%4);const double f=pos==2?1.08:pos==0?.92:.8;n.velocity=std::clamp((int)std::lround(n.velocity*f),1,127);}
        if(track==1&&!isElectronicGenre(genre)){std::vector<Note> added;for(int b=1;b<sec.bars;b+=2){const double g=b*4.+2.75;
            if(std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return n.start>=g-.2&&n.start<g+.3;}))continue;const Note* before=nullptr;
            for(const auto& n:clip.notes)if(n.start>=b*4.-1./32.&&n.start<g-.2&&(!before||n.start>before->start))before=&n;if(!before)continue;
            added.push_back({g,.1,before->pitch,std::max(1,std::min(40,before->velocity/2)),before->lane});}
            for(auto& n:clip.notes)for(const auto& a:added)if(n.start<a.start&&n.start+n.length>a.start)n.length=std::max(1./16.,a.start-n.start);
            clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
    }
    const bool later=development>=.5;
    auto active=[&](double start){const int bar=(int)(start/4),phrase=bar%8;
        const int block=bar/8;
        // a verse builds in: strings and shaker join on bar 5, the open hat on bar 9 (every part entered on the one together);
        // not where the drums are the groove (Jackin, Garage, Afro, Latin, Techno, Electro): there the hats are there from the one
        const auto gg=(Genre)normaliseGenre(genre);const bool grooveGenre=gg==Genre::jackinHouse||gg==Genre::pianoJack||gg==Genre::ukGarage||gg==Genre::afroHouse||gg==Genre::latinHouse||gg==Genre::techno||gg==Genre::electroHouse;
        if(sec.type==Section::main&&sec.bars>=16&&!grooveGenre){const int sm=p.settings.stringsMode;const bool pad=sm>=(int)sgk::StringsMode::pad&&sm<=(int)sgk::StringsMode::widePad;
            if(((track==2&&pad)||track==11)&&bar<4)return false;if(track==9&&bar<8)return false;}   // (string stabs are part of the groove: they stay)
        if(track==leadTrack){
            if(isElectronicGenre(genre))return sec.type==Section::drop?(later||phrase<6):(phrase<4||phrase>=6);
            return sec.type==Section::drop?(later||phrase<6):phrase>=(later?2:4);
        }
        if(track==10||track==12){
            if(sec.type==Section::drop)return later||phrase>=2;
            return block>0?phrase>=2:phrase>=6;
        }
        // Strings follow the harmony for the whole verse and chorus. Gating them
        // to the last two bars of a phrase removed every chord that did not
        // start in that window, so most songs never grew a string part.
        if(track==3&&!p.settings.guitarLead){
            if(genre==(int)Genre::jackinHouse)return phrase%2==1; // percussive guitar answers the chopped keys
            if(isAfroLatinGenre(genre))return phrase%4>=(later?1:2); // percussion/guitar answers
            if(genre==(int)Genre::deepHouse||genre==(int)Genre::ninetiesHouse||genre==(int)Genre::danceStabs)return phrase>=(later?4:6);
            return phrase%4>=(later?1:2); // opening phrases leave room for the piano
        }
        // Different percussion layers announce phrases; never gate the kick,
        // backbeat or closed hat. These are compositional rests, not audio mute.
        if(track==14||track==15){
            if(genre==(int)Genre::jackinHouse&&(track==14||track==15))return true; // cowbell and tom are the jack, not a late answer
            return isAfroLatinGenre(genre)?phrase>=(later?1:2):phrase>=(later?2:4);
        }
        return true;
    };
    auto& notes=clip.notes;
    for(auto& n:notes){
        const double boundary=(std::floor(n.start/4)+1)*4;
        // An early humanised downbeat belongs to the following phrase. Avoid
        // chopping it into a click immediately before a compositional rest.
        if(boundary-n.start<=1./32.&&active(n.start)!=active(boundary)){
            if(!active(boundary))n.length=-1;
            else{n.length-=boundary-n.start;n.start=boundary;}
        }
    }
    notes.erase(std::remove_if(notes.begin(),notes.end(),[&](const Note& n){return n.length<=0||!active(n.start);}),notes.end());
    for(auto& n:notes){const double next=(std::floor(n.start/4)+1)*4;for(double at=next;at<n.start+n.length;at+=4)if(!active(at)){n.length=at-n.start;break;}}
}
void shapeMixSection(Clip& clip,std::uint32_t seed,int genre,int track,Section type,int bars) {
    if(type!=Section::intro&&type!=Section::outro)return;
    double entrance=mixEntry(seed,genre,track,bars,type==Section::intro)*4.;
    // a figure that leaves the first bar empty does not open a song: the keys keep their usual entrance (and the kick starts: lateKick)
    if(type==Section::intro&&track==0&&entrance<=0&&std::none_of(clip.notes.begin(),clip.notes.end(),[](const Note& n){return n.start<4.-1./32.;}))entrance=phraseEntry(genre,track,bars)*4.;
    // THE OUTRO DOES NOT COLLAPSE: it mirrors the intro (the last to enter leaves first), but the whole band plays its
    // first eight bars (half of an outro shorter than sixteen), so the final chorus hands over to a full groove that
    // thins phrase by phrase, never to the drums alone on its first bar
    // (the club genres' last eight bars stay the DJ's rhythm-only blend: the hold never reaches into them)
    const bool songForm=genre==(int)Genre::gospel||genre==(int)Genre::neoSoul||genre==(int)Genre::chill;
    const double hold=std::min(bars>=16?32.:bars*2.,songForm||track>=4&&track<16?bars*4.:std::max(0.,bars*4.-32.));
    const double cutoff=std::min(bars*4.,std::max(bars*4.-entrance,hold));
    auto& notes=clip.notes;
    notes.erase(std::remove_if(notes.begin(),notes.end(),[&](const Note& n){
        // A hit humanised a hair early belongs to the bar after the boundary: kept at an
        // entrance (on the phrase line), dropped at an outro cut (it would be a stub).
        constexpr double early=1./32.;
        return type==Section::intro?n.start<entrance-early:n.start>cutoff-early;
    }),notes.end());
    for(auto& n:notes){
        if(type==Section::intro&&n.start<entrance){n.length=std::max(1./960.,n.length-(entrance-n.start));n.start=entrance;}
        if(type==Section::outro)n.length=std::min(n.length,cutoff-n.start);
    }
    // THE KEYS OPEN THE SONG where the kick waits: alone they are the foreground, not the comping. Until the kick each chord rings to the next
    // one (through one empty bar at most: no bass moves under it) and is played out
    if(type==Section::intro&&track==0&&!isAfroLatinGenre(genre)&&bars>=8){const double kick=openingKick(seed,genre,bars)*4.;
        for(auto& n:notes){if(n.start>=kick-1./32.)continue;double to=std::min((std::floor(n.start/4+1./64.)+2)*4.,kick);for(const auto& m:notes)if(m.start>n.start+.1)to=std::min(to,m.start);
            n.length=std::max(n.length,to-n.start-.06);n.velocity=std::clamp((int)std::lround(n.velocity*.4+66),1,118);}}
}
}
namespace {
// THE SONG'S CHARACTER: one intention per song, drawn from the seed among those its genre knows, and read by the whole band
// (never by one instrument alone), from the first bar to the last:
// - density: how much of its ornament a verse keeps;
// - gate: how long the short notes are held; tension: the plan's arc (dynamics, suspensions);
// - push: how often the keys and the bass anticipate a chord change together;
// - contrast: how strongly the band leans on the song's accent cell; lay: how far behind the beat keys, guitar and bass sit, in beats;
// - gesture: what the band prefers going into a breakdown (negative: the stop; positive: the held chord).
// - thin, shift, fill (percent): how the parts are written around the accent cell (characterRhythm): the off-beats outside it that
//   leave, the beats struck early together, the cell's 16ths struck again.
// It depends only on the song seed and the genre, so any scope agrees. The kick is never touched.
enum class Character {driving,aggressive,relaxed,syncopated,minimal,elegant};
struct Persona {double density,gate,tension,push,contrast,lay;int gesture,thin,shift,fill;};
const Persona& persona(Character c){
    static const Persona rows[]{
        { .5, .94, .05,1.15,1.0, .000,-10, 0, 0,45},   // driving: full and steady
        { .3, .84, .12,1.00,1.5, .000,-25,30,15,25},   // aggressive: clipped, hard accents, stops
        {-.2,1.08,-.08, .75, .6, .016, 15,35, 0, 0},   // relaxed: long touch, behind the beat
        { .1, .90, .04,1.60,1.4, .000,-10,15,55,10},   // syncopated: pushes the changes
        {-.8, .96,-.03, .65, .9, .000,  0,70, 0, 0},   // minimal: few notes, clear accents
        {-.1,1.06, .00,1.00, .7, .008, 25,20,15, 0}};  // elegant: held, soft contrast
    return rows[(size_t)c];
}
Character songCharacter(std::uint32_t songSeed,int genre){
    using C=Character;constexpr C d=C::driving,a=C::aggressive,r=C::relaxed,y=C::syncopated,m=C::minimal,e=C::elegant;
    static constexpr C rows[][6]{
        {d,d,a,y,e,m},{e,e,r,d,y,m},{r,m,m,e,y,r},{d,e,e,y,r,a},{y,a,d,y,m,d},{d,a,y,d,y,e},   // Piano House, Soulful, Deep, Gospel, Jackin', Piano Jack
        {y,y,a,m,r,d},{d,y,m,r,d,e},{d,y,e,a,d,y},{a,d,d,y,a,m},{r,e,r,y,m,e},{r,m,e,r,m,e},   // Garage, Afro, Disco, '90s, Neo Soul, Chill
        {a,d,a,y,d,m},{m,d,a,m,y,d},{a,y,d,a,m,y},{d,y,d,e,y,a}};                               // Dance Stabs, Techno, Electro, Latin
    static_assert(std::size(rows)==numGenres);
    return rows[std::clamp(genre,0,numGenres-1)][mix(songSeed^0x428a2f98U^unsigned(genre)*0x71374491U)%6];
}
// THE ACCENT CELL: the 16ths of the bar the whole band leans on together, one per song from its character's pool. Bass, keys,
// guitar, pad, lead and the drums (kick and backbeat apart) play those a little stronger and the rest of the off-beats a little
// softer, more as the plan's tension rises. The beats stay as written: the grid never moves.
unsigned accentCell(std::uint32_t songSeed,int genre){
    static constexpr const char* cells[6][3]{
        {"x.x...x.x.x...x.","x..x..x.x..x..x.","x.x.x.x.x.x...x."},   // driving
        {"x..x..x...x..x..","x.....x...x...x.","x..x.....xx...x."},   // aggressive
        {"x.....x.x.....x.","x..x....x..x....","x.....x...x....."},   // relaxed
        {"x..x..x..x..x.x.","..x..x.x..x..x..","x..x.x...x..x..x"},   // syncopated
        {"x.....x.........","x..x......x.....","x.........x....."},   // minimal
        {"x.....x...x.....","x...x.x...x...x.","x.......x.x...x."}};  // elegant
    const char* cell=cells[(size_t)songCharacter(songSeed,genre)][mix(songSeed^0xb5c0fbcfU)%3];
    unsigned bits=0;for(int k=0;k<16;++k)if(cell[k]=='x')bits|=1u<<k;return bits;
}
// New takes choose visible global values from the genre's musical range.
void varyGenerationFeel(Project& p,std::uint32_t seed){
    auto& s=p.settings;
    auto pick=[&](double previous,int lo,int hi,unsigned salt){const int count=hi-lo+1;int value=lo+(int)(mix(seed+salt)%(unsigned)count);if(value==(int)std::lround(previous*100)&&count>1)value=lo+(value-lo+1)%count;return value/100.;};
    const int centre=(int)std::lround(genreSound(s.genre).density*100);
    s.density=pick(s.density,std::max(12,centre-18),std::min(90,centre+18),1700U);
    const int base=(int)std::lround(fgd::genreSwing(engineRow(s.genre))*100);
    int low=std::max(0,base-12),high=std::min(120,base+18);
    if(s.genre==(int)Genre::jackinHouse){low=36;high=72;}
    if(s.genre==technoGenre){low=0;high=8;}
    if(s.genre==electroHouseGenre){low=4;high=20;}
    s.swing=pick(s.swing,low,high,1901U);
    int humanLow=10,humanHigh=35;
    if(s.genre==(int)Genre::neoSoul||s.genre==(int)Genre::chill){humanLow=22;humanHigh=48;}
    if(s.genre==technoGenre){humanLow=8;humanHigh=24;}
    s.humanize=pick(s.humanize,humanLow,humanHigh,2203U);
}
void varySongTempo(Project& p,std::uint32_t seed){
    auto& s=p.settings;const auto& profile=genreProfile(s.genre);
    const int current=(int)std::lround(s.bpm),span=profile.maxBpm-profile.minBpm;
    if(span>0){int pick=profile.minBpm+(int)(mix(seed+1301U)%(unsigned)span);if(pick>=current)++pick;s.bpm=pick;}
}
bool editableTake(const Project& p,Scope scope,int track,int section,int ti,int ci,int lastClip=-1){
    const auto& t=p.tracks[(size_t)ti];if(!hasGenerator(t)||t.locked||t.clips[(size_t)ci].locked)return false;
    if((scope==Scope::track||scope==Scope::clip)&&ti!=track)return false;
    if(scope==Scope::clip)return ci>=section&&ci<=(lastClip<0?section:lastClip);
    return scope!=Scope::section||(t.freeTimeline?p.sectionAtBeat(p.clipStart(ti,ci)):ci)==section;
}
void prepareGenerationFeel(Project& p,Scope scope,int track,int section,std::uint32_t seed,int lastClip=-1){
    bool editable=false;
    for(int ti=0;ti<(int)p.tracks.size();++ti)for(int ci=0;ci<(int)p.tracks[(size_t)ti].clips.size();++ci)
        editable=editable||editableTake(p,scope,track,section,ti,ci,lastClip);
    if(!editable)return;
    for(int ti=0;ti<(int)p.tracks.size();++ti){auto& t=p.tracks[(size_t)ti];if(!hasGenerator(t)||t.locked)continue;bool selected=false;
        for(int ci=0;ci<(int)t.clips.size();++ci){auto& c=t.clips[(size_t)ci];if(c.locked)continue;
            if(editableTake(p,scope,track,section,ti,ci,lastClip)){c.feel={-1,-1,-1};selected=true;}
            else c.feel={takeFeel(t.engine.density,c.feel[0],p.settings.density),takeFeel(t.engine.swing,c.feel[1],p.settings.swing),takeFeel(t.engine.humanize,c.feel[2],p.settings.humanize)};
        }
        if(selected)t.engine.density=t.engine.swing=t.engine.humanize=-1;
    }
    varyGenerationFeel(p,seed);
}
// Main sections can resolve the harmony and groove together. Very long/odd
// cycles continue across boundaries; mix passages keep their own DJ grid.
static int formPhraseBars(const Project& p){
    const int steps=std::max(1,p.settings.chordSteps);
    const int harmonic=std::max(1,(std::max(1,p.settings.chordCount)*steps)/16);
    int motif=1;for(const auto& t:p.tracks)motif=std::max(motif,t.engine.grooveBars);
    int phrase=8;
    for(int g:{harmonic,motif}){int a=phrase,b=g;while(b){const int r=a%b;a=b;b=r;}phrase=phrase/std::max(1,a)*g;}
    return phrase<=32&&phrase%8==0?phrase:8;
}
// A clock target (Target duration, with its tolerance) builds the form to that length: whole
// phrases first, then 4-bar steps, growing the shortest main/drop or trimming the longest
// section; the tempo moves only for the last few seconds, inside the genre's range.
// An empty target leaves the generated form exactly as before.
// A section resize by the form tools (VARY FORM, target duration): what follows moves with the section end,
// free MIDI and audio clips included. A free clip inside the bars a shorter section gives up is never cut:
// that section keeps its length.
static bool resizeFormSection(Project& p,int index,int bars){
    const bool free=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.freeTimeline&&!t.clips.empty();});
    if(!free){p.resizeSection(index,bars);return true;}
    const double oldEnd=p.sectionStart(index+1),newEnd=p.sectionStart(index)+std::clamp(bars,1,128)*4.;
    if(newEnd>oldEnd){if(!p.splitFreeAt(oldEnd))return false;p.shiftFreeFrom(oldEnd,newEnd-oldEnd);}
    else if(newEnd<oldEnd){for(const auto& t:p.tracks)if(t.freeTimeline)for(const auto& c:t.clips)if(c.position<oldEnd-1e-6&&c.position+c.span>newEnd+1e-6)return false;
        p.shiftFreeFrom(oldEnd,newEnd-oldEnd);}
    p.resizeSection(index,bars,true);return true;
}
void fitFormToTarget(Project& p){
    const auto& s=p.settings;if(!s.targetEnabled||!(s.targetSeconds>0)||p.sections.empty()||!(s.bpm>0))return;
    // Audio clips and handwritten tracks no longer freeze the form: they keep their place in time.
    if(std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});}))return;
    const int phrase=std::clamp(formPhraseBars(p),4,32);
    // Planned on the bar counts alone (no project rebuilt per step): the song's length in seconds runs
    // through the MASTER TEMPO lane, as bars at the project tempo; the sections are resized once, at the end.
    std::vector<int> bars;for(const auto& x:p.sections)bars.push_back(x.bars);
    auto totalBars=[&]{int n=0;for(int b:bars)n+=b;return n;};
    // free clips past the last section move with the song's end: their tail is part of the length
    const double tail=std::max(0.,p.length()-p.sectionStart((int)p.sections.size()));
    auto songBars=[&]{return p.secondsAt(totalBars()*4.+tail)*s.bpm/240.;};
    const auto body=[](Section t){return t==Section::main||t==Section::drop;};
    // a section a free clip crosses at its end can't give up bars without cutting it
    auto shrinkable=[&](size_t i,int to){const double start=p.sectionStart((int)i),oldEnd=p.sectionStart((int)i+1),newEnd=start+to*4.;
        for(const auto& t:p.tracks)if(t.freeTimeline)for(const auto& c:t.clips)if(c.position<oldEnd-1e-6&&c.position+c.span>newEnd+1e-6)return false;return true;};
    for(int guard=0;guard<512;++guard){
        const double target=s.targetSeconds*s.bpm/240.,tolerance=s.targetToleranceSeconds*s.bpm/240.,diff=target-songBars();
        if(std::abs(diff)<=tolerance+1e-9)break;
        int step=std::abs(diff)>=phrase*.75?phrase:4;if(step==4&&std::abs(diff)<2)break;
        int pick=-1;
        if(diff>0){for(int pass=0;pass<2&&pick<0;++pass)for(size_t i=0;i<bars.size();++i){if((pass==0)!=body(p.sections[i].type)||bars[i]+step>128)continue;if(pick<0||bars[i]<bars[(size_t)pick])pick=(int)i;}
            if(pick<0)break;bars[(size_t)pick]+=step;}
        else{for(int attempt=0;attempt<2&&pick<0;++attempt){if(attempt){if(step<=4)break;step=4;}   // nothing can lose a whole phrase: breaks and builds can still lose four bars
            for(size_t i=0;i<bars.size();++i){const auto type=p.sections[i].type;const int floor=body(type)?8:type==Section::buildup?4:type==Section::breakdown?4:8;if(bars[i]-step<floor||!shrinkable(i,bars[i]-step))continue;if(pick<0||bars[i]>bars[(size_t)pick])pick=(int)i;}
            if(pick>=0){bars[(size_t)pick]-=step;break;}}
            if(pick<0)break;}
    }
    // a section a free clip keeps from resizing stays as it is, and the tempo below is worked out from what was applied
    for(size_t i=0;i<bars.size();++i)if(bars[i]!=p.sections[i].bars&&!resizeFormSection(p,(int)i,bars[i]))bars[i]=p.sections[i].bars;
    const double seconds=p.secondsAt(p.length());
    if(!p.tempoAutomation.active()&&std::abs(seconds-s.targetSeconds)>s.targetToleranceSeconds){const auto& profile=genreProfile(s.genre);const double low=s.freeTempo?30.:profile.minBpm,high=s.freeTempo?300.:profile.maxBpm;
        p.settings.bpm=std::clamp(std::round((totalBars()+tail/4.)*240./s.targetSeconds*10)/10,low,high);}
    p.normalise();
}
void varyForm(Project& p,std::uint32_t seed) {
    const bool locked=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});});
    if(locked||p.sections.empty())return;   // audio and handwritten tracks keep their clips in time; only locks keep the form
    const int phrase=formPhraseBars(p);
    auto pickLength=[&](const int* choices,int count,int index,int grid)->int{
        std::vector<int> valid;for(int i=0;i<count;++i)if(choices[i]%grid==0)valid.push_back(choices[i]);
        if(valid.empty())return grid;
        return valid[(size_t)(mix(seed+(std::uint32_t)index*97U)%valid.size())];
    };
    std::vector<int> next;int before=0,after=0,alternateEnd=0;
    for(size_t i=0;i<p.sections.size();++i){
        const auto type=p.sections[i].type;
        const int io[]{16,32},bb[]{8,16},body[]{16,24,32,32};   // 32 bars at most: a 48-bar loop of one verse or drop made a ten-minute, repetitive song (32 counts twice: the common length)
        const int* choices=body;int count=4;
        if(type==Section::intro||type==Section::outro){choices=io;count=2;}
        // Afro House mixes in and out over 32 bars; song genres (Gospel, Neo Soul, Chill) have 8- or 16-bar
        // intros and outros and verses (DJ lengths put the verse two minutes in, songs ran 12 minutes); a verse is mostly 16 bars, a chorus may grow
        const int songIo[]{8,16},songBody[]{16,24,32},songVerse[]{16,16,24};
        const int g=p.settings.genre;const bool song=g==(int)Genre::gospel||g==(int)Genre::neoSoul||g==(int)Genre::chill;
        if((type==Section::intro||type==Section::outro)&&g==(int)Genre::afroHouse){choices=io+1;count=1;}
        if(song&&(type==Section::intro||type==Section::outro)){choices=g==(int)Genre::gospel&&type==Section::intro?io:songIo;count=g==(int)Genre::gospel&&type==Section::intro?1:2;}
        else if(song&&(type==Section::main||type==Section::drop)){choices=type==Section::main?songVerse:songBody;count=3;}
        else if(type==Section::breakdown||type==Section::buildup){choices=bb;count=2;}
        const int grid=type==Section::main||type==Section::drop?phrase:8;
        const int shortPhrase[]{8,16};const bool preview=p.sections[i].name=="Theme preview"||p.sections[i].name=="Theme response";
        const int pick=preview?pickLength(shortPhrase,2,(int)i,8):pickLength(choices,count,(int)i,grid);
        // A different total must still respect this section's role,
        // phrase grid and genre (including fixed Afro bookends).
        if(i+1==p.sections.size()&&!preview)
            for(int k=0;k<count;++k)if(choices[k]!=pick&&choices[k]%grid==0){
                alternateEnd=choices[k];break;
            }
        next.push_back(pick);before+=p.sections[i].bars;after+=pick;
    }
    if(after==before&&alternateEnd)next.back()=alternateEnd;
    for(size_t i=0;i<next.size();++i)if(next[i]!=p.sections[i].bars)resizeFormSection(p,(int)i,next[i]);
}
// Without locks a new song follows the current settings: a factory form of
// another genre becomes this genre's form, and tracks detached by timeline
// edits return to the sections so the form can vary. User-built forms stay.
void renewForm(Project& p) {
    const bool locked=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});});
    if(locked||p.sections.empty())return;
    const bool wasLooping=p.loop,hadRegion=p.hasLoopRegion(),wholeLoop=p.loopStart==0&&p.loopEnd==p.length();
    const double from=p.loopStart,to=p.loopEnd;
    bool otherGenre=false;
    for(int genre=0;genre<numGenres;++genre)if(genre!=p.settings.genre&&factoryForm(p,genre))otherGenre=true;
    const bool authored=std::any_of(p.sections.begin(),p.sections.end(),[](const SongSection& sec){return (sec.harmony.enabled&&!sec.harmony.automatic)||sec.preDropSilence||sec.snareRoll||sec.reverseCrash;})
;   // GENERATE SONG renews everything but the genre: audio and handwritten tracks no longer keep the form
    if(!authored&&(otherGenre||factoryForm(p,p.settings.genre))){
        arrangeSongVariant(p,freshFormVariant(p,p.settings.seed));
        if(!hadRegion)p.clearLoop();else if(!wholeLoop){p.loopStart=std::min(from,p.length());p.loopEnd=std::min(to,p.length());}
        p.loop=wasLooping&&p.hasLoopRegion();
        return;
    }
    renameFactorySections(p);   // the kept form reads as this genre
    for(auto& t:p.tracks)if(t.freeTimeline&&!isManualTrack(t.kind)){t.freeTimeline=false;t.clips.assign(p.sections.size(),{});}
    p.normalise();
}
// The form as these genres are built: Afro and Deep House start their groove after the intro (the
// breakdown comes later); every drop is prepared by a build-up (Neo Soul and Chill, song forms, and the
// jackin styles, groove to groove, may go straight into it): the last 8 bars of a section of 16 or more before it become the build-up, or an
// 8-bar breakdown turns into one (eight-bar phrases stay whole).
// A drop that follows a drop continues it. Not applied when tracks or clips are locked.
static void naturalForm(Project& p,bool grooveAfterIntro=true){
    if(p.sections.size()<3||std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});}))return;
    const int g=p.settings.genre;auto& s=p.sections;
    if(grooveAfterIntro&&(g==deepHouseGenre||g==(int)Genre::afroHouse)&&s[0].type==Section::intro&&s[1].type==Section::breakdown){s[1].type=Section::main;s[1].name="Groove";
        if(s[2].type==Section::main){s[1].bars+=s[2].bars;s.erase(s.begin()+2);}}   // one groove section (its length is the two)
    if(g==(int)Genre::neoSoul||g==(int)Genre::chill||g==(int)Genre::jackinHouse||g==(int)Genre::pianoJack)return;   // song forms; the jack goes from groove to groove
    bool raised=false;
    for(size_t i=1;i<s.size();++i){if(s[i].type!=Section::drop||s[i-1].type==Section::buildup||s[i-1].type==Section::drop||s[i-1].type==Section::intro||s[i-1].bars<8)continue;   /* an intro drops straight into the groove (the DJ way) */
        if(s[i-1].bars>=16){s[i-1].bars-=8;SongSection rise;rise.type=Section::buildup;rise.bars=8;raised=true;rise.name="Rise";rise.dropGap=s[i-1].dropGap>0?std::min(2,s[i-1].dropGap):2;s[i-1].dropGap=0;s.insert(s.begin()+(long)i,rise);++i;}   // eight-bar phrases stay whole
        else if(s[i-1].type==Section::breakdown&&s[i-1].bars==8&&i>=2&&s[i-2].type==Section::drop&&formPhraseBars(p)<=8&&std::max(s[i-2].bars,s[i].bars)>=24){auto& longer=s[i-2].bars>s[i].bars?s[i-2]:s[i];longer.bars-=8;SongSection rise;rise.type=Section::buildup;rise.bars=8;raised=true;rise.name="Rise";rise.dropGap=s[i-1].dropGap>0?std::min(2,s[i-1].dropGap):2;s[i-1].dropGap=0;s.insert(s.begin()+(long)i,rise);++i;}   // between two drops the floor empties first, then it rises (the longer drop gives the eight bars: the song lasts what it lasted)
        else if(s[i-1].type==Section::breakdown&&s[i-1].bars==8&&i>=2&&s[i-2].type!=Section::buildup){s[i-1].type=Section::buildup;s[i-1].name="Rise";}}
    if(raised)anotherDoor(p,p.settings.seed);
    p.normalise();
}
// THE HOOK ARRIVES IN TIME. The sections were drawn one by one and what stands before the first drop could add up: an Afro, Deep or Soulful song
// kept its tune for the fourth minute, out of six. What comes before gives up whole phrases, the longest first, until the first drop falls where
// the genre can wait for it: some two minutes in the club styles, a little more in those that build slowly, sooner in the songs. The intro and the
// verse keep their place and their order. With a target length the phrases move past the first drop as far as it can take them, so the song lasts what was asked;
// without one they go, unless the song would end before its fourth minute.
static void hookInTime(Project& p){
    auto& s=p.sections;const auto g=(Genre)normaliseGenre(p.settings.genre);int first=0;while(first<(int)s.size()&&s[(size_t)first].type!=Section::drop)++first;
    if(first<2||first>=(int)s.size()||!(p.settings.bpm>0))return;
    if(std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.locked||std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.locked;});}))return;
    const bool song=g==Genre::gospel||g==Genre::neoSoul||g==Genre::chill,slow=g==Genre::soulful||g==Genre::deepHouse||g==Genre::afroHouse||g==Genre::techno;
    const int limit=std::max(32,(int)((song?1.75:slow?2.6:2.25)*p.settings.bpm/4./8.)*8-(mix(p.settings.seed+6211U)%3==0?8:0)),phrase=formPhraseBars(p);
    auto before=[&]{int n=0;for(int i=0;i<first;++i)n+=s[(size_t)i].bars;return n;};
    auto isBody=[&](int i){return i>=0&&i<(int)s.size()&&(s[(size_t)i].type==Section::main||s[(size_t)i].type==Section::drop);};
    int cut=0;
    for(int guard=0;guard<32&&before()>limit;++guard){int pick=-1,step=8;
        for(int pass=0;pass<4&&pick<0;++pass)for(int i=0;i<first;++i){const auto type=s[(size_t)i].type;const int bars=s[(size_t)i].bars,by=isBody(i)?phrase:type==Section::intro?16:8;   // (a mix-in is 16 or 32 bars)
            const int least=pass==0?(isBody(i)?16:999):pass==1?(isBody(i)&&(isBody(i-1)||(i+1<first&&isBody(i+1)))?8:type==Section::breakdown||type==Section::buildup?8:999):pass==2?(type==Section::intro&&g!=Genre::afroHouse?16:999):(isBody(i)?8:999);
            if(bars-by>=least&&(pick<0||bars>s[(size_t)pick].bars)){pick=i;step=by;}}
        if(pick<0)break;
        if(p.settings.targetEnabled){   // the phrases change place: what follows takes them while it stays a section one can listen to
            int to=-1;for(int i=first;i<(int)s.size();++i)if(isBody(i)&&s[(size_t)i].bars+step<=64&&(to<0||s[(size_t)i].bars<s[(size_t)to].bars))to=i;
            if(to<0||!resizeFormSection(p,to,s[(size_t)to].bars+step))break;
            if(!resizeFormSection(p,pick,s[(size_t)pick].bars-step)){resizeFormSection(p,to,s[(size_t)to].bars-step);break;}
            continue;}
        if(!resizeFormSection(p,pick,s[(size_t)pick].bars-step))break;
        cut+=step;}
    for(int guard=0;guard<32&&cut>0;++guard){int total=0;for(const auto& x:s)total+=x.bars;
        if(total*240./p.settings.bpm>=240.)break;
        int pick=-1;for(int i=first;i<(int)s.size();++i)if(isBody(i)&&s[(size_t)i].bars+phrase<=32&&(pick<0||s[(size_t)i].bars<s[(size_t)pick].bars))pick=i;
        const int step=std::min(phrase,cut);if(pick<0||!resizeFormSection(p,pick,s[(size_t)pick].bars+step))break;
        cut-=step;}
}
// The genre's library of complete phrases (two, four or eight chords).
static const std::vector<int>& genreProgressions(int genre){
    static const std::vector<int> progressions[]{
        {4,5,8,11,12,19,27,33,54,59,60,76},
        {2,3,4,8,12,19,29,54,57,59,61,62},
        {0,1,6,7,20,27,65,66,67,68,69,70,71,72,73,94,95,97,101,104,105,109},
        {2,8,11,12,19,22,24,40,51,53,54,58,59,62,63,64,85,86},
        {17,18,28,30,31,34,35,37,74,75,78,79,80,94,95,97},
        {17,28,30,31,33,37,54,58,74,75,76,79,94,101},
        {9,17,18,27,28,31,34,37,67,71,75,78,79,95},
        {0,1,6,7,17,26,35,65,70,72,78,96,112,113,114,115},   /* Afro: + the Afro & Latin vamps */
        {9,21,32,33,4,12,54,57,60,74,76,77,80,75,79},   /* Disco: + Dorian funk */
        {4,6,8,27,28,33,54,56,59,60,76},
        {2,3,19,24,29,12,40,41,46,51,53,54,57,61,85,73,104,67,72},   /* Neo Soul: + Dorian and minor (it was almost always major) */
        {0,6,7,10,20,27,65,67,68,69,70,71,72,91},
        {4,6,9,17,27,28,33,54,56,60,74,76}
    };
    // Latin House uses short harmonic turns (montuno turnarounds, ii-V, the
    // Andalusian cadence); Afro House stays on hypnotic minor and modal vamps.
    static const std::vector<int> latinProgressions{3,4,12,21,22,32,33,49,52,59,74,90,93,116};   // 116: Latin Harmonic, in harmonic minor
    // Techno: one or two minor chords, Phrygian and the Neapolitan (the hypnotic dark of the genre); Electro: the minor
    // anthem turns (i-VI-III-VII and their relatives), not Dance Stabs' major pop
    static const std::vector<int> technoProgressions{1,17,26,35,44,65,70,78,88,92},electroProgressions{6,7,15,18,52,56,60,67,72,86};
    return genre==latinHouseGenre?latinProgressions:genre==technoGenre?technoProgressions:genre==electroHouseGenre?electroProgressions:progressions[engineGenre(genre)];
}
// A song is not one loop: the drop (the chorus) answers the main part with another phrase of the genre in
// the same key, the breakdown takes two of its chords at half the speed, and the build-up's phrase turns
// on the dominant into the drop. Loop genres (Deep, Afro, Chill) keep the main loop in the drop; the
// electronic ones keep one loop everywhere. Sections with chords set by hand stay as they are.
// Each new song gives the keys a character of their own, drawn from the genre's idioms: short stabs, a mid comp,
// chords held long, a high sparkle, low warm chords or an octave riff. The rhythm and the chords already change
// from song to song; without this the keys kept one length and one register in every song of a genre.
static void pianoRole(Project& p,std::uint32_t seed){
    if(isElectronicGenre(p.settings.genre)||p.tracks.empty()||p.tracks[0].locked)return;
    enum Role{stab,comp,held,high,low,octave};
    const auto g=(Genre)normaliseGenre(p.settings.genre);
    std::vector<Role> roles;
    switch(g){
        case Genre::jackinHouse:case Genre::pianoJack:roles={stab,comp,high,octave};break;
        case Genre::pianoHouse:case Genre::ninetiesHouse:roles={stab,comp,high,octave,held};break;
        case Genre::deepHouse:roles={held,comp,low,high};break;
        case Genre::soulful:case Genre::gospel:roles={comp,held,high,low};break;
        case Genre::ukGarage:roles={stab,comp,high};break;
        case Genre::afroHouse:case Genre::latinHouse:roles={comp,high,held,stab};break;
        case Genre::discoHouse:roles={stab,comp,octave,high};break;
        case Genre::neoSoul:roles={held,comp,low,high};break;
        case Genre::chill:roles={held,low,high};break;
        default:roles={comp,stab,held};break;}
    if(p.settings.vocalsPresent)roles.erase(std::remove(roles.begin(),roles.end(),high),roles.end());   // the singer's range stays free
    auto& e=p.tracks[0].engine;const auto& a=genreSound(p.settings.genre);const int base=g==Genre::chill?67:64;
    auto shape=[&](Role r,double& gate,int& centre,bool& top){top=g==Genre::ninetiesHouse;switch(r){
        case stab:gate=std::max(.12,a.gate*.55);centre=base+3;break;
        case comp:gate=a.gate;centre=base;break;
        case held:gate=std::max(.85,a.gate);centre=base-2;break;
        case high:gate=std::min(.5,a.gate*.8+.05);centre=base+6;break;
        case low:gate=std::max(.6,a.gate);centre=base-6;break;
        case octave:gate=std::max(.18,a.gate*.6);centre=base+3;top=true;break;}};
    // never the character the keys had: a new song sounds new
    size_t at=(size_t)(mix(seed^0x3c6ef372U)%roles.size());
    for(size_t k=0;k<roles.size();++k){double gate=0;int centre=0;bool top=false;shape(roles[(at+k)%roles.size()],gate,centre,top);
        if(std::abs(gate-e.gate)<1e-6&&centre==e.centre&&roles.size()>1)continue;e.gate=gate;e.centre=centre;e.octaveTop=top;break;}
}
// A new song is not always the random riff: about half the time a part plays one of the plugin's own curated
// grooves of the genre (the Piano alone has 200+), so two songs of the same genre no longer share one small
// vocabulary. A regeneration never picks the groove it had. -1: the genre's random generator.
static int curatedGroove(int ti,int genre,std::uint32_t seed,int previous,const std::function<bool(int)>& accept={}){
    // declared: the plugins' curated libraries have no Techno, Electro or Latin category, so those genres never borrow
    // another genre's groove for the keys and the guitar (their engine rows write them); Latin's drums use the drum presets
    if(isElectronicGenre(genre)||(genre==latinHouseGenre && !isDrumTrack(ti)))return -1;
    std::vector<int> pool;
    if(ti==0){const auto& all=sgk::groovePatterns();const std::string cat=sgk::grooveCategories()[(size_t)std::clamp(engineGenre(genre),0,(int)sgk::grooveCategories().size()-1)];
        for(int i=0;i<(int)all.size();++i)if(all[(size_t)i].category==cat)pool.push_back(i);}
    else if(ti==3)pool=fgg::patternsOfCategory(engineGenre(genre));
    else if(isDrumTrack(ti)){const auto& by=fgd::presetsByGenre();const int g=drumGenre(genre);if(g>=0&&g<(int)by.size())pool=by[(size_t)g];}
    if(pool.empty())return -1;
    const auto r=mix(seed^0x6a09e667U);
    if(r%100>=55)return previous>=0?-1:(int)(r%100)<20?pool[(size_t)((r>>8)%pool.size())]:-1;   // after a curated groove, back to the generator; else sometimes a groove anyway
    // the first groove (from a seeded place in the list) that is not the last one and that the caller accepts
    for(size_t k=0;k<pool.size();++k){const int candidate=pool[(size_t)(((r>>8)+k)%pool.size())];if(candidate==previous&&pool.size()>1)continue;if(accept&&!accept(candidate))continue;return candidate;}
    return -1;
}
static void sectionHarmonies(Project& p,std::uint32_t seed){
    const auto& s=p.settings;if(isElectronicGenre(s.genre))return;
    const bool loop=s.genre==deepHouseGenre||s.genre==(int)Genre::afroHouse||s.genre==(int)Genre::chill;
    // The drop starts on the tonic (I or i), so the build-up's dominant resolves; a later drop takes another
    // phrase, so the second chorus is not a copy of the first. A phrase that holds the tonic elsewhere is
    // rotated to start on it.
    const auto& choices=genreProgressions(s.genre);std::vector<Settings> drops;
    auto onTonic=[](Settings a){const int n=std::clamp(a.chordCount,1,8);for(int r=0;r<n;++r)if(a.degrees[(size_t)r]==0&&a.freeChords[(size_t)r]<0){std::rotate(a.degrees.begin(),a.degrees.begin()+r,a.degrees.begin()+n);std::rotate(a.freeChords.begin(),a.freeChords.begin()+r,a.freeChords.begin()+n);return std::optional<Settings>(a);}return std::optional<Settings>();};
    // the answer depends on the question: the main progression enters the choice, so new main chords bring a new chorus
    std::uint32_t mainHash=(std::uint32_t)s.key*31U+(std::uint32_t)s.scale*17U+(std::uint32_t)s.chordCount;for(int i=0;i<8;++i)mainHash=mix(mainHash+(std::uint32_t)(s.degrees[(size_t)i]+1)*131U+(std::uint32_t)(s.freeChords[(size_t)i]+2)*977U);
    if(!loop){const auto first=mix(seed+4111U+mainHash)%choices.size();
        const bool chorus=s.genre==int(Genre::soulful)||s.genre==int(Genre::gospel)||s.genre==int(Genre::neoSoul);
        // Keep the first two chords of a sung-style refrain when the genre
        // offers a different cadence. Otherwise keep the seeded contrast.
        auto develops=[&](const Settings& candidate){
            const auto& firstDrop=drops.front();
            if(firstDrop.chordCount<4 || candidate.chordCount!=firstDrop.chordCount)return false;
            auto sameSlot=[&](int i){return candidate.degrees[i]==firstDrop.degrees[i]
                && candidate.freeChords[i]==firstDrop.freeChords[i];};
            return sameSlot(1) && !sameSlot(candidate.chordCount-1);
        };
        for(size_t n=0;n<choices.size();++n){Settings answer=s;chooseProgression(answer,choices[(first+n)%choices.size()]);answer.key=s.key;
            if(answer.scale!=s.scale||sameHarmony(answer,s)||answer.chordCount<2)continue;const auto tonic=onTonic(answer);if(!tonic||sameHarmony(*tonic,s))continue;   // rotated, it must still contrast with the main part
            if(std::any_of(drops.begin(),drops.end(),[&](const Settings& d){return sameHarmony(d,*tonic);}))continue;
            if(drops.empty()){drops.push_back(*tonic);continue;}
            if(chorus && develops(*tonic)){
                drops.resize(1);
                drops.push_back(*tonic);
                break;
            }
            if(drops.size()==1)drops.push_back(*tonic);
            if(!chorus || drops.front().chordCount<4)break;
        }
    }
    // one phrase only: the later drop keeps it with another cadence (its last chord becomes IV, or vi)
    if(drops.size()==1&&drops.front().chordCount>=3){Settings again=drops.front();const size_t last=(size_t)(again.chordCount-1);again.degrees[last]=again.degrees[last]==3?5:3;again.freeChords[last]=-1;if(!sameHarmony(again,s)&&!sameHarmony(again,drops.front()))drops.push_back(again);}
    const bool found=!drops.empty();
    // Reduce the coming refrain to two slow chords. The midpoint can
    // itself be a tonic reprise. In that case use a contrasting chord
    // from the same phrase. Leave deliberate one-chord vamps alone.
    auto breakPhrase=[&](const Settings& source,int previousRoot){
        Settings result=source;
        const int count=std::clamp(source.chordCount,1,8);
        const int middle=count>=4?2:count-1;
        auto root=[&](int slot){return chordAtBeat(source,source.harmonyOrigin+slot*source.chordSteps*.25+.01).rootPc;};
        const int anchor=root(0);
        int second=middle;
        for(int offset=0;offset<count;++offset){
            const int slot=(middle+offset)%count;
            const int candidate=root(slot);
            if(candidate==anchor)continue;
            second=slot;
            if(candidate!=previousRoot)break;
        }
        result.degrees={source.degrees[0],source.degrees[second],0,0,0,0,0,0};
        result.freeChords={source.freeChords[0],source.freeChords[second],-1,-1,-1,-1,-1,-1};
        result.chordCount=2;
        result.chordSteps=std::min(64,s.chordSteps*2);
        return result;
    };
    Settings build=s;
    // a pedal toward the dominant, not a new progression: IV for half the lift, then V (bVII in Afro and Dorian)
    {build.chordCount=2;build.chordSteps=std::max(16,std::min(64,s.chordSteps*4));build.degrees={3,4,0,0,0,0,0,0};build.freeChords={-1,-1,-1,-1,-1,-1,-1,-1};}
    if(build.chordCount>=2){const size_t last=(size_t)(build.chordCount-1);
        if(s.genre==afroHouseGenre||s.scale==1){build.degrees[last]=6;build.freeChords[last]=10;}   // Afro and Dorian turn on the major bVII (in any scale), not a V7
        else{build.degrees[last]=4;build.freeChords[last]=24+7;}}   // a dominant on the fifth (major V/V7 even in minor, not v)
    auto store=[&](SectionHarmony& h,const Settings& from){h.enabled=true;h.automatic=true;h.key=from.key;h.scale=from.scale;h.chordCount=from.chordCount;h.chordSteps=from.chordSteps;h.degrees=from.degrees;h.freeChords=from.freeChords;h.manualChords.fill(false);};
    // THE VERSE GROWS A SENTENCE: the first verse sings the song's loop, the later ones the loop twice, the second time leaning into its
    // return: the last chord becomes the dominant of the chord that opens it (Gospel and Neo Soul may slide in from a semitone above, and
    // with a major chord to reach the bar before turns too, a ii-V). Not where the style lives on a long still chord (Deep, Chill, Afro)
    // or already has its own turn (Latin), nor where the loop ends on that dominant already.
    const auto grown=[&]()->std::optional<Settings>{
        const int n=std::clamp(s.chordCount,1,8);const int size=n<=4?2*n:n;if(loop||s.genre==latinHouseGenre||n<2||s.chordSteps*size>128)return std::nullopt;   // (a loop of five chords or more is a sentence already: only its last chord turns)
        const auto at=[&](int slot){return chordAtBeat(s,s.harmonyOrigin+slot*s.chordSteps*.25+.01);};const auto home=at(0),last=at(n-1);const int fifth=(home.rootPc+7)%12;
        if(last.rootPc==fifth&&last.third==4)return std::nullopt;Settings out=s;out.chordCount=size;for(int i=0;i<size;++i){out.degrees[(size_t)i]=s.degrees[(size_t)(i%n)];out.freeChords[(size_t)i]=s.freeChords[(size_t)(i%n)];}
        const auto relative=[&](int pc){return ((pc-s.key)%12+12)%12;};const auto dice=mix(seed^0x428a2f98U);const bool rich=s.genre==int(Genre::gospel)||s.genre==int(Genre::neoSoul);
        const bool slide=rich&&dice%3==0&&last.rootPc!=(home.rootPc+1)%12;out.freeChords[(size_t)(size-1)]=24+relative(slide?home.rootPc+1:fifth);
        if(rich&&!slide&&n>=4&&home.third==4&&(dice>>8)%2==0)out.freeChords[(size_t)(size-2)]=12+relative(home.rootPc+2);
        return out;}();
    // A LOOP STYLE DEVELOPS SLOWLY (Deep, Chill): its last drop plays the loop twice and changes one chord, the last of the second time, for
    // the one a third away that shares two of its tones. Everything the ear holds on to stays; the harmony has moved.
    const auto turned=[&]()->std::optional<Settings>{
        const int n=std::clamp(s.chordCount,1,8);if(!loop||s.genre==afroHouseGenre||n<2||n>4||s.chordSteps*n*2>128)return std::nullopt;Settings out=s;out.chordCount=2*n;
        for(int i=0;i<2*n;++i){out.degrees[(size_t)i]=s.degrees[(size_t)(i%n)];out.freeChords[(size_t)i]=s.freeChords[(size_t)(i%n)];}
        const auto at=[&](const Settings& x,int slot){return chordAtBeat(x,x.harmonyOrigin+slot*x.chordSteps*.25+.01);};const auto last=at(s,n-1);const auto dice=mix(seed^0xb5c0fbcfU);
        for(int step:{dice%2?5:2,dice%2?2:5}){Settings trial=out;trial.degrees[(size_t)(2*n-1)]=(s.degrees[(size_t)(n-1)]+step)%7;trial.freeChords[(size_t)(2*n-1)]=-1;const auto ch=at(trial,2*n-1);
            if(ch.fifth!=7||ch.rootPc==last.rootPc||ch.rootPc==at(s,0).rootPc||(n>1&&ch.rootPc==at(s,n-2).rootPc))continue;return trial;}
        return std::nullopt;}();
    int finalDrop=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop)finalDrop=k;int loopDrops=0;
    int dropIndex=0,previousBreakRoot=-1,verses=0;
    for(auto& section:p.sections){auto& h=section.harmony;if(h.enabled&&!h.automatic)continue;h.enabled=false;h.automatic=false;   /* the user's own section chords stay */
        if(section.type==Section::drop&&found)store(h,drops[(size_t)(dropIndex++)%drops.size()]);
        else if(section.type==Section::drop&&turned&&loopDrops++>0&&finalDrop>=0&&&section==&p.sections[(size_t)finalDrop]&&section.bars*16>=turned->chordCount*turned->chordSteps)store(h,*turned);
        else if(section.type==Section::breakdown){
            const auto& source=found?drops[size_t(dropIndex)%drops.size()]:s;
            const auto phrase=breakPhrase(source,loop?-1:previousBreakRoot);
            store(h,phrase);
            previousBreakRoot=chordAtBeat(phrase,phrase.harmonyOrigin+phrase.chordSteps*.25+.01).rootPc;
        }else if(section.type==Section::buildup&&s.chordCount>=2)store(h,build);
        else if(section.type==Section::main&&verses++>0&&grown&&section.bars*16>=grown->chordCount*grown->chordSteps)store(h,*grown);
    }
}
void newSongHarmony(Project& p,std::uint32_t seed) {
    auto& s=p.settings;const auto before=s;
    if(isElectronicGenre(s.genre)){
        s.key=(before.key+1+(int)(mix(seed+907U)%11))%12;applyElectronicHarmony(s,seed);return;
    }
    // Complete genre phrases avoid the unrelated modal/diminished turns of an
    // unrestricted walk. All these library entries contain two, four or eight
    // chords, so automatic dance forms retain their phrase boundaries.
    const auto& choices=genreProgressions(s.genre);
    const auto first=mix(seed+701U)%choices.size();
    for(size_t i=0;i<choices.size();++i) {
        chooseProgression(p,choices[(first+i)%choices.size()]);
        if(s.chordCount==4&&mix(seed+349U)%3==0){
            const auto opening=chordAtBeat(s,0);const auto at=mix(seed+503U)%choices.size();
            for(size_t n=0;n<choices.size();++n){auto answer=s;chooseProgression(answer,choices[(at+n)%choices.size()]);
                if(answer.scale!=s.scale||answer.chordCount!=4||sameHarmony(answer,s))continue;
                const auto anchor=chordAtBeat(answer,0);
                if(anchor.rootPc!=opening.rootPc||anchor.third!=opening.third||anchor.fifth!=opening.fifth)continue;
                // An eight-chord A/B phrase returns to the same harmonic anchor
                // and develops it with another complete, compatible four-chord line.
                for(int slot=0;slot<4;++slot){s.degrees[(size_t)slot+4]=answer.degrees[(size_t)slot];s.freeChords[(size_t)slot+4]=answer.freeChords[(size_t)slot];}
                s.chordCount=8;break;
            }
        }
        if(!sameHarmony(s,before))break;
    }
    s.chordSteps=genreChordSteps(s.genre);   // every genre sets its harmonic rhythm: a Deep song's two-bar chords never leak into the next genre
    // Exclude the current key: a new take must audibly move its tonal centre.
    s.key=(before.key+1+(int)(mix(seed+907U)%11))%12;
    // Five to seven lines a genre (three or four before: the bass barely changed from song to song), all idiomatic:
    // Piano House, Soulful, Deep, Gospel, Jackin', Jackin' Piano, Garage, Afro, Disco, '90s, Neo Soul, Chill, Dance
    static const std::vector<int> bassLines[]{
        {8,12,13,9,17,20}, {10,11,23,2,17,7}, {7,16,17,8,9}, {10,11,23,2,3}, {13,14,22,4,6,9},
        {8,12,13,14,9,22}, {9,18,19,8,17}, {8,15,24,25,9}, {0,1,2,3,20,21,22},   /* Afro: offbeat, its own groove, Afro Syncopation, Afro Tresillo, the garage skip (lines that leave the kicks free) */
        {8,12,13,0,20,14}, {4,5,10,23,6,17,2}, {7,16,17,8,23}, {8,12,13,14,0,19},
        {16,7,13,8,12}, {12,19,21,22,4}   /* Techno: the sub held and the rolling root; Electro: octaves, the arpeggio, the 16ths */
    };
    static const std::vector<int> latinBass{2,9,12};   // root/fifth/octave anticipations, no boogie or gospel walks
    const auto& bass=s.genre==latinHouseGenre?latinBass:bassLines[s.genre==technoGenre?13:s.genre==electroHouseGenre?14:engineGenre(s.genre)];
    auto at=mix(seed+1103U)%bass.size();
    if(sgk::bassModeForLine(bass[at])==s.bassMode)at=(at+1)%bass.size();
    s.bassMode=sgk::bassModeForLine(bass[at]);
}
}
// A layout operation: reuse the existing takes, including silence. Never call
// the generators here. Work on a copy so locks/resource limits fail atomically.
bool rearrangeSong(Project& project,std::uint32_t seed){
    if(project.sections.empty())return false;
    for(const auto& t:project.tracks){if(t.locked)return false;for(const auto& c:t.clips)if(c.locked)return false;}
    auto plan=project;plan.tracks.resize(trackCount);
    for(auto& t:plan.tracks){t.freeTimeline=false;t.clips.clear();}
    arrangeSongVariant(plan,freshFormVariant(project,seed));varyForm(plan,seed);
    // Reusing MIDI must not shorten an already clean DJ outro into its harmonic
    // portion. Preserve factory mix passages at their original lengths.
    if(factoryForm(project,project.settings.genre)&&project.sections.front().type==Section::intro&&project.sections.back().type==Section::outro){plan.sections.front().bars=project.sections.front().bars;plan.sections.back().bars=project.sections.back().bars;}
    // Vary against the current form too, rather than occasionally choosing the
    // same layout again on a repeated press.
    bool identical=plan.sections.size()==project.sections.size();
    for(size_t s=0;identical&&s<plan.sections.size();++s)identical=plan.sections[s].type==project.sections[s].type&&plan.sections[s].bars==project.sections[s].bars;
    if(identical)plan.sections.back().bars=plan.sections.back().bars<=112?plan.sections.back().bars+16:plan.sections.back().bars-16;
    fitFormToTarget(plan);chooseDropGaps(plan,seed);
    std::vector<size_t> source;
    for(size_t s=0;s<plan.sections.size();++s){std::vector<size_t> matches;
        for(size_t old=0;old<project.sections.size();++old)if(project.sections[old].type==plan.sections[s].type)matches.push_back(old);
        if(matches.empty())for(size_t old=0;old<project.sections.size();++old)if(project.sections[old].type==Section::main||project.sections[old].type==Section::drop)matches.push_back(old);
        source.push_back(matches.empty()?std::min(s,project.sections.size()-1):matches[(size_t)(mix(seed+(std::uint32_t)s*97u)%matches.size())]);
    }
    auto next=project;
    if(!next.foldFreeTracks())return false;
    const auto folded=next.tracks;
    next.sections=plan.sections;
    auto remap=[&](VolumeAutomation& target,const VolumeAutomation& original)->bool{
        if(original.points.empty())return true;
        // Time-scale the source section's envelope, keeping curved segments.
        // An explicit last tick isolates discontinuities between reused sections.
        const bool enabled=original.enabled;auto curve=original;curve.enabled=true;target.points.clear();
        for(size_t s=0;s<source.size();++s){const double from=project.sectionStart((int)source[s]),until=project.sectionStart((int)source[s]+1),to=next.sectionStart((int)s),end=next.sectionStart((int)s+1),scale=(end-to)/(until-from);
            std::vector<double> cuts{from};for(const auto& point:curve.points)if(point.beat>from&&point.beat<until)cuts.push_back(point.beat);cuts.push_back(until);
            for(size_t c=0;c+1<cuts.size();++c){const double a=cuts[c],b=cuts[c+1],v=curve.valueAt(a),last=curve.valueAt(std::nextafter(b,a)),middle=curve.valueAt((a+b)*.5);
                const double bend=std::abs(last-v)>1.e-12?std::clamp(4.*(middle-(v+last)*.5)/(last-v),-1.,1.):0.;
                target.points.push_back({to+(a-from)*scale,v,bend});
            }
            target.points.push_back({s+1==source.size()?end:end-1./960.,curve.valueAt(std::nextafter(until,from)),0});
            if(target.points.size()>16384)return false;
        }
        target.enabled=enabled;return true;
    };
    size_t notes=0;
    for(size_t t=0;t<next.tracks.size();++t){auto& track=next.tracks[t];const bool wasFree=project.tracks[t].freeTimeline;const auto& old=wasFree?folded[t]:project.tracks[t];
        if(!track.freeTimeline){track.clips.clear();for(size_t s=0;s<source.size();++s){Clip clip;if(source[s]<old.clips.size())clip=old.clips[source[s]];
                const double duration=next.sections[s].bars*4.;
                const double previous=wasFree?project.sectionStart((int)source[s]+1)-project.sectionStart((int)source[s]):project.clipLength((int)t,(int)source[s]);
                if(!(previous>1./960.))return false;
                if(duration!=previous&&!resizedLoop(clip,previous,duration))return false;
                clip.span=0;clip.position=0;clip.role=(int)next.sections[s].type;track.clips.push_back(std::move(clip));
            }
            if(!remap(track.volume,old.volume)||!remap(track.panAutomation,old.panAutomation))return false;
            for(size_t lane=0;lane<track.parameters.size();++lane)if(!remap(track.parameters[lane].curve,old.parameters[lane].curve))return false;
        }
        for(const auto& clip:track.clips){notes+=clip.notes.size()+clip.loopSource.size();if(notes>2000000)return false;}
    }
    if(!remap(next.masterAutomation,project.masterAutomation)||!remap(next.tempoAutomation,project.tempoAutomation))return false;
    for(int rack:{masterEffectTrack,returnEffectTrack,returnEffectTrack+1}){
        auto& target=next.effectTarget(rack).parameters;const auto& original=project.effectTarget(rack).parameters;
        for(size_t lane=0;lane<target.size();++lane)if(!remap(target[lane].curve,original[lane].curve))return false;
    }
    next.loopStart=0;next.loopEnd=next.length();next.normalise();project=std::move(next);return true;
}

// A free MIDI clip may cross independently harmonised sections. Partition only
// editable generated material; loop sources keep their period and phase through
// the normal timeline slice operation. Work on a copy so resource limits cannot
// leave a partially split selection behind.
static int partitionHarmonyClips(Project& p,Scope scope,int track,int section){
    struct Cut{int track,index;double beat;bool loop;};std::vector<Cut> cuts;
    for(int ti=(int)p.tracks.size()-1;ti>=0;--ti){const auto& t=p.tracks[(size_t)ti];
        if((!isHarmonicTrack(t.kind)&&!(t.vocalChops&&t.instrument=="internal"))||!t.freeTimeline||t.locked)continue;
        for(int ci=(int)t.clips.size()-1;ci>=0;--ci){const auto& c=t.clips[(size_t)ci];
            if(c.audioOffset>=0||!editableTake(p,scope,track,section,ti,ci))continue;
            const double begin=p.clipStart(ti,ci),end=begin+p.clipLength(ti,ci);
            for(int si=(int)p.sections.size()-1;si>0;--si){const double at=p.sectionStart(si);if(at<=begin+1./960.||at>=end-1./960.)continue;
                const auto a=resolveSectionHarmony(p,si-1),b=resolveSectionHarmony(p,si);
                if(a.key!=b.key||a.scale!=b.scale||a.chordSteps!=b.chordSteps||!sameHarmony(a,b))cuts.push_back({ti,ci,at,c.loopLength>0});
            }
        }
    }
    if(cuts.empty())return -1;
    auto edited=p;int lastClip=scope==Scope::clip?section:-1;
    for(const auto& cut:cuts){if(edited.splitClip(cut.track,cut.index,cut.beat)<0)throw std::length_error("Cannot partition the generated harmony selection");if(!cut.loop)for(int ci:{cut.index,cut.index+1}){auto& c=edited.tracks[(size_t)cut.track].clips[(size_t)ci];c.loopLength=c.loopPhase=0;c.loopSource.clear();}if(scope==Scope::clip)++lastClip;}
    // Keep track/engine references held by the inspector valid.
    std::vector<bool> changed(p.tracks.size());for(const auto& cut:cuts)changed[(size_t)cut.track]=true;
    for(size_t ti=0;ti<changed.size();++ti)if(changed[ti])p.tracks[ti].clips=std::move(edited.tracks[ti].clips);
    return lastClip;
}
static void generateNotes(Project& p,Scope scope,int track,int section,std::uint32_t seed,int lastClip=-1);
static void randomiseAutomationRange(Project&,Scope,int,int,std::uint32_t,int,double);
// The string engine renders one arrangement per harmony, so a new take used to return the
// same notes. Each take now chooses a register, a voicing (full, without the top, bottom or
// inner voices) and a bowing for long chords. Pitch classes never change.
// A genre has few written drum grooves, so a single lane often came back identical. Each
// take adds its own small ornaments on top of the groove: the kick may push into the next
// phrase, the other lanes get one or two quiet ghost hits every two bars. Nothing the groove wrote
// is removed: downbeats, backbeat and four-on-the-floor stay where they are.
static void ornamentDrumTake(Clip& clip,int track,double beats){
    const int lane=track-4;if(lane==12||clip.notes.size()<2)return;   // lane 12 is the crash
    const auto h=mix(clip.seed^(0x2545f491U+(std::uint32_t)lane*0x9e3779b1U));
    const auto occupied=[&](double at){return std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){return std::abs(n.start-at)<.1;});};
    const Note model=clip.notes.front();std::vector<Note> added;
    if(lane==0){
        // Only complete four-on-the-floor bars at a phrase end take a push.
        const int choice=(int)(h%4);if(choice==0)return;
        for(double bar=28;bar+4<=beats+1e-9;bar+=32){int floor=0;for(const auto& n:clip.notes)if(n.start>=bar-1e-6&&n.start<bar+4&&std::abs(n.start-std::round(n.start))<.05)++floor;if(floor<4)continue;
            for(double at:{choice!=2?bar+3.5:-1.,choice>=2?bar+2.75:-1.})if(at>=0&&!occupied(at)){auto n=model;n.start=at;n.velocity=std::clamp(model.velocity-22,1,127);added.push_back(n);}}
    }else{
        const int mode=(int)(h%4);if(mode==0)return;
        for(double bar=0;bar+8<=beats+1e-9;bar+=8){const auto r=h;   // the same ornament every two bars: a groove, not noise
            for(int ghost=0;ghost<(mode==3?2:1);++ghost){const double at=bar+(double)((r>>(ghost*5))%8)+.5;   // the straight offbeat eighths: no swung sixteenth is touched
                if(!occupied(at)&&at<beats){auto n=model;n.start=at;n.length=std::min(model.length,.2);n.velocity=std::clamp(38+(int)((r>>12)%18),1,127);added.push_back(n);}}
        }
    }
    clip.notes.insert(clip.notes.end(),added.begin(),added.end());std::stable_sort(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
}
// Some accompaniment voicings add fixed colour tones (a major 9th, a minor 7th) whatever the
// key: over a Phrygian or Mixolydian chord they land outside both the chord and the scale,
// and as held or on-beat notes they sound wrong. Those move to the nearest chord or scale
// tone; short off-beat passing and blue notes are left alone.
static void fitSustainedTensions(Clip& clip,const Project& p,int section,double clipStart,double period){
    const auto s=activeHarmony(p,section);const auto& scale=sgk::scaleIntervals(s.scale);
    const auto fits=[&](int pitch,const sgk::Chord& chord){const int pc=((pitch-s.key)%12+12)%12,rel=((pitch-chord.rootPc)%12+12)%12;
        if(std::find(scale.begin(),scale.end(),pc)!=scale.end()||rel==0)return true;
        for(int iv:{chord.third,chord.fifth,chord.seventh,chord.ninth,chord.eleventh,chord.thirteenth,chord.sixth})if(iv>=0&&iv%12==rel)return true;return false;};
    bool changed=false;
    for(auto& n:clip.notes){if(n.length<.5&&!(n.length>=.25&&std::abs(n.start-std::round(n.start))<.05))continue;
        const double wrapped=period>0&&clip.loopPhase>0?std::fmod(n.start-clip.loopPhase+period*2,period):n.start;const auto chord=chordAtBeat(s,clipStart+wrapped);
        if(fits(n.pitch,chord))continue;
        for(int step:{-1,1,-2,2})if(n.pitch+step>=0&&n.pitch+step<=127&&fits(n.pitch+step,chord)){n.pitch+=step;changed=true;break;}}
    if(!changed)return;
    // A moved tone may now double another voice of the same chord: keep one.
    std::stable_sort(clip.notes.begin(),clip.notes.end(),byStartPitch);
    clip.notes.erase(std::unique(clip.notes.begin(),clip.notes.end(),[](const Note& a,const Note& b){return a.pitch==b.pitch&&std::abs(a.start-b.start)<1./64.;}),clip.notes.end());
}
// NEW FEEL: another performance of the same notes. Each attack (a chord moves as one) gets
// its own small timing offset and dynamics; pitches, order and lengths stay as written.
static void applyFeelSeed(Clip& clip,std::uint32_t feelSeed,double humanize){
    if(clip.notes.empty())return;const double amount=std::clamp(std::max(humanize,.25),0.,1.);
    const double reach=.006+.018*amount;const int accent=(int)std::lround(5+9*amount);
    std::stable_sort(clip.notes.begin(),clip.notes.end(),byStartPitch);
    // Notes closer than a sixteenth-triplet (a chord, a grace note and its target) move together.
    double groupStart=-1,last=-1,offset=0,previousMoved=-1;int groupVelocity=0;std::uint32_t r=0;
    for(size_t i=0;i<clip.notes.size();++i){auto& n=clip.notes[i];
        if(groupStart<0||n.start-last>1./12.){groupStart=n.start;r=mix(feelSeed^(std::uint32_t)std::lround(n.start*960.)*0x9e3779b1U);
            offset=((double)(r&0xffff)/65535.-.5)*2.*reach;groupVelocity=(int)((r>>16)%(unsigned)(2*accent+1))-accent;
            // Never let a group reach the one before it: the order of attacks stays as written.
            if(previousMoved>=0)offset=std::max(offset,previousMoved+1./32.-n.start);}
        last=n.start;
        const double end=n.start+n.length,moved=std::max(0.,n.start+offset);n.start=moved;n.length=std::max(1./64.,end-moved);previousMoved=std::max(previousMoved,moved);
        n.velocity=std::clamp(n.velocity+groupVelocity+(int)(mix(r+(std::uint32_t)i)%5)-2,1,127);}
}
static void varyStringsTake(Clip& clip){
    if(clip.notes.empty())return;
    const auto v=mix(clip.seed^0x7f4a7c15U);const int registerChoice=(int)(v%3);int voicing=(int)((v>>4)%4);const int bowing=(int)((v>>9)%4);   // sustained, bowed again halfway, with a breath, half length
    int low=127,high=0;for(const auto& n:clip.notes){low=std::min(low,n.pitch);high=std::max(high,n.pitch);}
    const int shift=registerChoice==1&&high+12<=96?12:registerChoice==2&&low-12>=36?-12:0;
    std::vector<std::vector<Note>> chords;
    for(size_t i=0;i<clip.notes.size();){
        size_t j=i;while(j<clip.notes.size()&&std::abs(clip.notes[j].start-clip.notes[i].start)<1./32.)++j;
        chords.emplace_back(clip.notes.begin()+(long)i,clip.notes.begin()+(long)j);std::stable_sort(chords.back().begin(),chords.back().end(),[](const Note& a,const Note& b){return a.pitch<b.pitch;});i=j;
    }
    const auto reduce=[](std::vector<Note> chord,int mode){
        if(chord.size()>=3){if(mode==1)chord.pop_back();else if(mode==2)chord.erase(chord.begin());else if(mode==3)chord={chord.front(),chord.back()};}
        return chord;};
    const auto pitches=[](const std::vector<Note>& chord){std::vector<int> p;for(const auto& n:chord)p.push_back(n.pitch);return p;};
    // A thinner voicing must never hide a chord change behind common tones.
    for(size_t k=1;voicing!=0&&k<chords.size();++k)if(pitches(chords[k])!=pitches(chords[k-1])&&pitches(reduce(chords[k],voicing))==pitches(reduce(chords[k-1],voicing)))voicing=0;
    std::vector<Note> out;
    for(const auto& full:chords)for(auto n:reduce(full,voicing)){n.pitch+=shift;
        if(bowing==1&&n.length>=4){const double half=std::floor(n.length*.5);auto second=n;second.start+=half;second.length=n.length-half;second.velocity=std::max(1,n.velocity-8);n.length=half;out.push_back(n);out.push_back(second);}
        else{if(n.length>=2)n.length*=bowing==2?.75:bowing==3?.5:1.;out.push_back(n);}}
    std::stable_sort(out.begin(),out.end(),byStartPitch);clip.notes=std::move(out);
}
// Compare the audible entry and its phrase, rather than the distant turnaround.
// No velocity, octave/transposition or sub-sixteenth timing can count as variety.
static std::vector<std::pair<int,int>> primaryGuitarPhrase(const Clip& clip,double at=-1){
    std::vector<std::pair<int,int>> result;if(clip.notes.empty())return result;
    const double from=at>=0?at:std::floor(clip.notes.front().start/4)*4,to=std::max(from+4,std::min(from+16,28.));
    // pitch classes: a humanized strum reorders a chord's attacks and the band passes move single notes an octave, neither is a new phrase
    for(const auto& note:clip.notes){if(note.start<from)continue;if(note.start>=to)break;if(note.length<1./64.)continue;if(std::fmod(note.start-from+.125,4.)>=2.125)continue;result.emplace_back((int)std::lround((note.start-from)*4),note.pitch%12);}   // the first half of each bar: under the lead the second half becomes a held chord
    std::stable_sort(result.begin(),result.end());result.erase(std::unique(result.begin(),result.end()),result.end());return result;
}
static std::uint32_t freshGuitarMotif(const Project& p,int index,std::uint32_t seed,std::uint32_t performance){
    const auto& previous=p.tracks[3].clips[(size_t)index];const auto old=primaryGuitarPhrase(previous);
    if(old.empty()||performance==1||(previous.loopLength>32&&previous.loopPhase>0))return seed;
    auto probe=p;
    // Keep form, harmony and instrument settings, but discard unrelated MIDI.
    // Candidate work is limited to an eight-bar source and sixteen family draws.
    for(auto& t:probe.tracks)for(auto& c:t.clips){c.notes.clear();c.loopSource.clear();}
    auto& track=probe.tracks[3];track.engine.pattern=-1;track.engine.riffSeed=0;
    auto& clip=track.clips[(size_t)index];clip.span=std::min(32.,p.clipLength(3,index));if(clip.loopLength>32)clip.loopLength=32;
    for(unsigned attempt=0;attempt<16;++attempt){const auto candidate=attempt?mix(seed+attempt*0x9e3779b9U):seed;
        clip.seed=performance;clip.motifSeed=candidate;clip.notes.clear();clip.loopSource.clear();
        generateNotes(probe,Scope::clip,3,index,0);
        const auto next=primaryGuitarPhrase(clip,std::floor(previous.notes.front().start/4)*4);if(!next.empty()&&next!=old)return candidate;   // the same bars: a late entry (the mix builds in) compared with bar 1 always differed
    }
    return seed;
}


// Guitar and lead share the piano's section colour. Their engines only have a few
// chord types, so each piano chord is reduced to the nearest one that does not
// put a third against a sus, or a natural 9 against b9/#9.
fgg::Chord bandChord(int key,int scale,int degree,int free,sgk::Extension ext){
    sgk::Chord c;
    if(free>=0){sgk::GrooveSettings g;g.keyRoot=key;g.scale=scale;g.extension=ext;g.progressionLength=1;g.freeChords[0]=free;g.progression[0]=0;c=sgk::GrooveEngine::chordForSlot(g,0);}
    else c=sgk::buildChord(key,scale,degree,ext);
    using T=fgg::ChordType;int type=(int)T::major;
    if(c.suspended)type=(int)T::sus4;
    else if(c.sixth>=0&&c.seventh<0&&c.third==4&&c.fifth==7)type=(int)T::sixNine;
    else if(c.third==3&&c.fifth==6)type=(int)(c.seventh==9?T::dim7:c.seventh==10?T::halfDim:T::dim);
    else if(c.third==4&&c.fifth==8)type=(int)T::aug;
    else if(c.third==3&&c.seventh==11)type=(int)T::mMaj7;
    else if(c.third==3&&c.eleventh==5)type=(int)T::m11;
    else if(c.third==4&&c.seventh==10&&c.thirteenth==9&&c.ninth!=1&&c.ninth!=3)type=(int)T::dom13;
    else if(c.third==3)type=c.seventh<0?(int)T::minor:(c.ninth==2?(int)T::m9:(int)T::m7);
    else if(c.seventh<0)type=(int)T::major;
    else if(c.seventh==11)type=c.ninth==2?(int)T::maj9:(int)T::maj7;
    else if(c.seventh==10)type=(int)(c.ninth==1?T::dom7b9:c.ninth==2?T::dom9:T::dom7);
    // The band chord must be a subset of what the piano plays: a type that adds a tone the piano
    // does not have (a b7 under a sus without seventh, a #11 under a diatonic 11) clashes. Keep
    // the type above when it fits, else the fullest type made only of the piano's tones.
    unsigned piano=1u;for(int i=0;i<c.tones.size;++i)piano|=1u<<(unsigned)(((c.tones[i])%12+12)%12);
    auto bitsIn=[](unsigned m){int n=0;for(;m;m&=m-1)++n;return n;};auto extra=[&](int t){return bitsIn(fgg::chordTypeMask(t)&~piano);};
    // When no type on the root fits (a sus chord with a major seventh), an upper triad made only
    // of the piano's tones takes its place (G major over C sus maj7).
    int root=c.rootPc;
    if(extra(type)>0){int best=type,score=-100000;
        for(int shift=0;shift<12;++shift)for(int t=0;t<fgg::numChordTypes;++t){unsigned m=fgg::chordTypeMask(t);m=((m<<(unsigned)shift)|(m>>(unsigned)(12-shift)))&0xfffu;
            const int value=10*bitsIn(m&piano)-100*bitsIn(m&~piano)-(shift?15:0)+(!shift&&c.third>=0&&((m>>(unsigned)c.third)&1u)?5:0);
            if(value>score){score=value;best=t;root=(c.rootPc+shift)%12;}}
        type=best;}
    return {root,type};
}
// Every section that follows a filled one gets a crash on its first beat: each
// section is rendered on its own, so the fill on the last bar had no answer.
// The note is inserted in order (not appended) and replaces any crash already on
// that beat, so rebuilding with the stored seeds produces exactly the same clip.
static void addSectionCrashes(Project& p,Scope scope,int track,int section){
    constexpr int crashLane=12;
    for(int ti=4;ti<(int)p.tracks.size();++ti){
        auto& t=p.tracks[(size_t)ti];
        if(!isDrumTrack(ti)||ti-4!=crashLane||t.locked)continue;
        if(!t.engine.afterFill)continue;
        for(int si=1;si<(int)p.sections.size();++si){
            const double beat=p.sectionStart(si);
            // Works for the fixed form and for tracks detached by timeline edits:
            // find the clip that actually covers the downbeat.
            for(size_t ci=0;ci<t.clips.size();++ci){
                auto& clip=t.clips[ci];
                if(!editableTake(p,scope,track,section,ti,(int)ci))continue;
                const double start=p.clipStart(ti,(int)ci);
                const double length=p.clipLength(ti,(int)ci);
                if(beat<start||beat>=start+length)continue;
                const double at=beat-start;
                clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),
                    [at,crashLane](const Note& n){return n.lane==crashLane&&std::abs(n.start-at)<1./16.;}),clip.notes.end());   // also a humanized crash a few ms off the downbeat: one hit, not a flam
                const auto place=std::upper_bound(clip.notes.begin(),clip.notes.end(),at,
                    [](double value,const Note& n){return value<n.start;});
                const double gate=std::min(defaultDrumNoteLength(ti),length-at);
                clip.notes.insert(place,{at,gate,fgd::defaultNote(crashLane),110,crashLane});
                break;
            }
        }
    }
}
// Into a drop, genres whose build-up has no snare roll still rise: over the last two bars before the
// stop (or the drop) a percussion riser speeds up and grows, in the genre's own voice: congas for
// Afro and Latin, toms for Soulful, Gospel, Disco and Neo Soul, a soft shaker for Deep and Chill.
// Repeated drops alternate the figure (eighths into sixteenths, or a steady sixteenth swell), so no
// two transitions sound the same. Never over a roll the user asked for; grid-locked; the stop
// before the drop (applied afterwards) keeps its silence.
static void preDropRisers(Project& p,Scope scope,int track,int section,int lastClip=-1){
    const auto g=(Genre)p.settings.genre;if(isElectronicGenre(p.settings.genre)||genreProfile(p.settings.genre).rollingBuild)return;
    const int ti=g==Genre::afroHouse||g==Genre::latinHouse?13:g==Genre::deepHouse||g==Genre::chill?11:g==Genre::soulful||g==Genre::gospel||g==Genre::discoHouse||g==Genre::neoSoul?15:-1;
    if(ti<0||ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked||p.tracks[(size_t)ti].mute)return;
    const bool soft=ti==11;int occurrence=0;
    for(int si=0;si+1<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(p.sections[(size_t)si+1].type!=Section::drop||sec.snareRoll||sec.bars<4)continue;
        if(sec.type!=Section::buildup&&!(sec.type==Section::main&&sec.bars>=16)){++occurrence;continue;}
        const double finish=p.sectionStart(si+1)-std::max(0,sec.dropGap),from=finish-8.;const bool accelerate=occurrence++%2==0;
        auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.audioOffset>=0||c.loopLength>0)continue;
            const double start=p.clipStart(ti,(int)ci),length=p.clipLength(ti,(int)ci);const double a=std::max(0.,from-start),b=std::min(length,finish-start);if(b<=a)continue;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=a-1./32.&&n.start<b;}),c.notes.end());
            const double swing=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);   // the swing this clip's drums play
            for(double at=a;at<b-1e-6;){const double done=(start+at-from)/8.,step=accelerate?(done<.5?.5:.25):.25;
                const bool upbeat=((long long)std::llround((start+at)*4)&1)!=0;const double when=std::min(b-1./64.,at+(upbeat?swing:0.));
                const int base=fgd::defaultNote(ti-4);
                int pitch=base;
                int velocity=(int)std::lround((soft?38:52)+(soft?34:58)*done+(upbeat?-6:0));
                if(g==Genre::afroHouse){
                    // The shaker owns the offbeat. Answer on either side of it, with
                    // a muted touch between open strokes and air before the pickup.
                    const int cell=(int)std::lround((start+at-from)*4)%8;
                    const bool reply=(mix(p.settings.seed+(unsigned)si)^unsigned(done*4))&1u;
                    if(step==.25&&cell==(reply?6:2)){at+=step;continue;}
                    const bool open=step==.5?cell%4==0:cell==(reply?1:3)||cell==(reply?5:7);
                    pitch=base+(open?(reply?1:-1):0);
                    velocity=(int)std::lround((open?68:35)+(open?37:21)*done);
                }else if(g==Genre::latinHouse){
                    // Leave the rim its clave. Answer the tumbao push with a pair
                    // of lighter touches, opening the last eighth of each bar.
                    const int cell=(int)std::lround((start+at)*4)%16;
                    if(step==.25&&(cell%4==0||cell==7||cell==13)){at+=step;continue;}
                    const bool open=cell==6||cell==14;
                    pitch=base+(open?1:upbeat?-1:0);
                    velocity=(int)std::lround((open?84:upbeat?38:55)+done*(open?30:22));
                }
                c.notes.push_back({when,std::min(step*.6,b-when),std::clamp(pitch,0,127),std::clamp(velocity,1,127),ti-4});at+=step;}
            tidyNotes(c,length);}}
}
static void transitionMacros(Project& p,Scope scope,int track,int section,int lastClip=-1){for(int si=0;si+1<(int)p.sections.size();++si){if(p.sections[(size_t)(si+1)].type!=Section::drop)continue;const auto& options=p.sections[(size_t)si];const double finish=p.sectionStart(si+1);
    // collisions: under a snare roll no tom fill plays (the roll is the transition's one gesture)
    if(options.snareRoll){const int tt=4+(int)fgd::Lane::tom;if(tt<(int)p.tracks.size()&&!p.tracks[(size_t)tt].locked){auto& tom=p.tracks[(size_t)tt];
        for(size_t ci=0;ci<tom.clips.size();++ci){auto& tc=tom.clips[ci];if(tc.locked||tc.loopLength>0||tc.audioOffset>=0||!editableTake(p,scope,track,section,tt,(int)ci,lastClip))continue;const double ts=p.clipStart(tt,(int)ci);
            tc.notes.erase(std::remove_if(tc.notes.begin(),tc.notes.end(),[&](const Note& n){return ts+n.start>=finish-4-1e-6&&ts+n.start<finish-1e-6;}),tc.notes.end());}}}
    for(int ti:{0,1,4,5,6,16}){auto& t=p.tracks[(size_t)ti];for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];const double start=p.clipStart(ti,(int)ci),length=p.clipLength(ti,(int)ci);if(start>=finish||start+length<=finish-4)continue;if(options.preDropSilence&&(ti==1||ti==4)){const double silence=finish-2-start;c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[silence](const Note& n){return n.start>=silence;}),c.notes.end());for(auto& n:c.notes)n.length=std::min(n.length,std::max(0.,silence-n.start));}if(options.snareRoll&&(ti==5||ti==6)){const double from=std::max(0.,finish-4-start),to=std::min(length,finish-start);c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[from,to](const Note& n){return n.start>=from&&n.start<to;}),c.notes.end());for(double at=from;at<to-1e-6;){const double remaining=to-at,step=remaining>2?.5:remaining>1?.25:.125;c.notes.push_back({at,std::min(step*.7,to-at),fgd::defaultNote(ti-4),std::clamp((int)(65+60*(1-remaining/4)),1,127),ti-4});at+=step;}}if(options.reverseCrash&&ti==16&&t.instrument=="sample"){const double from=std::max(0.,finish-4-start),to=std::min(length,finish-start);if(to>from)c.notes.push_back({from,to-from,t.sampleRoot,105,12,true});}tidyNotes(c,options.preDropSilence&&(ti==1||ti==4)?std::clamp(finish-2-start,0.,length):length);}}}}
// A build-up has to rise: the engines render it as flat as a main section except for the
// snare. Seeded per song and section: the bass usually leaves for the last bar or two, the
// kick sometimes for the last bar. The level never dips: the energy drops with the parts that leave.
static void additiveLift(Project& p,Scope scope,int track,int section,int lastClip,int si);
static void shapeBuildups(Project& p,Scope scope,int track,int section,int lastClip=-1){
    for(int si=0;si+1<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];const bool build=sec.type==Section::buildup,lift=sec.type==Section::main&&sec.bars>=16;   // a form without a build-up: the verse's last eight bars do its job
        if((!build&&!lift)||p.sections[(size_t)(si+1)].type!=Section::drop||sec.bars<2)continue;
        if(build&&sec.bars>=4){additiveLift(p,scope,track,section,lastClip,si);continue;}
        const double finish=p.sectionStart(si+1),begin=lift?finish-32.:p.sectionStart(si),length=finish-begin;const auto r=mix(p.settings.seed^(0x7a3d5c1fU+(std::uint32_t)si*0x85ebca6bU));
        const double bassOut=(r%10)<7?(lift?4.:std::min(8.,std::max(4.,length/4))):0.,kickOut=lift?4.:length<8?0.:((r>>4)%10)<3&&length>=64?16.:((r>>4)%10)<6&&length>=32?8.:4.;   // the kick always leaves before the drop: the last bar, often two, sometimes four
        for(int ti:{1,4}){const double out=ti==1?bassOut:kickOut;if(out<=0||ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.audioOffset>=0||c.loopLength>0)continue;
                const double start=p.clipStart(ti,(int)ci),clipLength=p.clipLength(ti,(int)ci);if(start>=finish||start+clipLength<=begin)continue;
                if(out>0){const double rest=finish-out-start;c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=rest-1./32.&&n.start<finish-start;}),c.notes.end());
                    for(auto& n:c.notes)if(n.start<rest&&n.start+n.length>rest)n.length=std::max(1./64.,rest-n.start);}}}}   /* (the percussion no longer ramps from 0.82: the lift sounded like a fader) */
}
// THE LIFT, built up: in the genres whose build-up the engines rendered as a verse (it started fuller than the drop,
// then thinned, so the drop did not arrive), the section starts at the break's level and adds a part every quarter of
// its length: closed hats and a half-time kick with a held bass pedal; then the percussion; then the clap and the
// four-on-the-floor kick, the hats in 16ths; then the snare roll (quarters, 8ths, 16ths) and the bass in 8ths. The keys
// play chords, quarters then 8ths, that climb in register and velocity, the lead rests until the pickup into the drop,
// open hats wait for the drop. Strings keep their pad.
static void additiveLift(Project& p,Scope scope,int track,int section,int lastClip,int si){
    const auto& sec=p.sections[(size_t)si];const double begin=p.sectionStart(si),finish=p.sectionStart(si+1),length=finish-begin;if(length<16)return;
    const int bars=(int)std::lround(length/4);const double gap=std::max(0,sec.dropGap),stop=finish-gap,lowStop=sec.preDropSilence?std::min(stop,finish-2.):genreProfile(p.settings.genre).rollingBuild?std::min(stop,finish-1.):stop;const auto h=activeHarmony(p,si);   // PRE-DROP SILENCE: kick and bass out for the last two beats
    auto stage=[&](double beat){return std::clamp((int)std::floor((beat-begin)/length*4+1e-9),0,3);};
    auto chordAt=[&](double beat){return chordAtBeat(h,beat+.01);};
    auto edit=[&](int ti,const std::function<void(Clip&,double)>& f){if(ti>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)ti];if(t.locked)return;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=finish-1e-6||at+len<=begin+1e-6)continue;f(c,at);tidyNotes(c,len);}};
    auto clear=[&](Clip& c,double at,double from,double to){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=from-1./32.&&b<to-1./32.;}),c.notes.end());
        for(auto& n:c.notes){const double b=at+n.start;if(b<from&&b+n.length>from)n.length=std::max(1./64.,from-b);}};
    double limit=stop;auto add=[&](Clip& c,double at,double beat,double len,int pitch,int vel,int lane){if(beat<begin-1e-6||beat>=limit-1./32.)return;c.notes.push_back({beat-at,std::max(1./32.,std::min(len,limit-beat)),pitch,std::clamp(vel,1,127),lane});};
    auto drumPitch=[&](int ti){const auto& e=p.tracks[(size_t)ti].engine;return e.midiNote>=0?e.midiNote:fgd::defaultNote(ti-4);};
    auto ramp=[&](double beat,int from,int to){return (int)std::lround(from+(to-from)*std::clamp((beat-begin)/length,0.,1.));};
    const auto genre=Genre(p.settings.genre);
    const bool keepDrums=genre==Genre::jackinHouse || genre==Genre::ukGarage ||
        genre==Genre::neoSoul || genre==Genre::chill || isAfroLatinGenre(p.settings.genre);   // Jackin' lifts keep the jack: the drums stay, the band builds
    // THE LIFT'S ARCHETYPE, per song and section, for the whole band: the chord ladder; a preview of the drop's own riff
    // (keys and bass); or the drop-out (held chords that climb, then two bars of only roll and pickup: the keys, the
    // bass and the kick leave them). Jackin' styles keep the jacked ladder.
    const bool jackLift=genre==Genre::jackinHouse||genre==Genre::pianoJack;
    const int archetype=jackLift?0:(int)(mix(p.settings.seed^(0x2f6b1d3aU+(std::uint32_t)si*0x9e3779b9U))%3);
    // the parts that wait: before their stage they rest; open hats and the lead's own line wait for the drop
    const int wait[]{-1,-1,-1,2,-1,-1,2,1,-1,4,1,1,1,1,1,1};   // tracks 0..15: guitar from the third stage, clap the third, rim and percussion the second
    for(int ti=0;ti<16;++ti){if(wait[ti]<0||(keepDrums&&ti>=4))continue;const int w=wait[ti];edit(ti,[&](Clip& c,double at){
        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=begin-1./32.&&b<finish-1./32.&&stage(b)<w;}),c.notes.end());});}
    // clap on two and four once it enters, if the engine gave it none
    if(!keepDrums)edit(6,[&](Clip& c,double at){const double from=begin+length/2;if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return at+n.start>=from-1./32.&&at+n.start<finish;}))return;
        for(double b=from;b<finish;b+=4)for(double o:{1.,3.})add(c,at,b+o,.2,drumPitch(6),ramp(b+o,84,108),2);});
    // kick: half time, then four on the floor; out for the last bar (the roll has it)
    limit=lowStop;
    if(!keepDrums)edit(4,[&](Clip& c,double at){clear(c,at,begin,finish);for(int b=0;b<bars-(archetype==2?2:1);++b){const double bar=begin+b*4.;for(int q=0;q<4;++q){if(stage(bar)<2&&q%2)continue;add(c,at,bar+q,.25,drumPitch(4),ramp(bar,100,114),0);}}});
    // the drop's closed hats per bar: the Lift's hats never run busier than the drop they lead into
    auto dropRate=[&](int ti){if(ti>=(int)p.tracks.size()||si+1>=(int)p.sections.size())return 0.;const double d0=finish,d1=std::min(finish+32.,finish+p.sections[(size_t)si+1].bars*4.);int n=0;
        for(size_t ci=0;ci<p.tracks[(size_t)ti].clips.size();++ci){const double cs=p.clipStart(ti,(int)ci);for(const auto& q:p.tracks[(size_t)ti].clips[ci].notes)if(cs+q.start>=d0-1e-6&&cs+q.start<d1-1e-6)++n;}return n/std::max(1.,(d1-d0)/4.);};
    // (the open hat counts for what its lane is written with, an off-beat a beat, one a bar in Garage: the finished lane is another
    // drummer's pass, and reading it made APPLY of the closed hat alone write a different Lift)
    const double dropHats=dropRate(8)+((Genre)normaliseGenre(p.settings.genre)==Genre::ukGarage?1.:4.);const bool sixteenths=dropHats<=0||dropHats>=12,offbeatsOnly=dropHats>0&&dropHats<6;
    // percussion the drop has and the Lift lacks: the drop's first two bars, from the second stage, rising
    if(!keepDrums&&si+1<(int)p.sections.size())for(int ti:{7,10,11,12,13,14,15}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].mute)continue;std::vector<std::pair<double,Note>> cell;
        for(size_t ci=0;ci<p.tracks[(size_t)ti].clips.size();++ci){const double cs=p.clipStart(ti,(int)ci);for(const auto& q:p.tracks[(size_t)ti].clips[ci].notes){const double b=cs+q.start;if(b>=finish-1e-6&&b<finish+8.-1e-6)cell.push_back({b-finish,q});}}
        if(cell.empty())continue;
        edit(ti,[&](Clip& c,double at){if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& q){return at+q.start>=begin-1e-6&&at+q.start<finish;}))return;
            for(double bar=begin+length/4;bar<finish-1e-6;bar+=8.)for(const auto& [o,q]:cell)add(c,at,bar+o,q.length,q.pitch,(int)std::lround(q.velocity*(.7+.3*(bar+o-begin)/length)),q.lane);});}
    // closed hats: offbeat 8ths, then 16ths with the offbeats accented (8ths, or offbeats only, under a sparser drop). The
    // song's seed picks the lift's shape, so two lifts of two songs do not roll the same: the 16ths from the half or only
    // in the last quarter, and the roll below in three curves
    const int liftShape=(int)((mix(p.settings.seed^(0x7c3a91e5U+(std::uint32_t)si*0x85ebca6bU))>>7)%3);
    // closed hats: offbeat 8ths, then 16ths with the offbeats accented (8ths, or offbeats only, under a sparser drop)
    if(!keepDrums)edit(8,[&](Clip& c,double at){clear(c,at,begin,finish);for(double b=begin;b<finish-1e-6;b+=.25){const double in=std::fmod(b-begin,1.);const bool off=std::abs(in-.5)<1e-6;
        const bool eighth=std::abs(in)<1e-6||off;if((stage(b)<(liftShape==1?3:2)||offbeatsOnly)&&!off)continue;if(!sixteenths&&!eighth)continue;add(c,at,b,.12,drumPitch(8),off?ramp(b,72,100):ramp(b,44,64),4);}});
    // the styles that keep their own drums in the lift: its last quarter fills too, soft 16ths rising between the strokes the hand already
    // plays (the shaker in Afro and Latin, the closed hat in the others), at that hand's own swing, when the drop is not sparser
    if(keepDrums&&bars>=8)edit(isAfroLatinGenre(p.settings.genre)?11:8,[&](Clip& c,double at){std::set<long> on;double swing=0;int odd=0;for(const auto& q:c.notes){const double b=at+q.start;const long k=std::lround((b-.04)*4);on.insert(k);if(k%2){swing+=b-k/4.;++odd;}}
        if(c.notes.empty()||(!sixteenths&&!isAfroLatinGenre(p.settings.genre)))return;swing=odd?std::clamp(swing/odd,0.,.09):0.;const double from=finish-length/4;const Note model=c.notes.front();
        for(long k=std::lround(from*4);k<std::lround(finish*4);++k)if(!on.count(k)&&k%4)add(c,at,k/4.+(k%2?swing:0.),.1,model.pitch,(int)std::lround(38+26*(k/4.-from)/(length/4)),model.lane);});
    // the snare roll: quarters, 8ths, 16ths over the last three bars, rising
    if(!sec.snareRoll&&!keepDrums)edit(5,[&](Clip& c,double at){clear(c,at,begin,finish);if(bars<4)return;const double from=finish-12.;   // (SNARE ROLL asked for: the macro roll stays)
        for(int k=0;k<3;++k)for(double b=from+k*4.;b<from+k*4.+4.-1e-6;){add(c,at,b,.12,drumPitch(5),(int)std::lround(46+66*(b-from)/12.),1);const double in=b-from-k*4.;
            // (the last bar never strikes more than eight: a musical lift, not a rave roll)
            if(liftShape==1)b+=k==0?(in<2-1e-6?1.:2.):k==1?1.:.5;                               // later: sparse, then even 8ths in the last bar
            else if(liftShape==2)b+=k==0?.5:k==1?(in<3-1e-6?.5:.25):in<2-1e-6?1.:in<3-1e-6?.5:.25;   // earlier: 8ths, 16ths on the second bar's last beat
            else b+=k==0?1.:k==1?.5:in<2-1e-6?1.:in<3-1e-6?.5:.25;}});   // the last bar accelerates: quarters, 8ths, 16ths on beat four (a musical lift, not a rave roll)
    // bass: a held pedal on each bar's root, 8ths in the last stage
    // bass: a pedal on the dominant (the key's fifth) under the lift's chords, re-struck faster bar by bar:
    // two-bar notes, halves, quarters, then 8ths jumping the octave
    // AFRO AND LATIN LIFTS INTENSIFY THEIR OWN MATERIAL: the tumbao and the montuno are the build-up's tension (a generic
    // pedal and chord ladder replaced them exactly where they matter). They stay, rise in velocity over the lift, the
    // montuno doubles its top voice an octave up in the last quarter, and both stop where the drop's gap begins.
    const bool idiom=isAfroLatinGenre(p.settings.genre);
    if(idiom){for(int ti:{0,1})edit(ti,[&](Clip& c,double at){const double cut=ti==1?lowStop:stop;clear(c,at,cut,finish);std::vector<Note> add2;
        for(auto& n:c.notes){const double b=at+n.start;if(b<begin-1e-6||b>=finish)continue;const double f=(b-begin)/length;n.velocity=std::clamp((int)std::lround(n.velocity*(.85+.3*f)),1,127);
            if(ti==0&&f>=.75){int top=n.pitch;bool isTop=true;for(const auto& o:c.notes)if(&o!=&n&&std::abs(o.start-n.start)<1./24.&&o.pitch>top)isTop=false;
                const bool chord=std::count_if(c.notes.begin(),c.notes.end(),[&](const Note& o){return std::abs(o.start-n.start)<1./24.;})>=2;
                if(isTop&&chord&&top+12<=88){Note x=n;x.pitch=top+12;x.velocity=std::max(1,n.velocity-10);add2.push_back(x);}}}
        c.notes.insert(c.notes.end(),add2.begin(),add2.end());});
        // and the hand drums thicken: in the lift's second half each conga stroke gets a ghost a sixteenth later where the
        // figure leaves it empty, growing toward the drop (the idiom's own way to build, no generic roll)
        // never a 16th beside a clave stroke the rim plays (the ghost would flam the clave)
        std::set<long> claveAt;{const int rim=4+(int)fgd::Lane::rim;if(rim<(int)p.tracks.size()&&!p.tracks[(size_t)rim].mute)for(size_t ci=0;ci<p.tracks[(size_t)rim].clips.size();++ci){const double at=p.clipStart(rim,(int)ci);for(const auto& n:p.tracks[(size_t)rim].clips[ci].notes)claveAt.insert(std::lround((at+n.start)*4));}}
        edit(4+(int)fgd::Lane::conga,[&](Clip& c,double at){std::set<long> taken;for(const auto& n:c.notes)taken.insert(std::lround((at+n.start)*4));std::vector<Note> ghosts;
            for(const auto& n:c.notes){const double b=at+n.start,f=(b-begin)/length;if(f<.5||b>=lowStop-.25)continue;const long k=std::lround(b*4)+1;if(taken.count(k)||claveAt.count(k-1)||claveAt.count(k+1))continue;
                Note g=n;g.start=n.start+.25;g.length=std::min(n.length,.2);g.velocity=std::clamp((int)std::lround(n.velocity*(.4+.4*f)),1,127);ghosts.push_back(g);taken.insert(k);}
            c.notes.insert(c.notes.end(),ghosts.begin(),ghosts.end());});}
    if(!idiom){const auto lh=activeHarmony(p,si);int d=36+((lh.key+7-36)%12+12)%12;if(d>45)d-=12;
    if(mix(p.settings.seed^(0x5bd1e995U+(std::uint32_t)si*0x27d4eb2fU))%10<7)limit=std::min(limit,finish-4.);   // most lifts: the bass leaves the last bar to the roll and the pickup
    if(archetype==2)limit=std::min(limit,finish-8.);   // the drop-out: two bars of roll and pickup alone
    std::vector<std::pair<double,double>> riff;   // the riff preview: the drop's first bar of bass, its onsets on the pedal
    if(archetype==1&&p.tracks.size()>1)for(size_t ci=0;ci<p.tracks[1].clips.size();++ci){const double cs=p.clipStart(1,(int)ci);
        for(const auto& q:p.tracks[1].clips[ci].notes){const double b=cs+q.start;if(b>=finish-1e-6&&b<finish+4.-1./32.)riff.push_back({std::round((b-finish)*4)/4.,std::max(.2,std::min(q.length,1.9))});}}
    std::sort(riff.begin(),riff.end());riff.erase(std::unique(riff.begin(),riff.end(),[](const auto& a,const auto& b){return std::abs(a.first-b.first)<1e-6;}),riff.end());
    if(riff.size()<2||riff.size()>8)riff.clear();
    edit(1,[&](Clip& c,double at){clear(c,at,begin,finish);for(int b=0;b<bars;++b){const double bar=begin+b*4.,f=(b+.5)/bars;
        if(!riff.empty()&&f>=.5){for(const auto& [o,l]:riff)add(c,at,bar+o,l-.05,d,ramp(bar+o,92,112),0);continue;}
        if(f<.4){if(b%2==0)add(c,at,bar,b+1<bars?7.85:3.85,d,ramp(bar,84,96),0);}
        else if(f<.65)for(double e:{0.,2.})add(c,at,bar+e,1.85,d,ramp(bar+e,92,102),0);
        else if(f<.85)for(double e=0;e<4;e+=1)add(c,at,bar+e,.85,d,ramp(bar+e,96,106)+(e==0?4:0),0);
        else for(double e=0;e<4;e+=.5)add(c,at,bar+e,.4,std::fmod(e,1.)>.1&&d+12<=55?d+12:d,ramp(bar+e,98,114),0);}});}
    limit=stop;
    // keys: chords that climb bar by bar (register, inversion, rhythm, velocity), never busier than the drop they lead into:
    // halves, quarters, a 3-3-2 push, 8ths; a fourth voice in the second half. Jackin' styles keep the off-beat jack.
    {const bool jack=p.settings.genre==(int)Genre::jackinHouse||p.settings.genre==(int)Genre::pianoJack;
    static const char* const straight[2][4]{{"x.......x.......","x...x...x...x...","x..x..x...x.x...","x.x.x.x.x.x.x.x."},{"x.......x...x...","x...x...x..x..x.","x..x..x.x..x..x.","x.x.x.x.x.x.x.x."}};
    static const char* const jacked[2][4]{{"..x.......x.....","..x...x...x...x.","..x..x..x.x...x.","x.x.x.x.x.x.x.x."},{"..x.......x...x.","..x...x...x.x.x.","..xx..x...xx..x.","x.x.x.x.x.x.x.x."}};
    double cap=1e9;if(si+1<(int)p.sections.size()&&!p.tracks.empty()){int n=0;const double d0=finish,d1=std::min(finish+32.,p.sectionStart(si+1)+p.sections[(size_t)si+1].bars*4.);
        for(size_t ci=0;ci<p.tracks[0].clips.size();++ci){const double cs=p.clipStart(0,(int)ci);for(const auto& q:p.tracks[0].clips[ci].notes)if(cs+q.start>=d0-1e-6&&cs+q.start<d1-1e-6)++n;}
        if(n>0)cap=std::max(2.,.85*n/std::max(1.,(d1-d0)/4.));}   // the drop's notes per bar, before the band passes thin it
    std::vector<std::pair<double,double>> preview;   // the drop's first bar of keys: onset and length per attack, on the 16th grid
    if(archetype==1&&!p.tracks.empty())for(size_t ci=0;ci<p.tracks[0].clips.size();++ci){const double cs=p.clipStart(0,(int)ci);std::set<long> seen;
        for(const auto& q:p.tracks[0].clips[ci].notes){const double b=cs+q.start;if(b<finish-1e-6||b>=finish+4.-1./32.)continue;const long k=std::lround((b-finish)*4);if(seen.insert(k).second)preview.push_back({k*.25,std::round(q.length*4)/4.});}}
    std::sort(preview.begin(),preview.end());
    if((double)preview.size()*3>cap)preview.clear();   // never busier than the drop it previews (three voices an attack): the ladder then
    if(!idiom)edit(0,[&](Clip& c,double at){clear(c,at,begin,finish);for(int b=0;b<bars;++b){const double bar=begin+b*4.,f=(b+.5)/bars;const auto ch=chordAt(bar);
        const int floor=55+(int)std::lround(9*f);int r=floor+((ch.rootPc-floor)%12+12)%12;std::vector<int> v{r,r+(ch.third>=0?(int)ch.third:4),r+(ch.fifth>=0?(int)ch.fifth:7)};
        for(int k=0;k<b%3;++k){v.push_back(v.front()+12);v.erase(v.begin());}   // the inversion turns every bar
        if(f>=.5)v.push_back(v.front()+12);
        int level=std::min(3,(int)(f*4));const char* const* ladder=(jack?jacked:straight)[b%2];
        auto onsets=[&](int l){return (int)std::count(ladder[l],ladder[l]+16,'x');};
        while(level>0&&onsets(level)*(int)v.size()>cap){if(v.size()>3)v.pop_back();else --level;}
        if(onsets(level)*(int)v.size()>cap&&v.size()>2)v.pop_back();
        const char* cell=ladder[level];
        if(archetype==1&&f>=.5&&!preview.empty()){   // RIFF PREVIEW: the drop's own keys figure, growing louder, under the lift's chord
            for(const auto& [o,l]:preview){if(o>=4.-1e-6)continue;for(int q:v)if(q<=84)add(c,at,bar+o,std::max(.1,std::min(l,1.9)),q,ramp(bar+o,58,98),0);}continue;}
        if(archetype==2){   // DROP-OUT: whole bars climbing, then the keys leave the last two bars to the roll and the pickup
            if(b>=bars-2)continue;for(int q:v)if(q<=84)add(c,at,bar,3.9,q,ramp(bar,56,92),0);continue;}
        if(archetype==1&&f<.5){for(double e:{0.,2.})for(int q:v)if(q<=84)add(c,at,bar+e,1.9,q,ramp(bar+e,56,80),0);continue;}
        for(int s16=0;s16<16;++s16){if(cell[s16]!='x')continue;int len=1;while(s16+len<16&&cell[s16+len]=='.')++len;const double e=s16*.25;
            for(int q:v)if(q<=84)add(c,at,bar+e,std::min(2.,len*.25)-.1,q,ramp(bar+e,60,100)-(s16%4?6:0),0);}}});
    // THE PIANO'S PEDAL: while the bass holds the dominant in two-bar notes, the pianist's left hand holds it too, an
    // octave over the bass and under the climbing chords, so the lift's first bars rest on one note the way a player pedals
    if(!idiom&&archetype!=2){const auto lh=activeHarmony(p,si);const int dk=48+((lh.key+7-48)%12+12)%12;
        edit(0,[&](Clip& c,double at){for(int b=0;b+1<bars;b+=2){const double bar=begin+b*4.,f=(b+.5)/bars;if(f>=.4)break;
            if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return std::abs(at+n.start-bar)<1e-6&&n.pitch==dk;}))continue;add(c,at,bar,7.85,dk,ramp(bar,50,62),0);}});}}
    // Lead pickups use the incoming harmony. Keep space for the first attack.
    if(si+1<(int)p.sections.size())edit(leadTrack,[&](Clip& c,double at){clear(c,at,begin,finish);const auto dh=activeHarmony(p,si+1);const auto target=chordAtBeat(dh,finish+.01);
        int T=67+((target.rootPc-67)%12+12)%12;const auto& iv=sgk::scaleIntervals(dh.scale);std::vector<int> below;for(int q=T-1;q>T-12&&below.size()<3;--q){const int pc=((q-dh.key)%12+12)%12;if(std::find(iv.begin(),iv.end(),pc)!=iv.end())below.push_back(q);}
        if(below.size()<3)return;
        const auto genre=(Genre)p.settings.genre;
        if(genre==Genre::techno)return;  // leave the pressure break to the drums
        limit=finish;
        const bool reply=mix(p.settings.seed+unsigned(si)*977u)&1u;
        if(genre==Genre::electroHouse){
            // Preview the root as a gated pulse, cutting out before the downbeat.
            add(c,at,finish-1.,.18,T,96,0);
            add(c,at,finish-(reply?.75:.5),.13,T,76,0);
        }else if(genre==Genre::danceStabs){
            if(reply)add(c,at,finish-1.,.16,T,74,0);
            add(c,at,finish-.5,.15,T,96,0);
        }else{
            // Approach the incoming root from the outgoing chord. Alternate
            // direction on returns without changing the harmony or the stop.
            int occurrence=0;
            for(int j=1;j<si;++j)
                if(p.sections[j].type==Section::drop&&p.sections[j-1].type==Section::buildup)++occurrence;
            const auto idea=mix(p.settings.seed^0xb2d42c17U);
            const bool descend=((idea+occurrence)&1u)!=0;
            int neighbour=below.front();
            if(descend)for(int q=T+1;q<T+12;++q){
                const int pc=((q-dh.key)%12+12)%12;
                if(std::find(iv.begin(),iv.end(),pc)!=iv.end()){neighbour=q;break;}
            }
            const bool sparse=genre==Genre::deepHouse||genre==Genre::chill;
            const bool clipped=genre==Genre::jackinHouse||genre==Genre::pianoJack||
                               genre==Genre::discoHouse||genre==Genre::ukGarage;
            const bool hands=isAfroLatinGenre(p.settings.genre);
            const double pickup=sparse?1.5:clipped?.75:hands?1.25:reply?1.75:1.5;
            const auto outgoing=chordAt(finish-pickup);
            int start=neighbour;
            for(int step=1;step<=5;++step){
                const int pitch=neighbour+(descend?step:-step);
                const int interval=(pitch-outgoing.rootPc+12)%12;
                const int pc=((pitch-dh.key)%12+12)%12;
                if(interval!=0&&interval!=outgoing.third&&interval!=outgoing.fifth&&interval!=outgoing.seventh)continue;
                if(std::find(iv.begin(),iv.end(),pc)!=iv.end()){start=pitch;break;}
            }
            const double lastBeat=clipped||hands?.25:.5;
            if(start!=neighbour){
                const bool run=!sparse&&!hands&&!clipped&&std::abs(start-neighbour)>2;
                const double space=pickup-lastBeat;
                add(c,at,finish-pickup,clipped?.16:run?.4:space-.12,start,86,0);
                if(run){
                    for(int pitch=neighbour+(descend?1:-1);pitch!=start;pitch+=descend?1:-1){
                        const int pc=((pitch-dh.key)%12+12)%12;
                        if(std::find(iv.begin(),iv.end(),pc)==iv.end())continue;
                        add(c,at,finish-1.,.34,pitch,90,0);
                        break;
                    }
                }
            }
            add(c,at,finish-lastBeat,lastBeat-.09,neighbour,96,0);
        }
        limit=stop;});
}
// A DRUMMER'S FEEL: the engines place the drums on the grid with random humanising. Each section takes two
// two-bar windows of real drummers' beats in the genre's style (soul, funk, hip-hop, dance, afrobeat, latin:
// GrooveFeels.h) and morphs slowly between them, so the same micro-timing never repeats for a whole section.
// Every percussion lane borrows how those drummers placed and weighted each 16th: the deviations from each
// drummer's own average (their swing and push stay out: the song keeps its swing), and the accent shape.
// Steps a drummer left empty interpolate their neighbours instead of snapping back to the grid. The kick
// stays on the grid. Soul, Gospel, Disco and Neo Soul also take the drummer's soft ghost snares where the
// snare is free. Not the electronic genres, Jackin' (the jack is programmed), the build-ups (the Lift is written) or a user's own pattern.
static void drummerFeel(Project& p,Scope scope,int track,int section,int lastClip=-1){
    const auto g=(Genre)p.settings.genre;if(isElectronicGenre(p.settings.genre)||g==Genre::jackinHouse||(int)p.tracks.size()<16)return;   // Jackin' keeps its programmed jack
    const char* style=g==Genre::soulful||g==Genre::gospel||g==Genre::deepHouse?"soul":g==Genre::discoHouse||g==Genre::jackinHouse||g==Genre::pianoJack?"funk":
        g==Genre::neoSoul||g==Genre::chill||g==Genre::ukGarage?"hiphop":g==Genre::afroHouse?"afrobeat":g==Genre::latinHouse?"latin":"dance";
    int count=0;const auto* all=grooveFeels(count);std::vector<const GrooveFeel*> feels;for(int i=0;i<count;++i)if(std::string(all[i].style)==style)feels.push_back(&all[i]);if(feels.empty())return;
    const bool ghosts=g==Genre::soulful||g==Genre::gospel||g==Genre::discoHouse||g==Genre::neoSoul,accents=g!=Genre::jackinHouse&&g!=Genre::pianoJack;   // the jack keeps its own "a" accent
    auto rawDeviation=[](const signed char* off,const unsigned char* vel,int k){double sum=0;int n=0;for(int i=k%2;i<32;i+=2)if(vel[i]){sum+=off[i];++n;}return (off[k]-(n?sum/n:0.))/480.;};
    auto deviation=[&](const signed char* off,const unsigned char* vel,int k){
        if(vel[k])return rawDeviation(off,vel,k);
        double sum=0;int n=0;for(int d:{-1,1}){const int j=(k+d+32)%32;if(vel[j]){sum+=rawDeviation(off,vel,j);++n;}}
        return n?sum/n:0.;};
    auto rawShape=[](const unsigned char* vel,int k){double sum=0;int n=0;for(int i=0;i<32;++i)if(vel[i]){sum+=vel[i];++n;}return vel[k]&&n?vel[k]/(sum/n):.8;};
    auto shape=[&](const unsigned char* vel,int k){
        if(vel[k])return rawShape(vel,k);
        double sum=0;int n=0;for(int d:{-1,1}){const int j=(k+d+32)%32;if(vel[j]){sum+=rawShape(vel,j);++n;}}
        return n?sum/n:.8;};
    auto hash01=[](std::uint32_t x){return (mix(x)%1000)/999.;};
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type==Section::buildup)continue;
        const size_t first=(size_t)(mix(p.settings.seed^(0x6a09e667U+(std::uint32_t)si*0x3c6ef372U))%feels.size());
        const size_t second=feels.size()>1?(first+1+(size_t)(mix(p.settings.seed^(0xbb67ae85U+(std::uint32_t)si*0x3c6ef372U))%(feels.size()-1)))%feels.size():first;
        const auto& f=*feels[first];const auto& f2=*feels[second];
        const double from=p.sectionStart(si),to=p.sectionStart(si)+p.sections[(size_t)si].bars*4.;
        // The morph weight wanders per two-bar cycle (same for every lane, from the song seed and the
        // absolute position in the section), so a long section never loops one drummer's timing exactly.
        auto blendAt=[&](double b){const double rel=std::max(0.,b-from),cycle=std::floor(rel/8.),frac=(rel-cycle*8.)/8.;
            const double a=hash01(p.settings.seed^(0x9e3779b9U+(std::uint32_t)si*0x85ebca6bU+(std::uint32_t)cycle*0xc2b2ae35U));
            const double c=hash01(p.settings.seed^(0x9e3779b9U+(std::uint32_t)si*0x85ebca6bU+(std::uint32_t)(cycle+1)*0xc2b2ae35U));
            const double smooth=frac*frac*(3.-2.*frac);return .45*(a+(c-a)*smooth);};
        for(int ti:{5,6,7,8,9,10,11,12,13,14,15}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.engine.pattern==fgd::userPatternIndex())continue;
            const bool hat=ti==8||ti==9||ti==10||ti==11||ti==12||ti==13;   // ride, shaker, tambourine and conga follow the hands; rim, cowbell and toms the backbeat hand
            const double laneScale=ti==5||ti==6||ti==8||ti==9||ti==11?1.:ti==13?.65:ti==10?.7:ti==12||ti==14?.55:.8;
            const signed char* off=hat?f.hatOff:f.snareOff;const unsigned char* vel=hat?f.hatVel:f.snareVel;
            const signed char* off2=hat?f2.hatOff:f2.snareOff;const unsigned char* vel2=hat?f2.hatVel:f2.snareVel;
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;
                const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;bool changed=false;
                for(auto& n:c.notes){const double b=at+n.start;if(b<from-1e-6||b>=to-1e-6)continue;const int k=(int)(((long long)std::llround((b-from)*4))%32);
                    const double blend=blendAt(b);
                    double d=std::clamp(laneScale*((1.-blend)*deviation(off,vel,k)+blend*deviation(off2,vel2,k)),-.03,.03);
                    if(d<0&&std::abs(n.start-std::round(n.start/4.)*4.)<1./64.)d=0;   // a barline entry never anticipates its section
                    if(n.start+d>=0&&n.start+d<len){n.start+=d;changed=true;}
                    if(accents&&n.velocity>=45){
                        const double accentShape=(1.-blend)*shape(vel,k)+blend*shape(vel2,k);
                        double weight=.45+.55*std::clamp(accentShape,.5,1.4);
                        // Let the snare lead the Soulful backbeat. A lighter clap
                        // follows the drummer's accents without pinning them to 127.
                        if(g==Genre::soulful&&ti==6&&(type==Section::main||type==Section::drop)
                           &&p.sections[(size_t)si].bars>=8&&!p.tracks[5].mute&&k%8==4)
                            weight=.35+.33*std::clamp(accentShape,.5,1.4);
                        weight=1.+(weight-1.)*laneScale;
                        if(ti!=5&&ti!=6){   // a shared breath per cycle; the backbeat keeps its tested weight
                            const int cycle=(int)std::floor(std::max(0.,b-from)/8.);
                            weight*=1.+(hash01(p.settings.seed^(0x27d4eb2fU+(std::uint32_t)si*0x165667b1U+(std::uint32_t)cycle*0x9fb21c65U+(std::uint32_t)k*0x9e3779b1U))-.5)*.04;}
                        n.velocity=std::clamp((int)std::lround(n.velocity*weight),1,127);changed=true;}}
                if(ghosts&&ti==5&&(type==Section::main||type==Section::drop)){const double swing=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);const int pitch=t.engine.midiNote>=0?t.engine.midiNote:fgd::defaultNote(1);
                    std::vector<int> soft;for(int k=0;k<32;++k)if(f.snareVel[k]&&f.snareVel[k]<55)soft.push_back(k);std::stable_sort(soft.begin(),soft.end(),[&](int a,int b){return f.snareVel[a]>f.snareVel[b];});if(soft.size()>3)soft.resize(3);   // the drummer's three loudest ghosts in two bars
                    std::vector<Note> add;for(double bar=std::max(from,at);bar<std::min(to,at+len)-1e-6;bar+=8.)for(int k:soft){const double b=bar+k*.25+(k%2?swing:0.);
                        if(b-at<0||b-at>=len-.1)continue;if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& q){return std::abs(at+q.start-b)<.2;}))continue;
                        add.push_back({b-at,.1,pitch,std::clamp((int)std::lround(f.snareVel[k]*.75),18,44),1});}
                    if(!add.empty()){c.notes.insert(c.notes.end(),add.begin(),add.end());changed=true;}}
                if(changed)tidyNotes(c,len);}}}
}
// SECTION CHANGES OVERLAP: on a barline that is not a drop, the parts that come in or drop out did it all together
// (six or seven tracks on the same beat). Now about two parts in three that enter wait a bar (now and then two), and
// two in three of the bass, drums and percussion that leave go two beats or a bar early: the change spreads over the bars around the line, as a
// band plays it. A drop still lands with everyone; kick, snare, closed hat and FX keep the grid; the Lift is written.
static std::uint64_t engineOutput(const std::vector<Note>& notes);
static bool bandGestureAt(const Project& p,int next);
static bool sungStyle(int genre);   // (below, with the grammar of each style)
static void overlapSectionChanges(Project& p,Scope scope,int track,int section,int lastClip=-1){
    static constexpr int parts[]{0,1,3,6,7,9,10,11,12,13,14,15};   // (the strings pad keeps its voice-led bed, the lead its phrases)
    for(int si=1;si<(int)p.sections.size();++si){const auto next=p.sections[(size_t)si].type,prev=p.sections[(size_t)si-1].type;
        if(next==Section::drop||prev==Section::buildup||p.sections[(size_t)si].bars<4||p.sections[(size_t)si-1].bars<4)continue;const double B=p.sectionStart(si);
        const bool gesture=bandGestureAt(p,si);
        for(int ti:parts){if(ti>=(int)p.tracks.size()||isManualTrack(ti))continue;auto& t=p.tracks[(size_t)ti];if(t.locked)continue;
            if(gesture&&(ti==0||ti==3))continue;   // the band's own gesture at this line (bandTransitions) is the keys' and the guitar's
            bool before=false,after=false;
            for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const double b=at+n.start;before=before||(b>=B-4&&b<B-1./32.);after=after||(b>=B-1./32.&&b<B+4);}}
            if(before==after)continue;const auto r=mix(p.settings.seed^(0x452821e6U+(std::uint32_t)si*0x38d01377U+(std::uint32_t)ti*0xbe5466cfU))%100;
            double from=0,to=0;
            if(after){
                // the bass that enters on the line leans into it: a scale step below (or above) its first note, an 8th
                // before the barline, in the scale of the section it leaves, where the bar before is silent
                if(ti==1&&r>=80&&!t.freeTimeline&&si<int(t.clips.size())&&si>0&&!t.clips[(size_t)si].notes.empty()&&editableTake(p,scope,track,section,1,si-1,lastClip)){
                    auto& c=t.clips[(size_t)si-1];const double len=p.clipLength(1,si-1);const auto& first=t.clips[(size_t)si].notes.front();
                    if(!c.locked&&c.loopLength<=0&&c.audioOffset<0&&p.sections[(size_t)si-1].dropGap==0&&!p.sections[(size_t)si-1].preDropSilence&&first.start<1./16.&&len>=4){
                        const double when=len-(isAfroLatinGenre(p.settings.genre)?.75:.5);
                        const bool silent=std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.start+o.length>len-1.;});
                        const auto h=activeHarmony(p,si-1);const auto& iv=sgk::scaleIntervals(h.scale);auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
                        int q=-1;for(int d:{-1,-2,2,1})if(inScale(first.pitch+d)&&first.pitch+d>=28){q=first.pitch+d;break;}
                        if(silent&&q>=0){c.notes.push_back({when,.4,q,std::max(1,first.velocity-12),first.lane});tidyNotes(c,len);}}}
                if(r>=65)continue;
                // (whoever has the word is on time: in the sung styles the piano asks the verse's question in the lead's rest, and a bar later it asked half of it)
                if(ti==0&&next==Section::main&&!p.settings.vocalsPresent&&sungStyle(p.settings.genre)&&(int)p.tracks.size()>leadTrack){
                    const auto& lead=p.tracks[(size_t)leadTrack];bool rests=true;for(size_t ci=0;ci<lead.clips.size();++ci){const double at=p.clipStart(leadTrack,(int)ci);for(const auto& n:lead.clips[ci].notes)rests=rests&&!(at+n.start<B+8-.06&&at+n.start+n.length>B+.06);}
                    if(rests)continue;}
                if(ti>=7 && ti<=15 && r<25 && !t.freeTimeline && si<int(t.clips.size()) &&
                   editableTake(p,scope,track,section,ti,si-1,lastClip) && !t.clips[si].notes.empty()){
                    auto& c=t.clips[si-1];
                    const double len=p.clipLength(ti,si-1);
                    if(!c.locked && c.loopLength<=0 && c.audioOffset<0 && p.sections[si-1].dropGap==0 &&
                       !p.sections[si-1].preDropSilence && t.engine.pattern!=fgd::userPatternIndex()){
                        auto pickup=t.clips[si].notes.front();
                        pickup.start=len-(isAfroLatinGenre(p.settings.genre)?.75:.5);
                        pickup.length=std::min(.25,pickup.length);
                        const bool free=std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.start+o.length>pickup.start-1./8.&&o.start<len;});   // never onto the bar's own fill
                        if(free){c.notes.push_back(pickup);tidyNotes(c,len);}
                    }
                    continue;
                }
                from=B;to=B+(r<15?8.:4.);
            }          // enters a bar (or two) late
            else{if(r>=65||ti==0||ti==2||ti==3||ti==leadTrack)continue;from=B-(r<25?2.:4.);to=B;}   // leaves two beats or a bar early (not the band: the next take voice-leads from its last chord)
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;
                const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=from-1./32.&&b<to-1./32.;}),c.notes.end());
                for(auto& n:c.notes){const double b=at+n.start;if(b<from&&b+n.length>from)n.length=std::max(1./64.,from-b);}
                tidyNotes(c,len);
                // Apply must recognise the final take after a delayed entry.
                // Otherwise it revoices the raw guitar against already-shaped neighbours.
                if((ti==0||ti==3)&&c.bandResult)c.bandResult=engineOutput(c.notes);}}}
}
// A repeated shaker figure can answer the hats between their strokes.
// Keep the first two bars, the opening offbeat and the drummer's fill.
static void deepShaker(Project& p,Scope scope,int track,int section,int lastClip){
    auto& shaker=p.tracks[11];
    if(shaker.locked || shaker.mute || shaker.freeTimeline || shaker.engine.pattern==fgd::userPatternIndex())return;
    for(int i=0;i<int(shaker.clips.size()) && i<int(p.sections.size());++i){
        auto& clip=shaker.clips[i];
        const auto& sec=p.sections[i];
        if((sec.type!=Section::main && sec.type!=Section::drop) || sec.bars<8 ||
           !editableTake(p,scope,track,section,11,i,lastClip) || clip.locked ||
           clip.loopLength>0 || clip.audioOffset>=0 || clip.notes.empty())continue;
        const double at=p.sectionStart(i);
        if(std::abs(p.clipStart(11,i)-at)>.001)continue;
        std::set<int> hats,steps;
        for(int ti:{8,9}){
            const auto& t=p.tracks[ti];
            if(t.mute || t.freeTimeline || i>=int(t.clips.size()) || std::abs(p.clipStart(ti,i)-at)>.001)continue;
            const auto& part=t.clips[i];
            if(part.loopLength>0 || part.audioOffset>=0)continue;
            for(const auto& n:part.notes)hats.insert(int(std::lround(n.start*4)));
        }
        if(hats.empty())continue;
        const double swing=takeFeel(shaker.engine.swing,clip.feel[1],p.settings.swing)/12.;
        for(const auto& n:clip.notes)steps.insert(int(std::lround(n.start*4)));
        int last=-1;
        const double length=p.clipLength(11,i);
        for(size_t j=0;j<clip.notes.size();++j){
            auto& n=clip.notes[j];
            const int pos=int(std::lround(n.start*4)),pair=pos/32;
            if(pair==0 || pair==last || pos/16>=sec.bars-1 || pos%16<6 ||
               pos%4!=2 || !steps.count(pos-32) || !hats.count(pos))continue;
            const int direction=(mix(clip.seed+unsigned(pair/4))&1)?1:-1;
            const int answer=pos+direction;
            if(steps.count(answer) || hats.count(answer))continue;
            const double start=n.start+direction*.25+swing;
            if(start<0 || start+n.length>length || std::lround(start*4)!=answer)continue;
            if(j && clip.notes[j-1].start+clip.notes[j-1].length>start)continue;
            if(j+1<clip.notes.size() && start+n.length>clip.notes[j+1].start)continue;
            n.start=start;
            last=pair;
        }
        if(last>=0)tidyNotes(clip,length);
    }
}

// THE DRUMMER'S HAT, in the played styles: a drummer varies the bar more often than not and keeps the inner 16ths close under the 8ths; a
// loop repeats it and leaves them far below. Each eight bars state the groove for three, then the fourth, sixth and eighth move one soft
// 16th to an empty one, or add a light one where the hat plays only 8ths (an eight-bar figure), and the inner 16ths come up. The programmed styles keep their machine; a groove you chose stays as it is.
static long gridStep(double beat);
static void drummerHat(Project& p,Scope scope,int track,int section,int lastClip){
    const auto g=(Genre)normaliseGenre(p.settings.genre);
    if(p.tracks.size()<10||(g!=Genre::soulful&&g!=Genre::deepHouse&&g!=Genre::gospel&&g!=Genre::discoHouse&&g!=Genre::neoSoul&&g!=Genre::chill))return;
    auto& t=p.tracks[8];const auto& open=p.tracks[9];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const auto type=p.sections[ci].type;
        if((type!=Section::main&&type!=Section::drop)||c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,8,(int)ci,lastClip)||std::abs(p.clipStart(8,(int)ci)-p.sectionStart((int)ci))>.001)continue;
        std::set<long> struck,opened;double eighths=0;int count=0;
        for(const auto& n:c.notes){const long k=gridStep(n.start);struck.insert(k);if(k%2==0){eighths+=n.velocity;++count;}}
        if(!count)continue;eighths/=count;if(ci<open.clips.size()&&!open.mute)for(const auto& n:open.clips[ci].notes)opened.insert(gridStep(n.start));
        for(auto& n:c.notes)if(gridStep(n.start)%2&&n.velocity<eighths)n.velocity=std::clamp((int)std::lround(n.velocity+.5*(eighths-n.velocity)),1,127);
        for(int bar=3;bar<p.sections[ci].bars-1;bar+=2){if(bar%8==1)continue;const long first=bar*16L;const auto draw=mix(p.settings.seed^0x14292967U^(std::uint32_t)(bar%8)*0x9e3779b1U);
            std::vector<size_t> soft;std::vector<long> room;for(size_t i=0;i<c.notes.size();++i){const long k=gridStep(c.notes[i].start);if(k>=first&&k<first+16&&k%2)soft.push_back(i);}
            for(long k=first+1;k<first+16;k+=2)if(!struck.count(k)&&!opened.count(k)&&!opened.count(k-1))room.push_back(k);
            if(room.empty())continue;
            if(soft.empty()){   // eighths only: one light 16th, a pickup into a beat (the "a"), or the "e" where the "a" is taken
                std::vector<long> pickup;for(long k:room)if(k%4==3)pickup.push_back(k);const auto& where=pickup.empty()?room:pickup;const long to=where[(draw>>8)%where.size()];
                const Note* like=nullptr;for(const auto& n:c.notes)if(gridStep(n.start)>=first&&gridStep(n.start)<first+16)like=&n;if(!like)continue;
                const double swing=takeFeel(t.engine.swing,c.feel[1],p.settings.swing)/12.;Note n=*like;n.start=to*.25+swing;n.length=std::min(n.length,.12);n.velocity=std::max(28,(int)std::lround(.55*eighths));struck.insert(to);c.notes.push_back(n);continue;}
            auto& n=c.notes[soft[draw%soft.size()]];const long from=gridStep(n.start),to=room[(draw>>8)%room.size()];
            struck.erase(from);struck.insert(to);n.start=std::max(0.,n.start+(to-from)*.25);n.length=std::min(n.length,.2);}
        tidyNotes(c,p.clipLength(8,(int)ci));}
}
// THE AFRO CLAP LEANS, IT DOES NOT MARCH: it clapped every beat, or once a bar. The song's seed gives it one figure of the style and keeps it:
// the three-three-two (the 16th before beat two, the off-beat after it, beat four; in the drop every other bar runs on in threes), or
// beats two and four with soft strokes between them, and once in four bars a double before beat four. One song in five keeps the
// written clap. The bars where the clap rests go on resting, a section's last bar keeps its fill, the kick is not read nor touched.
static void afroClap(Project& p,Scope scope,int track,int section,int lastClip){
    const int ti=4+(int)fgd::Lane::clap;if(p.settings.genre!=afroHouseGenre||(int)p.tracks.size()<=ti)return;
    auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    const auto draw=mix(p.settings.seed^0x6c44198cU);const int kind=(int)(draw%5);if(kind==4)return;const bool threes=kind<2;const long tail=(draw>>8)&1?14:15;
    for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const auto type=p.sections[ci].type;const int bars=p.sections[ci].bars;
        if((type!=Section::main&&type!=Section::drop)||c.notes.empty()||c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip)||std::abs(p.clipStart(ti,(int)ci)-p.sectionStart((int)ci))>.001)continue;
        std::set<long> plays;std::vector<int> loud;for(const auto& n:c.notes){plays.insert(gridStep(n.start)/16);loud.push_back(n.velocity);}
        std::sort(loud.begin(),loud.end());const int strong=loud[loud.size()*3/4];const Note like=c.notes.front();const double swing=takeFeel(t.engine.swing,c.feel[1],p.settings.swing)/12.;const bool drop=type==Section::drop;
        std::vector<Note> kept;for(const auto& n:c.notes)if(gridStep(n.start)/16>=bars-1)kept.push_back(n);
        const auto clap=[&](long bar,long step,int velocity){Note n=like;n.start=bar*4.+step*.25+(step%2?swing:0.)+(velocity*10<strong*7?.015:0.);n.length=std::min(like.length,.2);n.velocity=std::clamp(velocity,1,127);kept.push_back(n);};
        for(long bar:plays){if(bar<0||bar>=bars-1)continue;
            if(threes){clap(bar,3,strong-6);clap(bar,6,strong-10);if(drop&&bar%2==1){clap(bar,10,strong-8);clap(bar,13,strong);}else clap(bar,12,strong);}
            else{clap(bar,4,strong);clap(bar,12,strong);clap(bar,7,strong*45/100);if(drop||bar%2==1)clap(bar,tail,strong*40/100);if(bar%4==3)clap(bar,11,strong*(drop?70:55)/100);}}
        c.notes=std::move(kept);tidyNotes(c,p.clipLength(ti,(int)ci));}
}
// ONE HAND ANSWERS THE OTHER: in Afro the rim struck together with the conga one time in four, and two parts that say the same thing are one.
// Where the conga's two-bar figure already has the stroke, the rim takes the free 16th beside it (never a beat, never a stroke of either),
// the same way at every return; with no free place it stays. The number of strokes does not change.
static void afroRim(Project& p,Scope scope,int track,int section,int lastClip){
    const int ti=4+(int)fgd::Lane::rim,hand=4+(int)fgd::Lane::conga;if(p.settings.genre!=afroHouseGenre||(int)p.tracks.size()<=hand||p.tracks[(size_t)hand].mute)return;
    auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size()&&ci<p.tracks[(size_t)hand].clips.size();++ci){auto& c=t.clips[ci];const auto type=p.sections[ci].type;const int bars=p.sections[ci].bars;
        if((type!=Section::main&&type!=Section::drop)||bars<4||c.notes.empty()||c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip)||std::abs(p.clipStart(ti,(int)ci)-p.sectionStart((int)ci))>.001)continue;
        const auto figure=[&](const Clip& x){std::array<int,32> count{};std::set<long> on;for(const auto& n:x.notes)on.insert(gridStep(n.start));for(long k:on)if(k>=0)++count[(size_t)(k%32)];return count;};
        const auto conga=figure(p.tracks[(size_t)hand].clips[ci]),rim=figure(c);const auto taken=[&](long k){return conga[(size_t)k]*4>=bars/2||rim[(size_t)k]>0;};
        std::array<long,32> to{};std::set<long> given;for(long k=0;k<32;++k){to[(size_t)k]=k;if(k%4==0||!rim[(size_t)k]||conga[(size_t)k]*4<bars/2)continue;
            for(long d:{1L,-1L,2L,-2L}){const long q=k+d;if(q<0||q>31||q/16!=k/16||q%4==0||taken(q)||given.count(q))continue;to[(size_t)k]=q;given.insert(q);break;}}
        const double swing=takeFeel(t.engine.swing,c.feel[1],p.settings.swing)/12.;bool any=false;
        for(auto& n:c.notes){const long k=gridStep(n.start);if(k<0||k/16>=bars-1)continue;const long q=to[(size_t)(k%32)]-k%32;if(!q)continue;n.start+=q*.25+((k+q)%2?swing:0.)-(k%2?swing:0.);any=true;}
        if(any)tidyNotes(c,p.clipLength(ti,(int)ci));}
}
// THE DRUMMER'S SNARE, where the kit left the two backbeats alone (Neo Soul and Chill): a four-bar figure of soft strokes between them,
// the song's own (bars one and three alike, the second answers, the fourth picks up into the next phrase). The backbeats stay as they
// are; a take that already has its ghost notes keeps them.
static void drummerSnare(Project& p,Scope scope,int track,int section,int lastClip){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(p.tracks.size()<10||(g!=Genre::neoSoul&&g!=Genre::chill))return;
    auto& t=p.tracks[5];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    const auto draw=mix(p.settings.seed^0x2545f491U);const long first[]{9,10,9,7},answer[]{15,3,10,11};   // 16ths of the bar
    const long home=first[draw%4],reply=answer[(draw>>4)%4];
    for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const auto type=p.sections[ci].type;const int bars=p.sections[ci].bars;
        if((type!=Section::main&&type!=Section::drop)||c.notes.empty()||c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,5,(int)ci,lastClip)||std::abs(p.clipStart(5,(int)ci)-p.sectionStart((int)ci))>.001)continue;
        std::set<long> struck;int soft=0;const Note* like=nullptr;for(const auto& n:c.notes){struck.insert(gridStep(n.start));if(n.velocity<72)++soft;else if(!like)like=&n;}
        if(!like||soft*2>bars)continue;const Note back=*like;const double swing=takeFeel(t.engine.swing,c.feel[1],p.settings.swing)/12.;
        auto stroke=[&](int bar,long step,int velocity){const long k=bar*16L+step;if(bar>=bars-1||struck.count(k)||(struck.count(k-1)&&struck.count(k+1)))return;
            Note n=back;n.start=k*.25+(k%2?swing:0.);n.length=std::min(back.length,.12);n.velocity=velocity;struck.insert(k);c.notes.push_back(n);};
        for(int bar=0;bar<bars;++bar){const int at=bar%4;
            if(at!=1)stroke(bar,home,32+(int)((draw>>8)%5));
            if(at==1||at==3)stroke(bar,at==1?reply:15,at==1?30:36);
            if(g==Genre::neoSoul&&at!=1)stroke(bar,at==3?2:reply==15?3:reply,26);}
        tidyNotes(c,p.clipLength(5,(int)ci));}
}
// A closed hat can set up the opening rather than choking it on
// every offbeat. Preserve the drummer's first statement and last fill.
static void hatExchange(Project& p,Scope scope,int track,int section,int lastClip){
    const auto genre=Genre(p.settings.genre);
    const bool garage=genre==Genre::ukGarage, gospel=genre==Genre::gospel;
    if(p.tracks.size()<10 || (!garage && !gospel && genre!=Genre::neoSoul))return;
    auto& closed=p.tracks[8];
    const auto& open=p.tracks[9];
    if(closed.mute || open.mute || closed.locked || closed.freeTimeline || open.freeTimeline ||
       closed.engine.pattern==fgd::userPatternIndex())return;
    for(int i=0;i<int(p.sections.size()) && i<int(closed.clips.size()) && i<int(open.clips.size());++i){
        auto& c=closed.clips[i];
        const auto& other=open.clips[i];
        const auto& sec=p.sections[i];
        if((sec.type!=Section::main && sec.type!=Section::drop) || sec.bars<8 ||
           !editableTake(p,scope,track,section,8,i,lastClip) || c.locked ||
           c.loopLength>0 || other.loopLength>0 || c.audioOffset>=0 || other.audioOffset>=0 ||
           std::abs(p.clipStart(8,i)-p.sectionStart(i))>.001 ||
           std::abs(p.clipStart(9,i)-p.sectionStart(i))>.001)continue;
        std::set<int> openings,strokes;
        for(const auto& n:other.notes)openings.insert(int(std::lround(n.start*4)));
        for(const auto& n:c.notes)strokes.insert(int(std::lround(n.start*4)));
        const double swing=takeFeel(closed.engine.swing,c.feel[1],p.settings.swing)/12.;
        int lastBar=-1;
        for(size_t j=0;j<c.notes.size();++j){
            auto& note=c.notes[j];
            const int step=int(std::lround(note.start*4)),bar=step/16;
            if(bar<2 || bar==lastBar || bar>=sec.bars-1 || step%4!=2 ||
               !openings.count(step) || !strokes.count(step-32))continue;
            // Garage skips into the opening, Neo Soul answers behind it.
            // Gospel reserves the push for the back half of the phrase.
            const auto turn=mix(c.seed+unsigned(bar/4)*977U);
            const int beat=step%16/4;
            if(gospel){
                if(bar%4<2 || beat!=2+int(turn&1))continue;
            }else if(beat%2!=int((turn^(bar%2))&1))continue;
            const int target=step+(garage || gospel ? -1 : 1);
            if(openings.count(target) || strokes.count(target))continue;
            const double start=note.start+(target-step)*.25+swing;
            if(std::lround(start*4)!=target ||
               (j && c.notes[j-1].start+c.notes[j-1].length>start) ||
               (j+1<c.notes.size() && start+note.length>c.notes[j+1].start))continue;
            note.start=start;
            lastBar=bar;
        }
        if(lastBar>=0)tidyNotes(c,p.clipLength(8,i));
    }
}

// PLAYED DRUMS: in the band genres (Soulful, Gospel, Deep, Disco, Neo Soul, Chill) the snare and the hats of a verse
// or a drop are no longer the engine's grid: each section plays an eight-bar passage of a real drummer (PlayedDrums.h,
// soul, funk or hip-hop), with its backbeat, its ghost notes, its hat accents and how it sits around the beat. Every
// repeat of the passage is played again a little differently (shared timing breath, velocity and gate per cycle, from
// the song seed and the absolute cycle), so a long drop never loops the performance exactly. The drummer's own swing
// is taken out and the song's swing put in, so the band stays together. The kick (four on the floor), the clap, the
// other percussion and the section's last bar (its fill) stay as generated.
// LATIN HAS ITS BELL: the mambo bell (the campana, a two-bar figure on the 8ths locked to the clave's sides, one of four
// figures per song, turned with the clave when it runs 2-3) in every
// verse and drop whose cowbell take the drum engine left empty, so a Latin groove never reads as Afro with a rim. The
// last bar of the section stays the fill's. Only the takes this generation writes.
static void latinBell(Project& p,Scope scope,int track,int section,int lastClip){
    if(p.settings.genre!=latinHouseGenre)return;const int ti=4+(int)fgd::Lane::cowbell;if(ti>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute)return;
    const int pitch=t.engine.midiNote>=0?t.engine.midiNote:fgd::defaultNote(ti-4);
    // four campana figures (8ths of the two bars: the 3-side, then the 2-side); the song plays one of them throughout
    static constexpr int bells[4][2][8]{{{1,0,1,1,1,0,1,1},{1,1,1,1,1,0,1,0}},{{1,0,1,0,1,1,0,1},{1,0,1,1,0,1,1,0}},
                                        {{1,0,1,0,1,0,1,0},{1,0,1,0,1,1,1,0}},{{1,0,1,1,0,1,1,0},{1,0,1,0,1,0,1,1}}};
    const auto& bell=bells[mix(p.settings.seed^0x2b7e1516U)%4];
    // the bell follows the clave's direction: the rim's strokes read over two bars (3-2 or 2-3) decide which bar is the 3-side
    const auto twoThree=[&](int si){const int rim=4+(int)fgd::Lane::rim;if(rim>=(int)p.tracks.size()||si>=(int)p.tracks[(size_t)rim].clips.size())return false;
        static constexpr int threeTwo[5]{0,6,12,20,24},other[5]{4,8,16,22,28};std::array<int,32> count{};
        for(const auto& n:p.tracks[(size_t)rim].clips[(size_t)si].notes){const long k=std::lround(n.start*4.);if(std::abs(n.start*4.-k)<.2)++count[(size_t)(((k%32)+32)%32)];}
        int a=0,b=0;for(int k=0;k<5;++k){a+=count[(size_t)threeTwo[k]];b+=count[(size_t)other[k]];}return b>a;};
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;if(si>=(int)t.clips.size())break;
        auto& c=t.clips[(size_t)si];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,si,lastClip))continue;
        // the bell this pass wrote before (APPLY) is written again from scratch; a cowbell the engine or the user played stays
        const bool ours=std::all_of(c.notes.begin(),c.notes.end(),[&](const Note& n){const double q=n.start*2;return n.pitch==pitch&&std::abs(q-std::round(q))<.16&&n.length<=.25;});
        if(!ours)continue;c.notes.clear();
        const int bars=p.sections[(size_t)si].bars;
        const int flip=twoThree(si)?1:0;
        for(int b=0;b+1<bars;++b)for(int e=0;e<8;++e){if(!bell[(b+flip)%2][e])continue;Note n;n.start=b*4.+e*.5;n.length=.2;n.pitch=pitch;n.velocity=e%2==0?(e==0?100:92):76;n.lane=(int)fgd::Lane::cowbell;c.notes.push_back(n);}}
}
static void playedDrums(Project& p,Scope scope,int track,int section,int lastClip=-1){
    const auto g=(Genre)p.settings.genre;
    const char* style=g==Genre::soulful||g==Genre::gospel||g==Genre::deepHouse?"soul":g==Genre::discoHouse?"funk":g==Genre::neoSoul||g==Genre::chill?"hiphop":nullptr;
    if(!style||(int)p.tracks.size()<10)return;
    std::vector<const PlayedPassage*> pool;for(const auto& x:playedPassages())if(std::string(x.style)==style)pool.push_back(&x);if(pool.empty())return;
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;const int bars=p.sections[(size_t)si].bars;if((type!=Section::main&&type!=Section::drop)||bars<8)continue;
        const auto& passage=*pool[(size_t)(mix(p.settings.seed^(0x9b05688cU+(std::uint32_t)si*0x1f83d9abU))%pool.size())];
        const double from=p.sectionStart(si),to=from+(bars-1)*4.;   // the last bar keeps its fill
        // On alternate returns exchange the two inner couplets of the soul
        // performance as a unit. Keep the opening, cadence and drummer's
        // relative timing intact. Never exchange an incomplete pair.
        const bool soulReturn=type==Section::drop&&(g==Genre::soulful||g==Genre::deepHouse||g==Genre::gospel);
        auto phraseBeat=[&](double cycle,int step){
            const double beat=cycle+step*.25;
            if(!soulReturn||cycle+24.>to||int((cycle-from)/32.)%2==0)return beat;
            if(step>=32&&step<64)return beat+8.;
            if(step>=64&&step<96)return beat-8.;
            return beat;
        };
        for(int ti:{5,8,9}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.engine.pattern==fgd::userPatternIndex())continue;const int lane=ti-4;
            double mean[2]={0,0};int count[2]={0,0};for(const auto& h:passage.hits)if(h.lane==lane){const int k=(int)std::lround(h.tick/120.);const double dev=h.tick/480.-k*.25;mean[k&1]+=dev;count[k&1]++;}
            if(count[0]+count[1]==0)continue;for(int i=0;i<2;++i)mean[i]=count[i]?mean[i]/count[i]:0;
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;
                const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;
                const double swing=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);const int pitch=t.engine.midiNote>=0?t.engine.midiNote:fgd::defaultNote(lane);
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=from-1./32.&&b<to-1./32.;}),c.notes.end());
                for(double cycle=from;cycle<to-1e-6;cycle+=32.)for(const auto& h:passage.hits){if(h.lane!=lane)continue;const int k=(int)std::lround(h.tick/120.);
                    const auto feel=t.engine.humanizeSeed?mix(t.engine.humanizeSeed^(std::uint32_t)(h.tick*131+(int)(cycle*7))):0U;   // NEW FEEL: the same passage, played again a little differently
                    const int cycleIndex=(int)std::lround((cycle-from)/32.);
                    const auto breath=mix(p.settings.seed^(0x85ebca6bU+(std::uint32_t)si*0xc2b2ae35U+(std::uint32_t)cycleIndex*0x27d4eb2fU+(std::uint32_t)k*0x9e3779b1U));   // shared by every lane at this step
                    const double cycleDev=((breath%1000)/999.-.5)*.006;   // about +-3 ms at 120 BPM, wandering per repeat
                    const double dev=std::clamp(h.tick/480.-k*.25-mean[k&1]+cycleDev+(feel?((int)(feel%13)-6)/960.:0.),-.045,.045),b=phraseBeat(cycle,k)+dev+(k&1?swing:0.);if(b<from||b>=to-1./32.||b-at<0||b-at>=len)continue;
                    int velocity=std::clamp((int)h.velocity+(int)((breath>>10)%7)-3+(feel?(int)((feel>>8)%7)-3:0),1,127);
                    if(ti==5)velocity=h.velocity>=85?std::max(velocity,88):std::min(velocity,82);   // a ghost never becomes a backbeat, or the reverse
                    const double gate=(ti==9?.4:.1)*(.85+.3*((breath>>20)%1000)/999.)*(h.velocity<55?.8:1.);
                    c.notes.push_back({b-at,gate,pitch,velocity,lane});}
                // A passage with four heavy snare beats doubles the whole kick
                // pulse. Leave beats one and three to the rhythm section only
                // in these bars. Keep pickups, ghost strokes and the final fill.
                if(g==Genre::soulful&&ti==5&&type==Section::drop&&!p.tracks[4].mute){
                    std::vector<unsigned char> beats((size_t)bars);
                    auto strongQuarter=[&](const Note& n){
                        const double pos=at+n.start-from;
                        const int q=(int)std::lround(pos);
                        return pos>=0&&q<(bars-1)*4&&std::abs(pos-q)<.1&&n.velocity>=85?q:-1;
                    };
                    for(const auto& n:c.notes){
                        const int q=strongQuarter(n);
                        if(q>=0)beats[(size_t)(q/4)]|=1u<<(q%4);
                    }
                    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){
                        const int q=strongQuarter(n);
                        return q>=0&&q%2==0&&beats[(size_t)(q/4)]==0xf;
                    }),c.notes.end());
                }
                tidyNotes(c,len);}}
        // The played snare replaces the grid after drummerFeel. Let the
        // clap follow that performance instead of a second, unrelated clock.
        if(g==Genre::soulful){
            const auto& snare=p.tracks[5];
            auto& clap=p.tracks[6];
            if(snare.mute || clap.mute || snare.locked || clap.locked ||
               snare.freeTimeline || clap.freeTimeline ||
               snare.engine.pattern==fgd::userPatternIndex() || clap.engine.pattern==fgd::userPatternIndex() ||
               si>=int(snare.clips.size()) || si>=int(clap.clips.size()) ||
               !editableTake(p,scope,track,section,6,si,lastClip))continue;
            const auto& source=snare.clips[si];
            auto& target=clap.clips[si];
            if(source.locked || target.locked || source.loopLength>0 || target.loopLength>0 ||
               source.audioOffset>=0 || target.audioOffset>=0 ||
               std::abs(p.clipStart(5,si)-from)>.001 || std::abs(p.clipStart(6,si)-from)>.001)continue;
            std::vector<const Note*> hand(16*(bars-1));
            for(const auto& n:source.notes){
                const int step=int(std::lround(n.start*4));
                if(step>=0 && step<int(hand.size()) && (!hand[step] || n.velocity>hand[step]->velocity))
                    hand[step]=&n;
            }
            for(auto& n:target.notes){
                const int step=int(std::lround(n.start*4));
                if(step<0 || step>=int(hand.size()) || step%8!=4)continue;
                const auto* hit=hand[step];
                if(!hit || hit->velocity<75)continue;
                // Give a verse pickup to the snare alone. The fourth beat
                // still has both hands, as does the full drop.
                if(type==Section::main && step%16==4 && hand[step+3] && hand[step+3]->velocity>=50)
                    {n.length=0;continue;}
                n.start=hit->start+std::clamp(n.start-hit->start,-.012,.012);
            }
            tidyNotes(target,p.clipLength(6,si));
        }
    }
    if(g==Genre::deepHouse && p.tracks.size()>11)deepShaker(p,scope,track,section,lastClip);
}
// PLAYED BASS AND COMPING: in the band genres the verses and the drops no longer loop the engines' step grids. The bass
// plays four-bar phrases written as a player plays them, and the keys comp with written phrases: each note's place
// (pushed or laid back a hair), its length, its weight, the chord function it plays (root, fifth, octave, third,
// seventh, sixth, a chromatic approach into the next chord, a dead note) or, for the keys, which part of the chord the
// hand takes (all of it, the upper three notes, the top two) and how it spreads it. The chords and the keys' voicings
// still come from the engines, so the harmony, the voice leading and every later pass are unchanged.
namespace played {
static const std::vector<std::pair<const char*,const char*>> playedBassPhrases{
    {"soul","0:.92:R:102 1.5:.4:5:76 2:.45:O:90 2.76:.18:R:64 3.52:.42:5:84 4.01:.9:R:98 4.76:.07:G:38 5.5:.44:3:80 6:.9:5:88 7.52:.4:A:82 8:.92:R:104 9.5:.4:5:74 10.02:.45:O:92 10.77:.18:R:62 11.5:.45:7:84 12.01:.7:R:96 12.74:.07:G:36 13:.45:3:82 13.5:.45:5:86 14:.4:6:84 14.5:.45:5:80 15:.45:3:84 15.52:.4:A:88"},
    {"soul","0:1.6:R:100 1.76:.18:R:66 2.5:.45:5:80 3.5:.4:O:86 4:1.4:R:96 5.52:.4:3:78 6:.45:5:84 6.76:.18:5:60 7.5:.42:A:84 8:1.6:R:102 9.76:.18:R:64 10.5:.45:5:82 11.5:.4:7:86 12:.45:R:96 12.5:.45:3:80 13:.45:5:84 13.5:.45:6:80 14:.9:O:92 15:.45:7:82 15.5:.42:A:88"},
    {"soul","0:.45:R:104 .52:.2:R:60 1:.45:O:86 1.5:.42:5:78 2:.9:R:96 3.25:.07:G:36 3.5:.45:5:82 4:.45:R:100 4.52:.2:R:58 5:.45:O:84 5.5:.42:3:80 6:.9:5:90 7.5:.42:A:84 8:.45:R:104 8.52:.2:R:60 9:.45:O:88 9.5:.42:5:78 10:.9:R:96 11.5:.45:7:84 12:.45:R:100 12.5:.45:3:82 13:.45:5:86 13.5:.45:O:84 14:.45:7:84 14.5:.45:6:80 15:.45:5:82 15.5:.42:A:88"},
    {"deep","0:2.6:R:96 2.76:.2:R:66 3.5:.45:5:74 4:2.6:R:92 6.76:.2:5:64 7.5:.42:7:76 8:2.6:R:98 10.76:.2:R:66 11.5:.45:5:74 12:1.8:R:92 14:.45:3:80 14.5:.45:5:78 15.5:.42:A:84"},
    {"deep","0:.9:R:98 1.76:.18:R:62 2.5:1.3:5:78 4:.9:R:94 5.76:.18:R:60 6.5:1.3:7:76 8:.9:R:98 9.76:.18:R:62 10.5:1.3:5:78 12:.9:R:94 13.5:.45:5:76 14.5:.9:3:80 15.52:.4:A:84"},
    {"deep","0:3.4:R:94 3.52:.42:L:70 4:3.4:R:90 7.52:.42:5:72 8:3.4:R:96 11.52:.42:L:70 12:1.4:R:90 13.5:.45:5:76 14:.9:7:78 15:.45:5:74 15.52:.4:A:82"},
    {"disco","0:.4:R:104 .5:.4:O:86 1:.4:R:96 1.5:.4:O:84 2:.4:R:98 2.5:.4:O:86 3:.4:R:94 3.5:.4:O:88 4:.4:R:102 4.5:.4:O:84 5:.4:R:94 5.5:.4:O:86 6:.4:5:96 6.5:.4:O:84 7:.4:5:92 7.5:.4:A:88 8:.4:R:104 8.5:.4:O:86 9:.4:R:96 9.5:.4:O:84 10:.4:R:98 10.5:.4:O:86 11:.4:R:94 11.5:.4:O:88 12:.4:R:102 12.5:.4:O:86 13:.4:3:94 13.5:.4:O:84 14:.4:5:96 14.5:.4:O:86 15:.4:6:92 15.5:.4:A:90"},
    {"disco","0:.4:R:104 .75:.2:R:66 1:.4:O:90 1.5:.2:G:40 2:.4:R:98 2.75:.2:5:70 3:.4:O:88 3.5:.4:7:84 4:.4:R:102 4.75:.2:R:64 5:.4:O:88 5.5:.2:G:38 6:.4:5:96 6.75:.2:5:66 7:.4:O:86 7.5:.4:A:86 8:.4:R:104 8.75:.2:R:66 9:.4:O:90 9.5:.2:G:40 10:.4:R:98 10.75:.2:5:70 11:.4:O:88 11.5:.4:7:84 12:.4:R:102 12.5:.4:3:84 13:.4:5:90 13.5:.4:6:84 14:.4:O:94 14.5:.4:7:84 15:.4:5:88 15.5:.4:A:90"},
    {"disco","0:.4:R:102 .5:.4:R:80 1:.4:O:94 1.5:.4:R:78 2:.4:5:96 2.5:.4:R:78 3:.4:O:92 3.5:.4:5:82 4:.4:R:100 4.5:.4:R:78 5:.4:O:92 5.5:.4:R:76 6:.4:3:94 6.5:.4:5:80 7:.4:6:90 7.5:.4:A:86 8:.4:R:102 8.5:.4:R:80 9:.4:O:94 9.5:.4:R:78 10:.4:5:96 10.5:.4:R:78 11:.4:O:92 11.5:.4:5:82 12:.4:R:100 12.5:.4:3:82 13:.4:5:90 13.5:.4:O:84 14:.4:7:90 14.5:.4:6:82 15:.4:5:88 15.5:.4:A:88"},
};
static const std::vector<std::pair<const char*,const char*>> playedCompPhrases{
    {"soul","0:1.4:F:84:6 1.76:.2:U:52:3 2.5:.9:U:72:4 3.76:.2:T:46:0 4:1.4:F:80:6 5.76:.2:U:50:3 6.5:1.4:U:74:5 8:1.4:F:86:6 9.76:.2:U:54:3 10.5:.9:U:72:4 11.76:.2:T:48:0 12:.9:F:82:6 13.5:.4:U:66:3 14:.45:U:70:3 14.75:1.2:F:78:8"},
    {"soul","0:.4:F:88:4 .75:.2:U:50:0 1.5:.9:U:74:5 2.76:.2:T:46:0 3:.9:F:80:6 4.5:.4:U:70:3 5:.4:U:62:3 5.76:1.6:F:82:7 8:.4:F:88:4 8.75:.2:U:50:0 9.5:.9:U:74:5 10.76:.2:T:48:0 11:.9:F:80:6 12.5:.4:U:72:3 13:.4:U:64:3 13.5:.4:T:58:0 14:1.9:F:84:8"},
    {"deep","0:.3:F:86:5 .76:.25:U:58:3 1.76:.25:U:54:3 2.5:.3:F:80:5 3.76:.25:U:56:3 4:.3:F:84:5 4.76:.25:U:56:3 5.76:.25:U:52:3 6.5:.3:F:80:5 7.5:.25:T:50:0 8:.3:F:86:5 8.76:.25:U:58:3 9.76:.25:U:54:3 10.5:.3:F:80:5 11.76:.25:U:56:3 12:.3:F:84:5 12.76:.25:U:56:3 13.5:.3:F:76:5 14.5:1.3:F:80:7"},
    {"deep","0:2.8:F:76:9 3.5:.4:U:60:4 4:2.8:F:72:9 7.5:.4:U:62:4 8:2.8:F:78:9 11.5:.4:U:60:4 12:1.8:F:74:9 14:.4:U:64:4 14.75:1.1:F:70:8"},
    {"disco","0:.2:F:90:2 .5:.2:U:64:0 1:.2:F:84:2 1.5:.2:U:66:0 2:.2:F:88:2 2.5:.2:U:64:0 3:.2:F:82:2 3.75:.2:U:70:0 4:.2:F:90:2 4.5:.2:U:64:0 5:.2:F:84:2 5.5:.2:U:66:0 6:.2:F:88:2 6.5:.2:U:64:0 7:.45:F:80:2 7.5:.4:U:74:0 8:.2:F:90:2 8.5:.2:U:64:0 9:.2:F:84:2 9.5:.2:U:66:0 10:.2:F:88:2 10.5:.2:U:64:0 11:.2:F:82:2 11.75:.2:U:70:0 12:.2:F:90:2 12.75:.2:U:68:0 13.5:.2:F:84:2 14:.2:U:72:0 14.5:.2:F:86:2 15:.45:U:76:0 15.5:.4:F:84:2"},
    {"soul","0.5:.4:U:72:3 1:.9:F:84:6 2.5:.4:U:70:3 3.5:.45:F:80:5 4.5:.4:U:72:3 5:.9:F:82:6 6.5:.4:U:70:3 7.5:.4:T:56:0 8.5:.4:U:74:3 9:.9:F:86:6 10.5:.4:U:70:3 11.5:.45:F:80:5 12.5:.4:U:72:3 13:.4:U:68:3 13.5:.4:T:58:0 14:1.4:F:84:8"},
    {"soul","0:2.4:F:80:8 2.75:.2:U:56:2 3:.9:U:70:4 4.5:1.4:F:82:7 6.25:.2:T:52:0 6.5:1.2:U:72:4 8:2.4:F:82:8 10.75:.2:U:58:2 11:.9:U:70:4 12.5:.9:F:80:6 13.75:.2:T:54:0 14:.4:U:70:3 14.5:1.3:F:82:8"},
    {"deep",".5:.3:F:82:4 1.5:.3:U:66:3 2.75:.25:U:60:3 3.5:.3:F:78:4 4.5:.3:F:82:4 5.5:.3:U:66:3 6.75:.25:U:60:3 7.5:.3:F:76:4 8.5:.3:F:84:4 9.5:.3:U:66:3 10.75:.25:U:62:3 11.5:.3:F:78:4 12.5:.3:F:82:4 13.5:.3:U:68:3 14.25:.25:T:56:0 14.75:1:F:78:6"},
    {"deep","0:.6:F:84:5 1.5:.6:U:70:4 3:.6:F:78:5 4.5:.4:U:66:3 5:.6:F:82:5 6.5:.6:U:68:4 7.75:.2:T:52:0 8:.6:F:84:5 9.5:.6:U:70:4 11:.6:F:78:5 12.5:.4:U:66:3 13:.6:F:80:5 14.5:1.2:F:76:7"},
    {"disco",".5:.2:F:86:2 1.5:.2:F:84:2 2.5:.2:F:86:2 3.25:.2:U:66:0 3.5:.2:F:82:2 4.5:.2:F:86:2 5.5:.2:F:84:2 6.5:.2:F:86:2 7:.2:U:70:0 7.5:.4:F:84:2 8.5:.2:F:86:2 9.5:.2:F:84:2 10.5:.2:F:86:2 11.25:.2:U:66:0 11.5:.2:F:82:2 12.5:.2:F:86:2 13.25:.2:U:68:0 13.5:.2:F:84:2 14.5:.2:F:86:2 15:.2:U:72:0 15.5:.4:F:86:2"},
    {"disco","0:.2:F:90:2 .75:.2:U:70:0 1.5:.2:F:84:2 2.25:.2:U:68:0 3:.2:F:86:2 3.75:.2:U:70:0 4.5:.2:F:84:2 5.25:.2:U:68:0 6:.4:F:88:3 7:.2:U:70:0 7.5:.2:F:84:2 8:.2:F:90:2 8.75:.2:U:70:0 9.5:.2:F:84:2 10.25:.2:U:68:0 11:.2:F:86:2 11.75:.2:U:70:0 12.5:.2:F:84:2 13.25:.2:U:68:0 14:.4:F:88:3 15:.2:U:72:0 15.5:.4:F:86:2"},
    {"disco","0:.4:F:88:3 .75:.2:T:56:0 1.5:.4:U:76:2 2.25:.2:T:54:0 2.5:.4:F:82:3 3.5:.4:U:74:2 4:.4:F:86:3 4.75:.2:T:56:0 5.5:.4:U:76:2 6.25:.2:T:54:0 6.5:.9:F:84:4 7.75:.2:U:68:0 8:.4:F:88:3 8.75:.2:T:56:0 9.5:.4:U:76:2 10.25:.2:T:54:0 10.5:.4:F:82:3 11.5:.4:U:74:2 12:.4:F:86:3 12.5:.4:U:72:2 13:.4:F:84:3 13.5:.4:U:72:2 14:.9:F:86:4 15.5:.4:U:76:2"},
};
struct Token {double beat,len;std::string fn;int vel,roll;};
inline std::vector<Token> parse(const char* text,bool comp){std::vector<Token> out;std::string all(text);size_t at=0;
    while(at<all.size()){size_t end=all.find(' ',at);if(end==std::string::npos)end=all.size();const std::string tok=all.substr(at,end-at);at=end+1;if(tok.empty())continue;
        std::vector<std::string> f;size_t a=0;while(true){size_t b=tok.find(':',a);f.push_back(tok.substr(a,b==std::string::npos?std::string::npos:b-a));if(b==std::string::npos)break;a=b+1;}
        Token t{std::stod(f[0]),std::stod(f[1]),f[2],std::stoi(f[3]),comp&&f.size()>4?std::stoi(f[4]):0};out.push_back(t);}
    return out;}
}
static const char* playedStyle(int genre,bool comp){const auto g=(Genre)genre;
    if(g==Genre::soulful||g==Genre::gospel)return "soul";if(g==Genre::neoSoul)return comp?"soul":"soul";if(g==Genre::deepHouse||g==Genre::chill)return "deep";if(g==Genre::discoHouse)return "disco";return nullptr;}
static unsigned playedPick(unsigned seed,Section type,int part){
    return mix(seed^(0x3f84d5b5U+(unsigned)type*0xb5470917U+(unsigned)part*0x9216d5d9U));
}

// Disco takes have eight attacks per bar. Trade the last two bars of
// a repeated octave figure for a different player's line, retaining
// the anchor and approach. The keys consult this same score on rebuild.
static std::map<int,played::Token> discoResponse(const std::vector<const char*>& pool,
                                               unsigned pick,int bars){
    if(pool.size()<2)return {};
    const auto index=pick%pool.size();
    const auto base=played::parse(pool[index],false);
    if(base.size()!=32)return {};
    std::map<int,played::Token> score;
    for(int block=4;block+4<=bars;block+=4){
        const auto turn=mix(pick+unsigned(block/4));
        if(block%8==0 && turn%3!=0)continue;
        const auto other=(index+1+turn%(pool.size()-1))%pool.size();
        const auto answer=played::parse(pool[other],false);
        if(answer.size()!=base.size())continue;
        const int start=(pick>>8)%4;
        for(int step=16;step<31;++step){
            const int pos=(step+start*8)%32;
            auto hit=answer[pos];
            score.emplace(block*8+step,hit);
        }
    }
    return score;
}

// The fourth written bar is a run. At its return let the keys take
// the foreground, or let Gospel keep the run for the final cadence.
// Map by ordinal so omissions and humanisation elsewhere keep their seed.
static std::vector<played::Token> bassRecall(Genre genre,unsigned pick,int bars,
                                             const std::vector<played::Token>& phrase,int bar,bool busySnare){
    if(bar<4 || bar>=bars-1 || (bar+int((pick>>8)%4))%4!=3)return {};
    if(genre!=Genre::neoSoul && genre!=Genre::soulful && genre!=Genre::gospel)return {};
    const int block=bar/4;
    const auto turn=mix(pick+unsigned(block));
    if(!busySnare && block%2==0 && turn%3!=0)return {};
    // Neo Soul leaves a long opening under the Rhodes. Soulful recalls
    // the octave gesture, Gospel the second bar's inner chord tones.
    const int source=busySnare || genre==Genre::neoSoul ? 0 : genre==Genre::gospel ? 1 : (turn&8)?2:0;
    std::vector<played::Token> result;
    for(auto hit:phrase){
        if(int(hit.beat/4)!=source || std::fmod(hit.beat,4.)>=3.45)continue;
        hit.beat=12.+std::fmod(hit.beat,4.);
        hit.len=std::min(hit.len,15.46-hit.beat);
        result.push_back(hit);
    }
    return result;
}

// Follow the bass player's underlying figure, before performance offsets,
// anticipations and fills. This gives the same answer when only keys regenerate.
static std::array<bool,64> bassFigure(int genre,const Clip& bass,Section type,int bars,
                                      std::map<int,played::Token>& answers,std::vector<played::Token>& bassLine){
    std::array<bool,64> attacks{};
    const auto pick=playedPick(bass.seed,type,1);
    std::vector<const char*> pool;
    for(const auto& [key,value]:played::playedBassPhrases)
        if(std::string(key)==playedStyle(genre,false))pool.push_back(value);
    if(genre==int(Genre::discoHouse) && bars>=8)answers=discoResponse(pool,pick,bars);
    if(!pool.empty())bassLine=played::parse(pool[pick%pool.size()],false);
    for(const auto& hit:bassLine){
        const int step=(int(std::lround(hit.beat*4))+64-16*int((pick>>8)%4))%64;
        if(hit.fn!="G")attacks[step]=true;
    }
    return attacks;
}

static double placeCompAnswer(Genre genre,const std::vector<played::Token>& answer,
                              const std::array<bool,64>& attacks,double split,double fallback,
                              const std::vector<bool>& snare,const std::vector<bool>& kick,int offset){
    if(std::none_of(attacks.begin(),attacks.end(),[](bool hit){return hit;}))return fallback;
    double best=fallback;
    int bestScore=-10000;
    // When the octave bass doubles the kick, audition the same answer
    // an eighth later as well. Keep the four original rotations on ties.
    const bool disco=genre==Genre::discoHouse && !kick.empty();
    int originalHits=0;
    for(int rotation=0;rotation<(disco?8:4);++rotation){
        const bool syncopate=rotation>=4;
        const double shift=std::fmod(fallback+(rotation%4)*4.+(syncopate?15.5:0.),16.);
        int score=0,count=0;
        for(const auto& hit:answer){
            const double pos=std::fmod(hit.beat-shift+16.,16.);
            if(pos<split)continue;
            const int step=(int)std::lround(pos*4);
            if(step>=64)continue;
            ++count;
            const bool together=attacks[step],anchor=step%16==0;
            const bool after=attacks[step-2]||attacks[step-1];
            // Leave syncopated bass/snare unisons clear for the rhythm
            // section. Gospel full chords can still punctuate the unison.
            if(step%4 && offset+step<(int)snare.size() && snare[offset+step]){
                if(together && !(genre==Genre::gospel && hit.fn=="F"))score-=4;
                else if(!together && after && genre==Genre::soulful)score-=2;
            }
            switch(genre){
                case Genre::discoHouse:
                    // Keep the octave pulse; let short stabs answer off it.
                    if(together && offset+step<int(kick.size()) && kick[offset+step] && !anchor)
                        score-=4;
                    score+=anchor?2:together?-1:after?3:1;
                    break;
                case Genre::chill:
                    score+=hit.len>=1.?3:together?-1:0;
                    break;
                case Genre::deepHouse:
                    score+=hit.len>=1.?(anchor?3:1):(together?-2:1);
                    break;
                case Genre::gospel:
                    score+=together&&hit.fn=="F"?3:after?2:0;
                    break;
                case Genre::neoSoul:
                    score+=together?-2:after&&step%4?4:1;
                    break;
                default: // Soulful
                    score+=anchor?2:together?-2:after?3:1;
                    break;
            }
        }
        if(!count)continue;
        if(syncopate && count!=originalHits)continue;
        score=score*16/count;
        if(syncopate)score-=8; // require a clear gain before changing the pulse
        else if(score>bestScore)originalHits=count;
        if(score>bestScore){bestScore=score;best=shift;}
    }
    return best;
}
// The soft stroke that marks the band's turn (rhythmTurn) is written after the parts that count the snare's strokes: whoever counts them
// passes over that 16th, so a part written again alone counts what the whole song counted.
static bool marksTurn(const Project& p,int si,double start){
    const long k=(long)std::floor(start*4+.36);if(k<0||k%4==0)return false;
    return ((phraseAccentCell(p,si,(int)(k/16))&~songAccentCell(p))>>(k%16))&1u;
}
// Plan the question and its inversion together. Both players rebuild the
// same plan from the take seeds, even when only one track is regenerated.
static std::vector<played::Token> soulDialogue(const Project& p,int ci,int si,int part){
    const int bars=p.sections[si].bars;
    const double from=p.sectionStart(si);
    if(p.tracks.size()<=5)return {};
    for(int ti:{0,1,5}){
        const auto& t=p.tracks[ti];
        if(t.locked || t.mute || t.freeTimeline || ci>=int(t.clips.size()) ||
           std::abs(p.clipStart(ti,ci)-from)>.001 || p.clipLength(ti,ci)<bars*4.-.001)return {};
        const auto& c=t.clips[ci];
        if(c.locked || c.loopLength>0 || c.audioOffset>=0 ||
           (ti!=5 && (t.instrument=="sample" || t.engine.pattern==sgk::userPatternIndex())))return {};
    }
    // From the song and the section, not the takes: a NEW TAKE of one player alone must
    // not give it another plan than the partner who keeps theirs.
    const auto seed=mix(p.settings.seed ^ mix(0x50a1d1a1U+(std::uint32_t)si*0x9e3779b1U));
    std::vector<int> ghosts(bars);
    for(const auto& n:p.tracks[5].clips[ci].notes){
        if(marksTurn(p,si,n.start))continue;
        const int step=int(std::lround(n.start*4));
        if(step>=0 && step<bars*16 && step%4)ghosts[step/16]|=1<<(step%16);
    }
    std::vector<played::Token> line;
    const auto put=[&](int bar,int step,double len,const char* fn,int vel){
        line.push_back({bar*4.+step*.25,len,fn,vel,part?0:4});
    };
    for(int bar=0;bar<bars;bar+=8){
        if(bar+8>bars)break;
        const auto turn=mix(seed+unsigned(bar/8));
        // Reuse the distance between the two accents when the players
        // trade roles. A snare pickup can occupy the answer's usual slot.
        const int start=(seed&1)?2:3;
        const int gap=(seed&2)?3:4;
        // Leave the cadence to the original players, including their
        // seed-specific walks and chord movements.
        for(int i=0;i<3;++i){
            const int b=bar+i;
            const bool keysLead=(i%2==0)!=bool(turn&1);
            const int end=start+gap;
            const int reply=(ghosts[b]&(1<<10))?11:10;
            if(part){
                put(b,0,keysLead?1.85:.38,"R",102);
                if(!keysLead){
                    put(b,start,.38,(seed&4)?"5":"3",80);
                    put(b,end,.62,"O",88);
                }else{
                    put(b,reply,.52,(turn&2)?"5":"3",88);
                }
                put(b,14,.4,(seed&8)?"L":"5",82);
            }else if(keysLead){
                put(b,start,.35,"F",86);
                put(b,end,i==2?.82:.4,i==2?"T":"U",72);
            }else{
                put(b,reply,1.15,"F",85);
            }
        }
    }
    return line;
}
static void playedBand(Project& p,Scope scope,int track,int section,int lastClip=-1){
    if((int)p.tracks.size()<2)return;
    for(int part:{1,0}){const char* style=playedStyle(p.settings.genre,part==0);if(!style)continue;auto& t=p.tracks[(size_t)part];
        if(t.locked||t.instrument=="sample"||t.engine.pattern==sgk::userPatternIndex())continue;
        const auto& library=part==1?played::playedBassPhrases:played::playedCompPhrases;std::vector<const char*> pool;for(const auto& [k,v]:library)if(std::string(k)==style)pool.push_back(v);if(pool.empty())continue;
        for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;const int bars=p.sections[(size_t)si].bars;if((type!=Section::main&&type!=Section::drop)||bars<8)continue;
            const double from=p.sectionStart(si),to=from+bars*4.;const auto h=activeHarmony(p,si);const double slot=h.chordSteps*.25;
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,part,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;
                const double at=p.clipStart(part,(int)ci),len=p.clipLength(part,(int)ci);if(at>=to||at+len<=from)continue;
                int again=0;for(int sj=0;sj<si;++sj)again+=p.sections[(size_t)sj].type==type&&p.sections[(size_t)sj].bars>=8;   /* a repeated section plays its phrase fuller */
                const auto pick=playedPick(c.seed,type,part);   /* each take: its own phrase, start bar and details */
                const auto phrase=played::parse(pool[(size_t)(pick%pool.size())],part==0);const double rot=part==0?2.*(double)((pick>>8)%8):4.*(double)((pick>>8)%4);   /* comping may start on the half bar */
                // Keep the opening two bars as the signature. A different player
                // phrase supplies the answering two bars on selected returns.
                // Reprise the opening bass gesture under a busy snare instead
                // of repeating the four-bar run. Keep its final approach and
                // resolve all functions against the destination harmony.
                std::vector<bool> reprise;
                const auto genre=Genre(p.settings.genre);
                if(type==Section::drop && (genre==Genre::soulful||genre==Genre::gospel)
                   && p.tracks.size()>5 && !t.freeTimeline && std::abs(at-from)<.001){
                    const auto& drum=p.tracks[5];
                    if(!drum.mute && !drum.freeTimeline && ci<drum.clips.size()
                       && std::abs(p.clipStart(5,(int)ci)-from)<.001
                       && drum.clips[ci].loopLength<=0 && drum.clips[ci].audioOffset<0){
                        std::vector<int> strokes(bars);
                        for(const auto& n:drum.clips[ci].notes){
                            if(marksTurn(p,(int)ci,n.start))continue;
                            const int step=int(std::lround(n.start*4));
                            if(step>=0 && step<bars*16 && step%4)++strokes[step/16];
                        }
                        reprise.resize(bars);
                        for(int bar=4;bar<bars-1;++bar)
                            reprise[bar]=strokes[bar]>=2 && strokes[bar]>strokes[bar-4];
                    }
                }
                auto responseAt=[&](unsigned bassPick,const auto& line,int bar){
                    const bool busy=bar>=0 && bar<int(reprise.size()) && reprise[bar];
                    return bassRecall(genre,bassPick,bars,line,bar,busy);
                };
                auto score=phrase;
                double cycleLength=16.;
                if(part==0&&pool.size()>1&&bars>=8){
                    const size_t other=(pick%pool.size()+1+mix(pick)%(pool.size()-1))%pool.size();
                    const auto answer=played::parse(pool[other],true);
                    const auto& bass=p.tracks[1];
                    std::vector<played::Token> bassLine;
                    std::array<bool,64> accents{};
                    std::map<int,played::Token> answers;
                    if(!bass.mute&&!bass.locked&&!bass.freeTimeline&&!t.freeTimeline&&ci<bass.clips.size()&&
                       bass.instrument!="sample"&&bass.engine.pattern!=sgk::userPatternIndex()&&
                       !bass.clips[ci].locked&&bass.clips[ci].loopLength<=0&&bass.clips[ci].audioOffset<0&&
                       std::abs(p.clipStart(1,(int)ci)-from)<.001&&std::abs(at-from)<.001)
                        accents=bassFigure(p.settings.genre,bass.clips[ci],type,bars,answers,bassLine);
                    const auto genre=(Genre)p.settings.genre;
                    std::vector<bool> snare,kick;
                    auto drumSteps=[&](size_t trackIndex,std::vector<bool>& steps){
                        if(trackIndex>=p.tracks.size() || t.freeTimeline || std::abs(at-from)>=.001)return;
                        const auto& drum=p.tracks[trackIndex];
                        if(drum.mute || drum.freeTimeline || ci>=drum.clips.size()
                           || std::abs(p.clipStart(int(trackIndex),int(ci))-from)>=.001
                           || drum.clips[ci].loopLength>0 || drum.clips[ci].audioOffset>=0)return;
                        for(const auto& note:drum.clips[ci].notes){
                            if(trackIndex==5 && marksTurn(p,(int)ci,note.start))continue;
                            const int step=int(std::lround(note.start*4));
                            if(step<0 || step>=bars*16)continue;
                            if(steps.empty())steps.resize(bars*16);
                            steps[step]=true;
                        }
                    };
                    if(genre==Genre::discoHouse && !p.settings.vocalsPresent)drumSteps(4,kick);
                    if(type==Section::drop && (genre==Genre::soulful||genre==Genre::deepHouse||genre==Genre::gospel))
                        drumSteps(5,snare);
                    score.clear();
                    cycleLength=bars*4.;
                    for(int block=0;block<bars;block+=4){
                        const auto turn=mix(pick+unsigned(block/4));
                        const bool change=block>0&&(block%8==4||turn%3==0);
                        const double split=change?((turn&8)?8.:12.):16.;
                        auto add=[&](const auto& source,double left,double right,double shift){
                            for(auto hit:source){
                                double pos=std::fmod(hit.beat-shift+16.,16.);
                                if(pos<left||pos>=right)continue;
                                hit.beat=block*4.+pos;
                                hit.len=std::min(hit.len,right-pos);
                                score.push_back(hit);
                            }
                        };
                        add(phrase,0.,split,rot);
                        if(change){
                            double shift=(turn&16)?8.:0.;
                            auto rhythm=accents;
                            if(!bassLine.empty()){
                                const auto bassPick=playedPick(bass.clips[ci].seed,type,1);
                                const int run=3-int((bassPick>>8)%4);
                                const auto recall=responseAt(bassPick,bassLine,block+run);
                                if(!recall.empty()){
                                    std::fill_n(rhythm.begin()+run*16,14,false);
                                    for(const auto& hit:recall)
                                        if(hit.fn!="G")rhythm[run*16+int(std::lround((hit.beat-12.)*4))]=true;
                                }
                            }
                            for(auto it=answers.lower_bound(block*8);it!=answers.end() && it->first<(block+4)*8;++it){
                                const int pair=(it->first%32)*2;
                                rhythm[pair]=rhythm[pair+1]=false;
                                const auto& hit=it->second;
                                if(hit.fn!="G")rhythm[pair+int(std::lround(hit.beat*4))%2]=true;
                            }
                            shift=placeCompAnswer(genre,answer,rhythm,split,shift,snare,kick,block*16);
                            add(answer,split,16.,shift);
                        }
                    }
                }
                std::map<int,played::Token> bassTurns;
                if(part==1 && genre==Genre::discoHouse && !t.freeTimeline
                   && std::abs(at-from)<.001)bassTurns=discoResponse(pool,pick,bars);
                const auto dialogue=genre==Genre::soulful && type==Section::main && slot>=4.
                    ? soulDialogue(p,int(ci),si,part) : std::vector<played::Token>{};
                const auto runStart=std::find_if(score.begin(),score.end(),[](const auto& hit){return hit.beat>=12.;})-score.begin();
                std::vector<played::Token> recall;
                double engineVel=0,phraseVel=0;int engineCount=0;for(const auto& n:c.notes){const double b=at+n.start;if(b>=from-1./32.&&b<to-1./32.){engineVel+=n.velocity;++engineCount;}}
                for(const auto& e:phrase)phraseVel+=e.vel;phraseVel/=std::max<size_t>(1,phrase.size());const double gain=engineCount>0?std::clamp(engineVel/engineCount/std::max(1.,phraseVel),.7,1.35):1.;   /* the engine's dynamics: repeats still grow */
                const auto engine=c.notes;std::vector<Note> out;std::uint32_t idx=0;for(const auto& n:c.notes){const double b=at+n.start;if(b<from-1./32.||b>=to-1./32.)out.push_back(n);}
                auto slotOf=[&](double beat){return from+std::floor((beat-from+1e-6)/slot)*slot;};
                const double swing16=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);   // the swing this take plays
                auto play=[&](played::Token& e,double cycle){
                    const auto feel=t.engine.humanizeSeed?mix(t.engine.humanizeSeed^(idx*0x85ebca6bU)):0U;   /* NEW FEEL: the same phrase, played again a little differently */
                    if(feel)e.vel+=(int)((feel>>8)%7)-3;
                    const double base=cycle+e.beat;if(base<from-1e-6||base>=to-1./32.||base-at<0||base-at>=len)return;double b=std::max(at,base+(feel?((int)(feel%13)-6)/960.:0.));if(std::fmod(base-from+1e-6,slot)<1./32.)b=std::max(b,base);   /* never pushed back into the previous chord */
                    {const double q=(base-from)*4;const long long st=std::llround(q);if(std::abs(q-(double)st)<.05&&(st&1))b+=swing16;}   /* the 16th after the beat swings with the band: the phrases are written straight */
                    const double grid=cycle+std::round(e.beat*4)/4.,chordEnd=slotOf(grid)+slot;const auto ch=chordAtBeat(h,grid+.01);
                    if(part==1){int R=36+((ch.rootPc-36)%12+12)%12;if(R>47)R-=12;const int fifth=ch.fifth>=0?ch.fifth:7;int q=R,vel=e.vel;double l=e.len;
                        if(e.fn=="O")q=R+12;else if(e.fn=="5")q=R+fifth;else if(e.fn=="L")q=R+fifth-12>=28?R+fifth-12:R+fifth;else if(e.fn=="3")q=R+(ch.third>=0?ch.third:4);
                        else if(e.fn=="7")q=R+(ch.seventh>=0?ch.seventh:fifth);else if(e.fn=="6")q=R+(ch.sixth>=0?ch.sixth:ch.thirteenth>=0?ch.thirteenth%12:9);
                        else if(e.fn=="A"){const auto nx=chordAtBeat(h,chordEnd+.01);if(chordEnd-grid<=1.01&&nx.rootPc!=ch.rootPc){int T=36+((nx.rootPc-36)%12+12)%12;if(T>47)T-=12;if(std::abs(T-1-R)>7)T+=T-1<R?12:-12;q=T-1;}else q=R+fifth;}
                        else if(e.fn=="G"){vel=std::min(vel,40);l=.06;}
                        out.push_back({b-at,std::max(.05,std::min(l,chordEnd-b-.02)),std::clamp(q,28,60),std::clamp(vel,1,127),0});}
                    else{std::vector<int> voicing;double best=-1;   // the engine's fullest chord in this chord slot
                        for(size_t i=0;i<engine.size();){size_t j=i+1;while(j<engine.size()&&std::abs(engine[j].start-engine[i].start)<1./24.)++j;const double b0=at+engine[i].start;
                            if(b0>=slotOf(grid)-1./32.&&b0<chordEnd-1./32.&&(double)(j-i)-(b0-slotOf(grid))/slot*2.5>best){best=(double)(j-i)-(b0-slotOf(grid))/slot*2.5;voicing.clear();for(size_t k=i;k<j;++k)voicing.push_back(engine[k].pitch);}i=j;}
                        {const auto& scale=sgk::scaleIntervals(h.scale);voicing.erase(std::remove_if(voicing.begin(),voicing.end(),[&](int q){const int pc=((q-h.key)%12+12)%12,rel=((q-ch.rootPc)%12+12)%12;bool ok=rel==0||std::find(scale.begin(),scale.end(),pc)!=scale.end();
                            for(int iv:{ch.third,ch.fifth,ch.seventh,ch.ninth,ch.eleventh,ch.thirteenth,ch.sixth})ok=ok||(iv>=0&&iv%12==rel);return !ok;}),voicing.end());}   /* no grace notes in the comp chord */
                        if(voicing.empty())return;std::stable_sort(voicing.begin(),voicing.end());voicing.erase(std::unique(voicing.begin(),voicing.end()),voicing.end());if(voicing.size()>5)voicing.erase(voicing.begin(),voicing.end()-5);
                        // Soulful: let an inner voice lead a light reply into
                        // the next harmony. Keep full statements and held tops.
                        if(p.settings.genre==int(Genre::soulful) && e.fn=="T" && voicing.size()>=3
                           && chordEnd<to && chordEnd-grid<=1.5 && grid>slotOf(grid)){
                            const auto next=chordAtBeat(h,chordEnd+.01);
                            const int inner=voicing[voicing.size()-2];
                            if(ch.rootPc!=next.rootPc && inner>=60 && voicing.back()-inner<=5){
                                auto distance=[&](int pitch){
                                    int bestMove=12;
                                    for(int interval:{next.third,next.seventh})if(interval>=0){
                                        const int d=(pitch-next.rootPc-interval+120)%12;
                                        bestMove=std::min(bestMove,std::min(d,12-d));
                                    }
                                    return bestMove;
                                };
                                if(distance(inner)<=2 && distance(inner)<distance(voicing.back()))
                                    voicing.pop_back();
                            }
                        }
                        const size_t keep=e.fn=="F"?voicing.size():e.fn=="U"?std::min<size_t>(3,voicing.size()):std::min<size_t>(2,voicing.size());
                        for(size_t k=voicing.size()-keep,r=0;k<voicing.size();++k,++r){const double s=b+r*e.roll/480.;if(s-at>=len)break;out.push_back({s-at,std::max(.05,std::min(e.len,chordEnd-s-.02)),voicing[k],std::clamp(e.vel-(int)r*2,1,127),0});}}
                };
                for(double cycle=from-(cycleLength==16.?rot:0.);cycle<to-1e-6;cycle+=cycleLength)for(const auto& e0:score){auto e=e0;const auto v=mix(pick^(0x9e3779b9U*++idx)^(std::uint32_t)si*0x27d4eb2dU);
                    if(!dialogue.empty()){
                        const double pos=cycle+e.beat-from;
                        if(pos>=0 && pos<bars/8*32. && std::fmod(pos,32.)<12.)continue;
                    }
                    if(!bassTurns.empty()){
                        const int position=int(std::floor((cycle+e.beat-from)*2));
                        const auto it=bassTurns.find(position);
                        if(it!=bassTurns.end())e=it->second;
                    }
                    if(part==1 && e.beat>=12. && e.beat<15.5 && !t.freeTimeline && std::abs(at-from)<.001){
                        const auto index=(&e0-score.data())-runStart;
                        if(index==0)recall=responseAt(pick,phrase,int((cycle+12.-from)/4.));
                        if(!recall.empty()){
                            if(size_t(index)>=recall.size())continue;
                            e=recall[size_t(index)];
                        }
                    }
                    const bool downbeat=std::fmod(e.beat,4.)<.05;if(!downbeat&&!again&&v%100<14)continue;   /* the player leaves a note out */
                    if(part==1&&!downbeat&&(v>>7)%100<18)e.fn=e.fn=="O"?"5":e.fn=="5"?"O":e.fn=="R"?"O":e.fn;   /* or answers with another chord tone */
                    if(part==0&&e.fn!="F"&&(v>>7)%100<20)e.fn=e.fn=="U"?"T":"U";
                    e.vel=(int)std::lround(e.vel*gain);
                    play(e,cycle);
                }
                for(auto hit:dialogue){
                    ++idx;
                    hit.vel=int(std::lround(hit.vel*gain));
                    play(hit,from);
                }
                c.notes=std::move(out);tidyNotes(c,len);}}}
}
// The stop before a drop: every part rests for the last one or two beats, so the drop lands
// on silence. Crash and reverse crash (lane 12) and sustained FX keep ringing through it.
static void applyDropGaps(Project& p,Scope scope,int track,int section,int lastClip=-1){
    for(int si=0;si+1<(int)p.sections.size();++si){const int gap=p.sections[(size_t)si].dropGap;if(gap<=0)continue;
        const double finish=p.sectionStart(si+1),from=finish-gap;
        const bool pickup=p.sections[(size_t)si].type==Section::buildup&&p.sections[(size_t)si].bars>=4&&p.sections[(size_t)si+1].type==Section::drop;   // the Lift's lead pickup sings through the stop
        for(int ti=0;ti<(int)p.tracks.size();++ti){if(ti==16||(isManualTrack(ti)&&!p.tracks[(size_t)ti].vocalChops)||(pickup&&ti==leadTrack))continue;auto& t=p.tracks[(size_t)ti];
            for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.audioOffset>=0)continue;
                const double start=p.clipStart(ti,(int)ci),length=p.clipLength(ti,(int)ci);if(start>=finish||start+length<=from)continue;const double rest=from-start;
                if(c.loopLength>0)continue;   // a looped take keeps its own repetition
                // Humanised attacks can land a few milliseconds early: they belong to the stop too.
                const double edge=rest-1./32.;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=edge&&n.start<finish-start-1./32.;}),c.notes.end());
                for(auto& n:c.notes)if(n.start<edge&&n.start+n.length>rest)n.length=rest-n.start;}}}
}
// The lead's melody, written per genre. The engine's line jumped between chord tones in a two-bar
// loop in every style; this keeps the engine's chords and writes the single-note melody again:
// the genre's own rhythm cells, a phrase form (motif, answer, the motif moved with the chord,
// cadence on a long chord tone), stepwise or repeated or leaping motion in the genre's balance,
// its register and articulation. Random lead patterns only; generated, unlocked clips only.
namespace {
// Derived from saved song settings, independent of track generation order.
enum class HookFamily { sung, chopped, pulse, stab };
enum class Gesture { repeat, leap, chant, syncopation, hold };
// THE SONG PLAN: one decision per song, read by every band pass. It is derived from the seed and the form, and each
// section is planned by its role (its type and which occurrence of that type it is) and its function in the form (what
// comes next), never by its index. Adding or moving a section can still change the sections around it: the ones
// of its type after it count one more occurrence, and the one before it may cadence differently.
// - span: the phrase length in bars. All verses of a song share one (2, 3, 4 or 6, from the hook family), the last verse
//   before the final drop may stretch it; drops keep four-bar phrases (the hook's), breaks two or four;
// - soloist: who carries the line. The verse belongs to keys or guitar (the genre's comping voice, now and then the
//   other), the drop to the lead, the break to keys; the last verse before the final drop hands over to the other
//   comping voice, the answer before the chorus returns;
// - cadence: by function. Before a drop or a build the phrase stays open (the fifth held), before a break it is
//   interrupted (a deceptive turn), the song's last section resolves;
// - the arc: tension, density, gate and lead register rise over the song to its last drop; intro, breaks and outro
//   fall back. energyCurve plays all of them, not only the velocity.
// THE GENRE GRAMMAR: how a style composes, in one row per genre, read by the plan and the band passes instead of
// constants spread through them. Working values from listening to the reference styles, not universal rules:
// - family and spans: the hook family and the verse phrase lengths a song draws from (sung lines breathe in 3s and 6s,
//   chopped ones in 2s, Latin follows the two-bar clave);
// - guitarComp: the guitar, not the keys, comps the verse;
// - verseTension / dropTension: the counterpoint's tension from the first to the last verse / drop;
// - verseDensity, verseGate, breakGate: how much of the ornament and how long the short notes the first verse keeps;
// - suspension: how readily the lead leans on 4-3 / 9-8 suspensions and appoggiaturas (Gospel and Neo Soul most);
// - interlock: the most melodic parts that attack one offbeat 16th together (Afro and Latin layer three);
// - keysAnswer: the keys answer the hook head where the lead rests;
// - arc: the semitones the line's peak climbs from the first to the last verse and drop; finalLift: the last drop's
//   octave (hypnotic styles stay in their register);
// - answerNotes: the length of the lead's answer to a singer.
struct GenreGrammar {
    HookFamily family;std::array<int,4> spans;bool guitarComp;
    double verseTension[2],dropTension[2],verseDensity,verseGate,breakGate,suspension;
    int interlock;bool keysAnswer;int arc,finalLift,answerNotes;
};
static const GenreGrammar& grammar(int genre){
    using F=HookFamily;
    static const GenreGrammar rows[]{
        {F::stab,   {4,2,4,3},false,{.45,.72},{.78,1.},.86,.94,1.04, .9,2,false,4,12,3},  // Piano House: four-bar lines, open voicings
        {F::sung,   {3,4,6,4},false,{.45,.70},{.75,1.},.84,.94,1.04,1.15,2,true ,5,12,4},  // Soulful
        {F::pulse,  {4,6,2,4},false,{.35,.55},{.60,.80},.80,.96,1.04,1.0,2,false,2, 0,2},  // Deep: hypnotic, stays in its register
        {F::sung,   {4,6,4,3},false,{.50,.80},{.80,1.},.88,.94,1.04,1.3,2,true ,5,12,4},  // Gospel: suspensions and big lifts
        {F::chopped,{2,3,4,2},true ,{.45,.70},{.75,1.},.84,.88,1.04, .6,2,true ,3,12,3},  // Jackin'
        {F::stab,   {2,4,3,4},true ,{.45,.70},{.75,1.},.84,.90,1.04, .6,2,true ,4,12,3},  // Piano Jack
        {F::chopped,{2,3,4,2},false,{.45,.70},{.75,1.},.84,.88,1.04, .7,2,true ,3,12,3},  // UK Garage
        {F::pulse,  {4,2,4,6},true ,{.40,.65},{.70,.95},1.0,.92,1.04, .7,3,false,2,12,2},  // Afro: layered, three parts interlock
        {F::chopped,{2,3,4,2},true ,{.45,.70},{.75,1.},.86,.92,1.04, .8,2,true ,3,12,3},  // Disco
        {F::stab,   {2,2,4,2},false,{.50,.75},{.80,1.},.82,.86,1.04, .6,2,false,3,12,3},  // '90s Piano: short riffs, clipped stabs, fewer suspensions
        {F::sung,   {3,6,4,6},false,{.50,.75},{.70,.95},.84,.96,1.04,1.3,2,false,4, 12,4},  // Neo Soul
        {F::sung,   {4,6,4,6},false,{.30,.50},{.55,.75},.78,1.0,1.08,1.1,2,false,3, 0,4},  // Chill: legato, stays low
        {F::stab,   {2,4,3,4},false,{.45,.70},{.75,1.},.84,.90,1.04, .5,2,true ,4,12,3},  // Dance Stabs
        {F::pulse,  {4,6,2,4},false,{.45,.70},{.75,1.},.84,.92,1.04, .5,2,false,0, 0,2},  // Techno: the loop is the hook
        {F::stab,   {2,4,3,4},false,{.45,.70},{.75,1.},.84,.92,1.04, .5,2,false,2,12,3},  // Electro House
        {F::chopped,{2,4,2,4},true ,{.40,.65},{.70,.95},1.0,.92,1.04, .7,3,true ,3,12,3}}; // Latin: two-bar clave phrases
    static_assert(std::size(rows)==numGenres);
    return rows[std::clamp(genre,0,numGenres-1)];
}
struct SectionPlan {int rhythmSpan=4,span=4,soloist=leadTrack,cadence=0,occurrence=0,lift=0,reach=0;double tension=.5,density=1,gate=1;};
struct SongIdentity {
    unsigned seed;
    HookFamily family;
    Gesture gesture;
    int peak, cadenceShape, climax;
    std::vector<SectionPlan> plan;
    // THE DROP'S TARGET, declared per song from the style: how many attacks a bar the drops strike against the verses
    // (Deep and Chill breathe: about as many, 1.00; every other style leads by a little, 1.03). The verse thinning works to
    // it and the checks read it from here
    double dropTarget=1.03;
    const SectionPlan& at(int section) const {static const SectionPlan none;return section>=0&&section<(int)plan.size()?plan[(size_t)section]:none;}
    int span(int section) const {return at(section).span;}
    int soloist(int section) const {return at(section).soloist;}
    int cadence(int section) const {return at(section).cadence;}
};
static SongIdentity computeIdentity(const Project& p){
    const auto& s=p.settings;const auto g=Genre(s.genre);
    const auto& gr=grammar(s.genre);const auto family=gr.family;
    const auto seed=mix(s.seed^unsigned(s.genre)*0x9e3779b9u);
    SongIdentity id{seed,family,Gesture(seed%5),int((seed>>5)%3),int((seed>>9)%3),int(mix(s.seed^0x7c1a5e3dU)%3),{}};
    {const auto ng=(Genre)normaliseGenre(s.genre);id.dropTarget=ng==Genre::deepHouse||ng==Genre::chill?1.:1.03;}
    // the verse span of the song, from the family's distribution (sung lines breathe in 3s and 6s, chopped ones in 2s)
    const int verseSpan=gr.spans[mix(seed+0x51u)%4];(void)g;   // a singer's verse is phrased in twos or fours (never threes or sixes): the plan follows the voice
    const bool guitarComp=s.guitarLead||gr.guitarComp;
    const int comp=(mix(seed^0x5bd1e995u)%4==0)!=guitarComp?3:0,other=comp==3?0:3;
    const int n=(int)p.sections.size();id.plan.resize((size_t)n);
    int lastDrop=-1,drops=0,mains=0;for(int k=0;k<n;++k){const auto t=p.sections[(size_t)k].type;if(t==Section::drop&&(k==0||p.sections[(size_t)k-1].type!=Section::drop)){++drops;lastDrop=k;}if(t==Section::main)++mains;}
    int lastMainBeforeFinal=-1;for(int k=0;k<lastDrop;++k)if(p.sections[(size_t)k].type==Section::main)lastMainBeforeFinal=k;
    std::array<int,6> seen{};int dropIndex=0,mainIndex=0;
    for(int k=0;k<n;++k){auto& sp=id.plan[(size_t)k];const auto t=p.sections[(size_t)k].type;sp.occurrence=seen[(size_t)t]++;
        const auto next=k+1<n?p.sections[(size_t)k+1].type:Section::outro;const bool last=k+1>=n;
        sp.cadence=last||next==Section::outro?0:(next==Section::drop||next==Section::buildup)?1:next==Section::breakdown?2:(sp.occurrence%2);
        switch(t){
            case Section::main:{const double progress=mains>1?double(mainIndex)/(mains-1):0.;++mainIndex;
                // A singer can change the melodic phrase length without rewriting the rhythm section.
                sp.rhythmSpan=verseSpan;
                if(k==lastMainBeforeFinal&&mains>1&&verseSpan!=6&&verseSpan!=3)sp.rhythmSpan=verseSpan==2?4:6;
                sp.span=s.vocalsPresent?(verseSpan==2?2:4):sp.rhythmSpan;
                sp.soloist=k==lastMainBeforeFinal&&mains>1?other:comp;
                sp.tension=gr.verseTension[0]+(gr.verseTension[1]-gr.verseTension[0])*progress;sp.density=std::min(1.,gr.verseDensity+.12*progress);
                sp.gate=gr.verseGate+(1-gr.verseGate)*.75*progress;sp.lift=0;sp.reach=int(std::lround(gr.arc*progress));break;}
            case Section::drop:{const bool fin=k==lastDrop&&drops>1;const bool head=k==0||p.sections[(size_t)k-1].type!=Section::drop;const double progress=drops>1?double(dropIndex)/(drops-1):1.;if(head)++dropIndex;
                sp.span=4;sp.soloist=leadTrack;sp.tension=gr.dropTension[0]+(gr.dropTension[1]-gr.dropTension[0])*progress;sp.density=1;sp.gate=1;
                sp.lift=fin?gr.finalLift:0;sp.reach=fin?0:int(std::lround(gr.arc*progress));break;}
            case Section::breakdown:sp.span=(mix(seed+unsigned(sp.occurrence)*0x2545f491u)&1)?2:4;sp.soloist=0;sp.tension=.3;sp.density=.8;sp.gate=gr.breakGate;break;   // the break holds its notes
            case Section::buildup:sp.span=2;sp.soloist=comp;sp.tension=.7;sp.density=1;sp.gate=.9;break;
            case Section::intro:sp.span=4;sp.soloist=comp;sp.tension=.2;sp.density=.85;sp.gate=.95;break;
            case Section::outro:sp.span=4;sp.soloist=comp;sp.tension=.2;sp.density=.85;sp.gate=1;break;}
        // the character colours every section of the arc, its shape stays the genre's (the drop keeps every note: full by contrast)
        const auto& who=persona(songCharacter(s.seed,s.genre));sp.tension=std::clamp(sp.tension+who.tension,.1,1.);sp.gate=std::clamp(sp.gate*who.gate,.72,t==Section::intro||t==Section::outro?1.:1.12);   // (the mix passages never ring past their phrase)
       
        if(t!=Section::drop&&t!=Section::buildup)sp.density=std::clamp(sp.density+.12*who.density,.6,1.);}
    return id;
}
// the plan is read by some twenty passes per generation: it depends only on the seed, the genre, the singer,
// the guitar lead and the form, so it is computed once per song shape and reused (per thread)
static const SongIdentity& identity(const Project& p){
    struct Cache {bool valid=false;unsigned seed=0;int genre=0;bool vocals=false,guitar=false;std::vector<int> form;SongIdentity id{};};
    static thread_local Cache cache;const auto& s=p.settings;
    const bool same=cache.valid&&cache.seed==s.seed&&cache.genre==s.genre&&cache.vocals==s.vocalsPresent&&cache.guitar==s.guitarLead&&cache.form.size()==p.sections.size()
        &&std::equal(p.sections.begin(),p.sections.end(),cache.form.begin(),[](const auto& sec,int t){return int(sec.type)==t;});
    if(!same){cache.id=computeIdentity(p);cache.seed=s.seed;cache.genre=s.genre;cache.vocals=s.vocalsPresent;cache.guitar=s.guitarLead;
        cache.form.clear();for(const auto& sec:p.sections)cache.form.push_back(int(sec.type));cache.valid=true;}
    return cache.id;
}
struct LeadStyle {std::vector<const char*> cells;double step,repeat,leap;int centre,width;bool legato,pentatonic,hypnotic;double accent;};
const LeadStyle& leadStyle(int genre){
    static const LeadStyle styles[]{
        {{"x..x..x...x.x...","x.x...x.x...x...","..x...x...x.x.x."},.45,.15,.25,74,9,false,false,false,.25},   // Piano House: anthem hooks
        {{"x...x.x.....x...","x.....x.x..x....","..x.x...x......."},.65,.10,.10,72,8,true,true,false,.15},     // Soulful: sung, stepwise
        {{"x.....x...x.....","x.......x...x...","..x...x.......x.","x...x.....x.....","x.......x.x.....","....x...x...x..."},.60,.20,.10,67,7,true,false,true,.10},     // Deep: sparse, long
        {{"x.x.x...x.x.x...","x..x..x.x.......","..x.x.x.x.x....."},.65,.05,.20,74,10,true,true,false,.20},   // Gospel: runs
        {{"x.xx..x.x.xx..x.","..x...xx..x...x.","x..x.x..x..x.x.."},.30,.40,.20,70,6,false,false,false,.35},  // Jackin': chopped repeats
        {{"x..x..x.x..x..x.","x.x..x.x..x.x...","..x..x..x..x.x.."},.40,.30,.20,72,7,false,false,false,.30},  // Jackin' Piano
        {{"x...x..x..x...x.","..x..x....x..x..","x..x....x..x...."},.45,.25,.20,70,7,false,false,false,.25},  // Garage: skipping
        {{"x..x..x.x..x..x.","..x.x..x..x.x...","x.x..x..x.x..x.."},.40,.35,.15,69,7,false,true,true,.30},    // Afro: 3-3-2 calls, pentatonic
        {{"x.xx.x.xx.x..xx.","..x.xx.x..x.xx..","x..x.xx.x..x.x.."},.45,.25,.20,72,8,false,false,false,.35},  // Funky & Disco
        {{"x...x...x...x.x.","x..x..x..x..x...","x.x...x...x.x..."},.40,.20,.30,74,10,false,false,false,.25}, // '90s Piano House
        {{"x....x...x......","..x.....x..x....","x.......x.x.....","...x..x.....x...","x..x......x....."},.70,.05,.15,70,9,true,true,false,.10},    // Neo Soul: lazy, stepwise
        {{"x.......x.......","x.....x...x.....","..x.....x.......","x...........x...","x...x.......x...","....x.....x...x."},.70,.10,.10,69,7,true,false,true,.05},    // Chill: long notes
        {{"x.x.x.x.x.x.x.x.","x..x..x..x..x.x.","x.x..x.x..x.x.x."},.35,.30,.30,76,12,false,false,false,.30}, // Dance Stabs: big intervals
        {{"x..x..x.x..x..x.","x...x...x...x...","..x...x...x...x."},.15,.65,.15,67,5,false,false,true,.30},   // Techno: hypnotic repeats
        {{"x.x..x.x..x.x.x.","x..x.x..x..x.x..","..xx..x...xx..x."},.30,.35,.30,72,12,false,false,false,.35}, // Electro: octave jumps
        {{"x.x.x.x..x.x.x..","..x.x.x.x.x.x.x.","x.x..x.x.x..x.x."},.60,.10,.20,74,9,false,false,false,.25},  // Latin: montuno-like runs
    };
    return styles[(size_t)std::clamp(genre,0,(int)std::size(styles)-1)];
}
// Keep the song's pulse and first offbeat. At phrase endings let one
// later accent answer it, in the rhythmic vocabulary of this player.
// All parts read the same section-relative bar, including partial takes.
struct PhraseAccents {
    unsigned home,answer,turn;
    const SongIdentity& plan;
    bool slow;
    explicit PhraseAccents(const Project& p)
        :home(accentCell(p.settings.seed,p.settings.genre)),answer(home),turn(home),
         plan(identity(p)),slow(leadStyle(p.settings.genre).hypnotic){
        const auto& cells=leadStyle(p.settings.genre).cells;
        const auto who=songCharacter(p.settings.seed,p.settings.genre);
        const unsigned draw=mix(plan.seed^0x9f827413U);
        const bool early=who==Character::syncopated||who==Character::aggressive;
        const auto vary=[&](bool anticipate,unsigned avoid){
            for(size_t j=0;j<cells.size();++j){
                const char* rhythm=cells[(draw+j)%cells.size()];
                for(int step=15;step>=6;--step){
                    const unsigned bit=1u<<step;
                    if(step%4==0||rhythm[step]!='x'||(home&bit))continue;
                    // Move a secondary stress, never the first syncopation.
                    // A sparse figure can add a pickup instead.
                    unsigned candidate=home;
                    for(int d=1;d<=4;++d){
                        const int old=step+(anticipate?d:-d);
                        if(old<=0||old>=16||old%4==0||!(home&(1u<<old)))continue;
                        if(home&((1u<<old)-1u)&0xeeeeu)candidate&=~(1u<<old);
                        break;
                    }
                    if(candidate==home&&(who==Character::minimal||who==Character::relaxed))continue;
                    if(candidate&((bit<<1)|(bit>>1)))continue;
                    candidate|=bit;
                    if(candidate!=avoid)return candidate;
                }
            }
            return home;
        };
        answer=vary(early,home);
        turn=vary(!early,answer);
    }
    unsigned at(const Project& p,int si,long step)const{
        if(si<0)return home;
        const auto& sec=p.sections[(size_t)si];
        if(sec.type!=Section::main&&sec.type!=Section::drop)return home;
        const auto& sp=plan.at(si);
        const int bar=int(step/16)-int(p.sectionStart(si)/4.);
        const int span=slow?8:sp.rhythmSpan;
        if(bar<0||bar>=sec.bars||bar%span!=span-1)return home;
        if(span==2&&bar%4!=3)return home;   // in two-bar phrases the second answer turns: every other bar would be a new loop
        const bool returning=(bar/std::max(4,span)+sp.occurrence)%2!=0;
        return returning&&turn!=home?turn:answer;
    }
};

}
// A melody a listener can follow: in each 8-bar phrase the lead's third pair of bars returns to the
// motif of the first (A B A' B'), and the fourth to the second with its last note resolving on a chord
// tone. The motif keeps its rhythm and its shape; it moves by the diatonic step that puts the most of
// its beats on the new chord's tones (sequence), so it follows the harmony. A pair with no lead
// (the singer's bars, a rest) stays empty.
static void leadMotifs(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.instrument=="sample")return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.size()<6||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),length=p.clipLength(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto plan=identity(p);const int span=p.sections[si].type==Section::main?plan.span(si):4;
        const double phraseOrigin=p.sectionStart(si)-at;bool changed=false;
        int lo=127,hi=0;for(const auto& n:c.notes){lo=std::min(lo,n.pitch);hi=std::max(hi,n.pitch);}   // the motif stays inside the take's own range
        auto block=[&](double from){std::vector<Note> out;for(const auto& n:c.notes)if(n.start>=from-1./16.&&n.start<from+8-1./16.)out.push_back(n);return out;};
        auto inScale=[&](int pitch,double beat){const auto h=activeHarmony(p,std::max(0,p.sectionAtBeat(at+beat+.01)));const auto& iv=sgk::scaleIntervals(h.scale);const int pc=((pitch-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
        auto chordTone=[&](int pitch,double beat){const int s=std::max(0,p.sectionAtBeat(at+beat+.01));const auto ch=chordAtBeat(activeHarmony(p,s),at+beat+.01);const int iv=((pitch-ch.rootPc)%12+12)%12;return iv==0||iv==ch.third||iv==ch.fifth||(ch.seventh>0&&iv==ch.seventh);};
        const double unit=span==3||span==2?4.:8.;   // the motif: one bar in phrases of two or three bars, two bars otherwise
        auto blockOf=[&](double from,double size){std::vector<Note> out;for(const auto& n:c.notes)if(n.start>=from-1./16.&&n.start<from+size-1./16.)out.push_back(n);return out;};
        auto snapScale=[&](int q,double b){if(inScale(q,b))return q;for(int d:{-1,1,-2,2})if(inScale(q+d,b))return q+d;return q;};
        auto place=[&](const std::vector<Note>& motif,double from,double to,bool resolve,double size=8.){
            const auto target=blockOf(to,size);if(motif.size()<3||target.size()<2||to+size>length+1e-6)return;
            int best=0;double bestScore=-1e9;
            for(int shift=-5;shift<=5;++shift){double score=-std::abs(shift)*.05;bool ok=true;
                for(const auto& n:motif){const double b=n.start-from+to;const int q=snapScale(n.pitch+shift,b);if(q<std::max(lo,t.engine.rangeLow)||q>std::min(hi,t.engine.rangeHigh)||!inScale(q,b)){ok=false;break;}
                    const bool onBeat=std::abs(b-std::round(b))<1./16.;if(onBeat)score+=chordTone(q,b)?1.:-.5;}
                if(ok&&score>bestScore){bestScore=score;best=shift;}}
            if(bestScore<=-1e8)return;
            double first=1e9,last=0;for(const auto& n:target){first=std::min(first,n.start);last=std::max(last,n.start+n.length);}   // where the lead was playing: a stop or a rest stays silent
            std::vector<Note> placed;
            for(size_t i=0;i<motif.size();++i){Note n=motif[i];n.start=n.start-from+to;n.pitch=snapScale(n.pitch+best,n.start);if(n.start<first-.5||n.start>=last)continue;n.length=std::min(n.length,last-n.start);
                if(resolve&&i+1==motif.size()&&!chordTone(n.pitch,n.start))for(int d:{-1,1,-2,2,-3,3})if(chordTone(n.pitch+d,n.start)&&n.pitch+d>=lo&&n.pitch+d<=hi){n.pitch+=d;break;}
                placed.push_back(n);}
            // a development that leaves a bar on one key (three or more notes, one pitch: an inverted line snapped to the
            // scale can) is no development: the bars keep what they had
            for(size_t i=0;i<placed.size();){const int bar=(int)std::floor(placed[i].start/4+1e-9);size_t j=i;bool same=true;while(j<placed.size()&&(int)std::floor(placed[j].start/4+1e-9)==bar){same=same&&placed[j].pitch==placed[i].pitch;++j;}if(same&&j-i>=3)return;i=j;}
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=to-1./16.&&n.start<to+size-1./16.;}),c.notes.end());
            c.notes.insert(c.notes.end(),placed.begin(),placed.end());
            changed=true;};
        // THE MOTIF IS DEVELOPED, not only repeated: after its statement it comes back moved with the harmony
        // (sequence), cut to its head and said twice (fragmentation), turned upside down (inversion) or at half speed
        // (augmentation). The family leans (a sung line augments and sequences, a chopped one fragments), the phrase
        // and the section's role choose; the phrase's last unit keeps its own cadence. Four-bar verses keep A B A' B'.
        auto transform=[&](std::vector<Note> m,double from,int kind){if(m.empty())return m;
            if(kind==1){std::vector<Note> head;for(const auto& n:m)if(n.start<from+unit/2-1./16.)head.push_back(n);if(head.size()<2)return m;m=head;for(const auto& n:head){Note x=n;x.start+=unit/2;m.push_back(x);}}
            else if(kind==2){const int axis=m.front().pitch;for(auto& n:m)n.pitch=axis-(n.pitch-axis);}
            else if(kind==3){std::vector<Note> out;for(const auto& n:m)if(n.start<from+unit/2-1./16.){Note x=n;x.start=from+(n.start-from)*2;x.length=std::min(n.length*2,unit-(x.start-from));out.push_back(x);}if(out.size()>=2)m=out;}
            return m;};
        static constexpr int lean[4][4]{{0,3,0,2},{1,0,1,2},{1,1,0,0},{2,0,1,3}};   // sung, chopped, pulse, stab
        const int occurrence=plan.at(si).occurrence;
        if(span==4){
            // a phrase that opens like the one before develops differently: the same call never gets the same answer twice
            int previousKind=-1;std::vector<std::pair<long,int>> previousCall;
            for(double phrase=phraseOrigin;phrase+32<=length+1e-6;phrase+=32){if(phrase<0)continue;
                int kind=lean[int(plan.family)][mix(plan.seed+unsigned(occurrence)*977u+unsigned(phrase))%4];if(kind==3)kind=0;
                std::vector<std::pair<long,int>> call;for(const auto& n:block(phrase))call.push_back({std::lround((n.start-phrase)*8),n.pitch});
                if(kind==previousKind&&call==previousCall)kind=(kind+1)%3;previousKind=kind;previousCall=call;
                place(transform(block(phrase),phrase,kind),phrase,phrase+16,false);place(block(phrase+8),phrase+8,phrase+24,true);}}
        else{const double phraseBeats=span*4.;
            for(double phrase=phraseOrigin;phrase+phraseBeats<=length+1e-6;phrase+=phraseBeats){if(phrase<0)continue;
                const auto motif=blockOf(phrase,unit);const int units=(int)std::lround(phraseBeats/unit);
                for(int u=1;u<units-(span==2?0:1);++u){const int kind=lean[int(plan.family)][mix(plan.seed+unsigned(occurrence)*977u+unsigned(phrase*4)+unsigned(u)*131u)%4];
                    place(transform(motif,phrase,kind),phrase,phrase+u*unit,false,unit);}}}
        if(changed){std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});tidyNotes(c,length);}}
}
// THE HOOK: a song has one. A two-bar figure per song (syncopated, a long note, a peak, rests), written in chord
// tones so it follows the harmony, comes back every two bars in every drop, its last return closing on another tail.
// The lead's phrases never returned (similarity 0.17)
// while the band stayed put: a hit is the other way round. Regenerating the lead draws another hook.
static bool playsIn(const Project& p,int ti,double from,double to){const auto& t=p.tracks[(size_t)ti];if(t.mute)return false;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);
        for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(b>=from-1./32.&&b<to-1./32.)return true;}}return false;}

// Pick a recurring foreground role from the song, independent of track
// regeneration order. The opening and the closing call stay with the lead.
static bool keysAnswer(const Project& p,int si,int cycle){
    if(p.settings.vocalsPresent || p.tracks[0].mute || p.tracks[leadTrack].mute ||
       p.tracks[0].freeTimeline || p.tracks[leadTrack].freeTimeline ||
       p.tracks[0].locked || p.tracks[leadTrack].locked ||
       p.tracks[0].engine.pattern==sgk::userPatternIndex() ||
       p.tracks[leadTrack].engine.pattern>=0 || p.tracks[leadTrack].instrument=="sample" ||
       p.tracks[0].instrument=="sample" || si<0 || si>=int(p.sections.size()) ||
       p.sections[si].type!=Section::drop)return false;
    for(int ti:{0,leadTrack}){
        const auto& clips=p.tracks[ti].clips;
        if(si>=int(clips.size()) || clips[si].locked || clips[si].loopLength>0 ||
           clips[si].audioOffset>=0 || std::abs(p.clipStart(ti,si)-p.sectionStart(si))>.001)return false;
    }
    const auto identity=mix(p.settings.seed^unsigned(p.settings.genre+1)*0x9e3779b9U);
    int prior=0;
    for(int i=0;i<si;++i)prior+=p.sections[i].type==Section::drop;
    if(!prior && cycle==0)return false;
    const auto& style=leadStyle(p.settings.genre);
    // Sustained parts get a longer arc. Percussive parts can trade
    // earlier, or carry the answer across returning refrains.
    const int position=cycle+prior;
    if(style.hypnotic)return position%3==int(identity%3);
    return (identity&2U) ? position%2==int(identity&1U) : prior>0;
}

// Carry the upper voice of the player's own repeated chord into a gap
// in the answer bar. Preserve the lower attack, harmony and release.
static void keysEcho(Project& p,const std::function<bool(int,int)>& fresh){
    if(int(p.tracks.size())<=leadTrack || isElectronicGenre(p.settings.genre))return;
    if(grammar(p.settings.genre).keysAnswer && !p.settings.vocalsPresent)return;   // one answering voice: these styles answer with the hook's head (hookAnswer)
    auto& keys=p.tracks[0];
    const auto& style=leadStyle(p.settings.genre);
    for(int si=0;si<int(p.sections.size()) && si<int(keys.clips.size());++si){
        if(p.sections[si].type!=Section::drop || !fresh(0,si))continue;
        auto& notes=keys.clips[si].notes;
        const double at=p.sectionStart(si);
        const auto harmony=activeHarmony(p,si);
        for(int bar=3;bar<p.sections[si].bars;bar+=8){
            if(!keysAnswer(p,si,bar/8))continue;
            const double begin=bar*4.;
            if(playsIn(p,leadTrack,at+begin,at+begin+4.))continue;
            for(size_t i=1;i<notes.size();){
                const auto first=i++;
                const double start=notes[first].start;
                if(start>=begin+3.)break;
                while(i<notes.size() && notes[i].start-start<.08)++i;
                if(start<begin-.04 || i-first<3 || notes[first-1].start>start-.2)continue;
                auto top=std::max_element(notes.begin()+first,notes.begin()+i,
                    [](const Note& a,const Note& b){return a.pitch<b.pitch;});
                bool repeated=false;
                for(size_t j=first;j>0 && notes[first-1].start-notes[j-1].start<.08;--j)
                    repeated|=notes[j-1].pitch==top->pitch;
                if(!repeated)continue;
                const double delay=style.legato?.5:.25;
                const double reply=top->start+delay;
                if(top->length<delay+.12 || (i<notes.size() && notes[i].start<reply+.15))continue;
                const auto a=chordAtBeat(harmony,at+top->start+.001);
                const auto b=chordAtBeat(harmony,at+reply+.001);
                if(a.rootPc!=b.rootPc || a.third!=b.third || a.fifth!=b.fifth)continue;
                top->start=reply;
                top->length-=delay;
                std::stable_sort(notes.begin()+first,notes.begin()+i,byStartPitch);
                break;
            }
        }
    }
}

// THE HOOK'S SIGNATURE: the head notes leadHook wrote (clip, start, length, pitch, statement). Later passes colour
// the line; headGuard puts the head's intervals and rhythm back where a pass bent them.
struct HeadNote{int ci;double start,length;int pitch,statement;bool answer=false;};
static void leadHook(Project& p,const std::function<bool(int,int)>& fresh,std::vector<HeadNote>* heads=nullptr){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.instrument=="sample"||t.engine.pattern>=0)return;
    struct H{double at,len;int tone;};
    // A POOL PER FAMILY: a sung hook breathes in long notes and steps, a chopped one repeats short syncopated cuts, a
    // pulse hook circles two or three tones in 3-3-2, a stab hook leaps on the offbeats (the anthem figures).
    static const std::vector<std::vector<H>> pools[4]{
        {   // sung
            {{.5,.5,0},{1,1.5,1},{2.5,.5,2},{3,1,1},{4.5,.5,2},{5,1,3},{6,1.75,2}},
            {{0,1.5,2},{1.5,.5,3},{2,2,4},{4.5,.5,3},{5,.5,2},{5.5,2,1}},
            {{.75,.25,1},{1,1.5,2},{3,1,3},{4.5,.5,2},{5,.5,1},{5.5,2,0}},
            {{0,1,0},{1,.5,1},{1.5,1.5,2},{3.5,.5,1},{4,1.5,3},{6,1.75,2}},
            {{.25,.5,1},{1,.5,2},{1.5,.5,3},{2,2,4},{5,.5,3},{5.5,.5,2},{6,1.5,1}},
            {{0,1,4},{1,.5,3},{1.5,1.5,2},{3.5,.5,1},{4,1.5,2},{6,1.75,0}},
            {{.5,1.5,3},{2,.5,4},{2.5,1,2},{3.5,.5,1},{4.5,.5,0},{5,2.5,1}}},
        {   // chopped
            {{0,.25,2},{.75,.25,2},{1.5,.25,3},{2,.5,2},{2.75,.25,1},{3.5,.5,2},{4,.25,2},{4.75,.25,2},{5.5,.25,4},{6,1,3}},
            {{.5,.25,0},{.75,.25,0},{1.25,.25,2},{2,.25,3},{2.5,.5,2},{4.5,.25,0},{4.75,.25,0},{5.25,.25,2},{6,1.5,1}},
            {{0,.5,3},{.75,.25,2},{1.5,.25,3},{2.25,.25,4},{3,.75,2},{4,.5,3},{4.75,.25,2},{5.5,.25,1},{6,1.5,0}},
            {{.25,.25,1},{.75,.25,2},{1.25,.25,1},{1.75,.75,3},{3.5,.5,2},{4.25,.25,1},{4.75,.25,2},{5.25,.25,1},{5.75,1.5,0}},
            {{.5,.25,2},{.75,.25,3},{1,1,4},{2.5,1,2},{4.5,.25,1},{4.75,.25,2},{5,1.5,3},{7,.5,1}},
            {{0,.25,4},{.5,.25,4},{1,.5,2},{1.75,.25,3},{2.5,.5,1},{3.5,.25,2},{4,.25,4},{4.5,.25,4},{5,.5,2},{6,1,0}},
            {{.25,.25,2},{.5,.25,1},{1,.25,2},{1.5,.5,4},{2.75,.25,3},{3,.75,1},{4.5,.25,2},{5,.75,3},{6,1.5,1}}},
        {   // pulse
            {{0,.5,0},{.75,.5,0},{1.5,.5,1},{2,1.5,0},{4,.5,0},{4.75,.5,0},{5.5,.5,2},{6,1.5,1}},
            {{.5,.75,1},{1.5,.5,1},{2.5,.5,0},{3,.75,1},{4.5,.75,1},{5.5,.5,2},{6.5,1,1}},
            {{0,.25,0},{.75,.25,1},{1.5,.25,0},{2,1,2},{4,.25,0},{4.75,.25,1},{5.5,.25,0},{6,1.5,1}},
            {{0,1,2},{1.5,.5,1},{2,.5,2},{3,.5,1},{4,1,2},{5.5,.5,1},{6,1.5,0}},
            {{.75,.25,0},{1,1,2},{2.5,.5,3},{3,.5,2},{4,.5,4},{4.75,.75,3},{5.5,.5,2},{6,1.5,0}},
            {{0,.5,1},{.75,.5,1},{1.5,.5,2},{2.5,1,1},{4,.5,1},{4.75,.5,2},{5.5,.5,3},{6,1.5,2}},
            {{.5,.5,2},{1.25,.25,2},{2,.5,1},{2.75,.75,2},{4.5,.5,3},{5.25,.25,2},{6,1.5,1}}},
        {   // stab
            {{.5,.5,0},{1,.5,1},{1.75,1.25,2},{3.5,.5,1},{4.75,.25,3},{5,.75,4},{5.75,1.75,2}},
            {{0,.75,2},{.75,.25,1},{1.5,.5,2},{2,1.5,3},{4.5,.5,4},{5,.5,3},{5.5,2,1}},
            {{.5,.25,2},{1.5,.25,4},{2,1,3},{3.5,.5,4},{4.5,.25,2},{5,.75,1},{6,1.5,2}},
            {{0,1.5,4},{1.75,.25,3},{2,.5,2},{2.75,.75,1},{4.5,.5,2},{5,.5,3},{5.75,1.25,2}},
            {{0,.5,4},{.75,.25,2},{1.5,.75,4},{2.5,1,1},{4.5,.5,0},{5,.5,2},{5.75,1.75,4}},
            {{0,.5,0},{.5,.5,2},{1.5,1,4},{3,.5,2},{4,.5,0},{4.5,.5,4},{5.5,2,2}},
            {{.75,.25,2},{1,.75,4},{2,.5,0},{2.75,1.25,2},{4.75,.25,4},{5,.75,2},{6,1.5,0}}}};
    // EVERY STYLE HAS ITS OWN TUNES: four repertoires served fourteen styles, so with the same draw Soulful, Gospel, Neo Soul and Chill sang the same opening bar.
    // Each style now writes its hook on seven phrases of its own or more, two bars each. A digit strikes a step of the scale (0..8 = 1 2 3 5 6 8 9 10 12) on its
    // sixteenth, a dash holds it, a dot is silence. The machines keep their riffs.
    static const char* const idioms[numGenres][10]{
        {"4--4--3-2---....|..2-3-4-3-2-----","0-2-4-----4-3-..|2-2-3-----2-0-..","..4-4-5-4---2-..|..2-2-3-2---0-..","4---3-2---3-4-..|4---3-2---1-0-..","2-2-..4---3---..|2-2-..3---2---..","5--4--2-..4-----|5--4--2-..0-----","0---2---4-5-4-..|..3-2-..1-0-----"},   // Piano House: the anthem, quarters and pushes
        {".12---3-2-......|..2-1---0-......","..2-3-4-----3-2-|..3-2-1-------..","4-----3-2---....|.23-----2-1-0---","...12---..3-2---|...23---..2-0---","2---..34----3---|2---..23----0---","..4---5-4---..3-|2---..1-2-------",".34-4---..3-2-..|.23-3---..1-0-.."},   // Soulful: a pickup, then the long note
        {"..0-----2-......|..0-----1-....0-","0-----2-----..2-|0-----3-----2---","...2--..2---....|...2--..3---0---","2-------..1-0---|2-------..2-0---","......3---2-..0-|......3---1-0---","0--.0-....2-----|0--.0-....1-----","..4---..3-----2-|..4---..2-----0-","...0------2--...|...0------1--...","0-----..3---..2-|0-----..2---....","......2---3-----|......2---0-----"},   // Deep House: few notes, late in the bar
        {"0-1-2-4-----5-4-|..4-2-1-0-----..","..2345--4---2-..|..1234--2---0-..","4-4-5---4-2-..4-|5-4-2---1-0-....","2-34----4-5-4---|2-34----2-1-0---","...4-5-7---5-4-.|...2-3-4---2-0-.","7---5-4-2-4-----|5---4-2-1-0-----","0-2-0-2-4---....|0-2-4-2-0---...."},   // Gospel: runs that climb to a held note
        {"2.22..3.2..2....|2.22..3.1.0-....","..0.02..3-..2...|..0.02..1-..0...","3..3..4.3.2.....|3..3..2.1.0.....","0...2.2...3.22..|0...2.2...1.00..",".4.4..4-..3.2...|.4.4..3-..1.0...","2.4.2...2.4.3-..|2.4.2...2.1.0-..","5..54..2....4-..|5..54..2....0-.."},   // Jackin' House: one word, chopped
        {"4..4..3-..3.2-..|4..4..3-..1.0-..","..2.4..5.4-...2.|..2.4..2.0-.....","0.2..4..4.2..0..|0.2..4..3.2..0..",".4-.4-.3..2-....|.4-.4-.2..0-....","5..2..5..2..4-..|5..2..4..2..0-..","2-..3.4-..4.3.2.|2-..3.4-..2.1.0.","7...5..4...5.4..|7...5..4...2.0.."},   // Jackin' Piano: the riff of a right hand
        {"2..2...3-..2....|2..2...1-..0....","...4.3...4..2-..|...4.3...2..0-..","0.....23...2.3-.|0.....23...1.0-.",".3..3-..2...3...|.3..3-..1...0...","4.....4.3..2..0.|4.....2.1..0....","..2...2.4-.3....|..2...2.3-.0....","5-.4...2...4.5..|5-.4...2...1.0..",".2...4-..3.2....|.2...3-..1.0....","2...3.4....3..2.|2...3.4....1..0.","...2..4-...5.4..|...2..3-...1.0.."},   // Garage: it skips the beat
        {"0--0--2-..1--...|0--0--3-..2--...","..2..3..2--.0---|..2..3..1--.0---","2..2.3..2..0....|2..2.3..2..1--..","0.....2..3..2---|0.....2..1..0---","...4..3..4..2---|...4..3..2..0---","3--.2-.3--.0----|3--.2-.1--.0----",".2.2..3.2...1---|.2.2..3.1...0---","0..0..3...2.2---|0..0..3...1.0---","..4.3..2..0-....|..4.3..2..3-..2-","3...2..0..2-..3-|3...2..0..1-0---"},   // Afro House: threes over the beat
        {"..4.45..4...2-..|..4.45..2...0-..","4-4...5.4.2.....|4-4...3.2.0.....","..7...5...4.45-.|..7...5...2.10-.","0.2.4-..5.4.2-..|0.2.4-..3.2.0-..",".44...3.2...4.4.|.44...3.2...0...","7-..5.4.4-..2.4.|7-..5.4.2-..0...","2..2.24-....3.2.|2..2.24-....1.0."},   // Funky & Disco: the off-beat and its sixteenth
        {"4--4--5-4---2---|4--4--2-1---0---","..0-..2-..4---2-|..0-..2-..3---0-","2-..2-4-..4-5-..|2-..2-4-..2-0-..","5-4-..4---..2-4-|5-4-..2---..0---","0---..4-5---4-..|0---..3-2---0-..","7-----5-4-2-....|5-----4-2-0-....","..5-5---4-..4-2-|..3-3---2-..1-0-"},   // '90s Piano House: chords that answer themselves
        {"...2-4----..3-..|.....2-3----0-..","..4---..32----..|.......2-1-0---.",".....3-4-3---...|.....2-3-0---...","3------.2--4----|.......3-2--0---","...4---3-...21--|...3---2-...0---","5--4----...3----|5--3----...2----",".4---.3-2-----..|.3---.2-0-----.."},   // Neo Soul: it comes in late
        {"2-------4-----3-|2-------1-----..","....4-----3-2---|....3-----1-0---","0-----2---4-----|3-----2---0-----","5---------4---..|..3---2---0-----","..2-------3---4-|..4-------3---2-","4-----5---......|4-----3---2-0---","2---3-------0---|2---1-------0---","......4-------3-|......2-------0-","0---------2-3---|0---------1-0---","....2-----------|..3---1-----0---"},   // Chill: long notes
        {"0-..4-..7-..4-..|0-..4-..5-..2-..","4-4-..7---..4-..|4-4-..5---..2-..","7...4...7.5.4...|7...4...5.4.2...","..0-..4-..0-..5-|..0-..4-..2-..0-","0-0-7---..5-..4-|0-0-5---..4-..2-","4-..0-4-..7-....|4-..0-4-..2-....","5---..2-5---..7-|5---..2-4---..0-"},   // Dance Stabs: wide intervals, plain rhythm
        {},{},
        {"0-2-.4-4.2-.4---|.2-.3-2-..0-....","..4-4-.4-.3-2---|2..2..3-..1-0---","4..3..2-..3-4---|..4-3-..2-0-....",".4.4-.3-.3-.2---|0-..2-.4..2-0---","0..2..4...5-4---|..3-2-..1-0-....","2.4.2.4.5--.4-..|..3-2-..1-0-....","7-.5-.4-..5-4---|..4-..2-1-..0---","2..4..5-..4-2---|..4-2-..1-0-....",".2.4-.5-..4-2---|2-..3-..2-..0---","4-.2-.4-..5.4---|..5-4-..2-..0---"}};   // Latin House: one bar of three, one of two
    const auto plan=identity(p);const int styleIndex=normaliseGenre(p.settings.genre);
    std::vector<std::vector<H>> hooks;for(const char* text:idioms[styleIndex]){if(!text)continue;std::vector<H> line;int k=0;for(const char* c=text;*c;++c){if(*c=='|')continue;if(*c>='0'&&*c<='8')line.push_back({k*.25,.25,*c-'0'});else if(*c=='-'&&!line.empty())line.back().len+=.25;++k;}hooks.push_back(std::move(line));}
    if(hooks.empty())hooks=pools[int(plan.family)];
    // Keep the take's rhythmic figure. Give the head and closing answer
    // different scale-degree shapes for each family.
    static constexpr int shapes[][3][4]{
        {{0,2,3,2},{3,2,1,0},{1,0,2,4}},
        {{2,2,0,3},{0,3,0,0},{3,1,1,2}},
        {{0,0,1,0},{2,1,2,2},{0,2,0,1}},
        {{0,4,2,3},{3,0,3,4},{1,3,0,3}}
    };
    const auto& ending=shapes[int(plan.family)][plan.cadenceShape];
    const std::vector<H> tail{{4.5,.5,ending[0]},{5,.5,ending[1]},{5.5,.5,ending[2]},{6,1.75,ending[3]}};
    // one hook per song: drawn from the first drop's (or verse's) lead take, so a lead regeneration draws another
    std::uint32_t seed=0;for(int want:{(int)Section::drop,(int)Section::main})for(size_t ci=0;ci<t.clips.size()&&!seed;++ci){const int si=p.sectionAtBeat(p.clipStart(leadTrack,(int)ci)+.01);if(si>=0&&(int)p.sections[(size_t)si].type==want&&!t.clips[ci].notes.empty())seed=t.clips[ci].motifSeed?t.clips[ci].motifSeed:t.clips[ci].seed?t.clips[ci].seed:1u;}   // the take's idea (motif), not its performance: one drop regenerated sings the song's hook again
    if(!seed)return;
    // seven figures per family, each drawn an 8th later or not, a degree higher or not, and mirrored or not: 56 hooks
    const auto v=mix(seed^0x2545f491U^(std::uint32_t)styleIndex*0x9e3779b1U);   // (and each style draws for itself)
    // ONE SONG IN FOUR TAKES THE FAMILY'S MEMORABLE LEAP (a sixth up from the third, then down by step; the sixth cut and
    // repeated; the pulse on that sixth; the anthem's sixth landing on the tenth): they start and land on the guide tones: the others keep their pool, chosen as before
    static const std::vector<H> leaps[4]{
        {{.75,.25,2},{1,1.5,5},{2.5,.5,4},{3,1,3},{4.5,.5,4},{5,.5,3},{5.5,2,2}},
        {{0,.25,2},{.5,.25,5},{1,.5,4},{1.75,.25,5},{2.5,.75,3},{4,.25,2},{4.5,.25,5},{5,.5,4},{6,1.5,3}},
        {{0,.5,2},{.75,.5,5},{1.5,.5,4},{2,1.5,5},{4,.5,2},{4.75,.5,5},{5.5,.5,4},{6,1.5,3}},
        {{.5,.5,2},{1,.75,5},{2,.5,4},{2.75,1.25,7},{4.5,.5,2},{5,.75,5},{6,1.5,7}}};
    // and its mirror, the falling leap (from the tenth or the third across the octave, back by step), half of those songs
    static const std::vector<H> falls[4]{
        {{.75,.25,7},{1,1.5,2},{2.5,.5,3},{3,1,4},{4.5,.5,3},{5,.5,4},{5.5,2,2}},
        {{0,.25,7},{.5,.25,2},{1,.5,3},{1.75,.25,2},{2.5,.75,5},{4,.25,7},{4.5,.25,2},{5,.5,3},{6,1.5,2}},
        {{0,.5,2},{.75,.5,7},{1.5,.5,5},{2,1.5,4},{4,.5,2},{4.75,.5,7},{5.5,.5,5},{6,1.5,7}},
        {{.5,.5,7},{1,.75,3},{2,.5,4},{2.75,1.25,2},{4.5,.5,7},{5,.75,3},{6,1.5,2}}};
    // A LINE ONE CAN SING: the gesture, the mirror and the raised degree could stack leaps on leaps (an eleventh down, a sixteenth up, a ninth down in
    // one bar of Jackin' Piano). No step wider than an octave; a leap of a fifth or more is followed by a small step, turning back, or by the
    // note it came from, the bounce of a riff. The tone that breaks the rule goes to the nearest one that keeps it; rhythm and repetitions stay.
    const auto singable=[](std::vector<H>& line,int before=-1){
        static constexpr int degree[]{0,1,2,4,5,7,8,9,11};const auto d=[&](int tone){return degree[std::clamp(tone,0,8)];};
        std::vector<int> was;for(const auto& h:line)was.push_back(std::clamp(h.tone,0,8));
        for(size_t i=0;i<line.size();++i){const int last=i?line[i-1].tone:before;if(last<0)continue;const int older=i>1?line[i-2].tone:i==1?before:-1;
            if(i&&was[i]==was[i-1]){line[i].tone=last;continue;}   // (a repeated note stays repeated)
            const int leap=older<0?0:d(last)-d(older);
            const auto good=[&](int tone){const int move=d(tone)-d(last);if(std::abs(move)>7)return false;if(std::abs(leap)<4)return true;return std::abs(move)<=2||(std::abs(move)<=3&&move*leap<0)||(tone==older&&std::abs(leap)<=5);};
            if(good(was[i])){line[i].tone=was[i];continue;}
            int best=-1,cost=99;for(int tone=0;tone<=8;++tone){if(tone==last||!good(tone))continue;const int c=2*std::abs(d(tone)-d(was[i]))+((d(tone)-d(last))*leap>0?1:0);if(c<cost){cost=c;best=tone;}}
            if(best>=0)line[i].tone=best;}};
    const auto drawHook=[&](unsigned v){
    std::vector<H> hook=((v>>20)&3)==0?((v>>23)&1?falls[int(plan.family)]:leaps[int(plan.family)]):hooks[(size_t)(v%hooks.size())];
    // The pool figure IS the signature: its head keeps its own intervals, rhythm and accents (no shape overwrite).
    switch(plan.gesture){
        case Gesture::repeat:hook[1].tone=hook[0].tone;break;
        case Gesture::leap:hook[1].tone=hook[0].tone>=3?0:4;break;
        case Gesture::chant:hook[2].tone=hook[0].tone;break;
        case Gesture::syncopation:hook[0].len=std::min(.25,hook[0].len);break;
        case Gesture::hold:hook[plan.peak].len=hook[plan.peak+1].at-hook[plan.peak].at;break;
    }
    {int top=0;for(const auto& h:hook)top=std::max(top,h.tone);const double late=((v>>8)&1)?.5:0.;const int up=(int)((v>>9)&1);const bool mirror=((v>>10)&1)!=0;
     // (half the songs leave out the figure's lightest stroke, in both bars: the same phrase said by somebody else)
     if((v>>26)&1)for(double bar:{0.,4.}){size_t light=0;int inside=0;double least=9;for(size_t i=0;i<hook.size();++i){if(hook[i].at<bar||hook[i].at>=bar+4)continue;++inside;if(inside==1||i+1>=hook.size()||hook[i+1].at>=bar+4)continue;const double at=hook[i].at-bar,weight=hook[i].len+(std::abs(at-std::round(at))<.05?1.:std::abs(at*2-std::round(at*2))<.05?.5:0.);if(weight<least){least=weight;light=i;}}
         if(inside>=5&&light>0){hook[light-1].len=std::min(hook[light-1].len+(leadStyle(p.settings.genre).legato?hook[light].len:0.),hook[light+1].at-hook[light-1].at);hook.erase(hook.begin()+(long)light);}}
     for(auto& h:hook){h.at+=late;if(mirror)h.tone=top-h.tone;h.tone+=up;if(h.at+h.len>8.)h.len=std::max(.25,8.-h.at);}}
    singable(hook);return hook;};
    // THE HOOK IS AUDITIONED: the song writes four hooks and keeps the one a listener would carry away, by criteria declared per family:
    // its second bar answers the first on the same rhythm; one peak, after the opening; a range you can sing (three to six steps, a
    // stab hook wider); a leap turned back by step; a note that comes back; a rest to breathe; an ending at home. Sung hooks weigh
    // the steps, chopped and pulse ones the repetition, stab ones the leap.
    const auto memorable=[&](const std::vector<H>& h){double score=0;const auto family=plan.family;if(h.size()<4)return -10.;
        int first=0,echoed=0,top=-1,low=99,tops=0,steps=0,leaps=0,turned=0,same=0;size_t peak=0;bool breath=false;
        for(size_t i=0;i<h.size();++i){top=std::max(top,h[i].tone);low=std::min(low,h[i].tone);
            if(h[i].at<4){++first;echoed+=std::any_of(h.begin(),h.end(),[&](const H& o){return std::abs(o.at-h[i].at-4)<.13;});}
            if(i+1<h.size()){const int d=h[i+1].tone-h[i].tone;steps+=std::abs(d)==1;same+=d==0;leaps+=std::abs(d)>=2;
                if(i+2<h.size()&&std::abs(d)>=2){const int e=h[i+2].tone-h[i+1].tone;turned+=e*d<0&&std::abs(e)==1;}
                breath=breath||h[i+1].at-h[i].at-h[i].len>=.5;}}
        for(size_t i=0;i<h.size();++i)if(h[i].tone==top){if(!tops++)peak=i;}
        const double moves=double(h.size()-1);const int range=top-low,widest=family==HookFamily::stab?7:6;
        score+=2.*echoed/std::max(1,first)+(tops==1?1.:tops==2?.5:0.)+(peak>0?.5:0.)+(range>=3&&range<=widest?1.:range<2?-1.5:0.)+(turned?1.:0.)+(breath||h.back().len>=1.?.5:0.);
        // two notes that swing to and fro, or one said four times running, are an accompaniment and not a tune
        {int swings=0,run=1,longest=1;std::set<int> steps8;for(size_t i=0;i<h.size();++i){steps8.insert(h[i].tone);if(i>1&&h[i].tone==h[i-2].tone&&h[i].tone!=h[i-1].tone)++swings;run=i&&h[i].tone==h[i-1].tone?run+1:1;longest=std::max(longest,run);}
         if(h.size()>=5&&swings*2>=(int)h.size()-1)score-=2.5;if(steps8.size()<3)score-=2.5;if(longest>=4)score-=1.5;}
        const int home=h.back().tone;score+=home==0||home==2||home==3||home==5||home==7?1.:0.;
        score+=family==HookFamily::sung?1.5*steps/moves:family==HookFamily::stab?std::min(1.,leaps/3.):std::min(1.,same/2.);
        return score;};
    // The candidates are different tunes (the same figure drawn twice is heard once), and the best score does not always win: among those as
    // good as the best, within half a point, the seed chooses. One ideal hook for every song would be the same song.
    std::vector<H> hook;
    {std::vector<std::pair<double,std::vector<H>>> heard;double best=-1e9;for(unsigned k=0;k<16&&heard.size()<5;++k){auto draw=drawHook(k?mix(v+k*0x9e3779b9U):v);
        if(std::any_of(heard.begin(),heard.end(),[&](const auto& o){return o.second.size()==draw.size()&&std::equal(draw.begin(),draw.end(),o.second.begin(),[](const H& a,const H& b){return std::abs(a.at-b.at)<.01&&a.tone==b.tone;});}))continue;
        const double value=memorable(draw);best=std::max(best,value);heard.push_back({value,std::move(draw)});}
     heard.erase(std::remove_if(heard.begin(),heard.end(),[&](const auto& o){return o.first<best-.5;}),heard.end());hook=std::move(heard[(size_t)(mix(v^0x72be5d74U)%heard.size())].second);}
    // The head identifies the tune. Phrase its answer with the player's
    // own rhythmic vocabulary, retaining the original melodic contour.
    const auto& style=leadStyle(p.settings.genre);
    const PhraseAccents band(p);
    // The head keeps the take's own rhythm: re-rhythming it per song erased the figure listeners recall.
    auto response=[&](unsigned draw,bool resolve){
        const std::string cell=style.cells[draw%style.cells.size()];
        std::vector<double> accents;
        for(int step=0;step<16;++step)if(cell[step]=='x')accents.push_back(4.+step*.25);
        std::vector<H> line;
        for(auto h:hook)if(h.at>=4.)line.push_back(h);
        if(resolve)line=tail;
        if(line.empty()||accents.empty())return line;
        const size_t count=std::min(accents.size(),line.size());
        // fewer accents than tones: keep the contour (first, its turning point, last), not every other degree
        std::vector<size_t> keep;for(size_t i=0;i<line.size();++i)keep.push_back(i);
        while(keep.size()>count&&keep.size()>2){size_t drop=1;int least=1<<20;
            for(size_t k=1;k+1<keep.size();++k){const int a=line[keep[k-1]].tone,b=line[keep[k]].tone,c2=line[keep[k+1]].tone;const int turn=(b-a)*(c2-b)<0?100:0;const int weight=turn+std::abs(b-a)+std::abs(c2-b);if(weight<least){least=weight;drop=k;}}
            keep.erase(keep.begin()+(long)drop);}
        if(keep.size()>count)keep.resize(count);
        // BY TIME, NOT BY INDEX: each kept note takes the cell's accent nearest to where the figure placed it (in order,
        // leaving enough accents for the notes after it), so the answer keeps the figure's rhythm where the cell allows
        std::vector<H> answer;size_t nextAccent=0;
        for(size_t i=0;i<count;++i){
            const double want=line[keep[i]].at<4.?line[keep[i]].at+4.:line[keep[i]].at;size_t best=nextAccent;
            for(size_t a=nextAccent;a+(count-1-i)<accents.size();++a)if(std::abs(accents[a]-want)<std::abs(accents[best]-want))best=a;
            answer.push_back({accents[best],0.,line[keep[i]].tone});nextAccent=best+1;
        }
        for(size_t i=0;i<count;++i){
            const double space=(i+1<count?answer[i+1].at:8.)-answer[i].at;
            answer[i].len=style.legato?space:std::min(space,i+1==count?1.:.5);
        }
        return answer;
    };
    const int lo=std::max(60,t.engine.rangeLow),hi=std::min(p.settings.vocalsPresent?83:86,t.engine.rangeHigh);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.size()<4||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),length=p.clipLength(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
        if(type!=Section::drop)continue;const bool drop=true;   // the hook is the chorus's: verses keep the lead's answers in the second half of each phrase
        bool laterDrop=false;for(int k=0;k<si;++k)laterDrop=laterDrop||p.sections[(size_t)k].type==Section::drop;
        const int floorPitch=laterDrop&&!p.settings.vocalsPresent?72:67;   // a later chorus sings the hook higher: the drop climbs over the song
        double first=1e9,last=0;for(const auto& n:c.notes){first=std::min(first,n.start);last=std::max(last,n.start+n.length);}   // where the lead plays: its entries and stops stay
        const double from=std::floor(first/32+1e-9)*32;if(from>=length-4)continue;   // eight-bar phrases from the section start
        if(drop&&first<from+4.-1./32.)first=from;   // an engine that came in on an upbeat of the first bar is no late entry: the hook keeps its first notes
        // on the scale, not an arpeggio: the figure's tones are scale steps from the chord's root (1 2 3 5 6 8 9 10); a note
        // on a beat, or a long one, lands on the nearest chord tone, a short one between the beats stays a passing tone or
        // an appoggiatura (the hook spelled Eb-G-Bb then F-Ab-C: the chord of the moment, arpeggiated)
        auto pitchOf=[&](int tone,double beat,bool strong){const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+beat+.01)));const auto ch=chordAtBeat(hh,at+beat+.01);
            const auto& iv=sgk::scaleIntervals(hh.scale);std::vector<int> scale;for(int q=lo;q<=hi;++q){const int pc=((q-hh.key)%12+12)%12;if(std::find(iv.begin(),iv.end(),pc)!=iv.end())scale.push_back(q);}
            if(scale.empty())return -1;const int floorQ=drop?floorPitch:60;size_t base=0;
            while(base<scale.size()&&(scale[base]<floorQ||((scale[base]-ch.rootPc)%12+12)%12!=0))++base;if(base>=scale.size()){base=0;while(base<scale.size()&&scale[base]<floorQ)++base;if(base>=scale.size())base=scale.size()-1;}
            static const int steps[]{0,1,2,4,5,7,8,9,11};
            // Turn the returning line back down through the scale at the
            // range ceiling instead of flattening the answer to one note.
            const int degree=int(base)+steps[std::clamp(tone,0,8)];
            const int top=int(scale.size())-1;
            // Keep the initial pedal in hypnotic styles and the reserved vocal register.
            const int index=(laterDrop || !style.hypnotic) && !p.settings.vocalsPresent && degree>top
                ?std::max(0,2*top-degree):std::min(top,degree);
            int q=scale[(size_t)index];
            if(strong){auto chordTone=[&](int x){const int r=((x-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                for(int d=0;d<=4;++d){if(q-d>=lo&&chordTone(q-d)){q-=d;break;}if(q+d<=hi&&chordTone(q+d)){q+=d;break;}}
                // on the change, the guide tone: a root or fifth where the chord changes moves to the 3rd or 7th within a tone
                const auto before=chordAtBeat(hh,at+beat-.25);
                if(std::fmod(beat+1e-6,16.)>.1&&(before.rootPc!=ch.rootPc||before.third!=ch.third)){const int r=((q-ch.rootPc)%12+12)%12;   // (a phrase's first note is the recall's anchor: it keeps its pitch)
                    if(r==0||r==ch.fifth%12)for(int d:{1,-1,2,-2}){const int x=q+d,rx=((x-ch.rootPc)%12+12)%12;if(x>=lo&&x<=hi&&(rx==ch.third%12||(ch.seventh>0&&rx==ch.seventh%12))){q=x;break;}}}}
            return q;};
        auto strongAt=[](double at,double len){return len>=1.||std::abs(at-std::round(at))<.05;};
        auto headPitch=[&](int anchor,int anchorTone,int tone,double beat,bool strong){
            static const int steps[]{0,1,2,4,5,7,8,9,11};
            const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+beat+.01)));const auto ch=chordAtBeat(hh,at+beat+.01);
            const auto& iv=sgk::scaleIntervals(hh.scale);std::vector<int> scale;for(int q=lo;q<=hi;++q){const int pc=((q-hh.key)%12+12)%12;if(std::find(iv.begin(),iv.end(),pc)!=iv.end())scale.push_back(q);}
            if(scale.empty())return -1;
            int base=-1;for(size_t k=0;k<scale.size();++k)if(scale[k]>=anchor){base=(int)k;break;}if(base<0)return -1;
            const int index=base+steps[std::clamp(tone,0,8)]-steps[std::clamp(anchorTone,0,8)];
            if(index<0||index>=(int)scale.size())return -1;   // out of range: the chord-aware resolver places it
            int q=scale[(size_t)index];
            if(strong){auto chordTone=[&](int x){const int r=((x-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                // avoid note: a semitone above a chord tone on a strong beat; it steps to the nearest chord tone
                if(!chordTone(q)&&chordTone(q-1)){for(int d=1;d<=2;++d){if(index-d>=0&&chordTone(scale[(size_t)(index-d)])){q=scale[(size_t)(index-d)];break;}if(index+d<(int)scale.size()&&chordTone(scale[(size_t)(index+d)])){q=scale[(size_t)(index+d)];break;}}}
                // ON THE CHANGE, THE GUIDE TONE: a strong note where the chord changes that lands on its root or fifth takes
                // the 3rd or 7th a scale step away (the line names the new chord; the head's shape moves by one step at most)
                const auto before=chordAtBeat(hh,at+beat-.25);
                if(std::fmod(beat+1e-6,16.)>.1&&(before.rootPc!=ch.rootPc||before.third!=ch.third)){auto guide=[&](int x){const int r=((x-ch.rootPc)%12+12)%12;return r==ch.third%12||(ch.seventh>0&&r==ch.seventh%12);};
                    const int r=((q-ch.rootPc)%12+12)%12;const int at0=(int)(std::find(scale.begin(),scale.end(),q)-scale.begin());
                    if((r==0||r==ch.fifth%12)&&at0<(int)scale.size()){for(int d:{1,-1}){const int k=at0+d;if(k>=0&&k<(int)scale.size()&&guide(scale[(size_t)k])){q=scale[(size_t)k];break;}}}}}
            return q;};
        int statementId=0;
        std::vector<Note> out;const int peak=[&]{int m=0;for(const auto& h:hook)m=std::max(m,h.tone);return m;}();
        // THE SIGNATURE IS COMPOSED WHOLE: the opening answer (the bar every recall brings back) is derived from the head,
        // one form per song: a sequence (the head a third higher, or a step lower), its inversion around the first note,
        // or its retrograde, in the player's rhythm; its last note comes home to a chord tone (root, third, fifth), so the
        // two bars close as antecedent and consequent. The development (the inner answers) takes another form.
        static const int degreeOf[]{0,1,2,4,5,7,8,9,11};
        auto toneOfDegree=[](int degree){int best=0;for(int t=1;t<9;++t)if(std::abs(degreeOf[t]-degree)<std::abs(degreeOf[best]-degree))best=t;return best;};
        auto headToneAt=[&](size_t j){std::vector<int> head;for(const auto& h:hook)if(h.at<4.)head.push_back(h.tone);if(head.empty())head.push_back(hook.front().tone);return head[std::min(j,head.size()-1)];};
        const unsigned openingForm=(v>>14)%3;   // 0 sequence, 1 inversion, 2 retrograde (the fragment is the development's)
        auto composeAnswer=[&](std::vector<H> line,unsigned form,unsigned salt){
            std::vector<int> head;for(const auto& h:hook)if(h.at<4.)head.push_back(h.tone);if(head.empty()||line.empty())return line;
            const int d0=degreeOf[std::clamp(head.front(),0,8)];
            for(size_t j=0;j<line.size();++j){const int d=degreeOf[std::clamp(headToneAt(j),0,8)];
                line[j].tone=form==0?toneOfDegree(d+((salt&1U)?-1:2))
                            :form==1?toneOfDegree(std::max(0,2*d0-d+(d0<4?4:0)))
                            :headToneAt(head.size()-1-std::min(j,head.size()-1));}
            auto& last=line.back().tone;int best=last,gap=99;for(int t:{0,2,3,5,7})if(std::abs(t-last)<gap){gap=std::abs(t-last);best=t;}last=best;
            singable(line);return line;};
        // THE ANSWER RHYMES: the hook is chosen for a second bar that answers the first on its own rhythm, and then the answer was written again on a cell of
        // the style: the rhyme a listener keeps was lost in three songs out of four. In most songs the answer says the head's rhythm with other notes: whole;
        // or up to the last stroke but one, held to the end; or whole with its last note arriving late. The others keep the player's cell, a freer reply.
        auto rhymed=[&](std::vector<H> line){const unsigned way=mix(v^0x3d8f1c67U)%5;if(way==4||isAfroLatinGenre(p.settings.genre))return line;   // (the clave asks another rhythm of the second bar)
            std::vector<H> head;for(const auto& h:hook)if(h.at<3.9)head.push_back(h);if(head.size()<3)return line;
            // (or it begins like the head and closes as this style closes: the second half of its own phrase)
            if(way==3){std::vector<H> own;for(const auto& h:hook)if(h.at>=6.)own.push_back(h);if(!own.empty()){head.erase(std::remove_if(head.begin(),head.end(),[](const H& h){return h.at>=2.;}),head.end());if(head.size()>=2){for(auto& h:head)h.at+=4.;head.insert(head.end(),own.begin(),own.end());
                for(size_t i=0;i<head.size();++i)head[i].len=std::max(.25,std::min(i+1<head.size()?head[i].len:std::max(head[i].len,style.legato?1.5:.5),(i+1<head.size()?head[i+1].at:8.)-head[i].at));return head;}
                head.clear();for(const auto& h:hook)if(h.at<3.9)head.push_back(h);}}
            for(auto& h:head)h.at+=4.;if(way==1&&head.size()>=4){head.pop_back();head.back().len=std::min(style.legato?2.:1.,8.-head.back().at);}
            else if(way==2&&head.back().at<=7.){head.back().at+=.5;head.back().len=std::min(1.,8.-head.back().at);}
            for(size_t i=0;i<head.size();++i)head[i].len=std::max(.25,std::min(head[i].len,(i+1<head.size()?head[i+1].at:8.)-head[i].at));return head;};
        const auto call=composeAnswer(rhymed(response(v>>12,false)),openingForm,v>>16);
        const auto replyIndex=(v>>12)+1+mix(c.seed)%(style.cells.size()-1);
        auto change=response(replyIndex,false);singable(change);
        auto closing=response(mix(c.seed^v),true);singable(closing);
        // Find space in the actual comping part, including strummed chords.
        // Disco answers the guitar, Jackin' answers the keys.
        const auto genre=Genre(p.settings.genre);
        const int partner=genre==Genre::discoHouse?3:0;
        const bool jack=genre==Genre::jackinHouse || genre==Genre::pianoJack;
        std::set<int> accents;
        if((genre==Genre::pianoHouse || jack || partner==3) &&
           !p.tracks[partner].mute && !p.settings.vocalsPresent){
            const auto& backing=p.tracks[partner];
            for(size_t i=0;i<backing.clips.size();++i){
                const double start=p.clipStart(partner,(int)i)-at;
                if(start>=length || start+p.clipLength(partner,(int)i)<=0)continue;
                const auto& part=backing.clips[i];
                if(part.loopLength>0 || part.audioOffset>=0)continue;
                for(const auto& note:part.notes)
                    accents.insert(int(std::lround((start+note.start)*4)));
            }
        }
        // Carry the opening interval into the second half of a returning
        // eight. The answer's last accent becomes the pickup of the next
        // call. Keep the two-bar signature and the written cadence intact.
        const bool returning=laterDrop&&!p.settings.vocalsPresent&&!p.settings.guitarLead
            &&!t.freeTimeline&&c.span<=0&&c.audioOffset<0&&!isAfroLatinGenre(p.settings.genre);
        auto developCall=[&](std::vector<H>& line,const std::vector<H>& reply,
                             unsigned turn,int cycle,bool finalPhrase){
            if(line.size()<2||reply.empty())return;
            const auto original=line;
            const bool legato=plan.family==HookFamily::sung;
            const bool cuts=plan.family==HookFamily::chopped;
            // Keep the hypnotic ostinato. Its development is already in
            // the answer, not the rhythm of the call.
            if(style.hypnotic)return;
            const bool stretch=legato&&(cycle+line.size()+plan.peak)%2==0;
            const double lastAccent=reply.back().at-4.;
            const double breath=legato?.75:cuts?.25:.5;
            const double earliest=std::max(0.,lastAccent+std::min(reply.back().len,2.)+breath-4.);
            const double interval=original[1].at-original.front().at;
            // Resolve the reply by stepping back toward the head. Search
            // the style's own cells for a place to land after that breath.
            const auto& cell=style.cells[(turn>>8)%style.cells.size()];
            double entry=-1;
            for(int step=0;step<16;++step){
                const double beat=step*.25;
                if(cell[step]!='x'||beat<earliest||beat+interval>3.5)continue;
                if(entry<0)entry=beat;
                if(std::abs(beat-original.front().at)>.2){entry=beat;break;}
            }
            if(entry<0)return;
            line.clear();
            const int direction=original[1].tone-original.front().tone;
            const int shift=std::clamp(reply.back().tone-original.front().tone,-1,1);
            // (both strokes inside the figure's nine degrees: the interval moves with its first note, it never folds onto it)
            const int start=std::clamp(original.front().tone+shift,std::max(0,-direction),std::min(8,8-direction));
            const int next=start+direction;
            const double gap=stretch&&entry+interval*1.5<=3.5?interval*1.5:interval;
            line.push_back({entry,legato?gap:std::min(gap,original.front().len),start});
            line.push_back({entry+gap,std::min(4.-entry-gap,legato?1.5:original[1].len),next});
            // Either let the held note hang, or turn the fragment back
            // into the cadence. Cuts reiterate the attack before resolving.
            if(stretch&&!finalPhrase)return;
            for(int step=15;step>=0;--step){
                const double landing=step*.25;
                if(cell[step]!='x'||landing<entry+gap+(cuts?.5:.75))continue;
                const int target=direction==0?original.back().tone:start;
                line.back().len=std::min(line.back().len,landing-line.back().at);
                if(cuts&&landing-entry-gap>=.75){
                    line.back().len=std::min(line.back().len,landing-.25-line.back().at);
                    line.push_back({landing-.25,.2,next});
                }
                line.push_back({landing,std::min(4.-landing,legato?1.5:.5),target});
                break;
            }
        };
        for(double phrase=from;phrase<length-1e-6&&phrase<last;phrase+=32){
            // Preserve the eight-bar exposition. Develop its answer, not the
            // opening call. Hypnotic lines keep their pulse for longer.
            const int cycle=(int)((phrase-from)/32);
            const auto turn=mix(c.seed+unsigned(cycle)*0x9e3779b9U);
            const bool finalPhrase=phrase+32>=last;
            const bool develop=(cycle>0&&(!style.hypnotic||cycle%2==0||finalPhrase))
                ||(returning&&!style.hypnotic);
            auto bridge=change;
            auto cadence=closing;
            if(develop){
                const auto alternate=replyIndex+1+turn%(style.cells.size()-1);
                if(!style.hypnotic)bridge=response(alternate,false);
                // The answering voice is composed from the head: a sequence (the head a third higher, or a step lower),
                // its inversion around the first note, a fragment (its opening two or three notes said again) or its
                // retrograde. The chord-aware pitch resolver below voices them at their new beat.
                auto toneOf=toneOfDegree;
                auto headTone=[&](size_t j){return hook[std::min(j,hook.size()-1)].tone;};
                const int fragment=(int)std::min<size_t>(hook.size(),2+(turn>>9)%2);
                auto form=(turn>>3)%4;const unsigned openingAsDevelop=openingForm==0?0:openingForm==1?1:3;if(form==openingAsDevelop)form=(form+1)%4;   // not the opening's own form
                for(size_t j=0;j<bridge.size();++j){
                    const int d=degreeOf[std::clamp(headTone(j),0,8)],d0=degreeOf[std::clamp(headTone(0),0,8)];
                    bridge[j].tone=form==0?toneOf(d+((turn&64U)?-1:2))
                                  :form==1?toneOf(std::max(0,2*d0-d+(d0<4?4:0)))
                                  :form==2?headTone(j%(size_t)std::max(1,fragment))
                                  :headTone(bridge.size()-1-j);
                }
                singable(bridge);
                // Answer the band's fourth-bar turn in the sixth bar.
                // Keep actual comping collisions costlier than a missed echo.
                const bool echo=!p.settings.vocalsPresent&&!style.hypnotic&&!isAfroLatinGenre(p.settings.genre);
                if(!accents.empty()||echo){
                    const unsigned question=band.at(p,si,gridStep(at+phrase+12.));
                    const unsigned responseSteps=question&~band.home;
                    const unsigned cue=responseSteps?responseSteps:question;
                    // These genres always place the bridge in pair three.
                    const double entry=phrase+16.;
                    // Compare played pitches: moving a passing note onto a
                    // beat can snap it to the chord and erase the contour.
                    auto profile=[&](const auto& line){
                        int hits=0,low=128,high=0;
                        for(const auto& note:line){
                            const double beat=entry+note.at;
                            if(beat>=last || beat>=length)return std::make_pair(100,0);
                            hits+=8*int(accents.count(int(std::lround(beat*4))));
                            const int step=int(std::lround((note.at-4.)*4));
                            if(echo&&step>=0&&step<16&&!(cue&(1u<<step)))++hits;
                            const int q=pitchOf(note.tone+(plan.peak==1?2:0),beat,strongAt(note.at,note.len));
                            low=std::min(low,q);
                            high=std::max(high,q);
                        }
                        return std::make_pair(hits,high-low);
                    };
                    const auto original=profile(bridge);
                    int best=original.first;
                    for(size_t j=1;j<style.cells.size() && best>0 && best<100;++j){
                        auto option=response(unsigned(alternate+j),false);
                        if(option.size()!=bridge.size())continue;
                        for(size_t k=0;k<option.size();++k)option[k].tone=bridge[k].tone;
                        const auto candidate=profile(option);
                        if(candidate.first<best && candidate.second>=std::max(1,original.second)){
                            best=candidate.first;
                            bridge=std::move(option);
                        }
                    }
                }
                if(!finalPhrase){
                    cadence=response(alternate,true);
                    if(style.legato&&cadence.size()>2)cadence.erase(cadence.begin());
                    for(size_t j=0;j<cadence.size();++j)
                        cadence[j].tone=hook[cadence.size()-1-j].tone;
                    singable(cadence);
                    // A non-final turnaround can set up the next call.
                    // Sustain the anthem's arrival, or echo a clipped stab
                    // in the original call's rhythm before the downbeat.
                    if(!p.settings.vocalsPresent && cadence.size()>=3){
                        auto& arrival=cadence[cadence.size()-2];
                        if(p.settings.genre==int(Genre::ninetiesHouse) &&
                           strongAt(arrival.at,arrival.len) && arrival.at>=6. &&
                           cadence.back().at-arrival.at>=1. &&
                           std::abs(pitchOf(arrival.tone,phrase+24.+arrival.at,true)
                                    -pitchOf(hook.front().tone,phrase+32.+hook.front().at,
                                             strongAt(hook.front().at,hook.front().len)))<=7){
                            arrival.len=8.-arrival.at;
                            cadence.pop_back();
                        }else if(p.settings.genre==int(Genre::danceStabs)){
                            const double gap=hook[1].at-hook[0].at;
                            const double echo=cadence.back().at-gap;
                            if(gap<=.75 && echo>=cadence[cadence.size()-3].at+.5 &&
                               strongAt(arrival.at,arrival.len)==strongAt(echo,.375)){
                                arrival.at=echo;
                                arrival.len=std::min(.375,gap);
                                cadence.back().len=std::min(.375,8.-cadence.back().at);
                            }
                        }
                    }
                }
            }
            // Recall the opening intervals at the end of a returning
            // refrain. Keep the written landing and the style's cadence rhythm.
            if(finalPhrase && laterDrop && !p.settings.vocalsPresent && !t.freeTimeline &&
               cadence.size()>=2 && phrase+24.+cadence.back().at<std::min(length,last)){
                auto recall=cadence;
                const int direction=style.legato?-1:1;
                for(size_t j=0;j+1<recall.size();++j){
                    const int delta=hook[j].tone-hook.front().tone;
                    recall[j].tone=std::clamp(hook.front().tone+direction*delta,0,6);
                }
                // Compare notes after chord and register resolution. Reject
                // collapsed answers and avoid introducing a wider leap.
                auto contour=[&](const auto& line){
                    int largest=0,motion=0,previous=0;
                    for(const auto& h:line){
                        const int q=pitchOf(h.tone,phrase+24.+h.at,strongAt(h.at,h.len));
                        if(previous && previous!=q){
                            largest=std::max(largest,std::abs(q-previous));
                            ++motion;
                        }
                        previous=q;
                    }
                    return std::make_pair(largest,motion);
                };
                const auto before=contour(cadence),after=contour(recall);
                if(after.second>=std::max(1,before.second) && after.first<=std::max(5,before.first))
                    cadence=std::move(recall);
            }
            // Afro: if the guitar takes over in bar six, complete the
            // lead's answer in bar four, leaving the next call open.
            bool guitarReply=false;
            if(p.settings.genre==afroHouseGenre && cycle>0 && !p.settings.vocalsPresent
               && !p.settings.guitarLead && !p.tracks[3].mute && phrase+24<=last){
                const auto& guitar=p.tracks[3];
                std::set<int> early,late;
                for(size_t i=0;i<guitar.clips.size();++i){
                    const double start=p.clipStart(3,(int)i)-at-phrase;
                    if(start>=24 || start+p.clipLength(3,(int)i)<=12)continue;
                    const auto& part=guitar.clips[i];
                    if(part.loopLength>0 || part.audioOffset>=0)continue;
                    for(const auto& note:part.notes){
                        const int step=int(std::lround((start+note.start)*4));
                        if(step>=48 && step<64)early.insert(step);
                        if(step>=80 && step<96)late.insert(step);
                    }
                }
                // ensemblePlan rests the rhythm guitar on alternate
                // four-bar phrases when keys, pad and lead all play.
                const double start=at+phrase;
                const int block=int(std::lround((start-p.sectionStart(si))/16.));
                const bool guitarRests=block>0 && block%2==0 && !guitar.locked
                    && !guitar.freeTimeline && ci<guitar.clips.size() && fresh(3,(int)ci)
                    && !guitar.clips[ci].locked && guitar.clips[ci].loopLength<=0
                    && playsIn(p,0,start,start+16.) && playsIn(p,2,start,start+16.);
                guitarReply=(early.empty() || guitarRests) && late.size()>=3;
            }
            const bool handoff=keysAnswer(p,si,cycle) &&
                playsIn(p,0,at+phrase+12.,at+phrase+16.);
            const int reps=drop?4:2;
            for(int r=0;r<reps;++r){const double o=drop?phrase+r*8:phrase+16+r*8;if(o>=length-1e-6||o>=last)break;
                // a pickup into the phrase: two scale notes climbing to its first note. Every eight bars that return bring it back (inside
                // their own first bar: the cadence before them keeps its rest)
                if(drop&&r==0&&hook.front().at>=.5){const double b0=o+hook.front().at;const int q0=pitchOf(hook.front().tone,b0,true);
                    if(q0>0){const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+b0+.01)));const auto& iv=sgk::scaleIntervals(hh.scale);std::vector<int> below;
                        for(int q=q0-1;q>=lo&&below.size()<2;--q){const int pc=((q-hh.key)%12+12)%12;if(std::find(iv.begin(),iv.end(),pc)!=iv.end())below.push_back(q);}
                        if(below.size()==2)for(int k=0;k<2;++k){const double b=b0-1.+k*.5;if(b<first-.5||b<0||b>=last-1./32.||(phrase>from&&b<o-1e-6))continue;out.push_back({b,.42,below[(size_t)(1-k)],88+k*4,0});}}}
                // Leave the second statement open for the rhythm section.
                // On the return bring back the familiar answer after the variation.
                const bool vary=r==(guitarReply?1:2);   // THE SIGNATURE IS TWO BARS: every statement that opens a phrase keeps the song's own answer; the variation is the inner one
                const auto& answer=vary?bridge:call;
                // Let the band complete an inner phrase before the full
                // refrain returns. Keep the pickup and the final cadence.
                if(develop&&!finalPhrase&&r==1&&!style.hypnotic&&(turn&16U))continue;
                std::vector<H> statement;
                for(auto h:hook)if(h.at<4.)statement.push_back(h);
                // On an interior repeat borrow the player's articulation
                // for the back half of the call. The opening pair, final
                // refrain and the answer remain the song's own.
                if(cycle>0 && !finalPhrase && r==1 && !p.settings.vocalsPresent
                   && (genre==Genre::jackinHouse || genre==Genre::ukGarage)
                   && statement.size()>=4){
                    const auto& pattern=style.cells[turn%style.cells.size()];
                    auto& penult=statement[statement.size()-2];
                    auto& end=statement.back();
                    const double anchor=statement[statement.size()-3].at;
                    // Jackin' uses a chopped pair. Garage leaves a gap
                    // between the two off-beat accents of the skip.
                    for(int k=15;k>=8;--k){
                        const int gap=genre==Genre::jackinHouse?1:3;
                        if(pattern[k]!='x' || pattern[k-gap]!='x' || (k-gap)*.25<=anchor)continue;
                        penult.at=(k-gap)*.25;
                        end.at=k*.25;
                        penult.len=std::min(penult.len,end.at-penult.at);
                        end.len=std::min(end.len,4.-end.at);
                        auto& prev=statement[statement.size()-3];
                        prev.len=std::min(prev.len,penult.at-prev.at);
                        break;
                    }
                }
                if(returning&&r==3&&phrase+28.<=std::min(length,last))
                    developCall(statement,bridge,turn,cycle,finalPhrase);
                // Keep the head of the second statement. A responding
                // piano takes the space before the full statement returns.
                if(handoff && r==1 && statement.size()>2 && !guitarReply)
                    statement.resize(2);
                // UNDER A SUNG CHORUS the hook steps back: the voice carries the phrase, the lead says the head's first two
                // notes on the inner repeat and leaves the third statement to the singer (the opening and the return stay whole)
                if(drop && p.settings.vocalsPresent && !guitarReply){
                    if(r==1 && statement.size()>2)statement.resize(2);
                    if(r==2 && !style.hypnotic)statement.clear();
                }
                if(drop && !guitarReply && !handoff && !p.settings.vocalsPresent){
                    // the call's length varies by phrase: the inner repeat says one, two or three notes of the head
                    // (two in the first phrase, so the hook is learnt before it plays with its length)
                    if(r==1 && statement.size()>2)statement.resize(cycle==0?2:std::min(statement.size(),size_t(1+(turn>>5)%3)));
                    // (the third statement opens the second phrase: it says the whole head again, then the varied answer. It was left out, and
                    // the hook went from its first half-bar echo to an answer without its question, two bars and a half of nothing between)
                }
                if(r==0||r==(guitarReply?1:2)){
                    if(!statement.empty()&&!answer.empty())
                        statement.back().len=std::min(statement.back().len,answer.front().at-statement.back().at);
                    statement.insert(statement.end(),answer.begin(),answer.end());
                }
                // The head is anchored to the chord under its first note: later head notes keep the figure's scale
                // intervals instead of re-reading each chord, and only an avoid note on a strong beat moves a step.
                // THE ANSWER IS ANCHORED AT ITS ORIGIN TOO: its first note reads the chord, the rest keep the figure's scale
                // intervals from it (a note out of range alone falls back to the chord-aware resolver). The guide tone on a
                // chord change is written into the signature here, once: every recall repeats it as part of the line.
                int anchorQ=-1,anchorTone=0,answerQ=-1,answerTone=0,sung=-1;++statementId;
                // the register is the phrase's: a note the chord's root put more than a sixth away takes the octave nearer to the one just sung (a sixth up is how an answer lifts)
                const auto nearer=[&](int q,double){if(sung<0||q<0||std::abs(q-sung)<=9)return q;int best=q;for(int x:{q-12,q+12})if(x>=std::max(lo,drop?floorPitch-7:lo)&&x<=hi&&std::abs(x-sung)<std::abs(best-sung))best=x;return best;};
                const size_t opened=out.size();
                for(const auto& h:statement){
                    const double b=o+h.at;if(b>=length-1./32.||b<first-.5||b>=last-1./32.)continue;const int tone=(drop?h.tone:std::max(0,h.tone-1))+(drop&&r==plan.peak+1?2:0);
                    int q=-1;
                    if(h.at<4.&&anchorQ>=0)q=headPitch(anchorQ,anchorTone,tone,b,strongAt(h.at,h.len));
                    if(h.at>=4.&&answerQ>=0)q=headPitch(answerQ,answerTone,tone,b,strongAt(h.at,h.len));
                    // THE FIRST NOTE IS THE FIGURE'S: the head's and the answer's first notes keep the figure's degree (no snap to
                    // the chord), unless that degree is an avoid note on a strong beat (a semitone above a chord tone)
                    const bool opening=(h.at<4.&&anchorQ<0)||(h.at>=4.&&answerQ<0);
                    if(q<0&&opening){const int raw=pitchOf(tone,b,false);
                        if(raw>=0){const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+b+.01)));const auto ch=chordAtBeat(hh,at+b+.01);
                            auto chordTone=[&](int x){const int rr=((x-ch.rootPc)%12+12)%12;return rr==0||rr==ch.third%12||rr==ch.fifth%12||(ch.seventh>0&&rr==ch.seventh%12);};
                            q=strongAt(h.at,h.len)&&!chordTone(raw)&&chordTone(raw-1)?pitchOf(tone,b,true):raw;}}
                    if(q<0||opening){if(q<0)q=pitchOf(tone,b,strongAt(h.at,h.len));if(h.at<4.&&anchorQ<0&&q>=0){
                        // the whole head fits the range: the anchor moves by octaves, the head's contour never folds at the ceiling
                        static const int steps[]{0,1,2,4,5,7,8,9,11};int up=0,down=0;
                        for(const auto& g:statement)if(g.at<4.){const int gt=(drop?g.tone:std::max(0,g.tone-1))+(drop&&r==plan.peak+1?2:0);const int d=steps[std::clamp(gt,0,8)]-steps[std::clamp(tone,0,8)];up=std::max(up,d);down=std::min(down,d);}
                        auto span=[&](int a){return headPitch(a,0,0,b,false)>=0&&a+up*12/7<=hi+1&&a+down*12/7>=lo-1;};
                        for(int k=0;k<2&&!span(q);++k){if(q+up*12/7>hi+1&&q-12>=lo)q-=12;else if(q+down*12/7<lo-1&&q+12<=hi)q+=12;else break;}
                        anchorQ=q;anchorTone=tone;}
                        else if(h.at>=4.&&answerQ<0&&q>=0){q=nearer(q,b);answerQ=q;answerTone=tone;}else if(q>=0)q=nearer(q,b);}
                    if(q<0)continue;sung=q;   // never before the lead entered, never into a stop
                    out.push_back({b,std::min(h.len*.92,std::min(length,last)-b),q,std::clamp((drop?96:82)+(h.tone==peak?8:0)-(h.len>=1.?4:0),1,127),r==0?(h.at<4.?-1000:-100000)-statementId:0});}
                // (the developed call is known by its opening interval: where the chord folded or turned it, its second note takes the nearest step that keeps the way)
                if(returning&&r==3&&!style.hypnotic&&out.size()>=opened+2&&statement.size()>=2&&hook.size()>=2){
                    const int way=hook[1].tone-hook[0].tone;auto& a=out[opened];auto& n=out[opened+1];
                    if(way&&(n.pitch-a.pitch)*way<=0){const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+n.start+.01)));const auto ch=chordAtBeat(hh,at+n.start+.01);const auto& iv=sgk::scaleIntervals(hh.scale);const bool held=strongAt(n.start-o,n.length);
                        const auto step=[&](int from){for(int k=1;k<=9;++k){const int q=from+(way>0?k:-k),rr=((q-ch.rootPc)%12+12)%12;if(q<lo||q>hi)break;
                            if(held?rr==0||rr==ch.third%12||rr==ch.fifth%12||(ch.seventh>0&&rr==ch.seventh%12):std::find(iv.begin(),iv.end(),((q-hh.key)%12+12)%12)!=iv.end())return q;}return -1;};
                        // (at the edge of the lead's range the whole call takes the octave that has room for it)
                        int q=step(a.pitch);const int other=a.pitch+(way>0?-12:12);if(q<0&&other>=lo&&other<=hi&&(q=step(other))>=0)a.pitch=other;
                        if(q>=0){n.pitch=q;int before=q;for(size_t i=opened+2;i<out.size();++i){auto& m=out[i];int best=m.pitch;for(int x:{m.pitch-12,m.pitch+12})if(x>=lo&&x<=hi&&std::abs(x-before)<std::abs(best-before))best=x;before=m.pitch=best;}}}}
                // THE TUNE FITS A VOICE: head and answer each kept their own register, and the two bars together spanned a tenth or more in one song out of three. The
                // answer takes the octave that keeps them closest; a note still outside goes to the nearest step of the scale within reach, the same figure narrower.
                if(drop&&!style.hypnotic&&!answer.empty()&&(r==0||r==(guitarReply?1:2))){size_t split=opened;while(split<out.size()&&out[split].start<o+4.-1./32.)++split;
                    const auto wide=[&](int shift){int low=127,high=0;for(size_t i=opened;i<out.size();++i){const int q=out[i].pitch+(i>=split?shift:0);low=std::min(low,q);high=std::max(high,q);}return high-low;};
                    if(split>opened&&split<out.size()&&wide(0)>12){int best=0;for(int d:{-12,12}){bool in=true;for(size_t i=split;i<out.size();++i)in=in&&out[i].pitch+d>=std::max(lo,floorPitch-7)&&out[i].pitch+d<=hi;if(in&&wide(d)<wide(best)&&std::abs(out[split].pitch+d-out[split-1].pitch)<=9)best=d;}
                        for(size_t i=split;i<out.size();++i)out[i].pitch+=best;
                        int low=127,high=0;for(size_t i=opened;i<split;++i){low=std::min(low,out[i].pitch);high=std::max(high,out[i].pitch);}
                        if(high-low<=12)for(size_t i=split;i<out.size();++i){auto& n=out[i];if(n.pitch>=high-12&&n.pitch<=low+12)continue;const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+n.start+.01)));const auto ch=chordAtBeat(hh,at+n.start+.01);const auto& iv=sgk::scaleIntervals(hh.scale);const bool held=strongAt(n.start-o,n.length);
                                const auto fits=[&](int q){const int rr=((q-ch.rootPc)%12+12)%12;return held?rr==0||rr==ch.third%12||rr==ch.fifth%12||(ch.seventh>0&&rr==ch.seventh%12):std::find(iv.begin(),iv.end(),((q-hh.key)%12+12)%12)!=iv.end();};
                                const int way=n.pitch>low+12?-1:1;int q=way<0?low+12:high-12;for(int k=0;k<5&&!(fits(q)&&(i==0||q!=out[i-1].pitch));++k)q+=way;if(fits(q))n.pitch=q;}
                        if(!out.empty())sung=out.back().pitch;}}
                if(drop&&r==reps-1)for(const auto& h:cadence){const double b=o+h.at;if(b>=length-1./32.||b<first-.5||b>=last-1./32.)continue;const int q=nearer(pitchOf(h.tone,b,strongAt(h.at,h.len)),b);if(q>=0)sung=q;if(q>=0)out.push_back({b,std::min(h.len*.92,std::min(length,last)-b),q,std::clamp(98+(h.tone>=5?6:0),1,127),0});}}
        }
        // no bar of the hook collapses onto one pitch: of three or more notes on one key, the middle one moves to the chord's
        // next tone above (below at the ceiling)
        {std::stable_sort(out.begin(),out.end(),[](const Note& x,const Note& y){return x.start<y.start;});
         for(size_t i=0;i<out.size();){const int bar=(int)std::floor(out[i].start/4+1e-9);size_t j=i;bool same=true;
            while(j<out.size()&&(int)std::floor(out[j].start/4+1e-9)==bar){same=same&&out[j].pitch==out[i].pitch;++j;}
            if(same&&j-i>=3){auto& n=out[i+(j-i)/2];const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+n.start+.01)));const auto ch=chordAtBeat(hh,at+n.start+.01);
                auto tone=[&](int q){const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                int q=-1;for(int d=1;d<=5&&q<0;++d){if(n.pitch+d<=hi&&tone(n.pitch+d))q=n.pitch+d;else if(n.pitch-d>=lo&&tone(n.pitch-d))q=n.pitch-d;}
                if(q>=0)n.pitch=q;}
            i=j;}}
        // each eight-bar phrase after the first develops: when it came out note for note as the one before, its answer
        // (the second half) climbs, its first long note to the chord's next tone above
        for(double ph=from+32;ph<length-1e-6;ph+=32){
            auto sig=[&](double a0){std::vector<std::pair<long,int>> v;for(const auto& n:out)if(n.start>=a0-1./32.&&n.start<a0+32-1./32.)v.push_back({std::lround((n.start-a0)*8),n.pitch});return v;};
            const auto now=sig(ph);if(now.empty()||now!=sig(ph-32))continue;
            for(auto& n:out){if(n.start<ph+16-1./32.||n.start>=ph+32-1./32.||n.length<.4)continue;const auto hh=activeHarmony(p,std::max(0,p.sectionAtBeat(at+n.start+.01)));const auto ch=chordAtBeat(hh,at+n.start+.01);
                auto tone=[&](int q){const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                int q=-1;for(int d=1;d<=5&&q<0;++d){if(n.pitch+d<=hi&&tone(n.pitch+d))q=n.pitch+d;else if(n.pitch-d>=lo&&tone(n.pitch-d))q=n.pitch-d;}
                if(q>=0){n.pitch=q;break;}}}
        if(out.size()<3)continue;
        // NEW FEEL and humanize stay: each hook note takes the micro-timing of the engine's nearest onset
        for(auto& n:out){const Note* near=nullptr;for(const auto& o:c.notes)if(!near||std::abs(o.start-n.start)<std::abs(near->start-n.start))near=&o;
            if(near&&std::abs(near->start-n.start)<.25){const double off=near->start-std::round(near->start*4)/4;if(std::abs(off)<.06)n.start=std::max(0.,n.start+off);}}
        for(auto& n:out)if(n.lane<=-1000){if(heads){const bool answer=n.lane<=-100000;heads->push_back({(int)ci,n.start,n.length,n.pitch,answer?-100000-n.lane:-1000-n.lane,answer});}n.lane=0;}
        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=from-1./32.;}),c.notes.end());
        c.notes.insert(c.notes.end(),out.begin(),out.end());std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});tidyNotes(c,length);}
}
// Let the band introduce the actual drop melody. Read the finished hook, never a
// sibling verse take: refreshing just one player must give the same performance.
static bool sungStyle(int genre){return grammar(genre).family==HookFamily::sung;}
static void bandTheme(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.settings.vocalsPresent||p.settings.guitarLead||grammar(p.settings.genre).family!=HookFamily::sung
       ||(int)p.tracks.size()<=leadTrack)return;
    auto part=[&](int ti,int si)->Clip*{
        auto& t=p.tracks[(size_t)ti];
        if(t.locked||t.freeTimeline||t.mute||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto)
           ||si>=(int)t.clips.size())return nullptr;
        auto& c=t.clips[(size_t)si];
        if(c.locked||c.notes.empty()||c.audioOffset>=0||c.loopLength>0||c.span>0
           ||std::abs(p.clipStart(ti,si)-p.sectionStart(si))>.001)return nullptr;
        return &c;
    };
    int drop=0;
    while(drop<(int)p.sections.size()&&p.sections[(size_t)drop].type!=Section::drop)++drop;
    if(drop==(int)p.sections.size())return;
    const auto* hook=part(leadTrack,drop);
    if(!hook)return;
    std::array<std::vector<Note>,2> cells;
    for(auto n:hook->notes){
        if(n.articulationKey||n.length<.12||n.start<0||n.start>=8.-.04)continue;
        auto& cell=cells[n.start>=4. ? 1:0];
        if(n.start>=4.)n.start-=4.;
        if(n.start>=3.9||(!cell.empty()&&n.start-cell.back().start<.16))continue;
        cell.push_back(n);
    }
    if(cells[0].size()<2)return;
    const auto plan=identity(p);
    for(int si=0;si<(int)p.sections.size();++si){
        const auto& sec=p.sections[(size_t)si];
        if(sec.bars<8||(sec.type!=Section::main&&sec.type!=Section::breakdown))continue;
        const auto& line=plan.at(si);
        const auto h=activeHarmony(p,si);
        const double at=p.sectionStart(si);
        // Follow the contour in the player's register, including borrowed chords.
        auto voice=[&](int ti,double beat,int target,int floor,int last,int motion){
            const auto ch=chordAtBeat(h,at+beat+.005);
            const auto& e=p.tracks[(size_t)ti].engine;
            int best=-1,cost=1000;
            for(int q=std::max(floor,e.rangeLow);q<=std::min(e.rangeHigh,ti==0?83:76);++q){
                const int iv=((q-ch.rootPc)%12+12)%12;
                if(iv!=0&&iv!=ch.third&&iv!=ch.fifth&&iv!=ch.seventh)continue;
                int d=std::abs(q-target);
                if(last>=0&&motion*(q-last)<=0&&motion!=0)d+=3;
                if(d<cost){best=q;cost=d;}
            }
            return best;
        };
        if(sec.type==Section::main){
            // A hint in the highest voice of the designated soloist. Keep the
            // original comp rhythm, inner voices and cadence of each phrase.
            const int ti=line.soloist;
            if((ti!=0&&ti!=3)||!fresh(ti,si))continue;
            auto* c=part(ti,si);
            if(!c)continue;
            auto& notes=c->notes;
            for(int b=0;b+line.span<=sec.bars;b+=line.span){
                const auto& cell=cells[(b/line.span+line.occurrence)%2&&cells[1].size()>1?1:0];
                int base=0,last=-1;
                size_t k=0;
                for(size_t i=0;i<notes.size()&&k<cell.size();){
                    const double beat=notes[i].start;
                    if(beat<b*4.-.04){++i;continue;}
                    if(beat>=(b+2)*4.-.04)break;
                    size_t j=i+1,top=i;
                    while(j<notes.size()&&notes[j].start-beat<.14){
                        if(notes[j].pitch>notes[top].pitch)top=j;
                        ++j;
                    }
                    int floor=55;
                    for(size_t r=i;r<j;++r)if(r!=top)floor=std::max(floor,notes[r].pitch+3);
                    if(j-i>=3&&!notes[top].articulationKey){
                        if(!k)base=notes[top].pitch;
                        const int q=voice(ti,beat,base+cell[k].pitch-cell.front().pitch,floor,last,
                                          k?cell[k].pitch-cell[k-1].pitch:0);
                        if(q>=0&&std::abs(q-notes[top].pitch)<=5)notes[top].pitch=q;
                        last=notes[top].pitch;
                        ++k;
                    }
                    i=j;
                }
            }
            // Compose across the handover, only when both takes are being
            // written. Find a guitar entrance preceded by space in the lead.
            auto* piano=part(0,si);
            auto* guitar=part(3,si);
            const auto* bass=part(1,si);
            const auto* lead=part(leadTrack,si);
            if(!piano||!guitar||!bass||!lead||!fresh(0,si)||!fresh(3,si))continue;
            auto plays=[](const Clip& clip,double a,double b){
                return std::any_of(clip.notes.begin(),clip.notes.end(),[&](const Note& n){
                    return n.start<b-.04&&n.start+n.length>a+.06;
                });
            };
            for(int bar=2;bar+2<sec.bars;++bar){
                const double turn=bar*4.,begin=turn-8.;
                if(plays(*lead,begin,turn+4.)||plays(*guitar,begin,turn)
                   ||!plays(*guitar,turn,turn+4.)||!plays(*piano,begin,turn))continue;
                // The bass sets up the first note. Try both sides of the
                // pulse and prefer the one that leaves its pickups clear.
                const bool reprise=bar>2||line.occurrence>0;
                const auto& call=cells[0];
                auto reply=cells[cells[1].size()>1?1:0];
                if(reply.back().start>3.1){const double early=std::floor(reply.front().start*4+.04)/4.;for(auto& n:reply)n.start-=early;}   // (an answer that runs to the bar line starts where the turn does, to be said whole)
                auto phrase=[&](int player,const std::vector<Note>& source,double from,double until){
                    const bool answer=player==3;
                    std::vector<Note> result;
                    double entry=from;
                    int best=-1000;
                    for(const auto& n:bass->notes){
                        if(n.start<from-.04||n.start>=from+3.6||n.articulationKey)continue;
                        const double offset=std::round((n.start-from)*4.)/4.;
                        for(double lag:{.25,.5,1.}){
                            const double start=from+offset+lag;
                            if(start+source.back().start>=until-.24)continue;
                            int score=-int(std::abs(offset+lag-(reprise?.5:1.5))*2);
                            for(const auto& hit:source){
                                const double pos=start+hit.start;
                                if(plays(*bass,pos-.08,pos+.16))score-=2;
                                if(plays(*piano,pos-.05,pos+.12))score-=answer?4:1;
                            }
                            if(score>best){best=score;entry=start;}
                        }
                    }
                    if(best==-1000)return result;
                    // The Soulful rhythm section owns the first stroke of
                    // each bar. Keep those anchors when either player alone
                    // takes another pass. A late call may cross the barline.
                    if(!answer&&p.settings.genre==int(Genre::soulful)){
                        auto first=[&](double barStart){
                            for(const auto& key:piano->notes)
                                if(key.start>=barStart-.04&&key.start<barStart+3.96)return key.start;
                            return barStart+4.;
                        };
                        const double firstBar=first(from),secondBar=first(from+4.);
                        entry=firstBar-source.front().start;
                        for(const auto& hit:source){
                            const double pos=entry+hit.start;
                            if(pos>=from+3.96&&pos<secondBar-.04){
                                entry=secondBar-source.front().start;
                                break;
                            }
                        }
                        if(entry+source.back().start>=until-.24)return result;
                    }
                    int anchor=answer?68:74;
                    if(reprise)anchor+=answer?3:-3;
                    for(size_t i=0;i<source.size();++i){
                        const auto& hit=source[i];
                        const double pos=entry+hit.start;
                        const int delta=hit.pitch-source.front().pitch;
                        const int direction=answer&&reprise?-1:1;
                        const int q=voice(player,pos,anchor+direction*delta,answer?59:66,
                                          i?result.back().pitch:-1,i?direction*(hit.pitch-source[i-1].pitch):0);
                        if(q<0){result.clear();break;}
                        const double stop=i+1<source.size()?entry+source[i+1].start:until;
                        const double gate=std::min({stop-pos-.06,hit.length,answer?1.15:1.65});
                        result.push_back({pos,gate,q,std::clamp(hit.velocity-(answer?11:6),1,127)});
                    }
                    return result;
                };
                auto question=phrase(0,call,begin,turn-.25);
                for(auto head=call;question.empty()&&head.size()>3;){head.pop_back();question=phrase(0,head,begin,turn-.25);}   // a long hook: its first notes ask
                auto response=phrase(3,reply,turn,turn+4.-.08);
                if(question.empty()||response.empty())continue;

                // Retain the played chord attacks underneath the two lines.
                // Keep the bottom pair instead of layering another melody on
                // top of full voicings. The following bar keeps its own cadence.
                auto& keys=piano->notes;
                std::vector<Note> support;
                for(size_t i=0;i<keys.size();){
                    const double beat=keys[i].start;
                    if(beat<begin-.04||beat>=turn+4.-.04){support.push_back(keys[i++]);continue;}
                    size_t j=i+1;
                    while(j<keys.size()&&keys[j].start-beat<.14)++j;
                    std::stable_sort(keys.begin()+i,keys.begin()+j,[](const Note& a,const Note& b){return a.pitch<b.pitch;});
                    const auto& lineNotes=beat<turn-.04?question:response;
                    for(size_t k=i;k<j&&k<i+2;++k){
                        auto n=keys[k];
                        for(const auto& m:lineNotes){
                            if(n.start<m.start+m.length&&n.start+n.length>m.start&&n.pitch>=m.pitch-2)
                                n.length=std::min(n.length,m.start-n.start-.04);
                        }
                        if(n.length>.04)support.push_back(n);
                        else if(k==i){
                            auto low=keys[k];
                            if(low.pitch-12>=p.tracks[0].engine.rangeLow)low.pitch-=12;
                            support.push_back(low);
                        }
                    }
                    i=j;
                }
                keys=std::move(support);
                auto& strings=guitar->notes;
                strings.erase(std::remove_if(strings.begin(),strings.end(),[&](const Note& n){
                    return n.start>=turn-.04&&n.start<turn+4.-.04;
                }),strings.end());
                auto write=[](std::vector<Note>& notes,const std::vector<Note>& melody){
                    notes.insert(notes.end(),melody.begin(),melody.end());
                    std::stable_sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
                };
                write(keys,question);
                write(strings,response);
                bar+=2;
            }
            continue;
        }
        // In the middle of a breakdown, trade two bars over a held shell.
        // Leave the entry, final pickup and any already rhythmic bars alone.
        auto* keys=part(0,si);
        auto* guitar=part(3,si);
        auto* lead=part(leadTrack,si);
        if(!keys||!guitar||!lead||!fresh(0,si)||!fresh(3,si)||!fresh(leadTrack,si))continue;
        const int stride=2+line.span;
        for(int b=2;b+1<sec.bars-2;b+=stride){
            const bool swap=(line.occurrence+(b-2)/stride)%2!=0;
            for(int side=0;side<2;++side){
                const double start=4.*(b+side),end=start+4.;
                const int ti=(side!=0)!=swap?3:0;
                const auto& cell=cells[side&&cells[1].size()>1?1:0];
                auto inside=[&](const Note& n){return n.start>=start-.03&&n.start<end-.03;};
                std::vector<Note> shell;
                int high=0,vel=0;
                bool held=true;
                for(int player:{0,3}){
                    int count=0;
                    for(const auto& n:(player==0?keys:guitar)->notes)if(inside(n)){
                        if(n.start>start+.24||n.length<2.5||n.articulationKey)held=false;
                        if(player==0)shell.push_back(n);
                        if(player==ti){high=std::max(high,n.pitch);vel=std::max(vel,n.velocity);}
                        ++count;
                    }
                    if(count<3)held=false;
                }
                if(!held)continue;
                std::sort(shell.begin(),shell.end(),[](const Note& a,const Note& b){return a.pitch<b.pitch;});
                shell.resize(2);
                // Open voicings can leave the entire guitar phrase above its
                // playable range. Fold the inner voice, keeping its chord colour.
                if(shell[1].pitch>68&&shell[1].pitch-12>=std::max(shell[0].pitch+3,p.tracks[0].engine.rangeLow))
                    shell[1].pitch-=12;
                std::vector<Note> melody;
                const int base=std::clamp(high,ti==0?66:60,ti==0?77:71);
                for(size_t k=0;k<cell.size();++k){
                    const double beat=start+cell[k].start;
                    const int q=voice(ti,beat,base+cell[k].pitch-cell.front().pitch,shell.back().pitch+3,
                                      k?melody.back().pitch:-1,k?cell[k].pitch-cell[k-1].pitch:0);
                    if(q<0)break;
                    const double next=k+1<cell.size()?cell[k+1].start:4.;
                    melody.push_back({beat,std::min(cell[k].length,next-cell[k].start-.04),q,
                                      std::clamp(vel+8+(cell[k].velocity-cell.front().velocity)/2,1,127)});
                }
                if(melody.size()!=cell.size())continue;
                auto flat=[](const std::vector<Note>& v){
                    return std::all_of(v.begin(),v.end(),[&](const Note& n){return n.pitch==v.front().pitch;});
                };
                if(flat(melody)&&!flat(cell))continue;
                for(int player:{0,3,leadTrack}){
                    auto& notes=(player==0?keys:player==3?guitar:lead)->notes;
                    notes.erase(std::remove_if(notes.begin(),notes.end(),inside),notes.end());
                    for(auto& n:notes)if(n.start<start&&n.start+n.length>start)n.length=start-n.start;
                    if(player==0)notes.insert(notes.end(),shell.begin(),shell.end());
                    if(player==ti)notes.insert(notes.end(),melody.begin(),melody.end());
                }
            }
        }
        for(int ti:{0,3,leadTrack})if(fresh(ti,si)){
            auto& notes=p.tracks[(size_t)ti].clips[(size_t)si].notes;
            std::stable_sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        }
    }
}
static void shapeLeadMelody(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.engine.pattern>=0||isElectronicGenre(p.settings.genre))return;   // electronic leads keep their own engine path
    const auto& style=leadStyle(p.settings.genre);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.notes.empty()||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),length=p.clipLength(leadTrack,(int)ci);
        // the lead is one voice: every engine note is part of the melody being rewritten
        std::vector<Note> melody=c.notes;
        if(melody.size()<2)continue;
        // where the engine's melody is silent (a section entry, a break), the new one rests too
        // the new melody plays only where the engine's did: inside its notes or across gaps of a beat
        // at most; longer silences (the stop before a drop, response windows) stay silent
        std::stable_sort(melody.begin(),melody.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        // the melody is sorted: a binary search finds the note at a beat, and the running maximum of the ends
        // gives the cover of every earlier note at once (two linear scans per note made this O(n^2))
        /* where the engine plays is read on its 16th grid: the humanized timing (NEW FEEL) never decides the melody */
        std::vector<Note> placed=melody;for(auto& n:placed){const double e=std::round((n.start+n.length)*4)/4.;n.start=std::round(n.start*8)/8.;n.length=std::max(1./8.,e-n.start);}   // starts on the 8th, ends on the beat's quarter: swing and humanize move neither
        std::vector<double> reach(placed.size());{double r=-1e9;for(size_t i=0;i<placed.size();++i){r=std::max(r,placed[i].start+placed[i].length);reach[i]=r;}}
        auto firstAfter=[&](double beat){return (size_t)(std::upper_bound(melody.begin(),melody.end(),beat+1e-6,[](double b,const Note& n){return b<n.start;})-melody.begin());};
        auto firstPlaced=[&](double beat){return (size_t)(std::upper_bound(placed.begin(),placed.end(),beat+1e-6,[](double b,const Note& n){return b<n.start;})-placed.begin());};
        double openTo=-1;   // (a drop's opening phrase: see below)
        auto playing=[&](double beat){if(beat<openTo)return true;const size_t k=firstPlaced(beat);if(k==0)return false;const Note& prev=placed[k-1];const Note* next=k<placed.size()?&placed[k]:nullptr;
            const double end=prev.start+prev.length;return beat<end||(next&&next->start-end<=1.&&beat<next->start);};
        /* the end of the run of melody notes (gaps of a beat at most) that plays at this beat, a gap after a note included */
        auto coverEnd=[&](double beat){if(!playing(beat))return beat;beat=std::max(beat,openTo);size_t k=firstPlaced(beat);double end=std::max(beat,k?reach[k-1]:beat);for(;k<placed.size();++k){if(placed[k].start-end<=1.)end=std::max(end,placed[k].start+placed[k].length);else break;}return end;};
        double loudness=0;for(const auto& n:melody)loudness+=n.velocity;loudness/=melody.size();
        // the take's dice follow the engine's own take (its notes), so every regeneration is a new melody
        std::uint32_t r=mix(c.seed^mix(c.motifSeed+0x6c8e9cf5U)^mix(t.engine.riffSeed+0x2545f491U));for(const auto& n:melody)r=mix(r^(std::uint32_t)((n.pitch-melody.front().pitch+64)*131+std::lround(n.start*4)*7));/* intervals: an octave change keeps the take */// The hook: the song's motif (shared by every take of the lead) picks where the line starts and the first
        // notes of each phrase, so the same idea returns from section to section; the take's rhythm and answers vary.
        std::uint32_t h=mix(c.motifSeed^mix(t.engine.riffSeed+0x4b1d2c3eU));bool hook=false;auto dice=[&](){return nextDice(hook?h:r);};
        auto harmony=[&](double beat){return activeHarmony(p,std::max(0,p.sectionAtBeat(at+beat)));};
        auto scaleOk=[&](int pitch,double beat){const auto h=harmony(beat);const int pc=((pitch-h.key)%12+12)%12;std::array<bool,12> in{};
            if(style.pentatonic){const auto set=sgk::pentatonicNotes(0,h.scale,0,11);for(int i=0;i<set.size;++i)in[(size_t)(((set.notes[(size_t)i])%12+12)%12)]=true;}   // the scale's own pentatonic (minor: 1 b3 4 5 b7)
            else for(int d=0;d<7;++d){const int root=((sgk::buildChord(0,h.scale,d,sgk::Extension::triad).rootPc)%12+12)%12;in[(size_t)root]=true;}return in[(size_t)pc];};
        auto chordTone=[&](int pitch,double beat){const auto ch=chordAtBeat(harmony(beat),at+beat);const int iv=((pitch-ch.rootPc)%12+12)%12;return iv==0||iv==ch.third||iv==ch.fifth||iv==ch.seventh;};
        auto stepFrom=[&](int pitch,int dir,double beat){int q=pitch;for(int k=0;k<4;++k){q+=dir;if(scaleOk(q,beat))return q;}return pitch+dir*2;};
        auto nearestChordTone=[&](int pitch,double beat){for(int k=0;k<7;++k){if(chordTone(pitch+k,beat))return pitch+k;if(chordTone(pitch-k,beat))return pitch-k;}return pitch;};
        // the register follows the engine's take (global octave, room for the band); the width is the genre's
        double average=0;for(const auto& n:melody)average+=n.pitch;const auto plan=identity(p);
        const int si=std::max(0,p.sectionAtBeat(at+.01));
        const int span=plan.span(si);
        const int centre=int(std::lround(average/melody.size()))+(style.centre-72)/2;
        const int low=centre-style.width,high=centre+style.width;
        hook=true;std::vector<Note> out;std::vector<int> motif;int pitch=nearestChordTone(centre+(int)std::lround((dice()-.5)*8),0),dir=dice()<.5?1:-1;hook=false;
        const int bars=(int)std::ceil(length/4-1e-9);   /* a partial last bar is written too (its notes are cut to the clip below), so a free clip keeps its tail */
        // two rhythm cells from the genre's vocabulary, each varied a little: an onset moved by a 16th,
        // an added 8th, or a dropped weak hit, so takes differ while staying in the style
        auto varied=[&](const char* base){std::string cell(base);
            if(dice()<.6){for(int tries=0;tries<8;++tries){const int i=(int)(dice()*16);if(cell[(size_t)i]!='x'||i%4==0)continue;const int j=i+(dice()<.5?-1:1);if(j<0||j>15||cell[(size_t)j]=='x')continue;cell[(size_t)i]='.';cell[(size_t)j]='x';break;}}
            if(dice()<.35){const int i=(int)(dice()*8)*2;if(cell[(size_t)i]!='x')cell[(size_t)i]='x';}
            if(dice()<.25){for(int tries=0;tries<8;++tries){const int i=(int)(dice()*16);if(cell[(size_t)i]=='x'&&i%4!=0){cell[(size_t)i]='.';break;}}}
            return cell;};
        const std::string cellA=varied(style.cells[(size_t)(dice()*style.cells.size())]),cellB=varied(style.cells[(size_t)(dice()*style.cells.size())]);
        // A DROP OPENS ON ITS HOOK: where the take rests through the first phrase of a drop (fewer than two notes a bar over its first two
        // bars), the phrase is sung anyway: the idea the build-up promised is not left to the fifth bar. A window with a singer stays
        if(p.sections[(size_t)si].type==Section::drop&&at<=p.sectionStart(si)+1e-6&&!p.settings.vocalsPresent&&[&]{int heard=0;for(int step=0;step<32;++step)heard+=(step<16?cellA:cellB)[(size_t)(step%16)]=='x'&&playing(step*.25);return heard<4;}())openTo=std::min(length,span*4.);
        // NOTE TARGETS, PLANNED BEFORE THE CELLS FILL: a guide-tone line through the take's chord changes. At each change
        // the guide moves to the new chord's tone nearest the last guide (a common tone stays, else a step or two); the
        // note the cells strike on a change takes it, and the weak note just before reaches it by step. The counterpoint
        // pass after this only verifies what the plan already wrote.
        std::vector<std::pair<double,int>> guide;
        {auto key=[&](double b){const auto ch=chordAtBeat(harmony(b),at+b);return ch.rootPc*1000+ch.third*10+ch.fifth;};
         // a harmonic line, not the nearest tone: a common tone stays; else the new chord's 3rd or 7th (the guide tones) are
         // preferred, moving against the bass's root, by the smallest step; the take's last change is its cadence and lands
         // on the root or the 3rd
         std::vector<double> at2;{int pk=key(0);for(double b=.5;b<length-.5;b+=.5){const int k=key(b);if(k!=pk){at2.push_back(b);pk=k;}}}
         int g=std::clamp(pitch,low,high);
         for(size_t ix=0;ix<at2.size();++ix){const double b=at2[ix];const auto ch=chordAtBeat(harmony(b),at+b),was=chordAtBeat(harmony(b-.25),at+b-.25);
            const int rootMove=((ch.rootPc-was.rootPc)%12+12)%12;const int bassDir=rootMove==0?0:rootMove<=6?1:-1;const bool cadence=ix+1==at2.size();
            int best=-1,score=1<<20;for(int d=-4;d<=4;++d){const int q=g+d;if(q<low-2||q>high+2||!chordTone(q,b)||!scaleOk(q,b))continue;
                const int r=((q-ch.rootPc)%12+12)%12;const bool guideTone=r==ch.third%12||(ch.seventh>0&&r==ch.seventh%12);
                int sc=std::abs(d)*2;if(d==0)sc-=4;
                if(cadence)sc-=r==ch.third%12?5:r==0?2:0;else if(guideTone)sc-=5;
                if(d!=0&&bassDir!=0&&(d>0)!=(bassDir>0))sc-=2;
                if(sc<score){score=sc;best=q;}}
            if(best<0)best=nearestChordTone(g,b);g=best;guide.push_back({b,g});}}
        auto targetAt=[&](double beat)->int{for(const auto& [b,q]:guide)if(std::abs(beat-b)<1./8.)return q;return -1;};
        auto targetAfter=[&](double beat,double within)->const std::pair<double,int>*{for(const auto& e:guide)if(e.first>beat+1./8.&&e.first-beat<=within)return &e;return nullptr;};
        for(int bar=0;bar<bars;++bar){
            const int inPhrase=bar%span;hook=inPhrase==0;const bool cadence=inPhrase==span-1;
            const bool reuse=!cadence && inPhrase>0 && (inPhrase%2==0||style.hypnotic);
            // antecedent and consequent: inside a section the phrases alternate open (the fifth held) and closed; the
            // section's last phrase ends by its function in the form (open before a drop, suspended before a break)
            const int phrase=bar/span,phrases=std::max(1,bars/span);const int ending=phrase+1>=phrases?plan.cadence(si):(phrase%2==0?1:0);
            const std::string& cell=inPhrase==1?cellB:cellA;std::vector<int> barMotif;int index=0;
            for(int step=0;step<16;++step){if(cell[step]!='x')continue;if(index>=3)hook=false;   /* the hook is the head of the phrase: its first notes */const double beat=bar*4+step*.25;if(!playing(beat)){++index;continue;}
                if(cadence&&step>=(ending==2?6:8))break;   // the phrase ends early, on a held note
                const bool strong=step%4==0;
                if(reuse&&index<(int)motif.size()){   // the motif again, moved with the chord (same steps from the chord)
                    pitch=nearestChordTone(motif[(size_t)index],beat);if(!strong)pitch=scaleOk(motif[(size_t)index],beat)?motif[(size_t)index]:stepFrom(motif[(size_t)index],1,beat);}
                else{const double roll=dice();
                    if(strong||roll<style.leap*.5){if(roll<style.leap){pitch=nearestChordTone(pitch+dir*(dice()<.5?4:7),beat);}else pitch=nearestChordTone(pitch,beat);}
                    else if(roll<style.leap*.5+style.repeat){/* the same note again */}
                    else if(roll>1.-style.step) pitch=stepFrom(pitch,dir,beat);
                    else pitch=nearestChordTone(pitch+3*dir,beat);
                    if(dice()<.25)dir=-dir;}
                if(!(inPhrase==0&&index<3)){   // the phrase's head (the song's idea) keeps its notes
                    const int target=targetAt(beat);
                    if(target>=0)pitch=target;
                    else if(!strong){double nextBeat=-1;for(int k=step+1;k<16;++k)if(cell[k]=='x'){nextBeat=bar*4+k*.25;break;}
                        if(const auto* e=targetAfter(beat,1.);e&&nextBeat>=0&&std::abs(nextBeat-e->first)<1./8.&&std::abs(pitch-e->second)<=7){
                            const int side=pitch>=e->second?1:-1;const int q=stepFrom(e->second,side,beat);if(scaleOk(q,beat))pitch=q;}}}
                {const bool up=pitch>high,down=pitch<low;   /* out of the range the line turns back by step, it does not fold an octave */
                 if(up){pitch=high;while(pitch>low&&!scaleOk(pitch,beat))--pitch;if(strong)pitch=nearestChordTone(pitch,beat);if(pitch>high)pitch=stepFrom(high,-1,beat);}
                 if(down){pitch=low;while(pitch<high&&!scaleOk(pitch,beat))++pitch;if(strong)pitch=nearestChordTone(pitch,beat);if(pitch<low)pitch=stepFrom(low,1,beat);}}if(pitch>high-2)dir=-1;if(pitch<low+2)dir=1;
                Note n;n.start=beat;n.pitch=pitch;n.lane=0;n.velocity=std::clamp((int)std::lround(loudness*(strong?1.+style.accent*.5:1.-style.accent*.4)+(dice()-.5)*8),20,127);
                double next=4;for(int k=step+1;k<16;++k)if(cell[k]=='x'){next=(k-step)*.25;break;}
                n.length=style.legato?std::min(next,2.)*.95:std::min(next*.6,.3);out.push_back(n);barMotif.push_back(pitch);++index;}
            if(cadence && ending==2){   // the turn before a break: a suspended fourth over the chord, resolving down to its third
                const double beat=bar*4+2;if(playing(beat)&&beat<length-.75){const auto ch=chordAtBeat(harmony(beat),at+beat);const int third=ch.third>=0?ch.third:4;
                    int sus=pitch;for(int k=0;k<7;++k){if(((pitch+k-ch.rootPc)%12+12)%12==5){sus=pitch+k;break;}if(((pitch-k-ch.rootPc)%12+12)%12==5){sus=pitch-k;break;}}
                    sus=std::clamp(sus,low-2,high+2);const int res=sus-(5-third);
                    Note a;a.start=std::max(beat,out.empty()?0.:out.back().start+.25);a.length=1.;a.pitch=sus;a.velocity=(int)std::lround(loudness*1.05);a.lane=0;
                    Note b=a;b.start=a.start+1;b.length=std::max(.5,bar*4+4-b.start-.1);b.pitch=res;b.velocity=(int)std::lround(loudness*.9);
                    if(b.start<length-.25){out.push_back(a);out.push_back(b);pitch=res;}}}
            if(cadence && ending!=2){const double beat=bar*4+(out.empty()||out.back().start<bar*4?0.:2.);if(playing(beat)){const auto ch=chordAtBeat(harmony(beat),at+beat);int end=pitch;for(int k=0;k<7;++k){const int iv1=((pitch+k-ch.rootPc)%12+12)%12,iv2=((pitch-k-ch.rootPc)%12+12)%12;auto lands=[&](int iv){return ending==1?iv==ch.fifth:iv==0||iv==ch.third;};
                if(lands(iv1)){end=pitch+k;break;}if(lands(iv2)){end=pitch-k;break;}}
                Note n;n.start=std::max(beat,out.empty()?0.:out.back().start+.25);n.length=std::max(.5,bar*4+4-n.start-.1);n.pitch=std::clamp(end,low-2,high+2);n.velocity=(int)std::lround(loudness);n.lane=0;if(n.start<length-.25)out.push_back(n);}}
            if(inPhrase==0)motif=barMotif;}
        out.erase(std::remove_if(out.begin(),out.end(),[&](const Note& n){return n.start>=length-1./32.||!playing(n.start);}),out.end());
        // one voice: each note ends before the next starts
        std::stable_sort(out.begin(),out.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        for(size_t i=0;i<out.size();++i){if(i+1<out.size())out[i].length=std::min(out[i].length,out[i+1].start-out[i].start-1./64.);out[i].length=std::min(out[i].length,coverEnd(out[i].start)-out[i].start);}
        /* a note left with less than a 16th before the next one or the end of the phrase is a click, not a note */
        out.erase(std::remove_if(out.begin(),out.end(),[](const Note& n){return n.length<1./16.;}),out.end());
        if(out.size()<2)continue;
        // a held melody note never sits a semitone from the accompaniment it sounds with: it moves to
        // the nearest chord tone that does not
        // (judged on the chords the band plays there, not on the band's notes of the moment: the lead's take is
        // the same whether the band is being written with it or is already finished, so NEW FEEL never changes it)
        {auto slot=[](double b){return std::floor((b+.125)/2)*2;};
         auto rubs=[&](int pitch,double from,double to){for(double b:{from,std::min(to,from+2.)-.01}){const auto ch=chordAtBeat(harmony(b),at+b);
                for(int iv:{0,ch.third,ch.fifth,ch.seventh}){if(iv<0)continue;const int d=((pitch-ch.rootPc-iv)%12+12)%12;if(d==1||d==11)return true;}}return false;};
         for(auto& n:out){if(n.length<.5||!rubs(n.pitch,slot(n.start),slot(n.start)+2))continue;
            for(int k=1;k<7;++k){bool done=false;for(int q:{n.pitch-k,n.pitch+k})if(q>=low-2&&q<=high+2&&chordTone(q,n.start)&&!rubs(q,slot(n.start),slot(n.start)+2)){n.pitch=q;done=true;break;}if(done)break;}}}
        // NEW FEEL and humanize stay audible: each note takes the micro-timing of the engine's nearest onset
        for(auto& n:out){const Note* near=nullptr;{const size_t k=firstAfter(n.start);for(size_t c:{k?k-1:k,k})if(c<melody.size()&&(!near||std::abs(melody[c].start-n.start)<std::abs(near->start-n.start)))near=&melody[c];}
            const double placed=n.start;   /* the cover is measured where the note was placed, before its micro-timing */
            // the swing belongs to the note's own 16th (an upbeat lead note copied an on-beat onset and played
            // straight): the neighbour lends only its humanize, the swing is the clip's, on the upbeats
            if(near&&std::abs(near->start-n.start)<.5){const double grid=std::round(n.start*4),nearGrid=std::round(near->start*4);
                const double swing=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);auto delay=[&](double g){return ((long long)std::llround(g+at*4)&1)?swing:0.;};
                const double human=near->start-nearGrid/4-delay(nearGrid);
                if(std::abs(human)<.1)n.start=std::max(0.,grid/4+delay(grid)+human);}
            n.length=std::min(n.length,coverEnd(placed)-n.start);}
        out.erase(std::remove_if(out.begin(),out.end(),[](const Note& n){return n.length<1./16.;}),out.end());
        for(size_t i=0;i+1<out.size();++i)out[i].length=std::max(1./64.,std::min(out[i].length,out[i+1].start-out[i].start-1./128.));
        c.notes=std::move(out);tidyNotes(c,length);
    }
}
// Voicings across the band, pitch classes untouched: where the lead plays, a strings chord of
// three or more notes moves its notes inside the lead's register an octave down (not below C3);
// a guitar chord of three or more notes lifts its lowest note an octave when it doubles the bass
// note sounding at that moment. Generated, unlocked clips only.
// A note pushed over the barline by anticipateChanges (the next chord an 8th early, held into the bar): the passes that
// read another part's notes see it where the engine wrote it, on the one, so they decide alike before and after the push.
static bool pushedOver(const Project& p,double from,double to,double* line=nullptr){
    const double l=std::ceil(from/4.-1e-9)*4.;if(l-from<.05||l-from>.6||to<l+.05)return false;const int si=p.sectionAtBeat(l+.01);if(si<0)return false;
    const auto h=activeHarmony(p,si);const auto a=chordAtBeat(h,l-.05),b=chordAtBeat(h,l+.01);if(a.rootPc==b.rootPc&&a.third==b.third)return false;if(line)*line=l;return true;}
static void ensembleVoicing(Project& p,const std::function<bool(int,int)>& inScope){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;
    struct Span{double from,to;int pitch;};
    auto spans=[&](int ti){std::vector<Span> out;const auto& t=p.tracks[(size_t)ti];if(t.mute)return out;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)out.push_back({at+n.start,at+n.start+n.length,n.pitch});}return out;};
    const auto lead=spans(leadTrack),bass=spans(1);
    auto& strings=p.tracks[2];
    if(!strings.locked&&!lead.empty())for(size_t ci=0;ci<strings.clips.size();++ci){auto& c=strings.clips[ci];if(c.locked||!inScope(2,(int)ci))continue;const double at=p.clipStart(2,(int)ci);
        std::map<long,int> chord;for(const auto& n:c.notes)++chord[std::lround(n.start*8)];
        for(auto& n:c.notes){if(chord[std::lround(n.start*8)]<3)continue;const double from=at+n.start,to=from+n.length;int low=128,high=-1;
            for(const auto& l:lead)if(l.from<to&&l.to>from){low=std::min(low,l.pitch);high=std::max(high,l.pitch);}
            const bool taken=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return std::abs(o.start-n.start)<1./16.&&o.pitch==n.pitch-12;});   // never stack two equal notes
            if(high>=0&&!taken&&n.pitch>=low-2&&n.pitch<=high+2&&n.pitch-12>=48)n.pitch-=12;}
        tidyNotes(c,p.clipLength(2,(int)ci));}
    // No semitone between parts: a strings (or guitar) note a minor second / minor ninth above or
    // below a piano note it sustains with moves an octave, to the side where the interval becomes a
    // major seventh; the piano keeps its voicing. Pitch classes stay, so the harmony is unchanged.
    // a piano chord pushed over the barline (the next chord an 8th early) is not a clash for the part still on the old chord
    {auto piano=spans(0);piano.erase(std::remove_if(piano.begin(),piano.end(),[&](const Span& o){return pushedOver(p,o.from,o.to);}),piano.end());auto declash=[&](int ti,std::vector<Span> against){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||against.empty())return;
        // sorted by start, so each note looks only at the spans that can overlap it (the whole song, scanned per note, was quadratic)
        std::stable_sort(against.begin(),against.end(),[](const Span& a,const Span& b){return a.from<b.from;});double longest=0;for(const auto& o:against)longest=std::max(longest,o.to-o.from);
        auto window=[&](double from){return std::lower_bound(against.begin(),against.end(),from-longest,[](const Span& s,double x){return s.from<x;});};
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.notes.empty()||!inScope(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);bool moved=false;
            auto clashes=[&](int pitch,double from,double to){int count=0;for(auto it=window(from);it!=against.end()&&it->from<to;++it){const auto& o=*it;if(o.to<=from||std::min(o.to,to)-std::max(o.from,from)<.125)continue;const int lo=std::min(pitch,o.pitch),hi=std::max(pitch,o.pitch);if(hi!=lo&&(hi-lo)%12==1)++count;}return count;};
            for(auto& n:c.notes){const double from=at+n.start,to=from+n.length;const int now=clashes(n.pitch,from,to);if(!now)continue;
                int best=n.pitch,fewest=now;for(int shift:{-12,12,-24,24}){const int q=n.pitch+shift;if(q<36||q>96)continue;
                    if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==q&&std::abs(o.start-n.start)<1./16.;}))continue;
                    const int k=clashes(q,from,to);if(k<fewest){fewest=k;best=q;}}
                if(best!=n.pitch){n.pitch=best;moved=true;}
                // still a semitone: when the piano or this part already holds that pitch class in another
                // octave, this doubling goes
                const bool doubledHere=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.velocity>0&&o.pitch!=n.pitch&&((o.pitch-n.pitch)%12+12)%12==0&&std::abs(o.start-n.start)<1./16.;});
                if(fewest>0&&(doubledHere||std::any_of(against.begin(),against.end(),[&](const Span& o){return o.from<to&&o.to>from&&((o.pitch-n.pitch)%12+12)%12==0;}))){n.velocity=0;moved=true;}}
            if(moved){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity==0;}),c.notes.end());tidyNotes(c,p.clipLength(ti,(int)ci));}}};
     declash(2,piano);auto withStrings=piano;const auto strings2=spans(2);withStrings.insert(withStrings.end(),strings2.begin(),strings2.end());declash(3,withStrings);
     // Guitar and piano in one register double each other (up to 45% unisons in Piano House and '90s): a guitar
     // chord whose notes mostly sit on piano notes sounding with them moves an octave, up while it stays
     // under C6, else down (not below C3). Pitch classes stay.
     {auto& gt=p.tracks[3];if(!gt.locked&&!gt.mute&&!piano.empty()){auto sorted=piano;std::stable_sort(sorted.begin(),sorted.end(),[](const Span& a,const Span& b){return a.from<b.from;});double longest=0;for(const auto& o:sorted)longest=std::max(longest,o.to-o.from);
        auto unison=[&](int pitch,double from,double to){for(auto it=std::lower_bound(sorted.begin(),sorted.end(),from-longest,[](const Span& x,double v){return x.from<v;});it!=sorted.end()&&it->from<to;++it)if(it->to>from&&it->pitch==pitch&&std::min(it->to,to)-std::max(it->from,from)>=.125)return true;return false;};
        for(size_t ci=0;ci<gt.clips.size();++ci){auto& c=gt.clips[ci];if(c.locked||c.notes.empty()||!inScope(3,(int)ci))continue;const double at=p.clipStart(3,(int)ci);
            std::map<long,std::vector<size_t>> chords;for(size_t i=0;i<c.notes.size();++i)chords[std::lround(c.notes[i].start*8)].push_back(i);
            for(const auto& [onset,idx]:chords){int same=0,low=128,high=-1;for(size_t i:idx){const auto& n=c.notes[i];low=std::min(low,n.pitch);high=std::max(high,n.pitch);if(unison(n.pitch,at+n.start,at+n.start+n.length))++same;}
                if(same==0)continue;
                // a few doubled notes in a fuller chord: those notes leave the guitar (the piano already plays them), the rest stays where it is
                if(same*2<=(int)idx.size()){for(size_t i:idx){auto& n=c.notes[i];if(!unison(n.pitch,at+n.start,at+n.start+n.length))continue;
                    for(int q:{n.pitch+12,n.pitch-12})if(q>=48&&q<84&&!unison(q,at+n.start,at+n.start+n.length)&&std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==q&&std::abs(o.start-n.start)<1./16.;})){n.pitch=q;break;}   /* never onto a strum note of the same pitch (a flam) */}continue;}   // a few doubled notes: each moves an octave, the chord keeps its size
                const int shift=high+12<84?12:low-12>=48?-12:0;if(!shift)continue;for(size_t i:idx)c.notes[i].pitch+=shift;}
            tidyNotes(c,p.clipLength(3,(int)ci));}}}}
    auto& guitar=p.tracks[3];
    if(!guitar.locked&&!bass.empty())for(size_t ci=0;ci<guitar.clips.size();++ci){auto& c=guitar.clips[ci];if(c.locked||!inScope(3,(int)ci))continue;const double at=p.clipStart(3,(int)ci);
        std::map<long,std::vector<size_t>> chords;for(size_t i=0;i<c.notes.size();++i)chords[std::lround(c.notes[i].start*8)].push_back(i);
        // the doubled root leaves the bass register: up an octave, or out when that octave is
        // already in the chord (its pitch class stays, so the bar's harmony is unchanged)
        std::vector<bool> drop(c.notes.size(),false);
        for(const auto& [step,members]:chords){if(members.size()<3)continue;size_t lowest=members[0];for(size_t i:members)if(c.notes[i].pitch<c.notes[lowest].pitch)lowest=i;
            const double beat=at+c.notes[lowest].start;bool doubled=false;for(const auto& b:bass)if(b.from<=beat+1e-6&&b.to>beat+1e-6&&((b.pitch-c.notes[lowest].pitch)%12+12)%12==0){doubled=true;break;}
            if(!doubled)continue;const int up=c.notes[lowest].pitch+12;const double start=c.notes[lowest].start;const bool there=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.pitch==up&&std::abs(o.start-start)<1./16.;});
            if(there)drop[lowest]=true;else if(up<=84)c.notes[lowest].pitch=up;}
        std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!drop[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);
        tidyNotes(c,p.clipLength(3,(int)ci));}   // the canonical order and overlaps, as normalise() leaves them
}
// A note held over a chord change ends at the change when it is not a tone of the new chord
// (a piano chord ringing into the next one, a strings pad late on the change). Tones the
// new chord shares keep ringing; anticipations (the next chord pushed early) are its tones.
static void trimHoldovers(Project& p,const std::function<bool(int,int)>& fresh){
    auto tone=[](int pitch,const sgk::Chord& c){const int r=((pitch-c.rootPc)%12+12)%12;if(r==0)return true;for(int iv:{c.third,c.fifth,c.seventh,c.ninth,c.eleventh,c.thirteenth,c.sixth})if(iv>=0&&iv%12==r)return true;return false;};
    // every section's harmony read once (it was copied twice per half beat of every held note)
    std::vector<Settings> harmony;for(int si=0;si<(int)p.sections.size();++si)harmony.push_back(activeHarmony(p,si));if(harmony.empty())return;
    for(int ti:{0,2,3,leadTrack}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.notes.empty()||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);bool cut=false;
            for(auto& n:c.notes){const double a=at+n.start,b=a+n.length;
                for(double x=std::floor(a*2)/2+.5;x<b-.125;x+=.5){const int s0=std::max(0,p.sectionAtBeat(x-.01)),s1=std::max(0,p.sectionAtBeat(x+.01));
                    const auto before=chordAtBeat(harmony[(size_t)std::min(s0,(int)harmony.size()-1)],x-.01),after=chordAtBeat(harmony[(size_t)std::min(s1,(int)harmony.size()-1)],x+.01);
                    // the whole chord (sevenths and extensions too: Cmaj7 -> C7 is a change), and every change the note crosses, not only the first
                    if(before.rootPc==after.rootPc&&before.third==after.third&&before.fifth==after.fifth&&before.seventh==after.seventh&&before.ninth==after.ninth&&before.eleventh==after.eleventh&&before.thirteenth==after.thirteenth&&before.sixth==after.sixth)continue;
                    if(tone(n.pitch,after))continue;
                    if(x-a>=1./16.){n.length=x-a-1./64.;cut=true;}break;}}
            if(cut)tidyNotes(c,p.clipLength(ti,(int)ci));}}
}
// Band interplay (Afro and Latin House): one part leads, the others answer instead of all
// playing at once. Latin: the piano montuno leads, guitar and lead drop the hits that land on a
// montuno attack, so they answer in its gaps. Afro: kick, bass and the percussion ostinato stay;
// guitar and lead take turns phrase by phrase (4 bars) where both would play. Only generated,
// unlocked clips change, and a clip never loses more than 70% of its notes.
static void bandInterplay(Project& p,const std::function<bool(int,int)>& inScope){
    const int genre=p.settings.genre;if(genre!=afroHouseGenre&&genre!=latinHouseGenre)return;
    if((int)p.tracks.size()<=leadTrack)return;
    auto thin=[&](int ti,const std::function<bool(double)>& drop){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute)return;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.notes.empty()||!inScope(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);
            // weighted, not binary: a part keeps its own accents (the loudest hits and its bar downbeats) and about one
            // clash in four as an intended ensemble hit; only its weak, overlapping attacks give way
            int loudest=0;for(const auto& n:c.notes)loudest=std::max(loudest,n.velocity);
            auto accent=[&](const Note& n){const double beat=at+n.start;return n.velocity*100>=loudest*92||std::abs(beat/4-std::round(beat/4))<1./128.||mix((std::uint32_t)std::lround(beat*8)*0x9e3779b1U^(std::uint32_t)ti)%4==0;};
            std::vector<Note> kept;for(const auto& n:c.notes)if(accent(n)||!drop(at+n.start))kept.push_back(n);
            if(kept.size()*10>=c.notes.size()*3)c.notes=std::move(kept);}};
    if(genre==latinHouseGenre){
        std::set<long> montuno;const auto& piano=p.tracks[0];
        // A muted piano is not heard: nothing answers it.
        if(!piano.mute){
            for(size_t ci=0;ci<piano.clips.size();++ci){
                const double at=p.clipStart(0,(int)ci);
                for(const auto& n:piano.clips[ci].notes)montuno.insert(std::lround((at+n.start)*4));
            }
        }
        for(int ti:{3,leadTrack})thin(ti,[&](double beat){return montuno.count(std::lround(beat*4))>0;});
    }else{
        std::map<long,std::array<int,2>> busy;   // per 4-bar phrase: guitar and lead note counts
        for(int which=0;which<2;++which){const int ti=which?leadTrack:3;const auto& t=p.tracks[(size_t)ti];if(t.mute)continue;
            for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)++busy[(long)std::floor((at+n.start)/16.)][(size_t)which];}}
        for(int which=0;which<2;++which)thin(which?leadTrack:3,[&](double beat){const long phrase=(long)std::floor(beat/16.);const auto it=busy.find(phrase);
            return it!=busy.end()&&it->second[0]>0&&it->second[1]>0&&(phrase%2==0)==(which==0);});   // even phrases: the lead answers, odd: the guitar
    }
}
// The passes that run on freshly written takes, after the engines: the lead's melody, the band's
// interplay, ensemble voicing, held-over notes and the VST articulation profiles. Every path that
// writes takes (generation, a global feel change) runs them, so the result never depends on it.
static std::uint64_t engineOutput(const std::vector<Note>& notes){std::uint64_t h=1469598103934665603ULL;for(const auto& n:notes)for(long v:{std::lround(n.start*3840),std::lround(n.length*3840),(long)n.pitch,(long)n.velocity,(long)n.lane}){h^=(std::uint64_t)v;h*=1099511628211ULL;}return h?h:1;}
// A player is never a grid: the time drifts a few milliseconds and comes back (a slow random walk,
// not a dice roll per note), a section's chord enters voice by voice, and each phrase breathes (its
// downbeat leans in, the line swells toward the turnaround). Deterministic per take; the kick and
// the crash stay on the grid, electronic genres get half the drift.
// A bassist walks into the next chord: a short note on the last eighth before a change of root
// becomes a chromatic or scale step onto the new root (soul and gospel often, deep house sometimes,
// techno never), when the bass does land on that root.
static void bassApproach(Clip& c,const Project& p,double at,double beats){
    const auto g=(Genre)p.settings.genre;
    const double chance=g==Genre::soulful||g==Genre::gospel||g==Genre::neoSoul||g==Genre::discoHouse?.55:g==Genre::deepHouse||g==Genre::ninetiesHouse||g==Genre::pianoHouse||g==Genre::chill?.3:g==Genre::afroHouse||g==Genre::latinHouse||g==Genre::ukGarage?.2:0.;
    if(chance<=0||c.notes.size()<3)return;std::uint32_t r=mix(c.seed^0x7a3b91c5U);auto dice=[&](){return nextDice(r);};
    std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
    for(size_t i=0;i+1<c.notes.size();++i){auto& n=c.notes[i];const auto& next=c.notes[i+1];const double qs=std::round(n.start*8)/8,change=std::floor(qs+1e-6)+1;   // read on the written grid: a new feel never changes the choice
        if(change-qs>.5+1e-6||change-qs<.2||n.length>.5+1e-6||std::abs(next.start-change)>.06||change>=beats)continue;
        const int si=std::max(0,p.sectionAtBeat(at+n.start));const auto h=activeHarmony(p,si);const auto now=chordAtBeat(h,at+qs),then=chordAtBeat(h,at+change);
        if(now.rootPc==then.rootPc||((next.pitch-then.rootPc)%12+12)%12!=0||dice()>=chance)continue;
        const int step=dice()<.6?1:2,sign=dice()<.5?-1:1;
        // never a semitone under a tone of the chord still sounding: that passing note rubs against the piano
        auto rubs=[&](int pitch){const int iv=((pitch+1-now.rootPc)%12+12)%12;return iv==0||iv==now.third||iv==now.fifth||iv==now.seventh;};
        int approach=-1;for(const int d:{sign*step,-sign*step,sign*(3-step),-sign*(3-step)}){const int q=next.pitch+d;if(q>=28&&q<=64&&!rubs(q)&&std::abs(q-n.pitch)<=7){approach=q;break;}}
        if(approach>=0)n.pitch=approach;}
}
// A player's pocket, not dice: each note's distance from its grid point (16ths and 8th triplets) stays within
// 0.012 beats (about 6 ms) of the take's own median placement on that kind of step, so the part keeps its feel (behind,
// ahead, swung) without random scatter. The lead's dynamics follow the phrase: each velocity stays within 15 of
// the mean of its neighbours. The guitar keeps its strums as they are.
static void tightenPocket(std::vector<Note>& notes,int ti,bool keepRolls=false){
    if(notes.size()<4||ti==3)return;
    // three kinds of step, each with its own pocket: 8ths, the upbeat 16ths (where the swing lives) and triplets
    // (one pocket for 16ths and triplets pulled swung upbeats back to the grid: Afro keys played straight)
    auto kindOf=[](double b,double& g){const double a=std::round(b*4)/4,t=std::round(b*6)/6;
        if(std::abs(b-a)<=std::abs(b-t)+1e-9){g=a;return ((long long)std::llround(a*4)&1)?1:0;}g=t;return 2;};
    // an arpeggiated chord (its notes a few ms apart) keeps the engine's timing: its upper notes read as upbeat
    // 16ths and were pulled onto the grid with them
    std::vector<bool> rolled(notes.size(),false);
    if(keepRolls&&ti==0)for(size_t i=0;i<notes.size();++i)for(size_t k=0;k<notes.size();++k)if(k!=i&&std::abs(notes[k].start-notes[i].start)<1./24.&&std::abs(notes[k].start-notes[i].start)>1./256.){rolled[i]=true;break;}
    std::array<std::vector<double>,3> offsets;for(size_t i=0;i<notes.size();++i){if(rolled[i])continue;double g=0;const int k=kindOf(notes[i].start,g);offsets[(size_t)k].push_back(notes[i].start-g);}
    std::array<double,3> pocket{};for(int k=0;k<3;++k){auto& o=offsets[(size_t)k];if(o.empty())continue;std::nth_element(o.begin(),o.begin()+(long)o.size()/2,o.end());pocket[(size_t)k]=o[o.size()/2];if(ti==leadTrack)pocket[(size_t)k]=std::clamp(pocket[(size_t)k],-.008,.008);}   // the lead sings on the beat: its engine's fixed lag (about 16 ms) dragged every phrase
    for(size_t i=0;i<notes.size();++i){if(rolled[i])continue;auto& n=notes[i];double g=0;const int k=kindOf(n.start,g);const double off=n.start-g;if(std::abs(off)>.06)continue;const double target=pocket[(size_t)k];
        const double start=std::max(0.,g+target+std::clamp(off-target,-.012,.012));   /* a clamp, so a second pass changes nothing */
        if(std::any_of(notes.begin(),notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==n.pitch&&o.start<n.start+n.length&&o.start+o.length>std::min(start,n.start)-1./32.&&(o.start<n.start||o.start<start+n.length);}))continue;   /* never into a note of the same pitch */n.start=start;}
    if(ti==leadTrack&&notes.size()>=3){std::vector<int> v;for(const auto& n:notes)v.push_back(n.velocity);
        for(size_t i=1;i+1<notes.size();++i){const double mean=.5*(v[i-1]+v[i+1]);notes[i].velocity=std::clamp((int)std::lround(std::clamp((double)v[i],mean-15,mean+15)),1,127);}}   /* within 15 of its neighbours (6 flattened the phrase): idempotent too */
}
// The hook copies nearby microtiming before the harmony passes. A
// straight neighbour or a delay beyond the jitter cutoff can erase
// shuffle. Restore it after voicing, without moving the note release.
static void restoreLeadShuffle(Clip& clip,const Project& p,double beats){
    const auto genre=Genre(p.settings.genre);
    if(genre!=Genre::ukGarage && genre!=Genre::neoSoul)return;
    const auto& track=p.tracks[leadTrack];
    if(track.engine.pattern>=0 || track.instrument=="sample" || track.freeTimeline || clip.audioOffset>=0)return;
    const double delay=takeFeel(track.engine.swing,clip.feel[1],p.settings.swing)/12.;
    if(delay<=0.)return;
    for(auto& note:clip.notes){
        const auto step=std::llround(note.start*4);
        if(!(step&1))continue;
        const double grid=step*.25;
        // Already swung attacks and deliberate triplets keep their placement.
        const double offset=note.start-grid;
        if(std::abs(offset)>.025 || offset>=delay*.5)continue;
        if(note.length-delay<1./16. || note.start+delay>=beats)continue;
        note.start+=delay;
        note.length-=delay;
    }
}

// One ensemble clock for the whole band: every part reads the same slow wander at the same absolute
// beat (from the song seed, plus this track's NEW FEEL seed when the player asks for another feel),
// coupled by role — the kick barely moves, hats and percussion breathe most, bass and lead stay close
// to the pulse. On top of it each attack takes a small played variation of velocity and gate.
static void livePerformance(Clip& c,const Project& p,int ti,double beats,double startBeat=0){
    if(c.notes.empty())return;
    static constexpr double driftMs[legacyTrackCount+1]{5.5,4.5,8,5.5, 1.2,2,2,3,3.5,3,3,4,4,4,3.5,3,0, 7};
    const int slot=ti==leadTrack?legacyTrackCount:ti;if(slot<0||slot>legacyTrackCount)return;
    if(ti==leadTrack && c.loopLength<=0)restoreLeadShuffle(c,p,beats);
    const auto& t=p.tracks[(size_t)ti];const double human=takeFeel(t.engine.humanize,c.feel[2],p.settings.humanize);if(human<=.01)return;   // HUMANIZE 0: exactly as written
    // Afro House plays on one tight grid with its percussion: the band's late drift (keys sat about 7 ms behind) shrinks to a hair
    const double genreScale=isElectronicGenre(p.settings.genre)?.5:p.settings.genre==(int)Genre::afroHouse&&(ti<4||ti==leadTrack)?.3:1.;
    const double scale=genreScale*std::clamp(.6+human*1.6,.6,1.4),ms=driftMs[slot]*scale;
    const double beat=60000./std::max(30.,p.settings.bpm);   // ms per beat
    // the pocket: where each part sits against the kick. Snare and clap lay back in the genres that lean (Deep, Garage,
    // Neo Soul, Soulful, Chill), the keys, strings and guitar sit a little behind, the bass and the lead on the beat
    const auto pg=(Genre)normaliseGenre(p.settings.genre);const bool lean=pg==Genre::deepHouse||pg==Genre::ukGarage||pg==Genre::neoSoul||pg==Genre::soulful||pg==Genre::chill;
    const double pocketMs=genreScale*(ti==5||ti==6?(lean?11.:3.):ti==0||ti==3?4.:ti==2?6.:ti==1||ti==leadTrack?.5:isDrumTrack(ti)?1.:0.);
    std::uint32_t r=mix(c.seed^mix((std::uint32_t)ti*0x9e3779b1U+0x51ed270bU));auto dice=[&](){return nextDice(r);};
    // the shared wander: smoothed value noise on absolute beats, identical for every part that plays
    // there; a track's own NEW FEEL seed re-rolls its place in the ensemble, nothing else does
    const std::uint32_t clockSeed=p.settings.seed^(t.engine.humanizeSeed*0x9e3779b1U)^0x51ed270bU;
    auto beatValue=[&](long long i){return ((mix(clockSeed^(std::uint32_t)(i*0x85ebca6bLL))%1000)/999.-.5)*2.;};
    auto driftAt=[&](double b){const double absBeat=startBeat+b;const long long i=(long long)std::floor(absBeat);const double frac=absBeat-(double)i;
        const double smooth=frac*frac*(3.-2.*frac);
        auto smoothed=[&](long long j){return .25*beatValue(j-1)+.5*beatValue(j)+.25*beatValue(j+1);};
        return std::clamp(smoothed(i)+(smoothed(i+1)-smoothed(i))*smooth,-1.,1.);};
    const double coupling=ti==4?.35:ti==1||ti==leadTrack?.55:ti==5||ti==6?.8:isDrumTrack(ti)?1.:.75;
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    for(size_t i=0;i<c.notes.size();){size_t j=i;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<1./24.)++j;   // a chord moves together
        const double at=c.notes[i].start;
        double shiftMs=pocketMs+(ms>0?driftAt(at)*ms*coupling+(dice()-.5)*ms*.08:0.);
        const double earliest=ti==4?-.8:ti==1||ti==leadTrack?-1.5:0.;   // the pulse may lean a hair early; entries and percussion never anticipate
        if(shiftMs<0&&std::abs(at-std::round(at/4.)*4.)<1./64.)shiftMs=0;
        const double shift=std::clamp(shiftMs,earliest,pocketMs+ms)/beat;
        const int bar=(int)std::floor(at/4+1e-9),inPhrase=bar%8;
        // phrase dynamics: the first downbeat of each 4 bars leans in, and the line swells through 8
        // (an arc of about +-10% through the 8 bars, it moved 2.5%), and the last two bars of a take build into what follows
        const double swell=1.+.2*((inPhrase+std::fmod(at,4.)/4.)/8.-.5)+((bar%4==0&&std::fmod(at,4.)<.05)?.04:0.)+(beats>=16&&at>=beats-8?.08*(at-(beats-8))/8.:0.);
        // one played variation per attack (a chord shares it), from the absolute step: the same take
        // regenerated in any scope plays the same way, NEW FEEL plays it another way
        const long long step=(long long)std::llround((startBeat+at)*4);
        const auto played=mix(clockSeed^(std::uint32_t)(step*0x9e3779b1LL)^(std::uint32_t)ti*0x85ebca6bU);
        const int velocitySpread=ti==4?2:ti==5||ti==6?3:isDrumTrack(ti)?5:3;
        const int velocityDelta=(int)((played%(std::uint32_t)(2*velocitySpread+1)))-velocitySpread;
        const double gateScale=.92+.16*((played>>16)%1000)/999.;
        for(size_t k=i;k<j;++k){auto& n=c.notes[k];
            double voice=0;int lift=0;
            if(ti==2&&j-i>=2){voice=dice()*ms*2.2/beat;lift=(k==j-1?4:0)+(int)std::lround((dice()-.5)*8);}   // strings: each desk enters on its own, the top line sings
            const double end=n.start+n.length;double start=std::clamp(n.start+shift+voice,0.,std::max(0.,beats-1./64.));
            const double barline=std::round(n.start/4.)*4.;   // a barline attack humanised a hair early still belongs to its bar
            if(std::abs(n.start-barline)<1./64.)start=std::max(start,std::min(barline,beats-1./64.));
            double gate=n.length*gateScale;   // a passing note never grows into a held one
            if(n.length<.5)gate=std::min(gate,.499);if(n.length<.25)gate=std::min(gate,.249);
            n.start=start;n.length=std::max(1./64.,n.length<.5?std::min({gate,beats-start,std::ceil(end-1e-9)-start}):std::min(end+std::min(shift,0.),beats)-start);   // a short note keeps its gate (played a little longer or shorter) up to the next beat, where stops and phrases end; a long one keeps its release   // the release stays where it was: a held chord never crosses into the next phrase
            const int before=n.velocity;
            n.velocity=bandLevel(std::lround(n.velocity*swell)+lift+velocityDelta,ti);
            if(ti==5||ti==6)n.velocity=before>=85?std::max(n.velocity,86):std::min(n.velocity,84);   // a ghost never becomes a backbeat, or the reverse
            if(ti==6)n.velocity=std::min(n.velocity,124);}
        i=j;}
    tidyNotes(c,beats);
    if(ti==leadTrack)for(size_t i=0;i+1<c.notes.size();++i)c.notes[i].length=std::max(1./64.,std::min(c.notes[i].length,c.notes[i+1].start-c.notes[i].start-1./64.));
}
// The piano states a two-bar idea and answers it: in each four-bar phrase the third bar plays the
// first bar's rhythm again (its accents and lengths), on the chord that bar holds; the second and
// fourth bars keep their own figure, so the variation lands at the turnaround. A bar the engine left
// sparse (a gap, an entry) keeps what it has.
// Deep and Chill keys hold long chords, so a new take barely changed them. Each take now picks its
// own voicing (the same chords one inversion up or down), whether a chord change is pushed an
// eighth early, and whether a long chord is struck again on beat three. Decided on the written grid.
static void chordTake(Clip& c,std::uint32_t salt,double beats,bool anticipate=true);
static void pianoTake(Clip& c,const Project& p,double beats){
    const auto g=(Genre)p.settings.genre;if(g!=Genre::deepHouse&&g!=Genre::chill)return;chordTake(c,0x2c1b3c6dU,beats);
}
// Held chords (Deep / Chill keys, and the string pads of every genre) vary per take the same way.
// The pad's rhythm, one per song: held (two in five songs), restruck on the half bar, stabs on a 3-3-2 figure, offbeat
// pulses, or one long chord every two bars where the harmony holds. Ten genres had one or two held patterns only.
static void padRhythm(Clip& c,int style,double beats){
    if(style<2||c.notes.size()<3)return;std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    std::vector<std::vector<Note>> chords;for(const auto& n:c.notes){if(chords.empty()||n.start-chords.back().front().start>=1./24.)chords.push_back({});chords.back().push_back(n);}
    std::vector<Note> out;
    for(size_t k=0;k<chords.size();++k){const auto& ch=chords[k];const double from=ch.front().start;double to=from;for(const auto& n:ch)to=std::max(to,n.start+n.length);
        const double end=k+1<chords.size()?std::min(to,chords[k+1].front().start):to;
        if(end-from<1.5){out.insert(out.end(),ch.begin(),ch.end());continue;}
        std::vector<std::pair<double,double>> hits;
        if(style==2){for(double b=std::floor(from/4)*4;b<end-1e-6;b+=4)for(double o:{0.,1.5,3.})if(b+o>=from-1e-6&&b+o<end-.25)hits.push_back({b+o,.6});}
        else if(style==3){for(double b=std::floor(from)+.5;b<end-1e-6;b+=1.)if(b>=from-1e-6)hits.push_back({b,.35});if(hits.empty())hits.push_back({from,end-from});}
        else{for(double b=from;b<end-1e-6;b+=2.)hits.push_back({b,std::min(1.9,end-b)});}
        if(hits.empty()){out.insert(out.end(),ch.begin(),ch.end());continue;}
        for(size_t h=0;h<hits.size();++h)for(const auto& n:ch){Note o=n;o.start=hits[h].first;o.length=std::max(1./16.,std::min(hits[h].second,beats-o.start));o.velocity=std::clamp(n.velocity-(h%2?10:0)+(style==3?-6:0),1,127);out.push_back(o);}}
    c.notes=out;tidyNotes(c,beats);
}
static void chordTake(Clip& c,std::uint32_t salt,double beats,bool anticipate){
    if(c.notes.size()<4)return;
    const std::uint32_t r=mix(c.seed^salt);const int inversion=(int)(r%3)-1;const bool push=anticipate&&((r>>2)&1),restrike=(r>>3)&1;
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    std::vector<Note> out;
    for(size_t i=0;i<c.notes.size();){size_t j=i;while(j<c.notes.size()&&std::round(c.notes[j].start*8)==std::round(c.notes[i].start*8))++j;
        std::vector<Note> chord(c.notes.begin()+(long)i,c.notes.begin()+(long)j);
        if(chord.size()>=3&&inversion!=0){if(inversion>0&&chord.front().pitch+12<=96){chord.front().pitch+=12;}else if(inversion<0&&chord.back().pitch-12>=36){chord.back().pitch-=12;}
            std::stable_sort(chord.begin(),chord.end(),[](const Note& a,const Note& b){return a.pitch<b.pitch;});
            for(size_t k=1;k<chord.size();++k)if(chord[k].pitch==chord[k-1].pitch)chord[k].velocity=0;}   // never two equal notes
        const double at=std::round(chord.front().start*8)/8;const bool barStart=std::abs(at/4-std::round(at/4))<1e-6;
        if(push&&barStart&&at>=4&&((int)std::lround(at/4))%2==1)for(auto& n:chord){n.start=std::max(0.,n.start-.5);n.length+=.5;}   // anticipation: the chord lands on the and of four
        for(auto& n:chord){if(n.velocity==0)continue;
            if(restrike&&n.length>=3.5&&barStart){Note again=n;again.start=n.start+2;again.length=n.length-2;again.velocity=std::max(1,n.velocity-14);n.length=1.9;out.push_back(n);if(again.start<beats-1./32.)out.push_back(again);}
            else out.push_back(n);}
        i=j;}
    c.notes=out;tidyNotes(c,beats);
}
// Latin House guitar plays a montuno of its own instead of the Afro guitar cells the engine shares:
// a two-bar syncopated figure (the take picks one of three), on the chords the engine voiced.
static void latinMontuno(Clip& c,double beats,double swing,const Clip* keys,const Clip* bass){   // swing: the band's delay of an upbeat 16th, in beats
    if(c.notes.size()<3)return;
    static const char* const cells[]{"x.x..x.x.x..x.x...x..x.x.x.x.x.x","..x.x..x..x.x..x..x.x..x.x..x.x.","x..x.x.x..x..x.x.x..x.x.x..x.x.x"};
    const char* cell=cells[mix(c.motifSeed^0x6d0e7a1fU)%3];
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    std::vector<std::vector<Note>> chords;for(const auto& n:c.notes){if(chords.empty()||n.start-chords.back().front().start>=1./24.)chords.push_back({});chords.back().push_back(n);}
    std::vector<Note> out;
    // Keep the first side of the two-bar figure. At phrase endings
    // try the other Latin answers against the current montuno and tumbao.
    std::set<long> pianoHits,bassHits;
    if(keys && bass){
        for(const auto& n:keys->notes)pianoHits.insert(std::lround(n.start*4));
        for(const auto& n:bass->notes)bassHits.insert(std::lround(n.start*4));
    }
    for(double bar=0;bar<beats-1e-9;bar+=8){
        const char* reply=cell;
        if(bar>=24 && int(bar)%16==8 && bar+8<=beats && !pianoHits.empty()){
            auto clashes=[&](const char* candidate){
                int cost=0;
                for(int k=16;k<32;++k)if(candidate[k]=='x' && k%4!=0){
                    const long pos=long(bar*4)+k;
                    cost+=2*int(pianoHits.count(pos))+int(bassHits.count(pos));
                }
                return cost;
            };
            for(const auto* candidate:cells)
                if(clashes(candidate)<clashes(reply))reply=candidate;
        }
        for(int step=0;step<32;++step){if((step<16?cell:reply)[step]!='x')continue;const double at=bar+step*.25;if(at>=beats-1./32.)break;
        const std::vector<Note>* chord=nullptr;const std::vector<Note>* next=nullptr;for(const auto& g:chords){if(g.front().start<=at+1e-6)chord=&g;else{next=&g;break;}}
        if(!chord){continue;}const double end=chord->front().start+chord->front().length;if(at-end>1.)continue;   // the engine rests here: so does the montuno
        // an offbeat an 8th or less before the next chord anticipates it, as a montuno does
        if(next&&step%2==1&&next->front().start-at<=.5+1e-6)chord=next;
        // full chord on the accents (each beat's one), broken on the others: the top note with the voice under it,
        // then the top with its lower octave, in turn
        std::vector<Note> voices(chord->begin(),chord->end());std::stable_sort(voices.begin(),voices.end(),[](const Note& x,const Note& y){return x.pitch<y.pitch;});
        std::vector<Note> play;
        if(step%4==0||voices.size()<3)play=voices;
        else{const Note& top=voices.back();play.push_back(top);
            if((step/2)%2==0)play.push_back(voices[voices.size()-2]);
            else{Note low=top;low.pitch=top.pitch-12;if(low.pitch>=voices.front().pitch)play.push_back(low);else play.push_back(voices[voices.size()-2]);}}
        for(const auto& n:play){Note m=n;m.start=std::min(beats-1./32.,at+(step%2?swing:0.));m.length=std::min(.22,beats-m.start);m.velocity=std::clamp(n.velocity+(step%4==0?6:step%2?-8:0),1,127);out.push_back(m);}}
    }
    if(out.size()>=3){c.notes=out;tidyNotes(c,beats);}
}
// Keep the recognisable head of the call. When the player has written
// a different ending, let it survive the third-bar recall. Split only at
// chord attacks, never in the middle of a rolled voicing.
static double pianoHandoff(Genre genre,unsigned seed,int phrase){
    const bool early=(mix(seed+unsigned(phrase/4)*977U)&1u)!=0;
    switch(genre){
        case Genre::jackinHouse: return early?1.:2.;
        case Genre::pianoJack: return early?1.5:2.5;
        case Genre::ukGarage: return early?1.25:2.25;
        case Genre::afroHouse: return early?1.5:3.;
        case Genre::latinHouse: return early?2.:3.;
        case Genre::pianoHouse: return early?2.:2.5;
        case Genre::ninetiesHouse: return early?2.5:3.;
        case Genre::danceStabs: return early?1.:1.5;
        default: return 4.;
    }
}
static void pianoMotif(Clip& c,const Project& p,double length,bool develop){
    if(isElectronicGenre(p.settings.genre)||c.notes.size()<8)return;
    {   // decisions read the written grid (1/32), so a feel that moves a chord a few ms never changes them
        const int bars=(int)std::floor(length/4+1e-9);auto q=[](double x){return std::round(x*8)/8;};
        auto groups=[&](int bar){std::vector<std::vector<Note>> g;for(const auto& n:c.notes){if(q(n.start)<bar*4-1e-9||q(n.start)>=bar*4+4-1e-9)continue;if(g.empty()||std::lround(n.start*4)!=std::lround(g.back().front().start*4))g.push_back({});g.back().push_back(n);}return g;};   // one group per attack on the 16th grid: an arpeggiated chord (ms apart, even across a 32nd) is one attack, not two
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
        bool changed=false;
        for(int phrase=0;phrase+2<bars;phrase+=4){const int from=phrase,to=phrase+2;const auto src=groups(from),dst=groups(to);
            if(src.size()<2||dst.size()<2||dst.size()*2<src.size()||src.size()*2<dst.size())continue;
            if(q(dst.front().front().start)-to*4>1.+1e-9||q(dst.back().front().start)-to*4<2.-1e-9)continue;   // a bar with a gap keeps its own notes
            double srcV=0,dstV=0;int sn=0,dn=0;for(const auto& g:src)for(const auto& n:g){srcV+=n.velocity;++sn;}for(const auto& g:dst)for(const auto& n:g){dstV+=n.velocity;++dn;}const double scale=(dstV/dn)/std::max(1.,srcV/sn);
            std::vector<Note> made;double lastAt=-1;
            for(const auto& g:src){const double rel=g.front().start-from*4,at=to*4+rel;if(std::abs(std::round(at*4)/4-lastAt)<1e-9)continue;lastAt=std::round(at*4)/4;   // the chord is copied once per attack (twice, it struck its notes again 29 ms later)
                const std::vector<Note>* chord=&dst.front();for(const auto& d:dst)if(q(d.front().start)<=q(at)+1e-6)chord=&d;   // the chord this bar holds at that moment
                double len=0;for(const auto& n:g)len=std::max(len,n.length);len=std::min(len,to*4+4-at-1./64.);if(len<1./32.)continue;
                const int vel=(int)std::lround(g.front().velocity*scale);
                for(const auto& n:*chord){Note m=n;m.start=at;m.length=len;m.velocity=std::clamp(vel+(n.velocity-chord->front().velocity),1,127);made.push_back(m);}}
            const auto genre=static_cast<Genre>(p.settings.genre);
            const double split=develop?pianoHandoff(genre,c.seed,phrase):4.;
            if(split<4.){
                const double boundary=to*4.+split;
                const auto tail=std::find_if(dst.begin(),dst.end(),[&](const auto& group){
                    return q(group.front().start)>=boundary;
                });
                if(tail!=dst.end()&&!made.empty()&&q(made.front().start)<boundary){
                    made.erase(std::remove_if(made.begin(),made.end(),[&](const Note& n){
                        return q(n.start)>=boundary;
                    }),made.end());
                    const double arrival=tail->front().start;
                    for(auto& n:made)n.length=std::min(n.length,std::max(.04,arrival-n.start-.03));
                    for(auto it=tail;it!=dst.end();++it){
                        // Quick chord pairs in Jackin' trade registers. Leave
                        // the anchor intact and release the lower hand on the reply.
                        const bool shortReply=(genre==Genre::jackinHouse||genre==Genre::pianoJack||
                                               genre==Genre::danceStabs)&&it!=dst.begin()&&
                            q(it->front().start)-q((it-1)->front().start)<=.5;
                        const int low=std::min_element(it->begin(),it->end(),[](const Note& a,const Note& b){
                            return a.pitch<b.pitch;
                        })->pitch;
                        for(auto n:*it){
                            if(shortReply&&it->size()>=3&&n.pitch==low)n.length=std::min(n.length,.12);
                            made.push_back(n);
                        }
                    }
                }
            }
            if(made.empty())continue;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return q(n.start)>=to*4-1e-9&&q(n.start)<to*4+4-1e-9;}),c.notes.end());
            c.notes.insert(c.notes.end(),made.begin(),made.end());changed=true;}
        if(changed)tidyNotes(c,length);}
}
// The lead listens: where the piano strikes it steps back a little, in the piano's gaps it speaks up.
// A SINGABLE LINE: the lead moved by repeated notes and jumps between chord tones more than by step (35% steps, 27%
// repeats). On the weak 8ths and 16ths inside a phrase, a repeated note becomes the scale's neighbour on the way to the
// next note, and a leap of a fourth or more becomes a step in its direction; the notes on the beat (the chord tones the
// motif and the hook rest on) stay. Verses and drops; generated, unlocked lead takes.
static void leadContour(Project& p,const std::function<bool(int,int)>& fresh,bool stepsOnly=false){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;   // (Techno and Electro: hypnotic repeats are the idiom)
    auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.instrument=="sample")return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.size()<4||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        const auto h=activeHarmony(p,si);const auto& scale=sgk::scaleIntervals(h.scale);auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(scale.begin(),scale.end(),pc)!=scale.end();};
        auto neighbour=[&](int from,int dir){for(int d=1;d<=2;++d){const int q=from+dir*d;if(inScale(q))return q;}return from;};
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});bool changed=false;
        for(size_t i=1;i+1<c.notes.size();++i){auto& n=c.notes[i];const auto& prev=c.notes[i-1];const auto& next=c.notes[i+1];
            auto g=[](const Note& x){return std::round(x.start*4)/4.;};   /* on the 16th grid: NEW FEEL timing never decides the line */
            if(g(n)-g(prev)>1.01||g(next)-g(n)>1.01)continue;const double in=std::fmod(at+g(n)+1e-3,1.);if(in<.1||in>.9)continue;   // the beat stays
            // Preserve authored attacks in the hook and phrase head on both passes.
            const double pos=at+g(n)-p.sectionStart(si);
            if(t.engine.pattern<0 && pos>=0 && inScale(n.pitch) &&
               (type==Section::drop || std::fmod(pos,4.*identity(p).span(si))<2.))continue;
            const int d=n.pitch-prev.pitch;int q=n.pitch;
            if(d==0){int dir=next.pitch>prev.pitch?1:next.pitch<prev.pitch?-1:(i%2?1:-1);q=neighbour(prev.pitch,dir);}
            else if(std::abs(d)>=5)q=neighbour(prev.pitch,d>0?1:-1);
            else if(std::abs(d)>=3&&(n.pitch-prev.pitch)*(next.pitch-n.pitch)<=0){   /* a third out and back: a sung line steps instead */
                const int span=next.pitch-prev.pitch;q=neighbour(prev.pitch,span>0?1:span<0?-1:(d>0?1:-1));}
            if(q!=n.pitch&&q>=55&&q<=91){n.pitch=q;changed=true;}}
        // Connect the two neighbours via the active chord. Keep the
        // Afro handoff, Neo Soul pickups and Chill legato answers distinct.
        const auto genre=Genre(p.settings.genre);
        if(!stepsOnly && (genre==Genre::afroHouse || genre==Genre::neoSoul || genre==Genre::chill)
           && type==Section::drop && !p.settings.vocalsPresent
           && !p.settings.guitarLead && t.engine.pattern<0){
            for(size_t i=1;i+1<c.notes.size();++i){
                auto& n=c.notes[i];
                const auto& next=c.notes[i+1];
                const auto& prev=c.notes[i-1];
                const double phase=std::fmod(next.start+.08,32.);
                if(genre==Genre::afroHouse && (next.start<32 || phase<16 || phase>=18))continue;
                if(genre==Genre::neoSoul && (n.length>=1. || std::abs(n.start-std::round(n.start))<.1))continue;
                if(genre==Genre::chill && (n.start+n.length+.25<next.start || phase<4.))continue;
                if(next.start-n.start>2.05
                   || n.start-prev.start>2.05 || std::abs(next.pitch-n.pitch)<=9)continue;
                const auto chord=chordAtBeat(h,at+n.start+.01);
                int cost=std::abs(next.pitch-n.pitch)+std::abs(n.pitch-prev.pitch);
                for(int q=std::max(60,t.engine.rangeLow);q<=std::min(86,t.engine.rangeHigh);++q){
                    const int iv=(q-chord.rootPc+12)%12;
                    if(iv!=0 && iv!=chord.third && iv!=chord.fifth && iv!=chord.seventh)continue;
                    const int left=std::abs(q-prev.pitch),right=std::abs(next.pitch-q);
                    if(!left || !right || left>7 || right>7 || left+right>=cost)continue;
                    cost=left+right;
                    n.pitch=q;
                    changed=true;
                }
            }
        }
        if(changed)tidyNotes(c,p.clipLength(leadTrack,(int)ci));}
}
static void leadAnswer(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||p.tracks[(size_t)leadTrack].locked||isElectronicGenre(p.settings.genre))return;
    std::vector<std::pair<double,double>> piano;for(size_t ci=0;ci<p.tracks[0].clips.size();++ci){const double at=p.clipStart(0,(int)ci);for(const auto& n:p.tracks[0].clips[ci].notes)piano.push_back({at+n.start,at+n.start+n.length});}
    auto& t=p.tracks[(size_t)leadTrack];
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!fresh(leadTrack,(int)ci))continue;
        // Dance Stabs: the line stays within two octaves of its own centre
        if(p.settings.genre==(int)Genre::danceStabs&&c.notes.size()>2){std::vector<int> ps;for(const auto& n:c.notes)ps.push_back(n.pitch);std::nth_element(ps.begin(),ps.begin()+(long)ps.size()/2,ps.end());const int mid=ps[ps.size()/2];for(auto& n:c.notes){while(n.pitch>mid+12)n.pitch-=12;while(n.pitch<mid-12)n.pitch+=12;}}}
    if(piano.empty()||p.tracks[0].mute)return;std::stable_sort(piano.begin(),piano.end());
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!fresh(leadTrack,(int)ci))continue;const double at=p.clipStart(leadTrack,(int)ci);
        for(auto& n:c.notes){const double x=at+n.start;bool hit=false,sounding=false;
            auto it=std::lower_bound(piano.begin(),piano.end(),std::make_pair(x-4.,0.));
            for(;it!=piano.end()&&it->first<=x+1./16.;++it){if(std::abs(it->first-x)<1./16.)hit=true;if(it->first<=x&&it->second>x)sounding=true;}
            if(hit)n.velocity=std::clamp((int)std::lround(n.velocity*.9),1,127);else if(!sounding)n.velocity=std::clamp((int)std::lround(n.velocity*1.06),1,127);}}
}
// Intros and outros keep the colour for later: piano, strings and guitar play triads and sevenths
// there, the added 9ths, 11ths and 13ths arrive with the body of the song.
static void sectionTension(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre))return;
    for(int ti:{0,2,3}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);
            const int si=std::max(0,p.sectionAtBeat(at));if(si>=(int)p.sections.size())continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::intro&&type!=Section::outro)continue;
            const auto h=activeHarmony(p,si);
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
            std::vector<Note> out;
            for(size_t i=0;i<c.notes.size();){size_t j=i;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<1./24.)++j;
                const auto ch=chordAtBeat(h,at+c.notes[i].start);std::vector<Note> core,colour;
                for(size_t k=i;k<j;++k){const int iv=((c.notes[k].pitch-ch.rootPc)%12+12)%12;(iv==0||iv==ch.third||iv==ch.fifth||iv==ch.seventh?core:colour).push_back(c.notes[k]);}
                if(core.size()>=3||(core.size()>=2&&j-i>=4)){out.insert(out.end(),core.begin(),core.end());}else{for(size_t k=i;k<j;++k)out.push_back(c.notes[k]);}
                i=j;}
            c.notes=out;}}
}
// The piano never holds a note a minor ninth over a long bass note (the muddiest rub there is):
// in a chord of four or more that note is left out.
static void pianoClearsBass(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.tracks.size()<2||p.tracks[0].locked||p.tracks[1].mute||isElectronicGenre(p.settings.genre))return;
    // decided on the written grid (onsets to the nearest 32nd): the played push of the bass or the chord never adds or removes a voice
    const auto grid=[](double beat){return std::round(beat*8.)/8.;};
    struct Held{double from,to;int pitch;};std::vector<Held> bass;for(size_t ci=0;ci<p.tracks[1].clips.size();++ci){const double at=p.clipStart(1,(int)ci);for(const auto& n:p.tracks[1].clips[ci].notes)if(n.length>.45){const double on=at+grid(n.start);bass.push_back({on,on+.5,n.pitch});}}   // its first half beat: a later anticipation can shorten the rest, the decision must not depend on it
    if(bass.empty())return;std::stable_sort(bass.begin(),bass.end(),[](const Held& a,const Held& b){return a.from<b.from;});double longest=0;for(const auto& b:bass)longest=std::max(longest,b.to-b.from);auto& t=p.tracks[0];
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!fresh(0,(int)ci))continue;const double at=p.clipStart(0,(int)ci);
        auto rubs=[&](const Note& n){const double from=at+grid(n.start),to=from+std::max(.125,grid(n.length));   // only the bass notes that can overlap it
            for(auto it=std::lower_bound(bass.begin(),bass.end(),from-longest,[](const Held& h,double x){return h.from<x;});it!=bass.end()&&it->from<to;++it){const auto& b=*it;if(b.to<=from)continue;if(std::min(b.to,to)-std::max(b.from,from)<.25)continue;if(n.pitch>b.pitch&&(n.pitch-b.pitch)%12==1)return true;}return false;};
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
        auto together=[&](size_t i){size_t a=i,b=i;while(a>0&&c.notes[i].start-c.notes[a-1].start<1./24.)--a;while(b+1<c.notes.size()&&c.notes[b+1].start-c.notes[i].start<1./24.)++b;return (int)(b-a+1);};
        std::vector<Note> out;for(size_t i=0;i<c.notes.size();++i)if(!(rubs(c.notes[i])&&together(i)>=4))out.push_back(c.notes[i]);c.notes=out;}
}
// VOCALS PRESENT: the band leaves room for a lead singer, from the one project setting every
// generation path reads. Verses (main): the lead and a solo guitar answer in the second half of
// each four-bar phrase (the singer takes the first), the piano, guitar and strings stay below the
// voice's presence range (a note from C6 up folds an octave down) and a little softer. Choruses
// (drops): the lead keeps its strong beats only, softer. Breaks: the lead rests where the singer
// would. Intros and outros stay as they are (DJ mixing); kick, bass and drums are never touched.
// Keep a played pair of bars when the guitar answers the keys in a
// returning drop. Leave a crowded opening to the original arrangement.
static int guitarEntry(const Project& p,const Clip& guitar,int si,double at){
    const auto& keys=p.tracks[0];
    const auto& bass=p.tracks[1];
    if(p.settings.vocalsPresent || p.tracks[3].freeTimeline || guitar.audioOffset>=0 ||
       keys.freeTimeline || keys.mute || si>=int(keys.clips.size()) ||
       keys.clips[si].loopLength>0 || keys.clips[si].audioOffset>=0 ||
       std::abs(at-p.sectionStart(si))>.001 || std::abs(at-p.clipStart(0,si))>.001)return -1;
    auto attacks=[](const Clip& clip){
        std::set<int> hits;
        for(const auto& n:clip.notes)if(n.start<32.)hits.insert(int(std::lround(n.start*4)));
        return hits;
    };
    const auto chords=attacks(keys.clips[si]),strums=attacks(guitar);
    std::set<int> low;
    if(!bass.mute && !bass.freeTimeline && si<int(bass.clips.size()) &&
       bass.clips[si].loopLength<=0 && bass.clips[si].audioOffset<0 &&
       std::abs(at-p.clipStart(1,si))<.001)low=attacks(bass.clips[si]);
    const auto genre=Genre(p.settings.genre);
    const bool jack=genre==Genre::jackinHouse || genre==Genre::pianoJack;
    int best=0,entry=-1;
    for(int start:{32,64,96}){
        int score=0,answers=0;
        for(int step:strums){
            if(step<start || step>=start+32)continue;
            if(chords.count(step)){--score;continue;}
            const bool afterKeys=chords.count(step-2) || chords.count(step-1);
            const bool afterBass=low.count(step-2) || low.count(step-1);
            if(low.count(step) && !jack)continue;
            if(!(afterKeys || (isAfroLatinGenre(p.settings.genre) && afterBass)))continue;
            ++answers;
            score+=jack && step%4 ? 2 : 1;
        }
        if(answers>=2 && score>best){best=score;entry=start;}
    }
    return entry;
}

// Let layers trade places when a section returns, keeping the opening hook.
static void repeatVariations(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre))return;
    std::vector<int> occurrence(p.sections.size(),0);int lastDrop=-1,drops=0;
    {std::array<int,6> seen{};for(size_t si=0;si<p.sections.size();++si){occurrence[si]=seen[(size_t)p.sections[si].type]++;if(p.sections[si].type==Section::drop){lastDrop=(int)si;++drops;}}}
    auto sectionOf=[&](int ti,int ci){const int si=p.sectionAtBeat(p.clipStart(ti,ci)+.01);return si>=0&&si<(int)p.sections.size()&&(p.sections[(size_t)si].type==Section::main||p.sections[(size_t)si].type==Section::drop)?si:-1;};
    for(int ti:{0,2,3,leadTrack}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!fresh(ti,(int)ci))continue;
            const int si=sectionOf(ti,(int)ci);if(si<0)continue;const int k=occurrence[(size_t)si];const bool finalDrop=drops>1&&si==lastDrop;if(k==0&&!finalDrop)continue;
            const double at=p.clipStart(ti,(int)ci),from=p.sectionStart(si),length=p.clipLength(ti,(int)ci);
            if(ti==leadTrack&&grammar(p.settings.genre).finalLift>0&&(identity(p).soloist(si)==leadTrack||identity(p).at(si).lift>0)){int top=0;for(const auto& n:c.notes)top=std::max(top,n.pitch);if(top+12<=88)for(auto& n:c.notes)n.pitch+=12;}
            if(ti==0&&identity(p).soloist(si)==0){auto clear=[&](double s,double e){return std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.start<e-1e-6&&o.start+o.length>s+1e-6;});};   // only into an eighth the piano leaves silent
                std::vector<size_t> push;for(size_t i=0;i<c.notes.size();++i){const auto& n=c.notes[i];const double rel=at+n.start-from;const int bar=(int)std::floor(rel/4+1e-9);if(bar%2==1&&std::abs(rel-bar*4)<1./32.&&n.start>=.5&&clear(n.start-.5,n.start))push.push_back(i);}
                for(size_t i:push){c.notes[i].start-=.5;c.notes[i].length+=.5;}}
            // (not in the last drop: the song's summit does not start with a player less than the first one had)
            const bool layerOut=p.sections[(size_t)si].bars>=16&&!(ti==3&&finalDrop)&&((ti==3&&k%2==1&&!p.settings.guitarLead)||(ti==2&&k>=2&&k%2==0));
            if(layerOut){
                const int entry=ti==3 && p.sections[si].type==Section::drop ? guitarEntry(p,c,si,at) : -1;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){
                    const double rel=at+n.start-from;
                    return rel<32.-1./32. && (entry<0 || rel<entry*.25-1./32. || rel>=(entry+32)*.25-1./32.);
                }),c.notes.end());
            }
            tidyNotes(c,length);}}
}
// The singer's bars are the musician's setting (bars 1-2 or 3-4 of four, alternate four-bar phrases, or a drawn map);
// the song plan follows them: with VOCALS PRESENT every verse is planned in four-bar phrases.
// Or phrases of different lengths, as a lyric has them (vocalPhrase 4): eight bars at a time, one to three bars sung, a breath of one to
// three after them, the last bar always free. Sung styles tell long lines, the deep ones leave air, the chopped and machine styles
// speak in short calls. The two halves of a verse differ, the second verse is not sung over the first one's plan, a chorus is always
// itself. From the seed, the style and the form: every part, and a part regenerated alone, hears the same singer.
static bool variedBar(const Project& p,int songBar){
    const int si=songBar<0?-1:p.sectionAtBeat(songBar*4.+.01);if(si<0||si>=(int)p.sections.size())return false;
    const int bar=songBar-(int)std::lround(p.sectionStart(si)/4.);if(bar<0||bar>=p.sections[(size_t)si].bars)return false;const auto type=p.sections[(size_t)si].type;
    static constexpr const char* told[]{"11101100","11001110","11011010","11101010","10111010"},*airy[]{"11001000","11100100","10011000","11000110","10001100"},*called[]{"11001010","10110100","10101100","11010010","10010110"};
    static constexpr const char* tellChorus[]{"11001100","11101100","11001110","10111000"},*airChorus[]{"11000000","11001000","10001000","11000100"},*callChorus[]{"10001000","11001000","10101000","11000100"};
    const auto g=(Genre)normaliseGenre(p.settings.genre);const auto seed=identity(p).seed;
    const int way=isElectronicGenre(p.settings.genre)||g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::ukGarage||g==Genre::danceStabs?2:g==Genre::deepHouse||g==Genre::chill||isAfroLatinGenre(p.settings.genre)?1:0;
    if(type==Section::buildup)return bar%4<1;   // the lift: a word every four bars
    if(type==Section::drop){const char* const* plan=way==0?tellChorus:way==1?airChorus:callChorus;return plan[(mix(seed^0x1c69b3f7U)+unsigned(bar/8%2))%4][bar%8]=='1';}
    const char* const* plan=way==0?told:way==1?airy:called;
    return plan[(mix(seed^0x70e46e1dU)+unsigned(type==Section::breakdown?4:identity(p).at(si).occurrence*2)+unsigned(bar/8%2))%5][bar%8]=='1';
}
static bool sungBar(const Project& p,int sectionBar,int songBar){
    const auto& s=p.settings;
    if(s.vocalPhrase==4)return variedBar(p,songBar);
    if(s.vocalPhrase==3)return songBar>=0&&songBar<(int)s.vocalBars.size()&&s.vocalBars[songBar];
    if(s.vocalPhrase==1)return sectionBar%4>=2;
    if(s.vocalPhrase==2)return sectionBar%8<4;
    return sectionBar%4<2;
}
// how present the voice is in a sung bar: inside a phrase, at its opening, at its close
static double voiceWeight(const Project& p,int si,int bar){const int origin=(int)std::lround(p.sectionStart(si)/4.);const auto sings=[&](int b){return b>=0&&b<p.sections[(size_t)si].bars&&sungBar(p,b,origin+b);};
    return !sings(bar)?0.:!sings(bar+1)?.6:!sings(bar-1)?.85:1.;}
bool singerSings(const Project& p,int songBar){const int si=songBar<0?-1:p.sectionAtBeat(songBar*4.+.01);return si>=0&&si<(int)p.sections.size()&&sungBar(p,songBar-(int)std::lround(p.sectionStart(si)/4.),songBar);}
// VOCALS PRESENT, a priori: in a verse the lead is written as the singer's answer, inside the windows the singer leaves
// (the second half of each free bar), instead of being written through and cut. Each window gets the head of its
// phrase's own line (the grammar's answer length), its rhythm fitted into the window, its contour kept, its strong
// notes on the chord and its last note on a chord tone held to the window's end; a second window in the same phrase
// answers a scale step lower. A window that already holds an answer ending on the chord keeps it.
static void singerAnswers(Project& p,const std::function<bool(int,int)>& fresh){
    if(!p.settings.vocalsPresent)return;
    const auto plan=identity(p);const int answerNotes=grammar(p.settings.genre).answerNotes;
    for(int ti:{leadTrack,3}){if(ti>=(int)p.tracks.size())continue;if(ti==3&&!p.settings.guitarLead)continue;auto& t=p.tracks[(size_t)ti];
        if(t.locked||t.freeTimeline||t.instrument=="sample"||(ti==leadTrack&&t.engine.pattern>=0))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<2||!fresh(ti,(int)ci))continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
            const int span=plan.span(si),bars=p.sections[(size_t)si].bars;const double from=p.sectionStart(si);
            const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);
            auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
            auto nearest=[&](int q,double beat,bool chord){const auto ch=chordAtBeat(h,beat+.01);
                auto ok=[&](int x){if(!chord)return inScale(x);const int r=((x-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                for(int d:{0,-1,1,-2,2,-3,3,-4,4})if(ok(q+d))return q+d;return q;};
            std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});bool changed=false;
            for(int pb=0;pb<bars;pb+=span){
                std::vector<Note> phrase;for(const auto& n:c.notes){const double rel=at+n.start-from;if(rel>=pb*4.-1./32.&&rel<(pb+span)*4.-1./32.)phrase.push_back(n);}
                if(phrase.size()<2)continue;   // a rest stays a rest
                const size_t calls=std::min<size_t>((size_t)answerNotes,phrase.size());
                std::vector<int> vel;for(const auto& n:phrase)vel.push_back(n.velocity);std::nth_element(vel.begin(),vel.begin()+(long)vel.size()/2,vel.end());const int velocity=vel[vel.size()/2];
                int answer=0;
                for(int b=pb;b<std::min(pb+span,bars);++b){const int songBar=(int)std::floor((from+b*4.)/4+1e-9);if(sungBar(p,b,songBar))continue;
                    const double w0=from+b*4.+2.,w1=from+b*4.+4.-.04;
                    std::vector<size_t> inside;for(size_t j=0;j<c.notes.size();++j){const double a=at+c.notes[j].start;if(a>=w0-1./32.&&a<w1)inside.push_back(j);}
                    if(inside.size()>=2){const auto& tail=c.notes[inside.back()];if(nearest(tail.pitch,at+tail.start,true)==tail.pitch){++answer;continue;}}
                    // the answer: the call's rhythm squeezed into the window, its contour, a step lower the second time
                    std::vector<double> on;const double r0=phrase[0].start;double span1=phrase[calls-1].start-r0;const double squeeze=span1>1.5?1.5/span1:1.;
                    for(size_t i=0;i<calls;++i){double q=std::round((phrase[i].start-r0)*squeeze*4)/4;if(!on.empty()&&q<on.back()+.25)q=on.back()+.25;if(q>1.75)break;on.push_back(q);}
                    if(on.size()<2)continue;
                    std::vector<Note> notes;
                    for(size_t i=0;i<on.size();++i){Note n=phrase[i];const double beat=w0+on[i];int q=phrase[i].pitch;
                        if(answer%2==1){int d=q-1;while(!inScale(d)&&d>q-3)--d;q=d;}
                        const bool last=i+1==on.size(),strong=std::abs(beat-std::round(beat))<1e-6;
                        q=nearest(q,beat,strong||last);n.start=beat-at;n.pitch=std::clamp(q,0,127);n.velocity=velocity;
                        n.length=last?std::min(1.5,w1-beat):on[i+1]-on[i]-1./64.;notes.push_back(n);}
                    std::vector<Note> kept;for(auto n:c.notes){const double a=at+n.start;if(a>=w0-1./32.&&a<w1)continue;if(a<w0&&a+n.length>w0-1./64.){n.length=w0-1./64.-a;if(n.length<.05)continue;}kept.push_back(n);}
                    kept.insert(kept.end(),notes.begin(),notes.end());c.notes=std::move(kept);
                    std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});changed=true;++answer;}}
            if(changed)tidyNotes(c,len);}}
}
// THE BAND'S HOOK UNDER A SINGER: in the drops the head of the hook falls where the voice sings, and cutting it left one stray note a bar.
// The hook moves into the bars the singer leaves free: its call in the first window, its answer in the next, and so on, its rhythm and its
// outline kept, its notes on the chord that is there. Before the voice's space is cut, from the clip and the harmony alone.
static void singerHook(Project& p,const std::function<bool(int,int)>& fresh){
    if(!p.settings.vocalsPresent)return;
    for(int ti:{leadTrack,3}){if(ti>=(int)p.tracks.size()||(ti==3&&!p.settings.guitarLead))continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample"||(ti==leadTrack&&t.engine.pattern>=0))continue;
        for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const int si=(int)ci,bars=p.sections[ci].bars;if(p.sections[ci].type!=Section::drop||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.size()<4||!fresh(ti,si))continue;
            const double at=p.sectionStart(si);const int origin=(int)std::lround(at/4);const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);
            const auto free=[&](int b){return b<bars&&!sungBar(p,b,origin+b);};
            const auto fit=[&](int q,double beat,bool chord){const auto ch=chordAtBeat(h,at+beat+.01);
                const auto ok=[&](int x){const int rel=((x-ch.rootPc)%12+12)%12;if(rel==0||rel==ch.third%12||rel==ch.fifth%12||(ch.seventh>0&&rel==ch.seventh%12))return true;return !chord&&std::find(iv.begin(),iv.end(),((x-h.key)%12+12)%12)!=iv.end();};
                for(int d:{0,-1,1,-2,2,-3,3,-4,4})if(ok(q+d))return q+d;return q;};
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
            std::array<std::vector<Note>,2> cells;for(const auto& n:c.notes){if(n.articulationKey)continue;const long k=gridStep(n.start);if(k>=0&&k<64&&!((k%32)>=30))cells[(size_t)(k/32)].push_back(n);}   // the call (bars one and two), the answer
            for(auto& n:cells[1])n.start-=8.;
            if(cells[0].size()<3){if(cells[1].size()<3)continue;cells[0]=cells[1];}if(cells[1].size()<3)cells[1]=cells[0];
            std::vector<Note> kept,written;std::vector<char> window((size_t)bars,0);int turn=0;
            for(int b=0;b<bars;){if(!free(b)){++b;continue;}int run=1;while(run<2&&free(b+run))++run;
                std::vector<Note> phrase;for(const auto& n:cells[(size_t)(turn%2)])if(gridStep(n.start)<run*16L-1)phrase.push_back(n);
                if(phrase.size()>=2){for(int k=0;k<run;++k)window[(size_t)(b+k)]=1;
                    for(size_t i=0;i<phrase.size();++i){auto n=phrase[i];n.start+=b*4.;const long k=gridStep(n.start);n.pitch=std::clamp(fit(n.pitch,k/4.,k%4==0||i+1==phrase.size()),0,127);n.length=std::min(n.length,(b+run)*4.-.04-n.start);if(n.length>=.05)written.push_back(n);}}
                b+=run;++turn;}
            if(written.empty())continue;
            for(auto n:c.notes){const int b=(int)(gridStep(n.start)/16);if(b>=0&&b<bars&&window[(size_t)b])continue;kept.push_back(n);}
            kept.insert(kept.end(),written.begin(),written.end());c.notes=std::move(kept);tidyNotes(c,p.clipLength(ti,si));}}
}
static void vocalSpace(Project& p,const std::function<bool(int,int)>& fresh){
    if(!p.settings.vocalsPresent)return;
    const bool soloGuitar=p.settings.guitarLead;
    for(int ti:{0,2,3,leadTrack}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& t=p.tracks[(size_t)ti];const bool melody=ti==leadTrack||(ti==3&&soloGuitar);
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!fresh(ti,(int)ci))continue;
            const double at=p.clipStart(ti,(int)ci);const int si=std::max(0,p.sectionAtBeat(at+.01));if(si>=(int)p.sections.size())continue;const auto type=p.sections[(size_t)si].type;
            if(type==Section::intro||type==Section::outro)continue;
            const double from=p.sectionStart(si);std::vector<Note> out;
            for(auto n:c.notes){const double rel=at+n.start-from;const int bar=(int)std::floor(rel/4+1e-9);
                const int songBar=(int)std::floor((at+n.start)/4+1e-9);
                const bool singer=sungBar(p,bar,songBar);
                if(melody){
                    if(singer)continue;
                    const double boundary=4.*(songBar+1)-at;
                    if(sungBar(p,bar+1,songBar+1)&&n.start+n.length>boundary-.04){
                        n.length=boundary-.04-n.start;
                        if(n.length<.05)continue;
                    }
                    if(type==Section::main&&std::fmod(rel,4.)<2.-1./32.)continue;   // and answers: the first half of a free bar is the singer's breath and pickup

                    if(type==Section::drop)n.velocity=std::max(1,(int)std::lround(n.velocity*.88));   // where the singer rests the hook keeps its syncopations: without them a riff was one note a bar
                    if(ti!=leadTrack&&(type==Section::main||type==Section::drop))while(n.pitch>=84)n.pitch-=12;   // a solo guitar answers under the voice's range too
                }else if(type==Section::main||type==Section::drop){
                    if(n.pitch>=84){
                        // Out of the voice's 2-5 kHz presence band by re-voicing: the top note folds into the chord an
                        // octave down unless that lands on (or a semitone from) a note already sounding there; then the
                        // chord drops it, as long as something else still sounds with it.
                        int low=n.pitch-12;while(low>=84)low-=12;bool clash=false,others=false;   // as many octaves as it takes (a curated octave lane reaches C7)
                        for(const auto& o:c.notes){if((o.pitch==n.pitch&&o.start==n.start)||o.start>=n.start+n.length||n.start>=o.start+o.length)continue;others=true;if(std::abs(o.pitch-low)<=1)clash=true;}
                        if(!clash||!others)n.pitch=low;else continue;   // alone, it still folds (a lone note from C6 up stayed in the voice's range)
                    }
                    // Under the singer the comping steps back: in a sung bar of a verse the keys and the rhythm guitar keep
                    // their attacks on the beats and the 8ths and leave the 16ths in between to the voice (VOCALS PRESENT
                    // changed little: the comping went on in full under the singer)
                    if(type==Section::main&&singer&&(ti==0||ti==3)&&n.length<.5&&std::abs(rel*2-std::round(rel*2))>.06)continue;
                    // and moves under the voice: while the singer sings (a verse's sung bars, a whole chorus) the comping
                    // notes in the voice's own register (from F4 in a verse, C5 in a chorus) fold an octave down into
                    // the chord when that does not land on or a semitone from a note already sounding there (the
                    // comping kept 20-30 notes a bar in the singer's range: the voice had no room)
                    {const int roof=type==Section::main&&singer?65:type==Section::drop?72:128;
                     if(n.pitch>=roof&&n.pitch-12>=48){const int low=n.pitch-12;bool clash=false;
                        for(const auto& o:c.notes){if((o.pitch==n.pitch&&o.start==n.start)||o.start>=n.start+n.length||n.start>=o.start+o.length)continue;if(std::abs(o.pitch-low)<=1)clash=true;}
                        if(!clash)n.pitch=low;}}
                    if(type==Section::main)n.velocity=std::max(1,(int)std::lround(n.velocity*(singer&&ti==0?.82:.9)));
                }
                out.push_back(n);}
            if(out.size()<2&&!melody)continue;
            c.notes=std::move(out);tidyNotes(c,p.clipLength(ti,(int)ci));}}
}
// Added band parts, written from the band the arranger just generated.
// SUB BASS: the root of the chord under the bass, one octave band (D1-C#2, 37-69 Hz), held while
// the bass plays and restruck only where the bass moves to another root, so the low end has one
// controlled fundamental instead of a doubled line; mono and low-passed in the engine. Silent in
// intros, outros and breaks, and on the beat before a drop's stop.
// COUNTER MELODY: short answers (two to four notes) in the gaps the lead leaves, on chord tones a
// fifth below the lead's register, stepping down to a resting tone; never sounding with a lead note,
// never a semitone from a held piano note. With VOCALS PRESENT it answers only where the singer rests.
static void generateParts(Project& p,Scope scope,int track,int section,int lastClip=-1){
    for(int ti=trackCount;ti<(int)p.tracks.size();++ti){auto& t=p.tracks[(size_t)ti];if(t.part<=0||t.locked||((scope==Scope::track||scope==Scope::clip)&&ti!=track))continue;
        struct Span{double from,to;int pitch;};
        auto spans=[&](int src){std::vector<Span> out;if(src>=(int)p.tracks.size())return out;const auto& s=p.tracks[(size_t)src];if(s.mute)return out;for(size_t ci=0;ci<s.clips.size();++ci){const double at=p.clipStart(src,(int)ci);for(const auto& n:s.clips[ci].notes)out.push_back({at+n.start,at+n.start+n.length,n.pitch});}
            std::stable_sort(out.begin(),out.end(),[](const Span& a,const Span& b){return a.from<b.from;});return out;};
        const auto bass=spans(1),lead=spans(leadTrack),piano=spans(0),kick=spans(4);
        // phase with the kick: a sub attack within a 32nd of a kick hit starts exactly on it (the sub's oscillator restarts
        // at zero phase on every note), so the two fundamentals begin together instead of a few milliseconds apart
        auto onKick=[&](double beat){auto it=std::lower_bound(kick.begin(),kick.end(),beat-1./32.,[](const Span& s,double x){return s.from<x;});return it!=kick.end()&&std::abs(it->from-beat)<=1./32.?it->from:beat;};
        for(int ci=0;ci<(int)t.clips.size();++ci){auto& c=t.clips[(size_t)ci];
            if(c.locked||c.loopLength>0||(scope==Scope::clip&&(ci<section||ci>(lastClip<0?section:lastClip)))||(scope==Scope::section&&ci!=section))continue;   // a looped clip keeps its loop
            if(c.seed<=1)c.seed=mix(p.settings.seed+(std::uint32_t)ti*131U+(std::uint32_t)ci*977U);
            const double at=p.clipStart(ti,ci),length=p.clipLength(ti,ci);const int si=std::clamp(p.sectionAtBeat(at+.01),0,(int)p.sections.size()-1);const auto type=p.sections[(size_t)si].type;
            const auto harmony=activeHarmony(p,si);c.notes.clear();
            if(t.part==1){
                if(type==Section::intro||type==Section::outro||type==Section::breakdown)continue;
                const double stop=si+1<(int)p.sections.size()&&p.sections[(size_t)si+1].type==Section::drop?p.sectionStart(si+1)-std::max(1,p.sections[(size_t)si].dropGap):at+length;
                for(const auto& b:bass){if(b.to<=at||b.from>=std::min(at+length,stop))continue;const double from=std::max(onKick(b.from),at),to=std::min({b.to,at+length,stop});if(to-from<1./16.)continue;
                    const auto chord=chordAtBeat(harmony,std::round(from*4)/4);int pitch=26+((chord.rootPc-26)%12+12)%12;   // D1..C#2
                    if(!c.notes.empty()){auto& last=c.notes.back();if(last.pitch==pitch&&from-(at+last.start+last.length)<.5){last.length=to-at-last.start;continue;}}   // same root: hold, do not restrike
                    c.notes.push_back({from-at,to-from,pitch,100,0});}
            }else{
                const bool vocals=p.settings.vocalsPresent;const double sectionFrom=p.sectionStart(si);
                int centre=72;{double sum=0;int k=0;for(const auto& l:lead)if(l.from>=at&&l.from<at+length){sum+=l.pitch;++k;}if(k)centre=(int)std::lround(sum/k);}
                const int home=centre-7;std::uint32_t r=mix(c.seed^0x5c0ffee1U);auto dice=[&](){return nextDice(r);};
                const double density=std::clamp(takeFeel(t.engine.density,c.feel[0],p.settings.density),0.,1.);
                auto leadAt=[&](double a,double b){for(const auto& l:lead)if(l.from<b&&l.to>a)return true;return false;};
                auto occupied=[&](double a,double b){
                    if(leadAt(a,b))return true;
                    if(!vocals)return false;
                    for(int bar=int(std::floor(a/4));bar*4.<b-1e-9;++bar)
                        if(sungBar(p,bar-int(sectionFrom/4),bar))return true;
                    return false;
                };
                double longest=0;for(const auto& s:piano)longest=std::max(longest,s.to-s.from);
                auto rubs=[&](int pitch,double a,double b){for(auto it=std::lower_bound(piano.begin(),piano.end(),a-longest,[](const Span& s,double x){return s.from<x;});it!=piano.end()&&it->from<b;++it)if(it->to>a&&std::abs(it->pitch-pitch)%12==1)return true;return false;};
                for(double bar=0;bar+4<=length+1e-9;bar+=2){const double a=at+bar,b=a+8;   // one answer at most every two bars, inside a gap of the lead
                    if(type==Section::intro||type==Section::outro)break;
                    if(dice()>.35+.5*density)continue;
                    // Overlapping search windows may point at the same vocal rest.
                    const double earliest=vocals && !c.notes.empty()
                        ?std::max(a,at+c.notes.back().start+c.notes.back().length):a;
                    double gap=-1;
                    for(double s=vocals?std::ceil(earliest*2)*.5:a;s<std::min(b,at+length)-1.5;s+=.5)
                        if(!occupied(s,s+1.5)){gap=s;break;}
                    if(gap<0)continue;
                    const int notes=2+(int)(dice()*3);int pitch=home;
                    for(int k=0;k<notes;++k){const double s=gap+.5+k*.5;double len=k==notes-1?.9:.4;if(k==notes-1&&occupied(s,s+len))len=.4;if(s+len>at+length||occupied(s,s+len))break;
                        const auto chord=chordAtBeat(harmony,s);int best=pitch;int distance=99;
                        for(int q=pitch-4;q<=pitch+4;++q){const int iv=((q-chord.rootPc)%12+12)%12;if((iv==0||iv==chord.third||iv==chord.fifth||(k>0&&iv==chord.seventh))&&!rubs(q,s,s+len)&&std::abs(q-pitch)<distance&&(k==0||q<=pitch)){distance=std::abs(q-pitch);best=q;}}
                        if(distance==99)break;pitch=best;c.notes.push_back({s-at,len,pitch,k==0?92:80,0});pitch-=2;}
                }
            }
            tidyNotes(c,length);}}
}
int Project::addPartTrack(int kind){
    if(kind<1||kind>2)return -1;const int index=addMidiTrack();if(index<0)return index;auto& t=tracks[(size_t)index];
    t.part=kind;t.name=kind==1?"Sub bass":"Counter melody";t.freeTimeline=false;t.clips.assign(sections.size(),{});
    // the Sub Sine voice (a pure sine), ducked by every kick hit (sample-accurate sidechain on the kick's own notes)
    // so kick and sub never stack their low end; the engine's low-pass only trims what sits above it
    if(kind==1){t.sound=7;t.engine.tone=.3;t.gain=.5;t.engine.pump=.8;t.engine.pumpSource=1;t.engine.pumpRelease=.25;}
    else{t.sound=0;t.engine.tone=.45;t.gain=.38;t.engine.density=.5;}
    generateParts(*this,Scope::track,index,0);return index;
}
// The bass's strong beats belong to the chord: a note on beat 1 or 3 that is not its root, third, fifth or
// seventh (a 13th under the piano's seventh, a 9th under its root) moves to the nearest root, fifth or
// third; the passing notes on the weak 16ths stay.
// SLASH CHORDS: a chord whose third leads by step into the next root, where its own root would leap, plays its
// third in the bass (Cm - Fm/Ab - Bb/D - Eb: the bass walks), unless the previous root already sits on that note.
// At most half the chords of a cycle, those with a leading tone first; never the cycle's first chord. Most songs (seeded), in the verse, the
// drop and the break; not the electronic genres, Latin (the tumbao) or Afro (the vamp).
static std::array<bool,8> slashSlots(const Settings& h){
    std::array<bool,8> out{};const int n=std::clamp(h.chordCount,1,8);if(n<2)return out;
    std::array<int,8> root{},third{};for(int i=0;i<n;++i){const auto c=chordAtBeat(h,h.harmonyOrigin+i*h.chordSteps*.25+.01);root[(size_t)i]=c.rootPc;third[(size_t)i]=c.suspended||c.third<0?-1:(c.rootPc+c.third)%12;}
    auto dist=[](int a,int b){const int d=((a-b)%12+12)%12;return std::min(d,12-d);};
    std::vector<std::pair<int,int>> cand;
    for(int i=1;i<n;++i){const int t=third[(size_t)i],next=root[(size_t)((i+1)%n)],prev=root[(size_t)((i+n-1)%n)];if(t<0||t==prev||t==next)continue;
        const int dt=dist(t,next);if(dt<=2&&dist(root[(size_t)i],next)>2)cand.push_back({dt,i});}
    std::stable_sort(cand.begin(),cand.end());for(size_t k=0;k<cand.size()&&(int)k<n/2;++k)out[(size_t)cand[k].second]=true;
    return out;
}
static void slashBass(Project& p,const std::function<bool(int,int)>& inScope){
    const auto g=(Genre)p.settings.genre;if((int)p.tracks.size()<2||isElectronicGenre(p.settings.genre)||g==Genre::latinHouse||g==Genre::afroHouse)return;
    if(mix(p.settings.seed^0x2545f491U)%10>=7)return;   // three songs in ten keep the roots
    auto& t=p.tracks[1];if(t.locked||t.instrument=="sample"||t.engine.pattern==sgk::userPatternIndex())return;   // a bass line written by hand stays as written
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!inScope(1,(int)ci))continue;const double at=p.clipStart(1,(int)ci);bool moved=false;
        for(auto& n:c.notes){const double beat=at+n.start+.01;const int si=p.sectionAtBeat(beat);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
            if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;
            const auto h=activeHarmony(p,si);const auto slots=slashSlots(h);const int n8=std::clamp(h.chordCount,1,8);
            const int slot=(int)(std::max(0.,beat-h.harmonyOrigin)/(h.chordSteps*.25))%n8;if(!slots[(size_t)slot])continue;
            const auto ch=chordAtBeat(h,beat);if(((n.pitch-ch.rootPc)%12+12)%12!=0)continue;const int t3=(ch.rootPc+ch.third)%12;
            int best=n.pitch,d=99;for(int q=n.pitch-6;q<=n.pitch+6;++q)if(((q-t3)%12+12)%12==0&&q>=28&&q<=55&&std::abs(q-n.pitch)<d){d=std::abs(q-n.pitch);best=q;}
            if(best!=n.pitch){n.pitch=best;moved=true;}}
        if(moved)tidyNotes(c,p.clipLength(1,(int)ci));}
}
static void bassOnChordTones(Project& p,const std::function<bool(int,int)>& inScope){
    if((int)p.tracks.size()<2)return;auto& t=p.tracks[1];if(t.locked||t.instrument=="sample")return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!inScope(1,(int)ci))continue;const double at=p.clipStart(1,(int)ci);bool moved=false;
        for(auto& n:c.notes){const double beat=at+n.start;const double inBeat=std::fmod(beat,1.);if(!(inBeat<1./16.||inBeat>1-1./16.))continue;
            const bool strong=std::abs(std::fmod(std::round(beat),2.))<.5;   // beats 1 and 3
            const int si=p.sectionAtBeat(beat+.01);if(si<0)continue;const auto sh=activeHarmony(p,si);const auto ch=chordAtBeat(sh,beat+.01);const int iv=((n.pitch-ch.rootPc)%12+12)%12;
            if(p.sections[(size_t)si].type==Section::buildup&&p.sections[(size_t)si].bars>=4&&si+1<(int)p.sections.size()&&p.sections[(size_t)si+1].type==Section::drop&&((n.pitch-sh.key)%12+12)%12==7)continue;   // the Lift's dominant pedal
            if(iv==0||iv==ch.third||iv==ch.fifth||(ch.seventh>0&&iv==ch.seventh))continue;
            if(!strong&&(iv!=1&&iv!=11||n.length<.25))continue;   // beats 2 and 4: only a held note a semitone from the root
            int best=n.pitch,dist=99;for(int target:{0,ch.fifth,ch.third})for(int q=n.pitch-6;q<=n.pitch+6;++q)if(((q-ch.rootPc)%12+12)%12==target&&q>=24&&q<=62&&std::abs(q-n.pitch)+(target==0?0:1)<dist){dist=std::abs(q-n.pitch)+(target==0?0:1);best=q;}
            if(best!=n.pitch){n.pitch=best;moved=true;}}
        if(moved)tidyNotes(c,p.clipLength(1,(int)ci));}
}
// The last word on semitones between parts, after every other pass (the lead's answers included): the
// lead and the piano keep their notes; a strings note a minor second or ninth from a piano or lead note it
// sounds with for an 8th or more moves an octave (or goes, when the chord keeps two other notes); then the
// guitar against piano, strings and lead.
// The lead resolves instead: a lead note held a quarter beat or more a minor second or ninth from a piano note moves
// to the nearest chord tone within a whole tone that rubs with nothing (an appoggiatura that resolves). Run once the
// comp has given its room (compSpace, tradeAttacks): it reads the piano as it will sound, so regenerating the lead
// alone reads the same piano as the whole song did.
static bool themeBar(const Project& p,int si,int bar);
static void leadClearsPiano(Project& p,const std::function<bool(int,int)>& inScope){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;
    struct Span{double from,to;int pitch;};
    auto spans=[&](int ti){std::vector<Span> out;const auto& t=p.tracks[(size_t)ti];if(t.mute)return out;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)out.push_back({at+n.start,at+n.start+n.length,n.pitch});}return out;};
    // the lead resolves instead: a lead note held a quarter beat or more a minor second or ninth from a piano
    // note moves to the nearest chord tone within a whole tone that rubs with nothing (an appoggiatura that resolves)
    {auto piano=spans(0);
     // Read a previously pushed piano attack at its written position.
     for(auto& note:piano){
         double line=0;
         if(pushedOver(p,note.from,note.to,&line))note.from=line;
     }
     // on the 8th grid, each chord ringing to the comp's next attack (two beats at most): the comp's played timing and
     // gate never decide, so the lead regenerated alone meets the same piano as the whole song did
     // (the bars that state the theme are not read: themeThread fits them to the finished lead, not the other way round)
     {const auto themed=[&](double beat){const int si=p.sectionAtBeat(beat+.05);return si>=0&&themeBar(p,si,(int)std::floor((beat+.05-p.sectionStart(si))/4.));};
      for(auto& note:piano)note.from=std::round(note.from*8)/8.;piano.erase(std::remove_if(piano.begin(),piano.end(),[&](const Span& x){return themed(x.from);}),piano.end());
      std::vector<double> onsets;for(const auto& note:piano)onsets.push_back(note.from);
      for(int si=0;si<(int)p.sections.size();++si)for(int bar=0;bar<p.sections[(size_t)si].bars;++bar)if(themeBar(p,si,bar))onsets.push_back(p.sectionStart(si)+bar*4.);
      std::sort(onsets.begin(),onsets.end());
      for(auto& note:piano){const auto nx=std::upper_bound(onsets.begin(),onsets.end(),note.from+1e-6);note.to=std::min(note.from+2.,nx==onsets.end()?note.from+2.:*nx);}}
     std::stable_sort(piano.begin(),piano.end(),[](const Span& a,const Span& b){return a.from<b.from;});auto& t=p.tracks[(size_t)leadTrack];
     if(!t.locked&&!piano.empty())for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!inScope(leadTrack,(int)ci))continue;const double at=p.clipStart(leadTrack,(int)ci);bool moved=false;
        auto rubs=[&](int pitch,double from,double to){for(const auto& o:piano){if(o.from>=to)break;if(o.to<=from||std::min(o.to,to)-std::max(o.from,from)<.25)continue;const int d=std::abs(pitch-o.pitch);if(d%12==1&&d<25)return true;}return false;};
        for(auto& n:c.notes){const double from=std::round((at+n.start)*8)/8.,to=from+std::max(.25,std::round(n.length*4)/4.);if(n.length<.25||!rubs(n.pitch,from,to))continue;   /* on its grid place: NEW FEEL timing never changes the note */const int si=p.sectionAtBeat(from+.01);if(si<0)continue;const auto ch=chordAtBeat(activeHarmony(p,si),from+.01);
            // a move that would leave the bar on one key (three or more notes, all this pitch) is the last resort
            auto flattens=[&](int q){const int bar=(int)std::floor(n.start/4+1e-9);int count=0;for(const auto& o:c.notes){if((int)std::floor(o.start/4+1e-9)!=bar)continue;++count;if(&o!=&n&&o.pitch!=q)return false;}return count>=3;};
            // (nor onto the note just sung: two different notes stay two)
            auto folds=[&](int q){const auto k=&n-c.notes.data();return k>0&&n.start-c.notes[(size_t)k-1].start<1.5&&c.notes[(size_t)k-1].pitch==q;};
            for(int pass=0;pass<2;++pass){bool done=false;for(int d:{-1,1,-2,2}){const int q=n.pitch+d,iv=((q-ch.rootPc)%12+12)%12;if((iv==0||iv==ch.third||iv==ch.fifth||(ch.seventh>0&&iv==ch.seventh))&&q>=t.engine.rangeLow&&q<=t.engine.rangeHigh&&!rubs(q,from,to)&&(pass||(!flattens(q)&&!folds(q)))){n.pitch=q;moved=true;done=true;break;}}if(done)break;}}
        if(moved)tidyNotes(c,p.clipLength(leadTrack,(int)ci));}}
}
static void finalVoicing(Project& p,const std::function<bool(int,int)>& inScope){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;
    struct Span{double from,to;int pitch;};
    auto spans=[&](int ti){std::vector<Span> out;const auto& t=p.tracks[(size_t)ti];if(t.mute)return out;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)out.push_back({at+n.start,at+n.start+n.length,n.pitch});}return out;};
    auto declash=[&](int ti,std::vector<Span> against){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||against.empty())return;
        std::stable_sort(against.begin(),against.end(),[](const Span& a,const Span& b){return a.from<b.from;});double longest=0;for(const auto& o:against)longest=std::max(longest,o.to-o.from);
        auto window=[&](double from){return std::lower_bound(against.begin(),against.end(),from-longest,[](const Span& s,double x){return s.from<x;});};
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty()||!inScope(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);bool moved=false;
            auto clashes=[&](int pitch,double from,double to){int count=0;for(auto it=window(from);it!=against.end()&&it->from<to;++it){const auto& o=*it;if(o.to<=from||std::min(o.to,to)-std::max(o.from,from)<.125)continue;const int lo=std::min(pitch,o.pitch),hi=std::max(pitch,o.pitch);if(hi!=lo&&(hi-lo)%12==1)++count;}return count;};
            for(auto& n:c.notes){const double from=at+n.start,to=from+n.length;const int now=clashes(n.pitch,from,to);if(!now)continue;
                int best=n.pitch,fewest=now;for(int shift:{12,-12,24,-24}){const int q=n.pitch+shift;if(q<40||q>96)continue;
                    if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==q&&std::abs(o.start-n.start)<1./16.;}))continue;
                    const int k=clashes(q,from,to);if(k<fewest){fewest=k;best=q;}}
                if(best!=n.pitch){n.pitch=best;moved=true;}
                // still rubbing: a chord note goes when the chord keeps two other notes; a single line note stays
                if(fewest>0&&std::count_if(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.velocity>0&&std::abs(o.start-n.start)<1./16.;})>=2){n.velocity=0;moved=true;}}
            if(moved){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity==0;}),c.notes.end());tidyNotes(c,p.clipLength(ti,(int)ci));}}};
    // The low register is the bass's: a piano note below the bass note it sounds with, and a strings or
    // guitar note under E3 while the bass plays, move up an octave (or go, when that octave is already there).
    {const auto bass=spans(1);if(!bass.empty())for(int ti:{0,2,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!inScope(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);bool moved=false;
            for(auto& n:c.notes){const double from=at+n.start,to=from+n.length;
                for(const auto& b:bass)if(b.from<to&&b.to>from&&std::min(b.to,to)-std::max(b.from,from)>=.125&&(n.pitch<b.pitch||(ti>0&&n.pitch<52))&&n.pitch+12<=96){
                    if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==n.pitch+12&&std::abs(o.start-n.start)<1./16.;}))n.velocity=0;else n.pitch+=12;moved=true;break;}}
            if(moved){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity==0;}),c.notes.end());tidyNotes(c,p.clipLength(ti,(int)ci));}}}}
    // Pads and comping keep their place from section to section: when a strings or guitar section's centre lies 9
    // semitones or more from the section before, the whole section moves an octave toward it (a pad does not
    // jump an octave at a section change). Then no chord under C3 holds a third or a second (the low-interval
    // limit): the lower note goes up an octave, or out when that octave is already there.
    for(int ti:{2,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||(ti==3&&p.settings.guitarLead))continue;double previous=-1;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];std::vector<int> pitches;for(const auto& n:c.notes)pitches.push_back(n.pitch);
            if(pitches.size()<4){continue;}std::nth_element(pitches.begin(),pitches.begin()+(long)pitches.size()/2,pitches.end());double centre=pitches[pitches.size()/2];
            if(previous>0&&!c.locked&&c.loopLength<=0&&inScope(ti,(int)ci)&&std::abs(centre-previous)>=9){const int shift=centre>previous?-12:12;
                const int ceiling=p.settings.vocalsPresent?83:96;const bool fits=std::all_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.pitch+shift>=52&&n.pitch+shift<=ceiling;});   /* under the voice with VOCALS PRESENT */
                if(fits){for(auto& n:c.notes)n.pitch+=shift;centre+=shift;}}
            previous=centre;}}
    for(int ti:{0,2,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||!inScope(ti,(int)ci))continue;bool moved=false;
            for(int pass=0;pass<3;++pass){std::map<long,std::vector<Note*>> chords;for(auto& n:c.notes)if(n.velocity>0)chords[std::lround(n.start*16)].push_back(&n);
                bool any=false;for(auto& [at,ns]:chords){std::stable_sort(ns.begin(),ns.end(),[](const Note* a,const Note* b){return a->pitch<b->pitch;});
                    for(size_t k=0;k+1<ns.size();++k)if(ns[k]->pitch<48&&ns[k+1]->pitch-ns[k]->pitch<5){Note* low=ns[k];const int up=low->pitch+12;
                        if(std::any_of(ns.begin(),ns.end(),[&](const Note* o){return o!=low&&o->pitch==up;}))low->velocity=0;else low->pitch=up;moved=any=true;break;}}
                if(!any)break;}
            if(moved){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity==0;}),c.notes.end());tidyNotes(c,p.clipLength(ti,(int)ci));}}}
    const auto lead=spans(leadTrack);   // the piano keeps its voicing (APPLY and harmony edits round-trip it exactly)
    auto upper=spans(0);upper.insert(upper.end(),lead.begin(),lead.end());declash(2,upper);
    const auto strings=spans(2);upper.insert(upper.end(),strings.begin(),strings.end());declash(3,upper);
}
// the bar line b of a verse or a drop is one the band strikes early (anticipateChanges): the chord changes there and the
// song's draw, at the genre's rate and the character's push, takes it
static bool anticipatedLine(const Project& p,int si,int b){
    const auto g=(Genre)normaliseGenre(p.settings.genre);
    const int genrePct=g==Genre::ukGarage?50:g==Genre::deepHouse||g==Genre::chill||g==Genre::neoSoul?30:g==Genre::afroHouse||g==Genre::latinHouse?35:g==Genre::soulful||g==Genre::gospel?40:45;
    const int pct=(int)std::lround(genrePct*persona(songCharacter(p.settings.seed,p.settings.genre)).push);
    if(isElectronicGenre(p.settings.genre)||si<0||b<1||b>=p.sections[(size_t)si].bars||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))return false;
    const double line=p.sectionStart(si)+b*4.;const auto h=activeHarmony(p,si);
    const auto before=chordAtBeat(h,line-.05),after=chordAtBeat(h,line+.01);if(before.rootPc==after.rootPc&&before.third==after.third)return false;
    return (int)(mix(p.settings.seed^(0x41c64e6dU+(std::uint32_t)si*0x9e3779b9U+(std::uint32_t)b*0x85ebca6bU))%100)<pct;
}
// Two comping instruments, two roles: outside the drops the guitar leaves the piano's attacks to the piano
// and plays in the spaces between them (strums on the same 16th as a piano chord thin out), so the keys and
// the guitar answer each other instead of hitting together; in the drops both play. Every other shared
// strum goes, at most a third of them, so each take keeps its own figure; the solo guitar (GUITAR LEADS) is a melody and stays.
static void bandRoles(Project& p,const std::function<bool(int,int)>& inScope){
    if((int)p.tracks.size()<4||isElectronicGenre(p.settings.genre)||p.settings.guitarLead)return;auto& g=p.tracks[3];if(g.locked||g.mute||p.tracks[0].mute)return;
    std::vector<double> piano;{const auto& t=p.tracks[0];for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(0,(int)ci);for(const auto& n:t.clips[ci].notes){double line=0;piano.push_back(pushedOver(p,at+n.start,at+n.start+n.length,&line)?line:at+n.start);}}}
    std::stable_sort(piano.begin(),piano.end());if(piano.empty())return;
    // on the 16th grid: the humanized timing of either part never decides which strums are shared (NEW FEEL changed the harmony)
    std::set<long long> pianoSteps;for(double b:piano)pianoSteps.insert(std::llround(b*4));
    // where the keys will strike a change early, their last 8th before it makes room: the guitar decides as if it already had
    // (a later take reads the keys already pushed, and must decide the same)
    for(int si=0;si<(int)p.sections.size();++si)for(int b=1;b<p.sections[(size_t)si].bars;++b){if(!anticipatedLine(p,si,b))continue;const long long line=std::llround((p.sectionStart(si)+b*4.)*4);
        if(pianoSteps.count(line)){pianoSteps.erase(line-1);pianoSteps.erase(line-2);}}
    auto pianoAt=[&](double b){return pianoSteps.count(std::llround(b*4))>0;};
    for(size_t ci=0;ci<g.clips.size();++ci){auto& c=g.clips[ci];if(c.locked||c.loopLength>0||c.notes.size()<4||!inScope(3,(int)ci))continue;const double at=p.clipStart(3,(int)ci);
        const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type==Section::drop)continue;
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        std::vector<std::pair<size_t,size_t>> groups;for(size_t i=0;i<c.notes.size();){size_t j=i+1;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<1./16.)++j;groups.push_back({i,j});i=j;}
        if((double)groups.size()<3*p.clipLength(3,(int)ci)/4)continue;   // a sparse guitar (fewer than 3 strums a bar) already leaves room
        std::vector<bool> drop(groups.size(),false);size_t dropped=0;
        // a strum goes only when its notes sound elsewhere in its bar: the bar keeps its harmony whatever the feel
        auto barOf=[&](size_t k){return (long)std::floor((c.notes[groups[k].first].start+.125)/4);};
        auto spare=[&](size_t k){for(size_t i=groups[k].first;i<groups[k].second;++i){const int pc=c.notes[i].pitch%12;bool elsewhere=false;
            for(size_t o=0;o<groups.size()&&!elsewhere;++o){if(o==k||drop[o]||barOf(o)!=barOf(k))continue;for(size_t j=groups[o].first;j<groups[o].second;++j)if(c.notes[j].pitch%12==pc){elsewhere=true;break;}}
            if(!elsewhere)return false;}return true;};
        size_t together=0;for(size_t k=0;k<groups.size()&&dropped*3<groups.size();++k)if(pianoAt(at+c.notes[groups[k].first].start)&&together++%2==1&&spare(k)){drop[k]=true;++dropped;}   // every other shared strum, at most a third: the take keeps its own figure
        if(!dropped)continue;
        for(size_t k=0;k<groups.size();++k)if(drop[k])for(size_t i=groups[k].first;i<groups[k].second;++i)c.notes[i].velocity=0;
        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity==0;}),c.notes.end());tidyNotes(c,p.clipLength(3,(int)ci));}
}
// The rhythm section: a bass note under E1 goes up an octave (the sub part owns that range); and a breakdown that
// leads into a main part or a drop without a build-up or a stop ends on a one-beat fill (16th snares,
// toms in Afro and Latin) rising into it.
// Anticipation: house pushes its chord changes. On about 30-50% of the barlines where the chord changes inside a verse
// or a drop (per genre), the keys, the bass and the guitar strike the new chord an 8th early, together, and hold it
// over the barline; the kick stays on the one. Everything sat on the downbeat (the bass on the one in 72% of the bars,
// 97-99% in some genres) and only a third of the changes were anticipated.
static void anticipateChanges(Project& p,Scope scope,int track,int section,int lastClip,const std::array<std::vector<std::vector<Note>>,4>& written){
    if(isElectronicGenre(p.settings.genre)||(int)p.tracks.size()<4)return;
    const auto g=(Genre)normaliseGenre(p.settings.genre);
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        const double s0=p.sectionStart(si);const auto h=activeHarmony(p,si);
        for(int b=1;b<p.sections[(size_t)si].bars;++b){const double line=s0+b*4.;
            if(!anticipatedLine(p,si,b))continue;
            for(int ti:{0,1}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.instrument=="sample")continue;
                for(size_t ci=0;ci<t.clips.size();++ci){if(!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;auto& c=t.clips[ci];if(c.loopLength>0||c.locked||c.audioOffset>=0)continue;
                    // a take the band passes gave back as it was (already pushed by an earlier generation) is not pushed twice
                    {const int k=ti==3?1:ti==0?3:-1;if(k>=0&&ci<written[(size_t)k].size()&&written[(size_t)k][ci]==c.notes)continue;}
                    const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(line<=at+.5||line>=at+len)continue;const double rel=line-at;
                    std::vector<size_t> attack;for(size_t i=0;i<c.notes.size();++i)if(c.notes[i].start>=rel-.07&&c.notes[i].start<rel+.09)attack.push_back(i);if(attack.empty())continue;   // wide enough for any humanized attack
                    // Keep the entire borrowed chord on the downbeat when its
                    // alteration would clash with the trailing Latin figure.
                    if(ti==0 && g==Genre::latinHouse){
                        const auto& scale=sgk::scaleIntervals(h.scale);
                        if(std::any_of(attack.begin(),attack.end(),[&](size_t k){
                            const int pc=(c.notes[k].pitch-h.key+120)%12;
                            return std::find(scale.begin(),scale.end(),pc)==scale.end();
                        }))continue;
                    }
                    // the previous bar's last 8th makes room; a note held into it stops where the push begins
                    std::vector<bool> drop(c.notes.size(),false);
                    for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(std::find(attack.begin(),attack.end(),i)!=attack.end())continue;
                        if(n.start>=rel-.5-.07&&n.start<rel-.07)drop[i]=true;else if(n.start<rel-.5&&n.start+n.length>rel-.5)n.length=std::max(1./16.,rel-.5-n.start);}
                    for(size_t i:attack){auto& n=c.notes[i];n.start=std::max(0.,n.start-.5);n.length+=.5;}
                    std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!drop[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,len);if(ti!=1)c.bandResult=engineOutput(c.notes);
                    }}}}
    // A HARMONIC GESTURE ACROSS THE SECTION LINE: in the stab and chopped styles the keys strike the next section's first
    // chord on the last 8th of the section they leave (the and of four), when the chord changes there and nothing stops
    // before it (no drop gap, no pre-drop silence); the new section still lands on its one. Decided per line from the seed.
    {const auto family=grammar(p.settings.genre).family;auto& t=p.tracks[0];
     if((family==HookFamily::stab||family==HookFamily::chopped)&&!t.locked&&!t.mute&&t.instrument!="sample"&&!t.freeTimeline)
     for(int si=0;si+1<(int)p.sections.size()&&si+1<(int)t.clips.size();++si){const auto& sec=p.sections[(size_t)si];const auto nt=p.sections[(size_t)si+1].type;
        if((sec.type!=Section::main&&sec.type!=Section::drop)||(nt!=Section::main&&nt!=Section::drop)||sec.dropGap>0||sec.preDropSilence||sec.bars<4)continue;
        const double line=p.sectionStart(si+1);if(std::abs(p.clipStart(0,si+1)-line)>.001||std::abs(p.clipStart(0,si)+p.clipLength(0,si)-line)>.001)continue;
        const auto before=chordAtBeat(activeHarmony(p,si),line-.05),after=chordAtBeat(activeHarmony(p,si+1),line+.01);if(before.rootPc==after.rootPc&&before.third==after.third)continue;
        if(mix(p.settings.seed^(0x6a09e667U+(std::uint32_t)si*0xbb67ae85U))%100>=40)continue;
        auto& c=t.clips[(size_t)si];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,0,si,lastClip))continue;
        if((size_t)si<written[3].size()&&written[3][(size_t)si]==c.notes)continue;   // given back as it was: already gestured
        const auto& next=t.clips[(size_t)si+1].notes;std::vector<Note> chord;for(const auto& n:next)if(n.start<.09)chord.push_back(n);if(chord.size()<2)continue;
        const double len=p.clipLength(0,si),push=len-.5;
        // collisions: a pushed voice a second away from a note the pad, the guitar or the lead still sounds there (the
        // old chord's last word) stays out; a push left with fewer than two voices does not happen
        {std::vector<int> held;for(int ot:{2,3,leadTrack}){if(ot>=(int)p.tracks.size()||p.tracks[(size_t)ot].mute)continue;const auto& o=p.tracks[(size_t)ot];
            for(size_t oc=0;oc<o.clips.size();++oc){const double os=p.clipStart(ot,(int)oc);for(const auto& n:o.clips[oc].notes){const double b=os+n.start;if(b<line-1e-6&&b+n.length>line-.5+1e-6)held.push_back(n.pitch);}}}
         chord.erase(std::remove_if(chord.begin(),chord.end(),[&](const Note& n){return std::any_of(held.begin(),held.end(),[&](int q){const int d=((n.pitch-q)%12+12)%12;return d==1||d==2||d==10||d==11;});}),chord.end());
         if(chord.size()<2)continue;}
        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=push-.07;}),c.notes.end());
        for(auto& n:c.notes)if(n.start+n.length>push)n.length=std::max(1./16.,push-n.start);
        for(auto n:chord){n.start=push;n.length=.45;n.velocity=std::max(1,n.velocity-8);c.notes.push_back(n);}
        tidyNotes(c,len);c.bandResult=engineOutput(c.notes);}}
}
static bool autoBendLane(const VolumeAutomation& lane);
// the band makes a gesture of its own at the line into section `next` (a stop, a stab, a hold or a breath; not a line it
// runs straight through): the section-change overlaps leave the keys and the guitar there to it
static bool bandGestureAt(const Project& p,int next){
    if(isAfroLatinGenre(p.settings.genre)||(int)p.tracks.size()<4||next<1||next>=(int)p.sections.size())return false;const int si=next-1;
    const auto& sec=p.sections[(size_t)si];const auto nt=p.sections[(size_t)next].type;if(sec.dropGap>0||sec.preDropSilence||sec.bars<4)return false;
    const bool toBreak=nt==Section::breakdown&&(sec.type==Section::main||sec.type==Section::drop);
    const bool toFloor=(nt==Section::main||nt==Section::drop)&&(sec.type==Section::main||sec.type==Section::drop||sec.type==Section::breakdown);
    if(toBreak)return true;if(!toFloor)return false;
    return mix(p.settings.seed^(0x5be0cd19U+(std::uint32_t)si*0x1f83d9abU))%100<75;}
// THE BAND CROSSES THE SECTION LINE, NOT THE SAME WAY EVERY TIME (after the band passes and the pushes; Afro and Latin keep
// the groove running through the line, a pattern you chose is yours). Per line, from the song seed:
// - into a verse or a drop from a verse, a drop or a breakdown (no drop gap, no silence): the bass leads in on the last 8th
//   (most lines: the next section's root in the stab, chopped and electronic styles, its fifth in the others; never a
//   semitone against the chord it leaves). Half the lines the pad breathes and the guitar leaves that 8th to the push; a
//   quarter the whole band (keys too, where they do not push) breathes; a quarter runs straight through.
// - into a breakdown from a verse or a drop, one gesture for the whole band: the stop on the last two beats, the stop with
//   one short stab of the keys on the last 8th, a shorter stop (the last beat), or the chord of beat three held to the line
//   (when one chord sounds there; the held styles favour it). The bass and the lead stop with the band (the lead keeps a
//   pickup it plays into the next section); in the hold the bass keeps its part. The drums keep theirs: the kick is never touched.
// Decided from the form, the harmony and the seed: every scope agrees.
static void bandTransitions(Project& p,Scope scope,int track,int section,int lastClip,const std::array<std::vector<std::vector<Note>>,4>& written){
    if(isAfroLatinGenre(p.settings.genre)||(int)p.tracks.size()<4)return;
    const auto family=grammar(p.settings.genre).family;const bool held=family==HookFamily::sung||family==HookFamily::pulse;
    const bool rootPickup=family==HookFamily::stab||family==HookFamily::chopped||isElectronicGenre(p.settings.genre);
    const auto usable=[&](int ti){if(ti>=(int)p.tracks.size())return false;const auto& t=p.tracks[(size_t)ti];return !t.locked&&!t.mute&&t.instrument!="sample"&&!t.freeTimeline&&(t.engine.pattern<0||t.engine.patternAuto);};
    const auto given=[&](int ti,size_t ci,const Clip& c){const int k=ti==2?0:ti==3?1:ti==leadTrack?2:ti==0?3:-1;return k>=0&&ci<written[(size_t)k].size()&&written[(size_t)k][ci]==c.notes;};
    enum Gesture{stop,stab,shortStop,hold};
    for(int si=0;si+1<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];const auto nt=p.sections[(size_t)si+1].type;
        if(sec.dropGap>0||sec.preDropSilence||sec.bars<4)continue;const double line=p.sectionStart(si+1);
        const bool toBreak=nt==Section::breakdown&&(sec.type==Section::main||sec.type==Section::drop);
        const bool toFloor=(nt==Section::main||nt==Section::drop)&&(sec.type==Section::main||sec.type==Section::drop||sec.type==Section::breakdown);
        if(!toBreak&&!toFloor)continue;
        const unsigned r=mix(p.settings.seed^(0x5be0cd19U+(std::uint32_t)si*0x1f83d9abU))%100;
        const auto h=activeHarmony(p,si);const auto before=chordAtBeat(h,line-.05),three=chordAtBeat(h,line-1.99);
        const bool oneChord=three.rootPc==before.rootPc&&three.third==before.third&&three.fifth==before.fifth&&three.seventh==before.seventh;
        // the bass's pickup into the floor
        if(toFloor&&usable(1)&&si+1<(int)p.tracks[1].clips.size()&&mix(p.settings.seed^(0x3c6ef372U+(std::uint32_t)si*0xa54ff53aU))%100<80){auto& t=p.tracks[1];
            if(std::abs(p.clipStart(1,si+1)-line)<.001&&std::abs(p.clipStart(1,si)+p.clipLength(1,si)-line)<.001){auto& c=t.clips[(size_t)si];
            if(!c.locked&&c.loopLength<=0&&c.audioOffset<0&&editableTake(p,scope,track,section,1,si,lastClip)){
                const auto& next=t.clips[(size_t)si+1].notes;const Note* one=nullptr;for(const auto& n:next)if(n.start<.09&&(!one||n.pitch<one->pitch))one=&n;
                if(one){int q=one->pitch;if(!rootPickup){q=one->pitch-5;if(q<28)q+=12;}
                    const int pc=((q%12)+12)%12;bool rub=false;for(int tone:{0,before.third,before.fifth,before.seventh}){if(tone<0)continue;const int d=((pc-before.rootPc-tone)%12+24)%12;rub=rub||d==1||d==11;}
                    if(!rub){const double len=p.clipLength(1,si),push=len-.5;const Note pick{push,.4,q,std::max(1,one->velocity-6),0};
                        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=push-.07;}),c.notes.end());
                        for(auto& n:c.notes)if(n.start+n.length>push)n.length=std::max(1./16.,push-n.start);
                        c.notes.push_back(pick);tidyNotes(c,len);}}}}}
        Gesture g=stop;int floorWay=0;
        if(toBreak){const int lean=persona(songCharacter(p.settings.seed,p.settings.genre)).gesture,q=int(r);   // the character prefers the hold or the stop
            g=held?(q<60+lean?hold:q<85+lean/2?stop:stab):(q<40-lean?stop:q<70-lean?stab:q<85-lean?shortStop:hold);if(g==hold&&!oneChord)g=stop;if(g==stab&&!oneChord)g=stop;}
        else floorWay=r<50?0:r<75?1:2;
        if(toFloor&&floorWay==2)continue;   // straight through: the line is the bass's alone
        const double rest=toBreak?(g==shortStop?1.:2.):.5;
        // the bass stops with the band (not in the hold)
        if(toBreak&&g!=hold&&usable(1)&&si<(int)p.tracks[1].clips.size()&&std::abs(p.clipStart(1,si)+p.clipLength(1,si)-line)<.001){auto& c=p.tracks[1].clips[(size_t)si];
            if(!c.locked&&c.loopLength<=0&&c.audioOffset<0&&editableTake(p,scope,track,section,1,si,lastClip)){const double edge=p.clipLength(1,si)-rest;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=edge-1./32.;}),c.notes.end());
                for(auto& n:c.notes)if(n.start+n.length>edge)n.length=std::max(1./16.,edge-n.start);}}
        for(int ti:{0,2,3,leadTrack}){if(!usable(ti))continue;
            if(toFloor&&(ti==leadTrack||(ti==0&&(floorWay==0||rootPickup))))continue;   // into the floor the lead phrases on; the keys breathe only where they do not push
            if(toBreak&&g==hold&&ti==leadTrack)continue;
            auto& clips=p.tracks[(size_t)ti].clips;
            for(size_t ci=0;ci<clips.size();++ci){auto& c=clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;
                const double start=p.clipStart(ti,(int)ci),from=line-rest;if(start>=line||start+p.clipLength(ti,(int)ci)<=from)continue;
                if(given(ti,ci,c))continue;   // given back as it was: already moved
                const double edge=from-start,end=line-start;
                if(ti==leadTrack){bool pickup=false;for(const auto& n:c.notes)pickup=pickup||(n.start>=end-1.-1./32.&&n.start<end);if(pickup)continue;}   // the lead's pickup into the next section stays
                if(toFloor&&ti==2){for(auto& n:c.notes)if(n.start<edge&&n.start+n.length>edge)n.length=std::max(1./16.,edge-n.start);}
                else if(toBreak&&g==hold){   // held: no new attack after beat three, the chord sounding there rings to the line
                    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=edge+1./32.&&n.start<end;}),c.notes.end());
                    double chord=-1e9;for(const auto& n:c.notes)if(n.start<edge+1./32.&&n.start>edge-1.)chord=std::max(chord,n.start);   // only the last attack before the hold rings
                    if(chord>-1e8){for(auto& n:c.notes)if(n.start>=chord-1./24.&&n.start<edge+1./32.)n.length=std::max(n.length,end-1./64.-n.start);
                        for(auto& n:c.notes)if(n.start<chord-1./24.&&n.start+n.length>chord-1./24.)n.length=std::max(1./16.,chord-1./24.-n.start);}
                    else for(auto& n:c.notes)if(n.start<edge&&n.start+n.length>edge)n.length=std::max(1./16.,edge-n.start);}
                else{   // the stop: nothing struck from the edge to the line, nothing held into it (the keys' stab, if any, last)
                    std::vector<Note> stabChord;
                    if(toBreak&&g==stab&&ti==0){double last=-1e9;for(const auto& n:c.notes)if(n.start<edge-1./32.)last=std::max(last,n.start);for(const auto& n:c.notes)if(last>-1e8&&std::abs(n.start-last)<1./24.)stabChord.push_back(n);}
                    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=edge-1./32.&&n.start<end;}),c.notes.end());
                    for(auto& n:c.notes)if(n.start<edge&&n.start+n.length>edge)n.length=std::max(1./16.,edge-n.start);
                    if(stabChord.size()>=2)for(auto n:stabChord){n.start=end-.5;n.length=.25;n.velocity=std::max(1,n.velocity-6);c.notes.push_back(n);}
                    if(ti==leadTrack){auto& lane=c.expression[2];if(!lane.locked&&!lane.points.empty()&&autoBendLane(lane)){   // a bend whose note left leaves with it
                        lane.points.erase(std::remove_if(lane.points.begin(),lane.points.end(),[&](const VolumePoint& q){return q.beat>=edge-1./32.&&q.beat<end;}),lane.points.end());lane.enabled=!lane.points.empty();}}}
                tidyNotes(c,p.clipLength(ti,(int)ci));c.bandResult=engineOutput(c.notes);}}}
}
// Develop the recurring third-beat unison, leaving the kick and first bass
// attack intact. Techno pushes into the kick, Electro answers just after it.
static void electronicBassAnswer(Project& p,int ci){
    const auto& bass=p.tracks[1];
    const auto& kick=p.tracks[4];
    auto& clip=p.tracks[1].clips[ci];
    if(bass.freeTimeline || kick.freeTimeline || kick.mute || bass.engine.pattern>=0 ||
       clip.audioOffset>=0 || ci>=int(p.sections.size()) || ci>=int(kick.clips.size()) ||
       kick.clips[ci].loopLength>0 || kick.clips[ci].audioOffset>=0)return;
    const auto& sec=p.sections[ci];
    const double at=p.sectionStart(ci);
    if(sec.type!=Section::drop || sec.bars<16 || std::abs(p.clipStart(1,ci)-at)>.001 ||
       std::abs(p.clipStart(4,ci)-at)>.001)return;
    std::set<int> kicks,attacks;
    for(const auto& n:kick.clips[ci].notes)kicks.insert(int(std::lround(n.start*4)));
    for(const auto& n:clip.notes)attacks.insert(int(std::lround(n.start*4)));
    const int shift=p.settings.genre==technoGenre?-1:1;
    const auto harmony=activeHarmony(p,ci);
    for(size_t i=1;i+1<clip.notes.size();++i){
        auto& n=clip.notes[i];
        const int step=int(std::lround(n.start*4)),bar=step/16;
        if(bar<8 || bar>=sec.bars-1 || step%16!=8 || !kicks.count(step) ||
           !attacks.count(step-128) || kicks.count(step+shift) ||
           clip.notes[i-1].start<bar*4.-.1)continue;
        const int turn=int(mix(clip.motifSeed+unsigned(bar/8))&1);
        if(bar%4!=1+turn)continue;
        const double start=n.start+shift*.25;
        if(clip.notes[i-1].start+clip.notes[i-1].length>start ||
           start+n.length>clip.notes[i+1].start)continue;
        const auto before=chordAtBeat(harmony,at+n.start+.001);
        const auto after=chordAtBeat(harmony,at+start+.001);
        if(before.rootPc==after.rootPc && before.fifth==after.fifth)n.start=start;
    }
}
// Preserve the tumbao rhythm. On an exact eight-bar return connect
// repeated pitches to the next attack through the current harmony.
static void latinBassLink(Project& p,int ci){
    auto& bass=p.tracks[1];
    auto& c=bass.clips[ci];
    if(bass.freeTimeline || c.audioOffset>=0 || ci>=int(p.sections.size()) ||
       p.sections[ci].type!=Section::drop || p.sections[ci].bars<16 ||
       std::abs(p.clipStart(1,ci)-p.sectionStart(ci))>.001)return;
    const auto harmony=activeHarmony(p,ci);
    const double at=p.sectionStart(ci);
    std::map<int,int> original;
    for(const auto& n:c.notes)original.emplace(int(std::lround(n.start*4)),n.pitch);
    int last=-1;
    for(size_t i=1;i+1<c.notes.size();++i){
        auto& n=c.notes[i];
        const int pos=int(std::lround(n.start*4));
        if(pos<128 || pos/64==last || pos%16<8 || pos%16>=14 ||
           !original.count(pos-128) || original.at(pos-128)!=n.pitch)continue;
        const int prev=c.notes[i-1].pitch,next=c.notes[i+1].pitch;
        if(prev!=n.pitch || std::abs(next-n.pitch)<7 || c.notes[i+1].start-n.start>2.)continue;
        const auto ch=chordAtBeat(harmony,at+n.start+.001);
        const auto end=chordAtBeat(harmony,at+n.start+n.length-.001);
        if(ch.rootPc!=end.rootPc || ch.fifth!=end.fifth || ch.fifth!=7)continue;
        for(int q=std::min(prev,next)+1;q<std::max(prev,next);++q){
            const int degree=(q-ch.rootPc+12)%12;
            if((degree==0 || degree==7) && q>=28 && q<=55 &&
               std::abs(q-prev)<=7 && std::abs(q-next)<=7){
                n.pitch=q;last=pos/64;break;
            }
        }
    }
}

// THE BREAK SINGS: when the kick leaves, the chords and the tune are what is left to hear, so they come forward instead of whispering,
// and the whole break grows towards the return (its hats and shaker last, in the second half). x: where in the break, 0 to 1
static double breakLift(int genre,int ti,double x){
    const auto g=(Genre)normaliseGenre(genre);const bool full=g==Genre::deepHouse||g==Genre::gospel||g==Genre::ukGarage||g==Genre::chill;   // their held chords already fill the break
    if(ti==0||ti==2||ti==3)return (full?.95:1.12)+.3*x;
    if(ti==leadTrack)return 1.3+.3*x;
    if(ti>4&&ti<16)return x<.5?.9:.9+.9*(x-.5);
    return .85;
}
// THE ENERGY CURVE of the whole song, from its form: the intro, the breaks and the outro play softer, each verse
// that returns a little harder than the last, and each drop after the first harder again, the last one the peak.
// Applied to the takes as soon as they are rendered (velocity only, the notes stay), so every later pass, and an
// APPLY of any one part, hears the same dynamics.
static double sectionLift(const Project& p,int si){
    const auto type=p.sections[(size_t)si].type;int before=0,drops=0;
    for(int k=0;k<(int)p.sections.size();++k){const auto t=p.sections[(size_t)k].type;if(t==Section::drop&&(k==0||p.sections[(size_t)k-1].type!=Section::drop))++drops;
        if(k<si&&t==type&&(k+1>=(int)p.sections.size()||p.sections[(size_t)k+1].type!=type||k+1!=si))++before;}
    switch(type){
        case Section::intro:return si==0?.82:.9;
        case Section::breakdown:case Section::outro:return .85;
        case Section::main:return std::min(1.12,1+.04*before);
        case Section::drop:{const double lift=std::min(1.15,1+.06*before);
            // the plan's drop/verse target, per song: a drop plays at least 6% above the verse it follows (a one-drop song's
            // drop used to stay at the verse's level, a second verse at +4% could pass it)
            int verses=0;for(int k=0;k<si;++k)if(p.sections[(size_t)k].type==Section::main&&(k+1>=si||p.sections[(size_t)k+1].type!=Section::main))++verses;
            const double floor=verses>0?std::min(1.12,1+.04*(verses-1))+.06:1.;
            return std::max(floor,before>0&&before+1==drops?std::max(1.08,lift):lift);}
        default:return 1;}
}
// the band leans on the song's accent cell and sits where its character sits (see accentCell and Persona): the notes on the
// cell's 16ths gain, the other off-beats give way; the beats keep their level. The lead leans less (its phrase leads).
// the 16th an attack was written on: a swung or late one belongs to the 16th before it, whatever its humanising (NEW FEEL never
// changes the figure)
static long gridStep(double beat){return (long)std::floor(beat*4+.36);}
static void characterTouch(const Project& p,int ti,Clip& c,double at,double len){
    const auto& who=persona(songCharacter(p.settings.seed,p.settings.genre));const PhraseAccents accents(p);
    const auto& plan=identity(p);const double part=ti==leadTrack?.5:ti==2?.6:1.;const bool backbeat=ti==4+(int)fgd::Lane::snare||ti==4+(int)fgd::Lane::clap;
    const bool late=who.lay>0&&(ti==0||ti==1||ti==3)&&!isElectronicGenre(p.settings.genre);
    for(auto& n:c.notes){if(n.articulationKey)continue;const double b=at+n.start;const int si=p.sectionAtBeat(b+1./32.);if(si<0)continue;
        const long k=gridStep(b);const int step=int(((k%16)+16)%16);const bool on=(accents.at(p,si,k)>>step)&1u,beat=step%4==0;
        if(!(backbeat&&beat)&&(on||!beat)){const double depth=who.contrast*part*(.6+.6*plan.at(si).tension);
            // (a soft drum stroke gives way without vanishing)
            const int least=ti>=4&&ti<16?std::min(n.velocity,32):1;n.velocity=std::max(least,bandLevel(n.velocity+std::lround((on?5.:-4.)*depth),ti));}
        if(late&&(p.sections[(size_t)si].type==Section::main||p.sections[(size_t)si].type==Section::drop)&&n.start+who.lay+1./16.<len){n.start+=who.lay;n.length=std::min(n.length,len-n.start);}}
}
// THE BAND IS WRITTEN AROUND THE SONG'S CELL (verses and drops, on the engines' parts, before the passes that voice them): off-beats
// outside the cell leave, beats inside a bar are struck an 8th or a 16th early, the cell's empty 16ths strike the chord again. The same
// step of the two-bar pattern decides alike in every bar of a take (which ornaments leave is the take's own: a new take differs), so it is a figure and not an accident, and the pushes and restrikes
// fall together in bass, keys and guitar. The downbeat, a pattern you chose, the montuno and the guitar figure of Afro and Latin stay.
static void characterRhythm(const Project& p,int ti,Clip& c,double at,double len){
    const auto& s=p.settings;const auto& who=persona(songCharacter(s.seed,s.genre));const PhraseAccents accents(p);
    const bool perc=ti>=4,hands=isAfroLatinGenre(s.genre);const auto family=grammar(s.genre).family;
    const auto g=(Genre)normaliseGenre(s.genre);if(!perc&&((hands&&ti!=1)||g==Genre::soulful||(g==Genre::discoHouse&&ti!=3)))return;   // Soulful's and Disco's keys and bass trade their own written dialogue
    if(c.notes.size()<8)return;
    const auto roll=[&](unsigned salt,long k){return int(mix(s.seed^salt^(std::uint32_t)(((k%32)+32)%32)*0x9e3779b1U)%100);};
    const auto floor=[&](double b){const int si=p.sectionAtBeat(b+1./32.);return si>=0&&(p.sections[(size_t)si].type==Section::main||p.sections[(size_t)si].type==Section::drop);};
    const auto inCell=[&](long k){return ((accents.at(p,p.sectionAtBeat(k/4.+.01),k)>>(((k%16)+16)%16))&1u)!=0;};
    std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
    struct Attack{long k;std::vector<size_t> notes;};std::vector<Attack> attacks;
    for(size_t i=0;i<c.notes.size();++i){if(c.notes[i].articulationKey)return;const long k=gridStep(at+c.notes[i].start);if(attacks.empty()||(attacks.back().k!=k&&c.notes[i].start-c.notes[attacks.back().notes[0]].start>=.11))attacks.push_back({k,{}});   // (a strum is one attack)
        attacks.back().notes.push_back(i);}
    std::map<long,int> perBar;for(const auto& a:attacks)++perBar[(long)std::floor(a.k/16.)];
    std::vector<char> out(c.notes.size(),0);std::set<long> struck;for(const auto& a:attacks)struck.insert(a.k);bool changed=false;
    // THE INTENTION GROWS OVER THE SONG: the plan's tension opens the cell. The first verse states it bare (more leaves, few pushes and
    // restrikes), the last drop plays it whole
    const auto& arc=identity(p);const auto open=[&](long k){const int si=p.sectionAtBeat(k/4.+1./32.);return si<0?1.:.35+.85*arc.at(si).tension;};
    const auto bare=[&](long k){const int si=p.sectionAtBeat(k/4.+1./32.);return si<0?1.:1.5-.7*arc.at(si).tension;};
    // off-beats outside the cell leave (percussion: only its 16ths, the 8ths are the grid); a bar keeps three attacks, half of its own
    const int share=perc?who.thin*6/10:ti==1?who.thin*2/3:who.thin;std::map<long,int> left=perBar;
    for(const auto& a:attacks){const long bar=(long)std::floor(a.k/16.);if(a.k%4==0||(perc&&a.k%2==0)||inCell(a.k)||!floor(a.k/4.))continue;
        if(left[bar]<=std::max(3,(perBar[bar]+1)/2)||roll(0x243185beU^mix(c.seed+(unsigned)ti*131U),a.k)>=share*bare(a.k))continue;
        for(size_t i:a.notes)out[i]=1;struck.erase(a.k);--left[bar];changed=true;}
    std::vector<Note> add;
    if(!perc){
        const auto sameChord=[&](double a,double b){const int si=p.sectionAtBeat(a+1./32.);if(si<0||si!=p.sectionAtBeat(b+1./32.))return false;const auto h=activeHarmony(p,si);const auto x=chordAtBeat(h,a+.01),y=chordAtBeat(h,b+.01);
            return x.rootPc==y.rootPc&&x.third==y.third&&x.fifth==y.fifth&&x.seventh==y.seventh;};
        // beats two, three and four struck early, onto the cell, when nothing plays between
        for(const auto& a:attacks){if(a.k%4!=0||a.k%16==0||out[a.notes[0]]||!floor(a.k/4.)||roll(0x72be5d74U,a.k)>=who.shift*open(a.k))continue;
            const long to=inCell(a.k-2)?a.k-2:inCell(a.k-1)?a.k-1:0;if(!to||struck.count(a.k-1)||struck.count(a.k-2)||!sameChord(to/4.,a.k/4.))continue;const double d=(a.k-to)/4.;
            if(c.notes[a.notes[0]].start-d<0)continue;
            for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(out[i]||std::find(a.notes.begin(),a.notes.end(),i)!=a.notes.end())continue;const double edge=c.notes[a.notes[0]].start-d;if(n.start<edge&&n.start+n.length>edge)n.length=std::max(1./16.,edge-n.start);}
            for(size_t i:a.notes){c.notes[i].start-=d;c.notes[i].length+=d;}struck.erase(a.k);struck.insert(to);changed=true;}
        // the cell's empty 16ths strike the last chord again, short; a held style keeps its long touch
        if(who.fill&&family!=HookFamily::sung&&family!=HookFamily::pulse)for(const auto& a:attacks){if(out[a.notes[0]]||!floor(a.k/4.))continue;const double from=c.notes[a.notes[0]].start;const long k0=gridStep(at+from);
            for(long k=k0+2;k<=k0+4;++k){if(k%4==0||!inCell(k))continue;if(struck.count(k)||struck.count(k-1)||struck.count(k+1)||(long)std::floor(k/16.)!=(long)std::floor(k0/16.)||roll(0x80deb1feU,k)>=who.fill*open(k)||!sameChord(k0/4.,k/4.))break;
                const double b=k/4.-at;if(b+.25>len)break;
                for(auto& n:c.notes)if(n.start<b&&n.start+n.length>b)n.length=std::max(1./16.,b-n.start);
                for(size_t i:a.notes){Note n=c.notes[i];n.start=b;n.length=.2;n.velocity=std::max(1,n.velocity-8);add.push_back(n);}struck.insert(k);changed=true;break;}}}
    if(!changed)return;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!out[i])kept.push_back(c.notes[i]);kept.insert(kept.end(),add.begin(),add.end());c.notes=std::move(kept);tidyNotes(c,len);
}
static void machineReturns(Project& p,const std::function<bool(int,int)>& inScope);
static void rhythmTurn(Project& p,const std::function<bool(int,int)>& inScope);   // (below, with the band's accents)
static void energyCurve(Project& p,Scope scope,int track,int section,int lastClip=-1){
    {for(int ti:{0,1,3,4+(int)fgd::Lane::tambourine}){   // (the bass player reads the kick and the snare, the shaker the hats, the verse's lanes their drop: they stay)
        if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];
        if(t.locked||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.audioOffset>=0||c.loopLength>0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;
            characterRhythm(p,ti,c,p.clipStart(ti,(int)ci),p.clipLength(ti,(int)ci));}}}
    // (here, as the part is written: whoever listens to the bass afterwards hears the line it will play)
    {const auto inScope=[&](int ti,int ci){return editableTake(p,scope,track,section,ti,ci,lastClip);};rhythmTurn(p,inScope);machineReturns(p,inScope);}
    for(int ti=0;ti<(int)p.tracks.size()&&ti<trackCount;++ti){if(ti==16)continue;auto& t=p.tracks[(size_t)ti];if(t.locked)continue;   /* the generated band; vocal chops and the user's tracks keep their own */
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.audioOffset>=0||c.loopLength>0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const double at=p.clipStart(ti,(int)ci);
            if(ti==4+(int)fgd::Lane::kick)continue;   // THE KICK KEEPS ITS LEVEL: the section arc never touches its velocity (steadyKick)
            for(auto& n:c.notes){const int si=p.sectionAtBeat(at+n.start+1e-3);if(si<0)continue;double f=sectionLift(p,si);
                if(p.sections[(size_t)si].type==Section::breakdown){const double bar=std::floor((at+n.start-p.sectionStart(si))/4.+1./32.);f=breakLift(p.settings.genre,ti,std::clamp(bar/std::max(1,p.sections[(size_t)si].bars-1),0.,1.));}
                // THE OUTRO DOES NOT COLLAPSE: it starts at the level of the section it follows and eases to the verse's level
                // over its length (the DJ mix-out keeps the groove; the parts leave, the level does not fall off a cliff)
                if(p.sections[(size_t)si].type==Section::outro&&si>0){const double from=std::min(1.1,sectionLift(p,si-1)),s0=p.sectionStart(si),len=p.sections[(size_t)si].bars*4.;
                    const double x=std::clamp((at+n.start-s0)/std::max(4.,len),0.,1.);f=from+(.95-from)*x;}
                if(std::abs(f-1)>.005)n.velocity=bandLevel(n.velocity*f,ti);}
            const bool jackHat=ti==4+(int)fgd::Lane::closedHat&&((Genre)normaliseGenre(p.settings.genre)==Genre::jackinHouse||(Genre)normaliseGenre(p.settings.genre)==Genre::pianoJack);   // the jack's own accent on the "a"
            if(ti==1||(ti>4&&ti<16&&!jackHat))characterTouch(p,ti,c,at,p.clipLength(ti,(int)ci));   // the band's parts are touched after their passes (bandPasses)
            // the lead's level from the song plan (the early verse sits back, the final drop leans in), on the take as written:
            // the phrasing keeps each phrase's level and shapes inside it
            if(ti==leadTrack){const auto plan=identity(p);for(auto& n:c.notes){const int si=p.sectionAtBeat(at+n.start+1e-3);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type==Section::intro||type==Section::outro)continue;
                n.velocity=bandLevel(n.velocity+std::lround(8.*(plan.at(si).tension-.5)),ti);}}}}
    // THE ARC BEYOND VELOCITY: the plan's density and gate. A verse that is not the song's peak leaves out some of its
    // ornaments (the keys', guitar's and hand percussion's soft attacks off the 8th grid, never a beat or an accent), so
    // the drop is fuller than the verse by what plays, not only by how loud; short notes take the section's gate
    // (clipped in the early verses, held in the break). Decided per absolute 16th from the song seed: any scope agrees.
    const auto plan=identity(p);const bool hands=isAfroLatinGenre(p.settings.genre),electronic=isElectronicGenre(p.settings.genre);
    for(int ti:{0,2,3,leadTrack,4+(int)fgd::Lane::shaker,4+(int)fgd::Lane::tambourine,4+(int)fgd::Lane::conga,4+(int)fgd::Lane::cowbell,4+(int)fgd::Lane::tom}){
        if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample")continue;const bool perc=ti>=4&&ti<16;if(perc&&(electronic||(hands&&ti==4+(int)fgd::Lane::conga)))continue;   /* Afro and Latin thin their small percussion, never the congas */
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.audioOffset>=0||c.loopLength>0||c.notes.size()<8||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].bars<4)continue;const auto& sp=plan.at(si);bool changed=false;
            if(sp.density<.995&&ti!=leadTrack&&(!hands||perc)){   // the strings too: a pad's off-grid restrike is an ornament
                  // (Afro and Latin: the montuno and the guitar figure are the groove, they stay whole)
                  // by position and pitch only: NEW FEEL (velocity, timing) never changes which notes stay
                const size_t before=c.notes.size();std::vector<Note> kept;kept.reserve(before);
                std::map<long,int> voices;for(const auto& n:c.notes)++voices[std::lround(n.start*24)];   // a stab (two notes or more) is the style's: only single ornaments leave
                std::set<long> hats;if(perc)for(int h:{4+(int)fgd::Lane::closedHat,4+(int)fgd::Lane::openHat})if(h<(int)p.tracks.size())for(size_t hi=0;hi<p.tracks[(size_t)h].clips.size();++hi){const double ha=p.clipStart(h,(int)hi);for(const auto& n:p.tracks[(size_t)h].clips[hi].notes)hats.insert(std::lround((ha+n.start)*4));}
                // the verse breathes in two-bar pairs: its first bar keeps more of its ornaments, the answering bar lets more go
                const double s0=p.sectionStart(si);std::vector<std::pair<unsigned,size_t>> leave;
                for(size_t j=0;j<c.notes.size();++j){const auto& n=c.notes[j];const double b=at+n.start;const double r=std::fmod(b+1./32.,.5);const long k=std::lround(n.start*24);bool offEighth=r>1./16.+1./32.&&voices[k]+voices[k-1]+voices[k+1]<2;
                    if(perc&&offEighth&&hats.count(std::lround(b*4)+1))offEighth=false;   // a percussion anticipation of the hat is the figure, not an ornament
                    const auto roll=mix(plan.seed^(std::uint32_t)std::llround(b*4)*0x9e3779b1U^(std::uint32_t)ti*0x85ebca6bU^(std::uint32_t)(n.pitch%12)*0x27d4eb2fU)%1000;
                    const bool answering=((int)std::floor((b-s0)/4+1e-9))%2==1;
                    if(offEighth&&roll<(unsigned)((1.-sp.density)*(answering?2000:1000)))leave.push_back({roll,j});}
                // a quarter of the take at most leaves: the surest ornaments (lowest roll) go first, never the whole cut or nothing
                std::stable_sort(leave.begin(),leave.end());if(leave.size()>before/4)leave.resize(before/4);
                if(!leave.empty()){std::vector<char> out(before,0);for(const auto& e:leave)out[e.second]=1;for(size_t j=0;j<before;++j)if(!out[j])kept.push_back(c.notes[j]);c.notes=std::move(kept);changed=true;}}
            if(std::abs(sp.gate-1)>.005&&!perc){std::vector<double> onsets;for(const auto& n:c.notes)onsets.push_back(n.start);std::sort(onsets.begin(),onsets.end());
                for(auto& n:c.notes){if(n.length>=1.)continue;if(sp.gate<1){n.length=std::max(1./16.,n.length*sp.gate);changed=true;continue;}
                    const auto nx=std::upper_bound(onsets.begin(),onsets.end(),n.start+1./24.);const double room=(nx==onsets.end()?len:*nx)-n.start-1./64.;const double want=std::min(room,n.length*sp.gate);if(want>n.length){n.length=want;changed=true;}}}
            if(changed)tidyNotes(c,len);}}
}
// Deep House: let the pedal answer a released lead phrase. Borrow the
// spacing of its last two attacks, never its pitches or the next downbeat.
static void deepBassReply(Project& p,int ci){
    if(p.settings.vocalsPresent || int(p.tracks.size())<=leadTrack || ci>=int(p.sections.size()) ||
       p.sections[ci].type!=Section::drop)return;
    const auto& bass=p.tracks[1];
    if(bass.engine.pattern>=0 && !bass.engine.patternAuto)return;
    const double at=p.sectionStart(ci);
    for(int ti:{1,4,leadTrack}){
        const auto& t=p.tracks[ti];
        if(t.freeTimeline || t.mute || ci>=int(t.clips.size()) || t.clips[ci].loopLength>0 ||
           t.clips[ci].audioOffset>=0 || std::abs(p.clipStart(ti,ci)-at)>.001)return;
    }
    const auto& lead=p.tracks[leadTrack].clips[ci].notes;
    auto& line=p.tracks[1].clips[ci].notes;
    if(lead.size()<3 || line.empty())return;
    const double end=std::min(p.clipLength(1,ci),4.*p.sections[ci].bars)-4.;
    const auto harmony=activeHarmony(p,ci);
    auto step=[](double b){return int(std::lround(4*b));};
    std::set<int> kicks;
    for(const auto& n:p.tracks[4].clips[ci].notes)kicks.insert(step(n.start));
    std::vector<Note> replies;
    double release=0;
    for(size_t i=0;i+1<lead.size();++i){
        const auto& last=lead[i];
        release=std::max(release,last.start+last.length);
        const double until=std::min(end,lead[i+1].start);
        if(!i || until-release<3. || last.articulationKey || lead[i-1].articulationKey)continue;
        const int interval=step(last.start)-step(lead[i-1].start);
        if(interval<1 || interval>8)continue;
        // A tight pair in the high register speaks at half speed down here.
        const int spacing=interval<2?2*interval:interval;
        auto it=std::lower_bound(line.begin(),line.end(),release-.06,
            [](const Note& n,double b){return n.start<b;});
        for(;it!=line.end() && it->start<until;++it){
            if(it->length<.8 || it->articulationKey)continue;
            // On a long pedal, sound the answer near its release. Preserve
            // the interval from the preceding kick without hollowing the bar.
            const double held=std::min(it->length,until-it->start);
            const int anchor=held>=2.5?int(std::floor(held-.5-.25*spacing)):0;
            int pos=step(it->start)+4*anchor+spacing;
            if(kicks.count(pos))pos+=2;
            const double b=.25*pos;
            const double limit=std::min({until-.25,it->start+it->length,
                std::next(it)==line.end()?end:std::next(it)->start-.06});
            if(limit-b<.24 || kicks.count(pos) || !kicks.count(pos-pos%4) ||
               (held>=2.5 && b-it->start<held*.5))continue;
            const auto ch=chordAtBeat(harmony,at+b);
            const int direction=last.pitch>lead[i-1].pitch?-1:1;
            int pitch=-1;
            for(int sign:{direction,-direction}){
                for(int d=2;d<=7;++d){
                    const int q=it->pitch+d*sign,iv=(q-ch.rootPc+120)%12;
                    if(q<std::max(30,bass.engine.rangeLow)||q>std::min(54,bass.engine.rangeHigh))continue;
                    if(iv==0||iv==ch.fifth||iv==ch.third){pitch=q;break;}
                }
                if(pitch>=0)break;
            }
            if(pitch<0)continue;
            const double gate=std::min({limit-b,.75,std::floor(b)+1.-b-.04});
            if(gate<.18 || chordAtBeat(harmony,at+b+gate-.001).rootPc!=ch.rootPc)continue;
            Note reply=*it;
            reply.start=b;reply.pitch=pitch;reply.length=gate;
            reply.velocity=std::max(1,it->velocity-12);
            it->length=b-it->start-.12;
            replies.push_back(reply);
            break;
        }
    }
    if(!replies.empty()){
        line.insert(line.end(),replies.begin(),replies.end());
        tidyNotes(p.tracks[1].clips[ci],p.clipLength(1,ci));
    }
}

static void rhythmSection(Project& p,Scope scope,int track,int section,int lastClip=-1){
    if((int)p.tracks.size()<17)return;const auto inScope=[&](int ti,int ci){return editableTake(p,scope,track,section,ti,ci,lastClip);};
    [[maybe_unused]] auto onsets=[&](int ti){std::vector<double> out;const auto& t=p.tracks[(size_t)ti];if(t.mute)return out;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)out.push_back(at+n.start);}std::stable_sort(out.begin(),out.end());return out;};
    {auto& bass=p.tracks[1];
     if(!bass.locked&&bass.instrument!="sample")for(size_t ci=0;ci<bass.clips.size();++ci){auto& c=bass.clips[ci];if(c.locked||c.loopLength>0||!inScope(1,(int)ci))continue;bool moved=false;
        if(p.settings.genre==deepHouseGenre)deepBassReply(p,int(ci));
        if(p.settings.genre==latinHouseGenre)latinBassLink(p,int(ci));
        if(isElectronicGenre(p.settings.genre))electronicBassAnswer(p,int(ci));
        for(auto& n:c.notes)if(n.pitch<28){n.pitch+=12;moved=true;}
        if(moved)tidyNotes(c,p.clipLength(1,(int)ci));}}
    // THE BASS MAKES ROOM FOR THE KICK: where the kick plays four to the floor, a bass note struck off the beat does
    // not ring through the next kick: it stops a 16th before it, the push and release of a club bass line (the
    // sustained sub of Deep and Chill keeps its legato). A note struck with the kick stays as it is.
    {const auto g=(Genre)normaliseGenre(p.settings.genre);auto& bass=p.tracks[1];const auto& kick=p.tracks[4];
     const bool sub=g==Genre::deepHouse||g==Genre::chill||g==Genre::neoSoul;   // (their pedal rings on; what they strike off the beat, short, lets go like the others)
     if(!bass.locked&&!kick.mute&&bass.instrument!="sample"){
        std::vector<double> kicks;for(size_t ci=0;ci<kick.clips.size();++ci){const double at=p.clipStart(4,(int)ci);for(const auto& n:kick.clips[ci].notes)kicks.push_back(at+n.start);}
        // an intro that may open without its kick (lateKick decides at the very end): the bass does not listen for it there
        if(!p.sections.empty()&&p.sections[0].type==Section::intro){const double opening=openingKick(p.settings.seed,p.settings.genre,p.sections[0].bars)*4.-.06;kicks.erase(std::remove_if(kicks.begin(),kicks.end(),[&](double k){return k<opening;}),kicks.end());}
        std::stable_sort(kicks.begin(),kicks.end());
        auto fourOnFloor=[&](double bar){int beats=0;for(int k=0;k<4;++k){const auto it=std::lower_bound(kicks.begin(),kicks.end(),bar+k-.06);beats+=it!=kicks.end()&&*it<bar+k+.06;}return beats>=4;};
        for(size_t ci=0;ci<bass.clips.size();++ci){auto& c=bass.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!inScope(1,(int)ci))continue;const double at=p.clipStart(1,(int)ci);
            for(auto& n:c.notes){const double b=at+n.start,inBeat=b-std::floor(b+1e-6);if(inBeat<.05||inBeat>.95||(sub&&n.length>=1.5))continue;
                const auto k=std::lower_bound(kicks.begin(),kicks.end(),b+.2);if(k==kicks.end()||*k>=b+n.length-1./32.)continue;
                if(!fourOnFloor(std::floor(*k/4.+1e-6)*4.))continue;n.length=std::max(.1,*k-b-1./16.);}}}}
    // THE BASS LETS GO AND COMES BACK: it played every bar as full as the last. In the eighth bar of every sixteen, where the drums close
    // their phrase, a driving, an aggressive or a syncopated song's bass leaves the second half of the bar to them and comes back on the
    // last off-beat, into the one; the other characters play through, and so do the held sub of Deep and Chill, Afro and Latin, the machine
    // styles. From the bass itself and the form.
    {const auto g=(Genre)normaliseGenre(p.settings.genre);auto& bass=p.tracks[1];const int who=songCharacterIndex(p);
     if(!bass.locked&&!bass.mute&&!bass.freeTimeline&&bass.instrument!="sample"&&!isElectronicGenre(p.settings.genre)&&!isAfroLatinGenre(p.settings.genre)&&g!=Genre::deepHouse&&g!=Genre::chill&&(who==0||who==1||who==3)&&(bass.engine.pattern<0||bass.engine.patternAuto))
        for(size_t ci=0;ci<bass.clips.size()&&ci<p.sections.size();++ci){auto& c=bass.clips[ci];const auto& sec=p.sections[ci];if((sec.type!=Section::main&&sec.type!=Section::drop)||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||!inScope(1,(int)ci))continue;bool changed=false;
            for(int bar=7;bar+1<sec.bars;bar+=16){const long w=bar*16L;const Note* pickup=nullptr;bool ready=false;int before=0;for(const auto& n:c.notes){const long k=gridStep(n.start)-w;ready=ready||k==14||k==15;before+=k>=0&&k<8;if(k>=8&&k<14)pickup=&n;}
                if(!before||(!pickup&&!ready))continue;std::optional<Note> back;if(!ready){back=*pickup;const long k=gridStep(pickup->start);back->start+=(w+14-k)/4.;back->length=std::min(.45,back->length);}
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const long k=gridStep(n.start)-w;return k>=8&&k<14;}),c.notes.end());
                for(auto& n:c.notes){const long k=gridStep(n.start)-w;const double hole=(w+8)/4.-1./16.;if(k<8&&n.start+n.length>hole&&n.start<hole)n.length=std::max(.1,hole-n.start);}
                if(back)c.notes.push_back(*back);changed=true;}
            if(changed)tidyNotes(c,p.clipLength(1,(int)ci));}}
    const bool hands=isAfroLatinGenre(p.settings.genre);const int fillTrack=4+(int)(hands?fgd::Lane::tom:fgd::Lane::snare);auto& fill=p.tracks[(size_t)fillTrack];
    if(!fill.locked)for(size_t si=1;si<p.sections.size()&&si<fill.clips.size()+1;++si){const auto& prev=p.sections[si-1];const auto type=p.sections[si].type;
        const bool rise=prev.type==Section::buildup&&type==Section::drop&&!prev.preDropSilence;   // (a lift that runs straight into its drop goes over the line on the drums)
        if((!rise&&(prev.type!=Section::breakdown||isElectronicGenre(p.settings.genre)))||(type!=Section::main&&type!=Section::drop)||prev.dropGap>(rise?1:0)||prev.bars<2||fill.freeTimeline)continue;const size_t ci=si-1;
        if(ci>=fill.clips.size()||fill.clips[ci].locked||!inScope(fillTrack,(int)ci))continue;auto& c=fill.clips[ci];const double end=prev.bars*4.-prev.dropGap;   // (a one-beat stop has its fill before it)
        const bool busy=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=end-1-1e-6&&n.start<end-1e-6;});if(busy)continue;
        const int pitch=fill.engine.midiNote>=0?fill.engine.midiNote:fgd::defaultNote(fillTrack-4);
        for(auto& n:c.notes)if(n.start+n.length>end-1)n.length=std::max(.1,end-1-n.start);
        for(int k=0;k<4;++k)c.notes.push_back({end-1+k*.25,.2,pitch,56+k*14,fillTrack-4});
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}
}
// THE ENSEMBLE PLAN, one decision for the whole band after the parts are written (every engine wrote its part alone,
// so a chorus could hold keys, a five-voice pad, 16th guitar and the lead together, about 13 notes at once):
// - roles: in each four-bar phrase of a verse or drop no more than three melodic parts play; when keys, strings,
//   guitar and lead would all play, the guitar rests one phrase and the strings the next (where the guitar carries the
//   groove, Jackin', Disco, a solo guitar, only the strings, every other phrase). Every genre, not only Afro and Latin;
// - registers: the pad stays between C3 and G4 and the rhythm guitar under C5, under the keys and the lead;
// - the pad: three voices (root, third, seventh or fifth), each moving to the nearest note of the next chord.
// Only the takes this generation wrote change; the decisions read the whole band, so a single regeneration agrees.
static int lastDropSection(const Project& p);
static void ensemblePlan(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;
    const auto g=(Genre)normaliseGenre(p.settings.genre);const bool guitarGroove=p.settings.guitarLead||g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::discoHouse;
    const int sm=p.settings.stringsMode;const bool pad=sm>=(int)sgk::StringsMode::pad&&sm<=(int)sgk::StringsMode::widePad;
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        const double s0=p.sectionStart(si);const int phrases=p.sections[(size_t)si].bars/4;
        for(int k=0;k<phrases;++k){const double from=s0+k*16.,to=from+16.;
            if(!(playsIn(p,0,from,to)&&playsIn(p,2,from,to)&&playsIn(p,3,from,to)&&playsIn(p,leadTrack,from,to)))continue;
            if(guitarGroove&&k%2==0)continue;
            if(type==Section::drop&&k==0)continue;
            // When the guitar has sat out the opening eight bars, let
            // it answer the strings instead of extending the rest to twelve.
            // Continue trading four-bar phrases from that entrance.
            const bool band=g==Genre::soulful||g==Genre::gospel||g==Genre::neoSoul;
            const bool exchange=band && !guitarGroove && type==Section::drop && k>=2
                && !playsIn(p,3,s0,s0+32.) && playsIn(p,2,s0,s0+32.);
            const auto plan=identity(p);
            const bool summit=type==Section::drop&&k==1&&si==lastDropSection(p);   // the last drop: the guitar goes on into the second phrase, where the first drop had let it go
            const int rest=summit || guitarGroove || plan.soloist(si)==3 || (((k+plan.peak)%2==1)!=exchange) ? 2 : 3;
            auto& t=p.tracks[(size_t)rest];if(t.locked)continue;
            for(size_t ci=0;ci<t.clips.size();++ci){if(!fresh(rest,(int)ci))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0)continue;const double at=p.clipStart(rest,(int)ci);
                const size_t before=c.notes.size();std::vector<Note> kept;for(const auto& n:c.notes){const double b=at+n.start;if(b>=from-1./32.&&b<to-1./32.)continue;Note m=n;if(b<from&&b+m.length>from)m.length=std::max(1./16.,from-b);kept.push_back(m);}
                if(kept.size()*4>=before&&kept.size()>=4)c.notes=std::move(kept);}}}   // never more than three quarters of a take
    // the guitar either holds or plays its figure: under a phrase the lead plays, the second half of each bar is one held
    // chord (its first strum, ringing on); where the lead rests, its 16ths (a busy middle ground under the melody was the mush)
    if(!guitarGroove){auto& gt=p.tracks[3];if(!gt.locked)for(size_t ci=0;ci<gt.clips.size();++ci){if(!fresh(3,(int)ci))continue;auto& c=gt.clips[ci];if(c.locked||c.loopLength>0||c.notes.size()<8)continue;
        const double at=p.clipStart(3,(int)ci),len=p.clipLength(3,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))continue;
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::vector<Note> out;
        for(double ph=0;ph<len-1e-6;ph+=16.){const bool lead=playsIn(p,leadTrack,at+ph,at+ph+16.);
            for(double half=ph;half<std::min(len,ph+16.)-1e-6;half+=2.){std::vector<Note> in;for(const auto& n:c.notes)if(n.start>=half-.125&&n.start<half+2.-.125)in.push_back(n);if(in.empty())continue;
                if(!lead||in.size()<3||std::fmod(half,4.)<1.){out.insert(out.end(),in.begin(),in.end());continue;}   // the first half of each bar keeps the take's figure
                // in the drop the band is full: the second half keeps the figure's eighths (its 16ths leave), not one held chord
                if(p.sections[(size_t)si].type==Section::drop){for(const auto& n:in){const double r=std::fmod(n.start+1./48.,.5);if(r<1./12.)out.push_back(n);}continue;}
                const double first=in.front().start;for(const auto& n:in)if(n.start-first<1./24.){Note x=n;x.length=std::max(.25,std::min(len,half+2.)-x.start-.05);x.velocity=std::max(1,x.velocity-8);out.push_back(x);}}}
        if(out.size()>=4){c.notes=std::move(out);tidyNotes(c,len);}}}
    for(int ti:{2,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||(ti==3&&p.settings.guitarLead)||(ti==2&&!pad))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){if(!fresh(ti,(int)ci))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.notes.empty())continue;const double at=p.clipStart(ti,(int)ci);
            const int si=p.sectionAtBeat(at+.01);if(si<0||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))continue;const double len=p.clipLength(ti,(int)ci);
            if(ti==3){for(auto& n:c.notes)while(n.pitch>72&&n.pitch-12>=48&&std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==n.pitch-12&&std::abs(o.start-n.start)<1./16.;}))n.pitch-=12;}
            else{std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::vector<Note> out;std::vector<int> prev;const auto h=activeHarmony(p,si);
                for(size_t i=0;i<c.notes.size();){size_t j=i;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<1./24.)++j;
                    if(j-i<3){for(size_t k=i;k<j;++k){Note n=c.notes[k];while(n.pitch>67&&n.pitch-12>=48)n.pitch-=12;out.push_back(n);}i=j;continue;}
                    const auto ch=chordAtBeat(h,at+c.notes[i].start+.01);std::vector<int> pcs{ch.rootPc,(ch.rootPc+(ch.third>=0?ch.third:4))%12,(ch.rootPc+(ch.seventh>0?ch.seventh:ch.fifth>=0?ch.fifth:7))%12};
                    int vel=0;double length=0;for(size_t k=i;k<j;++k){vel+=c.notes[k].velocity;length=std::max(length,c.notes[k].length);}vel/=(int)(j-i);
                    std::vector<int> voice;for(size_t v=0;v<pcs.size();++v){const int ref=prev.size()==pcs.size()?prev[v]:55+(int)v*4;int best=-1;
                        for(int q=48;q<=67;++q)if(q%12==pcs[v]%12&&std::find(voice.begin(),voice.end(),q)==voice.end()&&(best<0||std::abs(q-ref)<std::abs(best-ref)))best=q;if(best>=0)voice.push_back(best);}
                    std::stable_sort(voice.begin(),voice.end());prev=voice;for(int q:voice){Note n=c.notes[i];n.pitch=q;n.velocity=vel;n.length=length;out.push_back(n);}
                    i=j;}
                c.notes=std::move(out);}
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);c.notes.erase(std::unique(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.pitch==b.pitch&&std::abs(a.start-b.start)<1./24.;}),c.notes.end());tidyNotes(c,len);}}
}
// The Lift's guitar never runs busier than the drop's: its 16ths, under a drop where the guitar holds or rests, made
// the drop sound emptier than the bars before it. Off-8th notes leave first, then off-beat ones, until the Lift's
// busiest bar is no fuller than the drop's average bar.
static void liftUnderDrop(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<4)return;auto& t=p.tracks[3];if(t.locked||p.settings.guitarLead)return;
    for(int si=0;si+1<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::buildup||p.sections[(size_t)si+1].type!=Section::drop)continue;
        const double begin=p.sectionStart(si),finish=p.sectionStart(si+1),d1=std::min(finish+32.,finish+p.sections[(size_t)si+1].bars*4.);int dropN=0;
        for(size_t ci=0;ci<t.clips.size();++ci){const double cs=p.clipStart(3,(int)ci);for(const auto& q:t.clips[ci].notes)if(cs+q.start>=finish-1e-6&&cs+q.start<d1-1e-6)++dropN;}
        const double cap=std::max(4.,dropN/std::max(1.,(d1-finish)/4.));
        for(size_t ci=0;ci<t.clips.size();++ci){if(!fresh(3,(int)ci))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0)continue;const double at=p.clipStart(3,(int)ci),len=p.clipLength(3,(int)ci);if(at>=finish||at+len<=begin)continue;
            for(int level=0;level<2;++level){std::map<int,int> perBar;for(const auto& q:c.notes){const double b=at+q.start;if(b>=begin&&b<finish)perBar[(int)((b-begin)/4)]++;}
                int busiest=0;for(auto& [k,v]:perBar)busiest=std::max(busiest,v);if(busiest<=cap)break;const double grid=level==0?.5:1.;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& q){const double b=at+q.start;if(b<begin||b>=finish)return false;const double r=std::fmod(b-begin+1./32.,grid);return r>1./16.;}),c.notes.end());}
            tidyNotes(c,len);}}
}
// Keep the attack on the clave or percussion accent. On a repeated
// voicing let the other hand answer inside the same harmonic slot.
static void interlockKeys(Clip& clip,const Project& p,int ci,int si,
                          const std::vector<size_t>& attacks){
    const bool latin=p.settings.genre==latinHouseGenre;
    const int partner=latin?1:4+int(fgd::Lane::conga); // tumbao or conga
    if(partner>=int(p.tracks.size()))return;
    const auto& rhythm=p.tracks[partner];
    const double at=p.clipStart(0,ci);
    if(rhythm.mute || rhythm.freeTimeline || ci>=int(rhythm.clips.size()) ||
       std::abs(p.clipStart(partner,ci)-at)>.001)return;
    const auto& part=rhythm.clips[ci];
    if(part.loopLength>0 || part.audioOffset>=0)return;
    std::set<int> hits;
    for(const auto& n:part.notes)hits.insert(int(std::lround(n.start*4)));
    const auto harmony=activeHarmony(p,si);
    const auto& keys=p.tracks[0];
    const double swing=takeFeel(keys.engine.swing,clip.feel[1],p.settings.swing)/12.;
    auto& notes=clip.notes;
    int last=-1;
    for(size_t i=1;i+2<attacks.size();++i){
        const auto first=attacks[i],end=attacks[i+1];
        const int step=int(std::lround(notes[first].start*4));
        const int bar=step/16;
        if(bar<2 || bar/2==last || step%16==0)continue;
        // A conga just ahead of the stab can also open a call, provided
        // the next stroke frames the reply rather than doubling it.
        if(!hits.count(step) && (latin || !hits.count(step-1) ||
           (!hits.count(step+3) && !hits.count(step+4))))continue;
        if(end-first<(latin?4u:3u))continue;
        // An approaching percussion stroke can invite a shorter answer.
        // Leave the last eighth free for the arranger's chord anticipation.
        const int gap=latin ? (hits.count(step+1)?2:1) : (hits.count(step+2)?1:2);
        if(hits.count(step+gap) || (step+gap)%16>=14 || (step+gap)/16!=bar)continue;
        const double reply=(step+gap)*.25+((step+gap)%2?swing:0.);
        if(notes[end].start-reply<.22)continue;
        const auto a=chordAtBeat(harmony,at+step*.25+.01);
        const auto b=chordAtBeat(harmony,at+reply+.01);
        if(a.rootPc!=b.rootPc || a.third!=b.third || a.fifth!=b.fifth || a.seventh!=b.seventh)continue;
        std::set<int> previous,current;
        for(auto j=attacks[i-1];j<first;++j)previous.insert(notes[j].pitch);
        for(auto j=first;j<end;++j)current.insert(notes[j].pitch);
        if((latin && previous!=current) || current.size()!=end-first)continue;
        // Montuno: answer with doubled octaves. Afro: exchange the
        // inside voices with the drums while the outer voices stay.
        std::vector<size_t> response;
        for(auto j=first;j<end;++j){
            const auto pitch=notes[j].pitch;
            if(latin?current.count(pitch-12)!=0:previous.count(pitch) && pitch>*current.begin() && pitch<*current.rbegin())
                response.push_back(j);
        }
        if(response.empty() || response.size()>end-first-2)continue;
        if(latin && notes[attacks[i-1]].start+2.<notes[first].start)continue;
        for(auto j:response){
            notes[j].start=reply;
            notes[j].length=std::min(notes[j].length,notes[end].start-reply-.04);
        }
        last=bar/2;
    }
    if(last>=0)tidyNotes(clip,p.clipLength(0,ci));
}

// On the return of a sustained break, let the upper voice answer the
// held harmony. Both attacks must already be in the written chord.
static void breakKeys(Clip& clip,Genre genre){
    auto& notes=clip.notes;
    using Chord=std::map<int,size_t>;
    std::map<int,Chord> bars;
    for(size_t i=0;i<notes.size();++i){
        const auto& n=notes[i];
        const int bar=int(std::lround(n.start/4));
        if(std::abs(n.start-bar*4.)>.06 || n.length<3.25 || n.length>4 ||
           !bars[bar].emplace(n.pitch,i).second)return;
    }
    auto same=[](const Chord& a,const Chord& b){
        return a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
            [](auto x,auto y){return x.first==y.first;});
    };
    bool changed=false;
    for(const auto& [bar,chord]:bars){
        if(bar<8 || bar%2==0 || chord.size()<3 || !bars.count(bar-1) ||
           !bars.count(bar-8) || !same(chord,bars.at(bar-1)) || !same(chord,bars.at(bar-8)))continue;
        const int top=chord.rbegin()->first;
        const auto turn=mix(clip.seed+unsigned(bar/4));
        if(bar%4!=((turn&1)?1:3))continue;
        for(auto it=chord.rbegin();it!=chord.rend();++it){
            const int gap=top-it->first;
            if(gap && !(genre==Genre::ninetiesHouse && gap==12) &&
               !(genre==Genre::danceStabs && gap<=5 && chord.size()>=4))continue;
            auto& note=notes[it->second];
            double offset=genre==Genre::ukGarage ? .75 : 1.5;
            if(genre==Genre::ninetiesHouse)offset=gap ? .5 : 1.;
            if(genre==Genre::danceStabs && (turn&2))offset=2.5;
            note.start+=offset;
            note.length-=offset;
            changed=true;
        }
    }
    if(changed)std::stable_sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
}

// When the lead leaves a bar free, let the Rhodes finish a repeated
// upper dyad against the held lower chord, before the next pickup.
static void finishKeysPhrase(Clip& clip,const Project& p,int ci){
    const auto& lead=p.tracks[leadTrack];
    const double at=p.clipStart(0,ci);
    if(lead.mute || lead.freeTimeline || ci>=int(lead.clips.size()) ||
       lead.clips[ci].audioOffset>=0 || lead.clips[ci].loopLength>0 ||
       std::abs(p.clipStart(leadTrack,ci)-at)>.001)return;
    const auto harmony=activeHarmony(p,ci);
    auto& notes=clip.notes;
    for(size_t i=1;i<notes.size();){
        const double start=notes[i].start;
        const size_t first=i++;
        while(i<notes.size() && notes[i].start-start<.09)++i;
        const double beat=std::fmod(start+.06,16.)-.06;
        if(beat<13.9 || beat>15.05 || i-first<3 || start+1.>p.clipLength(0,ci)+.06 ||
           notes[first-1].start>start-.22 || (i<notes.size() && notes[i].start<start+1.))continue;
        if(std::any_of(lead.clips[ci].notes.begin(),lead.clips[ci].notes.end(),
            [&](const Note& n){return n.start<start+1. && n.start+n.length>start-1.;}))continue;
        const auto ch=chordAtBeat(harmony,at+start+.001);
        const auto reply=chordAtBeat(harmony,at+notes[i-1].start+.51);
        if(ch.rootPc!=reply.rootPc || ch.third!=reply.third || ch.fifth!=reply.fifth)continue;
        std::set<int> previous;
        for(size_t j=first;j>0 && notes[first-1].start-notes[j-1].start<.09;--j)
            previous.insert(notes[j-1].pitch);
        size_t split=i;
        while(split>first+2 && previous.count(notes[split-1].pitch) &&
              notes[split-1].length>=.85 && notes[split-1].pitch>notes[first+1].pitch)--split;
        if(split==i || notes[first].length<.85 || notes[first+1].length<.85)continue;
        for(size_t j=split;j<i;++j){
            notes[j].start+=.5;
            notes[j].length-=.5;
        }
    }
}

// On a repeated comping chord, let one hand approach the next
// voicing by inversion. Keep the riff's first attack and pitch classes.
static void connectPianoReply(Clip& clip,const Project& p,int ci){
    const auto genre=Genre(p.settings.genre);
    const auto& keys=p.tracks[0];
    if(keys.freeTimeline || keys.engine.pattern==sgk::userPatternIndex() || keys.instrument=="sample" ||
       p.settings.vocalsPresent || clip.audioOffset>=0 || clip.notes.empty())return;
    const double at=p.clipStart(0,ci);
    const int si=p.sectionAtBeat(at+.01);
    if(si<0)return;
    const auto type=p.sections[si].type;
    if(type==Section::breakdown && p.sections[si].bars>=16 && std::abs(at-p.sectionStart(si))<.01 &&
       (genre==Genre::ukGarage || genre==Genre::ninetiesHouse || genre==Genre::danceStabs)){
        breakKeys(clip,genre);
        return;
    }
    if(genre==Genre::soulful && type==Section::drop && int(p.tracks.size())>leadTrack){
        finishKeysPhrase(clip,p,ci);
        return;
    }
    if(!isAfroLatinGenre(p.settings.genre) && genre!=Genre::pianoHouse && genre!=Genre::jackinHouse && genre!=Genre::pianoJack)return;
    if(type!=Section::main && type!=Section::drop)return;
    auto& notes=clip.notes;
    std::vector<size_t> attacks;
    for(size_t i=0;i<notes.size();++i)
        if(!i || notes[i].start-notes[attacks.back()].start>=1./24.)attacks.push_back(i);
    attacks.push_back(notes.size());
    if(isAfroLatinGenre(p.settings.genre)){
        interlockKeys(clip,p,ci,si,attacks);
        return;
    }
    auto pitches=[&](size_t k){
        std::set<int> result;
        for(size_t i=attacks[k];i<attacks[k+1];++i)result.insert(notes[i].pitch);
        return result;
    };
    int lastPhrase=-1;
    for(size_t k=attacks.size();k>3;--k){
        const auto i=k-3;
        const int bar=int((at+notes[attacks[i]].start-p.sectionStart(si)+.06)/4.);
        if(bar%4<2 || bar/4==lastPhrase)continue;
        const auto chord=pitches(i);
        if(chord.size()<3 || chord!=pitches(i-1))continue;
        const auto next=pitches(i+1);
        if(next.size()<2 || next==chord)continue;
        const double gap=notes[attacks[i+1]].start-notes[attacks[i]].start;
        if(gap>1.5 || (genre==Genre::jackinHouse && gap>.8))continue;
        const int low=*chord.begin(),high=*chord.rbegin();
        // Prefer the upper line in piano styles and lower replies in Jackin'.
        const int hand=genre==Genre::jackinHouse?-1:1;
        for(int dir:{hand,-hand}){
            const int from=dir>0?low:high, to=from+12*dir;
            const int edge=dir>0?high:low, target=dir>0?*next.rbegin():*next.begin();
            if(to<std::max(52,keys.engine.rangeLow) || to>std::min(84,keys.engine.rangeHigh)
               || (to-edge)*dir<2 || std::abs(to-edge)>5
               || std::abs(to-target)>=std::abs(edge-target))continue;
            const int other=dir>0?*std::next(chord.begin()):*std::next(chord.rbegin());
            const int destination=dir>0?*next.begin():*next.rbegin();
            if(std::abs(other-destination)+std::abs(to-target)
               >std::abs(from-destination)+std::abs(edge-target))continue;
            auto voice=std::find_if(notes.begin()+attacks[i],notes.begin()+attacks[i+1],
                                     [&](const Note& n){return n.pitch==from;});
            if(std::any_of(notes.begin(),notes.end(),[&](const Note& n){
                return n.pitch==to && n.start<voice->start+voice->length
                    && n.start+n.length>voice->start;
            }))continue;
            voice->pitch=to;
            lastPhrase=bar/4;
            break;
        }
    }
    if(lastPhrase>=0)tidyNotes(clip,p.clipLength(0,ci));
}
// Develop only literal eight-bar repeats. Keep the opening and landing.
// Deep turns a short pickup against the pedal; Chill moves the inner
// sustained note of a phrase towards its resolution.
static void developSustainedLead(Clip& clip,const Project& p,int ci){
    const bool deep=p.settings.genre==deepHouseGenre;
    if(!deep && p.settings.genre!=int(Genre::chill))return;
    const auto& track=p.tracks[leadTrack];
    if(track.engine.pattern>=0 || track.freeTimeline || track.instrument=="sample" ||
       p.settings.vocalsPresent || clip.audioOffset>=0 || clip.notes.size()<8)return;
    const double at=p.clipStart(leadTrack,ci);
    const int si=p.sectionAtBeat(at+.01);
    if(si<0)return;
    const auto type=p.sections[si].type;
    if(type!=Section::main && type!=Section::drop && type!=Section::breakdown)return;
    const auto harmony=activeHarmony(p,si);
    auto& notes=clip.notes;
    const auto step=[](const Note& n){return std::lround(n.start*4);};
    auto start=[&](int pos){
        return std::lower_bound(notes.begin(),notes.end(),pos,[&](const Note& n,int s){return step(n)<s;});
    };
    const auto end=std::min(p.clipLength(leadTrack,ci),p.sectionStart(si)+p.sections[si].bars*4.-at);
    for(int pos=128;pos+128<=std::lround(end*4);pos+=128){
        auto first=start(pos),last=start(pos+128),prev=start(pos-128);
        if(last-first<4 || first-prev!=last-first)continue;
        if(!std::equal(prev,first,first,[&](const Note& a,const Note& b){
            return a.pitch==b.pitch && step(a)+128==step(b);
        }))continue;
        // Prefer the existing offbeat answer. If the line stays on a
        // pedal, turn only its interior note and keep the downbeat.
        auto answer=[&](bool pedal){
          for(auto it=last-2;it>first && step(*it)>=pos+64;--it){
            if(deep && (step(*it)%4==0)!=pedal)continue;
            if(pedal && (step(*it)%16==0 || (it-1)->pitch!=it->pitch ||
                         (it+1)->pitch!=it->pitch || step(*(it+1))-step(*(it-1))>16))continue;
            if(!deep && it->length<.5)continue;
            const int left=(it-1)->pitch,right=(it+1)->pitch;
            if(left!=it->pitch && right!=it->pitch)continue;
            const auto ch=chordAtBeat(harmony,at+it->start+.001);
            auto member=[](const auto& chord,int q){
                const int iv=(q-chord.rootPc+12)%12;
                return iv==0 || iv==chord.third || iv==chord.fifth || iv==chord.seventh;
            };
            const auto tail=chordAtBeat(harmony,at+it->start+it->length-.001);
            const int direction=(mix(clip.seed+unsigned(pos))&1)?1:-1;
            for(int distance=2;distance<=5;++distance){
                for(int sign:{direction,-direction}){
                    const int q=it->pitch+sign*distance;
                    if(q<std::max(60,track.engine.rangeLow) || q>std::min(84,track.engine.rangeHigh)
                       || q==left || q==right || std::abs(q-left)>5 || std::abs(q-right)>5
                       || !member(ch,q) || !member(tail,q))continue;
                    it->pitch=q;
                    return true;
                }
            }
          }
          return false;
        };
        if(!answer(false) && deep)answer(true);
    }
}

static void removeFragments(Clip& clip){
    auto& notes=clip.notes;
    notes.erase(std::remove_if(notes.begin(),notes.end(),[](const Note& n){
        return n.length<1./128.;
    }),notes.end());
}

// ONE HOOK PER SONG: the first drop's opening two bars of lead are the song's hook. Every drop opens with both bars.
// Every return states both bars (rests stay rests, a singer's song keeps its own line): moved onto the chords it meets (its
// strong notes to the nearest chord tone, the others to the scale), and in the last of two or more drops an octave
// up when the register allows, the final chorus. The rest of each phrase keeps its development.
static void hookReturn(Project& p,const std::function<bool(int,int)>& fresh,std::vector<HeadNote>* heads=nullptr){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[(size_t)leadTrack];   // Techno and Electro: electronicHook is their one repetition system
    if(t.locked||t.mute||t.instrument=="sample"||t.engine.pattern>=0||t.freeTimeline)return;
    std::vector<int> drops;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop&&p.sections[(size_t)si].bars>=4)drops.push_back(si);
    if(drops.empty())return;
    auto clipAt=[&](double beat)->int{for(size_t ci=0;ci<t.clips.size();++ci){const double a=p.clipStart(leadTrack,(int)ci);if(beat>=a-1e-6&&beat<a+p.clipLength(leadTrack,(int)ci)-1e-6)return (int)ci;}return -1;};
    // the hook is the first drop's first phrase that states it whole: a lead entering late leaves bar one to the band
    double origin=p.sectionStart(drops[0]);
    for(int ph=0;ph*8<p.sections[(size_t)drops[0]].bars;++ph){const double w=p.sectionStart(drops[0])+ph*32.;const int ci=clipAt(w+.01);if(ci<0)break;
        const double a=p.clipStart(leadTrack,ci);int count=0;double head=1e9;for(const auto& n:t.clips[(size_t)ci].notes){const double b=a+n.start-w;if(b>=-1./32.&&b<8-1./32.){++count;head=std::min(head,b);}}
        if(count>=3&&head<2.){origin=w;break;}}
    const int src=clipAt(origin+.01);if(src<0)return;
    const auto& sc=t.clips[(size_t)src];if(sc.loopLength>0||sc.audioOffset>=0)return;
    struct H{double at,len;int pitch,vel;};std::vector<H> hook;const double sat=p.clipStart(leadTrack,src);
    for(const auto& n:sc.notes){const double b=sat+n.start-origin;if(b>=-1./32.&&b<8-1./32.)hook.push_back({b,n.length,n.pitch,n.velocity});}
    if(hook.size()<3)return;std::stable_sort(hook.begin(),hook.end(),[](const H& a,const H& b){return a.at<b.at;});
    int top=0;for(const auto& h:hook)top=std::max(top,h.pitch);
    for(size_t di=0;di<drops.size();++di){const int si=drops[di];const double from=p.sectionStart(si);const int bars=p.sections[(size_t)si].bars;
        const auto harmony=activeHarmony(p,si);const auto& scale=sgk::scaleIntervals(harmony.scale);
        auto inScale=[&](int q){const int pc=((q-harmony.key)%12+12)%12;return std::find(scale.begin(),scale.end(),pc)!=scale.end();};
        auto chordTone=[&](int q,double beat){const auto ch=chordAtBeat(harmony,beat+.01);const int iv=((q-ch.rootPc)%12+12)%12;return iv==0||iv==ch.third||iv==ch.fifth||(ch.seventh>0&&iv==ch.seventh);};
        int lift=0;if(drops.size()>=2&&di+1==drops.size()){int high=top;const int ci=clipAt(from+.01);if(ci>=0){const double at=p.clipStart(leadTrack,ci);for(const auto& n:t.clips[(size_t)ci].notes){const double b=at+n.start;if(b>=from-1./32.&&b<from+bars*4)high=std::max(high,n.pitch);}}
            int octave=0;for(const auto& sp:identity(p).plan)octave=std::max(octave,sp.lift);if(octave&&high+octave<=std::min(91,t.engine.rangeHigh))lift=octave;}   // hypnotic styles keep their register
        std::vector<double> stamped;
        for(int phrase=0;phrase*8+2<=bars;phrase+=2){const double w=from+phrase*32.;   /* the head of every sixteen bars; the phrases between keep their answers */if(di==0&&phrase==0&&!lift)continue;
            // under a singer the hook is subordinate: it returns only where the voice leaves both bars of the head free
            if(p.settings.vocalsPresent&&(sungBar(p,phrase*8,(int)std::lround(w/4.))||sungBar(p,phrase*8+1,(int)std::lround(w/4.)+1)))continue;
            const int ci=clipAt(w+.01);if(ci<0||!fresh(leadTrack,ci))continue;auto& c=t.clips[(size_t)ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;
            const double at=p.clipStart(leadTrack,ci),len=p.clipLength(leadTrack,ci);if(w+8>at+len+1e-6)continue;
            const bool playing=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return at+n.start>=w-1./32.&&at+n.start<w+8-1./32.;});if(!playing)continue;   // a rest stays a rest
            std::vector<Note> was;for(const auto& n:c.notes)if(at+n.start>=w-1./32.&&at+n.start<w+8-1./32.)was.push_back(n);   /* the dynamics are this phrase's own */
            std::vector<Note> reprise;
            const auto originHarmony=activeHarmony(p,drops[0]);
            int answerShift=-1000;
            for(const auto& h:hook){const double b=w+h.at;int q=h.pitch+lift;const bool strong=std::abs(h.at-std::round(h.at))<.05;
                // over the chord the hook was written on, the hook's own notes stay (its passing tones and pickups too)
                const auto then=chordAtBeat(originHarmony,origin+h.at+.01),now=chordAtBeat(harmony,b+.01);
                const bool sameChord=originHarmony.key==harmony.key&&originHarmony.scale==harmony.scale&&then.rootPc==now.rootPc&&then.third==now.third&&then.fifth==now.fifth&&then.seventh==now.seventh;
                // THE ANSWER IS ANCHORED, NOT RESOLVED NOTE BY NOTE: its first note settles on the chord it meets, the others
                // keep their intervals from it (the two-bar signature's second bar is heard as the same line); only a note that
                // the anchor's move takes out of the key, or a strong one left a semitone over a chord tone, steps aside
                const bool inAnswer=h.at>=4.-1./32.;
                if(inAnswer&&answerShift==-1000){int d=0;if(!sameChord&&(strong?!chordTone(q,b):!inScale(q))){for(int k=1;k<=3;++k){if(strong?chordTone(q-k,b):inScale(q-k)){d=-k;break;}if(strong?chordTone(q+k,b):inScale(q+k)){d=k;break;}}}answerShift=d;}
                if(inAnswer){q+=answerShift;if(!sameChord&&(!inScale(q)||(strong&&!chordTone(q,b)&&chordTone(q-1,b)))){for(int k=1;k<=2;++k){if(inScale(q-k)&&(!strong||chordTone(q-k,b)||!chordTone(q-k-1,b))){q-=k;break;}if(inScale(q+k)){q+=k;break;}}}}
                else if(!sameChord&&(strong?!chordTone(q,b):!inScale(q))){for(int k=1;k<=3;++k){if(strong?chordTone(q-k,b):inScale(q-k)){q-=k;break;}if(strong?chordTone(q+k,b):inScale(q+k)){q+=k;break;}}}
                Note n;n.start=std::max(0.,b-at);n.length=std::max(.05,std::min(h.len,w+8-b-1./64.));n.pitch=std::clamp(q,0,127);const Note* near=&was.front();for(const auto& o:was)if(std::abs(o.start-n.start)<std::abs(near->start-n.start))near=&o;n.velocity=std::clamp(near->velocity+(lift?6:0),1,127);n.lane=0;reprise.push_back(n);}
            // ONE RECALL POLICY: every recall brings back both bars, the head and its answer (the two-bar signature); the
            // development lives in the inner statements, never in the recall. (An internal recall once kept a played
            // answer instead of the song's; that exception is off.)
            constexpr bool keepPlayedAnswer=false;
            if(keepPlayedAnswer && phrase>0 && !isElectronicGenre(p.settings.genre)){
                const auto second=[&](const Note& n){return at+n.start>=w+4.-1./32.;};
                const auto split=std::find_if(reprise.begin(),reprise.end(),second);
                const auto reply=std::find_if(was.begin(),was.end(),second);
                if(split!=reprise.begin() && split!=reprise.end() && was.end()-reply>=2 &&
                   std::abs((split-1)->pitch-(reply->pitch+lift))<=7){
                    const auto repeats=[&](const Note& n){return n.pitch==reply->pitch;};
                    const auto wide=[](const Note& a,const Note& b){return std::abs(a.pitch-b.pitch)>7;};
                    const auto next=std::find_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return at+n.start>=w+8-1./32.;});
                    const bool smoothExit=next==c.notes.end() || next->start-was.back().start>1. ||
                        std::abs(next->pitch-was.back().pitch-lift)<=7;
                    const auto sameAttack=[&](const Note& a,const Note& b){
                        return a.pitch-split->pitch==b.pitch-reply->pitch && std::lround(a.start*4)==std::lround(b.start*4);
                    };
                    if(smoothExit && !std::all_of(reply,was.end(),repeats) &&
                       std::adjacent_find(reply,was.end(),wide)==was.end() &&
                       !std::equal(split,reprise.end(),reply,was.end(),sameAttack)){
                        reprise.erase(split,reprise.end());
                        for(auto it=reply;it!=was.end();++it){
                            auto n=*it;
                            n.pitch+=lift;
                            reprise.push_back(n);
                        }
                    }
                }
            }
            // the recall's answer never comes back note for note: when its second bar is the opening's own, the answer
            // turns (its notes after the first move to the chord's next tone above, below at the ceiling; the head stays the head)
            constexpr bool turnRepeatedAnswer=false;   // off: it made every other recall another answer (one recall policy)
            if(turnRepeatedAnswer&&phrase>0&&!isElectronicGenre(p.settings.genre)){
                std::vector<Note*> answer;for(auto& n:reprise)if(at+n.start>=w+4.-1./32.)answer.push_back(&n);
                // the answer sixteen bars before (or the opening's, at the section's first recall)
                std::vector<std::pair<long,int>> before,now;const double back=w-64>=from-1./32.?w-64:origin;
                for(size_t k=0;k<t.clips.size();++k){const double a2=p.clipStart(leadTrack,(int)k);for(const auto& n:t.clips[k].notes){const double b=a2+n.start;if(b>=back+4-1./32.&&b<back+8-1./32.)before.push_back({std::lround((b-back)*4),n.pitch+(back==origin?lift:0)});}}
                for(auto* n:answer)now.push_back({std::lround((at+n->start-w)*4),n->pitch});std::sort(before.begin(),before.end());std::sort(now.begin(),now.end());
                const bool same=answer.size()>=2&&now==before;
                if(same)for(size_t k=1;k<answer.size();++k){auto& n=*answer[k];const int roof=std::min(91,t.engine.rangeHigh);int q=-1;for(int d=1;d<=7&&q<0;++d)if(n.pitch+d<=roof&&chordTone(n.pitch+d,at+n.start))q=n.pitch+d;for(int d=1;d<=5&&q<0;++d)if(chordTone(n.pitch-d,at+n.start))q=n.pitch-d;if(q>=0)n.pitch=q;}}
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return at+n.start>=w-1./32.&&at+n.start<w+8-1./32.;}),c.notes.end());
            c.notes.insert(c.notes.end(),reprise.begin(),reprise.end());
            std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
            for(size_t k=0;k+1<c.notes.size();++k)if(c.notes[k].start+c.notes[k].length>c.notes[k+1].start)c.notes[k].length=std::max(.05,c.notes[k+1].start-c.notes[k].start-1./64.);
            // the head guard keeps this recall's answer as stamped (the song's answer), not the one leadHook first composed
            // for this statement; the head stays the one it guards everywhere
            if(heads){const double lo=w-at-1./32.,hi=w-at+8-1./32.;auto first=std::find_if(heads->begin(),heads->end(),[&](const HeadNote& h){return h.ci==ci&&h.start>=lo&&h.start<hi;});
                if(first!=heads->end()){const int statement=first->statement;
                    heads->erase(std::remove_if(heads->begin(),heads->end(),[&](const HeadNote& h){return h.ci==ci&&h.statement==statement&&h.answer;}),heads->end());
                    auto last=heads->begin();for(auto it=heads->begin();it!=heads->end();++it)if(it->ci==ci&&it->statement==statement)last=it+1;
                    std::vector<HeadNote> reply;for(const auto& n:reprise)if(at+n.start>=w+4.-1./32.)reply.push_back({ci,n.start,n.length,n.pitch,statement,true});
                    if(last!=heads->begin())heads->insert(last,reply.begin(),reply.end());}}
            stamped.push_back(w);tidyNotes(c,len);}
        if(lift){const int ci=clipAt(from+.01);if(ci>=0&&fresh(leadTrack,ci)&&!t.clips[(size_t)ci].locked){auto& c=t.clips[(size_t)ci];const double at=p.clipStart(leadTrack,ci);   /* the whole last chorus sits higher */
            for(auto& n:c.notes){const double b=at+n.start;if(b<from-1./32.||b>=from+bars*4-1./32.)continue;bool inHook=false;for(double w:stamped)inHook=inHook||(b>=w-1./32.&&b<w+8-1./32.);if(!inHook)n.pitch+=12;}}}}
    // THE HOOK TEASED: in the break before every drop after the first, the lead plays only the hook's first gesture
    // (its first two beats, softer, on the break's chords) two bars before the drop, then leaves the silence to the
    // build: the listener hears the promise, the drop keeps it.
    std::vector<H> head;for(const auto& h:hook)if(h.at<2-1./32.)head.push_back(h);
    if(head.size()>=2)for(size_t di=1;di<drops.size();++di){const int si=drops[di]-1;if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if((type!=Section::breakdown&&type!=Section::buildup)||p.sections[(size_t)si].bars<4)continue;
        const double w=p.sectionStart(si+1)-8.;if(p.settings.vocalsPresent&&sungBar(p,(int)std::lround((w-p.sectionStart(si))/4.),(int)std::lround(w/4.)))continue;   // under a singer: only into a free bar
        const int ci=clipAt(w+.01);if(ci<0||!fresh(leadTrack,ci))continue;auto& c=t.clips[(size_t)ci];
        if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(leadTrack,ci),len=p.clipLength(leadTrack,ci);if(w+4>at+len+1e-6||w<at-1e-6)continue;
        // the break's line ends here: its last two bars give way to the promise (a note held into them stops at their start)
        c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=w-1./32.&&b<w+8-1./32.;}),c.notes.end());
        for(auto& n:c.notes){const double b=at+n.start;if(b<w&&b+n.length>w)n.length=std::max(.05,w-b-1./32.);}
        const auto harmony=activeHarmony(p,si);const auto& scale=sgk::scaleIntervals(harmony.scale);
        auto inScale=[&](int q){const int pc=((q-harmony.key)%12+12)%12;return std::find(scale.begin(),scale.end(),pc)!=scale.end();};
        auto chordTone=[&](int q,double beat){const auto ch=chordAtBeat(harmony,beat+.01);const int iv=((q-ch.rootPc)%12+12)%12;return iv==0||iv==ch.third||iv==ch.fifth||(ch.seventh>0&&iv==ch.seventh);};
        for(const auto& h:head){const double b=w+h.at;int q=h.pitch;const bool strong=std::abs(h.at-std::round(h.at))<.05;
            if(strong?!chordTone(q,b):!inScale(q)){for(int k=1;k<=3;++k){if(strong?chordTone(q-k,b):inScale(q-k)){q-=k;break;}if(strong?chordTone(q+k,b):inScale(q+k)){q+=k;break;}}}
            Note n;n.start=std::max(0.,b-at);n.length=std::max(.05,std::min(h.len,w+2-b-1./64.));n.pitch=std::clamp(q,0,127);n.velocity=std::clamp(h.vel-14,1,127);n.lane=0;c.notes.push_back(n);}
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});tidyNotes(c,len);}
}
// The last word on harmony: two band parts never hold a semitone (or a minor ninth) against each other for half a beat
// or more. The protagonist keeps its note (lead, then keys, then guitar, then strings); the other part lets that one
// note of its chord go, when the chord keeps two others. Read on the 16th grid, so NEW FEEL timing never decides it.
// THE DROP IS THE FULLER SECTION, by what plays: counted in attacks (every voice struck together is one, per part, on
// the 16th grid), every generated part but the FX. Every drop fills: the guitar answers a short chord after an empty 8th
// with the same chord an 8th later, and most chords the drop's keys, guitar or pad hold over a beat or more are struck
// again on the off-beat 8th (the held chord pushed, softer), each decided on its own 16th; then, when the drops still do
// not lead the verses by a little, the verses' keys, guitar and pad let go of ornaments for the rest:
// single notes off the 8th grid first, then single off-beat 8ths, never a beat, a chord or a bass note, half of a
// take at most. Decided per absolute 16th from the song seed; only the takes this generation wrote. Techno and Electro
// too (their band is the electronic generator's).
static void verseRoom(Project& p,const std::function<bool(int,int)>& fresh){
    auto perBar=[&](Section type){double a=0,bars=0;for(int si=0;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=type)continue;bars+=p.sections[(size_t)si].bars;const double s0=p.sectionStart(si),s1=s0+p.sections[(size_t)si].bars*4.;
        for(int ti=0;ti<(int)p.tracks.size()&&ti<trackCount;++ti){if(ti==16||p.tracks[(size_t)ti].mute)continue;const auto& t=p.tracks[(size_t)ti];std::set<long> on;
            for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(b>=s0-1e-6&&b<s1-1e-6)on.insert(std::lround(b*4));}}a+=(double)on.size();}}
        return bars>0?a/bars:0.;};
    double verse=perBar(Section::main),drop=perBar(Section::drop);if(verse<=0||drop<=0)return;
    const auto seed=identity(p).seed;
    {   // THE DROP FILLS: chords struck again on the off-beat 8th. Held chords first (their re-strike carries the rest of the
        // note), then the short ones (a rhythmic answer, an 8th long) in the keys and guitar. A push never crosses a chord
        // change (the chord it repeats is the chord of the moment) and never makes a third melodic part on its 16th (the
        // interlock's ceiling, which ran before: this pass stays inside it)
        double dropBars=0;for(const auto& sec:p.sections)if(sec.type==Section::drop)dropBars+=sec.bars;
        // the held chords pushed: a share of them per song, each decided on its own 16th (no running budget: a regenerated
        // take decides as the whole song did)
        // the share is the style's (stable whatever is regenerated): Deep and Chill leave their drops' held chords to breathe
        // and answer nothing; the dense grooves (Jackin', Garage, Disco, the electronic ones) push a few; the others most
        const auto genre=(Genre)normaliseGenre(p.settings.genre);
        const bool breathes=genre==Genre::deepHouse||genre==Genre::chill;
        const unsigned baseShare=breathes?0U:(genre==Genre::jackinHouse||genre==Genre::pianoJack||genre==Genre::ukGarage||genre==Genre::discoHouse||isElectronicGenre(p.settings.genre))?450U:850U;(void)dropBars;
        // PROPORTIONED TO THE PLANNED GAP: the plan writes how full each verse plays (its density); the fuller the verses are
        // planned, the smaller the gap to the drop and the more of its held chords the drop pushes (a sparse verse needs
        // less). Read from the plan only, never from the parts as they stand: every scope decides alike
        double planned=0;int verses=0;{const auto& id=identity(p);for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::main){planned+=id.at(k).density;++verses;}}
        const double factor=verses?std::clamp(.7+1.5*(planned/verses-.75),.7,1.15):1.;
        const unsigned heldShare=(unsigned)std::min(1000.,std::round(baseShare*factor));
        std::map<long,int> melodic;   // melodic parts attacking each absolute 16th
        for(int ti:{0,2,3,leadTrack}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].mute)continue;const auto& t=p.tracks[(size_t)ti];
            for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);std::set<long> on;for(const auto& n:t.clips[ci].notes)on.insert(std::lround((at+n.start)*4));for(long k:on)++melodic[k];}}
        // The short chords' answers come first and are all written, in every drop (a drop's own rhythm: a count that
        // depended on the song's budget would differ when one section is regenerated); the held chords then close the gap
        for(int round:{1,0}){
        for(int ti:{0,3,2}){if(ti>=(int)p.tracks.size()||(round==1&&(ti==0||breathes)))continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample")continue;
            for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);
                const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::drop)continue;const auto harmony=activeHarmony(p,si);
                std::map<long,std::vector<size_t>> onsets;for(size_t j=0;j<c.notes.size();++j)onsets[std::lround(c.notes[j].start*4)].push_back(j);
                std::vector<std::pair<unsigned,long>> push;
                for(const auto& [k,idx]:onsets){if(k%2!=0)continue;double shortest=1e9;for(size_t j:idx)shortest=std::min(shortest,c.notes[j].length);
                    const bool held=shortest>=1.-1e-6;if(round==0?!held:(held||shortest<.2||idx.size()<2||onsets.count(k-1)||onsets.count(k-2)))continue;   // a short chord after an empty 8th: its answer (struck right after it) is never answered again
                    if(onsets.count(k+1)||onsets.count(k+2)||(round==1&&onsets.count(k+3))||k*.25+.5>=len-.25)continue;
                    const double b=at+k*.25;const auto now=chordAtBeat(harmony,b+.01),then=chordAtBeat(harmony,b+.51);if(now.rootPc!=then.rootPc||now.third!=then.third)continue;
                    if(melodic[std::lround((b+.5)*4)]>=2)continue;
                    push.push_back({(unsigned)(mix(seed^0x3243f6a9U^(std::uint32_t)std::llround(b*4)*0x9e3779b1U^(std::uint32_t)ti*0x85ebca6bU)%1000),k});}
                std::stable_sort(push.begin(),push.end());std::vector<Note> added;
                for(const auto& e:push){if(round==0&&e.first>=heldShare)continue;const long step=std::lround((at+e.second*.25+.5)*4);if(melodic[step]>=2)continue;
                    for(size_t j:onsets[e.second]){auto& n=c.notes[j];Note r=n;r.start=n.start+.5;r.velocity=std::max(1,n.velocity-12);
                        if(round==0){r.length=n.length-.5;n.length=.5-1./64.;}else{double next=1e9;for(const auto& o:c.notes)if(o.start>r.start+1e-6)next=std::min(next,o.start);r.length=std::max(.05,std::min(.5-1./64.,next-r.start-1./64.));r.velocity=std::max(1,n.velocity-16);n.length=std::min(n.length,.5-1./64.);}
                        added.push_back(r);}
                    ++melodic[step];}
                if(!added.empty()){c.notes.insert(c.notes.end(),added.begin(),added.end());std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}}}}
        drop=perBar(Section::drop);}
    // then the verses let go, a little at a time and measured after each step (at most six, a third of a take each), until
    // the drops lead them
    // (three hundredths above the declared target: the turn and the theme are written after this and give the verses a little back)
    const double target=identity(p).dropTarget+.03;
    for(int step=0;step<6;++step){verse=perBar(Section::main);drop=perBar(Section::drop);if(verse<=0||verse*target<=drop)return;   // verified after every step, until the target holds
    const double share=std::min(1.,(verse*target-drop)/verse);   // the part of the verse's attacks to let go, spread over its band takes
    for(int ti:{0,3,2}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample")continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<8||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);
            const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
            // the take's attacks (every voice struck together is one), off the beat: the 16ths first, then the off-beat 8ths
            std::map<long,std::vector<size_t>> onsets;for(size_t j=0;j<c.notes.size();++j)onsets[std::lround(c.notes[j].start*12)].push_back(j);
            std::vector<std::pair<unsigned,long>> leave;
            for(const auto& [k,idx]:onsets){const double b=at+k/12.;const double inBeat=std::fmod(b+1./32.,1.);if(inBeat<1./16.)continue;const bool offEighth=std::fmod(b+1./32.,.5)>1./16.;
                const auto roll=mix(seed^0x6a09e667U^(std::uint32_t)std::llround(b*4)*0x9e3779b1U^(std::uint32_t)ti*0x85ebca6bU)%1000;leave.push_back({(offEighth?0U:1000U)+roll,k});}
            std::stable_sort(leave.begin(),leave.end());const size_t want=std::min(onsets.size()/3,(size_t)std::lround(onsets.size()*share*1.6));
            std::vector<char> out(c.notes.size(),0);size_t gone=0;for(const auto& e:leave){if(gone>=want)break;for(size_t j:onsets[e.second])out[j]=1;++gone;}
            if(!gone)continue;std::vector<Note> kept;for(size_t j=0;j<c.notes.size();++j)if(!out[j])kept.push_back(c.notes[j]);c.notes=std::move(kept);}}}}
static void bandDeclash(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;
    struct Ev{double a,b;int pitch,rank,ti;size_t ci,ni;};std::vector<Ev> ev;
    const int order[4]{leadTrack,0,3,2};
    for(int r=0;r<4;++r){const int ti=order[r];const auto& t=p.tracks[(size_t)ti];if(t.mute)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){const auto& c=t.clips[ci];if(c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(ti,(int)ci);
            for(size_t ni=0;ni<c.notes.size();++ni){const auto& n=c.notes[ni];if(n.velocity<=0)continue;const double a=std::round((at+n.start)*16)/16.,b=std::round((at+n.start+n.length)*16)/16.;ev.push_back({a,b,n.pitch,r,ti,ci,ni});}}}
    std::stable_sort(ev.begin(),ev.end(),[](const Ev& x,const Ev& y){return x.a<y.a||(x.a==y.a&&x.rank<y.rank);});
    std::set<std::tuple<int,size_t,size_t>> gone;std::set<std::pair<int,size_t>> touched;
    auto chordRoom=[&](const Ev& e){const auto& c=p.tracks[(size_t)e.ti].clips[e.ci];const double s=c.notes[e.ni].start;int others=0;
        for(size_t k=0;k<c.notes.size();++k)if(k!=e.ni&&c.notes[k].velocity>0&&!gone.count({e.ti,e.ci,k})&&std::abs(c.notes[k].start-s)<1./16.)++others;return others>=2;};
    for(size_t i=0;i<ev.size();++i)for(size_t j=i+1;j<ev.size()&&ev[j].a<ev[i].b;++j){const auto& x=ev[i];const auto& y=ev[j];
        if(x.ti==y.ti||gone.count({x.ti,x.ci,x.ni})||gone.count({y.ti,y.ci,y.ni})||std::min(x.b,y.b)-y.a<.5)continue;
        const int lo=std::min(x.pitch,y.pitch),hi=std::max(x.pitch,y.pitch);if(hi==lo||(hi-lo)%12!=1)continue;
        const Ev& v=x.rank>y.rank?x:y;const Ev& keeper=x.rank>y.rank?y:x;
        if(v.ti==leadTrack||p.tracks[(size_t)v.ti].locked||p.tracks[(size_t)v.ti].clips[v.ci].locked||!fresh(v.ti,(int)v.ci))continue;
        if(keeper.a-v.a>=.5){auto& n=p.tracks[(size_t)v.ti].clips[v.ci].notes[v.ni];const double end=keeper.a-p.clipStart(v.ti,(int)v.ci)-1./32.;   /* sounded first: it stops where the other enters */
            if(end>n.start+.1){n.length=std::min(n.length,end-n.start);ev[x.rank>y.rank?i:j].b=keeper.a;touched.insert({v.ti,v.ci});continue;}}
        // A sparse Latin guitar response cannot lose a chord voice. Release
        // its dissonant tone as a short stab against the moving montuno.
        if(!chordRoom(v)){
            if(p.settings.genre==latinHouseGenre && v.ti==3 && keeper.ti==0 &&
               p.tracks[3].engine.pattern<0 && p.tracks[3].instrument!="sample"){
                auto& n=p.tracks[3].clips[v.ci].notes[v.ni];
                n.length=std::min(n.length,.375);
                ev[x.rank>y.rank?i:j].b=v.a+n.length;
            }
            continue;
        }
        gone.insert({v.ti,v.ci,v.ni});touched.insert({v.ti,v.ci});}
    for(const auto& [ti,ci]:touched){auto& c=p.tracks[(size_t)ti].clips[ci];std::vector<Note> keep;for(size_t k=0;k<c.notes.size();++k)if(!gone.count({ti,ci,k}))keep.push_back(c.notes[k]);c.notes=std::move(keep);}
}
// THE SONG'S CLIMAX, one decision per song (from the song seed, so a single part's regeneration agrees): most songs
// reach their peak by addition (the last drop the loudest, the chorus an octave up), some of the club styles' by
// subtraction: the last of two or more drops opens with four bars of drums, bass and the hook alone, and the keys,
// pad and guitar come in on its fifth bar. A drop that has nothing else to hold it (no lead) keeps its band.
// THE HOOK BELONGS TO THE SONG, not to the lead alone: where a chorus phrase leaves its last bar to the band (the lead
// rests there), the keys answer with the hook's head, its first gesture in the keys' top voice, under the lead's register
// and over the chord. Two phrases in three, chosen per song; the singer's songs and the electronic ones keep their own.
// MELODY AGAINST HARMONY: the lead knows when the chord changes. A note struck on a chord change that is not a tone of
// the new chord moves to the nearest one (the target note); and the line ties over some changes on purpose: where the
// note before the change is the fourth or the ninth of the new chord, it is held into the new bar and resolves down by
// step to the third or the root (a 4-3 or 9-8 suspension, prepared and resolved). How many: the section's tension in the
// song plan, chosen by the place in the section, so every chorus suspends where the first did, the hook included.
static void leadCounterpoint(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.instrument=="sample")return;
    const auto plan=identity(p);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),len=p.clipLength(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
        if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;
        const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);const double s0=p.sectionStart(si);const double tension=std::min(1.3,plan.at(si).tension*grammar(p.settings.genre).suspension);   // the style leans on suspensions more or less
        auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});bool changed=false;
        // the bass note sounding at an absolute beat (the last one struck), for contrary motion
        auto bassAt=[&](double beat){int q=0;double latest=-1e9;const auto& bass=p.tracks[1];if(bass.mute)return 0;
            for(size_t bi=0;bi<bass.clips.size();++bi){const double ba=p.clipStart(1,(int)bi);if(beat<ba||beat>=ba+p.clipLength(1,(int)bi))continue;
                for(const auto& bn:bass.clips[bi].notes)if(ba+bn.start<=beat&&ba+bn.start>latest){latest=ba+bn.start;q=bn.pitch;}}return q;};
        // the chord changes inside the take, on the half-beat grid
        std::vector<double> changes;{auto key=[&](double b){const auto ch=chordAtBeat(h,at+b+.01);return ch.rootPc*1000+ch.third*10+ch.fifth;};int prev=key(0);for(double b=.5;b<len-.5;b+=.5){const int k=key(b);if(k!=prev)changes.push_back(b);prev=k;}}
        for(double B:changes){const auto ch=chordAtBeat(h,at+B+.01);
            auto rel=[&](int q){return ((q-ch.rootPc)%12+12)%12;};
            auto chordTone=[&](int q){const int r=rel(q);return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
            size_t k=0;while(k<c.notes.size()&&c.notes[k].start<B-1./12.)++k;
            const bool struck=k<c.notes.size()&&std::abs(c.notes[k].start-B)<1./12.;   /* the take is already played: an 8th-triplet of tolerance, wider than any humanize */if(!struck)continue;auto& n=c.notes[k];
            // a pedal: the note before the change is a tone of the new chord too and the line strikes it again on the
            // change; it is held over instead (the common tone ties the two chords)
            if(k>0&&c.notes[k-1].pitch==n.pitch&&chordTone(n.pitch)&&c.notes[k-1].start+c.notes[k-1].length>=B-.3&&B-c.notes[k-1].start<=4.){
                auto& held=c.notes[k-1];held.length=n.start+n.length-held.start;n.velocity=0;changed=true;continue;}
            const int third=ch.third>=0?ch.third%12:4;
            // a prepared suspension: the note before rings into the change when it is the new chord's 4th or 9th
            if(k>0&&n.length>=.75){auto& prev=c.notes[k-1];const int r=rel(prev.pitch);const bool fourth=r==5&&third!=5,ninth=r==2;
                const bool joined=prev.start+prev.length>=B-.3&&B-prev.start<=4.;
                const auto roll=mix(plan.seed^0x3c6ef372U^(std::uint32_t)std::llround((at+B-s0)*4)*0x9e3779b1U^(std::uint32_t)type*0x85ebca6bU)%1000;
                if((fourth||ninth)&&joined&&roll<(unsigned)(tension*700)&&inScale(prev.pitch)){
                    const double d=n.length>=1.5?1.:.5;const int target=fourth?prev.pitch-(5-third):prev.pitch-2;
                    if(chordTone(target)&&inScale(target)){prev.length=B+d-prev.start-1./64.;n.start=B+d;n.length-=d;n.pitch=target;changed=true;continue;}}}
            // a suspension already written on the change resolves inside the chord
            if(n.length>=1.5&&(rel(n.pitch)==5||rel(n.pitch)==2)&&third!=5){const int target=rel(n.pitch)==5?n.pitch-(5-third):n.pitch-2;
                if(chordTone(target)&&inScale(target)){Note r=n;r.start=n.start+1;r.length=n.length-1;r.pitch=target;r.velocity=std::max(1,n.velocity-8);n.length=1-1./64.;c.notes.push_back(r);changed=true;continue;}}
            bool guided=false;
            // the target note: struck on the change, it belongs to the new chord. Of the chord tones a step or two away the
            // line takes first a tone the two chords share (the common tone binds the change), then the one moving against
            // the bass (contrary motion), then the nearest
            if(!chordTone(n.pitch)&&n.length>=.25){const auto old=chordAtBeat(h,at+B-.25);
                auto oldTone=[&](int q){const int r=((q-old.rootPc)%12+12)%12;return r==0||r==old.third%12||r==old.fifth%12||(old.seventh>0&&r==old.seventh%12);};
                const int bassMove=bassAt(at+B+.01)-bassAt(at+B-.26);const int from=k>0?c.notes[k-1].pitch:n.pitch;
                int best=-1,score=1<<20;for(int d:{-1,1,-2,2}){const int q=n.pitch+d;if(!chordTone(q)||!inScale(q))continue;
                    const int moved=q-from;const int sc=std::abs(d)*2-(oldTone(q)?3:0)-(bassMove!=0&&moved!=0&&(bassMove>0)!=(moved>0)?2:0);
                    if(sc<score){score=sc;best=q;}}
                if(best>=0){n.pitch=best;changed=true;}}
            // a long arrival on the change sings the chord's colour: on the root or the fifth it moves to the nearest 3rd or 7th
            // (a third away at most, no leap wider than a fifth from the note before) (one in two, from the song's seed), so the line names the harmony instead of doubling the bass
            // in the drop too, outside the hook's two bars that open each phrase (the head guard keeps those as written)
            else if(chordTone(n.pitch)&&n.length>=.75&&(rel(n.pitch)==0||rel(n.pitch)==ch.fifth%12)&&(type!=Section::drop||std::fmod(at+B-s0+1e-6,32.)>=8.)){
                const auto roll=mix(plan.seed^0x510e527fU^(std::uint32_t)std::llround((at+B)*4)*0x9e3779b1U)%2;
                if(roll==0)for(int d:{-1,1,-2,2,-3,3,-4,4}){const int q=n.pitch+d,r=rel(q);if((r==ch.third%12||(ch.seventh>0&&r==ch.seventh%12))&&inScale(q)&&q>=t.engine.rangeLow&&q<=t.engine.rangeHigh&&(k==0||std::abs(q-c.notes[k-1].pitch)<=7)){n.pitch=q;changed=true;guided=true;break;}}}
            // an anticipation: some long targets arrive an eighth early, pushed over the barline (pop phrasing); never in
            // the call that opens a drop phrase, never into a note still sounding
            if(!guided&&chordTone(n.pitch)&&n.length>=1.&&k>0&&type!=Section::breakdown&&!p.settings.vocalsPresent){const auto& prev=c.notes[k-1];const double inPhrase=std::fmod(at+B-s0+1e-6,32.);
                const auto roll=mix(plan.seed^0x5be0cd19U^(std::uint32_t)std::llround((at+B-s0)*4)*0x9e3779b1U)%1000;
                if(prev.start+prev.length<=B-.5+1e-6&&prev.start<B-.75&&!(type==Section::drop&&inPhrase<4.)&&roll<(unsigned)(tension*250)){n.start=B-.5;n.length+=.5;changed=true;continue;}}
            // a long third or root on the change leans in from the step above (4-3, 9-8): tied over from the note before
            // when it already sounds there, struck as an appoggiatura otherwise
            if(!guided&&n.length>=1.&&(rel(n.pitch)==third||rel(n.pitch)==0)&&third!=5){const int upper=rel(n.pitch)==0?n.pitch+2:n.pitch+(5-third);
                const auto roll=mix(plan.seed^0x9b05688cU^(std::uint32_t)std::llround((at+B-s0)*4)*0x85ebca6bU^(std::uint32_t)type*0xc2b2ae35U)%1000;
                if(inScale(upper)&&!chordTone(upper)&&roll<(unsigned)(tension*450)){const double d=n.length>=2.?1.:.5;
                    if(k>0&&c.notes[k-1].pitch==upper&&c.notes[k-1].start+c.notes[k-1].length>=B-.3){c.notes[k-1].length=B+d-c.notes[k-1].start-1./64.;n.start+=d;n.length-=d;}
                    else{Note a=n;a.pitch=upper;a.length=d-1./64.;a.velocity=std::min(127,n.velocity+4);n.start+=d;n.length-=d;n.velocity=std::max(1,n.velocity-6);c.notes.push_back(a);}
                    changed=true;}}}
        if(changed){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.velocity<=0;}),c.notes.end());tidyNotes(c,len);}}
}
// THE LEAD'S PLACE IN THE SONG: a verse whose soloist is the keys or the guitar is theirs. There the lead says less:
// each phrase keeps its head (its first three notes), its cadence and its notes on the beat; of the short ornaments
// between, a share leaves (two in five in the first verse, fewer as the song climbs, none in the last verse before
// the final drop). And the verse stays under the chorus: a verse higher than the chorus on average sings an octave
// lower, and its notes above the first drop's top fold into the chord a step or two below it, so the drop is the song's height. Decided on the written grid, by position and pitch.
static void leadRole(Project& p,const std::function<bool(int,int)>& fresh){
    // with a singer too: the lead's answers between the sung lines keep the verse's tessitura under the chorus
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;
    const auto plan=identity(p);
    int firstDrop=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop){firstDrop=si;break;}
    int ceiling=128;double chorus=0;if(firstDrop>=0&&firstDrop<(int)t.clips.size()){int top=-1;double sum=0;for(const auto& n:t.clips[(size_t)firstDrop].notes){top=std::max(top,n.pitch);sum+=n.pitch;}if(top>0){ceiling=top-1;chorus=sum/(double)t.clips[(size_t)firstDrop].notes.size();}}
    int mains=0;for(const auto& sec:p.sections)if(sec.type==Section::main)++mains;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<6||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),len=p.clipLength(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
        const auto& sp=plan.at(si);const double from=p.sectionStart(si)-at;bool changed=false;
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        // TESSITURA, NOT A CEILING: the verse's median sits under the chorus's (five semitones below in the first verse,
        // one in the last, so the verses climb), and the verse
        // stays under the chorus's top. Both are reached by moving whole two-bar phrases down the scale (a diatonic
        // sequence: the contour stays, strong notes settle on the chord), never by an octave drop or by piling the
        // notes that were too high onto one top note.
        {const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);
         auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
         auto stepDown=[&](int q){do --q;while(q>0&&!inScale(q));return q;};
         auto chordTone=[&](int q,double b){const auto ch=chordAtBeat(h,at+b+.01);const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
         // a guide tone (the chord's 3rd or 7th) moved by the transposition lands on the nearest guide tone again: the line
         // keeps naming the harmony where it did
         auto guide=[&](int q,double b){const auto ch=chordAtBeat(h,at+b+.01);const int r=((q-ch.rootPc)%12+12)%12;return r==ch.third%12||(ch.seventh>0&&r==ch.seventh%12);};
         auto keepGuide=[&](int from,int q,double b){if(!guide(from,b)||guide(q,b))return q;for(int d:{-1,1,-2,2})if(guide(q+d,b)&&inScale(q+d))return q+d;return q;};
         auto lower=[&](size_t a,size_t b,int steps){for(size_t k=a;k<b;++k){auto& n=c.notes[k];const bool diatonic=inScale(n.pitch);int q=n.pitch;for(int s2=0;s2<steps;++s2)q=diatonic?stepDown(q):q-2;
                const bool closes=p.settings.vocalsPresent&&(k+1>=c.notes.size()||c.notes[k+1].start-(n.start+n.length)>=.5);   // under a singer the note that ends an answer lands on the chord
                const bool strong=closes||n.length>=1.||std::abs(n.start-std::round(n.start))<.05;if(strong&&!chordTone(q,n.start))for(int d:{-1,1,-2,2})if(chordTone(q+d,n.start)&&inScale(q+d)){q+=d;break;}q=keepGuide(n.pitch,q,n.start);
                if(q>=t.engine.rangeLow&&q!=n.pitch){n.pitch=q;changed=true;}}};
         if(chorus>0&&!c.notes.empty()){std::vector<int> v;for(const auto& n:c.notes)v.push_back(n.pitch);std::nth_element(v.begin(),v.begin()+(long)v.size()/2,v.end());
            const double climb=mains>1?double(sp.occurrence)/(mains-1):1.;const int median=v[v.size()/2],target=(int)std::lround(chorus-5.+4.*climb);int steps=0;for(int q=median;q>target&&steps<7;q=stepDown(q))++steps;
            int low=128;for(const auto& n:c.notes)low=std::min(low,n.pitch);
            while(steps>0&&low-2*steps<std::max(55,t.engine.rangeLow))--steps;
            if(steps>0)lower(0,c.notes.size(),steps);
            // and a verse buried far under it rises, the same way (a diatonic sequence, strong notes on the chord), to
            // a sixth under the chorus at most and never past its top: a low verse is no longer left sunk
            else if(median<target-7){auto stepUp=[&](int q){do ++q;while(q<127&&!inScale(q));return q;};int up=0;int high=0;for(const auto& n:c.notes)high=std::max(high,n.pitch);
                for(int q=median,h2=high;q<target-7&&up<5;){const int nq=stepUp(q),nh=stepUp(h2);if(nh>std::min(ceiling,t.engine.rangeHigh))break;q=nq;h2=nh;++up;}
                if(up>0){for(size_t k=0;k<c.notes.size();++k){auto& n=c.notes[k];const bool diatonic=inScale(n.pitch);int q=n.pitch;for(int s2=0;s2<up;++s2)q=diatonic?stepUp(q):q+2;
                        const bool closes=p.settings.vocalsPresent&&(k+1>=c.notes.size()||c.notes[k+1].start-(n.start+n.length)>=.5);
                        const bool strong=closes||n.length>=1.||std::abs(n.start-std::round(n.start))<.05;if(strong&&!chordTone(q,n.start))for(int d:{1,-1,2,-2})if(chordTone(q+d,n.start)&&inScale(q+d)){q+=d;break;}q=keepGuide(n.pitch,q,n.start);
                        if(q<=std::min(ceiling,t.engine.rangeHigh)&&q!=n.pitch){n.pitch=q;changed=true;}}}}}
         if(ceiling<128)for(size_t a=0;a<c.notes.size();){size_t b=a;const double bar2=std::floor(c.notes[a].start/8.+1e-9);while(b<c.notes.size()&&std::floor(c.notes[b].start/8.+1e-9)==bar2)++b;
            int top=0;for(size_t k=a;k<b;++k)top=std::max(top,c.notes[k].pitch);int steps=0;for(int q=top;q>ceiling&&steps<7;q=stepDown(q))++steps;
            if(steps>0)lower(a,b,steps);a=b;}}
        // the soloist's verse (or a verse the plan keeps sparse): the lead thins its ornaments
        {const double progress=mains>1?double(sp.occurrence)/(mains-1):0.;const double share=sp.soloist!=leadTrack?std::max(0.,.4*(1.-progress)):std::max(0.,(1.-sp.density)*.5);   // the soloist's verse, or the plan's density: the lead thins with the band
            if(share>0){const double phraseBeats=4.*std::max(1,sp.span);std::vector<char> keep(c.notes.size(),1);std::map<int,int> inPhrase;std::map<int,size_t> lastOf;
                for(size_t j=0;j<c.notes.size();++j){const double rel=c.notes[j].start-from;if(rel<0)continue;lastOf[(int)std::floor(rel/phraseBeats+1e-9)]=j;}
                std::vector<size_t> ornaments;
                for(size_t j=0;j<c.notes.size();++j){const auto& n=c.notes[j];const double rel=n.start-from;if(rel<0)continue;const int ph=(int)std::floor(rel/phraseBeats+1e-9);
                    const int index=inPhrase[ph]++;const double grid=std::round((at+n.start)*8)/8.;const bool onBeat=std::abs(grid-std::round(grid))<1e-6;
                    if(index<3||lastOf[ph]==j||onBeat||n.length>=.75)continue;ornaments.push_back(j);}
                for(size_t j:ornaments){const auto roll=mix(plan.seed^0x1f83d9abU^(std::uint32_t)std::llround((at+c.notes[j].start)*8)*0x9e3779b1U^(std::uint32_t)(c.notes[j].pitch%12)*0x85ebca6bU)%1000;   /* the pitch class: a global octave keeps the same notes */
                    if(roll<(unsigned)(share*1000)){keep[j]=0;changed=true;}}
                if(changed){std::vector<Note> kept;for(size_t j=0;j<c.notes.size();++j)if(keep[j])kept.push_back(c.notes[j]);c.notes=std::move(kept);}}}
        if(changed)tidyNotes(c,len);}
}
// THE REGISTER ARC: the line's peak climbs over the song. Every later verse and drop reaches the plan's height above the
// first one of its kind (the grammar's arc, in semitones, shared out by progress): the climax of its last phrase, the
// highest long note, moves up to the nearest chord tone at that height, at most a fifth, and the note before it steps in
// so no leap wider than a sixth opens. A section that already climbs that high keeps its line.
static void registerArc(Project& p,const std::function<bool(int,int)>& fresh){
    // Techno's loop stays put (its arc is 0); Electro's riff climbs
    if((int)p.tracks.size()<=leadTrack||grammar(p.settings.genre).arc<=0)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;
    const auto plan=identity(p);const int roof=std::min(91,t.engine.rangeHigh);
    auto peakOf=[&](int si){if(si>=(int)t.clips.size())return -1;int high=-1;for(const auto& n:t.clips[(size_t)si].notes)high=std::max(high,n.pitch);return high;};
    std::array<int,6> reference{-1,-1,-1,-1,-1,-1};
    for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        if(reference[(size_t)type]<0){reference[(size_t)type]=peakOf(si);continue;}
        const auto& sp=plan.at(si);if(sp.reach<=0||reference[(size_t)type]<0)continue;
        auto& c=t.clips[(size_t)si];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4||!fresh(leadTrack,si))continue;
        int want=reference[(size_t)type]+sp.reach;
        if(type==Section::main){int firstDrop=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){firstDrop=k;break;}
            if(firstDrop>=0&&firstDrop<(int)t.clips.size()){const int top=peakOf(firstDrop);if(top>0)want=std::min(want,top-1);}}   // the verse climbs, under the chorus
        if(peakOf(si)>=want)continue;
        const double at=p.clipStart(leadTrack,si),len=p.clipLength(leadTrack,si);const double from=std::max(0.,std::min(len-4.*std::max(1,sp.span),len/2));   // the climax lives in the second half
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        int k=-1;for(int j=0;j<(int)c.notes.size();++j){const auto& n=c.notes[(size_t)j];if(n.start<from-1e-6||n.length<.5)continue;if(k<0||n.pitch>=c.notes[(size_t)k].pitch)k=j;}
        if(k<0)continue;auto& n=c.notes[(size_t)k];
        const auto h=activeHarmony(p,si);const auto ch=chordAtBeat(h,at+n.start+.01);
        auto chordTone=[&](int q){const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
        int target=-1;for(int q=std::max(n.pitch+1,want-1);q<=std::min({n.pitch+9,roof,type==Section::main?want:roof});++q)if(chordTone(q)){target=q;break;}
        if(target<0)continue;
        const auto& iv=sgk::scaleIntervals(h.scale);auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
        // the neighbours step in from below and fall back by step, so no leap wider than a sixth opens
        auto stepBelow=[&](){for(int q=target-2;q>=target-4;--q)if(inScale(q))return q;return -1;};
        const bool afterFar=k+1<(int)c.notes.size()&&std::abs(c.notes[(size_t)k+1].pitch-target)>9,beforeFar=k>0&&target-c.notes[(size_t)k-1].pitch>9;
        if((afterFar&&c.notes[(size_t)k+1].length>=1.)||(beforeFar&&c.notes[(size_t)k-1].length>=1.)||((afterFar||beforeFar)&&stepBelow()<0))continue;
        if(afterFar)c.notes[(size_t)k+1].pitch=stepBelow();
        if(beforeFar)c.notes[(size_t)k-1].pitch=stepBelow();
        n.pitch=target;n.velocity=std::min(127,n.velocity+4);tidyNotes(c,len);}
}
static void hookAnswer(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre)||p.settings.vocalsPresent||!grammar(p.settings.genre).keysAnswer)return;
    auto& keys=p.tracks[0];const auto& lead=p.tracks[(size_t)leadTrack];if(lead.mute||keys.locked||keys.mute||keys.freeTimeline||keys.instrument=="sample")return;
    int first=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop){first=si;break;}if(first<0)return;
    const double origin=p.sectionStart(first);struct Head{double at,len;int pitch;};std::vector<Head> head;
    for(size_t ci=0;ci<lead.clips.size();++ci){const double at=p.clipStart(leadTrack,(int)ci);for(const auto& n:lead.clips[ci].notes){const double b=at+n.start;if(b>=origin-1./32.&&b<origin+4-1./32.)head.push_back({std::max(0.,b-origin),n.length,n.pitch});}}
    std::stable_sort(head.begin(),head.end(),[](const Head& a,const Head& b){return a.at<b.at;});if(head.size()<3)return;if(head.size()>4)head.resize(4);
    const auto plan=identity(p);
    for(size_t ci=0;ci<keys.clips.size();++ci){auto& c=keys.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4||!fresh(0,(int)ci))continue;
        const double at=p.clipStart(0,(int)ci),len=p.clipLength(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::drop)continue;
        const double s0=p.sectionStart(si),s1=s0+p.sections[(size_t)si].bars*4.;const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);
        std::vector<int> vel;for(const auto& n:c.notes)vel.push_back(n.velocity);std::nth_element(vel.begin(),vel.begin()+(long)vel.size()/2,vel.end());const int loud=std::min(118,vel[vel.size()/2]+6);
        bool changed=false;int phrase=0;
        for(double ph=s0;ph+32<=s1+1e-6;ph+=32,++phrase){const double w=ph+28;if(w<at||w+4>at+len+1e-6)continue;if(mix(plan.seed^0x6b43a9b5U^(unsigned)(si*16+phrase))%3==0)continue;
            if(playsIn(p,leadTrack,w-1./32.,w+4))continue;
            for(const auto& hd:head){const double b=w+hd.at;if(b>=w+4-.25)continue;const auto ch=chordAtBeat(h,b+.01);
                auto chordTone=[&](int q){const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
                auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
                const bool strong=std::abs(hd.at-std::round(hd.at))<.05;int q=hd.pitch-12;
                for(int d=0;d<=3;++d){if(strong?chordTone(q+d):inScale(q+d)){q+=d;break;}if(strong?chordTone(q-d):inScale(q-d)){q-=d;break;}}
                int top=0;for(const auto& n:c.notes)if(at+n.start<=b+1e-6&&at+n.start+n.length>b+1./32.)top=std::max(top,n.pitch);
                while(q<=top&&q+12<=86)q+=12;if(q<=top||q<55||q>86)continue;
                c.notes.push_back({b-at,std::min(std::max(.25,hd.len),.75),q,loud,0});changed=true;}}
        if(changed)tidyNotes(c,len);}
}
static void climaxPlan(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;
    const auto plan=identity(p);
    int last=-1,drops=0;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop&&(si==0||p.sections[(size_t)si-1].type!=Section::drop)){++drops;last=si;}
    if(drops<2||last<0||p.sections[(size_t)last].bars<16)return;
    const double from=p.sectionStart(last),to=from+16.;
    if(p.tracks[(size_t)leadTrack].mute||!playsIn(p,leadTrack,from,to)||!playsIn(p,4,from,to))return;
    // The bare entry is a club device: a long set, a floor that waits for the band. In a style whose last drop is a chorus, an anthem or the
    // piano's own riff it took away the very thing the song had promised, in one song out of three. There the last drop adds; in the
    // club styles about one song in five strips.
    const auto g=(Genre)normaliseGenre(p.settings.genre);
    const bool floor=g==Genre::deepHouse||g==Genre::jackinHouse||g==Genre::ukGarage||g==Genre::afroHouse||g==Genre::techno||g==Genre::electroHouse;
    const bool strips=plan.climax==0&&floor&&mix(plan.seed^0x1b56c4e9U)%5<3;const int climax=plan.climax==0&&!strips?1:plan.climax;
    if(climax!=0){
        // A high chord voice joins the second half, or keys and guitar
        // trade sustained and clipped answers in two-bar units.
        for(int ti:{0,3}){
            auto& t=p.tracks[ti];
            if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||last>=int(t.clips.size())||!fresh(ti,last))continue;
            auto& c=t.clips[last];
            if(c.locked||c.audioOffset>=0||c.loopLength>0)continue;
            const double len=p.clipLength(ti,last);
            std::vector<Note> add;
            int bar=-1;
            for(auto& n:c.notes){
                const int b=int(n.start/4);
                if(climax==1 && ti==0 && b>=int(len/8) && b!=bar &&
                   n.pitch>=55 && n.pitch+12<=std::min(84,t.engine.rangeHigh) && n.length>=.35){
                    auto upper=n;upper.pitch+=12;upper.length=std::min(.75,n.length);
                    add.push_back(upper);bar=b;
                }else if(climax==2 && n.length>.3 && (b/2+int(plan.seed%2))%2==(ti==0?1:0))
                    n.length*=.72;
            }
            c.notes.insert(c.notes.end(),add.begin(),add.end());
            if(!add.empty())tidyNotes(c,len);
        }
        return;
    }
    for(int ti:{0,2,3}){auto& t=p.tracks[(size_t)ti];if(t.locked)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){if(!fresh(ti,(int)ci))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(ti,(int)ci);
            if(at>=to||at+p.clipLength(ti,(int)ci)<=from)continue;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=from-1./32.&&b<to-1./32.;}),c.notes.end());
            for(auto& n:c.notes){const double b=at+n.start;if(b<from&&b+n.length>from)n.length=std::max(1./16.,from-b-1./32.);}}}
}
// THE COMP LEAVES ROOM: a band keyboard player does not stab on the very 16th the melody attacks. Off the beat, a
// keys chord that would land with a lead attack (a sung note, a quarter beat or longer) is left out, so the melody
// speaks and the comp answers in its gaps; on the beat the chord stays. Never more than a quarter of a section's
// keys chords, and not in the electronic genres, whose stabs are the groove.
static void compSpace(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre)||p.tracks[0].locked||p.tracks[(size_t)leadTrack].mute)return;
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(g==Genre::pianoHouse||g==Genre::pianoJack||g==Genre::jackinHouse||isAfroLatinGenre(p.settings.genre))return;   // the piano riff is the hook there
    std::vector<double> lead;{const auto& t=p.tracks[(size_t)leadTrack];for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(leadTrack,(int)ci);for(const auto& n:t.clips[ci].notes)if(n.length>=.25-1e-6)lead.push_back(at+n.start);}}
    std::stable_sort(lead.begin(),lead.end());if(lead.empty())return;
    auto& t=p.tracks[0];
    for(size_t ci=0;ci<t.clips.size();++ci){if(!fresh(0,(int)ci))continue;auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<8)continue;
        const double at=p.clipStart(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        if(g==Genre::soulful&&type==Section::main)continue;   // the verse trades its own dialogue between keys and bass
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
        std::vector<std::pair<size_t,size_t>> chords;for(size_t i=0;i<c.notes.size();){size_t j=i;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<1./24.)++j;chords.push_back({i,j});i=j;}
        std::vector<char> drop(c.notes.size(),0);size_t budget=chords.size()/3;
        int previousWindow=-1,inWindow=0;
        for(const auto& ch:chords){if(!budget)break;const double b=at+c.notes[ch.first].start;const double inBeat=b-std::floor(b+1e-6);if(inBeat<.05||inBeat>.95)continue;
            const auto it=std::lower_bound(lead.begin(),lead.end(),b-1./16.);if(it==lead.end()||*it>b+1./16.)continue;
            const int window=int((b-p.sectionStart(si))/8.);
            if(previousWindow==window&&inWindow>=2)continue;   // room where the line sings, up to two chords per two bars
            if(previousWindow!=window)inWindow=0;previousWindow=window;++inWindow;
            for(size_t k=ch.first;k<ch.second;++k)drop[k]=1;--budget;}
        std::vector<Note> kept;for(size_t k=0;k<c.notes.size();++k)if(!drop[k])kept.push_back(c.notes[k]);c.notes=std::move(kept);}
}
// A colour belongs to its resolution. Write both after the contour passes,
// only inside a sounding phrase, never across a chord or into a rest.
// WHOLE-PHRASE COMPING: the grammar's verse phrase (its span: two, three, four or six bars) is the comp's unit too. In
// the styles that comp in stabs and cuts, the last bar of each verse phrase plays the rhythm of its first bar's beats two and
// three again on its own chord (its downbeat resolves the reply before it, its fourth beat leads on, as written), so the keys close the phrase where the lead does, and the phrase is heard as one gesture.
static void phraseComp(Project& p,const std::function<bool(int,int)>& fresh){
    // every family: the sung styles (Soulful, Gospel, Neo Soul, Chill) and Deep's pulse close their verse phrases on the comp's own rhythm too
    const auto family=grammar(p.settings.genre).family;
    if(isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre)||p.tracks.size()<4)return;const auto plan=identity(p);   // Afro and Latin: the montuno and the guitar figure are the groove, whole
    for(int ti:{0,3}){if(ti==3&&(!grammar(p.settings.genre).guitarComp||isAfroLatinGenre(p.settings.genre)))continue;   // the guitar too, where the style comps on it (in Afro and Latin its figure is the groove: whole)
    auto& t=p.tracks[(size_t)ti];if(t.locked||t.instrument=="sample"||t.freeTimeline||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;   // a pattern you chose is yours (a groove the generator picked is shaped like its own riff)
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<6||!fresh(ti,(int)ci))continue;
        const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        // the drop is written in phrases too (four bars): its closing bar rhymes the opening bar's comp, never thinner
        const bool drop=type==Section::drop;const int span=drop?4:plan.at(si).rhythmSpan;if(span<2)continue;const double s0=p.sectionStart(si)-at;bool changed=false;
        for(double ph=s0;ph+span*4.<=len+1e-6;ph+=span*4.){const double last=ph+(span-1)*4.;
            // A rolled chord is one gesture. Fixed time buckets split the hand
            // across a boundary and replayed the whole chord for each finger.
            constexpr double spread=1./12.;
            const auto gestures=[&](double bar){
                std::vector<const Note*> attacks;
                for(const auto& n:c.notes){
                    if(n.start<bar+1-1./32. || n.start>=bar+3-1./32.)continue;
                    if(attacks.empty() || n.start-attacks.back()->start>=spread)attacks.push_back(&n);
                }
                return attacks;
            };
            const auto first=gestures(ph),closing=gestures(last);
            // the closing chord: the bar's first attack after its downbeat, as the take voiced it, when it is a chord
            // (an ornament alone never becomes the voicing) and one chord sounds under beats two and three
            {const auto h=activeHarmony(p,si);const auto a1=chordAtBeat(h,at+last+1.01),a2=chordAtBeat(h,at+last+2.51);
             if(a1.rootPc!=a2.rootPc||a1.third!=a2.third||a1.fifth!=a2.fifth||a1.seventh!=a2.seventh)continue;}
            if(first.size()<2 || closing.empty())continue;
            const bool held=family==HookFamily::sung||family==HookFamily::pulse;
            if((drop && first.size()<closing.size()) || (held && first.size()>closing.size()))continue;
            // Keep the closing hand's voicing, roll and inner accents. Only
            // the onset rhythm and articulation come from the opening bar.
            const auto voicing=[&](double start){
                std::vector<Note> hand;
                for(const auto& n:c.notes)
                    if(n.start>=start && n.start<start+spread && n.start<last+3-1./32.)hand.push_back(n);
                return hand;
            };
            const auto opening=voicing(closing.front()->start);
            if(opening.size()<2)continue;
            std::vector<Note> reply;
            bool fits=true;
            for(size_t j=0;j<first.size() && fits;++j){
                const auto& cue=*first[j];
                const double onset=last+(cue.start-ph);
                const double end=j+1<first.size()?last+(first[j+1]->start-ph):last+3-1./32.;
                // Map the closing player's own progression of grips onto the
                // opening rhythm. The final grip leads to the fourth-beat pickup.
                const size_t k=j*(closing.size()-1)/(first.size()-1);
                const auto grip=voicing(closing[k]->start);
                if(grip.empty()){fits=false;break;}
                const int peak=std::max_element(grip.begin(),grip.end(),[](const Note& a,const Note& b){
                    return a.velocity<b.velocity;
                })->velocity;
                for(auto n:grip){
                    n.start=onset+(n.start-closing[k]->start);
                    n.length=std::min(held?n.length:cue.length,end-n.start);
                    if(n.length<1./32.){fits=false;break;}
                    if(!held)n.velocity=std::clamp(n.velocity-peak+cue.velocity,1,127);
                    reply.push_back(n);
                }
            }
            // Never truncate the voicing against a pickup or a fast next gesture.
            if(!fits)continue;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=last+1-1./32.&&n.start<last+3-1./32.;}),c.notes.end());
            c.notes.insert(c.notes.end(),reply.begin(),reply.end());
            changed=true;}
        if(changed)tidyNotes(c,len);}}
}
// the rhythm of the electronic riff's bar, one per song
static const char* electronicCell(const Project& p){
     static const char* const pulseCells[10]{"x..x..x...x..x..","..x...x...x...x.","x.xx..x.x.xx..x.","x..x..x.x..x..x.","x...x.x...x.x...","..x..x..x.x..x..","x..x....x..x..x.","..xx..x...xx..x.","x.x...x..x....x.","x.....x..x..x..."},
         *const stabCells[10]{"..x..x....x..x..","x..x..x.....x...","x.....x...x.x...",".x..x.x..x..x...","x..x......x..x..","..x...x..x..x...","x.x....x..x.....","....x..x..x..x..","x...x..x....x.x.","..x..x..x..x...."};
     const auto pick=mix(identity(p).seed^0x5be0cd19U);return (p.settings.genre==technoGenre?pulseCells:stabCells)[(pick>>12)%10];
}
// THE ELECTRONIC HOOK: Techno and Electro leads answer themselves phrase by phrase, so no figure came back often enough
// to be the track's. The first drop's opening bar becomes the riff's call and its answer is composed from it: every
// sixteen-bar head of every drop states both (the two-bar signature the acoustic hooks keep too), every phrase between them only the call
// (in another key transposed the nearest way; over another chord its strong notes settle on the chord and its weak
// notes leave a semitone rub), the rest of each phrase stays the engine's.
static void electronicHook(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||!isElectronicGenre(p.settings.genre)||p.settings.vocalsPresent)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.instrument=="sample"||t.freeTimeline)return;
    std::vector<int> drops;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop)drops.push_back(si);if(drops.empty())return;
    auto clipAt=[&](double beat)->int{for(size_t ci=0;ci<t.clips.size();++ci){const double a=p.clipStart(leadTrack,(int)ci);if(beat>=a-1e-6&&beat<a+p.clipLength(leadTrack,(int)ci)-1e-6)return (int)ci;}return -1;};
    const double origin=p.sectionStart(drops[0]);const int src=clipAt(origin+.01);if(src<0||t.clips[(size_t)src].loopLength>0)return;
    std::vector<Note> riff;{const double a=p.clipStart(leadTrack,src);for(const auto& n:t.clips[(size_t)src].notes){const double b=a+n.start-origin;if(b>=-1./32.&&b<8.-1./32.){Note r=n;r.start=std::max(0.,b);r.length=std::min(n.length,8.-r.start);riff.push_back(r);}}}
    if(std::count_if(riff.begin(),riff.end(),[](const Note& n){return n.start<4.-1./32.;})<2)return;const auto home=activeHarmony(p,drops[0]);
    // THE CALL IS COMPOSED TOO: the engine gives its rhythm, the style's pool its line. Techno sings the pulse family's
    // contours (root and fifth turning, the octave as the peak), Electro the stab family's (wider, the tenth on top): the
    // call's notes take the contour's chord tones in order, over the chord under each, in the register the engine played
    // ...and its rhythm and accents are written too (the engine's take gives only the register): Techno a pulse cell (the
    // 3-3-2, the rolling offbeats, the 16th push), Electro a stab cell (the off-beat bounce, the dotted call, the octave
    // jump). The accent: the cell's first note and the beats strong, the rest softer
    {static constexpr int pulse[4][8]{{0,0,3,0,5,3,0,2},{0,3,5,3,0,3,2,0},{0,0,0,3,0,0,5,3},{5,3,0,3,5,3,2,0}},stab[4][8]{{0,5,3,0,5,7,5,3},{3,0,3,5,0,3,7,5},{0,3,5,7,5,3,0,3},{5,0,5,3,7,5,3,0}};
     const bool techno=p.settings.genre==technoGenre;const auto pick=mix(identity(p).seed^0x5be0cd19U);
     const int* contour=techno?pulse[pick&3]:stab[pick&3];
     {const char* cell=electronicCell(p);int lo=127,hi=0;for(const auto& n:riff)if(n.start<4.-1./32.){lo=std::min(lo,n.pitch);hi=std::max(hi,n.pitch);}
      // the accent profile is the song's too: the downbeat call, the off-beat lift, the flat machine, the swelling cell
      static constexpr int accents[4][4]{{112,104,94,86},{108,96,106,88},{106,102,98,94},{100,104,96,110}};const int* accent=accents[(pick>>8)&3];
      std::vector<Note> call;bool firstNote=true;
      for(int k=0;k<16;++k){if(cell[k]!='x')continue;int len=1;while(k+len<16&&cell[k+len]=='.')++len;Note n;n.start=k*.25;n.length=std::min(len*.25,techno?.22:.4)-1./64.;n.pitch=(lo+hi)/2;
         n.velocity=firstNote?accent[0]:k%4==0?accent[1]:k%2==0?accent[2]:accent[3];firstNote=false;n.lane=0;call.push_back(n);}
      if(lo<=hi&&call.size()>=3){riff.erase(std::remove_if(riff.begin(),riff.end(),[](const Note& n){return n.start<4.-1./32.;}),riff.end());riff.insert(riff.begin(),call.begin(),call.end());}}
     int lo=127,hi=0;for(const auto& n:riff)if(n.start<4.-1./32.){lo=std::min(lo,n.pitch);hi=std::max(hi,n.pitch);}const int centre=(lo+hi)/2;
     int idx=0;for(auto& n:riff){if(n.start>=4.-1./32.)continue;const auto ch=chordAtBeat(home,origin+n.start+.01);const int tone=contour[idx++%8];
        const int pc=tone==0||tone==5?0:tone==2||tone==7?ch.third%12:ch.fifth%12;int base=centre-7;base+=(((ch.rootPc+pc)-base)%12+12)%12;   // the tone's lowest place from a fifth under the centre
        n.pitch=std::clamp(base+(tone>=5?12:0),std::max(36,t.engine.rangeLow),std::min(100,t.engine.rangeHigh));}}
    // THE RIFF IS WRITTEN, NOT SAMPLED: its answer bar is composed from its call, the call's rhythm a scale third higher or
    // a step lower (one choice per song), a strong note that rubs against its chord a step aside, its last note home on a
    // chord tone; the engine's own second bar is the development, heard in the phrases between the heads
    {const auto& sc=sgk::scaleIntervals(home.scale);std::vector<int> scale;for(int q=24;q<=108;++q){const int pc=((q-home.key)%12+12)%12;if(std::find(sc.begin(),sc.end(),pc)!=sc.end())scale.push_back(q);}
     // the answer's form, one per song: the sequence a third up or a step down, the inversion (the call mirrored on its
     // first note, scale step for scale step) or the retrograde (the call's notes backwards over its own rhythm)
     const int form=(int)((mix(identity(p).seed^0x2f6b9d3aU)>>3)%4),steps=form==0?2:-1;std::vector<Note> answer;
     std::vector<long> callIdx;for(const auto& n:riff)if(n.start<4.-1./32.){auto it=std::lower_bound(scale.begin(),scale.end(),n.pitch);callIdx.push_back(it==scale.end()?-1:(long)(it-scale.begin()));}
     size_t ni=0;int lowest=127;for(const auto& n:riff)if(n.start<4.-1./32.)lowest=std::min(lowest,n.pitch);
     for(const auto& n:riff){if(n.start>=4.-1./32.)continue;const size_t me=ni++;Note r=n;r.start+=4.;r.length=std::min(r.length,8.-r.start);
        long k=callIdx[me];if(k<0)continue;
        if(form==2&&callIdx[0]>=0)k=2*callIdx[0]-k;else if(form==3){k=callIdx[callIdx.size()-1-me];if(k<0)continue;}else k+=steps;
        if(k<0||k>=(long)scale.size())continue;r.pitch=scale[(size_t)k];while(r.pitch<lowest-7)r.pitch+=12;   // (a mirrored call stays in the hand that asked: it went down among the bass)
        const auto ch=chordAtBeat(home,origin+r.start+.01);auto tone=[&](int q){const int x=((q-ch.rootPc)%12+12)%12;return x==0||x==ch.third%12||x==ch.fifth%12||(ch.seventh>0&&x==ch.seventh%12);};
        const bool strong=r.length>=.75||std::abs(r.start-std::round(r.start))<.05;
        // the sequence keeps its shape: a strong note only moves when it rubs (a semitone above a tone of its chord), one scale step
        if(strong&&!tone(r.pitch)&&tone(r.pitch-1)&&k+1<(long)scale.size()&&k>0){const int up=scale[(size_t)k+1],down=scale[(size_t)k-1];r.pitch=tone(down)?down:up;}
        answer.push_back(r);}
     // and it ends its own way: the same figure, a breath before the last note, the last note struck an 8th early, or a pickup after it
     {std::stable_sort(answer.begin(),answer.end(),[](const Note& a,const Note& b){return a.start<b.start;});const unsigned close=(mix(identity(p).seed^0x6c44198cU)>>5)%4;const size_t m=answer.size();
      if(close==1&&m>=4)answer.erase(answer.end()-2);
      else if(close==2&&m>=3&&answer[m-1].start-answer[m-2].start>=.75-1e-6)answer.back().start-=.5;
      else if(close==3&&m>=3&&answer.back().start<7.25+1e-6){Note pickup=answer.back();pickup.start=answer.back().start<6.75+1e-6?7.:7.5;pickup.length=std::min(pickup.length,.2);pickup.velocity=std::max(1,pickup.velocity-8);answer.back().length=std::min(answer.back().length,pickup.start-answer.back().start-1./64.);answer.push_back(pickup);}}
     if(answer.size()>=2){auto& last=answer.back();const auto ch=chordAtBeat(home,origin+last.start+.01);
        for(int d:{0,-1,1,-2,2,-3,3}){const int x=((last.pitch+d-ch.rootPc)%12+12)%12;if(x==0||x==ch.third%12||x==ch.fifth%12){last.pitch+=d;break;}}
        riff.erase(std::remove_if(riff.begin(),riff.end(),[](const Note& n){return n.start>=4.-1./32.;}),riff.end());riff.insert(riff.end(),answer.begin(),answer.end());}}
    for(int si:drops){const auto h=activeHarmony(p,si);if(h.scale!=home.scale)continue;
        // a drop in another key (a modulation, a lifted last chorus) hears the riff transposed, the nearest way
        int shift=((h.key-home.key)%12+12)%12;if(shift>6)shift-=12;
        const auto& iv=sgk::scaleIntervals(h.scale);auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
        for(int ph=0;ph*8<p.sections[(size_t)si].bars;++ph){const double w=p.sectionStart(si)+ph*32.;   // the first drop's opening too: its answer is the composed one
            const int ci=clipAt(w+.01);if(ci<0)continue;auto& c=t.clips[(size_t)ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(leadTrack,ci))continue;
            const double a=p.clipStart(leadTrack,ci),len=p.clipLength(leadTrack,ci);if(w+4>a+len+1e-6)continue;
            const bool plays=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return a+n.start>=w-1./32.&&a+n.start<w+4-1./32.;});if(!plays)continue;   // a rest stays a rest
            // the answer bar too at a sixteen-bar head, when it is played and the phrase has room for it
            const bool answer=ph%2==0&&w+8<=a+len+1e-6&&std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return a+n.start>=w+4-1./32.&&a+n.start<w+8-1./32.;});
            const double span=answer?8.:4.;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return a+n.start>=w-1./32.&&a+n.start<w+span-1./32.;}),c.notes.end());
            for(auto& n:c.notes)if(a+n.start<w&&a+n.start+n.length>w)n.length=std::max(1./64.,w-a-n.start-1./64.);
            // the riff is the voice of the drop: never softer than the line that develops it
            int level=0;{int around=0,own=0,n1=0,n2=0;for(const auto& n:c.notes)if(!n.articulationKey){around+=n.velocity;++n1;}for(const auto& n:riff)if(n.start<span-1./32.){own+=n.velocity;++n2;}if(n1>=4&&n2)level=std::clamp(around/n1-own/n2,0,24);}
            // over another chord than the riff's, its strong notes settle on the nearest chord tone (the engine's second
            // bar, different in every phrase, is the variation)
            for(size_t k=0;k<riff.size();++k){auto r=riff[k];if(r.start>=span-1./32.)continue;r.length=std::min(r.length,span-r.start);const double b=w+r.start;
                const auto then=chordAtBeat(home,origin+r.start+.01),now=chordAtBeat(h,b+.01);
                auto tone=[&](int q,const sgk::Chord& ch){const int x=((q-ch.rootPc)%12+12)%12;return x==0||x==ch.third%12||x==ch.fifth%12||(ch.seventh>0&&x==ch.seventh%12);};
                const bool strong=r.length>=.75||std::abs(r.start-std::round(r.start))<.05;r.pitch+=shift;const int heard=r.pitch-shift;
                if(strong&&tone(heard,then)&&!tone(r.pitch,now)){for(int d:{-1,1,-2,2,-3,3})if(tone(r.pitch+d,now)){r.pitch+=d;break;}}
                // the weak notes hear the chord too: one a semitone off a tone of the chord it now meets (or out of the
                // key) moves to the nearest scale note that does not rub; the passing tones that fit stay the riff's
                auto rubs=[&](int q){if(!inScale(q))return true;for(int k:{-1,1})if(tone(q+k,now)&&!tone(q,now))return true;return false;};
                if(!strong&&rubs(r.pitch)){for(int d:{-1,1,-2,2})if(!rubs(r.pitch+d)){r.pitch+=d;break;}}
                r.start+=w-a;r.velocity=bandLevel(r.velocity+level,leadTrack);c.notes.push_back(r);}
            tidyNotes(c,len);}}
}
// DROP DRAMATURGY: density tells the story. Before the song's peak (the highest note of the last drop) the line
// thins: in the bar leading to it only the notes on the beat stay, so the peak arrives out of air. And once per song
// (one song in two, a drop after the first) the lead breathes out the eighth bar: the band alone carries the bar
// before the hook comes back (every drop still opens with the hook and its pickup). It runs after every pass that
// writes the hook, so nothing fills those silences again.
static void dropDramaturgy(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre)||p.settings.vocalsPresent)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.instrument=="sample"||t.engine.pattern>=0||t.freeTimeline)return;
    std::vector<int> drops;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop&&p.sections[(size_t)si].bars>=8)drops.push_back(si);
    if(drops.empty())return;const auto plan=identity(p);
    auto clipAt=[&](double beat)->int{for(size_t ci=0;ci<t.clips.size();++ci){const double a=p.clipStart(leadTrack,(int)ci);if(beat>=a-1e-6&&beat<a+p.clipLength(leadTrack,(int)ci)-1e-6)return (int)ci;}return -1;};
    auto usable=[&](int ci){return ci>=0&&!t.clips[(size_t)ci].locked&&t.clips[(size_t)ci].loopLength<=0&&t.clips[(size_t)ci].audioOffset<0&&fresh(leadTrack,ci);};
    {   // rarefaction before the peak
        const int si=drops.back();const double s0=p.sectionStart(si),s1=s0+p.sections[(size_t)si].bars*4.;const int ci=clipAt(s0+.01);
        if(usable(ci)){auto& c=t.clips[(size_t)ci];const double a=p.clipStart(leadTrack,ci);int peak=-1;
            for(size_t k=0;k<c.notes.size();++k){const double b=a+c.notes[k].start;if(b<s0+4||b>=s1)continue;if(peak<0||c.notes[k].pitch>c.notes[(size_t)peak].pitch)peak=(int)k;}
            if(peak>=0){const double top=c.notes[(size_t)peak].start;int kept=0;
                for(const auto& n:c.notes)if(n.start>=top-4&&n.start<top-1e-6&&std::abs(n.start-std::round(n.start))<.05)++kept;
                if(kept>=1)c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=top-4&&n.start<top-1e-6&&std::abs(n.start-std::round(n.start))>=.05&&n.length<.5;}),c.notes.end());}}
    }
    if(drops.size()>=2&&(mix(plan.seed^0x1f83d9abU)&1)){   // the late entry, in one drop after the first
        const int si=drops[1+mix(plan.seed^0x5be0cd19U)%(drops.size()-1)];const double s0=p.sectionStart(si);const int ci=clipAt(s0+.01);
        if(usable(ci)){auto& c=t.clips[(size_t)ci];const double a=p.clipStart(leadTrack,ci);size_t before=0,after=0;
            for(const auto& n:c.notes){const double b=a+n.start-s0;if(b>=28.-1./32.&&b<32.-1./32.)++before;else if(b>=24.-1./32.&&b<28.-1./32.)++after;}
            if(before&&after&&p.sections[(size_t)si].bars>=12)c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=a+n.start-s0;return b>=28.-1./32.&&b<32.-1./32.;}),c.notes.end());}
    }
}
// PHRASING: the lead is played as a sung line, not a grid of equal hits, on a scale a listener hears. Each phrase (notes
// joined by less than a beat's rest, at most eight bars) rises about twenty velocity steps from its passing notes to its
// highest note and releases after it; the downbeat leans in, beat three a little, an offbeat sixteenth stays light, a
// syncopated long note is pushed. A sung family (and a legato player) ties its steps (each note ends where the next
// begins, never held into a chord it clashes with), a chopped one is clipped short, and a sung line's long notes scoop
// up into pitch (about 40 cents under) and open into a vibrato that grows from 16 to 32 cents (pitch-bend range of two
// semitones). Written on the written grid before the performance plays it, so every scope and NEW FEEL phrase a take
// the same way. The bend lane it writes is its own (its points carry a mark): a lane you drew or locked is kept, its own
// lane is cleared when the line no longer bends. Under a singer the lead accompanies: a smaller arc, no ties, no bend.
static constexpr double autoBendMark=1e-6;
static bool autoBendLane(const VolumeAutomation& lane){return std::all_of(lane.points.begin(),lane.points.end(),[](const VolumePoint& x){return x.curve==autoBendMark;});}
static void leadPhrasing(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.instrument=="sample"||t.engine.pattern>=0)return;
    const auto family=identity(p).family;const auto& style=leadStyle(p.settings.genre);
    const bool sung=family==HookFamily::sung||style.legato,chopped=!sung&&family==HookFamily::chopped;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(leadTrack,(int)ci))continue;
        // the singer sings in the body of the song: intros and outros stay the instrumental take
        const int sec=p.sectionAtBeat(p.clipStart(leadTrack,(int)ci)+.01);const auto type=sec>=0?p.sections[(size_t)sec].type:Section::intro;
        const bool singer=p.settings.vocalsPresent&&type!=Section::intro&&type!=Section::outro;
        const bool bend=sung&&!singer&&!isElectronicGenre(p.settings.genre);const long arc=singer?4:10;
        auto& lane=c.expression[2];const bool ownLane=!lane.locked&&autoBendLane(lane);
        if(ownLane&&!lane.points.empty()){lane.points.clear();lane.enabled=false;}
        if(c.notes.size()<2)continue;
        const double beats=p.clipLength(leadTrack,(int)ci),at=p.clipStart(leadTrack,(int)ci);
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        auto& n=c.notes;
        auto fits=[&](int pitch,double from,double to){   // the held note is a tone of every chord it is held into
            const int si=p.sectionAtBeat(at+from+.01);if(si<0)return false;const auto h=activeHarmony(p,si);
            for(double b=std::ceil(from*2)/2;b<to-1e-6;b+=.5){const auto ch=chordAtBeat(h,at+b+.01);const int r=((pitch-ch.rootPc)%12+12)%12;
                if(!(r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12)))return false;}return true;};
        for(size_t i=0;i<n.size();){size_t j=i+1;
            while(j<n.size()&&n[j].start-(n[j-1].start+n[j-1].length)<1.&&std::floor(n[j].start/32+1e-9)==std::floor(n[i].start/32+1e-9))++j;
            size_t peak=i;for(size_t k=i;k<j;++k)if(n[k].pitch>n[peak].pitch||(n[k].pitch==n[peak].pitch&&n[k].length>n[peak].length))peak=k;
            // THE PHRASE'S SHAPE, in time and in pitch: half from where the note sits in time between the phrase's start, its
            // peak and its end, half from how high it sits in the phrase's range; integers on the 1/48-beat grid (exact on
            // every platform). The note before the peak breathes (a touch softer); a short answer of one or two notes is not
            // a degenerate phrase: it pierces (a little louder), it never sinks.
            int lowP=127,highP=0;for(size_t k=i;k<j;++k){lowP=std::min(lowP,n[k].pitch);highP=std::max(highP,n[k].pitch);}
            auto tick48=[&](size_t k){return (long)std::lround(n[k].start*48);};
            const long t0=tick48(i),tp=tick48(peak),t1=tick48(j-1);
            std::vector<int> want(j-i,0);
            for(size_t k=i;k<j;++k){
                const double beat=std::fmod(n[k].start+1e-6,4.),sub=std::fmod(n[k].start+1e-6,1.);
                int accent=beat<.05?6:std::abs(beat-2.)<.05?3:sub>.2&&sub<.3?-5:sub>.7&&sub<.8?-5:0;
                if(sub>.2&&n[k].length>=.75)accent=4;   // a syncopated long note is pushed
                if(singer)accent/=2;
                int curve;
                if(j-i<3)curve=singer?0:4;
                else{const long tk=tick48(k);long tn,td;   // time fraction tn/td in [0,1] rising to the peak, falling after it
                    if(k<=peak){td=std::max(1L,tp-t0);tn=peak==i?td:tk-t0;}else{td=std::max(1L,t1-tp);tn=td-(tk-tp);}
                    const long pd=std::max(1,highP-lowP),pn=n[k].pitch-lowP;   // pitch fraction pn/pd
                    // shape = (tn/td + pn/pd)/2 in [0,1]; curve = arc*(2*shape-1), rounded half away from zero
                    const long num=arc*((tn*pd+pn*td)-td*pd),den=td*pd;
                    curve=int((num>=0?2*num+den:2*num-den)/(2*den));
                    if(k+1==peak&&peak>i+1)curve-=3;   // the breath before the peak
                    if(k+1==j)curve-=4;}
                want[k-i]=curve+accent;}
            // BY CONSTRUCTION, NOT BY ADDITION: the phrase's level is the median of what it receives and its shape replaces the
            // notes' own differences (the offsets are centred on their median), so phrasing a phrased line gives it back unchanged
            {std::vector<int> in;for(size_t k=i;k<j;++k)in.push_back(n[k].velocity);std::nth_element(in.begin(),in.begin()+(long)in.size()/2,in.end());const int level=in[in.size()/2];
             std::vector<int> off=want;std::nth_element(off.begin(),off.begin()+(long)off.size()/2,off.end());const int centre=off[off.size()/2];
             for(auto& v:want)v=level+v-centre;}
            {int top=0;for(int v:want)top=std::max(top,v);const int over=std::max(0,top-127);   // headroom: a phrase that would clip moves down whole, its shape kept
             for(size_t k=i;k<j;++k)n[k].velocity=std::clamp(want[k-i]-over,1,127);}
            for(size_t k=i;k+1<j;++k){const double gap=n[k+1].start-n[k].start;if(gap<=1./16.)continue;
                if(sung&&!singer&&n[k+1].pitch!=n[k].pitch&&n[k+1].start-(n[k].start+n[k].length)<.3&&fits(n[k].pitch,n[k].start+n[k].length,n[k+1].start))n[k].length=std::min(gap,beats-n[k].start);   // tied: it ends where the next note starts (the line stays monophonic)
                else if(chopped&&n[k].length<.5)n[k].length=std::max(1./16.,std::min(n[k].length,gap*.6));}
            i=j;}
        if(!bend||!ownLane)continue;
        auto point=[&](double b,double v){lane.points.push_back({b,v,autoBendMark});};
        for(size_t k=0;k<n.size();++k){if(n[k].length<1.)continue;
            const double a=n[k].start,e=std::min(a+n[k].length,k+1<n.size()?n[k+1].start:beats);if(e-a<1.)continue;
            point(a,.40);point(a+.1875,.5);   // the scoop: about 40 cents under, into the note
            if(e-a>=1.5){const double from=a+(e-a)*.4,to=e-.125;int half=0;   // the vibrato opens in the second half and grows
                const double step=std::max(.1,p.settings.bpm/60./(2.*5.5));   /* a singer's 5.5 Hz, whatever the tempo */
                for(double b=from;b<to;b+=step,++half){const double depth=.04+.04*std::min(1.,(b-from)/1.);point(b,.5+((half&1)?-depth:depth));}}
            point(e-1./32.,.5);}
        lane.enabled=!lane.points.empty();
        std::stable_sort(lane.points.begin(),lane.points.end(),[](const VolumePoint& a,const VolumePoint& b){return a.beat<b.beat;});}
}
// HEAD GUARD: every statement of the hook keeps its head. Within a statement the notes return to the written intervals
// and onsets (a whole statement moved by an octave, the register arc's lift, keeps that octave); a note a pass inserted
// between two head notes leaves; a head note a pass removed (a sung bar, a traded attack) stays out. Only the call that
// opens each eight-bar phrase is guarded (its two-bar answer returns whole through hookReturn): the later statements are the
// development's. A head note a pass moved by less than half a beat returns to its written onset.
static void headGuard(Project& p,const std::function<bool(int,int)>& fresh,const std::vector<HeadNote>& heads){
    if(heads.empty()||(int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];if(t.locked)return;
    for(size_t i=0;i<heads.size();){size_t j=i;while(j<heads.size()&&heads[j].ci==heads[i].ci&&heads[j].statement==heads[i].statement)++j;
        const int ci=heads[i].ci;if(ci<0||ci>=(int)t.clips.size()||j-i<2){i=j;continue;}auto& c=t.clips[(size_t)ci];
        if(c.locked||c.loopLength>0||!fresh(leadTrack,ci)){i=j;continue;}
        auto find=[&](double at){int best=-1;for(size_t k=0;k<c.notes.size();++k)if(c.notes[k].velocity>0&&std::abs(c.notes[k].start-at)<.09&&(best<0||std::abs(c.notes[k].start-at)<std::abs(c.notes[(size_t)best].start-at)))best=(int)k;return best;};
        std::map<int,int> shift;for(size_t k=i;k<j;++k){if(heads[k].answer)continue;const int m=find(heads[k].start);   // the head decides the octave; the answer follows it
        if(m>=0)++shift[c.notes[(size_t)m].pitch-heads[k].pitch];}
        int octave=0,votes=0;for(const auto& [d,n]:shift)if(d%12==0&&n>votes){votes=n;octave=d;}
        if(!votes){i=j;continue;}   // the statement was rewritten as a whole (a return, an answer): it is that pass's
        const double from=heads[i].start+.09,to=heads[j-1].start-.09;
        std::vector<Note> keep;std::vector<bool> used(j-i,false);
        for(const auto& n:c.notes){if(n.start>from&&n.start<to){bool head=false;for(size_t k=i;k<j;++k)if(std::abs(n.start-heads[k].start)<.09)head=true;if(!head)continue;}keep.push_back(n);}
        c.notes=std::move(keep);
        for(size_t k=i;k<j;++k){int m=find(heads[k].start);const int want=heads[k].pitch+octave;
            if(m<0){   // a note a pass moved (within half a beat, same pitch class) returns to its written onset
                for(size_t q=0;q<c.notes.size();++q)if(std::abs(c.notes[q].start-heads[k].start)<.5&&(c.notes[q].pitch-want)%12==0&&!std::any_of(heads.begin()+(long)i,heads.begin()+(long)j,[&](const HeadNote& h){return std::abs(c.notes[q].start-h.start)<.09;})){
                    c.notes[q].start=heads[k].start;m=(int)q;break;}}
            if(m>=0&&heads[k].answer&&c.notes[(size_t)m].pitch!=want){   // the answer returns to its pitch unless that rubs a semitone against the band for long
                const double a0=p.clipStart(leadTrack,ci)+c.notes[(size_t)m].start,a1=a0+c.notes[(size_t)m].length;bool rub=false;
                for(int bt:{0,2,3}){if(bt>=(int)p.tracks.size()||p.tracks[(size_t)bt].mute)continue;const auto& band=p.tracks[(size_t)bt];
                    for(size_t bc=0;bc<band.clips.size()&&!rub;++bc){const double bat=p.clipStart(bt,(int)bc);for(const auto& o:band.clips[bc].notes){const double o0=bat+o.start,o1=o0+o.length;
                        if(std::min(a1,o1)-std::max(a0,o0)>=.5&&std::abs(o.pitch-want)%12==1&&o.pitch!=want){rub=true;break;}}}}
                if(rub)m=-1;}
            if(m>=0){c.notes[(size_t)m].pitch=want;if(k+1<j)c.notes[(size_t)m].length=std::min(c.notes[(size_t)m].length,std::max(1./16.,heads[k+1].start-heads[k].start-1./64.));}}   // a head note a pass removed (a sung bar, a traded attack) stays out
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        i=j;}
}
static void leadColours(Project& p,const std::function<bool(int,int)>& fresh){
    const auto g=Genre(p.settings.genre);
    const bool blues=g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::discoHouse;
    const bool approach=g==Genre::soulful||g==Genre::gospel;
    if(!blues&&!approach&&g!=Genre::neoSoul&&g!=Genre::deepHouse)return;
    if(p.settings.vocalsPresent || int(p.tracks.size())<=leadTrack)return;
    auto& t=p.tracks[leadTrack];
    if(t.locked||t.freeTimeline||t.engine.pattern>=0||t.instrument=="sample")return;
    const auto plan=identity(p);
    for(int i=0;i<int(t.clips.size());++i){
        auto& c=t.clips[i];
        if(!fresh(leadTrack,i)||c.locked||c.audioOffset>=0||c.loopLength>0)continue;
        const double at=p.clipStart(leadTrack,i);
        const int si=p.sectionAtBeat(at+.01);
        if(si<0||p.sections[si].type!=Section::main)continue;
        const auto h=activeHarmony(p,si);
        int last=-1;
        std::vector<Note> line;
        for(auto n:c.notes){
            const int phrase=int(n.start/(plan.span(si)*4));
            const auto ch=chordAtBeat(h,at+n.start+.01);
            const int iv=(n.pitch-ch.rootPc+120)%12;
            const bool shortTurn=blues||(approach && (plan.seed+phrase)%2);
            const double duration=shortTurn?.125:.625;
            int delta=0;
            if(blues && iv==ch.fifth)delta=-1;
            else if(!blues && shortTurn && iv==ch.third)delta=-1;
            else if(!shortTurn && iv==0 && ch.ninth>0 && ch.ninth%12==2)delta=2;
            else if(!shortTurn && iv==ch.fifth && ch.thirteenth>0 && ch.thirteenth%12==9)delta=2;
            if(delta && phrase!=last && n.length>=duration+.24 &&
               n.pitch+delta>=t.engine.rangeLow && n.pitch+delta<=t.engine.rangeHigh &&
               chordAtBeat(h,at+n.start+duration+.01).rootPc==ch.rootPc){
                auto colour=n;
                colour.length=duration-.02;
                colour.pitch+=delta;
                line.push_back(colour);
                n.start+=duration;n.length-=duration;
                last=phrase;
            }
            line.push_back(n);
        }
        if(last>=0)c.notes=std::move(line);
    }
}

// Anticipate only an existing pickup, never add an attack. Transpose the
// complete voicing to the next root and adapt its quality as a unit.
static void latinAnticipation(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.settings.genre!=latinHouseGenre)return;
    constexpr int ti=0; // comping only, bass pickups belong to rhythmSection
    {
        auto& t=p.tracks[ti];
        if(t.locked||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;
        for(int i=0;i<int(t.clips.size());++i){
            auto& c=t.clips[i];
            if(!fresh(ti,i)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;
            const double at=p.clipStart(ti,i);
            const int si=p.sectionAtBeat(at+.01);
            if(si<0 || (p.sections[si].type!=Section::main&&p.sections[si].type!=Section::drop))continue;
            const auto h=activeHarmony(p,si);
            const auto& scale=sgk::scaleIntervals(h.scale);
            for(auto& n:c.notes){
                const double b=at+std::round(n.start*4)*.25;
                const double next=b+.5;
                const int step=int(std::lround((next-h.harmonyOrigin)*4));
                if(step%h.chordSteps || next>=p.sectionStart(si+1))continue;
                // under a singer the anticipation is subordinate: the comp pushes only in the bars the voice leaves free
                if(p.settings.vocalsPresent){const double s0=p.sectionStart(si);if(sungBar(p,(int)std::floor((b-s0)/4.+1e-6),(int)std::floor(b/4.+1e-6)))continue;}
                const auto a=chordAtBeat(h,b+.01),z=chordAtBeat(h,next+.01);
                int iv=(n.pitch-a.rootPc+120)%12;
                if(a.rootPc==z.rootPc)continue;
                if(iv==a.third)iv=z.third;
                else if(iv==a.fifth)iv=z.fifth;
                else if(iv==a.seventh)iv=z.seventh;
                else if(iv!=0)continue;
                if(iv<0)continue;
                const int q=n.pitch+(z.rootPc+iv-n.pitch+126)%12-6;
                // Do not sustain a borrowed alteration over the outgoing harmony.
                if(std::find(scale.begin(),scale.end(),(q-h.key+120)%12)==scale.end())continue;
                if(q>=std::max(t.engine.rangeLow,40)&&q<=std::min(t.engine.rangeHigh,96))n.pitch=q;
            }
            tidyNotes(c,p.clipLength(ti,i));
        }
    }
}

static void claveLead(Project& p,const std::function<bool(int,int)>& fresh);
// THE LINE OVER THE REAL BASS: on a drop's chord change the lead's note that doubles the pitch class the bass is playing
// there (an octave with the bass, the weakest sound on a change) moves to the chord's third when that is two semitones
// away or less and in the key: the guide tone over the bass's root. Strong onsets only, never a phrase's first note.
static void leadOverBass(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||p.tracks[1].mute)return;auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.engine.pattern>=0||t.instrument=="sample"||t.freeTimeline)return;
    std::vector<std::pair<double,Note>> bass;for(size_t ci=0;ci<p.tracks[1].clips.size();++ci){const double at=p.clipStart(1,(int)ci);for(const auto& n:p.tracks[1].clips[ci].notes)bass.push_back({at+n.start,n});}
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(leadTrack,(int)ci))continue;const double at=p.clipStart(leadTrack,(int)ci);
        for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];const double b=at+n.start;if(std::abs(b-std::round(b))>.05||std::fmod(b+1e-6,16.)<=.1)continue;
            const int si=p.sectionAtBeat(b+.01);if(si<0||p.sections[(size_t)si].type!=Section::drop)continue;const auto h=activeHarmony(p,si);
            const auto now=chordAtBeat(h,b+.01),before=chordAtBeat(h,b-.49);if(now.rootPc==before.rootPc&&now.third==before.third)continue;
            int low=-1;for(const auto& [ba,bn]:bass)if(ba<=b+.05&&ba+bn.length>b+.05)low=bn.pitch;if(low<0)continue;
            if(((n.pitch-low)%12+12)%12!=0)continue;
            const auto& iv=sgk::scaleIntervals(h.scale);
            for(int d:{1,-1,2,-2}){const int q=n.pitch+d;if(((q-now.rootPc)%12+12)%12!=now.third%12)continue;if(std::find(iv.begin(),iv.end(),((q-h.key)%12+12)%12)==iv.end())continue;
                if(q<std::max(36,t.engine.rangeLow)||q>std::min(100,t.engine.rangeHigh))continue;n.pitch=q;break;}}}}
static void leadBreath(Project& p,const std::function<bool(int,int)>& fresh);
static void leadLine(Project& p,const std::function<bool(int,int)>& fresh);
// THE BAND BREATHES AT THE FORM: at every eight-bar boundary inside a verse or a drop, a keys or guitar chord held into the
// boundary lets go an 8th early (one tied over it is struck again on the boundary), so the next eight bars start on air
// and a fresh attack, the way a band lifts its hands at a phrase. Never a
// note shorter than a beat (it already breathes), never one that starts on the boundary; only takes this generation wrote.
static void bandBreath(Project& p,const std::function<bool(int,int)>& fresh){
    for(int ti:{0,3}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample")continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);std::vector<Note> restruck;
            for(auto& n:c.notes){const double a=at+n.start,e=a+n.length;if(n.length<1.-1e-6)continue;const int si=p.sectionAtBeat(a+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
                if(type!=Section::drop&&type!=Section::main)continue;const double s0=p.sectionStart(si),s1=s0+p.sections[(size_t)si].bars*4.;
                for(double B=s0+32.;B<s1-1e-6;B+=32.){
                    if(a<B-1.+1e-6&&e>B-.5+1e-6&&e<=B+1e-6){n.length=B-.5-a-1./64.;break;}
                    // a chord tied over the boundary breathes too and is struck again on it: the next eight bars start on a
                    // fresh attack, the way a player lifts and comes back in
                    if(a<B-1.+1e-6&&e>B+.25){Note again=n;again.start=B-at;again.length=e-B;again.velocity=std::max(1,n.velocity-4);n.length=B-.5-a-1./64.;restruck.push_back(again);break;}}}
            if(!restruck.empty()){c.notes.insert(c.notes.end(),restruck.begin(),restruck.end());std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& x,const Note& y){return x.start<y.start;});}}}
    // UNDER A SINGER THE BAND STEPS BACK, AND THE STEP FOLLOWS THE SONG: in the bars the voice sings, the keys, guitar
    // and pad play softer (the dynamic subordinate to the voice, not only the lead switched off). The first verse leaves
    // the voice the most room (-10), later verses less (-7), the drop the least (-5: the chorus rides on the full band);
    // the step is as deep as the voice is present: whole inside a phrase, a little less as it opens, a good half in the bar where it
    // closes and the band can come forward again;
    // the free bar right after a sung phrase answers the singer a touch louder (+4). Read from the form and the vocal
    // bars only, so every scope agrees.
    if(p.settings.vocalsPresent){const auto plan=identity(p);for(int ti:{0,2,3}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample")continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);
            for(auto& n:c.notes){const double b=at+n.start;const int si=p.sectionAtBeat(b+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
                const int bar=(int)std::floor((b-p.sectionStart(si))/4.+1e-6),song=(int)std::floor(b/4.+1e-6);
                if(sungBar(p,bar,song)){const int depth=(int)std::lround((type==Section::drop?5:plan.at(si).occurrence==0?10:7)*voiceWeight(p,si,bar));n.velocity=std::max(1,n.velocity-depth);}
                else if(bar>0&&sungBar(p,bar-1,song-1))n.velocity=std::min(127,n.velocity+4);}}}}}
static void buildupPreview(Project& p,const std::function<bool(int,int)>& fresh);
static void verseDrumRoom(Project& p,Scope scope,int track,int section,int lastClip,bool ghosts);
// THE INTERLOCK: who plays each offbeat 16th, decided for the band in two-bar windows (verse, chorus and break).
// Priority follows the song plan: the section's soloist, then the lead, keys, guitar, strings. On an offbeat 16th at
// most two melodic parts strike (in Afro and Latin three, two where the bass, the kick or the congas already play it); a third, lower in
// priority, leaves that attack (a whole chord, never a long held one, never more than a fifth of its take, a third of
// each two-bar window). A hit the whole band plays with the drums on an 8th is an ensemble hit and stays.
// Decided on the written grid, so NEW FEEL never changes who plays.
static void tradeAttacks(Project& p,const std::function<bool(int,int)>& fresh){
    const auto plan=identity(p);const PhraseAccents turns(p);
    // the ceiling holds in every style: with the singer (the lead line is the guide and keeps its attacks, the band gives
    // way around it) and in the electronic styles (stabs and riff share the offbeats like any band)
    if(int(p.tracks.size())<=leadTrack)return;
    auto drumAt=[&](double b){for(int ti:{4,5,6}){const auto& t=p.tracks[(size_t)ti];if(t.mute)continue;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);if(b<at-.1||b>at+p.clipLength(ti,(int)ci)+.1)continue;for(const auto& n:t.clips[ci].notes)if(std::abs(at+n.start-b)<1./24.)return true;}}return false;};
    for(int si=0;si<int(p.sections.size());++si){
        const auto type=p.sections[si].type;if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;
        const int focus=p.settings.guitarLead?3:plan.soloist(si);
        std::vector<int> order{focus};for(int ti:{leadTrack,0,3,2})if(std::find(order.begin(),order.end(),ti)==order.end())order.push_back(ti);
        const double s0=p.sectionStart(si),s1=s0+p.sections[si].bars*4.;
        // every part's attacks on the 16th grid, by absolute step
        struct Part{int ti=-1;Clip* clip=nullptr;double at=0;bool edit=false;std::map<long,std::vector<size_t>> attacks;size_t removed=0;};
        std::vector<Part> parts;
        for(int ti:order){auto& t=p.tracks[(size_t)ti];if(t.mute||t.freeTimeline||si>=int(t.clips.size()))continue;auto& c=t.clips[(size_t)si];if(c.loopLength>0||c.audioOffset>=0||c.notes.empty())continue;
            Part part;part.ti=ti;part.clip=&c;part.at=p.clipStart(ti,si);
            part.edit=ti!=focus&&ti!=leadTrack&&!t.locked&&!c.locked&&t.instrument!="sample"&&fresh(ti,si);
            for(size_t j=0;j<c.notes.size();++j){const double b=part.at+c.notes[j].start;if(b<s0-1e-6||b>=s1)continue;double line=0;part.attacks[std::lround((ti==0&&pushedOver(p,b,b+c.notes[j].length,&line)?line:b)*4)].push_back(j);}
            // the keys are read with their pushes back on the line, without the last 8th an early change clears: before the
            // pushes are written and after, the other parts decide alike
            if(ti==0)for(int bar=1;bar<p.sections[si].bars;++bar)if(anticipatedLine(p,si,bar)){const long line=std::lround((s0+bar*4.)*4);if(part.attacks.count(line)){part.attacks.erase(line-1);part.attacks.erase(line-2);}}
            parts.push_back(std::move(part));}
        // THE DECLARED CEILING (a ceiling, not a target: where two parts or fewer meet, the interlock does nothing by design):
        // at most this many melodic parts attack one offbeat (two, three in Afro and Latin), and never
        // fewer than two: one part alone on every offbeat would starve the comp, and a floor of one would differ by scope
        const size_t room=(size_t)grammar(p.settings.genre).interlock;   // the style's own layering: two parts, three in Afro and Latin
        // the rhythm section counts: an offbeat the bass, the kick or (in Afro and Latin) the congas, snare and closed hat already play leaves one
        // melodic part less room there, never fewer than two (with one, which part keeps the offbeat would depend on what
        // the others already gave up: a part regenerated alone would decide otherwise than the whole song). Read by attack: rhythmSection after this pass only
        // trims the bass's lengths and octave, except in Latin, where it relinks the tumbao (there the bass is not read)
        std::map<long,int> rhythm;
        {std::vector<int> section{4+(int)fgd::Lane::kick};if(p.settings.genre!=latinHouseGenre)section.push_back(1);if(isAfroLatinGenre(p.settings.genre)){section.push_back(4+(int)fgd::Lane::conga);section.push_back(4+(int)fgd::Lane::snare);section.push_back(4+(int)fgd::Lane::closedHat);}
         for(int ti:section){if(ti>=(int)p.tracks.size())continue;const auto& t=p.tracks[(size_t)ti];if(t.mute||si>=(int)t.clips.size())continue;std::set<long> hit;
            for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(b>=s0-1e-6&&b<s1)hit.insert(std::lround(b*4));}}
            for(long st:hit)++rhythm[st];}}
        auto roomAt=[&](long step){const auto it=rhythm.find(step);return it==rhythm.end()?room:std::max<size_t>(2,room-std::min<size_t>(room,(size_t)it->second));};
        if(parts.size()<=1)continue;
        std::set<long> steps;for(const auto& part:parts)for(const auto& e:part.attacks)steps.insert(e.first);
        std::vector<std::vector<char>> gone(parts.size());for(size_t k=0;k<parts.size();++k)gone[k].assign(parts[k].clip->notes.size(),0);
        // the budget is spread over the section: in each two-bar window a part gives up at most a third of its attacks there
        // (one at least), so the first bars never spend what the whole section may give
        std::vector<std::map<long,size_t>> windowNotes(parts.size()),windowRemoved(parts.size());
        for(size_t k=0;k<parts.size();++k)for(const auto& e:parts[k].attacks)windowNotes[k][(e.first-std::lround(s0*4))/32]+=1;
        // the most crowded offbeats are cleared first: the budget goes where three parts meet before where the bass narrows the room
        std::vector<std::pair<long,long>> crowd;for(long step:steps){if(step%4==0)continue;long n=0;for(const auto& part:parts)n+=part.attacks.count(step)?1:0;crowd.push_back({-n,step});}
        std::stable_sort(crowd.begin(),crowd.end());
        for(const auto& cs:crowd){const long step=cs.second;std::vector<size_t> on;for(size_t k=0;k<parts.size();++k)if(parts[k].attacks.count(step))on.push_back(k);
            const size_t here=roomAt(step);if(on.size()<=here)continue;
            if(step%2==0&&on.size()==parts.size()&&drumAt(step*.25))continue;   // an ensemble hit
            if((turns.at(p,si,step)&~turns.home)>>(((step%16)+16)%16)&1u)continue;   // the phrase's turn: the accent the band takes together
            const long window=(step-std::lround(s0*4))/32;
            for(size_t r=on.size();r-->0&&on.size()>here;){const size_t k=on[r];auto& part=parts[k];if(!part.edit)continue;const auto& voices=part.attacks[step];
                bool held=false;for(size_t j:voices)held=held||part.clip->notes[j].length>=1.;if(held)continue;
                // counted in attacks, not voices: NEW FEEL may voice a strum with one note more or less, never moves the budget
                if((part.removed+1)*5>part.attacks.size())continue;
                if((windowRemoved[k][window]+1)*3>std::max<size_t>(3,windowNotes[k][window]))continue;
                for(size_t j:voices)gone[k][j]=1;part.removed+=1;windowRemoved[k][window]+=1;on.erase(on.begin()+(long)r);}}
        for(size_t k=0;k<parts.size();++k){if(!parts[k].removed)continue;auto& c=*parts[k].clip;std::vector<Note> kept;for(size_t j=0;j<c.notes.size();++j)if(!gone[k][j])kept.push_back(c.notes[j]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(parts[k].ti,si));}
    }
}

// THE VERSE COMP IS WRITTEN IN PHRASES: after every pass that thins, trades or makes room, the closing bar of each verse
// phrase (the plan's span) rhymes the opening bar's comp: its attacks on beats one to three that the opening bar does not
// play leave (whole attacks, never a voice; beat four stays the bar's own, it leads into the next phrase). Only ever
// removes, and only when an attack in common stays: no new collision, the bar is never left empty. Afro and Latin keep
// the montuno and the guitar figure whole. Read from the clip itself, so every scope agrees.
static void verseRhyme(Project& p,const std::function<bool(int,int)>& fresh){
    if(isAfroLatinGenre(p.settings.genre)||p.tracks.size()<4)return;const auto plan=identity(p);const auto family=grammar(p.settings.genre).family;
    for(int ti:{0,3}){if(ti==0&&(family==HookFamily::sung||family==HookFamily::pulse))continue;   // the held keys already rhyme in phraseComp: their sparse chords keep the take's own variety
        if(ti==3&&!grammar(p.settings.genre).guitarComp)continue;   // a guitar that does not comp (a riff, a line) is not rhymed as a comp
        auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.instrument=="sample"||t.freeTimeline||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
            const int span=plan.at(si).rhythmSpan;if(span<2)continue;const double s0=p.sectionStart(si)-at,s1=s0+p.sections[(size_t)si].bars*4.;
            const auto key=[](double x){return std::lround(x*4.);};   // the 16th the attack sits on
            for(double ph=s0;ph+span*4.<=std::min(len,s1)+1e-6;ph+=span*4.){const double last=ph+(span-1)*4.;
                // under a singer the closing bar is already the band's quietest (vocal space, softer comp): not thinned again
                if(p.settings.vocalsPresent&&sungBar(p,(int)std::floor((last-s0)/4.+1e-6),(int)std::floor((at+last)/4.+1e-6)))continue;
                std::set<long> open,close;for(const auto& n:c.notes){if(n.start>=ph-1./32.&&n.start<ph+3-1./32.)open.insert(key(n.start-ph));if(n.start>=last-1./32.&&n.start<last+3-1./32.)close.insert(key(n.start-last));}
                if(open.empty())continue;bool common=false;for(long k:close)common=common||open.count(k);if(!common)continue;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=last-1./32.&&n.start<last+3-1./32.&&!open.count(key(n.start-last));}),c.notes.end());}}}
}
// THE VERSE NEVER STRUMS MORE THAN ITS DROP: what verseDrumRoom does for the hats, for the keys and the guitar. When a part's verses
// strike more often than its own drops (Disco's 16th guitar did), they let go of soft 16ths between the 8ths that are not the
// song's accents, down to the drops' rate, a third of a take at most. Read from the part itself, away from the bar lines the later
// passes push over. Afro, Latin and the machine styles keep their figures.
static void verseBandRoom(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre)||p.tracks.size()<4)return;const PhraseAccents accents(p);const auto seed=identity(p).seed;
    for(int ti:{0,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        const auto rate=[&](Section type){double strokes=0,bars=0;for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=type||sec.bars<4)continue;bars+=sec.bars-2;
            std::set<long> on;for(const auto& n:t.clips[(size_t)si].notes){const long k=gridStep(n.start);if(k>=16&&k<(sec.bars-1)*16L&&k%16>0&&k%16<14)on.insert(k);}strokes+=(double)on.size();}return bars>0?strokes/bars:0.;};
        const double verse=rate(Section::main),drop=rate(Section::drop);if(drop<=0||verse<=drop*1.02)continue;const double share=(verse-drop)/verse;
        for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];if(p.sections[ci].type!=Section::main||c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<8||!fresh(ti,(int)ci))continue;
            const long origin=std::lround(p.sectionStart((int)ci)*4);std::map<long,std::vector<size_t>> strokes;for(size_t i=0;i<c.notes.size();++i)strokes[gridStep(c.notes[i].start)].push_back(i);
            std::vector<std::pair<unsigned,long>> leave;for(const auto& e:strokes){const long k=e.first;if(k%2==0||k<0||((accents.at(p,(int)ci,origin+k)>>(k%16))&1u)||strokes.count(k-1)==0)continue;   // (a 16th hung on an 8th: an ornament, never the figure's own push)
                leave.push_back({(unsigned)(mix(seed^0x510e527fU^(std::uint32_t)(origin+k)*0x9e3779b1U^(std::uint32_t)ti*0x85ebca6bU)%1000),k});}
            std::stable_sort(leave.begin(),leave.end());const size_t want=std::min(strokes.size()/3,(size_t)std::lround(strokes.size()*share));
            std::vector<char> out(c.notes.size(),0);size_t gone=0;for(const auto& e:leave){if(gone>=want)break;for(size_t i:strokes[e.second])out[i]=1;++gone;}
            if(gone){std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!out[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);}}}
}
// WHO PLAYS THE PIANO: one player per song, drawn from its seed among those the style would call, and heard in every verse and drop.
// - the SUSTAINER lets each chord ring into the next and strikes less: a repeated off-beat of the same voicing is tied over;
// - the PERCUSSIVE player cuts: off-beats as short stabs, the beats a little longer, always the whole hand;
// - the SHELL player leaves the root to the bass, in the bars where the bass plays it, and says the chord with its third and seventh, the whole voicing on the accents only;
// - the SINGER walks a second melody on top: over a chord that comes back the top voice climbs for a bar and comes down in the next,
//   chord tones a third or a fourth apart.
// The accents (and the phrase's turn) keep the whole chord. Afro and Latin (the montuno), the machine styles and a pattern you chose
// stay as written. Before the lead clears the piano, so the melody is fitted to this player. From the clip and the harmony alone.
enum class PianoHand { sustainer, percussive, shell, singer };
static PianoHand pianoHand(const Project& p){
    const auto pick=mix(identity(p).seed^0x3c6ef372U);using H=PianoHand;
    switch(Genre(normaliseGenre(p.settings.genre))){
        case Genre::soulful:case Genre::gospel:case Genre::neoSoul:{static constexpr H pool[]{H::sustainer,H::shell,H::singer,H::singer,H::shell};return pool[pick%5];}
        case Genre::deepHouse:case Genre::chill:{static constexpr H pool[]{H::sustainer,H::sustainer,H::shell,H::singer};return pool[pick%4];}
        case Genre::pianoHouse:case Genre::ninetiesHouse:{static constexpr H pool[]{H::percussive,H::singer,H::singer,H::sustainer};return pool[pick%4];}
        default:{static constexpr H pool[]{H::percussive,H::percussive,H::shell,H::singer};return pool[pick%4];}}
}
static void pianoPlayer(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.tracks.empty()||isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre))return;auto& t=p.tracks[0];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    const auto hand=pianoHand(p);const PhraseAccents accents(p);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4)continue;
        const double at=p.clipStart(0,(int)ci),len=p.clipLength(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        if(std::any_of(c.notes.begin(),c.notes.end(),[](const Note& n){return n.articulationKey;}))continue;
        const auto h=activeHarmony(p,si);std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
        struct Attack{double start;long k;std::vector<size_t> v;};std::vector<Attack> line;
        for(size_t i=0;i<c.notes.size();++i){if(line.empty()||c.notes[i].start-line.back().start>=.11)line.push_back({c.notes[i].start,gridStep(at+c.notes[i].start),{}});line.back().v.push_back(i);}
        for(auto& a:line)std::stable_sort(a.v.begin(),a.v.end(),[&](size_t x,size_t y){return c.notes[x].pitch<c.notes[y].pitch;});
        const auto chordOf=[&](long k){return chordAtBeat(h,k/4.+.01);};const auto oneChord=[&](long a,long b){const auto x=chordOf(a),y=chordOf(b);return x.rootPc==y.rootPc&&x.third==y.third&&x.fifth==y.fifth&&x.seventh==y.seventh;};
        const auto accent=[&](long k){return k%4==0||((accents.at(p,si,k)>>(((k%16)+16)%16))&1u);};
        std::vector<char> out(c.notes.size(),0);
        // (the bar that closes a phrase of the drop keeps its written cadence: the hand answers itself there)
        if(type==Section::drop&&hand!=PianoHand::sustainer)line.erase(std::remove_if(line.begin(),line.end(),[&](const Attack& a){return (long)std::floor((a.k/4.-p.sectionStart(si))/4.+1e-9)%4==3;}),line.end());
        const auto until=[&](size_t i){return (i+1<line.size()?line[i+1].start:len)-1./64.;};
        const auto ring=[](Note& n,double stop){n.length=std::max(n.length,stop-n.start);};
        std::vector<int> top;for(const auto& a:line)top.push_back(c.notes[a.v.back()].pitch);
        if(hand==PianoHand::sustainer){size_t from=0;for(size_t i=0;i<line.size();++i){const auto& a=line[i];const auto& prev=line[from];
                const bool again=i>0&&a.v.size()==prev.v.size()&&a.v.size()>=2&&std::equal(a.v.begin(),a.v.end(),prev.v.begin(),[&](size_t x,size_t y){return c.notes[x].pitch==c.notes[y].pitch;});
                if(type==Section::main&&again&&!accent(a.k)&&a.k-prev.k<=6&&oneChord(prev.k,a.k)){for(size_t j:a.v)out[j]=1;for(size_t j:prev.v)ring(c.notes[j],std::min(until(i),prev.start+4.));continue;}
                for(size_t j:a.v){double stop=std::min(until(i),a.start+4.);for(long k=a.k+1;k<a.k+16&&at+stop>k/4.;++k)if(!oneChord(a.k,k)){stop=std::min(stop,k/4.-at-1./64.);break;}ring(c.notes[j],stop);}from=i;}}
        else if(hand==PianoHand::percussive){for(const auto& a:line)for(size_t j:a.v)c.notes[j].length=std::min(c.notes[j].length,a.k%4==0?.42:.2);}
        else if(hand==PianoHand::shell){
            // the root is the bass's only in the bars where the bass really plays it (a push of the bass belongs to the bar it announces)
            const auto bassSays=[&](long k,int root){if((int)p.tracks.size()<2||p.tracks[1].mute)return false;const auto& b=p.tracks[1];const double from=std::floor(k/16.)*4.-.55,to=from+4.;
                for(size_t x=0;x<b.clips.size();++x){const double ba=p.clipStart(1,(int)x);if(ba>=to||ba+p.clipLength(1,(int)x)<=from)continue;for(const auto& n:b.clips[x].notes)if(ba+n.start>=from&&ba+n.start<to&&((n.pitch-root)%12+12)%12==0)return true;}return false;};
            for(const auto& a:line){if(a.v.size()<3)continue;const auto ch=chordOf(a.k);size_t left=a.v.size();const auto rel=[&](size_t j){return ((c.notes[j].pitch-ch.rootPc)%12+12)%12;};
                if(bassSays(a.k,ch.rootPc))for(size_t x=0;x+1<a.v.size()&&left>2;++x)if(rel(a.v[x])==0){out[a.v[x]]=1;--left;}
                if(accent(a.k))continue;
                // off the accents, the guide tones: what is neither the third nor the seventh gives way, from the bottom, down to two notes
                for(size_t x=0;x<a.v.size()&&left>2;++x){const int q=rel(a.v[x]);if(out[a.v[x]]||q==ch.third%12||(ch.seventh>0&&q==ch.seventh%12))continue;out[a.v[x]]=1;--left;}}}
        else {long phrase=-1;int last=-1;for(size_t i=0;i<line.size();++i){const auto& a=line[i];if(a.v.size()<2){last=top[i];continue;}
                const long bar=(long)std::floor((a.k/4.-p.sectionStart(si))/4.+1e-9);if(bar/2!=phrase||last<0||!oneChord(line[i-1].k,a.k)){phrase=bar/2;last=top[i];continue;}
                if(top[i]!=top[i-1])  {last=top[i];continue;}   // the voicing already moved its top
                const auto ch=chordOf(a.k);const int second=c.notes[a.v[a.v.size()-2]].pitch,way=bar%2==0?1:-1,ceiling=std::min({83,p.settings.vocalsPresent?76:83,top[i]+7}),floorTop=std::max(second+2,top[i]-5);int best=-1;
                for(int d=1;d<=5&&best<0;++d)for(int dir:{way,-way}){const int q=last+dir*d;if(q<floorTop||q>ceiling)continue;const int x=((q-ch.rootPc)%12+12)%12;if(x!=0&&x!=ch.third%12&&x!=ch.fifth%12&&!(ch.seventh>0&&x==ch.seventh%12)&&!(ch.ninth>0&&x==ch.ninth%12))continue;if(dir==way||d<=4){best=q;break;}}
                if(best>=0){c.notes[a.v.back()].pitch=best;last=best;}}}
        std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!out[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,len);}
}
// the first bar the singer leaves free in eight, from a section's bar (its third bar when they sing throughout or never)
static int themeRest(const Project& p,int songBar,int from){for(int k=1;k<7;++k)if(!sungBar(p,from+k,songBar+from+k))return k;return 2;}
// where the band states the theme (see themeThread), from the plan alone: the bar, whether it is the hook's answer, whether only its head
struct ThemePlace{int bar;bool answer,fragment;};
// WHO ASKS AGAIN: the lead said the hook, rested a bar and came back on the fifth, in every song. In some of them the player who has been
// developing the idea asks this time and the lead answers from the sixth bar: the keys, or the guitar where it carries the tune. One choice per
// song, in its first drop only (the last one brings the lead home); the machine loops and the Afro and Latin figures keep their player.
struct HandOver{int section=-1,track=0;};
static HandOver handOver(const Project& p){
    if(p.settings.vocalsPresent||isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre))return {};
    int si=0;while(si<(int)p.sections.size()&&p.sections[(size_t)si].type!=Section::drop)++si;if(si==(int)p.sections.size()||p.sections[(size_t)si].bars<16)return {};
    const auto g=(Genre)normaliseGenre(p.settings.genre);const bool riff=g==Genre::pianoHouse||g==Genre::ninetiesHouse||g==Genre::pianoJack||g==Genre::danceStabs,song=g==Genre::soulful||g==Genre::gospel||g==Genre::neoSoul;
    const unsigned dice=mix(identity(p).seed^0x3d4d51cbU);if((dice>>4)%100>=(riff||song?55u:40u))return {};
    const bool strings=(g==Genre::discoHouse||g==Genre::neoSoul||g==Genre::soulful)&&(dice>>16)%3==0;return {si,strings?3:0};
}
static std::vector<ThemePlace> themePlaces(const Project& p,int si){
    std::vector<ThemePlace> places;const auto& sec=p.sections[(size_t)si];if(sec.bars<8||isAfroLatinGenre(p.settings.genre))return places;const auto plan=identity(p);const bool sung=plan.family==HookFamily::sung,again=plan.at(si).occurrence>0;
    if(sec.type==Section::drop){if(handOver(p).section==si)places.push_back({4,false,false});}
    else if(sec.type==Section::intro)places.push_back({sec.bars-4,false,true});
    else if(sec.type==Section::outro)places.push_back({2,false,true});
    else if(sec.type==Section::breakdown&&isElectronicGenre(p.settings.genre)){places.push_back({sec.bars-4,false,false});places.push_back({sec.bars-2,true,false});}   // the held pad turns into the riff that is about to return
    else if(sec.type==Section::main)for(int b=0;b+8<=sec.bars;b+=8){
        if(p.settings.vocalsPresent){if(again)places.push_back({b+themeRest(p,int(std::lround(p.sectionStart(si)/4)),b),false,false});continue;}   // (the second verse's reply: see below)
        if(!sung)places.push_back({b+2,false,false});if(again)places.push_back({b+6,true,false});}
    return places;
}
// the last drop's opening phrase, where the comp of the first drop comes back (see dropReturn): from the form alone
static int returnsFrom(const Project& p,int si){
    if(isAfroLatinGenre(p.settings.genre)||p.sections[(size_t)si].type!=Section::drop||p.sections[(size_t)si].bars<8)return -1;int first=-1;
    for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){if(k>si)return -1;if(first<0)first=k;}
    return first==si||p.sections[(size_t)first].bars<8?-1:first;
}
static bool themeBar(const Project& p,int si,int bar){if(bar<3&&returnsFrom(p,si)>=0)return true;const auto places=themePlaces(p,si);return std::any_of(places.begin(),places.end(),[&](const ThemePlace& x){return x.bar==bar;});}
// a pitch that would grind a semitone against another part for a quarter beat or more
static bool bandRubs(const Project& p,int ti,double from,double to,int q){
    for(int other:{0,2,3,leadTrack}){if(other==ti)continue;const auto& o=p.tracks[(size_t)other];if(o.mute)continue;for(size_t k=0;k<o.clips.size();++k){const double oa=p.clipStart(other,(int)k);if(oa>=to||oa+p.clipLength(other,(int)k)<=from)continue;
            for(const auto& n:o.clips[k].notes){const int d=std::abs(n.pitch-q)%12;if((d==1||d==11)&&std::min(to,oa+n.start+n.length)-std::max(from,oa+n.start)>=.25)return true;}}}
    return false;
}
// THE LAST DROP COMES HOME, THEN GOES ON: the hook returned over a piano that had become another one. The first phrase of the last drop is
// struck where the first drop's was, with this drop's own voicings; from the fifth bar the piano is free to grow. Only the 16ths of the
// first drop are read, so either drop regenerated alone agrees. A bar whose chords have no voicing to borrow stays as written.
static void dropReturn(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.tracks.empty())return;auto& t=p.tracks[0];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){const int first=returnsFrom(p,si);if(first<0||!fresh(0,si))continue;auto& c=t.clips[(size_t)si];const auto& model=t.clips[(size_t)first];
        const auto plain=[](const Clip& x){return x.loopLength<=0&&x.audioOffset<0&&x.span<=0&&x.notes.size()>=4;};if(c.locked||!plain(c)||!plain(model))continue;
        const auto h=activeHarmony(p,si);const double at=p.sectionStart(si);const auto chordOf=[&](long k){return chordAtBeat(h,at+k/4.+.01);};
        for(int bar=0;bar<3;++bar){const long w=bar*16L;std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);   // (the bar that closes the phrase keeps its own cadence)
            const auto strokesOf=[&](const Clip& x){std::map<long,std::vector<size_t>> out;for(size_t i=0;i<x.notes.size();++i){const long k=gridStep(x.notes[i].start);const auto prev=out.find(k-1);const bool rolled=prev!=out.end()&&x.notes[i].start-x.notes[prev->second.front()].start<.11;out[rolled?k-1:k].push_back(i);}return out;};
            const auto mine=strokesOf(c);Clip sorted;sorted.notes=model.notes;std::stable_sort(sorted.notes.begin(),sorted.notes.end(),byStartPitch);const auto theirs=strokesOf(sorted);
            std::vector<long> want;for(const auto& e:theirs)if(e.first>=w&&e.first<w+15)want.push_back(e.first);if(want.empty())continue;
            double swing[2]{};int heard[2]{};bool keysw=false;for(const auto& e:mine){swing[e.first&1]+=c.notes[e.second.front()].start-e.first/4.;++heard[e.first&1];}for(const auto& n:c.notes)keysw=keysw||n.articulationKey;if(keysw)break;for(int i=0;i<2;++i)if(heard[i])swing[i]/=heard[i];
            std::vector<Note> written;bool whole=true;
            for(size_t i=0;i<want.size();++i){const long k=want[i];const auto now=chordOf(k);long from=-1;for(const auto& e:mine){if(e.first<w-16||e.first>=w+16||e.second.size()<2)continue;const auto ch=chordOf(e.first);if(ch.rootPc!=now.rootPc||ch.third!=now.third||ch.fifth!=now.fifth||ch.seventh!=now.seventh)continue;if(from<0||std::abs(e.first-k)<std::abs(from-k))from=e.first;}
                if(from<0){whole=false;break;}
                const auto& voices=mine.at(from);const double first0=c.notes[voices.front()].start,start=from==k?first0:k/4.+swing[k&1],until=(i+1<want.size()?want[i+1]:w+16)/4.-1./32.;std::vector<Note> chord;
                for(size_t j:voices){auto n=c.notes[j];n.start=start+(n.start-first0);n.length=std::max(.1,std::min(n.length,until-n.start));if(from==k||!bandRubs(p,0,at+n.start,at+n.start+n.length,n.pitch))chord.push_back(n);}
                if(chord.size()<2){whole=false;break;}written.insert(written.end(),chord.begin(),chord.end());}
            if(!whole)continue;
            const double a=w/4.-.09,b=(w+15)/4.-.09;c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=a&&n.start<b;}),c.notes.end());
            const double begin=written.front().start;for(auto& n:c.notes)if(n.start<begin&&n.start+n.length>begin)n.length=std::max(1./16.,begin-n.start);
            c.notes.insert(c.notes.end(),written.begin(),written.end());}
        tidyNotes(c,p.clipLength(0,si));}
}
// ONE IDEA THROUGH THE SONG: the drop's hook is heard before and after the drop, in the hands of the band. bandTheme does it for the sung
// styles; here the comp states the hook's rhythm, its top voice following the hook's outline over the chord that is there: a fragment
// (its first half) late in the intro and at the start of the outro, the call in the third bar of a verse phrase, and from the second
// verse its answer in the seventh. The part that leads the section states it. It takes the place of what the bar played, it is not
// added to it. With a singer, only where the voice rests. Afro and Latin keep their figures whole. From the finished hook, the clip
// itself and the harmony: one player regenerated alone states the same thing.
static void themeThread(Project& p,const std::function<bool(int,int)>& fresh){
    if(isAfroLatinGenre(p.settings.genre)||(int)p.tracks.size()<=leadTrack)return;const auto plan=identity(p);
    int drop=0;while(drop<(int)p.sections.size()&&p.sections[(size_t)drop].type!=Section::drop)++drop;if(drop==(int)p.sections.size())return;
    const auto& lead=p.tracks[(size_t)leadTrack];if(lead.mute||lead.freeTimeline||lead.instrument=="sample"||drop>=(int)lead.clips.size())return;
    struct Hit{long step;int pitch;double length;};std::array<std::vector<Hit>,2> cells;
    // (under a singer the drop's melody enters where the voice leaves it: the hook is read from its first bar with two notes)
    long first=0;if(p.settings.vocalsPresent)for(long b=0;b<8;++b){std::set<long> on;for(const auto& n:lead.clips[(size_t)drop].notes){const long k=gridStep(n.start);if(!n.articulationKey&&n.length>=.1&&k>=b*16&&k<b*16+14)on.insert(k);}if(on.size()>=2){first=b*16;break;}}
    for(const auto& n:lead.clips[(size_t)drop].notes){if(n.articulationKey||n.length<.1)continue;const long k=gridStep(n.start)-first;if(k<0||k>=32)continue;auto& cell=cells[(size_t)(k/16)];if(!cell.empty()&&cell.back().step==k%16){cell.back().pitch=std::max(cell.back().pitch,n.pitch);continue;}if(k%16<14&&cell.size()<8)cell.push_back({k%16,n.pitch,n.length});}
    if(cells[0].size()<2)return;const auto origin0=[&](int si){return int(std::lround(p.sectionStart(si)/4));};
    // WITH A SINGER the two verses are answered by two players: the lead in the first, the comp in the second, with the coming hook's rhythm in
    // the first free bar of every eight; there the lead keeps quiet
    if(p.settings.vocalsPresent)for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=Section::main||plan.at(si).occurrence<1||sec.bars<8||!fresh(leadTrack,si)||si>=(int)p.tracks[(size_t)leadTrack].clips.size())continue;
        const auto& comp=p.tracks[(size_t)(plan.at(si).soloist==3?3:0)];auto& l=p.tracks[(size_t)leadTrack];auto& c=l.clips[(size_t)si];if(l.locked||c.locked||c.loopLength>0||c.audioOffset>=0||comp.locked||comp.mute||comp.freeTimeline||comp.instrument=="sample"||(comp.engine.pattern>=0&&!comp.engine.patternAuto))continue;
        for(int b=0;b+8<=sec.bars;b+=8){const double w=(b+themeRest(p,origin0(si),b))*4.;c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=w-.09&&n.start<w+4-.09;}),c.notes.end());for(auto& n:c.notes)if(n.start<w&&n.start+n.length>w)n.length=std::max(1./16.,w-n.start);}}
    for(int ti:{0,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const int si=(int)ci;const auto& sec=p.sections[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.size()<3||sec.bars<8||!fresh(ti,si))continue;
            const int owner=sec.type==Section::drop?handOver(p).track:sec.type==Section::main&&plan.at(si).soloist==3&&!isElectronicGenre(p.settings.genre)?3:0;   // (a machine style's guitar is a few strokes: the keys say it)
            const bool both=sec.type==Section::main&&plan.at(si).occurrence>0&&!p.settings.vocalsPresent&&!isElectronicGenre(p.settings.genre);   // one player says it in the first verse, the two together from the second
            if(ti!=owner&&!both)continue;
            const auto places=themePlaces(p,si);
            if(places.empty())continue;const auto h=activeHarmony(p,si);const double at=p.sectionStart(si),len=p.clipLength(ti,si);const long origin=std::lround(at*4);
            const auto chordOf=[&](long k){return chordAtBeat(h,at+k/4.+.01);};
            const auto rubs=[&](double from,double to,int q){return bandRubs(p,ti,from,to,q);};
            for(auto place:places){if(p.settings.vocalsPresent&&sec.type==Section::main&&sungBar(p,place.bar,int(origin/16)+place.bar))continue;
                auto cell=cells[place.answer&&cells[1].size()>1?1:0];
                // the guitar says the head and goes on with its own figure, so each take of it stays its own
                // (in the drop it takes the lead's place: there the hand says the tune itself, whole)
                const bool tune=sec.type==Section::drop;int octave=0;
                if(tune){int low=127,high=0;for(const auto& x:cell){low=std::min(low,x.pitch);high=std::max(high,x.pitch);}const int bottom=ti==3?57:62,roof=ti==3?std::min(81,t.engine.rangeHigh):84;int miss=1<<20;
                    for(int d:{0,-12,12,-24}){const int out=std::max(0,bottom-low-d)+std::max(0,high+d-roof);if(out<miss){miss=out;octave=d;}}}
                if(!tune&&ti==3&&std::count_if(cell.begin(),cell.end(),[](const Hit& x){return x.step<8;})>=2)place.fragment=true;
                if(place.fragment){cell.erase(std::remove_if(cell.begin(),cell.end(),[](const Hit& x){return x.step>=8;}),cell.end());if(cell.size()<2){cell=cells[0];cell.erase(cell.begin()+2,cell.end());}}
                std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);const long w=place.bar*16L;
                // the voicings of the bar (the one still ringing from the bar before too), and how far this take plays from the grid
                std::map<long,std::vector<size_t>> strokes;double swing[2]{};int heard[2]{};bool keysw=false;
                for(size_t i=0;i<c.notes.size();++i){keysw=keysw||c.notes[i].articulationKey;const long k=gridStep(c.notes[i].start);const auto prev=strokes.find(k-1);const bool rolled=prev!=strokes.end()&&c.notes[i].start-c.notes[prev->second.front()].start<.11;auto& v=strokes[rolled?k-1:k];if(v.empty()){swing[k&1]+=c.notes[i].start-k/4.;++heard[k&1];}v.push_back(i);}
                if(keysw)break;for(int i=0;i<2;++i)if(heard[i])swing[i]/=heard[i];
                std::vector<long> sources;for(const bool spoken:{true,false}){if(!sources.empty())break;for(const auto& e:strokes){if(e.first<w-16||e.first>=w+14||e.second.size()<2)continue;int loud=0;for(size_t j:e.second)loud=std::max(loud,c.notes[j].velocity);if(!spoken||loud>=70)sources.push_back(e.first);}}if(sources.empty())continue;   // (a theme is spoken: the ghost touches between the chords are no voicing for it)
                std::vector<Note> written;int base=-1;size_t placed=0;const long upto=place.fragment?8:14;
                // THE TUNE IS HEARD WHOLE: chosen one note at a time, a note the band left no room for bent the ones after it, and a rise came back as a fall. The
                // hand weighs the whole bar: near the lead's notes, up where it goes up, down where it goes down, the same key where it repeats.
                std::vector<int> sings(cell.size(),-1);
                if(tune){const auto& steps=sgk::scaleIntervals(h.scale);std::vector<std::vector<std::pair<int,int>>> choices(cell.size());
                    for(size_t i=0;i<cell.size();++i){const long k=w+cell[i].step;const auto now=chordOf(k);const double start=at+k/4.+swing[k&1],until=at+(i+1<cell.size()?w+cell[i+1].step:w+upto)/4.-1./32.;const int want=cell[i].pitch+octave;const bool passing=cell[i].step%4!=0&&until-start<.6;
                        for(int x=want-6;x<=want+6;++x){const int rel=((x-now.rootPc)%12+12)%12;const bool tone=rel==0||rel==now.third%12||rel==now.fifth%12||(now.seventh>0&&rel==now.seventh%12);if(!tone&&!(passing&&std::find(steps.begin(),steps.end(),((x-h.key)%12+12)%12)!=steps.end()))continue;
                            if(!rubs(start,until,x))choices[i].push_back({x,2*std::abs(x-want)+(tone?0:3)});}
                        if(choices[i].empty())choices[i].push_back({want,20});}
                    std::vector<std::vector<int>> cost(cell.size()),from(cell.size());
                    for(size_t i=0;i<cell.size();++i)for(const auto& now:choices[i]){int least=i?1<<20:0,which=-1;if(i)for(size_t j=0;j<choices[i-1].size();++j){const int went=cell[i].pitch-cell[i-1].pitch,goes=now.first-choices[i-1][j].first;const bool same=(went>0)==(goes>0)&&(went<0)==(goes<0);const int c2=cost[i-1][j]+(same?0:11)+std::abs(goes-went)/2;if(c2<least){least=c2;which=(int)j;}}cost[i].push_back(least+now.second);from[i].push_back(which);}
                    int at2=(int)(std::min_element(cost.back().begin(),cost.back().end())-cost.back().begin());for(size_t i=cell.size();i-->0;){sings[i]=choices[i][(size_t)at2].first;at2=from[i][(size_t)at2];}}
                for(size_t i=0;i<cell.size();++i){const long k=w+cell[i].step;const auto now=chordOf(k);long from=-1;for(long q:sources){const auto ch=chordOf(q);if(ch.rootPc!=now.rootPc||ch.third!=now.third||ch.fifth!=now.fifth)continue;if(from<0||std::abs(q-k)<std::abs(from-k))from=q;}
                    if(from<0)continue;auto voices=strokes[from];std::vector<Note> chord;for(size_t j:voices)chord.push_back(c.notes[j]);
                    const double start=k/4.+swing[k&1],until=(i+1<cell.size()?w+cell[i+1].step:w+upto)/4.-1./32.;const double first=chord.front().start;
                    auto top=std::max_element(chord.begin(),chord.end(),[](const Note& a,const Note& b){return a.pitch<b.pitch;});if(base<0)base=top->pitch;
                    // THE TUNE CHANGES HANDS, NOT ONLY ITS RHYTHM: over a chord voiced high no note was free above it, and the reply struck the hook's rhythm on one
                    // held top note. The melody comes first, on the lead's own notes; the grip goes under it.
                    if(tune){const int q=sings[i];
                        const auto tone=[&](int q){const int rel=((q-now.rootPc)%12+12)%12;return rel==0||rel==now.third%12||rel==now.fifth%12||(now.seventh>0&&rel==now.seventh%12);};
                        Note voice=*top;int loud=0;for(const auto& n:chord)loud=std::max(loud,n.velocity);voice.pitch=q;voice.velocity=loud;voice.length=std::max(voice.length,cell[i].length);voice.start=chord.front().start;
                        chord.erase(top);std::vector<Note> grip;for(auto n:chord){while(n.pitch>q-3)n.pitch-=12;if(n.pitch<(ti==3?45:48)||rubs(at+start,at+until,n.pitch)||std::any_of(grip.begin(),grip.end(),[&](const Note& o){return std::abs(o.pitch-n.pitch)<2;}))continue;n.velocity=std::max(1,(int)std::lround(.9*std::min(n.velocity,loud)));grip.push_back(n);}
                        std::stable_sort(grip.begin(),grip.end(),[](const Note& a,const Note& b){return a.pitch>b.pitch;});if(grip.size()>3)grip.resize(3);
                        if(grip.empty())for(int x=q-3;x>=q-9;--x)if(tone(x)&&!rubs(at+start,at+until,x)){Note n=voice;n.pitch=x;n.velocity=std::max(1,(int)std::lround(.9*loud));grip.push_back(n);break;}
                        chord=std::move(grip);chord.push_back(voice);std::stable_sort(chord.begin(),chord.end(),byStartPitch);}
                    else {int under=0;for(const auto& n:chord)if(&n!=&*top)under=std::max(under,n.pitch);const int want=base+std::clamp(cell[i].pitch-cell.front().pitch,-7,7);int best=-1;
                     for(int q=std::max({under+3,t.engine.rangeLow,base-7});q<=std::min({base+7,t.engine.rangeHigh,p.settings.vocalsPresent?76:83});++q){const int rel=((q-now.rootPc)%12+12)%12;if(rel!=0&&rel!=now.third%12&&rel!=now.fifth%12&&!(now.seventh>0&&rel==now.seventh%12))continue;if(rubs(at+start,at+until,q))continue;if(best<0||std::abs(q-want)<std::abs(best-want))best=q;}
                     if(best>=0)top->pitch=best;}
                    if(!tune&&chord.size()>2){std::vector<Note> clean;for(const auto& n:chord)if(!rubs(at+start,at+std::min(until,start+1.5),n.pitch))clean.push_back(n);if(clean.size()>=2)chord=std::move(clean);}
                    for(auto n:chord){n.start=start+std::min(.1,n.start-first);n.length=std::max(.1,std::min({n.length,until-n.start,cell[i].step+2>=upto?.5:1.5}));written.push_back(n);}++placed;}
                if(placed<2||placed*3<cell.size()*2)continue;
                const double a=w/4.-.09,b=(w+upto)/4.-.09;c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=a&&n.start<b;}),c.notes.end());
                const double begin=written.front().start;for(auto& n:c.notes)if(n.start<begin&&n.start+n.length>begin)n.length=std::max(1./16.,begin-n.start);
                for(const auto& n:written)if(n.start+n.length<=len+1e-6)c.notes.push_back(n);tidyNotes(c,len);}}}
}
// ...and where the other player has said it, the lead lets it ask: its own fifth bar rests, and it answers from the sixth. Read from the finished
// parts: when the hand could not say the hook, or the lead never stopped before, the lead goes on as it was.
static void leadLetsAsk(Project& p,const std::function<bool(int,int)>& fresh){
    const auto hand=handOver(p);if(hand.section<0||(int)p.tracks.size()<=leadTrack||hand.section>=(int)p.tracks[(size_t)leadTrack].clips.size()||!fresh(leadTrack,hand.section))return;auto& t=p.tracks[(size_t)leadTrack];auto& c=t.clips[(size_t)hand.section];
    const auto& other=p.tracks[(size_t)hand.track];if(t.locked||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||other.mute||other.freeTimeline||hand.section>=(int)other.clips.size())return;
    std::set<long> head,said;bool after=false;for(const auto& n:c.notes){if(n.articulationKey)return;const long k=gridStep(n.start);if(k<14)head.insert(k);if(k>=56&&k<64)return;after=after||(k>=79&&k<96);}
    for(const auto& n:other.clips[(size_t)hand.section].notes)if(!n.articulationKey&&n.velocity>40)said.insert(gridStep(n.start)-64);
    if(!after||head.size()<2||std::count_if(head.begin(),head.end(),[&](long k){return said.count(k)>0;})*3<(long)head.size()*2)return;
    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){const long k=gridStep(n.start);return k>=63&&k<79;}),c.notes.end());
    // WHEN IT ANSWERS depends on how the question ends: it came back on the same downbeat in most songs. A question that ends early is taken up before the
    // bar is over, by a note that leads into the answer; one that runs to the bar line is let finish, and the answer enters after a breath.
    long end=0;for(long k:said)if(k>=0&&k<14)end=std::max(end,k);std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    size_t i=0;while(i<c.notes.size()&&gridStep(c.notes[i].start)<79)++i;if(i>=c.notes.size()||gridStep(c.notes[i].start)>81||mix(identity(p).seed^0x7be5466cU)%4==0)return;auto& entry=c.notes[i];
    if(end<=11){const double at=p.clipStart(leadTrack,hand.section),start=entry.start-.5;const auto h=activeHarmony(p,hand.section);const auto& steps=sgk::scaleIntervals(h.scale);
        for(int d:{-2,-1,2,1}){const int q=entry.pitch+d;if(q<60||q>88||std::find(steps.begin(),steps.end(),((q-h.key)%12+12)%12)==steps.end()||bandRubs(p,leadTrack,at+start,at+start+.46,q))continue;
            auto n=entry;n.pitch=q;n.start=start;n.length=.46;n.velocity=std::max(1,entry.velocity-10);c.notes.push_back(n);break;}}
    else {int after6=0;for(size_t j=i+1;j<c.notes.size()&&gridStep(c.notes[j].start)<96;++j)++after6;
        if(after6>=2&&gridStep(c.notes[i+1].start)<=86)c.notes.erase(c.notes.begin()+(long)i);
        else if(entry.length>=1.){entry.start+=.5;entry.length-=.5;}}
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
}
// the clave is what the rim repeats: a position struck in at least half the two-bar cycles (a fill or an extra stroke
// does not widen it). A section of eight bars or more reads its own; a shorter one (two cycles or fewer, where one
// fill stroke would already be "half") reads the song's drops and verses together
static std::array<bool,32> claveOf(const Project& p,const std::vector<size_t>& over){const int rim=4+(int)fgd::Lane::rim;std::array<bool,32> stroke{};std::array<int,32> count{};int cycles=0;
    for(size_t si:over){const double s0=p.sectionStart((int)si),s1=s0+p.sections[si].bars*4.;cycles+=std::max(1,p.sections[si].bars/2);std::set<long> struck;
        for(size_t ci=0;ci<p.tracks[(size_t)rim].clips.size();++ci){const double at=p.clipStart(rim,(int)ci);for(const auto& n:p.tracks[(size_t)rim].clips[ci].notes){const double b=at+n.start;if(b>=s0&&b<s1)struck.insert(std::lround((b-s0)*4));}}
        for(long q:struck)++count[(size_t)((q%32+32)%32)];}
    // which side the rim plays (3-2 or 2-3, by the son clave's five strokes it repeats): the mask is that clave's
    // five strokes, so an extra rim accent (a fill, a pickup on the last 16ths) never becomes a place to move the tune to,
    // and a stroke the rim leaves out in one section still holds the tune
    static constexpr int threeTwo[5]{0,6,12,20,24},twoThree[5]{4,8,16,22,28};int a=0,b=0;
    for(int k=0;k<5;++k){a+=count[(size_t)threeTwo[k]]*2>=cycles;b+=count[(size_t)twoThree[k]]*2>=cycles;}
    if(cycles<=0||std::max(a,b)<3)return stroke;for(int k=0;k<5;++k)stroke[(size_t)(a>=b?threeTwo[k]:twoThree[k])]=true;
    // (the rumba clave holds the last stroke of its three-side a 16th longer: when that is what the rim plays, that is where the band leans)
    const size_t son=a>=b?6:22;if(count[son+1]*2>=cycles&&count[son]*2<cycles){stroke[son]=false;stroke[son+1]=true;}
    return stroke;}
static std::array<bool,32> songClaveOf(const Project& p){std::vector<size_t> grooved;for(size_t si=0;si<p.sections.size();++si)if(p.sections[si].type==Section::drop||p.sections[si].type==Section::main)grooved.push_back(si);return claveOf(p,grooved);}
// ONE IDEA THROUGH THE SONG, IN AFRO AND LATIN: there the montuno, the guitar figure and the hands are the groove and stay whole; the hook
// is a chorus that comes back, and the lead is who sings it. Outside the drops it used to improvise around another cell: now, where it
// already speaks, it says the drop's call (its head alone late in the intro and as the outro opens), and from the second verse, and in
// the breakdown, the answer two bars later. The hook's rhythm and outline, in the register the lead has there, on the chord of the
// moment. A phrase in which the lead rests stays a rest. With a singer the verses keep their own answers. From the lead's finished hook,
// the clip and the harmony: one clip regenerated alone says the same.
static void themeChorus(Project& p,const std::function<bool(int,int)>& fresh){
    if(!isAfroLatinGenre(p.settings.genre)||p.settings.guitarLead||(int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;const auto plan=identity(p);
    int drop=0;while(drop<(int)p.sections.size()&&p.sections[(size_t)drop].type!=Section::drop)++drop;if(drop>=(int)std::min(p.sections.size(),t.clips.size()))return;
    long first=0;const auto& hook=t.clips[(size_t)drop];   // (under a singer the drop's hook starts where the voice leaves it)
    if(p.settings.vocalsPresent)for(long b=0;b<8;++b){std::set<long> on;for(const auto& n:hook.notes){const long k=gridStep(n.start);if(!n.articulationKey&&n.length>=.1&&k>=b*16&&k<b*16+14)on.insert(k);}if(on.size()>=2){first=b*16;break;}}
    std::array<std::vector<Note>,2> cells;for(auto n:hook.notes){if(n.articulationKey||n.length<.1)continue;const long k=gridStep(n.start)-first;if(k<0||k>=32||k%16>=15)continue;n.start-=(first+k/16*16)/4.;auto& cell=cells[(size_t)(k/16)];if(cell.empty()||gridStep(cell.back().start)!=k%16)cell.push_back(n);}
    if(cells[0].size()<2)return;if(cells[1].size()<2)cells[1]=cells[0];
    for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){const auto& sec=p.sections[(size_t)si];auto& c=t.clips[(size_t)si];
        if(sec.type==Section::drop||sec.type==Section::buildup||sec.bars<8||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.size()<4||!fresh(leadTrack,si)||(p.settings.vocalsPresent&&sec.type==Section::main))continue;
        struct Place{int bar;bool answer,fragment;};std::vector<Place> places;const bool again=plan.at(si).occurrence>0;
        if(sec.type==Section::intro)places.push_back({sec.bars-4,false,true});
        else if(sec.type==Section::outro)places.push_back({0,false,true});
        else for(int b=0;b+4<=sec.bars;b+=4){if(sec.type==Section::main&&b%8==0&&!again)continue;places.push_back({b,false,false});if(again||sec.type==Section::breakdown)places.push_back({b+2,true,false});}
        const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);const double at=p.sectionStart(si),len=p.clipLength(leadTrack,si);
        const bool claved=p.settings.genre==latinHouseGenre&&!p.tracks[(size_t)4+(size_t)fgd::Lane::rim].mute;const auto clave=!claved?std::array<bool,32>{}:sec.type==Section::main?claveOf(p,{(size_t)si}):songClaveOf(p);
        const auto fit=[&](int q,double beat,double length,bool chord){const auto ch=chordAtBeat(h,at+beat+.01);
            const auto tone=[&](int x){const int r=((x-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
            for(int pass=0;pass<2;++pass)for(int d:{0,-1,1,-2,2,-3,3,-4,4}){const int x=q+d;if(!tone(x)&&(chord||pass||std::find(iv.begin(),iv.end(),((x-h.key)%12+12)%12)==iv.end()))continue;if(!bandRubs(p,leadTrack,at+beat,at+beat+length,x))return x;}
            return -1;};
        bool changed=false;
        for(const auto& place:places){const double w=place.bar*4.,phrase=std::floor(place.bar/4.)*16.;
            if(p.settings.vocalsPresent&&sec.type==Section::breakdown&&sungBar(p,place.bar,(int)std::lround(at/4.)+place.bar))continue;   // only where the voice rests
            std::vector<int> pitches,velocities;double swing[2]{};int heard[2]{};bool speaks=false;
            for(const auto& n:c.notes){if(n.articulationKey)continue;const long k=gridStep(n.start);swing[k&1]+=n.start-k/4.;++heard[k&1];if(n.start<phrase-.09||n.start>=phrase+16.-.09)continue;pitches.push_back(n.pitch);velocities.push_back(n.velocity);speaks=speaks||(n.start>=w-.09&&n.start<w+8.-.09);}
            if(pitches.size()<2||!speaks)continue;for(int i=0;i<2;++i)if(heard[i])swing[i]/=heard[i];
            std::nth_element(pitches.begin(),pitches.begin()+(long)pitches.size()/2,pitches.end());std::nth_element(velocities.begin(),velocities.begin()+(long)velocities.size()/2,velocities.end());
            auto cell=cells[place.answer?1:0];if(place.fragment){cell.erase(std::remove_if(cell.begin(),cell.end(),[](const Note& n){return gridStep(n.start)>=10;}),cell.end());if(cell.size()<2){cell=cells[0];cell.erase(cell.begin()+2,cell.end());}}
            int low=127,high=0;for(const auto& n:cells[0]){low=std::min(low,n.pitch);high=std::max(high,n.pitch);}int shift=0;while((low+high)/2+shift>pitches[pitches.size()/2]+6)shift-=12;while((low+high)/2+shift<pitches[pitches.size()/2]-6)shift+=12;
            // (in Latin the answer comes back on the other side of the clave: a note a 16th beside one of its strokes moves onto it, when the place is free)
            if(claved)for(size_t i=0;i<cell.size();++i){const long k=gridStep(cell[i].start),b=place.bar*16L;const auto stroke=[&](long x){return clave[(size_t)(((b+x)%32+32)%32)];};if(stroke(k))continue;
                for(int d:{1,-1}){const long to=k+d;if(!stroke(to)||to<0||to>15||(i>0&&gridStep(cell[i-1].start)>=to)||(i+1<cell.size()&&gridStep(cell[i+1].start)<=to))continue;cell[i].start=to/4.;break;}}
            std::vector<Note> written;bool whole=true;
            for(size_t i=0;i<cell.size()&&whole;++i){auto n=cell[i];const long k=gridStep(n.start);const bool last=i+1==cell.size();n.start=w+k/4.+swing[k&1];const double until=last?w+4.-.04:w+gridStep(cell[i+1].start)/4.-1./32.;
                n.length=std::max(.1,std::min(last?std::max(n.length,.5):n.length,until-n.start));const int q=fit(n.pitch+shift,n.start,n.length,k%4==0||last);if(q<t.engine.rangeLow||q>t.engine.rangeHigh){whole=false;break;}n.pitch=q;
                n.velocity=std::clamp(velocities[velocities.size()/2]+std::clamp(n.velocity-cell.front().velocity,-10,6),1,127);written.push_back(n);}
            if(!whole||written.size()<2||written.back().start+written.back().length>len+1e-6)continue;
            c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=w-.09&&n.start<w+4.-.09;}),c.notes.end());
            for(auto& n:c.notes)if(n.start<written.front().start&&n.start+n.length>written.front().start)n.length=std::max(1./16.,written.front().start-n.start);
            c.notes.insert(c.notes.end(),written.begin(),written.end());changed=true;}
        if(changed)tidyNotes(c,len);}
}
static bool writtenByBand(const Project& p,int ti);
// THE RHYTHM SECTION TURNS WITH THE BAND: at the end of a phrase the keys lean on one new 16th (PhraseAccents), and the bass walked past it: in Neo
// Soul it was there one time in twenty, in Disco one in six. Now it is in the conversation. The stroke nearest to that 16th moves onto it; where nothing
// is near, the bass lets go of what it holds and strikes there, on the chord or a step away from the note it goes to. One turn in six it leaves to the others.
// A ghost of the snare, the conga of Afro and the shaker of the chopped styles mark the same place. The downbeat, the kick, a pattern you chose, the tumbao and
// the machines' own answers stay. From the form, the seed and the part itself: a part regenerated alone turns at the same place.
static void rhythmTurn(Project& p,const std::function<bool(int,int)>& inScope){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(isElectronicGenre(p.settings.genre)||g==Genre::latinHouse)return;const PhraseAccents accents(p);const auto seed=identity(p).seed;
    const int mark=g==Genre::afroHouse?4+(int)fgd::Lane::conga:4+(int)fgd::Lane::snare;
    for(int ti:{1,mark}){if(!(ti==1?writtenByBand(p,1):!p.tracks[(size_t)ti].locked&&!p.tracks[(size_t)ti].mute&&!p.tracks[(size_t)ti].freeTimeline&&(p.tracks[(size_t)ti].engine.pattern<0||p.tracks[(size_t)ti].engine.patternAuto)))continue;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size()&&ci<p.sections.size();++ci){auto& c=t.clips[ci];const auto& sec=p.sections[ci];const int si=(int)ci;const double at=p.sectionStart(si);
            if((sec.type!=Section::main&&sec.type!=Section::drop)||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||std::abs(p.clipStart(ti,si)-at)>.001||!inScope(ti,si)||c.notes.size()<4)continue;
            const long origin=std::lround(at*4);const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);bool changed=false;std::vector<Note> ghosts;
            for(int bar=1;bar+(sec.dropGap>0||sec.preDropSilence?1:0)<sec.bars;++bar){const unsigned added=accents.at(p,si,origin+bar*16L)&~accents.home;if(!added)continue;int step=15;while(step>0&&!((added>>step)&1u))--step;if(step==0)continue;
                const auto roll=mix(seed^0x8b7f3a21U^((std::uint32_t)si*977U+(std::uint32_t)bar*131U));const long to=bar*16L+step;const double place=to/4.;
                if(bar==sec.bars-1&&step>=14)continue;   // (the last 8th of a section belongs to the line)
                std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
                if(ti!=1){   // the drummer's touch: a soft stroke, where the lane is free around it
                    if(roll%5==0||std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return std::abs(gridStep(n.start)-to)<2;}))continue;
                    const Note* near=nullptr;for(const auto& n:c.notes)if(!near||std::abs(n.start-place)<std::abs(near->start-place))near=&n;auto n=*near;double swing=0;int heard=0;for(const auto& o:c.notes)if((gridStep(o.start)-to)%2==0&&gridStep(o.start)%4){swing+=o.start-gridStep(o.start)/4.;++heard;}
                    n.start=place+(heard?swing/heard:0);n.length=.12;n.velocity=std::clamp(mark==4+(int)fgd::Lane::conga?52+(int)(roll>>8)%10:36+(int)(roll>>8)%10,1,127);ghosts.push_back(n);continue;}
                if(mix(roll^c.seed)%6==0)continue;   // (which one is the take's own)
                const int who=songCharacterIndex(p);if(bar%16==7&&step>=8&&step<14&&g!=Genre::deepHouse&&g!=Genre::chill&&g!=Genre::afroHouse&&(who==0||who==1||who==3))continue;   // (here the bass has just let go, for the drums)
                bool taken=false;int nearest=-1,cost=100;size_t before=c.notes.size();
                for(size_t i=0;i<c.notes.size();++i){const auto& n=c.notes[i];if(n.articulationKey){taken=true;break;}const long k=gridStep(n.start);if(k==to)taken=true;if(k<to)before=i;
                    if(k/16!=bar||k%16==0||(k%16>=14&&step<14)||n.velocity<=40)continue;   // (the pickup into the next bar stays)
                    const int d=(int)std::abs(k-to)+(k%4==0?2:0);if(d<=3&&d<cost){cost=d;nearest=(int)i;}}
                if(taken||before==c.notes.size())continue;
                double swing=0;int heard=0;for(const auto& o:c.notes)if(const long k=gridStep(o.start);(k-to)%2==0&&k%4){swing+=o.start-k/4.;++heard;}const double when=place+(heard?swing/heard:0.);
                const auto now=chordAtBeat(h,at+place+.01);const auto chord=[&](int q){const int d=((q-now.rootPc)%12+12)%12;return d==0||d==now.third%12||d==now.fifth%12;};
                double until=bar*4.+4.;size_t after=c.notes.size();for(size_t i=0;i<c.notes.size();++i)if((int)i!=nearest&&c.notes[i].start>when+.05){until=std::min(until,c.notes[i].start);after=i;break;}
                if(until-when<.2)continue;
                // an accent, not a crowd: another stroke a 16th before it leaves it where it is. In the styles that pop, a stroke on the beat is answered by its octave
                const Note* close=nullptr;for(size_t i=0;i<c.notes.size();++i)if((int)i!=nearest&&gridStep(c.notes[i].start)==to-1)close=&c.notes[i];
                if(close){const bool pops=g==Genre::discoHouse||g==Genre::danceStabs||g==Genre::jackinHouse||g==Genre::pianoJack;if(!pops||(to-1)%4!=0||close->pitch+12>57||!chord(close->pitch))continue;
                    Note n=*close;n.pitch+=12;n.velocity=std::max(41,n.velocity-6);n.start=when;n.length=std::min(.2,until-when-.04);for(auto& o:c.notes)if(o.start<when&&o.start+o.length>when-.04)o.length=std::max(.1,when-.04-o.start);c.notes.push_back(n);changed=true;continue;}
                Note n=c.notes[nearest>=0?(size_t)nearest:before];
                if(nearest<0||!chord(n.pitch)){   // the note: the step into the next one at the end of the bar, or the chord's root or fifth near the hand
                    int q=-1;const int here=c.notes[before].pitch,next=after<c.notes.size()?c.notes[after].pitch:here;
                    if(step>=14&&after<c.notes.size()&&until-when<=1.01)for(int d:{-2,-1,2,1})if(q<0&&next+d>=28&&std::find(iv.begin(),iv.end(),((next+d-h.key)%12+12)%12)!=iv.end())q=next+d;
                    for(int d=0;d<=7&&q<0;++d)for(int x:{here+d,here-d})if(q<0&&x>=std::max(28,t.engine.rangeLow)&&x<=std::min(55,t.engine.rangeHigh)){const int m=((x-now.rootPc)%12+12)%12;if(m==0||m==now.fifth%12)q=x;}
                    if(q<0)continue;n.pitch=q;}
                if(nearest>=0)c.notes.erase(c.notes.begin()+nearest);else n.velocity=std::max(41,n.velocity-4);
                for(auto& o:c.notes)if(o.start<when&&o.start+o.length>when-.06)o.length=std::max(.1,when-.06-o.start);
                n.start=when;n.length=std::clamp(std::min(n.length,until-when-.04),.15,.7);c.notes.push_back(n);changed=true;}
            if(!ghosts.empty()){c.notes.insert(c.notes.end(),ghosts.begin(),ghosts.end());changed=true;}
            if(changed)tidyNotes(c,p.clipLength(ti,si));}}
}
// THE LINE THAT COMES BACK HAS LIVED: the machines' second verse was the first one again, bass included, note for note. When a verse returns its first eight
// bars are the ones we know; then one stroke of the bass figure moves by a 16th, away from the kick, and it is the same stroke in every bar, so it is a new
// figure and not a slip. Which stroke, and which way, is the song's own.
static void machineReturns(Project& p,const std::function<bool(int,int)>& inScope){
    if(!isElectronicGenre(p.settings.genre)||!writtenByBand(p,1))return;auto& t=p.tracks[1];int first=-1,last=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::main){if(first<0)first=i;last=i;}
    if(first<0||last==first||last>=(int)t.clips.size()||p.sections[(size_t)last].bars<8||!inScope(1,last))return;auto& c=t.clips[(size_t)last];const int bars=p.sections[(size_t)last].bars;const long since=bars>=16?128:0;   // (a verse of eight is the second half of what was said)
    const double at=p.sectionStart(last);
    if(c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||std::abs(p.clipStart(1,last)-at)>.001||c.notes.size()<8)return;std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    std::map<int,int> heard;std::set<long> struck;for(const auto& n:c.notes){if(n.articulationKey)return;const long k=gridStep(n.start);struck.insert(k);if(k>=since)++heard[(int)(k%32)];}
    // the 16ths of the two-bar figure that could give their stroke to a neighbour: off the beat, heard most of the time, with room beside them
    std::vector<std::pair<int,int>> ways;for(const auto& [step,times]:heard)if(step%4!=0&&times*4>=(bars-since/16))for(int d:{1,-1}){const int to=step+d;if(to<0||to>31||to%4==0||heard.count(to)||heard.count(to+d))continue;ways.push_back({step,d});}
    if(ways.empty())for(const auto& [step,times]:heard)if(step%4!=0&&times*4>=(bars-since/16))for(int d:{1,-1}){const int to=step+d;if(to>=0&&to<=31&&to%4!=0&&!heard.count(to))ways.push_back({step,d});}
    if(ways.empty())return;const auto way=ways[mix(identity(p).seed^0x5be0cd19U)%ways.size()];const auto h=activeHarmony(p,last);bool changed=false;
    for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];const long k=gridStep(n.start);if(k<since||k%32!=way.first||struck.count(k+way.second))continue;const auto x=chordAtBeat(h,at+n.start+.01),y=chordAtBeat(h,at+n.start+way.second*.25+.01);if(x.rootPc!=y.rootPc||x.third!=y.third)continue;
        n.start+=way.second*.25;if(way.second<0&&i)c.notes[i-1].length=std::min(c.notes[i-1].length,std::max(.1,n.start-.04-c.notes[i-1].start));if(i+1<c.notes.size())n.length=std::max(.1,std::min(n.length,c.notes[i+1].start-n.start-.02));changed=true;}
    if(changed)tidyNotes(c,p.clipLength(1,last));
}
// THE TURN IS PLAYED BY THE COMP: at the end of a phrase the band leans on one new 16th (PhraseAccents), but the rhymes, the trades and
// the room for the lead can take the keys' or the guitar's stroke away from it. Where that 16th is empty, a stroke the bar already
// has moves there: the off-beat nearest to it (the one the turn displaces first), or the next beat struck early; only a bar thinner
// than the one before strikes its last chord again. Never across a chord change or another stroke, never the downbeat. Read from
// the clip and the harmony alone. The montuno, the guitar figure of Afro and Latin and the machine styles' loops stay.
static void phraseTurn(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre)||p.tracks.size()<4)return;const PhraseAccents accents(p);
    for(int ti:{0,3}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.instrument=="sample"||t.freeTimeline||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<6||!fresh(ti,(int)ci))continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||std::abs(at-p.sectionStart(si))>.001)continue;
            const auto h=activeHarmony(p,si);const auto oneChord=[&](long a,long b){const auto x=chordAtBeat(h,at+a/4.+.01),y=chordAtBeat(h,at+b/4.+.01);return x.rootPc==y.rootPc&&x.third==y.third&&x.fifth==y.fifth&&x.seventh==y.seventh;};
            bool changed=false;const long origin=std::lround(at*4);
            // (the section's last bar turns too, before the last 8th, which belongs to the line; where the band stops, breathes or leaves a gap there, not at all)
            const auto& sec=p.sections[(size_t)si];const bool lineFree=sec.dropGap<=0&&!sec.preDropSilence&&!bandGestureAt(p,si+1);
            for(int bar=1;bar<sec.bars-(lineFree?0:1);++bar){const unsigned cell=accents.at(p,si,origin+bar*16L),added=cell&~accents.home,left=accents.home&~cell;if(!added)continue;
                for(int step=1;step<(bar==sec.bars-1?14:16);++step){if(!((added>>step)&1u))continue;const long to=bar*16L+step;if((to+1)/4.>=len)continue;
                    if(p.settings.vocalsPresent&&sungBar(p,bar,int(origin/16)+bar))continue;
                    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
                    std::map<long,std::vector<size_t>> strokes;bool keys=false;for(size_t i=0;i<c.notes.size();++i){keys=keys||c.notes[i].articulationKey;const long k=gridStep(c.notes[i].start);
                        const auto prev=strokes.find(k-1);const bool rolled=prev!=strokes.end()&&c.notes[i].start-c.notes[prev->second.front()].start<.11;strokes[rolled?k-1:k].push_back(i);}   // (a strum is one stroke)
                    if(keys||strokes.count(to))continue;
                    // the stroke that moves: none of its own accents, nothing between it and the new place
                    long from=-1;int best=1<<20;
                    for(long k=std::max(bar*16L+1,to-3);k<=std::min(bar*16L+15,to+3);++k){if(!strokes.count(k)||!oneChord(k,to))continue;const bool beat=k%4==0;if(beat&&(k<to||k-to>2))continue;
                        bool clear=true;for(long q=std::min(k,to)+1;q<std::max(k,to);++q)clear=clear&&!strokes.count(q);if(!clear)continue;
                        const int cost=int(std::abs(k-to))*4+(beat?20:0)+(((left>>(k%16))&1u)?-16:((cell>>(k%16))&1u)?12:0);if(cost<best){best=cost;from=k;}}
                    // how far this take plays from the grid on such a 16th (its swing), from its own strokes
                    double swing=0;int heard=0;for(const auto& [k,v]:strokes)if((k-to)%2==0&&k%4!=0){swing+=c.notes[v.front()].start-k/4.;++heard;}swing=heard?swing/heard:0.;const double place=to/4.+swing;
                    const auto after=strokes.upper_bound(to);
                    if(from>=0){const auto moving=strokes[from];const double shift=place-c.notes[moving.front()].start;
                        double room=len;for(auto it=after;it!=strokes.end();++it)if(it->first!=from){room=c.notes[it->second.front()].start;break;}
                        for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(std::find(moving.begin(),moving.end(),i)==moving.end()&&n.start<place&&n.start+n.length>place&&shift<0)n.length=std::max(1./16.,place-n.start);}
                        for(size_t i:moving){auto& n=c.notes[i];n.start+=shift;if(shift>0)n.length=std::max(1./16.,std::min(n.length,room-n.start));}
                        changed=true;continue;}
                    const auto count=[&](int b){int q=0;for(const auto& e:strokes)q+=e.first>=b*16L&&e.first<b*16L+16;return q;};
                    if(count(bar)>=count(bar-1)||after==strokes.begin())continue;const auto source=std::prev(after);
                    if(to-source->first<2||to-source->first>6||source->first<bar*16L||(after!=strokes.end()&&after->first-to<2)||!oneChord(source->first,to))continue;
                    std::vector<Note> again;const double first=c.notes[source->second.front()].start;
                    for(size_t i:source->second){auto n=c.notes[i];n.start=place+(n.start-first);n.length=.2;n.velocity=std::max(1,n.velocity-4);again.push_back(n);}
                    for(auto& n:c.notes)if(n.start<place&&n.start+n.length>place)n.length=std::max(1./16.,place-n.start);
                    c.notes.insert(c.notes.end(),again.begin(),again.end());changed=true;}}
            if(changed)tidyNotes(c,len);}}
}
// ONE STROKE, NOT TWO: two passes can write the same key a hair apart (a straight attack and a swung one), heard as a click before
// the chord. The same pitch struck again within an eighth of a beat is one note: the first attack, held to the end of the second.
static void joinFlams(Clip& c){
    std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
    std::array<int,128> last;last.fill(-1);std::vector<Note> out;out.reserve(c.notes.size());
    for(const auto& n:c.notes){if(n.pitch<0||n.pitch>127||n.articulationKey){out.push_back(n);continue;}
        const int k=last[(size_t)n.pitch];if(k>=0&&n.start-out[(size_t)k].start<.12){auto& q=out[(size_t)k];q.length=std::max(q.length,n.start+n.length-q.start);q.velocity=std::max(q.velocity,n.velocity);continue;}
        last[(size_t)n.pitch]=(int)out.size();out.push_back(n);}
    c.notes=std::move(out);
}
// THE LAST DROP IS THE BIGGEST. The first and the last drop had the same layers and as many attacks: the song came back, it did not
// arrive. When a song has two drops or more, the last one opens a layer its band has not played there (the ride on the off-beats, in the
// softer styles a tambourine or a shaker) and the pad doubles its top voice an octave up. Decided from the form and the genre, on
// the lane's own take: any scope agrees. The kick is never touched.
static int lastDropSection(const Project& p){int drops=0,last=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){if(k==0||p.sections[(size_t)k-1].type!=Section::drop)++drops;last=k;}return drops>1?last:-1;}
// THE LIFT ADDS ITS PLAYERS where the drums stay (Jackin', Afro, Latin): the played percussion was all there from the build-up's
// first bar, so nothing arrived. The groove (kick, clap, hats, conga, the clave, Jackin's shaker) opens it; the shaker of Afro and Latin joins at the second quarter,
// the tambourine, the ride and the bell at the half, Jackin's rim too. Every lane reads only itself.
static void liftLayers(Project& p,Scope scope,int track,int section,int lastClip=-1){
    const auto genre=Genre(normaliseGenre(p.settings.genre));if(genre!=Genre::jackinHouse&&!isAfroLatinGenre(p.settings.genre))return;
    for(int si=0;si+1<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=Section::buildup||sec.bars<8||p.sections[(size_t)si+1].type!=Section::drop)continue;const double begin=p.sectionStart(si),finish=p.sectionStart(si+1);
        for(const auto& [lane,quarter]:{std::pair{fgd::Lane::shaker,1},{fgd::Lane::tambourine,2},{fgd::Lane::ride,2},{fgd::Lane::cowbell,2},{fgd::Lane::rim,2}}){if(lane==(genre==Genre::jackinHouse?fgd::Lane::shaker:fgd::Lane::rim))continue;   // (Jackin's shuffled shaker is its groove, Latin's clave is its rim)
            const int ti=4+(int)lane;if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;const double enters=begin+(finish-begin)*quarter/4.;
            for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const double at=p.clipStart(ti,(int)ci);if(at>=finish-1e-6||at+p.clipLength(ti,(int)ci)<=begin+1e-6)continue;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){const double b=at+n.start;return b>=begin-1./32.&&b<enters-1./32.;}),c.notes.end());}}}
}
static void finalDropLayer(Project& p,Scope scope,int track,int section,int lastClip){
    const int si=lastDropSection(p);if(si<0||(int)p.tracks.size()<16)return;const auto g=(Genre)normaliseGenre(p.settings.genre);using L=fgd::Lane;
    const bool soft=g==Genre::deepHouse||g==Genre::neoSoul||g==Genre::chill||g==Genre::latinHouse,garage=g==Genre::ukGarage;
    const L order[3]{soft?L::tambourine:garage?L::shaker:L::ride,soft?L::shaker:garage?L::tambourine:L::tambourine,soft||garage?L::ride:L::shaker};
    const double s0=p.sectionStart(si),s1=s0+p.sections[(size_t)si].bars*4.;
    for(const auto lane:order){const int ti=4+(int)lane;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.instrument=="sample"||t.freeTimeline||(t.engine.pattern>=0&&!t.engine.patternAuto)||si>=(int)t.clips.size())continue;
        auto& c=t.clips[(size_t)si];if(c.locked||c.loopLength>0||c.audioOffset>=0||std::abs(p.clipStart(ti,si)-s0)>.001)return;
        const bool added=std::all_of(c.notes.begin(),c.notes.end(),[](const Note& n){return std::abs(n.start-std::round(n.start*2)/2)<.1&&std::lround(n.start*2)%2==1;});
        if(!c.notes.empty()&&!added)continue;   // that layer already plays there: the next one
        if(!editableTake(p,scope,track,section,ti,si,lastClip))return;
        if(!c.notes.empty())return;
        const int pitch=t.engine.midiNote>=0?t.engine.midiNote:fgd::defaultNote((int)lane);
        for(double b=.5;b<s1-s0-1e-6;b+=1.){const int beat=(int)std::floor(b);if(beat/4==(int)p.sections[(size_t)si].bars-1&&beat%4==3)continue;   // the last beat is the fill's
            c.notes.push_back({b,lane==L::ride?.3:.15,pitch,(soft?58:72)+(beat%4==1||beat%4==3?5:0)+(beat%16==0?4:0),(int)lane});}
        tidyNotes(c,p.clipLength(ti,si));return;}
}
// THE INTERLOCK HOLDS UNDER THE THEME: the turn, the hook's returns and the last drop's opening are written after the trades, and there three
// parts could meet again on one offbeat 16th. The same ceiling, read once more on the finished parts (on every offbeat of a bar that
// says the theme, on the odd 16ths of the others): the part lowest in the order (the soloist, the lead, the keys, the guitar, the
// strings) leaves it to those above. The phrase's turn, an accent the band takes together, has one part more. A held chord stays, and
// a bar keeps two attacks at least. The last 8th of a bar belongs to the pushes. Each part looks only at those above it.
static void themeRoom(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;const auto plan=identity(p);const PhraseAccents turns(p);const size_t room=(size_t)grammar(p.settings.genre).interlock;
    for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=Section::main&&sec.type!=Section::drop&&sec.type!=Section::breakdown)continue;
        const long origin=std::lround(p.sectionStart(si)*4);const int focus=p.settings.guitarLead?3:plan.soloist(si);std::vector<int> order{focus};for(int ti:{leadTrack,0,3,2})if(ti!=focus)order.push_back(ti);
        std::map<long,size_t> above;
        for(int ti:order){auto& t=p.tracks[(size_t)ti];if(t.mute||t.freeTimeline||si>=(int)t.clips.size())continue;auto& c=t.clips[(size_t)si];if(c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.empty())continue;
            std::map<long,std::vector<size_t>> on;std::map<long,int> perBar;for(size_t i=0;i<c.notes.size();++i)on[gridStep(c.notes[i].start)].push_back(i);for(const auto& e:on)++perBar[e.first/16];
            if(ti!=focus&&ti!=leadTrack&&!t.locked&&!c.locked&&t.instrument!="sample"&&fresh(ti,si)){std::vector<char> gone(c.notes.size(),0);bool any=false;
                for(auto it=on.begin();it!=on.end();){const long k=it->first;const int bar=(int)(k/16);const bool turn=((turns.at(p,si,origin+k)&~turns.home)>>(k%16))&1u;
                    const auto crowd=above.find(k);bool leaves=k>=0&&k%4!=0&&k%16<14&&(k%2==1||themeBar(p,si,bar))&&perBar[bar]>2&&crowd!=above.end()&&crowd->second>=room+(turn?1:0);
                    for(size_t i:it->second)leaves=leaves&&c.notes[i].length<1.&&!c.notes[i].articulationKey;
                    if(!leaves){++it;continue;}for(size_t i:it->second)gone[i]=1;--perBar[bar];any=true;it=on.erase(it);}
                if(any){std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(ti,si));}}
            for(const auto& e:on)++above[e.first];}}
}
// The electronic stab stays a loop, and turns: the last stab of every fourth bar plays the same chord inverted (a low voice an octave
// up), in verses and drops of eight bars or more. Rhythm, length and pitch classes stay.
static void stabTurn(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.tracks.empty()||!isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[0];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;
        const double at=p.clipStart(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].bars<8)continue;const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        const long first=std::lround(p.sectionStart(si)*4);std::map<long,long> last;   // bar -> its last stab
        for(const auto& n:c.notes){const long k=gridStep(at+n.start)-first;if(k<0)continue;auto& l=last[k/16];l=std::max(l,k);}
        for(const auto& [bar,k]:last){if(bar%4!=3)continue;std::vector<size_t> v;for(size_t i=0;i<c.notes.size();++i)if(gridStep(at+c.notes[i].start)-first==k)v.push_back(i);
            if(v.size()<3)continue;std::stable_sort(v.begin(),v.end(),[&](size_t a,size_t b){return c.notes[a].pitch<c.notes[b].pitch;});
            for(size_t low:v){const int up=c.notes[low].pitch+12;   // the lowest voice whose octave is free
                if(up>84||std::any_of(v.begin(),v.end(),[&](size_t i){return i!=low&&std::abs(c.notes[i].pitch-up)<2;}))continue;c.notes[low].pitch=up;break;}}
        tidyNotes(c,p.clipLength(0,(int)ci));}
}
// THE PIANIST: two hands, not a block. In verses and drops, on the comp as the band passes voiced it:
// - the hands part: an off-beat that strikes the same voicing again becomes the right hand alone while the thumb's note rings under it, or
//   the left hand alone (its two low voices); the beats, the accent cell and every new voicing stay whole;
// - an inner voice moves: once a bar at most, when a chord comes back, a middle voice leans on its neighbour (the sixth, the ninth, the
//   fourth of a minor chord: a scale tone a whole step from every chord tone) and the next voicing takes it back;
// - the left hand leads on: where the end of a bar is empty, one note of the chord walks toward the next bar's low voice, now and
//   then in the first verse, often in the last drop (the plan's tension);
// - the top voice sings: the melody note of a chord is the loudest, the thumb under it, the middle voices give way.
// In breakdowns a chord held for three beats or more moves an inner voice halfway through. The montuno, the electronic stabs, a pattern
// you chose stay as written (the montuno still voices its top). Figures repeat every two bars, from the song seed: any scope agrees.
static void pianist(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.tracks.empty()||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[0];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    const auto& plan=identity(p);const auto& s=p.settings;const PhraseAccents accents(p);const bool hands=isAfroLatinGenre(s.genre);
    const bool held=plan.family==HookFamily::sung||plan.family==HookFamily::pulse;const auto theme=handOver(p);
    const auto roll=[&](unsigned salt,long k){return int(mix(s.seed^salt^(std::uint32_t)(((k%32)+32)%32)*0x9e3779b1U)%100);};
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<4)continue;
        const double at=p.clipStart(0,(int)ci),len=p.clipLength(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
        const bool floor=type==Section::main||type==Section::drop;if(!floor&&type!=Section::breakdown)continue;
        const double s0=p.sectionStart(si);const auto h=activeHarmony(p,si);const auto& iv=sgk::scaleIntervals(h.scale);
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        struct Attack{double start;long k;std::vector<size_t> v;};std::vector<Attack> at2;   // a rolled chord is one attack; its voices from low to high
        for(size_t i=0;i<c.notes.size();++i){if(at2.empty()||c.notes[i].start-at2.back().start>=.11)at2.push_back({c.notes[i].start,gridStep(at+c.notes[i].start),{}});at2.back().v.push_back(i);}
        for(auto& a:at2)std::stable_sort(a.v.begin(),a.v.end(),[&](size_t x,size_t y){return c.notes[x].pitch<c.notes[y].pitch;});
        const auto chordOf=[&](long k){return chordAtBeat(h,k/4.+.01);};
        const auto oneChord=[&](long a,long b){const auto x=chordOf(a),y=chordOf(b);return x.rootPc==y.rootPc&&x.third==y.third&&x.fifth==y.fifth&&x.seventh==y.seventh;};
        // the neighbour an inner voice may lean on over this chord: diatonic, a whole step from every chord tone, or -1
        const auto neighbour=[&](int pitch,long k){const auto ch=chordOf(k);
            for(int d:{2,-2,1,-1}){const int q=pitch+d,pc=((q-h.key)%12+12)%12,rel=((q-ch.rootPc)%12+12)%12;if(std::find(iv.begin(),iv.end(),pc)==iv.end())continue;
                bool clear=true;for(int tone:{0,ch.third,ch.fifth,ch.seventh}){if(tone<0)continue;const int x=((rel-tone)%12+12)%12;clear=clear&&x!=0&&x!=1&&x!=11;}if(clear)return q;}
            return -1;};
        const auto lean=[&](const Attack& a,size_t from)->bool{   // the first middle voice that can, without meeting another voice
            for(size_t j=from;j+1<a.v.size();++j){auto& n=c.notes[a.v[j]];const int q=neighbour(n.pitch,a.k);if(q<0)continue;
                if(std::any_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=a.v[j]&&std::abs(c.notes[o].pitch-q)<2;}))continue;n.pitch=q;return true;}
            return false;};
        std::vector<char> out(c.notes.size(),0);std::vector<Note> add;
        if(floor&&!hands){
            long moved=-1;   // decisions read the take as written, not what the pass already changed
            std::vector<int> pitch;for(const auto& n:c.notes)pitch.push_back(n.pitch);
            const auto was=[&](const Attack& a,const Attack& b){return a.v.size()==b.v.size()&&std::equal(a.v.begin(),a.v.end(),b.v.begin(),[&](size_t x,size_t y){return pitch[x]==pitch[y];});};
            for(size_t i=1;i<at2.size();++i){const auto& a=at2[i];const auto& prev=at2[i-1];const long bar=(long)std::floor(a.k/16.);
                if(a.v.size()<3||(long)std::floor(prev.k/16.)!=bar||!was(a,prev)||!oneChord(prev.k,a.k))continue;
                if(moved!=bar&&roll(0x9bdc06a7U,a.k)<(held?60:40)&&(i+1>=at2.size()||oneChord(a.k,at2[i+1].k)||!held)&&lean(a,1)){moved=bar;continue;}
                if(a.k%4==0||((accents.at(p,si,a.k)>>(((a.k%16)+16)%16))&1u))continue;
                const int r=roll(0xc19bf174U,a.k);if(r>=62)continue;
                if(r<42){   // the right hand alone; the thumb keeps ringing from the attack before
                    const double until=std::min(len,(i+1<at2.size()?at2[i+1].start:len))-1./64.;out[a.v[0]]=1;if(a.v.size()>=4&&pitch[a.v[1]]<60)out[a.v[1]]=1;
                    if(!out[prev.v[0]]&&pitch[prev.v[0]]==pitch[a.v[0]]){auto& low=c.notes[prev.v[0]];low.length=std::max(low.length,std::min({until-low.start,held?2.:1.,std::max(low.length,c.notes[a.v[0]].start+c.notes[a.v[0]].length-low.start)}));}}
                else if(!(theme.section==si&&theme.track==0&&bar==(std::lround(s0*4)/16)+4))for(size_t j=2;j<a.v.size();++j)out[a.v[j]]=1;}   // the left hand alone (never where the keys say the tune: its repeated note is the tune's)
            // the left hand leads into the next bar
            const int often=(int)std::lround(100*std::clamp(.75*plan.at(si).tension-.15,.1,.65));
            for(int bar=1;bar<p.sections[(size_t)si].bars;++bar){const double line=s0+bar*4.-at;if(line<4||line>len-.5||(bar%2==1&&type==Section::main))continue;const long k=std::lround((at+line)*4);
                if((int)(mix(s.seed^0xe49b69c1U^(std::uint32_t)(bar%8)*0x9e3779b1U)%100)>=often||anticipatedLine(p,si,bar))continue;
                const auto next=std::find_if(at2.begin(),at2.end(),[&](const Attack& a){return a.start>=line-.06&&a.start<line+.3;});if(next==at2.end())continue;
                const double when=line-(held?.5:.25);if(std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>when-.3&&n.start<line-.06;}))continue;
                const int goal=pitch[next->v[0]];const auto ch=chordOf(k-1);int best=-1;
                for(int q=std::max(50,goal-7);q<=goal+4;++q){if(q==goal)continue;const int rel=((q-ch.rootPc)%12+12)%12;if(rel!=0&&rel!=ch.third&&rel!=ch.fifth)continue;if(best<0||std::abs(q-goal)<std::abs(best-goal))best=q;}
                if(best<0||best>67)continue;
                for(auto& n:c.notes)if(n.pitch==best&&n.start<when&&n.start+n.length>when)n.length=std::max(1./16.,when-n.start);
                add.push_back({when,held?.45:.2,best,std::max(1,c.notes[next->v[0]].velocity-10),0});}}
        if(type==Section::breakdown&&!hands)for(size_t i=0;i<at2.size();++i){auto& a=at2[i];if(a.v.size()<3)continue;const double until=i+1<at2.size()?at2[i+1].start:len;const long k=a.k+8;
            if(until-a.start<3||!oneChord(a.k,k)||roll(0xefbe4786U,(long)std::floor(a.k/16.))>=65)continue;
            for(size_t j=1;j+1<a.v.size();++j){auto& n=c.notes[a.v[j]];if(n.length<3)continue;const int q=neighbour(n.pitch,k);if(q<0||std::any_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=a.v[j]&&std::abs(c.notes[o].pitch-q)<2;}))continue;
                Note m=n;m.pitch=q;m.start=n.start+2.;m.length=n.length-2.;m.velocity=std::max(1,n.velocity-8);n.length=2.;add.push_back(m);break;}}
        // the top voice sings
        for(const auto& a:at2){std::vector<size_t> v;for(size_t j:a.v)if(!out[j])v.push_back(j);if(v.size()<3)continue;int loud=0,sum=0;for(size_t j:v){loud=std::max(loud,c.notes[j].velocity);sum+=c.notes[j].velocity;}const int mean=sum/(int)v.size();
            for(size_t j=0;j<v.size();++j)c.notes[v[j]].velocity=std::clamp(j+1==v.size()?loud+3:j==0?mean:mean-4,1,127);}
        std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!out[i])kept.push_back(c.notes[i]);kept.insert(kept.end(),add.begin(),add.end());c.notes=std::move(kept);tidyNotes(c,len);}
    // the last drop's pad: its top voice an octave up, as long as it stays under the lead's ceiling
    if((int)p.tracks.size()>2&&!s.vocalsPresent){auto& pad=p.tracks[2];const int si=lastDropSection(p);
        if(si>=0&&!pad.locked&&!pad.mute&&pad.instrument!="sample"&&!pad.freeTimeline&&si<(int)pad.clips.size()&&fresh(2,si)){auto& c=pad.clips[(size_t)si];
            if(!c.locked&&c.loopLength<=0&&c.audioOffset<0){std::map<long,size_t> top;std::map<long,int> voices;for(size_t i=0;i<c.notes.size();++i){const long k=std::lround(c.notes[i].start*4);++voices[k];const auto it=top.find(k);if(it==top.end()||c.notes[i].pitch>c.notes[it->second].pitch)top[k]=i;}
                std::vector<Note> add;for(const auto& [k,i]:top){const auto& n=c.notes[i];if(voices[k]<2||n.length<.75||n.pitch+12>84)continue;
                    // only a stable tone goes up among the keys: the fifth, a major third, the root of a chord without its major seventh
                    const auto ch=chordAtBeat(activeHarmony(p,si),p.clipStart(2,si)+n.start+.01);const int rel=((n.pitch-ch.rootPc)%12+12)%12;
                    if(!(rel==7&&ch.fifth==7)&&!(rel==4&&ch.third==4&&ch.eleventh<0)&&!(rel==0&&ch.seventh!=11))continue;Note o=n;o.pitch+=12;o.velocity=std::max(1,n.velocity-10);add.push_back(o);}
                if(!add.empty()){c.notes.insert(c.notes.end(),add.begin(),add.end());tidyNotes(c,p.clipLength(2,si));}}}}
}
// ---- THE BAND LISTENS TO ITSELF: the passes below read the finished parts of the others and give way to them.
// The strokes of a clip, a rolled chord as one, its voices from low to high; `k` counts the song's 16ths.
struct CompStroke {double start=0;long k=0;std::vector<size_t> v;};
static std::vector<CompStroke> compStrokes(Clip& c,double at){
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::vector<CompStroke> out;double last=0;
    for(size_t i=0;i<c.notes.size();++i){if(c.notes[i].articulationKey)continue;const double t=c.notes[i].start;if(out.empty()||(t-out.back().start>=.11&&(t-last>=.05||t-out.back().start>=.24)))out.push_back({t,gridStep(at+t),{}});out.back().v.push_back(i);last=t;}   // (a slow strum is one stroke, as long as its strings follow each other)
    for(auto& a:out)std::stable_sort(a.v.begin(),a.v.end(),[&](size_t x,size_t y){return c.notes[x].pitch<c.notes[y].pitch;});return out;
}
static bool writtenByBand(const Project& p,int ti){if(ti>=(int)p.tracks.size())return false;const auto& t=p.tracks[(size_t)ti];return !t.locked&&!t.mute&&!t.freeTimeline&&t.instrument!="sample"&&(t.engine.pattern<0||t.engine.patternAuto);}
// what a track sounds over the song, in time order: one voice each
struct SoundingNote {double from=0,to=0;int pitch=0;};
static std::vector<SoundingNote> soundingNotes(const Project& p,int ti){
    std::vector<SoundingNote> out;if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].mute)return out;const auto& t=p.tracks[(size_t)ti];
    for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)if(!n.articulationKey)out.push_back({at+n.start,at+n.start+n.length,n.pitch});}
    std::sort(out.begin(),out.end(),[](const SoundingNote& a,const SoundingNote& b){return a.from!=b.from?a.from<b.from:a.pitch<b.pitch;});return out;
}
template<class F> static void eachSounding(const std::vector<SoundingNote>& notes,double from,double to,F&& f){   // the notes that sound between two beats (none is longer than eight bars)
    for(auto it=std::lower_bound(notes.begin(),notes.end(),from-32.,[](const SoundingNote& n,double b){return n.from<b;});it!=notes.end()&&it->from<to;++it)if(it->to>from)f(*it);
}
// a pitch that would grind a semitone against a held note of the other parts
using SoundingParts=std::vector<std::vector<SoundingNote>>;
static bool rubsAgainst(const SoundingParts& parts,int pitch,double from,double to){
    bool rubs=false;for(const auto& part:parts)eachSounding(part,from,to,[&](const SoundingNote& o){rubs=rubs||(std::abs(o.pitch-pitch)%12==1&&std::min(o.to,to)-std::max(o.from,from)>.3);});return rubs;
}
// THE ANSWER IS SPOKEN, THE RIFF IS KEPT (Piano House, '90s, Dance Stabs): the drop's second phrase repeated the first to its last chord.
// Its opening two bars stay, which is what makes the riff known; in its closing two the right hand's top voice says something else: the
// strokes that repeat the first answer take the neighbouring tone of their chord, all in one direction, and the last comes home.
static void pianoAnswer(Project& p,const std::function<bool(int,int)>& fresh){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(!writtenByBand(p,0)||(g!=Genre::pianoHouse&&g!=Genre::ninetiesHouse&&g!=Genre::danceStabs))return;auto& t=p.tracks[0];
    const auto lead=soundingNotes(p,leadTrack);const SoundingParts others{soundingNotes(p,2),soundingNotes(p,3)};
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci);const int si=p.sectionAtBeat(at+.01);
        if(si<0||p.sections[(size_t)si].type!=Section::drop||p.sections[(size_t)si].bars<8)continue;const auto h=activeHarmony(p,si);const long first=std::lround(p.sectionStart(si)*4);const auto line=compStrokes(c,at);
        std::map<long,const CompStroke*> by;for(const auto& a:line)by[a.k-first]=&a;const int ceiling=p.settings.vocalsPresent?79:86;
        for(int phrase=1;phrase*4+4<=p.sections[(size_t)si].bars;phrase+=2){const bool up=((mix(identity(p).seed^0x71374491U)>>(phrase%8))&1u)!=0;std::vector<const CompStroke*> twins;
            for(auto it=by.lower_bound(phrase*64L+32);it!=by.end()&&it->first<phrase*64L+64;++it){const auto before=by.find(it->first-64);if(before==by.end()||it->second->v.size()<3||before->second->v.empty())continue;
                if(c.notes[it->second->v.back()].pitch==c.notes[before->second->v.back()].pitch)twins.push_back(it->second);}
            if(twins.size()<3)continue;twins.pop_back();   // the last stroke comes home
            for(size_t i=0;i<twins.size();++i){if(i%2==0&&twins.size()>3)continue;auto& n=c.notes[twins[i]->v.back()];const auto ch=chordAtBeat(h,twins[i]->k/4.+.01);int to=-1;
                for(int d=2;d<=5&&to<0;++d){const int q=n.pitch+(up?d:-d),r=((q-ch.rootPc)%12+12)%12;if(r!=0&&r!=ch.third%12&&r!=ch.fifth%12&&!(ch.seventh>0&&r==ch.seventh%12))continue;to=q;}
                if(to<0||to>ceiling)continue;const int under=c.notes[twins[i]->v[twins[i]->v.size()-2]].pitch;if(to<under+2||rubsAgainst(others,to,at+n.start,at+n.start+n.length))continue;
                bool free=true;eachSounding(lead,at+n.start,at+n.start+n.length,[&](const SoundingNote& l){free=free&&std::abs(l.pitch-to)!=1&&std::abs(l.pitch-to)!=13&&std::abs(l.pitch-to)!=2;});if(free)n.pitch=to;}}
        tidyNotes(c,p.clipLength(0,(int)ci));}
}
// THE MELODY HAS ITS OWN SHELF: while the lead sounds, a voice of the keys or the guitar from a tone below it to a fourth above stands in
// front of it. That voice goes an octave down where the hand has room, or stays out when the chord is whole without it: never the only
// third or seventh, never below two voices (three for the keys). The montuno and the machine styles keep their figures.
static void melodyShelf(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre))return;auto lead=soundingNotes(p,leadTrack);
    // (a singer's bars ask for the same shelf, around the middle of a voice)
    if(p.settings.vocalsPresent)for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        const int bar=(int)std::lround(p.sectionStart(si)/4);for(int b=0;b<p.sections[(size_t)si].bars;++b)if(singerSings(p,bar+b))lead.push_back({(bar+b)*4.,(bar+b)*4.+4.,67});}
    std::sort(lead.begin(),lead.end(),[](const SoundingNote& x,const SoundingNote& y){return x.from!=y.from?x.from<y.from:x.pitch<y.pitch;});if(lead.empty())return;
    for(int ti:{3,0}){if(!writtenByBand(p,ti))continue;auto& t=p.tracks[(size_t)ti];const int floor=ti==0?50:48;const SoundingParts others=ti==0?SoundingParts{soundingNotes(p,1),soundingNotes(p,2),soundingNotes(p,3),soundingNotes(p,leadTrack)}:SoundingParts{soundingNotes(p,1),soundingNotes(p,2),soundingNotes(p,leadTrack)};const size_t least=ti==0?3:2;const auto g=(Genre)normaliseGenre(p.settings.genre);const bool hook=ti==0&&(g==Genre::pianoHouse||g==Genre::ninetiesHouse||g==Genre::danceStabs||g==Genre::pianoJack);   // (there the drop's piano is the riff: it returns note for note)
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
            const auto type=p.sections[(size_t)si].type;if((type!=Section::main&&type!=Section::drop)||(hook&&type==Section::drop))continue;const auto h=activeHarmony(p,si);std::vector<char> gone(c.notes.size(),0);bool any=false;const auto line=compStrokes(c,at);if(ti==3&&(double)line.size()<p.clipLength(ti,(int)ci)/2)continue;   // (a guitar of a few touches a phrase hides nothing)
            // the hand moves as a hand: a voice in the way goes down in every stroke of the bar over that chord, or in none of them
            const auto inFront=[&](const Note& n){double under=0;eachSounding(lead,at+n.start,at+n.start+n.length,[&](const SoundingNote& l){const int d=n.pitch-l.pitch;if(d>=-2&&d<=5)under+=std::min(l.to,at+n.start+n.length)-std::max(l.from,at+n.start);});return under>=.2||under>=.5*n.length;};
            const auto below=[&](const CompStroke& a,size_t j){const auto& n=c.notes[a.v[j]];const int low=n.pitch-12;return low>=floor&&!rubsAgainst(others,low,at+n.start,at+n.start+n.length)&&std::none_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=a.v[j]&&!gone[o]&&std::abs(c.notes[o].pitch-low)<3;});};
            {std::map<std::array<long,3>,std::vector<std::pair<const CompStroke*,size_t>>> voice;
             for(const auto& a:line)if(a.v.size()>1){const auto ch=chordAtBeat(h,a.k/4.+.01);for(size_t j=0;j<a.v.size();++j)voice[{a.k/16,ch.rootPc*16L+ch.third,-c.notes[a.v[j]].pitch}].push_back({&a,j});}
             for(const auto& [key,strokes]:voice){if(strokes.size()<2||std::none_of(strokes.begin(),strokes.end(),[&](const auto& x){return inFront(c.notes[x.first->v[x.second]]);})||!std::all_of(strokes.begin(),strokes.end(),[&](const auto& x){return below(*x.first,x.second);}))continue;
                for(const auto& x:strokes)c.notes[x.first->v[x.second]].pitch-=12;any=true;}}
            for(auto& a:line){if(a.v.size()<2)continue;size_t voices=a.v.size();const auto ch=chordAtBeat(h,a.k/4.+.01);const auto degree=[&](int pitch){return ((pitch-ch.rootPc)%12+12)%12;};
                for(size_t j=a.v.size();j-->0;){auto& n=c.notes[a.v[j]];if(!inFront(n))continue;
                    const bool alone=std::none_of(line.begin(),line.end(),[&](const CompStroke& o){return &o!=&a&&o.v.size()>1&&o.k/16==a.k/16&&std::any_of(o.v.begin(),o.v.end(),[&](size_t x){return !gone[x]&&c.notes[x].pitch==n.pitch;});});
                    if(alone&&below(a,j)){n.pitch-=12;any=true;continue;}
                    const int r=degree(n.pitch);const bool guide=(r==ch.third%12||(ch.seventh>0&&r==ch.seventh%12))&&std::none_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=a.v[j]&&!gone[o]&&degree(c.notes[o].pitch)==r;});
                    if(voices>least&&!guide){gone[a.v[j]]=1;--voices;any=true;}}}
            if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(ti,(int)ci));}}
}
// THE INNER VOICE LEANS AND SETTLES: where the harmony moves, a middle voice of the keys stays one step above its new place, the fourth over
// the third or the ninth over the root, and falls into it with the next stroke (or halfway through a chord that is held). It is prepared:
// the tone, or its neighbour, was just heard. Gospel and Neo Soul speak this way most; Chill and Soulful often; Deep and Piano House
// now and then. Never against another voice, the bass, the guitar or the lead.
static void innerSuspensions(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,0))return;int often=0;switch((Genre)normaliseGenre(p.settings.genre)){case Genre::gospel:often=85;break;case Genre::neoSoul:often=75;break;case Genre::chill:often=60;break;case Genre::soulful:often=60;break;case Genre::deepHouse:often=30;break;case Genre::pianoHouse:often=15;break;default:return;}
    auto& t=p.tracks[0];std::vector<std::vector<SoundingNote>> others;for(int ti:{1,2,3,leadTrack})others.push_back(soundingNotes(p,ti));
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci),len=p.clipLength(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;const auto h=activeHarmony(p,si);const auto& scale=sgk::scaleIntervals(h.scale);const long first=std::lround(p.sectionStart(si)*4);
        const auto line=compStrokes(c,at);
        const auto chordOf=[&](long k){const long b=(k-first)/16;return chordAtBeat(h,(k%16>=14&&(k-first)%16>=14&&anticipatedLine(p,si,(int)b+1)?first+(b+1)*16:k)/4.+.01);};   // (a pushed chord is the next one)
        const auto same=[](const sgk::Chord& a,const sgk::Chord& b){return a.rootPc==b.rootPc&&a.third==b.third;};std::vector<Note> add;
        for(size_t i=1;i<line.size();++i){const auto& now=line[i];if(now.v.size()<3||same(chordOf(now.k),chordOf(line[i-1].k)))continue;const long bar=(now.k-first)/16;
            if((int)(mix(p.settings.seed^0x243185beU^(std::uint32_t)(bar%8)*0x9e3779b1U)%100)>=often)continue;const auto ch=chordOf(now.k);
            // where it settles: the next stroke over the same chord, or the middle of a chord held on
            double settle=0;size_t to=line.size();if(i+1<line.size()&&same(chordOf(line[i+1].k),ch)&&line[i+1].start-now.start>=.45&&line[i+1].start-now.start<=3.){settle=line[i+1].start;to=i+1;}
            // 4-3 first, then 9-8, 8-7 and 6-5
            std::vector<size_t> order;for(int want=0;want<4;++want)for(size_t j=1;j+1<now.v.size();++j){const int r=((c.notes[now.v[j]].pitch-ch.rootPc)%12+12)%12;if(r==(want==0?ch.third%12:want==1?0:want==2?(ch.seventh>0?ch.seventh%12:-1):ch.fifth%12))order.push_back(j);}
            for(size_t j:order){auto& n=c.notes[now.v[j]];const int r=((n.pitch-ch.rootPc)%12+12)%12;int lift=r==ch.third%12?5-ch.third:r==0?2:r==ch.fifth%12?2:12-r;if(lift<1||lift>2)continue;
                if(r==ch.fifth%12&&std::find(scale.begin(),scale.end(),((n.pitch+2-h.key)%12+12)%12)==scale.end())lift=1;const int high=n.pitch+lift;
                if(std::find(scale.begin(),scale.end(),((high-h.key)%12+12)%12)==scale.end())continue;
                if(!settle){if(n.length<1.5)continue;}
                const double until=settle?settle:n.start+std::min(2.,std::max(1.,std::floor(n.length/2.)));if(until>=len-.1||!same(chordOf(gridStep(at+until)),ch))continue;
                if(std::none_of(line[i-1].v.begin(),line[i-1].v.end(),[&](size_t o){return std::abs(c.notes[o].pitch-high)<=2;}))continue;   // prepared by the chord before
                const auto grinds=[](int a,int b){const int d=std::abs(a-b);return d==0||d==1||d==13;};
                if(std::any_of(now.v.begin(),now.v.end(),[&](size_t o){return o!=now.v[j]&&grinds(c.notes[o].pitch,high);}))continue;
                bool clear=true;for(const auto& part:others)eachSounding(part,at+n.start,at+until,[&](const SoundingNote& o){clear=clear&&!(grinds(o.pitch,high)&&std::min(o.to,at+until)-std::max(o.from,at+n.start)>.1);});if(!clear)continue;
                const Note home=n;n.pitch=high;n.velocity=std::min(127,n.velocity+4);const double end=std::max(home.start+home.length,until+.4);n.length=until-n.start;
                const bool there=to<line.size()&&std::any_of(line[to].v.begin(),line[to].v.end(),[&](size_t o){return c.notes[o].pitch==home.pitch;});
                if(!there){Note m=home;m.start=until;m.length=to<line.size()?std::max(.25,c.notes[line[to].v.front()].length):std::max(.25,std::min(end,len)-until);m.velocity=std::max(1,home.velocity-6);add.push_back(m);}
                break;}}
        if(!add.empty())c.notes.insert(c.notes.end(),add.begin(),add.end());tidyNotes(c,len);}
}
// ...and the last word is the ear's: a voice of the keys that still grinds a semitone against a held note of the pad, the guitar or the lead
// goes to the octave where it does not, or stays out of a chord that is whole without it.
static void keysYield(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,0)||isElectronicGenre(p.settings.genre)||isAfroLatinGenre(p.settings.genre))return;auto& t=p.tracks[0];const SoundingParts others{soundingNotes(p,2),soundingNotes(p,3),soundingNotes(p,leadTrack)};
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type==Section::breakdown)continue;   /* (the break's chord and its answer are one thought) */ std::vector<char> gone(c.notes.size(),0);bool any=false;
        for(const auto& a:compStrokes(c,at)){size_t voices=a.v.size();for(size_t j:a.v){auto& n=c.notes[j];const double from=at+n.start,to=from+n.length;if(n.length<.4||!rubsAgainst(others,n.pitch,from,to))continue;
                const auto free=[&](int pitch){return pitch>=50&&pitch<=84&&!rubsAgainst(others,pitch,from,to)&&std::none_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=j&&!gone[o]&&std::abs(c.notes[o].pitch-pitch)<2;});};
                if(free(n.pitch-12))n.pitch-=12;else if(free(n.pitch+12))n.pitch+=12;else if(voices>2){gone[j]=1;--voices;}else continue;any=true;}}
        if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(0,(int)ci));}
}
// THE TOP VOICE STILL SINGS: where a voice of the keys changed octave after the hand had weighed the chord, the accent stayed on a note that is no
// longer the melody of it. The loudest touch of a chord goes back to its highest note.
static void topSings(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,0)||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[0];
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;
        for(const auto& a:compStrokes(c,at)){if(a.v.size()<3)continue;size_t loud=a.v.back();for(size_t j:a.v)if(c.notes[j].velocity>c.notes[loud].velocity)loud=j;std::swap(c.notes[loud].velocity,c.notes[a.v.back()].velocity);}}
}
// ONE HAND, ONE GRIP: the passes that keep the guitar off the piano, the pad and the bass moved single strings, stroke by stroke, and the same chord
// came back with a note an octave up, then down, over two octaves: no hand does that. In verses and drops each chord of an eight-bar phrase
// has one grip, within a tenth and a third, near where the part was, clear of the pad and the lead and close to the grip before it. A string
// that still grinds is muted. Lines, slides and two-note figures without a grip stay as written.
static void guitarGrip(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,3)||isElectronicGenre(p.settings.genre))return;auto& t=p.tracks[3];const auto lead=soundingNotes(p,leadTrack),bass=soundingNotes(p,1);const SoundingParts others{soundingNotes(p,2),lead};
    const int ceiling=p.settings.vocalsPresent?79:81;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(3,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const auto line=compStrokes(c,at);
        const auto pcs=[&](const CompStroke& a){std::set<int> out;for(size_t j:a.v)out.insert(c.notes[j].pitch%12);return out;};
        const auto slides=[&](const CompStroke& a){for(size_t i=1;i<a.v.size();++i)if(c.notes[a.v[i]].pitch-c.notes[a.v[i-1]].pitch<2)return true;double brief=99,rings=0;for(size_t j:a.v){brief=std::min(brief,c.notes[j].length);rings=std::max(rings,c.notes[j].length);}return a.v.size()>6||rings>2.*brief+.3;};   // (nor a picked chord whose strings ring on their own)
        // the chords of each phrase, in the order they come
        std::vector<std::pair<std::pair<long,std::set<int>>,std::vector<const CompStroke*>>> chords;
        for(const auto& a:line){if(a.v.size()<3||slides(a))continue;auto tones=pcs(a);if(tones.size()<3)continue;const std::pair<long,std::set<int>> key{(a.k-std::lround(at*4))/128,std::move(tones)};
            auto it=std::find_if(chords.begin(),chords.end(),[&](const auto& x){return x.first==key;});if(it==chords.end()){chords.push_back({key,{}});it=std::prev(chords.end());}it->second.push_back(&a);}
        if(chords.empty())continue;std::vector<char> gone(c.notes.size(),0);std::vector<std::vector<int>> grips;bool any=false;
        for(const auto& [key,strokes]:chords){const std::vector<int> tones(key.second.begin(),key.second.end());const size_t voices=tones.size();
            double center=0;for(const auto* a:strokes)for(size_t j:a->v)center+=c.notes[j].pitch;center/=double(strokes.size()*voices);
            std::vector<int> best;double least=1e9;const std::vector<int>* before=nullptr;for(const auto& g:grips)if(!g.empty())before=&g;
            const auto weigh=[&](std::vector<int> grip){std::sort(grip.begin(),grip.end());if(grip.front()<48||grip.back()>ceiling||grip.back()-grip.front()>16)return;for(size_t i=1;i<grip.size();++i)if(grip[i]-grip[i-1]<2)return;
                double mid=0;for(int q:grip)mid+=q;mid/=double(voices);double cost=0;
                for(const auto* a:strokes)for(int q:grip){const double from=at+a->start,to=from+c.notes[a->v.front()].length;if(rubsAgainst(others,q,from,to))cost+=3;
                    eachSounding(lead,from,to,[&](const SoundingNote& l){const int d=q-l.pitch;if(d>=-2&&d<=5)cost+=1;});eachSounding(bass,from+.02,from+.1,[&](const SoundingNote& l){if(q<l.pitch+5)cost+=2;});}
                cost/=double(strokes.size());cost+=.12*std::abs(mid-center);
                if(before)cost+=.05*std::abs(grip.back()-before->back());
                for(size_t i=0;i<grips.size();++i)if(chords[i].first.second==key.second&&grips[i]!=grip)cost+=.4;   // (the same chord in an earlier phrase)
                if(cost<least-1e-9){least=cost;best=grip;}};
            for(size_t low=0;low<voices;++low)for(int octave=3;octave<=6;++octave){std::vector<int> grip;int q=tones[low]+12*(octave+1);for(size_t i=0;i<voices;++i){const int tone=tones[(low+i)%voices];while(q%12!=tone)++q;grip.push_back(q);}weigh(grip);
                if(voices>=3){grip[1]+=12;weigh(grip);}}   // (closed, and open with the second voice on top)
            grips.push_back(best);if(best.empty())continue;
            for(const auto* a:strokes){size_t left=a->v.size();std::set<int> held;for(size_t j:a->v){auto& n=c.notes[j];for(int q:best)if(q%12==n.pitch%12){if(!held.insert(q).second)q+=12;   /* (a doubled string: its octave, where the hand reaches) */
                        if(q>best.back()+5||q>ceiling||(q>best.back()&&!held.insert(q).second)){gone[j]=1;--left;any=true;}else if(q!=n.pitch){n.pitch=q;any=true;}break;}if(gone[j])continue;
                if(left>2&&rubsAgainst(others,n.pitch,at+n.start,at+n.start+n.length)){gone[j]=1;--left;any=true;}}}}
        // a two-note figure of the same chord is played inside its grip
        for(const auto& a:line){if(a.v.size()!=2||slides(a))continue;const auto tones=pcs(a);const long phrase=(a.k-std::lround(at*4))/128;if(tones.size()!=2)continue;
            for(size_t i=0;i<chords.size();++i){if(grips[i].empty()||chords[i].first.first!=phrase||!std::includes(chords[i].first.second.begin(),chords[i].first.second.end(),tones.begin(),tones.end()))continue;
                if(std::none_of(chords[i].second.begin(),chords[i].second.end(),[&](const CompStroke* o){return o->k/16==a.k/16;}))continue;
                std::vector<int> to;for(size_t j:a.v)for(int q:grips[i])if(q%12==c.notes[j].pitch%12){to.push_back(q);break;}
                if(to.size()==2)for(size_t v=0;v<2;++v){auto& n=c.notes[a.v[v]];if(n.pitch!=to[v]&&!rubsAgainst(others,to[v],at+n.start,at+n.start+n.length)){n.pitch=to[v];any=true;}}
                break;}}
        // a pickup that now touches the string the chord strikes is part of the chord: one stroke, not two
        if(any)for(size_t i=0;i<c.notes.size();++i)if(!gone[i])for(size_t j=0;j<c.notes.size();++j)if(!gone[j]&&c.notes[j].pitch==c.notes[i].pitch&&c.notes[j].start>c.notes[i].start+1e-6&&c.notes[j].start-c.notes[i].start<.125){gone[i]=1;break;}
        if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(3,(int)ci));}
}
// ARTICULATION IS PART OF THE RIFF (Jackin' Piano): over eight bars the hand calls short, answers held, calls short again and closes on a held
// chord. A held chord stops where the snare speaks and at the next stroke, so the drums keep their drive; no stroke moves.
static void jackTouch(Project& p,const std::function<bool(int,int)>& fresh){
    if((Genre)normaliseGenre(p.settings.genre)!=Genre::pianoJack||!writtenByBand(p,0))return;auto& t=p.tracks[0];
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci),len=p.clipLength(0,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const long first=std::lround(p.sectionStart(si)*4);const auto line=compStrokes(c,at);
        for(size_t i=0;i<line.size();++i){const long k=line[i].k-first,bar=(k/16)%8;const bool closes=bar==7&&(i+1==line.size()||(line[i+1].k-first)/16!=k/16),held=bar==2||bar==3||closes;
            const double next=i+1<line.size()?line[i+1].start:len;double stop=std::min(next-1./32.,line[i].start+1.);for(long q=k+1;q<=k+4;++q)if(q%8==4){stop=std::min(stop,(first+q)/4.-at-1./32.);break;}
            for(size_t j:line[i].v){auto& n=c.notes[j];if(held)n.length=std::max(n.length,stop-n.start);else n.length=std::min(n.length,.2);}}
        tidyNotes(c,len);}
}
// THE GUITAR LEAVES THE BASS ITS SYNCOPATION (Disco, and the chopped guitars of Soulful and Jackin'): its hand never stops, but where the bass
// speaks off the beat the stroke is lighter and shorter, and no voice of it sits on the bass's own register.
static void guitarUnderBass(Project& p,const std::function<bool(int,int)>& fresh){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(!writtenByBand(p,3)||(g!=Genre::discoHouse&&g!=Genre::soulful&&g!=Genre::jackinHouse&&g!=Genre::pianoJack))return;auto& t=p.tracks[3];const auto bass=soundingNotes(p,1);const SoundingParts others{soundingNotes(p,2),soundingNotes(p,leadTrack)};
    std::map<long,int> spoken;for(const auto& n:bass){const long k=gridStep(n.from);if(k%4!=0)spoken[k]=n.pitch;}
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(3,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;std::vector<char> gone(c.notes.size(),0);const auto line=compStrokes(c,at);int sum=0,count=0;
        for(const auto& a:line)if(a.v.size()>1&&!spoken.count(a.k))for(size_t j:a.v){sum+=c.notes[j].velocity;++count;}const int ceiling=count>=4?std::max(1,(int)std::lround(.86*sum/count)):0;
        for(const auto& a:line){size_t voices=a.v.size();int under=-1;eachSounding(bass,at+a.start+.02,at+a.start+.1,[&](const SoundingNote& n){under=std::max(under,n.pitch);});
            if(under>=0)for(size_t j:a.v){auto& n=c.notes[j];if(n.pitch>=under+5)continue;const int up=n.pitch+12;const bool struck=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return &o!=&n&&o.pitch==up&&std::abs(o.start-n.start)<.2;});if(up<=79&&!struck&&!rubsAgainst(others,up,at+n.start,at+n.start+n.length)&&std::none_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=j&&!gone[o]&&std::abs(c.notes[o].pitch-up)<2;}))n.pitch=up;else if(voices>2){gone[j]=1;--voices;}}
            if(ceiling&&a.v.size()>1&&spoken.count(a.k))for(size_t j:a.v){auto& n=c.notes[j];n.velocity=std::min(n.velocity,std::max(ceiling,(int)std::lround(.76*n.velocity)));n.length=std::min(n.length,.3);}}
        std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(3,(int)ci));}
}
// ONE SHUFFLE FOR EVERYONE: several passes write a stroke on the plain 16th where the drums play it late, and the ear hears two feels at once
// (a straight guitar in Garage, a straight lead in Deep House). A stroke on an odd 16th that sits ahead of the band's swing moves
// onto it, with the small lateness of its own hand; one already in the pocket is left alone. Chords move whole.
static void oneShuffle(Project& p,const std::function<bool(int,int)>& fresh){
    for(int ti:{0,2,3,leadTrack}){if(!writtenByBand(p,ti))continue;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double swing=.25/3.*takeFeel(t.engine.swing,c.feel[1],p.settings.swing);if(swing<.02)continue;
            const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const auto line=compStrokes(c,at);double hand=0;int even=0;for(const auto& a:line)if(a.k%2==0){hand+=at+a.start-a.k/4.;++even;}hand=even?std::clamp(hand/even,0.,.03):0;bool any=false;
            for(size_t i=0;i<line.size();++i){const auto& a=line[i];if(a.k%2==0)continue;const double own=at+a.start-a.k/4.,shift=swing+hand-own;if(shift<std::max(.012,.3*swing))continue;
                const double next=i+1<line.size()?line[i+1].start:len;double tail=a.start;for(size_t j:a.v)tail=std::max(tail,c.notes[j].start);if(tail+shift>=next-.13)continue;   // (never onto the next stroke)
                for(size_t j:a.v){auto& n=c.notes[j];const double end=n.start+n.length;n.start+=shift;n.length=std::max(.06,end-n.start<.08?std::min(n.length,next-n.start-1./64.):end-n.start);}any=true;}
            if(any)tidyNotes(c,len);}}
}
// THE GUITAR KEEPS ITS STREAM (Disco): the hand of a disco guitar is part of the floor, and where the thinning passes left it silent for two bars
// or more of a drop it comes back with a bar it already plays over the same chords.
static void guitarStream(Project& p,const std::function<bool(int,int)>& fresh){
    if((Genre)normaliseGenre(p.settings.genre)!=Genre::discoHouse||!writtenByBand(p,3))return;auto& t=p.tracks[3];const SoundingParts others{soundingNotes(p,2),soundingNotes(p,leadTrack)};
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(3,(int)ci);const int si=p.sectionAtBeat(at+.01);
        if(si<0||p.sections[(size_t)si].type!=Section::drop||std::abs(at-p.sectionStart(si))>.001)continue;const int bars=(int)std::lround(p.clipLength(3,(int)ci)/4);const auto h=activeHarmony(p,si);
        std::vector<std::vector<Note>> bar((size_t)std::max(0,bars));for(const auto& n:c.notes){if(n.articulationKey){bar.clear();break;}const long b=gridStep(n.start)/16;if(b>=0&&b<bars)bar[(size_t)b].push_back(n);}if(bar.empty())continue;
        const auto same=[&](int a,int b){for(int q=0;q<4;++q){const auto x=chordAtBeat(h,at+a*4.+q+.01),y=chordAtBeat(h,at+b*4.+q+.01);if(x.rootPc!=y.rootPc||x.third!=y.third||x.fifth!=y.fifth||x.seventh!=y.seventh)return false;}return true;};
        const auto played=bar;bool any=false;const int stop=p.sections[(size_t)si].dropGap>0||p.sections[(size_t)si].preDropSilence||bandGestureAt(p,si+1)?bars-1:bars;
        for(int b=0;b<stop;++b){if(!played[(size_t)b].empty())continue;const bool run=(b>0&&played[(size_t)b-1].empty())||(b+1<stop&&played[(size_t)b+1].empty());if(!run)continue;int from=-1;
            for(int d:{4,8,2,6,1,3,5,7,16,12})for(int x:{b-d,b+d})if(from<0&&x>=0&&x<bars&&(x+1)%8!=0&&played[(size_t)x].size()>=6&&same(x,b))from=x;
            if(from<0)continue;const double end=(b+1)*4.-1./32.;for(auto n:played[(size_t)from]){n.start+=(b-from)*4.;if(n.start<b*4.||n.start>=end)continue;n.length=std::min(n.length,end-n.start);if(rubsAgainst(others,n.pitch,at+n.start,at+n.start+n.length))continue;n.velocity=std::max(1,n.velocity-3);c.notes.push_back(n);any=true;}}
        if(any)tidyNotes(c,p.clipLength(3,(int)ci));}
}
// THE GUITAR HOLDS THE CLAVE TO THE LAST BAR (Latin): at the edges of a section, where the fills and the entries are, and in the two bars where the
// guitar itself comes back after a rest, a guitar stroke a 16th or two beside a clave stroke nobody plays moves onto it, whole and never over
// another stroke. A section where the rim rests is still in the song's clave.
static void guitarClave(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.settings.genre!=latinHouseGenre||!writtenByBand(p,3)||p.tracks[(size_t)(4+(int)fgd::Lane::rim)].mute)return;auto& t=p.tracks[3];const auto song=songClaveOf(p);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(3,(int)ci),len=p.clipLength(3,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;
        const auto type=p.sections[(size_t)si].type;const int bars=p.sections[(size_t)si].bars;if((type!=Section::main&&type!=Section::drop)||bars<4)continue;auto stroke=bars>=8?claveOf(p,{(size_t)si}):song;if(std::none_of(stroke.begin(),stroke.end(),[](bool x){return x;}))stroke=song;
        const long first=std::lround(p.sectionStart(si)*4);const auto line=compStrokes(c,at);std::set<long> on;std::set<long> spoken;for(const auto& a:line){on.insert(a.k-first);spoken.insert((a.k-first)/16);}
        const auto entering=[&](long b){return !spoken.count(b-1)||(!spoken.count(b-2)&&b>=2);};const double swing=takeFeel(t.engine.swing,c.feel[1],p.settings.swing)/12.;bool any=false;
        for(size_t i=0;i<line.size();++i){const long k=line[i].k-first,bar=k/16;if(k<=0||(bar>=2&&bar<bars-2&&!entering(bar))||stroke[(size_t)(k%32)])continue;long to=-1;for(long d:{1L,-1L,2L,-2L}){const long q=k+d;if(q<0||q/16!=bar||!stroke[(size_t)(q%32)]||on.count(q))continue;if(std::abs(d)==2&&on.count(k+d/2))continue;to=q;break;}
            if(to<0)continue;const double shift=(to-k)*.25+(to%2?swing:0.)-(k%2?swing:0.);const double next=i+1<line.size()?line[i+1].start:len,before=i?line[i-1].start:-1;if(line[i].start+shift>=next-.1||line[i].start+shift<=before+.1)continue;
            const auto x=chordAtBeat(activeHarmony(p,si),(first+k)/4.+.01),y=chordAtBeat(activeHarmony(p,si),(first+to)/4.+.01);if(x.rootPc!=y.rootPc||x.third!=y.third)continue;
            for(size_t j:line[i].v){auto& n=c.notes[j];n.start+=shift;n.length=std::max(.06,std::min(n.length,next-n.start-1./64.));}
            if(shift<0)for(auto& n:c.notes)if(n.start<line[i].start+shift-.01&&n.start+n.length>line[i].start+shift)n.length=std::max(.06,line[i].start+shift-n.start);
            on.erase(k);on.insert(to);any=true;}
        if(any)tidyNotes(c,len);}
}
// THE HANDS LEAVE THE BASS ITS OFF-BEATS (Afro and Latin): where the bass speaks alone between two kicks, a loud hand, clap or rim on the same 16th
// hides the word. Over the two-bar figure those strokes become ghosts, the same ones at every return, so the drums stay as busy and
// the bass is heard. The backbeat, the clave and the conga's open tones into the bar stay as they are, and so does the kick.
static void handsUnderBass(Project& p,Scope scope,int track,int section,int lastClip){
    if(!isAfroLatinGenre(p.settings.genre)||(int)p.tracks.size()<16||p.tracks[1].mute)return;const bool latin=p.settings.genre==latinHouseGenre;
    for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if((sec.type!=Section::main&&sec.type!=Section::drop)||sec.bars<4)continue;const long first=std::lround(p.sectionStart(si)*4),end=first+sec.bars*16L;
        const auto figure=[&](int ti){std::array<int,32> count{};const auto& t=p.tracks[(size_t)ti];if(t.mute)return count;std::set<long> on;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const long k=gridStep(at+n.start);if(k>=first&&k<end)on.insert(k-first);}}for(long k:on)++count[(size_t)(k%32)];return count;};
        const auto bass=figure(1),kick=figure(4);const auto clave=latin?claveOf(p,{(size_t)si}):std::array<bool,32>{};const int cycles=std::max(1,sec.bars/2);
        std::array<bool,32> word{};for(int k=0;k<32;++k)word[(size_t)k]=k%4!=0&&bass[(size_t)k]*2>=cycles&&kick[(size_t)k]*2<cycles;
        for(int ti:{6,7,13,14,15}){auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
            for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const double at=p.clipStart(ti,(int)ci);
                for(auto& n:c.notes){const long k=gridStep(at+n.start);if(k<first||k>=end)continue;const long bar=(k-first)/16;const size_t q=(size_t)((k-first)%32);if(!word[q]||clave[q]||bar%8==7||(latin&&ti==13&&q%16>=12))continue;n.velocity=std::min(n.velocity,ti==13?76:72);}}}}
}
// THE MACHINE'S LOOP (Techno): the hypnosis is a figure that returns and one thing that moves. The bass and the shaker wrote every bar a little
// differently, so nothing held. Every eight bars their second half now plays the first again over the same chord, and only its last bar turns.
static void machineLoop(Project& p,Scope scope,int track,int section,int lastClip,int ti){
    if(p.settings.genre!=technoGenre||ti>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);
        if(si<0||std::abs(at-p.sectionStart(si))>.001)continue;const auto type=p.sections[(size_t)si].type;const int bars=p.sections[(size_t)si].bars;if((type!=Section::main&&type!=Section::drop)||bars<8)continue;const auto h=activeHarmony(p,si);
        const auto same=[&](int a,int b){if(isDrumTrack(ti))return true;for(int q=0;q<8;++q){const auto x=chordAtBeat(h,at+a*4.+q*.5+.01),y=chordAtBeat(h,at+b*4.+q*.5+.01);if(x.rootPc!=y.rootPc||x.third!=y.third)return false;}return true;};
        std::vector<std::vector<Note>> bar((size_t)bars);bool plain=true;for(const auto& n:c.notes){const long b=gridStep(n.start)/16;if(b<0||b>=bars||n.articulationKey){plain=false;break;}bar[(size_t)b].push_back(n);}if(!plain)continue;bool any=false;
        const auto traded=[&](int b){bool seven=false,eight=false;for(const auto& n:bar[(size_t)b]){const long k=gridStep(n.start)%16;seven=seven||k==7;eight=eight||k==8;}return ti==1&&b>=8&&seven&&!eight;};   // (the accent the bass trades with the kick is the thing that moves)
        const auto say=[&](int b,int from){if(b<0||from<0||b>=bars-1||from>=bars||bar[(size_t)from].empty()||bar[(size_t)b].empty()||traded(b)||!same(b,from))return;auto copy=bar[(size_t)from];for(auto& n:copy)n.start+=(b-from)*4.;bar[(size_t)b]=std::move(copy);any=true;};
        for(int b=0;b<bars;++b){const int in=b%8;if(in==2||in==3)say(b,b-2);else if(in>=4&&in<7)say(b,b-4);else if(in<2&&b>=16&&b%16<2)say(b,b-16);}
        if(!any)continue;c.notes.clear();for(auto& b:bar)c.notes.insert(c.notes.end(),b.begin(),b.end());
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);if(!isDrumTrack(ti))for(size_t i=0;i+1<c.notes.size();++i)if(c.notes[i].start+c.notes[i].length>c.notes[i+1].start)c.notes[i].length=std::max(1./16.,c.notes[i+1].start-c.notes[i].start);
        tidyNotes(c,len);}
}
// THE DROP LANDS TOGETHER: after the lift and the stop the kick and the crash came down alone in half of the drops, the chord a beat later and the bass after it. On the first stroke of
// every drop the keys strike the chord they are about to play, the guitar where the keys rest, and the bass its root; from the second beat each goes back to its own figure.
// Techno keeps its riff bare over the kick: there only the bass lands. A part regenerated alone lands at the same place.
static void landChord(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.settings.genre==technoGenre)return;const auto family=grammar(p.settings.genre).family;const bool held=family==HookFamily::sung||family==HookFamily::pulse;
    for(int ti:{0,3}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(int si=1;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){auto& c=t.clips[(size_t)si];const double at=p.sectionStart(si);if(p.sections[(size_t)si].type!=Section::drop||p.sections[(size_t)si-1].type==Section::drop||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||!fresh(ti,si)||std::abs(p.clipStart(ti,si)-at)>.001)continue;
            if(ti==3&&!p.tracks[0].mute&&si<(int)p.tracks[0].clips.size()&&std::any_of(p.tracks[0].clips[(size_t)si].notes.begin(),p.tracks[0].clips[(size_t)si].notes.end(),[](const Note& n){return n.start<.14;}))continue;   // (the keys have landed)
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);if(c.notes.empty()||c.notes.front().articulationKey||gridStep(c.notes.front().start)<1||c.notes.front().start>=15.)continue;   // (a drop that opens on drums, bass and hook alone does so on purpose)
            if(gridStep(c.notes.front().start)==1){const double late=c.notes.front().start;for(auto& n:c.notes){if(n.start-late>=.11)break;n.start-=late;n.length+=late;}continue;}   // (a 16th late is on the way to the one)
            const auto h=activeHarmony(p,si);const auto now=chordAtBeat(h,at+.01);std::vector<Note> chord;double next=c.notes.front().start;
            for(size_t i=0;i<c.notes.size()&&c.notes[i].start<16&&chord.empty();){size_t j=i+1;while(j<c.notes.size()&&c.notes[j].start-c.notes[i].start<.11)++j;const auto then=chordAtBeat(h,at+c.notes[i].start+.01);
                if(j-i>=3&&then.rootPc==now.rootPc&&then.third==now.third&&then.fifth==now.fifth&&then.seventh==now.seventh)for(size_t k=i;k<j;++k){auto n=c.notes[k];n.start=std::max(0.,n.start-c.notes[i].start);n.length=std::max(.15,std::min(held?1.4:.4,next-n.start-.06));
                    n.velocity=std::min(112,n.velocity+6);if(!bandRubs(p,ti,at,at+n.length,n.pitch))chord.push_back(n);}
                if(chord.size()<2)chord.clear();i=j;}
            if(chord.empty())continue;c.notes.insert(c.notes.end(),chord.begin(),chord.end());std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);}}
}
static void landBass(Project& p,Scope scope,int track,int section,int lastClip){
    if(!writtenByBand(p,1))return;auto& t=p.tracks[1];
    for(int si=1;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){auto& c=t.clips[(size_t)si];const double at=p.sectionStart(si);if(p.sections[(size_t)si].type!=Section::drop||p.sections[(size_t)si-1].type==Section::drop||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.empty()||!editableTake(p,scope,track,section,1,si,lastClip)||std::abs(p.clipStart(1,si)-at)>.001)continue;
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);auto& first=c.notes.front();if(first.articulationKey||gridStep(first.start)<1||first.start>=8)continue;
        if(gridStep(first.start)==1){first.length+=first.start;first.start=0;continue;}   // (a 16th late is on the way to the one)
        const auto now=chordAtBeat(activeHarmony(p,si),at+.01);
        int q=-1;for(int d=0;d<=24&&q<0;++d)for(int x:{first.pitch-d,first.pitch+d})if(q<0&&x>=std::max(28,t.engine.rangeLow)&&x<=std::min(50,t.engine.rangeHigh)&&((x-now.rootPc)%12+12)%12==0)q=x;if(q<0)continue;
        Note n=first;n.pitch=q;n.start=0;n.length=std::max(.15,std::min(isElectronicGenre(p.settings.genre)?.4:.9,first.start-.06));for(const auto& o:c.notes)if(o.start<8)n.velocity=std::max(n.velocity,o.velocity);c.notes.push_back(n);tidyNotes(c,p.clipLength(1,si));}
}
// THE LAST DROP GROWS TO ITS END (Electro): it opened fuller than the others and then stood still, thirty-two bars on one level. From its second half
// the bass throws its octave into the next bar, at the end of every four bars and then of every two; for the last eight bars before the way out the ride takes the beat
// over the open hats. The kick, the riff and the closing bar stay. From the form and the part itself: a part written again alone grows at the same places.
static void lastDropGrows(Project& p,Scope scope,int track,int section,int lastClip,int ti){
    if(p.settings.genre!=electroHouseGenre||ti>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)ti];if(ti==1?!writtenByBand(p,1):t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))return;
    int si=-1,drops=0;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::drop){si=i;++drops;}if(drops<2||si>=(int)t.clips.size()||p.sections[(size_t)si].bars<16)return;
    auto& c=t.clips[(size_t)si];const int bars=p.sections[(size_t)si].bars;const double at=p.sectionStart(si);if(c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.empty()||std::abs(p.clipStart(ti,si)-at)>.001||!editableTake(p,scope,track,section,ti,si,lastClip))return;
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::set<long> on;for(const auto& n:c.notes){if(n.articulationKey)return;on.insert(gridStep(n.start));}std::vector<Note> add;
    if(ti==1){const auto h=activeHarmony(p,si);for(int bar=bars/2;bar<bars-1;++bar){if(bar%(bar>=bars-8?2:4)!=(bar>=bars-8?1:3))continue;const long k=bar*16L+14;if(on.count(k)||on.count(k-1)||on.count(k+1))continue;
            const Note* was=nullptr;for(const auto& n:c.notes)if(gridStep(n.start)<k)was=&n;if(!was)continue;const auto ch=chordAtBeat(h,at+k/4.+.01);int q=-1;for(int x=std::max(36,t.engine.rangeLow);x<=std::min(55,t.engine.rangeHigh);++x)if(((x-ch.rootPc)%12+12)%12==0&&x>was->pitch)
                {q=x;break;}
            if(q<0)continue;Note n=*was;n.start=k/4.;n.length=.2;n.pitch=q;add.push_back(n);}
        for(const auto& a:add)for(auto& n:c.notes)if(n.start<a.start&&n.start+n.length>a.start-.04)n.length=std::max(.1,a.start-.04-n.start);}
    else{const int pitch=c.notes.front().pitch;for(int bar=bars-8;bar<bars-1;++bar)for(int beat=0;beat<4;++beat){const long k=bar*16L+beat*4;if(on.count(k)||on.count(k-1)||on.count(k+1))continue;add.push_back({k/4.,.2,pitch,beat%2?66:60,ti-4});}}
    if(add.empty())return;c.notes.insert(c.notes.end(),add.begin(),add.end());tidyNotes(c,p.clipLength(ti,si));
}
// THE BASS LISTENS TO THE RIFF (Electro): both struck the same off-beats, bar after bar. Where the riff is stated, at
// the head of every sixteen bars, the bass leaves the off-beats of its answer to it and keeps its own, the beats and at least three strokes.
static void bassUnderRiff(Project& p,Scope scope,int track,int section,int lastClip){
    if(p.settings.genre!=electroHouseGenre||!writtenByBand(p,1))return;auto& t=p.tracks[1];const char* riff=electronicCell(p);   // (the riff as the song wrote it: the bass is the same with a singer in its place)
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,1,(int)ci,lastClip))continue;const double at=p.clipStart(1,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::drop)continue;
        const long first=std::lround(p.sectionStart(si)*4);std::map<long,int> left;for(const auto& n:c.notes)++left[(gridStep(at+n.start)-first)/16];std::vector<Note> kept;
        for(const auto& n:c.notes){const long k=gridStep(at+n.start)-first,bar=k/16;if(bar%16==1&&k%4!=0&&riff[k%16]=='x'&&left[bar]>3){--left[bar];continue;}kept.push_back(n);}
        if(kept.size()!=c.notes.size()){c.notes=std::move(kept);tidyNotes(c,p.clipLength(1,(int)ci));}}
}
// THE ANSWER OF THE KEYS IS HEARD: where the lead (or the singer) stops and the piano replies, the guitar struck the same instants with a voice on top of the
// piano's own melody, and the reply came out only by muting it. For the length of the exchange the guitar changes register: the grip goes
// under the reply, or gives up the voices that cover it, and touches it lighter. It keeps its strokes, and elsewhere nothing changes.
static void guitarUnderReply(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre)||!writtenByBand(p,3)||p.tracks[0].mute)return;auto& t=p.tracks[3];const auto lead=soundingNotes(p,leadTrack),bass=soundingNotes(p,1);const SoundingParts others{soundingNotes(p,2),lead};
    std::set<long> sung;for(const auto& n:lead)sung.insert(gridStep(n.from));
    std::map<long,std::vector<int>> keys;{auto copy=p.tracks[0];for(size_t ci=0;ci<copy.clips.size();++ci){const double at=p.clipStart(0,(int)ci);for(const auto& a:compStrokes(copy.clips[ci],at)){if(a.v.size()<2||copy.clips[ci].notes[a.v.back()].velocity<45)continue;auto& v=keys[a.k];for(size_t j:a.v)v.push_back(copy.clips[ci].notes[j].pitch);}}}
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(3,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::drop)continue;
        std::vector<char> gone(c.notes.size(),0);bool any=false;
        for(const auto& a:compStrokes(c,at)){int reply=-1;for(long d:{0,1,-1}){const auto k=keys.find(a.k+d);if(k==keys.end()||sung.count(k->first)||sung.count(k->first-1)||sung.count(k->first+1)||(p.settings.vocalsPresent&&singerSings(p,(int)(k->first/16))))continue;reply=*std::max_element(k->second.begin(),k->second.end());break;}
            if(reply<0)continue;const auto covers=[&](int q){return q>=reply-1&&q<=reply+4;};if(std::none_of(a.v.begin(),a.v.end(),[&](size_t j){return covers(c.notes[j].pitch);}))continue;
            int under=0;eachSounding(bass,at+a.start,at+a.start+.2,[&](const SoundingNote& n){under=std::max(under,n.pitch);});
            size_t voices=a.v.size();const auto fits=[&](size_t j){const auto& n=c.notes[j];const int q=n.pitch-12;return q>=48&&q>=under+5&&!rubsAgainst(others,q,at+n.start,at+n.start+n.length)&&std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.pitch==q&&std::abs(o.start-n.start)<.2;});};
            if(std::all_of(a.v.begin(),a.v.end(),fits)&&c.notes[a.v.back()].pitch-12<reply-1){for(size_t j:a.v)c.notes[j].pitch-=12;any=true;}
            else for(size_t i=a.v.size();i-->0;){auto& n=c.notes[a.v[i]];if(!covers(n.pitch))continue;const bool alone=std::none_of(a.v.begin(),a.v.end(),[&](size_t o){return o!=a.v[i]&&!gone[o]&&std::abs(c.notes[o].pitch-n.pitch+12)<2;});
                    if(fits(a.v[i])&&alone)n.pitch-=12;else if(voices>1){gone[a.v[i]]=1;--voices;}else n.length=std::min(n.length,.2);any=true;}
            for(size_t j:a.v)c.notes[j].velocity=std::max(1,(int)std::lround(.88*c.notes[j].velocity));}
        if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(3,(int)ci));}
}
// AN ACCENT IS A DISTANCE: bending the loud notes under the ceiling kept them apart from one another and brought them nearer to the soft ones. On the finished
// verses and drops of the keys, the bass and the guitar the strong strokes stay where they are and the others step back from them, each stroke
// with its whole chord: the accents the groove meant are heard again without asking for more level. Muted strings and ghosts stay as written.
static void accentsStandOut(Project& p,int ti,Clip& c,double at){
    const int si=p.sectionAtBeat(at+.01);if(si<0||isElectronicGenre(p.settings.genre)||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))return;
    const auto line=compStrokes(c,at);std::vector<int> peaks;const auto peak=[&](const CompStroke& a){int v=0;for(size_t j:a.v)v=std::max(v,c.notes[j].velocity);return v;};
    for(const auto& a:line)if(peak(a)>=60)peaks.push_back(peak(a));if(peaks.size()<8)return;std::stable_sort(peaks.begin(),peaks.end());const int strong=peaks[peaks.size()*4/5];
    for(const auto& a:line){const int v=peak(a);if(v<60||v>=strong)continue;const int back=std::min((int)std::lround((ti==1?.25:.35)*(strong-v)),std::max(0,v-52));for(size_t j:a.v)c.notes[j].velocity=std::max(1,c.notes[j].velocity-back);}
}
// The passes above that read another part run on the finished band, after the bass has locked to the kick and the section lines are played:
// the guitar hears the bass and the lead, the keys hear all three. A take given back as it was has already listened.
static void humanHand(Project& p,const std::function<bool(int,int)>& fresh,std::initializer_list<int> hands);   // (below)
// THE RIGHT HAND SWINGS: which way a chord was brushed had nothing to do with where it fell, and one downbeat in three came upwards. A player's hand is a
// pendulum: down on the beat, up on the way back. Where the part runs in sixteenths the pendulum does too; elsewhere it moves by eighths. A chord held a
// beat or more is brushed downwards wherever it falls. On the way up a light stroke touches only the upper strings. The strokes of a
// machine stay together, and a direction chosen by hand is obeyed.
static void strumHand(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,3)||isElectronicGenre(p.settings.genre)||p.tracks[3].engine.strumDirection!=0)return;auto& t=p.tracks[3];const auto g=(Genre)normaliseGenre(p.settings.genre);const bool stream=g==Genre::discoHouse||g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::ukGarage;const auto theme=handOver(p);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(3,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0||std::any_of(c.notes.begin(),c.notes.end(),[](const Note& n){return n.articulationKey;}))continue;
        const double at=p.clipStart(3,(int)ci),len=p.clipLength(3,(int)ci);std::vector<char> gone(c.notes.size(),0);int loudest=0,count=0;const auto line=compStrokes(c,at);for(const auto& a:line)if(a.v.size()>1)for(size_t j:a.v)if(c.notes[j].velocity>40){loudest+=c.notes[j].velocity;++count;}const double usual=count?(double)loudest/count:0;
        std::map<int,double> before;   // (where each string sounded last)
        for(size_t li=0;li<line.size();++li){const auto& a=line[li];const auto passed=[&]{for(size_t j:a.v)before[c.notes[j].pitch]=c.notes[j].start;};if(a.v.size()<2){passed();continue;}const long k=((a.k%4)+4)%4;double held=0,first=len,last=0;int loud=0;for(size_t j:a.v){held=std::max(held,c.notes[j].length);first=std::min(first,c.notes[j].start);last=std::max(last,c.notes[j].start);loud=std::max(loud,c.notes[j].velocity);}
            const bool down=held>=1.||(stream?k%2==0:k==0);auto v=a.v;std::stable_sort(v.begin(),v.end(),[&](size_t x,size_t y){return down?c.notes[x].pitch<c.notes[y].pitch:c.notes[x].pitch>c.notes[y].pitch;});
            const double wide=std::max(last-first,.01*(double)(v.size()-1));   // (never all the strings in the same instant)
            // (a string struck twice in the same gesture, or again just before or after, is a fill, not a strum: it stays as it was played)
            bool plain=true;std::set<int> strings;for(size_t i=0;i<v.size();++i){const int q=c.notes[v[i]].pitch;const double to=first+wide*(double)i/(double)(v.size()-1);plain=plain&&strings.insert(q).second&&!(before.count(q)&&to-before[q]<.13);
                if(li+1<line.size())for(size_t j:line[li+1].v)plain=plain&&!(c.notes[j].pitch==q&&c.notes[j].start-to<.13);}
            if(!plain){passed();continue;}
            for(size_t i=0;i<v.size();++i){auto& n=c.notes[v[i]];const double end=n.start+n.length;n.start=first+wide*(double)i/(double)(v.size()-1);n.length=std::max(1./16.,end-n.start);}
            passed();
            const bool said=theme.track==3&&(int)ci==theme.section&&first>=16.-.09&&first<20.-.09;if(!down&&stream&&k%2!=0&&!said&&v.size()>3&&loud<usual)for(size_t i=3;i<v.size();++i)gone[v[i]]=1;}
        std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,len);}
}
// THE BAND LETS GO TOGETHER: where the keys push the next chord over the bar line the pad and the guitar still held the old one, and for that half beat two chords rang a
// semitone apart. The held chord is released as the push is struck. Where the push rubs the tune, the keys leave out the voice that rubs: the melody stays as it is.
static void pushLeavesTune(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,0)||isElectronicGenre(p.settings.genre)||leadTrack>=(int)p.tracks.size()||p.tracks[(size_t)leadTrack].mute)return;auto& t=p.tracks[0];const auto lead=soundingNotes(p,leadTrack);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(0,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(0,(int)ci);std::vector<char> gone(c.notes.size(),0);bool any=false;
        for(const auto& a:compStrokes(c,at)){size_t voices=a.v.size();for(size_t j:a.v){if(voices<=2)break;const auto& n=c.notes[j];const double from=at+n.start,to=from+n.length;const int si=p.sectionAtBeat(from+.01);if(si<0||n.articulationKey)continue;const auto now=chordAtBeat(activeHarmony(p,si),from+.02);
                bool chord=false;for(int iv:{0,now.third,now.fifth,now.seventh,now.ninth,now.sixth,now.eleventh,now.thirteenth})chord=chord||(iv>=0&&((n.pitch-now.rootPc-iv)%12+12)%12==0);if(chord)continue;
                bool rubs=false;eachSounding(lead,from,to,[&](const SoundingNote& o){const int d=std::abs(o.pitch-n.pitch);rubs=rubs||((d==1||d==13)&&std::min(to,o.to)-std::max(from,o.from)>=.2);});
                if(rubs){gone[j]=1;--voices;any=true;}}}
        if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);}
}
static void heldLetsGo(Project& p,int ti,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,ti)||isElectronicGenre(p.settings.genre)||p.tracks[0].mute)return;auto& t=p.tracks[(size_t)ti];const auto keys=soundingNotes(p,0);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double at=p.clipStart(ti,(int)ci);std::vector<double> cuts;
        // struck in the same instant as the push, the held part says the pushed chord too: the voice a semitone away takes the keys' note
        for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(n.articulationKey)continue;const double from=at+n.start,to=from+n.length;const int si=p.sectionAtBeat(from+.01);if(si<0)continue;const auto h=activeHarmony(p,si);const auto now=chordAtBeat(h,from+.02),next=chordAtBeat(h,from+.6);
            if(now.rootPc==next.rootPc&&now.third==next.third&&now.fifth==next.fifth&&now.seventh==next.seventh)continue;int move=0;const auto tone=[&](int q){for(int iv:{0,next.third,next.fifth,next.seventh,next.ninth,next.sixth})if(iv>=0&&((q-next.rootPc-iv)%12+12)%12==0)return true;return false;};if(tone(n.pitch))continue;
            eachSounding(keys,from-.13,to,[&](const SoundingNote& k){const int d=k.pitch-n.pitch;if(!move&&std::abs(k.from-from)<.13&&(std::abs(d)==1||std::abs(d)==13)&&std::min(to,k.to)-from>=.2&&tone(k.pitch))move=d>0?1:-1;});
            if(move&&std::none_of(c.notes.begin(),c.notes.end(),[&](const Note& o){return o.pitch==n.pitch+move&&o.start<n.start+n.length&&o.start+o.length>n.start;}))n.pitch+=move;}
        for(const auto& n:c.notes){const double from=at+n.start,to=from+n.length;if(n.articulationKey)continue;eachSounding(keys,from,to,[&](const SoundingNote& k){const int d=std::abs(k.pitch-n.pitch);if((d==1||d==13)&&k.from>from+.2&&to-k.from>=.2&&to-k.from<=.8&&std::min(to,k.to)-k.from>=.2)cuts.push_back(k.from-at);});}
        for(double cut:cuts)for(auto& n:c.notes)if(!n.articulationKey&&n.start<cut-.2&&n.start+n.length>cut&&n.start+n.length<=cut+.8)n.length=cut-n.start;}
}
// OPEN BELOW, CLOSE ABOVE: a third held under E3 is a growl and not a chord. The held chords of the pad and of the guitar open there: one of the two voices goes up an octave
// (root, fifth and tenth), the one that leaves the top line nearest to where it was. It reads the chord
// alone and comes before the others listen: the piano must hear the pad as it will sound.
static void openBelow(Project& p,int ti,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,ti))return;auto& t=p.tracks[(size_t)ti];
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);bool any=false;int before=-1;
        for(size_t i=0;i<c.notes.size();){size_t end=i;std::vector<size_t> hand;while(end<c.notes.size()&&c.notes[end].start-c.notes[i].start<.12){if(!c.notes[end].articulationKey)hand.push_back(end);++end;}i=end;if(hand.empty())continue;
            const auto top=[&]{int q=0;for(size_t k:hand)q=std::max(q,c.notes[k].pitch);return q;};
            const auto free=[&](size_t k){const auto& n=c.notes[k];const int x=n.pitch+12;for(size_t j=0;j<c.notes.size();++j){const auto& o=c.notes[j];if(j!=k&&!o.articulationKey&&std::abs(o.pitch-x)<=1&&o.start<n.start+n.length&&o.start+o.length>n.start)return false;}return true;};
            for(int pass=0;pass<3;++pass){std::sort(hand.begin(),hand.end(),[&](size_t a,size_t b){return c.notes[a].pitch<c.notes[b].pitch;});bool moved=false;
                for(size_t k=1;k<hand.size()&&!moved;++k){auto& low=c.notes[hand[k-1]];auto& up=c.notes[hand[k]];const int d=up.pitch-low.pitch;if(low.pitch>=52||d<1||d>4||std::min(low.length,up.length)<.5)continue;
                    const int now=top(),aim=before<0?now:before;const auto far=[&](const Note& n){return std::abs(std::max(now,n.pitch+12)-aim);};const bool a=free(hand[k-1]),b=free(hand[k]);if(!a&&!b)continue;
                    (a&&(!b||far(low)<far(up))?low:up).pitch+=12;moved=any=true;}
                if(!moved)break;}
            before=top();}
        if(any)std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);}
}
static void bandListens(Project& p,Scope scope,int track,int section,int lastClip,const std::set<std::pair<int,int>>& kept){
    std::set<std::pair<int,int>> mine;for(int ti:{0,3})if(ti<(int)p.tracks.size())for(int ci=0;ci<(int)p.tracks[(size_t)ti].clips.size();++ci)if(editableTake(p,scope,track,section,ti,ci,lastClip)&&!kept.count({ti,ci}))mine.insert({ti,ci});
    const auto own=[&](int ti,int ci){return mine.count({ti,ci})>0;};
    openBelow(p,2,[&](int ti,int ci){return editableTake(p,scope,track,section,ti,ci,lastClip)&&!kept.count({ti,ci});});openBelow(p,3,own);
    machineLoop(p,scope,track,section,lastClip,1);bassUnderRiff(p,scope,track,section,lastClip);lastDropGrows(p,scope,track,section,lastClip,1);landBass(p,scope,track,section,lastClip);lastDropGrows(p,scope,track,section,lastClip,4+(int)fgd::Lane::ride);
    // where the guitar has the tune the band listens to it: the bar is given back as the guitar said it, after the passes that fit its chords to the others
    const auto theme=handOver(p);const bool tune=theme.track==3&&theme.section>=0&&own(3,theme.section);const auto ofTheme=[](const Note& n){return n.start>=16.-.09&&n.start<19.5-.09;};
    std::vector<Note> said;if(tune)for(const auto& n:p.tracks[3].clips[(size_t)theme.section].notes)if(ofTheme(n))said.push_back(n);
    guitarStream(p,own);guitarClave(p,own);guitarUnderBass(p,own);pianoAnswer(p,own);melodyShelf(p,own);guitarGrip(p,own);innerSuspensions(p,own);keysYield(p,own);topSings(p,own);pushLeavesTune(p,own);
    machineLoop(p,scope,track,section,lastClip,4+(int)fgd::Lane::shaker);handsUnderBass(p,scope,track,section,lastClip);guitarUnderReply(p,own);
    if(!said.empty()){auto& c=p.tracks[3].clips[(size_t)theme.section];if(!c.locked&&c.loopLength<=0&&c.audioOffset<0){c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),ofTheme),c.notes.end());c.notes.insert(c.notes.end(),said.begin(),said.end());tidyNotes(c,p.clipLength(3,theme.section));}}
    if(writtenByBand(p,1))for(int ci=0;ci<(int)p.tracks[1].clips.size();++ci)if(editableTake(p,scope,track,section,1,ci,lastClip)&&!kept.count({1,ci}))mine.insert({1,ci});
    for(const auto& [ti,ci]:mine)if(writtenByBand(p,ti)){auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];if(!c.locked&&c.loopLength<=0&&c.audioOffset<0)accentsStandOut(p,ti,c,p.clipStart(ti,ci));}
    humanHand(p,own,{1});   // (the bass is finished here: the others have already played)
    strumHand(p,own);
    for(int ci=0;ci<(int)p.tracks[2].clips.size();++ci)if(writtenByBand(p,2)&&editableTake(p,scope,track,section,2,ci,lastClip)&&!kept.count({2,ci}))mine.insert({2,ci});
    heldLetsGo(p,2,own);heldLetsGo(p,3,own);
    for(const auto& [ti,ci]:mine){auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];if(c.bandResult)c.bandResult=engineOutput(c.notes);}
}
// THE CALL COMES HOME WHOLE: the passes that thin, breathe and fit the melody read each drop on its own, and in one song out of six the last
// drop opened on a hook with a note less or another note. On the finished lead: over the same chords, the last drop's first bar is the
// first drop's, note for note (its own loudness stays). A first bar of one or two notes is an entrance, not a call: nothing is copied.
static void callReturn(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||p.settings.vocalsPresent)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.mute||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;
    int first=-1,last=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){if(first<0)first=k;last=k;}
    if(first<0||last==first||last>=(int)t.clips.size()||!fresh(leadTrack,last))return;auto& c=t.clips[(size_t)last];const auto& model=t.clips[(size_t)first];
    const auto plain=[](const Clip& x){return x.loopLength<=0&&x.audioOffset<0&&x.span<=0&&x.notes.size()>=4;};if(c.locked||!plain(c)||!plain(model))return;
    const auto one=activeHarmony(p,first),two=activeHarmony(p,last);
    for(int q=0;q<16;++q){const auto x=chordAtBeat(one,p.sectionStart(first)+q/4.+.01),y=chordAtBeat(two,p.sectionStart(last)+q/4.+.01);if(x.rootPc!=y.rootPc||x.third!=y.third||x.fifth!=y.fifth||x.seventh!=y.seventh)return;}
    const auto inCall=[](const Note& n){return gridStep(n.start)<16;};std::vector<Note> call;std::vector<int> loud;
    for(const auto& n:model.notes){if(n.articulationKey)return;if(inCall(n))call.push_back(n);}for(const auto& n:c.notes){if(n.articulationKey)return;if(inCall(n))loud.push_back(n.velocity);}
    if(call.size()<3||loud.empty())return;std::stable_sort(call.begin(),call.end(),byStartPitch);std::nth_element(loud.begin(),loud.begin()+(long)loud.size()/2,loud.end());
    int sum=0;for(const auto& n:call)sum+=n.velocity;const int shift=loud[loud.size()/2]-sum/(int)call.size();
    // (the bar joins what sounds around it: the register was fitted before, and a bar brought back at its first height could land two octaves from its own
    // answer. The whole call takes the octave that meets both sides; where none does, the last drop keeps the bar it had)
    {const Note *in=nullptr,*out=nullptr;double was=0;if(last>0&&last-1<(int)t.clips.size())for(const auto& n:t.clips[(size_t)last-1].notes)if(!n.articulationKey&&(!in||n.start>in->start)){in=&n;was=n.start+p.clipStart(leadTrack,last-1)-p.clipStart(leadTrack,last);}
     for(const auto& n:c.notes)if(!inCall(n)&&(!out||n.start<out->start))out=&n;
     const SoundingParts pad{soundingNotes(p,2)};const double at=p.clipStart(leadTrack,last);int best=0,to=1000;
     for(int o:{0,12,-12}){bool fits=!(in&&call.front().start-was<=2.05&&std::abs(call.front().pitch+o-in->pitch)>12)&&!(out&&out->start-call.back().start<=2.05&&std::abs(out->pitch-call.back().pitch-o)>12);
         if(o)for(const auto& n:call)fits=fits&&n.pitch+o>=(isElectronicGenre(p.settings.genre)?52:60)&&n.pitch+o<=std::min(96,t.engine.rangeHigh)&&!rubsAgainst(pad,n.pitch+o,at+n.start,at+n.start+n.length);
         if(fits&&std::abs(o)<to){best=o;to=std::abs(o);}}
     if(to==1000)return;for(auto& n:call)n.pitch+=best;}
    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),inCall),c.notes.end());double next=p.clipLength(leadTrack,last);for(const auto& n:c.notes)next=std::min(next,n.start);
    for(auto& n:call){if(n.start+n.length>next)n.length=std::max(1./16.,next-n.start);n.velocity=std::clamp(n.velocity+shift,1,127);c.notes.push_back(n);}
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
}
// THE LAST DROP CLIMBS (Soulful, Chill): without a floor to lift, its second arc was the first one again, at the same height. Its third quarter says the
// tune from a third above, each note on its chord or on the scale between, and the end comes down to where it began. Only where the line
// did not climb by itself; the singer's songs leave that place to the voice.
static void lastDropClimbs(Project& p,const std::function<bool(int,int)>& fresh){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if((g!=Genre::soulful&&g!=Genre::chill)||p.settings.vocalsPresent||!writtenByBand(p,leadTrack))return;
    int first=-1,last=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){if(first<0)first=k;last=k;}
    auto& t=p.tracks[(size_t)leadTrack];if(first<0||last==first||last>=(int)t.clips.size()||p.sections[(size_t)last].bars<16||!fresh(leadTrack,last))return;auto& c=t.clips[(size_t)last];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0)return;
    const int bars=p.sections[(size_t)last].bars;const double at=p.sectionStart(last);
    // WHERE it climbs is the song's own: always at the half, it was foreseen by the second song. At the half; a phrase later, near the end; or the call stays
    // at home and only the answers rise, once or twice. Whole phrases of four bars, the last bars always at home.
    const unsigned way=mix(identity(p).seed^0x4cf5ad43U)%4;const int half=bars/8*4,block=std::max(4,bars/16*4);const int begin=way==1?std::max(half,bars-block-(bars>=24?4:2)):half;const bool answers=way>=2;
    const double from=(answers?(way==2?4:half):begin)*4.-.13,to=(answers?(way==2?half+4:bars):std::min(bars-(way==1&&bars<24?2:0),begin+block))*4.-.13;
    const auto within=[&](double b){return b>=from&&b<to&&(!answers||((int)std::floor((b+.13)/4)%4)>=2);};
    double low=0,high=0;int n1=0,n2=0;for(const auto& n:c.notes){if(n.articulationKey)return;if(n.start<16){low+=n.pitch;++n1;}else if(within(n.start)){high+=n.pitch;++n2;}}if(n1<3||n2<3||high/n2-low/n1>=2)return;
    const auto h=activeHarmony(p,last);const auto& steps=sgk::scaleIntervals(h.scale);const auto inKey=[&](int q){return std::find(steps.begin(),steps.end(),((q-h.key)%12+12)%12)!=steps.end();};const SoundingParts pad{soundingNotes(p,2)};
    std::vector<std::pair<size_t,int>> moved;
    for(size_t i=0;i<c.notes.size();++i){const auto& n=c.notes[i];if(!within(n.start))continue;const auto ch=chordAtBeat(h,at+n.start+.01);const auto tone=[&](int q){const int r=((q-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12);};
        int best=-1;for(int d:{4,3,5,2})if(best<0&&n.pitch+d<=88&&(tone(n.pitch)||n.length>=.75?tone(n.pitch+d):inKey(n.pitch+d))&&!rubsAgainst(pad,n.pitch+d,at+n.start,at+n.start+n.length))best=n.pitch+d;
        if(best<0)return;moved.push_back({i,best});}
    for(const auto& [i,q]:moved)c.notes[i].pitch=q;
}
// AROUND A RIFF THAT STAYS (Techno, Electro; the last drop and the last verse): a machine riff is right to come back as it was, but its stab came back with it, stroke for stroke, and the last drop told nothing
// new. The first eight bars are as they were; then, phrase by phrase, the stab answers itself in the gaps, softer, and its chord turns upwards.
static void aroundTheRiff(Project& p,const std::function<bool(int,int)>& fresh){
    if(!isElectronicGenre(p.settings.genre))return;for(const auto kind:{Section::drop,Section::main}){int first=-1,last=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==kind){if(first<0)first=i;last=i;}
    if(first<0||last==first||p.sections[(size_t)last].bars<(kind==Section::main?8:16))continue;const int bars=p.sections[(size_t)last].bars;const auto dice=mix(identity(p).seed^0x1b56c4e9U);const auto h=activeHarmony(p,last);const double at=p.sectionStart(last);
    for(int ti:{0,3}){if(!writtenByBand(p,ti))continue;auto& t=p.tracks[(size_t)ti];if(last>=(int)t.clips.size()||!fresh(ti,last))continue;auto& c=t.clips[(size_t)last];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0)continue;
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);const auto line=compStrokes(c,at);if(line.size()<4||std::any_of(c.notes.begin(),c.notes.end(),[](const Note& n){return n.articulationKey;}))continue;
        const long origin=std::lround(at*4);std::set<long> lead;if((int)p.tracks.size()>leadTrack&&last<(int)p.tracks[(size_t)leadTrack].clips.size())for(const auto& n:p.tracks[(size_t)leadTrack].clips[(size_t)last].notes)lead.insert(gridStep(n.start));
        std::vector<Note> add;
        for(size_t i=0;i<line.size();++i){const auto& a=line[i];const long k=a.k-origin;const int bar=(int)(k/16),phrase=bars<16?bar/4:bar/8;if(k<0||phrase==0||bar>=bars-1)continue;
            // (the second phrase takes one way, the third the other, the fourth both: which comes first is the song's own)
            const bool answers=phrase==3||(phrase==1)==((dice&1)!=0),rises=phrase==3||(phrase==1)==((dice&1)==0);
            if(rises&&a.v.size()>1){auto v=a.v;std::stable_sort(v.begin(),v.end(),[&](size_t x,size_t y){return c.notes[x].pitch<c.notes[y].pitch;});const int top=c.notes[v.back()].pitch;
                for(size_t low:v){auto& n=c.notes[low];const int up=n.pitch+12;if(up<=top||up>84||std::any_of(v.begin(),v.end(),[&](size_t o){return o!=low&&std::abs(c.notes[o].pitch-up)<2;})||bandRubs(p,ti,at+n.start,at+n.start+n.length,up))continue;n.pitch=up;break;}}
            if(answers&&(ti==3||bar%2==1)){const double next=i+1<line.size()?line[i+1].start:bars*4.;
                for(int away:{3,6,5})if(const long to=k+away;to/16<bars-1&&next>a.start+away*.25+.3&&!lead.count(to)){const auto now=chordAtBeat(h,at+a.start+.01),then=chordAtBeat(h,at+to/4.+.01);if(now.rootPc!=then.rootPc||now.third!=then.third)break;
                    for(size_t j:a.v){auto n=c.notes[j];n.start+=away*.25;n.length=std::min(n.length,.3);n.velocity=std::max(1,(int)std::lround(n.velocity*.66));if(!bandRubs(p,ti,at+n.start,at+n.start+n.length,n.pitch))add.push_back(n);}break;}}}
        c.notes.insert(c.notes.end(),add.begin(),add.end());tidyNotes(c,p.clipLength(ti,last));}}
}
// BEHIND THE BEAT (Neo Soul): at a like tempo its melody was laid on the grid as a Gospel one is. The singer of this music leans back, the hands a little
// less, and the bass and the drums hold the time they lean on.
static void leanBack(Project& p,const std::function<bool(int,int)>& fresh){
    if((Genre)normaliseGenre(p.settings.genre)!=Genre::neoSoul)return;
    for(int ti:{0,3,(int)leadTrack}){if(!writtenByBand(p,ti))continue;auto& t=p.tracks[(size_t)ti];const double lag=ti==leadTrack?.045:.02;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0)continue;const double len=p.clipLength(ti,(int)ci);const int si=p.sectionAtBeat(p.clipStart(ti,(int)ci)+.01);if(si<0||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))continue;
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);const auto written=c.notes;
            for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(n.articulationKey)continue;double late=lag;
                // (a run keeps its speed, and the end of a phrase comes back to the beat: it hands the time on)
                if(ti==leadTrack){const auto& me=written[i];const bool run=(i>0&&me.start-written[i-1].start<.3)||(i+1<written.size()&&written[i+1].start-me.start<.3);
                    const bool closes=i>0&&(i+1==written.size()||written[i+1].start-(me.start+me.length)>=.75);late*=closes?.45:run?.6:1.;}
                const double room=(gridStep(n.start)+.42)/4.-n.start,by=std::min(std::clamp(room,0.,late),n.length-1./16.);if(by<=0)continue;n.start+=by;n.length-=by;}   // (it ends where it ended: never into the next note or the singer's entry)
            tidyNotes(c,len);}}
}
// A HAND, NOT A GRID: the keys struck every chord within two milliseconds of the same place, and that place was the same in every song. A player has habits:
// the same stroke of the figure always falls a little early or a little late, the line moves forward inside the phrase and settles where it closes. Who
// plays is the song's own: one pushes, one sits on the beat, one lies back, one is loose and one is tight. A chord moves whole and ends where it ended;
// some spread it, some strike it at once. The bass keeps the kick's place and is free only off the beat. HUMANIZE measures all of it: at zero nobody
// leaves the grid. Techno and Electro are machines; Neo Soul leans back by itself, and its players have only their habits.
struct Player{double lay,habit,arc,spread;};
static Player playerOf(const Project& p,int ti){
    static constexpr Player pool[]{{-.010,.016,.010,1.},{.000,.012,.014,.5},{.013,.017,.012,1.7},{.004,.024,.018,1.4},{.000,.009,.006,.2},{.018,.013,.016,1.3}};
    const auto seed=identity(p).seed;auto who=pool[mix(seed^0x2e1b2138U)%6];const auto own=pool[mix(seed^0x4d2c6dfcU^(std::uint32_t)ti*0x9e3779b1U)%6];
    // (a band shares its time; how loose each one is, is their own)
    who.habit=own.habit;who.spread=own.spread;if((Genre)normaliseGenre(p.settings.genre)==Genre::neoSoul)who.lay=0;if(ti==3)who.lay*=.7;return who;
}
static void humanHand(Project& p,const std::function<bool(int,int)>& fresh,std::initializer_list<int> hands){
    if(isElectronicGenre(p.settings.genre))return;const auto seed=identity(p).seed;
    for(int ti:hands){if(!writtenByBand(p,ti))continue;auto& t=p.tracks[(size_t)ti];const auto who=playerOf(p,ti);
        const auto deviation=[&](unsigned salt,long k){return (int)(mix(seed^salt^(std::uint32_t)ti*0x85ebca6bU^(std::uint32_t)k*0x9e3779b1U)%2001)/1000.-1.;};
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!fresh(ti,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<2)continue;
            const double amount=std::min(2.,takeFeel(t.engine.humanize,c.feel[2],p.settings.humanize)*5.);if(amount<=0)continue;const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);double last=-1;
            for(const auto& a:compStrokes(c,at)){const int si=p.sectionAtBeat(at+a.start+1./32.);if(si<0)continue;const long k=a.k-std::lround(p.sectionStart(si)*4),step=((k%32)+32)%32;const double x=(double)(((k%64)+64)%64)/64.;
                double by=(step%16==0?.4:step%4==0?.7:1.)*who.habit*deviation(0x5cb0a9dcU,step)+.25*who.habit*deviation(0x76f988daU,k);
                if(ti==1){if(step%4==0||step%4==3){last=a.start;continue;}by*=.5;}   // (on the beat, and on the 16th that falls into it, the bass is with the kick)
                else by+=who.lay+who.arc*(x<.6?-x:x>.85?(x-.85)*4.:-.6+(x-.6)*2.4);
                by=std::clamp(by*amount,step%16==0?0.:-.03,.045);   // (nobody is early on the first beat of a bar: the change arrives there for all)
                const bool block=ti==0&&a.v.size()>=3;double shortest=len,first=len;for(size_t j:a.v){shortest=std::min(shortest,c.notes[j].length);first=std::min(first,c.notes[j].start);}
                by=std::max(by,std::max(0.,last+.05)-first);by=std::min(by,std::max(0.,shortest-.09));
                for(size_t j:a.v){auto& n=c.notes[j];const double end=n.start+n.length,roll=n.start-first,wide=block&&shortest>=.4?std::min(.06,roll*(1+(who.spread-1)*std::min(1.,amount))):roll;n.start=first+by+wide;n.length=std::max(1./16.,end-n.start);last=std::max(last,n.start);}}
            // (a stroke that comes early is not struck over the one still held)
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
            for(size_t i=0;i<c.notes.size();++i)for(size_t k=i+1;k<c.notes.size()&&c.notes[k].start<c.notes[i].start+c.notes[i].length;++k)if(ti==1||c.notes[k].pitch==c.notes[i].pitch){if(c.notes[k].start-c.notes[i].start>=1./16.)c.notes[i].length=c.notes[k].start-c.notes[i].start;break;}
            tidyNotes(c,len);}}
}
// NEVER WIDER THAN AN OCTAVE: the passes that move a phrase, its answer or its last note each keep their own register, and where two of them met the
// line jumped a tenth, a twelfth, once two octaves. The register is a decision of the phrase, not of the note: on the finished lead the few notes
// that lead into the leap, or out of it, take the next octave together, so the figure keeps its shape. Inside the clip's own range, never
// against the pad; a leap after a silence is another entry and stays. The pickup that leads into a section listens to the note it leads to.
static void leadWithinOctave(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,leadTrack))return;auto& t=p.tracks[(size_t)leadTrack];const SoundingParts pad{soundingNotes(p,2)};const int floor=isElectronicGenre(p.settings.genre)?52:60;
    for(size_t ci=t.clips.size();ci-->0;){auto& c=t.clips[ci];if(!fresh(leadTrack,(int)ci)||c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.empty())continue;const double at=p.clipStart(leadTrack,(int)ci);
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::vector<size_t> line;int top=0;for(size_t i=0;i<c.notes.size();++i)if(!c.notes[i].articulationKey){line.push_back(i);top=std::max(top,c.notes[i].pitch);}
        const auto near=[&](size_t i){const double d=c.notes[line[i]].start-c.notes[line[i-1]].start;return d>=.09&&d<=2.05;};
        if(line.empty())continue;int next=-1;if(ci+1<t.clips.size()){const Note* first=nullptr;for(const auto& n:t.clips[ci+1].notes)if(!n.articulationKey&&(!first||n.start<first->start))first=&n;if(first&&p.clipStart(leadTrack,(int)ci+1)+first->start-at-c.notes[line.back()].start<=2.05)next=first->pitch;}
        const auto lands=[&](int q){return next<0||std::abs(q-next)<=12;};bool leaps=!lands(c.notes[line.back()].pitch);for(size_t i=1;i<line.size();++i)leaps=leaps||(near(i)&&std::abs(c.notes[line[i]].pitch-c.notes[line[i-1]].pitch)>12);if(!leaps)continue;
        constexpr int shifts[]{0,-12,12,-24,24},never=1<<24;std::vector<std::array<int,5>> cost(line.size()),from(line.size());
        for(size_t i=0;i<line.size();++i){const auto& n=c.notes[line[i]];for(int s=0;s<5;++s){const int q=n.pitch+shifts[s];int best=0;from[i][(size_t)s]=0;
                if(i){best=never;const int was=c.notes[line[i-1]].pitch;for(int r=0;r<5;++r){int x=cost[i-1][(size_t)r];if(near(i)){const int gap=std::abs(q-was-shifts[r]);x+=(gap>12?60:0)+(r!=s?6+gap/3:0);}if(x<best){best=x;from[i][(size_t)s]=r;}}}
                if(s&&((q<floor&&q<n.pitch)||q>top||rubsAgainst(pad,q,at+n.start,at+n.start+n.length)))best=never;
                cost[i][(size_t)s]=std::min(never,best+(s>2?9:s?2:0));}}
        for(int r=0;r<5;++r)if(!lands(c.notes[line.back()].pitch+shifts[r]))cost.back()[(size_t)r]+=60;
        int s=0;for(int r=1;r<5;++r)if(cost.back()[(size_t)r]<cost.back()[(size_t)s])s=r;
        for(size_t i=line.size();i-->0;){const int to=shifts[s];s=from[i][(size_t)s];c.notes[line[i]].pitch+=to;}}
}
// THE THIRD TIME IT MOVES ON: two notes that swing to and fro for a whole phrase, or one struck four times running, accompany a tune and are not one. Written as a melody the
// hook could still be flattened into them by the chords and the register it is fitted to. On the finished drops the figure is said twice and then goes a step further, the way it
// was going: a tone of the chord where the note is long or on the beat, of the scale elsewhere. The choice reads the figure and the chords it meets at
// every return, and nothing else: of the steps that agree with the chord sounding now it takes the one that agrees with most of the others, so the hook comes back with the same step. Techno keeps its two notes: there the riff is the trance.
static void tuneMovesOn(Project& p,const std::function<bool(int,int)>& fresh){
    if(!writtenByBand(p,leadTrack)||p.settings.genre==technoGenre)return;auto& t=p.tracks[(size_t)leadTrack];const int floor=isElectronicGenre(p.settings.genre)?52:60;
    for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){auto& c=t.clips[(size_t)si];if(p.sections[(size_t)si].type!=Section::drop||!fresh(leadTrack,si)||c.locked||c.loopLength>0||c.audioOffset>=0||c.span>0||c.notes.size()<5)continue;const double at=p.clipStart(leadTrack,si);if(std::abs(at-p.sectionStart(si))>.001)continue;
        std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);std::vector<size_t> line;for(size_t i=0;i<c.notes.size();++i)if(!c.notes[i].articulationKey&&c.notes[i].velocity>40)line.push_back(i);
        const auto h=activeHarmony(p,si);const auto& scale=sgk::scaleIntervals(h.scale);const auto q=[&](size_t i){return c.notes[line[i]].pitch;};
        for(size_t i=3;i<line.size();++i){auto& n=c.notes[line[i]];bool near=true;const bool same=q(i)==q(i-1)&&q(i)==q(i-2)&&q(i)==q(i-3),swing=i>=4&&q(i)!=q(i-1)&&q(i)==q(i-2)&&q(i-1)==q(i-3)&&q(i)==q(i-4);if(!same&&!swing)continue;
            const auto unit=[&](size_t k){return (long)std::floor((c.notes[line[k]].start+.1)/8.);};near=unit(i-(swing?4:3))==unit(i);   // (within the two bars of a statement: a pickup before it must not change its head)
            for(size_t k=i-(swing?4:3);k<i;++k)near=near&&c.notes[line[k+1]].start-c.notes[line[k]].start<=2.05;if(!near)continue;
            const int from=swing?q(i-1):q(i),dir=swing?(q(i-1)>q(i)?1:-1):(i+1<line.size()&&unit(i+1)==unit(i)&&q(i+1)<q(i)?-1:1);const auto now=chordAtBeat(h,at+n.start+.02);const bool weigh=n.length>=.5||std::abs(n.start-std::round(n.start))<.06;
            const auto fits=[&](const sgk::Chord& chord,int x){if(x<floor||x>96||x==q(i)||x==from)return false;
                bool in=false;for(int iv:{0,chord.third,chord.fifth,chord.seventh,chord.ninth,chord.sixth})in=in||(iv>=0&&((x-chord.rootPc-iv)%12+12)%12==0);const int over=((x-chord.rootPc)%12+12)%12;
                return in||((!weigh||(chord.third==4&&(over==2||over==9)))&&std::find(scale.begin(),scale.end(),((x-h.key)%12+12)%12)!=scale.end());};   // (a major chord sings its ninth and its sixth too)
            std::vector<sgk::Chord> met;for(int s=0;s<(int)p.sections.size();++s)if(p.sections[(size_t)s].type==Section::drop){const auto there=activeHarmony(p,s);for(double b=std::fmod(n.start,32.);b<p.sections[(size_t)s].bars*4.;b+=32.)met.push_back(chordAtBeat(there,p.sectionStart(s)+b+.02));}
            int to=-1,most=-1;for(int d:{dir,-dir}){for(int k=1;k<=5;++k)if(const int x=from+d*k;fits(now,x)){const int agree=(int)std::count_if(met.begin(),met.end(),[&](const sgk::Chord& m){return fits(m,x);});if(agree>most){most=agree;to=x;}}if(to>=0)break;}
            if(to>=0)n.pitch=to;}}
}
// A STAB HAS A BODY: in the clipped styles half of the piano's chords and of the guitar's strums lasted some 45 ms, the click of the key and not the
// chord. A struck chord of the keys or the guitar rings for a short 16th at least, never into the next stroke; the scratches stay scratches, and
// Techno and Electro keep their gates.
static void stabBody(Project& p,const std::function<bool(int,int)>& fresh){
    if(isElectronicGenre(p.settings.genre))return;constexpr double body=.19;
    for(int ti:{0,3}){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];if(t.locked||t.freeTimeline||t.instrument=="sample"||(t.engine.pattern>=0&&!t.engine.patternAuto))continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;
            std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);const double len=p.clipLength(ti,(int)ci);
            for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(n.articulationKey||n.velocity<=60||n.length>=body)continue;
                double next=std::min(len,(std::floor(n.start/32.+1e-9)+1.)*32.);   // (nor over the edge of an eight-bar phrase: the mix-out is left clean)
                for(size_t k=i+1;k<c.notes.size();++k)if(c.notes[k].start-n.start>=.11||c.notes[k].pitch==n.pitch){next=std::min(next,c.notes[k].start);break;}   // (a rolled chord is one stroke)
                n.length=std::max(n.length,std::min(body,next-1./32.-n.start));}}}
}
static void tuneMovesOn(Project& p,const std::function<bool(int,int)>& fresh);
static void bandPasses(Project& p,const std::function<bool(int,int)>& freshIn,const std::function<bool(int,int)>& articulate,const std::array<std::vector<std::vector<Note>>,4>* shaped=nullptr,std::set<std::pair<int,int>>* given=nullptr){
    // A change in the singer's rests invalidates the shaped parts together.
    std::uint64_t vocalKey=0;
    if(p.settings.vocalsPresent){
        vocalKey=0x9e3779b97f4a7c15ULL+unsigned(p.settings.vocalPhrase);
        if(p.settings.vocalPhrase==3)
            for(auto bar:p.settings.vocalBars)vocalKey=(vocalKey^std::uint64_t(bar))*1099511628211ULL;
    }
    // The form shapes the parts too (the song plan reads each section's role and what comes next): reordering,
    // adding or resizing sections reshapes, never restores a take shaped for another form.
    std::uint64_t formKey=0xcbf29ce484222325ULL;
    for(const auto& sec:p.sections)formKey=(formKey^(std::uint64_t(sec.type)*131u+std::uint64_t(sec.bars)))*1099511628211ULL;
    // A clip whose engine output is the one already shaped gets its shaped notes back, untouched.
    static constexpr int bandTracks[4]{2,3,leadTrack,0};std::set<std::pair<int,int>> kept;
    for(int k=0;k<4;++k){const int ti=bandTracks[k];if(ti>=(int)p.tracks.size())continue;auto& clips=p.tracks[(size_t)ti].clips;
        for(size_t ci=0;ci<clips.size();++ci){auto& c=clips[ci];if(c.loopLength>0){kept.insert({ti,(int)ci});continue;}   // a loop clip is rebuilt from its source: left as the engine wrote it
            // Lead feel is played after the hook is written. Invalidate the stored
            // performance even when the underlying notes are unchanged.
            // the performance the passes write depends on the effective humanize amount too (livePerformance plays it):
            // changing only HUMANIZE must reshape the take, never hand back the performance of the old amount
            const auto amount=std::uint64_t(std::llround(takeFeel(p.tracks[ti].engine.humanize,c.feel[2],p.settings.humanize)*1000.))*0x9e3779b97f4a7c15ULL;
            const auto feelKey=(ti==leadTrack?(std::uint64_t(p.tracks[ti].engine.humanizeSeed)<<32)^(std::uint64_t(std::llround(p.settings.bpm*100.))*0xc2b2ae3d27d4eb4fULL):0)^amount;   // (the lead's vibrato is written in Hz: another tempo, another bend lane)
            const auto source=(c.takeSource?c.takeSource:engineOutput(c.notes))^vocalKey^identity(p).seed^feelKey^formKey;   // VOCALS PRESENT shapes the take: toggling it reshapes, never restores
            if(shaped&&c.bandSource==source&&ci<(*shaped)[(size_t)k].size()&&engineOutput((*shaped)[(size_t)k][ci])==c.bandResult){c.notes=(*shaped)[(size_t)k][ci];kept.insert({ti,(int)ci});}
            else if(freshIn(ti,(int)ci))c.bandSource=source;}}   // a clip this pass does not rewrite keeps its record
    if(given)*given=kept;
    const auto fresh=[&](int ti,int ci){return !kept.count({ti,ci})&&freshIn(ti,ci);};
    // FGA_PASS_TIMING=1 prints how long each pass takes (stderr), to keep the cost budget honest pass by pass
    static const bool timing=std::getenv("FGA_PASS_TIMING")!=nullptr;auto clock=std::chrono::steady_clock::now();
    const auto tick=[&](const char* pass){if(!timing)return;const auto now=std::chrono::steady_clock::now();std::fprintf(stderr,"pass %-22s %8.3f ms\n",pass,std::chrono::duration<double,std::milli>(now-clock).count());clock=now;};
    sectionTension(p,fresh);
    tick("sectionTension");
    pianoClearsBass(p,fresh);
    tick("pianoClearsBass");
    shapeLeadMelody(p,fresh);
    tick("shapeLeadMelody");
    std::vector<HeadNote> heads;
    leadHook(p,fresh,&heads);
    tick("leadHook");
    leadMotifs(p,fresh);
    tick("leadMotifs");
    bandInterplay(p,fresh);
    tick("bandInterplay");
    repeatVariations(p,fresh);
    tick("repeatVariations");
    singerAnswers(p,fresh);
    singerHook(p,fresh);   // and in the drops the hook itself, in the bars left free
    tick("singerAnswers");
    vocalSpace(p,fresh);
    tick("vocalSpace");
    ensembleVoicing(p,fresh);
    tick("ensembleVoicing");
    leadAnswer(p,fresh);
    tick("leadAnswer");
    leadContour(p,fresh);
    tick("leadContour");
    if(!isElectronicGenre(p.settings.genre))trimHoldovers(p,fresh);
    tick("trimHoldovers");
    bassOnChordTones(p,articulate);
    tick("bassOnChordTones");
    slashBass(p,articulate);
    tick("slashBass");
    finalVoicing(p,fresh);
    tick("finalVoicing");
    ensemblePlan(p,fresh);
    tick("ensemblePlan");
    liftUnderDrop(p,fresh);
    tick("liftUnderDrop");
    keysEcho(p,fresh);
    tick("keysEcho");
    leadContour(p,fresh,true);   /* the later passes moved the line: it sings by step again */
    tick("leadContour");
    leadCounterpoint(p,fresh);
    tick("leadCounterpoint");
    climaxPlan(p,fresh);
    tick("climaxPlan");
    phraseComp(p,fresh);
    tick("phraseComp");
    leadRole(p,fresh);   // the lead's verse role first: the comp then makes room for the line that will sound
    tick("leadRole");
    compSpace(p,fresh);
    tick("compSpace");
    tradeAttacks(p,fresh);
    tick("tradeAttacks");
    bandRoles(p,fresh);   // the guitar leaves the piano's attacks as the piano will play them (after compSpace)
    tick("bandRoles");
    registerArc(p,fresh);   // on the written line, before it is performed: NEW FEEL never moves the climax
    tick("registerArc");
    pianoPlayer(p,fresh);   // the song's pianist: the lead is fitted to it, and the theme passes through its hands later
    tick("pianoPlayer");
    leadClearsPiano(p,fresh);
    tick("leadClearsPiano");
    electronicHook(p,fresh);
    tick("electronicHook");
    leadPhrasing(p,fresh);   // on the written line, before it is performed
    // the note each scoop was written for (its pitch, by the scoop's beat): the bend follows that note's identity below
    std::map<std::pair<size_t,long>,int> scoopPitch;
    if(leadTrack<(int)p.tracks.size()){const auto& t=p.tracks[(size_t)leadTrack];for(size_t ci=0;ci<t.clips.size();++ci){const auto& c=t.clips[ci];const auto& lane=c.expression[2];if(!fresh(leadTrack,(int)ci)||lane.points.empty())continue;
        for(const auto& q:lane.points){if(std::abs(q.value-.40)>1e-9)continue;const Note* best=nullptr;for(const auto& n:c.notes)if(n.length>=.75&&std::abs(n.start-q.beat)<.2&&(!best||std::abs(n.start-q.beat)<std::abs(best->start-q.beat)))best=&n;
            if(best)scoopPitch[{ci,std::lround(q.beat*64)}]=best->pitch;}}}
    tick("leadPhrasing");
    for(int k=0;k<4;++k){const int ti=bandTracks[k];if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& clips=p.tracks[(size_t)ti].clips;
        for(size_t ci=0;ci<clips.size();++ci)if(!clips[ci].locked&&clips[ci].loopLength<=0&&fresh(ti,(int)ci)){
            if(ti==leadTrack)developSustainedLead(clips[ci],p,int(ci));
            const bool hands=isAfroLatinGenre(p.settings.genre);
            if(ti==0 && !hands)connectPianoReply(clips[ci],p,int(ci));
            if(ti==leadTrack && p.tracks[ti].engine.humanizeSeed && p.tracks[ti].engine.pattern<0 && !isElectronicGenre(p.settings.genre))
                applyFeelSeed(clips[ci],p.tracks[ti].engine.humanizeSeed,takeFeel(p.tracks[ti].engine.humanize,clips[ci].feel[2],p.settings.humanize));
            livePerformance(clips[ci],p,ti,p.clipLength(ti,(int)ci),p.clipStart(ti,(int)ci));
            if(ti==0 && hands)connectPianoReply(clips[ci],p,int(ci));
        }}
    tick("performance");
    hookReturn(p,fresh,&heads);
    tick("hookReturn");
    hookAnswer(p,fresh);
    tick("hookAnswer");
    leadColours(p,fresh);
    tick("leadColours");
    // THE ORDER IS A CONTRACT: the last word on the drop's entries and silences belongs to dropDramaturgy, which decided
    // them, after every pass that writes the hook (hookReturn, hookAnswer, leadColours); the last word on the hook's call
    // belongs to headGuard. Only Latin's anticipations come later: in that idiom the push over the beat is the hook's own.
    dropDramaturgy(p,fresh);
    tick("dropDramaturgy");
    leadOverBass(p,fresh);   // before the head guard: a head note keeps its written pitch
    headGuard(p,fresh,heads);
    tick("headGuard");
    leadBreath(p,fresh);   // the phrase's rest, after the head guard so it is not written back
    bandBreath(p,fresh);
    claveLead(p,fresh);   // after the head guard (the clave outranks a written onset), before the pushes over the beat
    tick("claveLead");
    leadLine(p,fresh);   // the line as it will sound: joined by step, its phrases landing on a held note
    tick("leadLine");
    latinAnticipation(p,fresh);
    tick("latinAnticipation");
    bandDeclash(p,fresh);
    tick("bandDeclash");
    verseRoom(p,fresh);
    tick("verseRoom");
    verseRhyme(p,fresh);
    tick("verseRhyme");
    verseBandRoom(p,fresh);
    tick("verseBandRoom");
    phraseTurn(p,fresh);   // after the comp's rhymes and trades, before the theme: the call the piano hands to the guitar has the last word
    tick("phraseTurn");
    bandTheme(p,fresh);
    tick("bandTheme");
    themeChorus(p,fresh);
    themeThread(p,fresh);
    dropReturn(p,fresh);   // the last drop opens on the first one's piano
    tick("themeThread");
    themeRoom(p,fresh);   // the ceiling again, on what the theme and the turn wrote
    tick("themeRoom");
    // after the band exchange, which looks for held chords in the breakdowns
    pianist(p,fresh);
    stabTurn(p,fresh);
    landChord(p,fresh);
    tick("pianist");
    // the verse breathes in two-bar pairs in the arrangement too: the answering bar of the keys, pad and guitar plays a
    // touch softer. Last, on the played velocities: no decision above reads it, so every scope agrees
    for(int ti:{0,2,3}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& clips=p.tracks[(size_t)ti].clips;
        for(size_t ci=0;ci<clips.size();++ci){auto& c=clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;const double at=p.clipStart(ti,(int)ci);
            const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;const double s0=p.sectionStart(si);
            for(auto& n:c.notes)if(((int)std::floor((at+n.start-s0+.125)/4))%2==1)n.velocity=std::max(1,n.velocity-4);}}
    // the character, on the played parts: the accents the bass and the drums already lean on, the same place behind the beat
    for(int ti:{0,2,3,leadTrack}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& clips=p.tracks[(size_t)ti].clips;
        for(size_t ci=0;ci<clips.size();++ci){auto& c=clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;characterTouch(p,ti,c,p.clipStart(ti,(int)ci),p.clipLength(ti,(int)ci));}}
    jackTouch(p,fresh);oneShuffle(p,fresh);leanBack(p,fresh);humanHand(p,fresh,{0,3});stabBody(p,fresh);
    tick("touch");
    tuneMovesOn(p,fresh);
    buildupPreview(p,fresh);   // the final drop's hook quoted in the lift: last, from the drop as it is played
    {std::vector<std::vector<Note>> was;if(leadTrack<(int)p.tracks.size())for(const auto& c:p.tracks[(size_t)leadTrack].clips)was.push_back(c.notes);
     lastDropClimbs(p,fresh);leadWithinOctave(p,fresh);aroundTheRiff(p,fresh);
     // (a note that changed height keeps the scoop written for it)
     for(auto& [where,pitch]:scoopPitch){if(where.first>=was.size())continue;const auto& now=p.tracks[(size_t)leadTrack].clips[where.first].notes;const Note* best=nullptr;const double beat=(double)where.second/64.;
        for(const auto& n:was[where.first])if(n.pitch==pitch&&n.length>=.75&&std::abs(n.start-beat)<.6&&(!best||std::abs(n.start-beat)<std::abs(best->start-beat)))best=&n;
        if(best)for(const auto& n:now)if(std::abs(n.start-best->start)<1e-6){pitch=n.pitch;break;}}}
    callReturn(p,fresh);   // on the finished hook: the last drop opens as the first
    leadLetsAsk(p,fresh);
    // only the takes this generation wrote: another clip of the track, or a locked one, keeps its articulation as it is
    for(size_t ti=0;ti<p.tracks.size();++ti)if(p.tracks[ti].articulation>0&&!p.tracks[ti].locked)for(size_t ci=0;ci<p.tracks[ti].clips.size();++ci)if(p.tracks[ti].clips[ci].loopLength<=0&&articulate((int)ti,(int)ci))applyArticulation(p,(int)ti,(int)ci);
    for(int k=0;k<4;++k){const int ti=bandTracks[k];if(ti>=(int)p.tracks.size())continue;auto& clips=p.tracks[(size_t)ti].clips;
        for(size_t ci=0;ci<clips.size();++ci)if(clips[ci].loopLength<=0&&(kept.count({ti,(int)ci})||freshIn(ti,(int)ci))){
            // recorded as the project stores it: a note normalise would still trim would make the next APPLY reshape the take
            if(!clips[ci].locked&&clips[ci].audioOffset<0&&fresh(ti,(int)ci)){if(ti==0||ti==3)joinFlams(clips[ci]);tidyNotes(clips[ci],p.clipLength(ti,(int)ci));}
            clips[ci].bandResult=engineOutput(clips[ci].notes);}}
    // the stop before a drop holds through the band passes too (a held guitar chord, a longer touch): the band tracks rest in it
    for(int si=0;si+1<(int)p.sections.size();++si){const int gap=p.sections[(size_t)si].dropGap;if(gap<=0)continue;const double finish=p.sectionStart(si+1),from=finish-gap;
        const bool pickup=p.sections[(size_t)si].type==Section::buildup&&p.sections[(size_t)si].bars>=4&&p.sections[(size_t)si+1].type==Section::drop;
        for(int k=0;k<4;++k){const int ti=bandTracks[k];if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked||(pickup&&ti==leadTrack))continue;auto& clips=p.tracks[(size_t)ti].clips;
            for(size_t ci=0;ci<clips.size();++ci){auto& c=clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(ti,(int)ci))continue;const double start=p.clipStart(ti,(int)ci),edge=from-start-1./32.;
                if(start>=finish||start+p.clipLength(ti,(int)ci)<=from)continue;
                c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.start>=edge&&n.start<finish-start-1./32.;}),c.notes.end());
                for(auto& n:c.notes)if(n.start<edge&&n.start+n.length>from-start)n.length=from-start-n.start;
                clips[ci].bandResult=engineOutput(c.notes);}}}
    // THE BEND FOLLOWS THE PLAYED NOTE: leadPhrasing writes the scoop and vibrato on the written onsets; the performance,
    // the recalls and the pushes move those onsets afterwards. Each bend (a scoop, from its 40-cent point to the next
    // scoop) moves with the long note it belongs to, onto where it is played; a bend whose note is gone leaves.
    if(leadTrack<(int)p.tracks.size()&&!p.tracks[(size_t)leadTrack].locked){auto& t=p.tracks[(size_t)leadTrack];
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];auto& lane=c.expression[2];
            if(c.locked||c.loopLength>0||c.audioOffset>=0||!fresh(leadTrack,(int)ci)||lane.locked||lane.points.empty()||!autoBendLane(lane))continue;
            std::vector<VolumePoint> moved;
            for(size_t i=0;i<lane.points.size();){size_t j=i+1;while(j<lane.points.size()&&!(std::abs(lane.points[j].value-.40)<1e-9))++j;
                const double g=lane.points[i].beat;const Note* best=nullptr;
                // by identity: the long note of the same pitch nearest the scoop (within a little over half a beat: a push, a
                // recall or the performance moved it); a scoop written before this pass's record keeps the nearest long note
                const auto id=scoopPitch.find({ci,std::lround(g*64)});
                if(id!=scoopPitch.end()){for(const auto& n:c.notes)if(n.pitch==id->second&&n.length>=.75&&std::abs(n.start-g)<.6&&(!best||std::abs(n.start-g)<std::abs(best->start-g)))best=&n;}
                else for(const auto& n:c.notes)if(n.length>=.75&&std::abs(n.start-g)<.2&&(!best||std::abs(n.start-g)<std::abs(best->start-g)))best=&n;
                if(best){const double d=best->start-g,end=best->start+best->length;
                    // a point past the note's end (a note the phrase's breath shortened) leaves; the last one kept returns to centre
                    const size_t first=moved.size();
                    for(size_t k=i;k<j;++k){auto q=lane.points[k];q.beat+=d;if(k>i&&q.beat>end-1./32.)continue;moved.push_back(q);}
                    if(moved.size()>first)moved.back().value=.5;}
                i=j;}
            std::stable_sort(moved.begin(),moved.end(),[](const VolumePoint& a,const VolumePoint& b){return a.beat<b.beat;});
            lane.points=std::move(moved);lane.enabled=!lane.points.empty();}}
    // A clipped note can become a click. Keep the final cache in sync with this cut.
    for(int ti=0;ti<4 && ti<int(p.tracks.size());++ti){
        if(p.tracks[ti].locked)continue;
        for(auto& c:p.tracks[ti].clips){
            if(c.locked || c.loopLength>0)continue;
            const auto before=c.notes.size();
            removeFragments(c);
            if(c.notes.size()!=before && c.bandResult)c.bandResult=engineOutput(c.notes);
        }
    }
}
// THE VERSE'S DRUMS BREATHE: a verse's ornament lane never strikes more than the same lane in the drops. Per lane (the
// closed hat's and the shaker's 16ths between the 8ths, the snare's soft ghosts off the 8th grid), when its verses play
// more attacks a bar than its drops, the verses let go of those ornaments down to the drops' rate, never a beat or an
// 8th, a third of a take at most; a closed hat next to an open one (the hat exchange) and a snare a clap is layered on
// stay. Read lane by lane (no other part decides it, so regenerating one lane or one section agrees with the song);
// Jackin' and Garage keep their 16th hats: they are the groove. Decided per absolute 16th from the song seed.
static void verseDrumRoom(Project& p,Scope scope,int track,int section,int lastClip,bool ghosts){
    const auto g=(Genre)normaliseGenre(p.settings.genre);if(g==Genre::jackinHouse||g==Genre::pianoJack||g==Genre::ukGarage)return;
    const auto seed=identity(p).seed;
    // the hats and the shaker as written (before the drummers' passes read one lane against another); the snare's ghosts,
    // which the drummers' passes write, at the end
    for(int lane:ghosts?std::vector<int>{(int)fgd::Lane::snare}:std::vector<int>{(int)fgd::Lane::closedHat,(int)fgd::Lane::shaker}){const int ti=4+lane;if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];
        if(t.locked||t.mute||t.engine.pattern==fgd::userPatternIndex())continue;
        auto rate=[&](Section type){double a=0,bars=0;for(int si=0;si<(int)p.sections.size()&&si<(int)t.clips.size();++si){if(p.sections[(size_t)si].type!=type)continue;bars+=p.sections[(size_t)si].bars;
            std::set<long> on;const double at=p.clipStart(ti,si);for(const auto& n:t.clips[(size_t)si].notes)on.insert(std::lround((at+n.start)*4));a+=(double)on.size();}return bars>0?a/bars:0.;};
        const double verse=rate(Section::main),drop=rate(Section::drop);if(verse<=0||drop<=0||verse<=drop)continue;
        const double share=(verse-drop)/verse;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;
            const double at=p.clipStart(ti,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
            if(lane==(int)fgd::Lane::snare){const int clap=4+(int)fgd::Lane::clap;if(clap<(int)p.tracks.size()&&!p.tracks[(size_t)clap].mute&&ci<p.tracks[(size_t)clap].clips.size()&&!p.tracks[(size_t)clap].clips[ci].notes.empty())continue;}   // a clap layered on the snare follows its strokes
            std::vector<std::pair<unsigned,size_t>> leave;
            for(size_t j=0;j<c.notes.size();++j){const auto& n=c.notes[j];const double b=at+n.start;if(std::fmod(b+1./32.,.5)<1./16.)continue;   // on the 8th grid: stays
                if(b>=p.sectionStart(si+1)-4.-1./16.)continue;   // the closing bar is the fill's and the transition's
                if(lane==(int)fgd::Lane::snare&&n.velocity>=72)continue;   // an accent, not a ghost
                if(lane==(int)fgd::Lane::closedHat&&playsIn(p,4+(int)fgd::Lane::openHat,b-.375,b+.375))continue;   // a closed hat next to an open one: the hat exchange stays
                leave.push_back({(unsigned)(mix(seed^0x7f4a7c15U^(std::uint32_t)std::llround(b*4)*0x9e3779b1U^(std::uint32_t)ti*0x85ebca6bU)%1000),j});}
            std::stable_sort(leave.begin(),leave.end());
            const size_t want=std::min(c.notes.size()/3,(size_t)std::lround(c.notes.size()*share));std::vector<char> out(c.notes.size(),0);size_t gone=0;
            for(const auto& e:leave){if(gone>=want)break;out[e.second]=1;++gone;}
            if(gone){std::vector<Note> kept;for(size_t j=0;j<c.notes.size();++j)if(!out[j])kept.push_back(c.notes[j]);c.notes=std::move(kept);}}}}
// THE KICK KEEPS ITS LEVEL: a four-on-the-floor kick is one sample at one velocity. Last, after every pass that shapes
// dynamics (the section arc, the drummers' 16th weights, humanize, the feel of a take): every kick on a beat plays at
// the track's level, the same in every section. What keeps its own velocity: the build-up's ramp (a gesture), the
// kicks off the beat (pushes and ghosts) and the generated fills. Only the takes this generation wrote.
static void steadyKick(Project& p,Scope scope,int track,int section,int lastClip){
    const int ti=4+(int)fgd::Lane::kick;if(ti>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)ti];if(t.locked)return;
    if(t.engine.pattern==fgd::userPatternIndex())return;   // a pattern you wrote keeps the velocities you gave it
    const int level=std::clamp((int)std::lround(112.*std::max(0,t.engine.velocity)/100.),1,127);
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.audioOffset>=0||c.loopLength>0||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const double at=p.clipStart(ti,(int)ci);
        for(auto& n:c.notes){const double b=at+n.start;if(std::abs(b-std::round(b))>.07)continue;const int si=p.sectionAtBeat(b+1e-3);if(si<0||p.sections[(size_t)si].type==Section::buildup)continue;n.velocity=level;}}}
// THE KICK'S ENTRANCE: where the song opens without it (openingKick), its hits before the entrance go, only as far
// as the hats and the percussion keep a countable pulse (four strokes a bar) and something sounds with them: an opening is never empty.
static void lateKick(Project& p,Scope scope,int track,int section,int lastClip){
    const int ti=4+(int)fgd::Lane::kick;if(ti>=(int)p.tracks.size()||p.sections.size()<2||p.sections[0].type!=Section::intro)return;auto& t=p.tracks[(size_t)ti];
    if(t.locked||t.freeTimeline||t.clips.empty()||t.engine.pattern==fgd::userPatternIndex()||!editableTake(p,scope,track,section,ti,0,lastClip))return;auto& c=t.clips[0];if(c.locked||c.audioOffset>=0||c.loopLength>0)return;
    const int entry=openingKick(p.settings.seed,p.settings.genre,p.sections[0].bars);if(entry<=0)return;
    std::vector<int> pulse((size_t)entry);
    for(int hat=ti+1;hat<16&&hat<(int)p.tracks.size();++hat){const auto& h=p.tracks[(size_t)hat];if(h.mute||h.freeTimeline||h.clips.empty())continue;std::vector<int> hits((size_t)entry);
        for(const auto& n:h.clips[0].notes){const long bar=gridStep(n.start)/16;if(bar>=0&&bar<entry)++hits[(size_t)bar];}
        for(int bar=0;bar<entry;++bar)pulse[(size_t)bar]=std::max(pulse[(size_t)bar],hits[(size_t)bar]);}
    // the body, bar by bar: the keys, or in Afro and Latin a conga, rim, clap or cowbell. Hats alone over silence are not an opening
    std::vector<int> body((size_t)entry);
    for(int part:isAfroLatinGenre(p.settings.genre)?std::vector<int>{6,7,13,14}:std::vector<int>{0}){if(part>=(int)p.tracks.size())continue;const auto& b=p.tracks[(size_t)part];if(b.mute||b.freeTimeline||b.clips.empty())continue;
        for(const auto& n:b.clips[0].notes){const long bar=gridStep(n.start)/16;if(bar>=0&&bar<entry)++body[(size_t)bar];}}
    for(int bar=0;bar<entry;++bar)if(!body[(size_t)bar]&&(bar==0||!body[(size_t)bar-1]))pulse[(size_t)bar]=0;   // (a chord may ring through one bar)
    const long counted=std::find_if(pulse.begin(),pulse.end(),[](int n){return n<4;})-pulse.begin(),from=counted/4*4;   // up to the last whole four bars that keep the count
    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[&](const Note& n){return gridStep(n.start)<from*16;}),c.notes.end());}
// LATIN: THE MELODY SITS ON THE CLAVE. In a Latin groove the clave is the reference the whole band phrases against: a lead
// attack a 16th beside a clave stroke (the son clave's five, 3-2 or 2-3 as the rim plays it) moves onto the
// stroke when the lead is free there, so the tune answers the clave instead of rubbing a 16th against it.
// STRUCTURAL BREATH: a line that runs legato across every two-bar phrase never breathes. Where a note runs into the
// phrase boundary and the next one starts right there, the note ends an 8th before it (the rest that marks the phrase).
// A pickup (a note starting in that last 8th) and a long note tied over the bar line (a held arrival) keep their length;
// a trimmed note already ends before the rest, so a second pass changes nothing
// THE LIFT PREVIEWS THE FINAL DROP: two bars before the last drop the lead quotes the opening of its hook (the first two
// beats of the drop's line, softer), then rests until the pickup. The quote is read from the drop as it is now, so
// running the pass again rewrites the same notes
static void buildupPreview(Project& p,const std::function<bool(int,int)>& fresh){
    // (the electronic styles and Dance Stabs keep their gated pulse on the root: the riff's preview is the pulse)
    // (under a singer the quote is subordinate: softer, and only where the voice leaves the lift's bar free)
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre)||p.settings.genre==(int)Genre::danceStabs)return;auto& t=p.tracks[(size_t)leadTrack];
    if(t.locked||t.instrument=="sample"||t.engine.pattern>=0||t.freeTimeline)return;
    const bool voice=p.settings.vocalsPresent;
    int last=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop)last=si;
    if(last<1)return;const auto before=p.sections[(size_t)last-1];if(before.type!=Section::buildup&&before.type!=Section::main)return;
    const double finish=p.sectionStart(last),from=finish-8.,to=finish-6.;if(from<p.sectionStart(last-1)-1e-6)return;
    const int dc=p.clipAtBeat(leadTrack,finish+.01),lc=p.clipAtBeat(leadTrack,from+.01);if(dc<0||lc<0||dc==lc)return;
    auto& lift=t.clips[(size_t)lc];if(lift.locked||lift.loopLength>0||lift.audioOffset>=0||!fresh(leadTrack,lc))return;
    const auto& drop=t.clips[(size_t)dc];const double da=p.clipStart(leadTrack,dc),la=p.clipStart(leadTrack,lc);
    std::vector<Note> quote;for(const auto& n:drop.notes){const double b=da+n.start-finish;if(b<-1e-6||b>=1.75-1e-6||n.length<.1)continue;Note q=n;q.start=from+b-la;q.length=std::min(n.length,to-(from+b));q.velocity=std::max(1,n.velocity-(voice?28:18));quote.push_back(q);}
    if(quote.size()<2)return;
    if(voice&&sungBar(p,(int)std::floor((from-p.sectionStart(last-1))/4.+1e-6),(int)std::floor(from/4.+1e-6)))return;
    // the bars it borrows must be the lift's rest (the lead waits there), never a line the lift already plays
    for(const auto& n:lift.notes){const double b=la+n.start;if(b>=from-1e-6&&b<to-1e-6){bool own=false;for(const auto& q:quote)if(std::abs(q.start-n.start)<1e-6&&q.pitch==n.pitch)own=true;if(!own)return;}
        else if(b<from&&b+n.length>from+1e-6)return;}
    lift.notes.erase(std::remove_if(lift.notes.begin(),lift.notes.end(),[&](const Note& n){const double b=la+n.start;return b>=from-1e-6&&b<to-1e-6;}),lift.notes.end());
    lift.notes.insert(lift.notes.end(),quote.begin(),quote.end());
    std::stable_sort(lift.notes.begin(),lift.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}

static void leadBreath(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.instrument=="sample"||t.engine.pattern>=0)return;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<2||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
        if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;const double s0=p.sectionStart(si);
        std::vector<size_t> order(c.notes.size());std::iota(order.begin(),order.end(),size_t{0});
        std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){return c.notes[a].start<c.notes[b].start;});
        for(size_t k=0;k+1<order.size();++k){auto& n=c.notes[order[k]];const auto& next=c.notes[order[k+1]];
            const double start=at+n.start,end=start+n.length,boundary=s0+std::round((at+next.start-s0)/8.)*8.;
            if(std::abs(at+next.start-boundary)>.13||boundary<=s0+.01)continue;   // the next note opens a two-bar phrase
            if(start>=boundary-.5-1e-6||n.length>=2.)continue;                   // a pickup or a held arrival
            if(end<boundary-.5+1e-6||end>boundary+.26)continue;                    // already breathing, or not legato into it
            n.length=std::max(.25,boundary-.5-start);}}}

// A TUNE, NOT A ROW OF CUES: two things a listener follows. In the drops a gap of a third or a fourth that waits a beat is
// joined by the scale note next to the arrival, an 8th before it (the same place in every statement, so the hook stays the
// hook; cut-up hooks and the bar that says the hook keep their gaps). And every phrase lands: its last note is held into the rest that follows, as long as
// it belongs to the chords it meets and rubs against no held note of the band, leaving half a beat to breathe. Electronic
// riffs, and a lead that answers a singer, keep their own lengths.
static void leadLine(Project& p,const std::function<bool(int,int)>& fresh){
    if((int)p.tracks.size()<=leadTrack||isElectronicGenre(p.settings.genre)||p.settings.vocalsPresent)return;
    auto& t=p.tracks[(size_t)leadTrack];if(t.locked||t.freeTimeline||t.instrument=="sample"||t.engine.pattern>=0)return;
    const auto family=identity(p).family;const bool nineties=(Genre)normaliseGenre(p.settings.genre)==Genre::ninetiesHouse;   // the clipped '90s organ and stab line lands short
    const double held=nineties?1.:family==HookFamily::sung?2.5:family==HookFamily::stab?2.:family==HookFamily::pulse?1.5:1.;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.loopLength>0||c.audioOffset>=0||c.notes.size()<3||!fresh(leadTrack,(int)ci))continue;
        const double at=p.clipStart(leadTrack,(int)ci),len=p.clipLength(leadTrack,(int)ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;
        if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;const auto h=activeHarmony(p,si);
        std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        const auto& iv=sgk::scaleIntervals(h.scale);const auto inScale=[&](int q){const int pc=((q-h.key)%12+12)%12;return std::find(iv.begin(),iv.end(),pc)!=iv.end();};
        if(type==Section::drop&&family!=HookFamily::chopped){std::vector<Note> add;
            for(size_t i=0;i+1<c.notes.size();++i){auto& n=c.notes[i];const auto& to=c.notes[i+1];const int leap=to.pitch-n.pitch;const long gap=gridStep(at+to.start)-gridStep(at+n.start);
                if((long)std::floor((n.start+.03)/4)%2==0)continue;   // (the bar that says the hook is a phrase already written: its gaps are its own)
                if(std::abs(leap)<3||std::abs(leap)>5||gap<4||gap>5||(i+2<c.notes.size()&&gridStep(at+c.notes[i+2].start)-gridStep(at+to.start)<2))continue;const int dir=leap>0?1:-1;int q=to.pitch-dir;while(q!=n.pitch&&!inScale(q))q-=dir;
                if(q==n.pitch)continue;const double b=to.start-.5;n.length=std::min(n.length,b-n.start);add.push_back({b,.45,q,std::max(1,std::min(n.velocity,to.velocity)-6),n.lane});}
            if(!add.empty()){c.notes.insert(c.notes.end(),add.begin(),add.end());std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});}}
        // (measured on the grid each note was written on: NEW FEEL never changes how far a phrase is held)
        const auto grid=[&](double b){return gridStep(at+b)/4.-at;};
        const auto fits=[&](int pitch,double b){const auto ch=chordAtBeat(h,at+b+.01);const int r=((pitch-ch.rootPc)%12+12)%12;
            if(!(r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12)))return false;
            for(int bt:{0,2,3}){if(bt>=(int)p.tracks.size())continue;const auto& band=p.tracks[(size_t)bt];const int bc=(int)ci;if(bc>=(int)band.clips.size()||std::abs(p.clipStart(bt,bc)-at)>1e-6)continue;
                for(const auto& o:band.clips[(size_t)bc].notes)if(grid(o.start)<=b+1e-6&&grid(o.start+o.length)>b+.25-1e-6){const int d=std::abs(o.pitch-pitch);if(d%12==1||d%12==11)return false;}}
            return true;};
        for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(n.articulationKey||n.length<.25)continue;   // (a cut note is a cut)
            const double from=grid(n.start),next=i+1<c.notes.size()?grid(c.notes[i+1].start):len,end=std::max(from+.25,grid(n.start+n.length));
            if(next-end<1.-1e-6||next-from<1.5-1e-6||!fits(n.pitch,from))continue;const double most=std::min({from+held,next-.5,len-.5});double to=end;
            while(to+.25<=most+1e-6&&fits(n.pitch,to))to+=.25;
            if(to>end+1e-6)n.length=std::max(n.length,to-n.start);}}
}

static void claveLead(Project& p,const std::function<bool(int,int)>& fresh){
    if(p.settings.genre!=latinHouseGenre||(int)p.tracks.size()<=leadTrack)return;auto& t=p.tracks[(size_t)leadTrack];
    const int rim=4+(int)fgd::Lane::rim;if(t.locked||t.engine.pattern>=0||t.instrument=="sample"||p.tracks[(size_t)rim].mute)return;
    const auto songClave=songClaveOf(p);
    for(size_t si=0;si<p.sections.size();++si){const auto type=p.sections[si].type;if(type!=Section::drop&&type!=Section::main)continue;
        const double s0=p.sectionStart((int)si),s1=s0+p.sections[si].bars*4.;
        const auto stroke=p.sections[si].bars>=8?claveOf(p,{si}):songClave;bool any=false;for(bool x:stroke)any=any||x;
        if(!any)continue;
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||c.audioOffset>=0||c.loopLength>0||!fresh(leadTrack,(int)ci))continue;
            const double at=p.clipStart(leadTrack,(int)ci);auto& notes=c.notes;std::sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
            // to a fixed point: a move can free the next note's stroke, and APPLY must find nothing left to move
            for(bool moved=true;moved;){moved=false;
            for(size_t i=0;i<notes.size();++i){auto& n=notes[i];const double b=at+n.start;if(b<s0||b>=s1)continue;
                const long q=std::lround((b-s0)*4);if(std::abs((b-s0)*4-q)>.2)continue;const auto step=[](long x){return (size_t)((x%32+32)%32);};
                if(stroke[step(q)])continue;const int dir=stroke[step(q+1)]?1:stroke[step(q-1)]?-1:0;if(!dir)continue;
                const double target=s0+(q+dir)*.25-at;if(target<0||target>=p.clipLength(leadTrack,(int)ci))continue;
                if(p.settings.vocalsPresent&&(q%16+dir<0||q%16+dir>15)&&singerSings(p,(int)std::floor((s0+(q+dir)*.25)/4.+1e-6)))continue;   // never over the barline into a sung bar
                if(dir>0&&i+1<notes.size()&&notes[i+1].start<target+.2)continue;   // the next note owns that stroke
                if(dir<0&&i>0&&notes[i-1].start>target-.2)continue;
                if(dir<0&&i>0&&notes[i-1].start+notes[i-1].length>target)notes[i-1].length=target-notes[i-1].start;
                // a long note keeps its end; a short one (a 16th figure) moves whole, never into the next note
                if(dir>0&&n.length<=.3){const double room=i+1<notes.size()?notes[i+1].start-target-1./64.:n.length;n.length=std::max(.05,std::min(n.length,room));}
                else n.length+=n.start-target;
                n.start=target;moved=true;}}}}}
// the song plan's phrase length for one section (in bars): what the verse comp rhymes over
int songCharacterIndex(const Project& p){return (int)songCharacter(p.settings.seed,p.settings.genre);}
unsigned songAccentCell(const Project& p){return accentCell(p.settings.seed,p.settings.genre);}
unsigned phraseAccentCell(const Project& p,int section,int bar){return section<0||section>=(int)p.sections.size()?songAccentCell(p):PhraseAccents(p).at(p,section,std::lround(p.sectionStart(section)*4)+bar*16L);}
double songDropTarget(const Project& p){return identity(p).dropTarget;}
int sectionPhraseSpan(const Project& p,int section){if(section<0||section>=(int)p.sections.size())return 4;return identity(p).span(section);}
void generate(Project& p,Scope scope,int track,int section,std::uint32_t seed) {
    p.normalise();const int lastClip=scope==Scope::song?-1:partitionHarmonyClips(p,scope,track,section);
    // The band passes below touch only the clips this generation wrote (their notes changed):
    // regenerating one take, or APPLY with the same seed, gives the same result as the song pass.
    std::array<std::vector<std::vector<Note>>,4> written;const int bandTracks[4]{2,3,leadTrack,0};
    for(int k=0;k<4;++k)if(bandTracks[k]<(int)p.tracks.size())for(const auto& c:p.tracks[(size_t)bandTracks[k]].clips)written[(size_t)k].push_back(c.notes);
    if(seed&&(scope==Scope::track||scope==Scope::clip)&&isManualTrack(track)){p.normalise();prepareGenerationFeel(p,scope,track,section,seed,lastClip);}
    generateNotes(p,scope,track,section,seed,lastClip);
    verseDrumRoom(p,scope,track,section,lastClip,false);   // on the lanes as written, before the drummers' passes read one lane against another
    generateVocalChops(p,scope,track,section,seed,lastClip);
    addSectionCrashes(p,scope,track,section);transitionMacros(p,scope,track,section,lastClip);shapeBuildups(p,scope,track,section,lastClip);preDropRisers(p,scope,track,section,lastClip);drummerFeel(p,scope,track,section,lastClip);playedDrums(p,scope,track,section,lastClip);latinBell(p,scope,track,section,lastClip);finalDropLayer(p,scope,track,section,lastClip);liftLayers(p,scope,track,section,lastClip);drummerHat(p,scope,track,section,lastClip);drummerSnare(p,scope,track,section,lastClip);afroClap(p,scope,track,section,lastClip);afroRim(p,scope,track,section,lastClip);hatExchange(p,scope,track,section,lastClip);playedBand(p,scope,track,section,lastClip);energyCurve(p,scope,track,section,lastClip);applyDropGaps(p,scope,track,section,lastClip);
    std::set<std::pair<int,int>> given;   // the takes the band passes gave back as they were
    {const auto fresh=[&](int ti,int ci){for(int k=0;k<4;++k)if(bandTracks[k]==ti){const auto& before=written[(size_t)k];return scope==Scope::song||ci>=(int)before.size()||before[(size_t)ci]!=p.tracks[(size_t)ti].clips[(size_t)ci].notes;}return false;};
     bandPasses(p,fresh,[&](int ti,int ci){return editableTake(p,scope,track,section,ti,ci,lastClip);},&written,&given);}
    rhythmSection(p,scope,track,section,lastClip);   // last: the bass locks to the kick after the band passes have voiced around it
    anticipateChanges(p,scope,track,section,lastClip,written);   // then the pushes over the barline, the kick staying on the one
    bandTransitions(p,scope,track,section,lastClip,written);   // and the whole band's gesture at each section line
    overlapSectionChanges(p,scope,track,section,lastClip);   // on the finished parts: a regenerated take sees its neighbours as they sound (never into the band's gesture)
    bandListens(p,scope,track,section,lastClip,given);   // and each part gives way to the others
    // the added parts follow the band they are written from: a new bass, piano or lead rewrites them too
    {const bool source=scope==Scope::song||((scope==Scope::track||scope==Scope::clip||scope==Scope::section)&&(track==0||track==1||track==leadTrack));if(source)generateParts(p,Scope::song,0,0);else generateParts(p,scope,track,section,lastClip);}
    verseDrumRoom(p,scope,track,section,lastClip,true);steadyKick(p,scope,track,section,lastClip);lateKick(p,scope,track,section,lastClip);
    // VOCALS PRESENT, last word: whatever pass wrote it (a curated groove's octave lane, a fill), keys, strings and
    // guitar stay under the voice's presence range (C6) in verses and choruses
    if(p.settings.vocalsPresent)for(int ti:{0,2,3}){if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].locked)continue;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked||!editableTake(p,scope,track,section,ti,(int)ci,lastClip))continue;const int si=p.sectionAtBeat(p.clipStart(ti,(int)ci)+.01);
            if(si<0||(p.sections[(size_t)si].type!=Section::main&&p.sections[(size_t)si].type!=Section::drop))continue;bool moved=false;
            for(auto& n:c.notes)while(n.pitch>=84){n.pitch-=12;moved=true;}
            // and while the singer sings, the right hand and the guitar leave the octave the words are in (E5 and up): the doubled octave rests, a single note is played an octave
            // lower. In the bars the voice leaves free they come back to it, so the answer is heard as one.
            if(ti!=2){const double at=p.clipStart(ti,(int)ci);std::vector<char> gone(c.notes.size(),0);const auto together=[&](const Note& a,const Note& b){return std::abs(a.start-b.start)<.12;};
                for(size_t i=0;i<c.notes.size();++i){auto& n=c.notes[i];if(n.articulationKey||n.pitch<76||!singerSings(p,(int)std::floor((at+n.start+.09)/4.)))continue;moved=true;
                    bool doubled=false,company=false,rubs=false;for(size_t j=0;j<c.notes.size();++j){const auto& o=c.notes[j];if(j==i||gone[j])continue;const bool with=together(o,n);company=company||with;doubled=doubled||(with&&o.pitch==n.pitch-12);
                        rubs=rubs||(std::abs(o.pitch-n.pitch+12)==1&&std::min(o.start+o.length,n.start+n.length)-std::max(o.start,n.start)>.1);}
                    if(doubled||(rubs&&company))gone[i]=1;else n.pitch-=12;}
                if(std::find(gone.begin(),gone.end(),(char)1)!=gone.end()){std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);}}
            if(moved){
                tidyNotes(c,p.clipLength(ti,(int)ci));
                removeFragments(c);
                // The final octave fold is part of the cached performance.
                if(c.bandResult)c.bandResult=engineOutput(c.notes);
            }}}
    // An explicit regeneration (a seed) also rolls the automation of that scope, when asked for.
    if(seed&&p.settings.randomAutomation)randomiseAutomationRange(p,scope,track,section,seed,-1,lastClip>=0?p.clipStart(track,lastClip)+p.clipLength(track,lastClip):-1.);
    if(scope==Scope::song)addElectronicToneAutomation(p);
}
static void generateNotes(Project& p,Scope scope,int track,int section,std::uint32_t seed,int lastClip) {
    p.normalise();
    if(isManualTrack(track)&&(scope==Scope::track||scope==Scope::clip))return;
    if(track<0||track>=(int)p.tracks.size()||section<0||(scope==Scope::clip?section>=(int)p.tracks[(size_t)track].clips.size():section>=(int)p.sections.size())) throw std::out_of_range("Generation selection");
    if(scope==Scope::section){const double start=p.sectionStart(section),end=p.sectionStart(section+1);for(int ti=0;ti<(int)p.tracks.size();++ti){if(!hasGenerator(p.tracks[(size_t)ti])||!p.tracks[(size_t)ti].freeTimeline||p.tracks[(size_t)ti].locked)continue;for(double boundary:{start,end}){const int at=p.clipAtBeat(ti,boundary);if(at>=0&&!p.tracks[(size_t)ti].clips[(size_t)at].locked&&p.clipStart(ti,at)<boundary)p.splitClip(ti,at,boundary);}}}
    sgk::GroovePattern previousPiano;
    if(seed&&!p.tracks[0].locked&&(scope==Scope::song||scope==Scope::section||track==0)){
        const auto& piano=p.tracks[0];
        for(size_t ci=0;ci<piano.clips.size();++ci){const auto& c=piano.clips[ci];const int guide=piano.freeTimeline?p.sectionAtBeat(p.clipStart(0,(int)ci)):(int)ci;
            if(c.locked||(scope==Scope::clip&&((int)ci<section||(int)ci>(lastClip<0?section:lastClip)))||(scope==Scope::section&&guide!=section))continue;
            previousPiano=sgk::GrooveEngine::basePattern(pianoEngineSettings(p,0,c.seed,c.motifSeed));break;}
    }
    if(seed)prepareGenerationFeel(p,scope,track,section,seed,lastClip);
    const auto previousSongSeed=p.settings.seed;
    if(seed&&scope==Scope::song) {
        p.settings.seed=seed;
        // Existing locked harmonic notes cannot follow a new global key/chord cycle.
        const bool harmonyLocked=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){
            return isHarmonicTrack(t.kind)&& std::any_of(t.clips.begin(),t.clips.end(),[&](const Clip& c){return (t.locked||c.locked)&&!c.notes.empty();});
        });
        if(!harmonyLocked){newSongHarmony(p,seed);const auto feel=sgk::genreRiffFeel(engineRow(p.settings.genre),seed);if(p.settings.genre==latinHouseGenre){static constexpr int latinFeel[][2]{{7,0},{7,1},{0,1},{8,1}};const auto& f=latinFeel[mix(seed+977U)%4];p.settings.voicing=f[0];p.settings.extension=f[1];}   // montuno: octave triads and close 7ths, not the Afro quartal stacks
        else if(!isElectronicGenre(p.settings.genre)){p.settings.voicing=feel.voicing;p.settings.extension=feel.extension;}}   // a new song, a new piano colour
        auto shape=[](const Project& q){std::vector<int> v;for(const auto& x:q.sections)v.push_back((int)x.type);return v;};const auto userForm=shape(p);   /* the order of section types */
        varySongTempo(p,seed);renewForm(p);varyForm(p,seed);fitFormToTarget(p);
        if(shape(p)!=userForm){   // a form the user wrote stays as written (renewForm kept it)
            // the genre's shape, but never the last song's form again: then the opening break stays, or the drawn form as it is
            Project natural=p;naturalForm(natural);if(shape(natural)==userForm){natural=p;naturalForm(natural,false);}if(shape(natural)!=userForm)p=natural;hookInTime(p);}if(!harmonyLocked)sectionHarmonies(p,seed);p.refitAudioClips();pianoRole(p,seed);
    }
    if(scope==Scope::song)partitionHarmonyClips(p,scope,track,section);
    const auto& s=p.settings;
    const auto& profile=genreProfile(s.genre);
    for(int ti=0;ti<trackCount;++ti) {
        auto& t=p.tracks[(size_t)ti];
        if(t.locked||((scope==Scope::track||scope==Scope::clip)&&ti!=track)) continue;
        bool prepared=false;
        auto selectedMotif=mix(seed+(isDrumTrack(ti)?313U:(std::uint32_t)ti*131U));
        for(size_t si=0;si<t.clips.size();++si) {
            const int guide=t.freeTimeline?p.sectionAtBeat(p.clipStart(ti,(int)si)):(int)si;
            if((scope==Scope::section&&guide!=section)||(scope==Scope::clip&&((int)si<section||(int)si>(lastClip<0?section:lastClip))))continue;
            auto& clip=t.clips[si]; if(clip.locked) continue;
            if(seed&&!prepared) {
                // Explicit regeneration leaves fixed presets and seed overrides behind.
                // APPLY (zero seed) continues to render the chosen settings exactly.
                auto& e=t.engine;
                if(isElectronicGenre(s.genre)&&(ti==0||ti==1||ti==3||ti==leadTrack)
                    &&!std::any_of(e.segmentLocked.begin(),e.segmentLocked.end(),[](bool locked){return locked;})){
                    // A main/drop take is more representative than a sparse intro.
                    // Scan only editable targets so a locked/excluded take never
                    // steers a local regeneration, and share the result across sections.
                    size_t reference=si,best=0;
                    for(size_t ci=0;ci<t.clips.size();++ci)if(editableTake(p,scope,track,section,ti,(int)ci,lastClip)){
                        size_t attacks=0;for(const auto& note:t.clips[ci].notes){if(note.start>=16.)break;++attacks;}
                        if(attacks>best){best=attacks;reference=ci;}
                    }
                    const double start=p.clipStart(ti,(int)reference);const int guide=p.sectionAtBeat(start);
                    const double sourceBeats=t.clips[reference].loopLength>0?t.clips[reference].loopLength:p.clipLength(ti,(int)reference);
                    selectedMotif=freshElectronicMotif(p,t.clips[reference],ti,start,sourceBeats,p.sections[(size_t)guide].type,selectedMotif);
                }else if(ti==3&&!isElectronicGenre(s.genre)){
                    size_t reference=si,best=0;
                    for(size_t ci=0;ci<t.clips.size();++ci)if(editableTake(p,scope,track,section,ti,(int)ci,lastClip)){
                        const int guide=t.freeTimeline?p.sectionAtBeat(p.clipStart(ti,(int)ci)):(int)ci;
                        const auto role=p.sections[(size_t)guide].type;if(role!=Section::main&&role!=Section::drop)continue;
                        size_t notes=0;for(const auto& n:t.clips[ci].notes)if(n.start<28)++notes;
                        if(notes>best){best=notes;reference=ci;}
                    }
                    if(best)selectedMotif=freshGuitarMotif(p,(int)reference,selectedMotif,mix(seed+3U*131U+(std::uint32_t)reference*977U));
                }else if(ti==0){auto settings=s;if(scope!=Scope::song&&e.density>=0)settings.density=e.density;selectedMotif=freshPianoMotif(settings,previousPiano,selectedMotif);}
                if(ti<3&&std::any_of(e.segmentLocked.begin(),e.segmentLocked.end(),[](bool locked){return locked;})) {
                    const auto previousMotif=clip.motifSeed?clip.motifSeed:mix(previousSongSeed+(std::uint32_t)ti*131U);
                    const auto source=sgk::GrooveEngine::basePattern(pianoEngineSettings(p,ti,clip.seed,previousMotif));
                    auto settings=s;if(e.density>=0)settings.density=e.density;
                    auto target=sgk::GrooveEngine::basePattern(pianoSettings(settings,selectedMotif));
                    for(int segment=0;segment<4;++segment)if(e.segmentLocked[(size_t)segment])sgk::copySegment(target,source,segment);
                    sgk::repairHolds(target.rightHand);sgk::repairHolds(target.leftHand);
                    setPianoPattern(e,target);
                }else{
                    // a piano groove must be audibly another figure than the take it replaces (sparse Deep grooves came out alike)
                    std::function<bool(int)> accept;
                    if(ti==0){auto attacks=[](const std::string& rh){std::set<int> a;for(int i=0;i<32&&!rh.empty();++i){const char c=rh[(size_t)i%rh.size()];if(c!='.'&&c!='='&&c!='g')a.insert(i);}return a;};
                        const auto before=attacks(sgk::GrooveEngine::basePattern(pianoEngineSettings(p,0,clip.seed,clip.motifSeed)).rightHand);
                        accept=[before,attacks](int candidate){if(candidate<0||candidate>=(int)sgk::groovePatterns().size())return false;const auto now=attacks(sgk::groovePatterns()[(size_t)candidate].rightHand);
                            std::vector<int> d;std::set_symmetric_difference(before.begin(),before.end(),now.begin(),now.end(),std::back_inserter(d));return d.size()>=6;};}
                    e.pattern=(scope==Scope::song||(scope==Scope::track&&!isDrumTrack(ti)))&&(ti==0||ti==3||isDrumTrack(ti))?curatedGroove(ti,s.genre,mix(seed+(isDrumTrack(ti)?0x51ed27U:(std::uint32_t)ti*0x9e37U)),e.pattern,accept):-1;e.patternAuto=e.pattern>=0;}
                e.riffSeed=0;
                if(scope==Scope::song)e.density=-1;
                prepared=true;
            }
            if(seed) clip.motifSeed=selectedMotif;
            if(seed) clip.seed=isDrumTrack(ti)?mix(seed+313U):mix(seed+(std::uint32_t)ti*131U+(std::uint32_t)si*977U);
            else if(clip.seed==1) clip.seed=isDrumTrack(ti)?mix(s.seed+313U):mix(s.seed+(std::uint32_t)ti*131U+(std::uint32_t)si*977U);
            const double period=clip.loopLength,duration=p.clipLength(ti,(int)si);
            clip.loopSource.clear();
            const double beats=period>0?period:duration;const int renderBars=(int)std::ceil(beats/4.); const auto type=p.sections[(size_t)guide].type;if(t.freeTimeline)clip.role=(int)type;
            const double begin=p.clipStart(ti,(int)si)-(period>0?clip.loopPhase:0.);
            const double chordBeats=resolveSectionHarmony(p,guide).chordSteps*.25;
            const double grid=std::max(4.,chordBeats);
            const double origin=p.sectionStart(guide);   /* the chord cycle counts from the section start, as chordAtBeat and the ruler do */
            const double prefix=(ti<4||ti==leadTrack)?std::fmod(std::fmod(begin-origin,grid)+grid,grid):0.;
            const double harmonicBeats=beats+prefix;
            const int harmonicBars=(int)std::ceil(harmonicBeats/4.);
            auto harmonicNotes=[&](const auto& events,auto filter){
                auto notes=notesFrom(events,harmonicBeats,filter);
                if(ti==0||ti==2||ti==leadTrack)tightenPocket(notes,ti,s.genre==(int)Genre::afroHouse);   /* Afro keys keep their rolled chords' timing (on the band's swing) */   // the engine's take, played in a pocket
                if(prefix>0){
                    notes.erase(std::remove_if(notes.begin(),notes.end(),[&](const Note& n){return n.start+n.length<=prefix||n.start>=prefix+beats;}),notes.end());
                    for(auto& n:notes){const double end=std::min(n.start+n.length,prefix+beats);n.start=std::max(n.start,prefix);n.length=end-n.start;n.start-=prefix;}
                }
                return notes;
            };
            const auto& e=t.engine;
            clip.feel={takeFeel(e.density,clip.feel[0],s.density),takeFeel(e.swing,clip.feel[1],s.swing),takeFeel(e.humanize,clip.feel[2],s.humanize)};
            // An explicit strings regenerate must write notes. The saved style stays
            // off, so a later song generate does not keep a pad the user never chose.
            const bool requestedPart=seed!=0&&(scope==Scope::track||scope==Scope::clip)&&ti==track;
            const bool stringsRequest=ti==2&&ti==track&&seed!=0&&(!isElectronicGenre(s.genre)||requestedPart)&&scope!=Scope::song;
            const bool keepStrings=ti==2&&s.stringsMode==0&&!clip.notes.empty()&&clip.stringsStyleAtGeneration==0&&!(seed&&scope==Scope::song);
            auto ps=pianoEngineSettings(p,ti,clip.seed,clip.motifSeed,&clip);
            // the engines cut at 127 too: a part they write by themselves is asked for a little softer, so its accents arrive whole. A groove you chose plays as it is set
            const bool ownLine=e.pattern<0||e.patternAuto;if(ownLine&&ti==1)ps.velocity=(int)std::lround(ps.velocity*.9);
            if((stringsRequest||keepStrings)&&p.settings.stringsMode==0)ps.strings=sgk::StringsMode::pad;
            const bool mixing=type==Section::intro||type==Section::outro;
            // Soulful/gospel/afro lifts keep the groove rather than switching to
            // the plugin's generic accelerating snare/piano build pattern.
            const auto engineType=type==Section::buildup&&!profile.rollingBuild?Section::main:type;
            const auto rhythmType=mixing?Section::main:engineType;
            // the outro plays at the groove's own dynamic (the engines' outro is a softer take): it thins by parts leaving
            // phrase by phrase (shapeMixSection), not by every part dropping its level on the first bar
            const auto playType=type==Section::outro?Section::main:engineType;
            const int rawOffset=(int)std::llround((begin-origin-prefix)/(ps.stepsPerChord*.25));
            const int chordOffset=(rawOffset%ps.progressionLength+ps.progressionLength)%ps.progressionLength;
            for(auto* row:{&ps.progression,&ps.freeChords,&ps.inversions,&ps.slotExtensions})
                std::rotate(row->begin(),row->begin()+chordOffset,row->begin()+ps.progressionLength);
            if(mixing){ps.fillEveryBars=0;ps.variationEvery=0;}
            const bool manualPart=requestedPart||keepStrings||(scope!=Scope::song&&!clip.notes.empty());
            const bool electronicRendered=isElectronicGenre(s.genre)&&e.pattern<0&&generateElectronicClip(p,clip,ti,begin,beats,type,manualPart,0,guide);
            if(!electronicRendered){
            if(ti<3) {
                ps.section=(sgk::Section)(ti==1?rhythmType:playType); ps.sectionVariation=clip.seed;
                // The kit turns the corner at every section end; give the harmony the
                // same last-bar fill instead of one every 16 bars counted from the clip.
                if(!mixing&&renderBars>=2){ps.forcedFillBar=harmonicBars-1;ps.forcedFillStyle=-1;}
                auto all=sgk::GrooveEngine::renderArrangement(ps,{{ps.section,harmonicBars,clip.seed,-1}});
                if(ti==0&&s.guitarLead)all=sgk::Comping::comping(all,clip.seed*7919u+1u,ps,harmonicBeats);
                clip.notes=harmonicNotes(all,[ti](const sgk::NoteEvent& e){return ti==0?(e.part==sgk::Part::chords||e.part==sgk::Part::fill):ti==1?e.part==sgk::Part::bass:e.part==sgk::Part::strings;});
                // Answer stabs need a piano rest. A break holds one chord, so they
                // would otherwise stay silent. A pad still follows that harmony.
                if(ti==2&&(!isElectronicGenre(s.genre)||manualPart)&&ps.strings!=sgk::StringsMode::off&&clip.notes.empty()){
                    auto held=ps;held.strings=sgk::StringsMode::pad;
                    auto bed=sgk::GrooveEngine::renderArrangement(held,{{held.section,harmonicBars,clip.seed,-1}});
                    clip.notes=harmonicNotes(bed,[](const sgk::NoteEvent& e){return e.part==sgk::Part::strings;});
                }
            } else if(ti==3) {
                fgg::GuitarSettings gs; gs.pattern=e.pattern>=0&&e.pattern<(int)fgg::guitarPatterns().size()?e.pattern:fgg::randomPatternIndex(); gs.randomGenre=engineRow(s.genre);
                if(s.genre==(int)Genre::jackinHouse&&e.pattern<0&&!clip.motifSeed){
                    const auto& patterns=fgg::guitarPatterns();
                    for(size_t i=0;i<patterns.size();++i)if(patterns[i].name=="Chicago Chank"){gs.pattern=(int)i;break;}
                }
                gs.riffSeed=e.riffSeed?e.riffSeed:(clip.motifSeed?clip.motifSeed:mix(s.seed+393U));gs.stepsPerChord=ps.stepsPerChord;
                gs.density=ps.riffDensity; gs.swing=ps.swing; gs.humanize=ps.humanize; gs.humanizeSeed=clip.seed;
                gs.tempo=s.bpm; gs.roomForBand=true; gs.numChords=ps.progressionLength; gs.fillEveryBars=e.fillEvery; gs.variationEvery=e.variationEvery; gs.fillStyle=(fgg::FillStyle)(e.fillStyle<0?(int)fgg::FillStyle::mix:std::min(e.fillStyle,fgg::numFillStyles-1));
                gs.velocity=ownLine?(int)std::lround(e.velocity*.84):e.velocity;gs.accentGroove=(float)e.accent;gs.strumMs=(float)(e.strum*80);gs.grooveBars=e.grooveBars;gs.segmentOrder=e.segments;gs.letRing=e.letRing;gs.roomForBand=e.roomForBand;gs.pushChanges=e.pushChanges;gs.strumAfterFill=e.afterFill;
                for(size_t l=0;l<12;++l){gs.levels[l]=(float)e.laneLevel[l];gs.laneSwing[l]=(float)e.laneSwing[l];gs.laneShift[l]=(float)e.laneShift[l];gs.octaves[l]=e.laneOctave[l];gs.muted[l]=e.laneMute[l];}
                // Piano House and '90s: the piano's right hand sits where the guitar's high shapes do (24% and 45% of the guitar
                // notes were unisons with it, now about 15% and 27%). The high lanes (stab, chank, scratch, slide, arpeggio) move
                // an octave: down under the Piano House keys, up above the '90s octave triads. A lane the user moved keeps its octave.
                if(std::all_of(e.laneOctave.begin(),e.laneOctave.end(),[](int o){return o==0;})){
                    if(s.genre==(int)Genre::pianoHouse)for(int l:{2,3,4,5,7})gs.octaves[(size_t)l]=-1;
                    // '90s: the piano's octave triads span two octaves from the middle down: the guitar's high shapes ring above them
                    if(s.genre==(int)Genre::ninetiesHouse)for(int l:{2,3,4,5,7})gs.octaves[(size_t)l]=1;}
                for(int i=0;i<ps.progressionLength;++i) gs.chords[(size_t)i]=bandChord(ps.keyRoot,(int)ps.scale,ps.progression[(size_t)i],ps.freeChords[(size_t)i],sgk::GrooveEngine::colourForSection((sgk::Extension)(ps.slotExtensions[(size_t)i]>=0?ps.slotExtensions[(size_t)i]:s.extension),(sgk::Section)engineType));
                if(mixing){gs.fillEveryBars=0;gs.variationEvery=0;}
                auto all=fgg::GrooveEngine::renderArrangement(gs,{{(fgg::Section)playType,harmonicBars,clip.seed,-1}});
                clip.notes=harmonicNotes(all,[](const fgg::NoteEvent& e){return !e.isController()&&e.lane<fgg::numLanes;});
                // Articulation lanes are carried directly by notesFrom, in linear time.
            } else if(ti==leadTrack) {
                fgl::LeadSettings ls;
                ls.globalOctave=e.globalOctave;ls.key=ps.keyRoot;ls.scale=(int)ps.scale;ls.stepsPerChord=ps.stepsPerChord;
                ls.pattern=e.pattern>=0&&e.pattern<(int)fgl::leadPatterns().size()?e.pattern:fgl::randomPatternIndex();
                ls.randomGenre=engineRow(s.genre);ls.riffSeed=e.riffSeed?e.riffSeed:(clip.motifSeed?clip.motifSeed:mix(s.seed+2227U));
                ls.density=ps.riffDensity;ls.swing=ps.swing;ls.humanize=ps.humanize;ls.humanizeSeed=clip.seed;
                ls.tempo=s.bpm;ls.numChords=ps.progressionLength;ls.fillEveryBars=mixing?0:e.fillEvery;ls.variationEvery=mixing?0:e.variationEvery;
                ls.fillStyle=(fgl::FillStyle)(e.fillStyle<0?(int)fgl::FillStyle::mix:std::min(e.fillStyle,fgl::numFillStyles-1));
                ls.velocity=e.velocity;ls.accentGroove=(float)e.accent;ls.attackMs=(float)(e.strum*80);ls.grooveBars=e.grooveBars;
                ls.segmentOrder=e.segments;ls.letRing=e.letRing;ls.roomForBand=e.roomForBand;ls.pushChanges=e.pushChanges;ls.resolveAfterFill=e.afterFill;
                for(size_t l=0;l<12;++l){ls.levels[l]=(float)e.laneLevel[l];ls.laneSwing[l]=(float)e.laneSwing[l];ls.laneShift[l]=(float)e.laneShift[l];ls.octaves[l]=e.laneOctave[l];ls.muted[l]=e.laneMute[l];}
                for(int i=0;i<ps.progressionLength;++i){auto chord=bandChord(ps.keyRoot,(int)ps.scale,ps.progression[(size_t)i],ps.freeChords[(size_t)i],sgk::GrooveEngine::colourForSection((sgk::Extension)(ps.slotExtensions[(size_t)i]>=0?ps.slotExtensions[(size_t)i]:s.extension),(sgk::Section)engineType));ls.chords[(size_t)i]={chord.root,chord.type};}
                auto all=fgl::GrooveEngine::renderArrangement(ls,{{(fgl::Section)playType,harmonicBars,clip.seed,-1}});
                clip.notes=harmonicNotes(all,[](const fgl::NoteEvent& event){return !event.isController()&&event.lane<fgl::numLanes;});
            } else {
                fgd::DrumSettings ds; ds.pattern=e.pattern>=0&&e.pattern<(int)fgd::drumPatterns().size()?e.pattern:fgd::randomPatternIndex(); ds.randomGenre=engineRow(s.genre);
                // One kit seed for all drum stems keeps kick, backbeat and hats coherent.
                ds.riffSeed=e.riffSeed?e.riffSeed:(clip.motifSeed?clip.motifSeed:mix(s.seed+313U)); ds.sectionVariation=mix(clip.seed+(std::uint32_t)si*977U);
                // the outro carries the groove of the section before it (the engine's variation for it could leave out the hats
                // and the percussion: the mix-out began with the kick alone); its parts then leave phrase by phrase
                if(type==Section::outro&&si>0&&si-1<t.clips.size()&&!t.freeTimeline)ds.sectionVariation=mix(t.clips[si-1].seed+(std::uint32_t)(si-1)*977U);
                ds.density=ps.riffDensity; ds.swing=ps.swing; ds.humanize=ps.humanize; ds.humanizeSeed=e.humanizeSeed?e.humanizeSeed:clip.seed;
                ds.tempo=s.bpm; ds.bassSpace=e.bassSpace; ds.fillEveryBars=e.fillEvery; ds.variationEvery=e.variationEvery; ds.fillStyle=(fgd::FillStyle)(e.fillStyle<0?(int)fgd::FillStyle::mix:std::min(e.fillStyle,fgd::numFillStyles-1));
                if(type==Section::buildup&&!profile.rollingBuild&&ds.fillStyle==fgd::FillStyle::mix&&e.pattern!=fgd::userPatternIndex()){
                    // The generic "mix" also selects snare/clap rolls. Organic
                    // lifts use small kit turnarounds, shared by all stems.
                    const fgd::FillStyle organic[]{fgd::FillStyle::hatLift,fgd::FillStyle::congaRun,fgd::FillStyle::rimShuffle,fgd::FillStyle::percBreak};
                    ds.fillStyle=organic[mix(clip.seed+(unsigned)si*977U)%std::size(organic)];
                }
                ds.velocity=e.velocity;ds.accentGroove=(float)e.accent;ds.genreFeel=e.genreFeel;ds.crashAfterFill=e.afterFill;ds.grooveBars=e.grooveBars;ds.segmentOrder=e.segments;
                ds.laneSwing[(size_t)(ti-4)]=(float)e.laneSwing[0];ds.laneShift[(size_t)(ti-4)]=(float)e.laneShift[0];
                if(e.midiNote>=0)ds.notes[(size_t)(ti-4)]=e.midiNote;
                if(mixing){ds.fillEveryBars=0;ds.variationEvery=0;ds.crashAfterFill=false;}
                // the outro's kit plays the groove of the section it follows (the final chorus's, not the verse's sparser one)
                const auto kitType=type==Section::outro&&si>0&&!t.freeTimeline&&(p.sections[si-1].type==Section::drop||p.sections[si-1].type==Section::main)?p.sections[si-1].type:rhythmType;
                auto all=fgd::GrooveEngine::renderArrangement(ds,{{(fgd::Section)kitType,renderBars,ds.sectionVariation,-1}});
                clip.notes=notesFrom(all,beats,[ti](const fgd::NoteEvent& e){return e.lane==ti-4;});
                // FILLS PHRASE THE SECTION: the engine filled every Nth bar the same way. The section is rendered with fills
                // twice as often and without any, and each bar takes its source: the section's last bar always fills; inside
                // the section the groove holds: a double phrase turns on its last two beats or a one-beat pickup, a phrase end on a pickup or
                // nothing, a half phrase nearly never. A fill announces a change, so it is kept for one. Drawn per song, section and bar, the same for every drum
                // stem; the crash after a fill comes with it.
                const int every=ds.fillEveryBars;
                if(!mixing&&period<=0&&every>=2&&renderBars>=4&&(type==Section::main||type==Section::drop||type==Section::breakdown)){
                    auto plainSettings=ds;plainSettings.fillEveryBars=0;plainSettings.crashAfterFill=false;auto denseSettings=ds;denseSettings.fillEveryBars=std::max(2,every/2);
                    const auto lane=[ti](const fgd::NoteEvent& e){return e.lane==ti-4;};
                    const auto plain=notesFrom(fgd::GrooveEngine::renderArrangement(plainSettings,{{(fgd::Section)rhythmType,renderBars,ds.sectionVariation,-1}}),beats,lane);
                    const auto dense=notesFrom(fgd::GrooveEngine::renderArrangement(denseSettings,{{(fgd::Section)rhythmType,renderBars,ds.sectionVariation,-1}}),beats,lane);
                    std::vector<double> fillFrom((size_t)renderBars,4.);   // per bar: the beat the fill starts on (4: no fill)
                    for(int b=0;b<renderBars;++b){const auto r=mix(s.seed^(0x243f6a88U+(std::uint32_t)si*0x85a308d3U+(std::uint32_t)b*0x13198a2eU))%100;
                        if(b==renderBars-1)fillFrom[(size_t)b]=0;
                        else if(ti==4)continue;   // the kick runs through the phrase: it stops for the section's own fill only
                        else if((b+1)%(2*every)==0)fillFrom[(size_t)b]=r<40?2.:r<85?3.:4.;
                        else if((b+1)%every==0)fillFrom[(size_t)b]=r<50?3.:4.;
                        else if(b>=every&&(b+1)%std::max(2,every/2)==0)fillFrom[(size_t)b]=r<88?4.:3.;}
                    std::vector<Note> out;
                    for(const auto& n:plain){const int b=std::clamp((int)std::floor((n.start+1./32.)/4.),0,renderBars-1);const double in=n.start-b*4.;if(in<fillFrom[(size_t)b]-1./32.)out.push_back(n);}
                    for(const auto& n:dense){const int b=std::clamp((int)std::floor((n.start+1./32.)/4.),0,renderBars-1);const double in=n.start-b*4.;
                        const bool fill=in>=fillFrom[(size_t)b]-1./32.,crash=b>0&&in<.125&&fillFrom[(size_t)b-1]<4.&&ds.crashAfterFill&&(b%std::max(2,every/2)==0);
                        if(fill||(crash&&!std::any_of(plain.begin(),plain.end(),[&](const Note& q){return std::abs(q.start-n.start)<.05&&q.pitch==n.pitch;})))out.push_back(n);}
                    if(!plain.empty()||!dense.empty())clip.notes=std::move(out);
                }
            }
            } // Vendor engines are used only when the dedicated generator declines.
            // The electronic drop already has its own snare turnaround and rest.
            const bool ownTurn=ti==5&&isElectronicGenre(s.genre)&&type==Section::drop;
            if(isDrumTrack(ti)&&!ownTurn&&e.pattern<0&&type!=Section::intro&&type!=Section::outro&&type!=Section::breakdown)ornamentDrumTake(clip,ti,beats);
            if(isDrumTrack(ti))for(auto& n:clip.notes){n.lane=ti-4;const int base=e.midiNote>=0?e.midiNote:fgd::defaultNote(ti-4);n.pitch=ti-4==(int)fgd::Lane::conga&&std::abs(n.pitch-(fgd::defaultNote(ti-4)))<=3?base+n.pitch-fgd::defaultNote(ti-4):base;}   /* congas: three drums around the lane note */
            // Some factory grooves include a snare turnaround every two bars
            // independently of the fill setting. Keep the first statement and
            // phrase endings. On repeats let the pulse or the riff answer it.
            if(ti==5&&isElectronicGenre(s.genre)&&type==Section::drop&&period<=0&&
               renderBars>=4&&e.pattern!=fgd::userPatternIndex()){
                const auto tailBar=[renderBars](const Note& n){
                    const auto step=std::lround(n.start*4);
                    const int pos=int(step%16);
                    return pos>=10&&pos!=12&&step/16<renderBars-1 ? int(step/16) : -1;
                };
                std::vector<int> hits((size_t)renderBars);
                for(const auto& n:clip.notes){
                    const int bar=tailBar(n);
                    if(bar>=0)++hits[(size_t)bar];
                }
                bool first=true;
                for(int bar=0;bar<renderBars;++bar){
                    if(hits[(size_t)bar]<3)continue;
                    if(first||(e.fillEvery>0&&(bar+1)%e.fillEvery==0))hits[(size_t)bar]=0;
                    first=false;
                }
                const bool electro=s.genre==(int)Genre::electroHouse;
                clip.notes.erase(std::remove_if(clip.notes.begin(),clip.notes.end(),[&](const Note& n){
                    const int bar=tailBar(n);
                    return bar>=0&&hits[(size_t)bar]>=3&&(!electro||n.start<4.*(bar+1)-.375);
                }),clip.notes.end());
            }
            shapeBandRoles(clip,p,ti,guide);
            shapeMixSection(clip,s.seed,s.genre,ti,type,renderBars);
            if(ti==2&&(!isElectronicGenre(s.genre)||manualPart)&&ps.strings!=sgk::StringsMode::off&&clip.notes.empty()){
                auto held=ps;held.strings=sgk::StringsMode::pad;
                auto bed=sgk::GrooveEngine::renderArrangement(held,{{held.section,harmonicBars,clip.seed,-1}});
                clip.notes=harmonicNotes(bed,[](const sgk::NoteEvent& e){return e.part==sgk::Part::strings;});
                shapeMixSection(clip,s.seed,s.genre,ti,type,renderBars);
            }
            if(p.settings.grooveEnabled)for(auto& n:clip.notes){const int slot=((int)std::llround(n.start*4)%16+16)%16;n.start=std::max(0.,n.start+p.settings.grooveOffsets[(size_t)slot]);n.velocity=std::clamp((int)std::lround(n.velocity*p.settings.grooveAccents[(size_t)slot]),1,127);}
            if(ti==0||ti==2||ti==3)fitSustainedTensions(clip,p,guide,p.clipStart(ti,(int)si),period);
            if(guide>=0&&guide<(int)p.sections.size()&&p.sections[(size_t)guide].energy>=0){const double v=energyVelocity(p.sections[(size_t)guide].energy);for(auto& n:clip.notes)n.velocity=bandLevel(n.velocity*v,ti);}
            if(ti==1&&e.pattern<0&&!isElectronicGenre(s.genre))bassApproach(clip,p,p.clipStart(ti,(int)si),beats);
            if(ti==0&&e.pattern<0){pianoMotif(clip,p,beats,!t.freeTimeline&&beats>=32.&&period<=0&&(type==Section::main||type==Section::drop));pianoTake(clip,p,beats);}
            if(ti==2&&e.pattern<0&&!isElectronicGenre(s.genre)){chordTake(clip,0x51a77e55U,beats,false);const int sm=s.stringsMode;if(sm>=(int)sgk::StringsMode::pad&&sm<=(int)sgk::StringsMode::widePad)padRhythm(clip,(int)(mix(s.seed^0x7f4a7c15U)%5),beats);}   // string pads: each take its own voicing and restrike (no anticipation: a pad holds its chord)
            clip.takeSource=0;
            if(ti==3&&e.pattern<0&&s.genre==latinHouseGenre&&!p.settings.guitarLead){
                auto partner=[&](int index)->const Clip*{
                    const auto& other=p.tracks[index];
                    if(type!=Section::drop||period>0||t.freeTimeline||other.freeTimeline||other.mute||si>=other.clips.size())return nullptr;
                    const auto& part=other.clips[si];
                    return part.loopLength>0||part.audioOffset>=0?nullptr:&part;
                };
                if(partner(0)||partner(1))clip.takeSource=(engineOutput(clip.notes)^(std::uint64_t(e.humanizeSeed)<<32)^std::uint64_t(std::llround(takeFeel(e.swing,clip.feel[1],s.swing)*1000.)))|1U;
                latinMontuno(clip,beats,.25/3.*takeFeel(e.swing,clip.feel[1],s.swing),partner(0),partner(1));
                shapeMixSection(clip,s.seed,s.genre,ti,type,renderBars);   // the montuno's anticipations stay inside the mix window
            }
            if(t.engine.humanizeSeed && (ti!=leadTrack || period>0 || e.pattern>=0 || isElectronicGenre(p.settings.genre)) && (!isDrumTrack(ti)||isElectronicGenre(p.settings.genre)))applyFeelSeed(clip,t.engine.humanizeSeed,takeFeel(t.engine.humanize,clip.feel[2],p.settings.humanize));
            if(ti==2){varyStringsTake(clip);clip.stringsStyleAtGeneration=s.stringsMode;}
            if((ti!=0&&ti!=2&&ti!=3&&ti!=leadTrack)||period>0)livePerformance(clip,p,ti,beats,p.clipStart(ti,(int)si));   // band loops: the passes leave them as written
            tidyNotes(clip,beats);if(ti==leadTrack)monophonicLead(clip);
            if(period>0){clip.loopSource=clip.notes;if(!rebuildClipLoop(clip,duration))throw std::length_error("Generated loop exceeds the note limit");}
        }
    }
}
// One part at a time, those that are listened to first: the bass, the pad and the lead, then the guitar, then the keys, then everyone else.
std::vector<int> listeningOrder(const Project& p){
    std::vector<int> order;for(int ti:{1,2,leadTrack,3,0})if(ti<(int)p.tracks.size())order.push_back(ti);
    for(int ti=0;ti<(int)p.tracks.size();++ti)if(std::find(order.begin(),order.end(),ti)==order.end())order.push_back(ti);return order;
}
void applyInstrumentChange(Project& p,int track,bool harmony) {
    p.normalise();
    if(!harmony){
        if(track<0||track>=(int)p.tracks.size()||!hasGenerator(p.tracks[(size_t)track]))return;
        if(p.tracks[(size_t)track].locked||p.tracks[(size_t)track].clips.empty())return;
        generate(p,Scope::track,track,0,0);
        return;
    }
    // The chorus, the breaks and the lifts answer the main progression: their automatic chords follow the new
    // one (they kept the old chords, so a chord change left First break, chorus, Lift and Closing return as they
    // were). Sections whose chords were set by hand, or fitted to a vocal or an audio take, keep them.
    {const bool harmonyLocked=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return isHarmonicTrack(t.kind)&&std::any_of(t.clips.begin(),t.clips.end(),[&](const Clip& c){return (t.locked||c.locked)&&!c.notes.empty();});});
     if(!harmonyLocked)sectionHarmonies(p,p.settings.seed);}
    for(int ti:listeningOrder(p)){
        const auto& t=p.tracks[(size_t)ti];
        if(!(ti==track&&hasGenerator(t))&&!(isHarmonicTrack(ti)||t.vocalChops||t.part>0))continue;
        if(t.locked||t.clips.empty())continue;
        generate(p,Scope::track,ti,0,0);
    }
}
void applyGlobalFeel(Project& p,unsigned parameters){
    if(!(parameters&(densityFeel|swingFeel|humanizeFeel)))return;
    p.normalise();
    for(auto& t:p.tracks){
        if(!hasGenerator(t)||t.locked||std::none_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return !c.locked;}))continue;
        if(parameters&densityFeel)t.engine.density=-1;
        if(parameters&swingFeel)t.engine.swing=-1;
        if(parameters&humanizeFeel)t.engine.humanize=-1;
        for(auto& c:t.clips)if(!c.locked){if(parameters&densityFeel)c.feel[0]=-1;if(parameters&swingFeel)c.feel[1]=-1;if(parameters&humanizeFeel)c.feel[2]=-1;}
    }
    // Apply the existing takes once; no new form, harmony, tempo or automation.
    std::array<std::vector<std::vector<Note>>,4> shaped;{const int bandTracks[4]{2,3,leadTrack,0};for(int k=0;k<4;++k)if(bandTracks[k]<(int)p.tracks.size())for(const auto& c:p.tracks[(size_t)bandTracks[k]].clips)shaped[(size_t)k].push_back(c.notes);}
    generateNotes(p,Scope::song,0,0,0);verseDrumRoom(p,Scope::song,0,0,-1,false);generateVocalChops(p,Scope::song,0,0,0);addSectionCrashes(p,Scope::song,0,0);transitionMacros(p,Scope::song,0,0);shapeBuildups(p,Scope::song,0,0);preDropRisers(p,Scope::song,0,0);drummerFeel(p,Scope::song,0,0);playedDrums(p,Scope::song,0,0);latinBell(p,Scope::song,0,0,-1);finalDropLayer(p,Scope::song,0,0,-1);liftLayers(p,Scope::song,0,0,-1);drummerHat(p,Scope::song,0,0,-1);drummerSnare(p,Scope::song,0,0,-1);afroClap(p,Scope::song,0,0,-1);afroRim(p,Scope::song,0,0,-1);hatExchange(p,Scope::song,0,0,-1);playedBand(p,Scope::song,0,0);energyCurve(p,Scope::song,0,0);applyDropGaps(p,Scope::song,0,0);std::set<std::pair<int,int>> given;bandPasses(p,[](int,int){return true;},[](int,int){return true;},&shaped,&given);rhythmSection(p,Scope::song,0,0);bandTransitions(p,Scope::song,0,0,-1,shaped);overlapSectionChanges(p,Scope::song,0,0);bandListens(p,Scope::song,0,0,-1,given);generateParts(p,Scope::song,0,0);verseDrumRoom(p,Scope::song,0,0,-1,true);steadyKick(p,Scope::song,0,0,-1);lateKick(p,Scope::song,0,0,-1);
}
// Compare the written rhythm and intervals, ignoring key, velocity and feel.
// Only the explicit New Take command searches for an alternative. Replaying a
// saved seed and applying settings still run exactly once.
static std::vector<int> takeSignature(const Project& p,Scope scope,int track,int section){
    std::vector<int> result;
    for(int ti:{0,1,3,leadTrack}){
        if(ti>=(int)p.tracks.size()||((scope==Scope::track||scope==Scope::clip)&&ti!=track))continue;
        const auto& t=p.tracks[ti];
        if(t.locked)continue;
        int anchor=-1;
        for(int i=0;i<(int)t.clips.size();++i){
            if(scope==Scope::clip&&i!=section)continue;
            if(scope==Scope::section&&p.sectionAtBeat(p.clipStart(ti,i)+.01)!=section)continue;
            const auto& c=t.clips[i];
            if(c.locked||c.notes.empty())continue;
            result.insert(result.end(),{-999,ti,i});
            for(const auto& n:c.notes){
                if(n.articulationKey)continue;
                if(anchor<0)anchor=n.pitch;
                result.push_back((int)std::lround(n.start*4));
                result.push_back(n.pitch-anchor);
            }
        }
    }
    return result;
}

void generateNewTake(Project& p,Scope scope,int track,int section,std::uint32_t seed){
    const auto previous=takeSignature(p,scope,track,section);
    if(!seed||previous.empty()){generate(p,scope,track,section,seed);return;}
    for(unsigned attempt=0;attempt<4;++attempt){
        auto candidate=p;
        const auto next=attempt?(mix(seed+attempt*0x9e3779b9U)|1U):seed;
        generate(candidate,scope,track,section,next);
        if(takeSignature(candidate,scope,track,section)!=previous){
            p=std::move(candidate);
            return;
        }
    }
    // A constrained part may have no alternative. Preserve the requested
    // take and its automation rather than applying the last search seed.
    generate(p,scope,track,section,seed);
}

bool regenerateClip(Project& p,int track,int clip,std::uint32_t seed) {
    if(track<0||track>=(int)p.tracks.size()||!hasGenerator(p.tracks[(size_t)track]))return false;
    auto& t=p.tracks[(size_t)track];
    if(t.locked||clip<0||clip>=(int)t.clips.size()||t.clips[(size_t)clip].locked)return false;
    prepareGenerationFeel(p,Scope::clip,track,clip,seed);
    auto& c=t.clips[(size_t)clip];
    // Keep the selected motif and explicit pattern while varying the performance
    // and the genre-based feel shown by the main controls.
    auto next=mix(seed^(c.seed*2654435761U)^((std::uint32_t)clip*977U));
    if(next==c.seed||next<=1)next=c.seed+2;
    const double selectionEnd=p.clipStart(track,clip)+p.clipLength(track,clip);
    c.seed=next;
    // The bass engine plays its line from the take: a new seed alone changed only the humanisation,
    // so REGENERATE on a bass clip gave the same notes. It also develops the figure (same groove and
    // anchors, other tones and pickups), unless a riff is pinned in the panel.
    if(track==1&&t.engine.pattern<0&&!t.engine.riffSeed)c.motifSeed=mix(next^0x51a7c0deU)|1U;
    // the lead's hook comes from the take's motif: a regenerated lead clip asks for a new idea, so it gets its own
    // (a drop's take keeps the idea when other drops sing the same hook: the hook is the song's, one chorus
    // regenerated plays it another way instead of singing another tune than the other choruses)
    bool sharedHook=false;{const int si=p.sectionAtBeat(p.clipStart(track,clip)+.01);if(track==leadTrack&&si>=0&&p.sections[(size_t)si].type==Section::drop)for(int k=0;k<(int)t.clips.size();++k){if(k==clip)continue;const int sk=p.sectionAtBeat(p.clipStart(track,k)+.01);sharedHook=sharedHook||(sk>=0&&p.sections[(size_t)sk].type==Section::drop&&!t.clips[(size_t)k].notes.empty());}}
    if(track==leadTrack&&t.engine.pattern<0&&!t.engine.riffSeed&&!sharedHook)c.motifSeed=mix(next^0x1ead5eedU)|1U;
    generate(p,Scope::clip,track,clip,0);
    if(p.settings.randomAutomation)randomiseAutomationRange(p,Scope::clip,track,clip,next,-1,selectionEnd);
    return true;
}
namespace {
struct AutomationDice {
    std::uint32_t state;
    explicit AutomationDice(std::uint32_t seed):state(mix(seed^0x9e3779b9U)){if(!state)state=1;}
    double next(){state^=state<<13;state^=state>>17;state^=state<<5;return (state&0xffffff)/16777216.;}
    double between(double a,double b){return a+(b-a)*next();}
    bool chance(double p){return next()<p;}
};
// Which tracks move: the harmony and the percussion that colours the groove. Kick, bass,
// snare and clap keep the floor (they stay where they are).
bool volumeMoves(int ti){return ti==0||ti==2||ti==3||ti==leadTrack||ti==8||ti==9||ti==11||ti==12||ti==13;}
bool panMoves(int ti){return ti==2||ti==3||ti==leadTrack||ti==9||ti==11||ti==12||ti==13||ti==14;}
// Movement for a plugin parameter over [a,b]: every roll draws the figure itself (LFO, ramp,
// steps, saw, random walk, swell, gate), then its rate, depth, centre and direction, so two
// rolls of the same lane differ in kind and not only in amount.
void pluginFigure(std::vector<VolumePoint>& add,AutomationDice& dice,double a,double b,double neutral,double tick){
    const double depth=dice.between(.12,.4),centre=std::clamp(neutral+dice.between(-.12,.12),depth,1.-depth);
    const auto lo=centre-depth,hi=centre+depth;const bool up=dice.chance(.5);
    static constexpr double rates[]{2,4,8,16};const double rate=rates[(int)(dice.next()*4)%4];
    const auto value=[](double v){return std::clamp(v,0.,1.);};
    switch((int)(dice.next()*7)%7){
    case 0:{bool high=up;const double bend=dice.between(-.5,.5);for(double x=a;x<b-1e-9;x+=rate*.5){add.push_back({x,value(high?hi:lo),high?bend:-bend});high=!high;}break;}            // triangle / sine-like LFO
    case 1:add.push_back({a,value(up?lo:hi),dice.between(-.7,.7)});add.push_back({b-tick,value(up?hi:lo),0});break;                                                       // one ramp across the part
    case 2:{double last=-1;for(double x=a;x<b-1e-9;x+=rate){double v=dice.between(lo,hi);if(std::abs(v-last)<depth*.3)v=v>centre?lo:hi;if(x>a)add.push_back({x-tick,value(last),0});add.push_back({x,value(v),0});last=v;}break;} // sample and hold
    case 3:for(double x=a;x<b-1e-9;x+=rate){add.push_back({x,value(up?lo:hi),dice.between(-.3,.6)});add.push_back({std::min(b,x+rate)-tick,value(up?hi:lo),0});}break;       // saw
    case 4:{double v=centre;for(double x=a;x<b-1e-9;x+=rate*.5){v=std::clamp(v+dice.between(-depth,depth),lo,hi);add.push_back({x,value(v),dice.between(-.4,.4)});}break;}        // random walk
    case 5:{const double peak=a+(b-a)*dice.between(.3,.8);add.push_back({a,value(up?lo:hi),dice.between(.2,.7)});add.push_back({peak,value(up?hi:lo),dice.between(-.7,-.2)});add.push_back({b-tick,value(up?lo:hi),0});break;} // swell
    default:{const double step=std::min(rate,4.)*.5,duty=dice.between(.3,.7);for(double x=a;x<b-1e-9;x+=step){add.push_back({x,value(hi),0});add.push_back({x+step*duty-tick,value(hi),0});add.push_back({x+step*duty,value(lo),0});add.push_back({std::min(b,x+step)-tick,value(lo),0});}break;} // gate
    }
    add.push_back({b,neutral,0});
}
}
static void randomiseAutomationRange(Project& p,Scope scope,int track,int index,std::uint32_t seed,int onlyLane,double clipEnd){
    p.normalise();
    if(track<0||track>=(int)p.tracks.size())return;
    double from=0,to=p.length();
    if(scope==Scope::section){if(index<0||index>=(int)p.sections.size())return;from=p.sectionStart(index);to=p.sectionStart(index+1);}
    if(scope==Scope::clip){const auto& clips=p.tracks[(size_t)track].clips;if(index<0||index>=(int)clips.size())return;from=p.clipStart(track,index);to=clipEnd>=0?clipEnd:from+p.clipLength(track,index);}
    if(to-from<1./960.)return;
    const double tick=1./16.;
    for(int ti=0;ti<(int)p.tracks.size();++ti){
        if(isManualTrack(ti)&&(scope==Scope::song||scope==Scope::section))continue;
        if((scope==Scope::track||scope==Scope::clip)&&ti!=track)continue;
        auto& t=p.tracks[(size_t)ti];if(t.locked)continue;
        if(scope==Scope::clip&&t.clips[(size_t)index].locked)continue;
        if(scope==Scope::section){const int at=p.clipAtBeat(ti,from);if(at>=0&&t.clips[(size_t)at].locked)continue;}
        // Every lane this track automates: kind 0 volume, 1 pan, 2 + k plugin lane k.
        for(int kind=0;kind<2+(int)t.parameters.size();++kind){
            if(onlyLane>=0&&kind!=onlyLane)continue;
            const bool asked=onlyLane>=0&&scope!=Scope::song;   // a lane's own dice moves it even on another track
            if(kind==0&&!volumeMoves(ti)&&!asked)continue;
            if(kind==1&&!panMoves(ti)&&!asked)continue;
            auto& env=kind==0?t.volume:kind==1?t.panAutomation:t.parameters[(size_t)(kind-2)].curve;
            if(env.locked)continue;
            if(kind>=2&&t.parameters[(size_t)(kind-2)].generatedTone){
                if(onlyLane<0)continue; // an owned envelope is rebuilt from the current sections below
                t.parameters[(size_t)(kind-2)].generatedTone=false;
            }
            const double neutral=kind==0?1.:kind==1?automationFromPan(t.pan):(env.points.empty()?.5:env.points.front().value);   // a plugin lane rests where it starts
            auto& points=env.points;
            if(points.empty())points={{0,neutral,0},{p.length(),neutral,0}};
            points.erase(std::remove_if(points.begin(),points.end(),[&](const VolumePoint& v){return v.beat>=from&&v.beat<to;}),points.end());
            std::vector<VolumePoint> add{{from,neutral,0}};
            double start=0;
            for(size_t si=0;si<p.sections.size();++si){
                const auto& section=p.sections[si];const double s0=start,s1=start+section.bars*4.;start=s1;
                const double a=std::max(s0,from),b=std::min(s1,to);if(b-a<1.)continue;
                AutomationDice dice(seed^mix((std::uint32_t)ti*7919U+(std::uint32_t)si*104729U+(std::uint32_t)kind*31U+1U));
                const double length=b-a;
                // Each section starts from the lane's resting value (held up to its first beat),
                // so a section without movement stays flat and a riser never leaks backwards.
                if(a-1./64.>from+1e-9)add.push_back({a-1./64.,neutral,0});
                add.push_back({a,neutral,0});
                switch(section.type){
                case Section::buildup:
                    if(kind==0){}   // the volume holds through the lift: no riser from 0.72 (it sounded like a fader); the energy drops with the arrangement
                    else if(kind==1){const double side=dice.chance(.5)?1:-1,width=dice.between(.12,.3);add.push_back({a,neutral,.2});add.push_back({b-tick,std::clamp(neutral+side*width,0.,1.),0});add.push_back({b,neutral,0});} // it opens up
                    else{const double low=dice.between(.08,.3),high=dice.between(.82,1.);const int contour=(int)(dice.next()*3)%3;
                        if(contour==2&&length>=8){const int steps=length>=16?8:4;for(int k=0;k<steps;++k){const double x=a+length*k/steps,v=low+(high-low)*k/(steps-1.);if(k)add.push_back({x-tick,low+(high-low)*(k-1)/(steps-1.),0});add.push_back({x,v,0});}add.push_back({b-tick,high,0});}
                        else{add.push_back({a,low,contour==0?dice.between(-.2,.2):dice.between(.4,.8)});add.push_back({b-tick,high,0});}
                        add.push_back({b,neutral,0});}             // the filter sweep: straight, exponential or stepped
                    break;
                case Section::breakdown:
                    if(kind==0&&(ti==0||ti==2)){add.push_back({a,dice.between(.88,.95),.3});add.push_back({a+length*.5,dice.between(1.02,1.08),-.3});add.push_back({b-tick,dice.between(.94,1.),0});add.push_back({b,1,0});}
                    else if(kind==1&&(asked||dice.chance(.7))){const double width=dice.between(.08,.22);for(double x=a;x<b-1e-9;x+=8){const bool left=std::fmod((x-a)/8,2.)<.5;add.push_back({x,std::clamp(neutral+(left?-width:width),0.,1.),dice.between(-.3,.3)});}add.push_back({b,neutral,0});}
                    else if(kind>=2&&(asked||dice.chance(.8)))pluginFigure(add,dice,a,b,neutral,tick);
                    break;
                case Section::main:
                case Section::drop:
                    if(kind==0&&(asked||dice.chance(.5))){const double depth=dice.between(.04,.09);for(double x=a;x<b-1e-9;x+=8){add.push_back({x,1,.4});if(x+4<b)add.push_back({x+4,1-depth,-.4});}add.push_back({b,1,0});}
                    else if(kind==1&&(asked||dice.chance(.55))){const double width=dice.between(.06,.18),bar=dice.chance(.5)?4.:8.;for(double x=a;x<b-1e-9;x+=bar){const bool left=std::fmod((x-a)/bar,2.)<.5;add.push_back({x,std::clamp(neutral+(left?-width:width),0.,1.),dice.between(-.4,.4)});}add.push_back({b,neutral,0});}
                    else if(kind>=2&&(asked||dice.chance(.65)))pluginFigure(add,dice,a,b,neutral,tick);
                    break;
                default: if(kind>=2&&asked)pluginFigure(add,dice,a,b,neutral,tick);break;   // intro and outro: no fades; a plugin lane moves only when its own dice is rolled
                }
            }
            // What follows the range keeps its own first point; without one the lane comes back to neutral.
            const bool following=std::any_of(points.begin(),points.end(),[&](const VolumePoint& v){return std::abs(v.beat-to)<1./960.;});
            if(!following&&to<p.length())add.push_back({to,neutral,0});
            for(auto v:add){v.beat=std::clamp(v.beat,from,to);if(following&&v.beat>to-1./960.)continue;points.push_back(v);}
            env.enabled=true;env.normalise(p.length(),kind==0?2.:1.);
        }
    }
}
void randomiseAutomation(Project& p,Scope scope,int track,int index,std::uint32_t seed,int onlyLane){randomiseAutomationRange(p,scope,track,index,seed,onlyLane,-1.);}
// Articulation profiles for hosted instruments (library-agnostic conventions):
// 1 the mod wheel (CC1, the modulation lane) follows the part's dynamics half-bar by half-bar;
// 2 keyswitches: C0 before a run of long notes, C#0 before short ones (chank, staccato);
// 3 legato: in a single line each note overlaps the next by a 32nd when the gap is small.
void applyArticulation(Project& p,int track,int ci){
    if(track<0||track>=(int)p.tracks.size())return;auto& t=p.tracks[(size_t)track];if(t.instrument!="plugin"||ci<0||ci>=(int)t.clips.size())return;
    auto& c=t.clips[(size_t)ci];if(t.locked||c.locked||c.notes.empty())return;const double length=p.clipLength(track,ci);
    constexpr int keyLong=24,keyShort=25;constexpr double tick=1./32.;
    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[](const Note& n){return n.articulationKey;}),c.notes.end());
    if(t.articulation==1&&!c.expression[1].locked){auto& lane=c.expression[1];lane.enabled=true;lane.points.clear();   // a CC1 curve you locked is kept
        for(double at=0;at<length;at+=2){double sum=0;int count=0;for(const auto& n:c.notes)if(n.start>=at&&n.start<at+2){sum+=n.velocity;++count;}
            const double value=count?std::clamp(sum/count/127.*1.15,.2,1.):(lane.points.empty()?.5:lane.points.back().value);lane.points.push_back({at,value,0});}}
    else if(t.articulation==2){std::vector<Note> keys;int state=-1;
        for(const auto& n:c.notes){const int want=n.length<=.3?keyShort:keyLong;if(want==state)continue;state=want;Note k=n;k.pitch=want;k.velocity=100;k.start=std::max(0.,n.start-tick);k.length=tick;k.articulationKey=true;keys.push_back(k);}
        c.notes.insert(c.notes.end(),keys.begin(),keys.end());}
    else if(t.articulation==3){std::stable_sort(c.notes.begin(),c.notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});
        for(size_t i=0;i+1<c.notes.size();++i){auto& n=c.notes[i];const auto& next=c.notes[i+1];if(next.start-n.start<1./16.)continue;   // chords stay as they are
            const double gap=next.start-(n.start+n.length);if(gap>=0&&gap<.5)n.length=next.start-n.start+tick;}}
    tidyNotes(c,length);
}
bool setTrackArticulation(Project& p,int track,int profile){
    if(track<0||track>=(int)p.tracks.size()||profile<0||profile>3)return false;
    auto& t=p.tracks[(size_t)track];
    if(t.locked||t.instrument!="plugin"||t.articulation==profile)return false;
    const int before=t.articulation;t.articulation=profile;
    for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(c.locked)continue;
        if(before==1&&profile!=1&&!c.expression[1].locked)c.expression[1]={};
        applyArticulation(p,track,(int)ci);
    }
    return true;
}
void tidyNotes(Clip& c,double beats) {
    constexpr double tick=1./960.;
    c.notes.erase(std::remove_if(c.notes.begin(),c.notes.end(),[beats,tick](const Note& n){return !std::isfinite(n.start)||!std::isfinite(n.length)||n.start>beats-tick||n.length<=0||n.pitch<0||n.pitch>127||n.velocity<1||n.velocity>127;}),c.notes.end());
    for(auto& n:c.notes) {n.start=std::max(0.0,n.start);n.length=std::min(std::max(tick,n.length),beats-n.start);n.lane=std::clamp(n.lane,0,12);}
    std::stable_sort(c.notes.begin(),c.notes.end(),byStartPitch);
    // One MIDI channel per instrument: coalesce simultaneous guitar-string hits
    // and close retriggered pitches so a later note-off cannot cut the next note.
    std::vector<Note> clean;clean.reserve(c.notes.size());std::array<int,128> last;last.fill(-1);
    for(auto n:c.notes){int index=last[(size_t)n.pitch];if(index>=0){auto& prev=clean[(size_t)index];if(n.start-prev.start<tick){prev.length=std::max(prev.length,n.start+n.length-prev.start);prev.velocity=std::max(prev.velocity,n.velocity);prev.articulationKey=prev.articulationKey&&n.articulationKey;continue;}if(prev.start+prev.length>n.start)prev.length=n.start-prev.start;}
        last[(size_t)n.pitch]=(int)clean.size();clean.push_back(n);}
    c.notes=std::move(clean);
}
void transpose(Clip& c,int semitones) {if(semitones==0)return;for(const auto& n:c.notes){const int pitch=n.pitch+semitones;if(pitch<0||pitch>127)return;}for(auto& n:c.notes)n.pitch+=semitones;}
void quantise(Clip& c,double grid,double strength,double limit) {
    if(!std::isfinite(grid)||grid<=0)return;
    strength=std::clamp(strength,0.0,1.0);
    const bool bounded=std::isfinite(limit)&&limit>0;constexpr double tick=1./960.;
    for(auto& n:c.notes){
        if(!std::isfinite(n.start)||!std::isfinite(n.length))continue;
        const double end=n.start+n.length;
        n.start+=(std::round(n.start/grid)*grid-n.start)*strength;
        double newEnd=end+(std::round(end/grid)*grid-end)*strength;
        if(newEnd<n.start+tick)newEnd=n.start+tick;
        n.length=newEnd-n.start;
        if(bounded){
            if(n.start<0)n.start=0;
            if(n.start>limit-tick)n.start=std::max(0.0,std::floor((limit-tick)/grid)*grid);
            if(n.start+n.length>limit)n.length=std::max(tick,limit-n.start);
        }
    }
}
void humanize(Clip& c,double amount,std::uint32_t seed,double beats) {
    if(!std::isfinite(amount)||amount<=0||!std::isfinite(beats)||beats<=0)return;
    amount=std::clamp(amount,0.0,1.0);constexpr double tick=1./960.;
    for(size_t i=0;i<c.notes.size();++i){
        auto& n=c.notes[i];if(!std::isfinite(n.start)||!std::isfinite(n.length))continue;
        const auto h=mix(seed+(std::uint32_t)i*977u+(std::uint32_t)n.pitch*13u);
        const double u=(h&65535)/65535.0;
        n.start=std::clamp(n.start+(u*2-1)*amount*0.04,0.0,std::max(0.0,beats-tick));
        n.velocity=std::clamp(n.velocity+(int)std::lround((((int)((h>>16)&255)-128)/128.0)*amount*18),1,127);
        if(n.start+n.length>beats)n.length=std::max(tick,beats-n.start);
    }
}
std::vector<TimedEvent> events(const Project& p,int onlyTrack) {
    std::vector<TimedEvent> out;
    for(size_t ti=0;ti<p.tracks.size();++ti) {
        int expressionSent=-1;size_t expressionIndex=0;
        auto expression=[&](double beat,int value){if(value==expressionSent)return;
            if(expressionSent>=0&&out[expressionIndex].beat==beat)out[expressionIndex].velocity=value;
            else{expressionIndex=out.size();out.push_back({beat,(int)ti,11,value,0,11});}expressionSent=value;};
        if(onlyTrack>=0&&(int)ti!=onlyTrack)continue;
        const auto& t=p.tracks[ti];
        double occupied=0,sectionBegin=0;
        for(size_t si=0;si<t.clips.size();++si) {
            // Running section start instead of the O(n) clipStart for section-aligned clips.
            const double begin=t.freeTimeline?t.clips[si].position:sectionBegin,end=p.clipLength((int)ti,(int)si),from=std::max(0.,occupied-begin);
            if(si<p.sections.size())sectionBegin+=p.sections[si].bars*4.0;
            occupied=std::max(occupied,begin+end);if(from>=end)continue;
            if(ti==0&&t.engine.pedalCC&&!t.clips[si].notes.empty()){
                const double chord=resolveSectionHarmony(p,t.freeTimeline?p.sectionAtBeat(begin):(int)si).chordSteps*.25;
                for(double at=0;at<end;at+=chord){if(at<from)continue;out.push_back({begin+at,(int)ti,64,0,0,64});out.push_back({begin+at+.02,(int)ti,64,127,0,64});}
                auto level=[](double){return 127;};   // full expression everywhere: a lift lowers the energy, never the level (the build-up ramped CC11 from 60)
                if(from>0){out.push_back({begin+from,(int)ti,64,0,0,64});expression(begin+from,level(from));}
                for(double at=0;at<end;at+=.25){if(at<from)continue;expression(begin+at,level(at));}
                out.push_back({begin+end,(int)ti,64,0,0,64});expression(begin+end,127);
            }
            const auto& controlClip=t.clips[si];for(int lane=0;lane<3;++lane){const auto& curve=controlClip.expression[(size_t)lane];if(!curve.active())continue;const int controller=lane==0?64:lane==1?1:128;int previous=-1;for(double at=from,step=std::max(1./64.,(end-from)/16384.);at<end;at+=step){const int value=lane==0?(curve.valueAt(at)>=.5?127:0):(int)std::lround(curve.valueAt(at)*(lane==2?16383:127));if(value!=previous){out.push_back({begin+at,(int)ti,controller,value,0,controller});previous=value;}}for(const auto& point:curve.points)if(point.beat>=from&&point.beat<end){const int value=lane==0?(point.value>=.5?127:0):(int)std::lround(point.value*(lane==2?16383:127));out.push_back({begin+point.beat,(int)ti,controller,value,0,controller});}out.push_back({begin+end,(int)ti,controller,lane==2?8192:0,0,controller});}
            for(const auto& n:t.clips[si].notes) {
                if(n.start>=end||n.start+n.length<=from)continue;
                TimedEvent on{begin+std::max(from,n.start),(int)ti,n.pitch,n.velocity,n.lane};
                const auto& clip=t.clips[si];if(clip.audioOffset>=0){const double secondsPerBeat=clip.audioDuration/std::max(1e-9,end);on.audioOffset=clip.audioOffset+std::max(from,n.start)*secondsPerBeat;on.audioBeats=std::min(end,n.start+n.length)-std::max(from,n.start);on.audioDuration=on.audioBeats*secondsPerBeat;}
                on.reverse=n.reverse;if(n.reverse&&on.audioOffset<0){on.audioOffset=0;const double noteBeats=std::min(end,n.start+n.length)-std::max(from,n.start);on.audioDuration=std::max(1e-4,p.secondsAt(on.beat+noteBeats)-p.secondsAt(on.beat));on.audioBeats=noteBeats;}on.fadeIn=t.clips[si].clipFadeIn;on.fadeOut=t.clips[si].clipFadeOut;out.push_back(on);
                out.push_back({begin+std::min(end,n.start+n.length),(int)ti,n.pitch,0,n.lane});
            }
        }
    }
    // The bass locks to the kick as it is played and exported (the notes in the project stay as written, so the
    // band generated around them is unchanged): a bass attack 0-25 ms after a kick is played with it, not as a
    // flam in the low end; the note keeps its end.
    // A muted kick pulls nothing; the bass's own schedule (one track rebuilt after an edit) reads the kicks too.
    if((int)p.tracks.size()>4&&!p.tracks[1].mute&&!p.tracks[4].mute&&(onlyTrack<0||onlyTrack==1)){std::vector<double> kicks;
        if(onlyTrack<0){for(const auto& e:out)if(e.track==4&&e.velocity>0&&e.controller<0)kicks.push_back(e.beat);}
        else for(const auto& e:events(p,4))if(e.track==4&&e.velocity>0&&e.controller<0)kicks.push_back(e.beat);
        std::stable_sort(kicks.begin(),kicks.end());
        if(!kicks.empty())for(auto& e:out)if(e.track==1&&e.velocity>0&&e.controller<0&&e.audioOffset<0){auto it=std::upper_bound(kicks.begin(),kicks.end(),e.beat);if(it!=kicks.begin()){const double k=*(it-1);
            const double window=.025*p.bpmAt(k)/60.;   /* 25 ms at the tempo where the kick plays (MASTER TEMPO lane) */
            if(e.beat-k>1e-6&&e.beat-k<=window)e.beat=k;}}}
    std::stable_sort(out.begin(),out.end(),[](const TimedEvent& a,const TimedEvent& b){if(a.beat!=b.beat)return a.beat<b.beat;if((a.controller>=0)!=(b.controller>=0))return a.controller>=0;return a.velocity<b.velocity;});return out;
}
}
