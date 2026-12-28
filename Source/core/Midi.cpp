// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Project.h"
#include "../../ThirdParty/fasegroovepiano/Source/engine/Theory.h"
#include <cmath>
#include <stdexcept>
#include <utility>
namespace fga {
namespace {
using Bytes=std::vector<std::uint8_t>;
void be(Bytes& out,std::uint32_t x,int bytes){for(int i=bytes-1;i>=0;--i)out.push_back((std::uint8_t)(x>>(i*8)));}
void variable(Bytes& out,std::uint32_t value){std::uint8_t b[4];int i=0;b[i++]=(std::uint8_t)(value&127);while((value>>=7)&&i<4)b[i++]=(std::uint8_t)((value&127)|128);while(i)out.push_back(b[--i]);}
void meta(Bytes& out,std::uint32_t delta,int type,const Bytes& bytes){variable(out,delta);out.push_back(255);out.push_back((std::uint8_t)type);variable(out,(std::uint32_t)bytes.size());out.insert(out.end(),bytes.begin(),bytes.end());}
void text(Bytes& out,std::uint32_t delta,int type,const std::string& s){meta(out,delta,type,Bytes(s.begin(),s.end()));}
std::string shortNumber(double v){const long hundredths=std::lround(v*100);auto s=std::to_string(hundredths/100);if(hundredths%100){auto rest=std::to_string(100+hundredths%100).substr(1);if(rest[1]=='0')rest.pop_back();s+="."+rest;}return s;}
void chunk(Bytes& file,Bytes data){file.insert(file.end(),{'M','T','r','k'});be(file,(std::uint32_t)data.size(),4);file.insert(file.end(),data.begin(),data.end());}
}
std::vector<std::uint8_t> midiFile(const Project& source,int onlyTrack) {
    auto p=source;p.normalise();
    if(onlyTrack < -1 || onlyTrack>=(int)p.tracks.size())throw std::out_of_range("MIDI track");
    Bytes out{'M','T','h','d'};be(out,6,4);be(out,1,2);be(out,onlyTrack<0?(std::uint32_t)p.tracks.size()+1:2,2);be(out,960,2);
    Bytes conductor; text(conductor,0,3,p.name); const auto tempo=(std::uint32_t)std::llround(60000000.0/std::clamp(p.bpmAt(0),30.0,300.0));
    meta(conductor,0,0x51,{(std::uint8_t)(tempo>>16),(std::uint8_t)(tempo>>8),(std::uint8_t)tempo});meta(conductor,0,0x58,{4,2,24,8});
    // SMF supports only major/minor. Keep the parent signature and spell Gb/Eb minor
    // consistently with the UI/export names; retain the exact mode in readable text.
    const int parentOffsets[]{0,-2,3,-7,-5,-4,3,3,1,0,-5,-7,-4};
    const int sharps[]{0,-5,2,-3,4,-1,-6,1,-4,3,-2,5};
    auto signature=[&](const Settings& s){const int parent=(s.key+parentOffsets[std::clamp(s.scale,0,12)]+24)%12;const bool minor=s.scale==2||s.scale==6||s.scale==7;return std::pair<int,bool>{sharps[parent],minor};};
    const auto opening=resolveSectionHarmony(p,0);const auto openSig=signature(opening);
    meta(conductor,0,0x59,{(std::uint8_t)openSig.first,(std::uint8_t)(openSig.second?1:0)});
    text(conductor,0,1,"Fase Groove Arranger | key="+std::to_string(opening.key)+" scale="+std::to_string(opening.scale)+" | "+sgk::spelledNote(opening.key,opening.key,opening.scale)+" "+sgk::scaleName(opening.scale));
    text(conductor,0,1,"Genre: "+genres()[(size_t)std::clamp(p.settings.genre,0,numGenres-1)]+" | Tempo: "+shortNumber(p.bpmAt(0))+" BPM | Key: "+sgk::spelledNote(opening.key,opening.key,opening.scale)+" "+sgk::scaleName(opening.scale)+" | Time: 4/4");
    // Conductor events in time order: key signatures, section markers and the MASTER TEMPO lane
    // (a tempo event every 1/16 note where the tempo moves, so a ramp plays back the same in a DAW).
    struct Timed{std::uint32_t tick;int type;Bytes data;};std::vector<Timed> timed;auto previous=openSig;
    for(size_t si=0;si<p.sections.size();++si){auto at=(std::uint32_t)std::llround(p.sectionStart((int)si)*960);
        if(si>0){const auto sig=signature(resolveSectionHarmony(p,(int)si));if(sig!=previous){timed.push_back({at,0x59,{(std::uint8_t)sig.first,(std::uint8_t)(sig.second?1:0)}});previous=sig;}}
        const auto& name=p.sections[si].name;timed.push_back({at,6,Bytes(name.begin(),name.end())});
        std::string chords="Chords:";for(const auto& chord:chordNames(resolveSectionHarmony(p,(int)si)))chords+=" "+chord;timed.push_back({at,1,Bytes(chords.begin(),chords.end())});}
    if(p.tempoAutomation.active()){
        std::vector<double> beats;
        const double totalBeats=p.length();
        for(double b=.25;b<totalBeats;b+=.25)beats.push_back(b);
        for(const auto& pt:p.tempoAutomation.points)if(pt.beat>0.&&pt.beat<totalBeats)beats.push_back(pt.beat);
        std::sort(beats.begin(),beats.end());
        double sent=p.bpmAt(0),prevBeat=-1.;
        for(double b:beats){if(b-prevBeat<1e-6)continue;prevBeat=b;
            const double bpm=std::clamp(p.bpmAt(b),30.,300.);if(std::abs(bpm-sent)<.01)continue;sent=bpm;
            const auto micro=(std::uint32_t)std::llround(60000000.0/bpm);
            timed.push_back({(std::uint32_t)std::llround(b*960),0x51,{(std::uint8_t)(micro>>16),(std::uint8_t)(micro>>8),(std::uint8_t)micro}});}}
    std::stable_sort(timed.begin(),timed.end(),[](const Timed& a,const Timed& b){return a.tick<b.tick;});
    std::uint32_t last=0;for(const auto& e:timed){meta(conductor,e.tick>=last?e.tick-last:0u,e.type,e.data);last=std::max(last,e.tick);}
    auto end=(std::uint32_t)std::llround(p.length()*960);meta(conductor,end>=last?end-last:0u,0x2f,{});chunk(out,std::move(conductor));
    auto all=events(p,onlyTrack);
    for(int row=0;row<(int)p.tracks.size();++row){
        const size_t ti=(size_t)trackAtRow(row);
        if(onlyTrack>=0&&(int)ti!=onlyTrack)continue;
        Bytes data;text(data,0,3,p.tracks[ti].name);int channel=isDrumTrack((int)ti)?9:ti==leadTrack?4:isManualTrack((int)ti)?0:(int)ti;
        int port=0;
        if(isManualTrack((int)ti)){const int ordinal=(int)ti-trackCount;port=ordinal/10;channel=port==0?(ordinal<4?5+ordinal:6+ordinal):ordinal%10;}
        if(onlyTrack>=0)port=0;
        // More melodic tracks than available channels use a second MIDI output
        // port rather than aliasing piano/bass/lead channels. Drum lanes share GM 10.
        if(p.tracks.size()>trackCount+10)meta(data,0,0x21,{(std::uint8_t)port});
        // GM hints make exported MIDI immediately useful in a GM player.
        if(isHarmonicTrack((int)ti)){static const int programs[]{4,33,48,26,80};data.insert(data.end(),{0,(std::uint8_t)(0xc0|channel),(std::uint8_t)programs[ti==leadTrack?4:ti]});}
        else if(p.tracks[ti].part==1){data.insert(data.end(),{0,(std::uint8_t)(0xc0|channel),38});}
        else if(p.tracks[ti].part==2){data.insert(data.end(),{0,(std::uint8_t)(0xc0|channel),81});}
        last=0;
        for(const auto& e:all)if(e.track==(int)ti){auto at=(std::uint32_t)std::llround(std::max(0.0,e.beat)*960);variable(data,at>=last?at-last:0u);last=std::max(last,at);data.push_back((std::uint8_t)((e.controller==128?0xe0:e.controller>=0?0xb0:e.velocity>0?0x90:0x80)|channel));data.push_back((std::uint8_t)(e.controller==128?(e.velocity&127):e.pitch));data.push_back((std::uint8_t)(e.controller==128?((e.velocity>>7)&127):e.velocity));}
        meta(data,std::max(end,last)-last,0x2f,{});chunk(out,std::move(data));
    }
    return out;
}
}
