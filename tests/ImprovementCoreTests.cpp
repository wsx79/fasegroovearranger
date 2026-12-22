// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/core/Project.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <stdexcept>
using namespace fga;
static void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(){try{
    auto p=newProject(1);p.sections={{Section::main,4,"Verse"},{Section::buildup,4,"Build"},{Section::drop,4,"Drop"}};p.normalise();generate(p);
    auto previous=p;auto& h=p.sections[1].harmony;h.enabled=true;h.key=6;h.scale=0;h.chordCount=2;h.degrees={5,3,0,0,0,0,0,0};
    generate(p,Scope::section,0,1,0);
    for(int ti=0;ti<trackCount;++ti){require(p.tracks[(size_t)ti].clips[0]==previous.tracks[(size_t)ti].clips[0],"section harmony changed preceding clip");require(p.tracks[(size_t)ti].clips[2]==previous.tracks[(size_t)ti].clips[2],"section harmony changed excluded drop");}
    auto settings=pianoEngineSettings(p,0,p.tracks[0].clips[1].seed,0,&p.tracks[0].clips[1]);require(settings.keyRoot==6&&settings.progressionLength==2,"independent harmony not supplied to renderer");require(p.tracks[0].clips[1].notes!=previous.tracks[0].clips[1].notes,"section harmony did not change MIDI");
    p.tracks[16].instrument="sample";p.tracks[16].sampleRoot=49;p.sections[1].preDropSilence=true;p.sections[1].snareRoll=true;p.sections[1].reverseCrash=true;generate(p,Scope::section,0,1,0);
    for(int ti:{1,4})for(const auto& n:p.tracks[(size_t)ti].clips[1].notes){if(n.start+n.length>14+1e-6)std::cerr<<"Transition track="<<ti<<" start="<<n.start<<" length="<<n.length<<" clip="<<p.clipLength(ti,1)<<"\n";require(n.start+n.length<=14+1e-6,"pre-drop silence contains kick or bass");}
    require(std::any_of(p.tracks[16].clips[1].notes.begin(),p.tracks[16].clips[1].notes.end(),[](const Note& n){return n.reverse&&n.start==12&&n.length==4;}),"missing per-hit reverse crash");
    int rolls=0;for(const auto& n:p.tracks[5].clips[1].notes)if(n.start>=12)++rolls;require(rolls>=14,"accelerating roll is absent");
    auto locked=p;p.tracks[4].clips[1].locked=true;const auto keep=p.tracks[4].clips[1];generate(p,Scope::section,0,1,0);require(p.tracks[4].clips[1]==keep,"transition overwrites locked clip");
    p=previous;p.settings.grooveEnabled=true;p.settings.grooveOffsets.fill(.04);p.settings.grooveAccents.fill(.6);generate(p,Scope::track,0,0,0);require(p.tracks[0].clips[0].notes!=previous.tracks[0].clips[0].notes,"groove template has no effect");require(p.tracks[1].clips==previous.tracks[1].clips,"groove modifies an excluded track");
    Project c;c.normalise();c.tracks[0].freeTimeline=true;Clip clip;clip.span=8;clip.notes={{0,8,60,100,0}};clip.expression[0].enabled=true;clip.expression[0].points={{0,1,0},{4,1,0},{4.25,0,0}};clip.expression[2].enabled=true;clip.expression[2].points={{0,.5,0},{4,1,0},{8,.5,0}};c.tracks[0].clips={clip};const auto e=events(c,0);require(std::any_of(e.begin(),e.end(),[](const TimedEvent& x){return x.controller==64&&x.velocity==127;}),"sustain curve omitted");require(std::any_of(e.begin(),e.end(),[](const TimedEvent& x){return x.controller==128&&x.velocity>8192;}),"pitch bend omitted");const auto midi=midiFile(c,0);require(std::find(midi.begin(),midi.end(),0xe0)!=midi.end(),"export lost pitch bend status");require(c.splitClip(0,0,3)==1,"expression split failed");require(std::abs(c.tracks[0].clips[1].expression[2].valueAt(0)-clip.expression[2].valueAt(3))<1e-9,"expression split lost chase value");
    clip.audioOffset=2;clip.audioDuration=4;clip.clipFadeIn=.4;clip.clipFadeOut=.7;c.tracks[0].clips={clip};c.splitClip(0,0,3);require(c.tracks[0].clips[0].clipFadeIn==.4&&c.tracks[0].clips[0].clipFadeOut==0&&c.tracks[0].clips[1].clipFadeIn==0&&c.tracks[0].clips[1].clipFadeOut==.7,"split did not preserve only outer user fades");
    c.tracks[0].clips[0].span=maxClipBeats;c.tracks[0].clips[0].expression[2].points={{0,.5,0},{maxClipBeats,.6,0}};const auto bounded=events(c,0);require(bounded.size()<20000,"long MIDI curve expansion is not bounded");

    // Section harmony must reach guitar/lead as well as the piano engines.
    {auto scoped=newProject(1);scoped.sections={{Section::main,3,"A"},{Section::main,4,"B"}};scoped.normalise();for(auto& t:scoped.tracks){t.engine.pattern=0;t.engine.riffSeed=123;t.engine.pedalCC=true;}generate(scoped);
     auto global=scoped;auto& h=scoped.sections[1].harmony;h.enabled=true;h.key=6;h.scale=0;h.chordCount=2;h.chordSteps=32;h.degrees={0,4,0,0,0,0,0,0};
     global.settings=resolveSectionHarmony(scoped,1);generate(scoped,Scope::section,0,1,0);generate(global,Scope::section,0,1,0);
     for(int track:{0,1,2,3,leadTrack})require(!scoped.tracks[(size_t)track].clips[1].notes.empty()&&scoped.tracks[(size_t)track].clips[1].notes==global.tracks[(size_t)track].clips[1].notes,"section harmony diverges from equivalent global harmony");
     const auto played=events(scoped,0);require(std::any_of(played.begin(),played.end(),[](const TimedEvent& e){return e.controller==64&&e.velocity==0&&std::abs(e.beat-20)<1e-8;}),"section pedal ignores chord duration");}
    {auto region=newProject(0);region.sections={{Section::main,1,"A"},{Section::main,1,"B"}};region.normalise();auto& c=region.tracks[0].clips[0];c.audioOffset=2;c.audioDuration=3;c.notes={{0,4,60,100,0}};c.span=0;
     auto played=events(region,0);auto on=std::find_if(played.begin(),played.end(),[](const TimedEvent& e){return e.velocity>0&&e.controller<0;});require(on!=played.end()&&on->audioOffset==2&&on->audioDuration==3,"implicit-span audio region loses offset");require(region.resizeClipLoop(0,0,4),"audio region resize failed");played=events(region,0);require(played.front().audioOffset==2,"section-sized audio resize loses offset");}
    {auto audio=newProject(0);audio.sections={{Section::main,4,"Audio"}};audio.normalise();auto& c=audio.tracks[0].clips[0];c.audioOffset=2;c.audioDuration=8;c.notes={{0,16,60,100,0}};require(rearrangeSong(audio,123),"audio rearrange failed");for(const auto& c:audio.tracks[0].clips)require(c.audioOffset==2&&c.notes.size()==1&&c.loopSource.empty(),"audio rearrange repeats MIDI triggers instead of preserving a region");}
    {auto overlaps=newProject(0);overlaps.sections={{Section::main,1,"A"},{Section::main,1,"B"}};overlaps.normalise();auto& clips=overlaps.tracks[0].clips;clips[0].span=6;clips[0].notes={{0,6,60,90,0}};clips[1].notes={{0,4,64,90,0}};const auto before=clips;
     require(overlaps.splitClip(0,1,5)<0&&!overlaps.tracks[0].freeTimeline&&clips==before,"split before detached clip changed project");require(overlaps.splitClip(0,1,7)>=0&&overlaps.tracks[0].clips.back().position==7&&overlaps.tracks[0].clips.back().span==1,"split after detach has wrong boundaries");
     auto hidden=newProject(0);hidden.sections={{Section::main,1,"A"},{Section::main,1,"B"}};hidden.normalise();hidden.tracks[0].clips[0].span=12;const auto original=hidden.tracks[0].clips;require(!hidden.deleteClip(0,1)&&!hidden.tracks[0].freeTimeline&&hidden.tracks[0].clips==original,"failed delete mutates timeline");}
    {auto budget=newProject(0);for(auto& t:budget.tracks)for(auto& c:t.clips)c.notes.clear();budget.tracks[0].clips[0].notes.assign(1000001,{0,.25,60,100,0});const auto size=budget.sections.size();require(!budget.duplicateSection(0)&&budget.sections.size()==size,"section duplication exceeds note budget");budget.insertSection(1,{Section::main,4,"Copy"},0);require(budget.sections.size()==size,"section insertion exceeds note budget");}
    // The performance never loops exactly: a played passage is re-played each eight bars, the
    // hand percussion takes the drummer's feel too, and APPLY reproduces the same performance.
    {auto played=newProject((int)Genre::neoSoul);played.sections={{Section::main,16,"Verse"},{Section::drop,32,"Drop"}};played.normalise();generate(played,Scope::song,0,0,4242);
     std::set<std::vector<long long>> cycles;
     for(int cycle=0;cycle<3;++cycle){std::vector<long long> signature;
        for(const auto& n:played.tracks[8].clips[1].notes)if(n.start>=cycle*32&&n.start<(cycle+1)*32){
            signature.push_back(std::llround((n.start-cycle*32)*960));signature.push_back(n.velocity);signature.push_back(std::llround(n.length*960));}
        require(!signature.empty(),"played hats missing in a long drop");cycles.insert(signature);}
     require(cycles.size()>=2,"played passage repeats its performance exactly every eight bars");
     const auto before=played;generate(played,Scope::song,0,0,0);
     for(int ti=0;ti<trackCount;++ti)require(played.tracks[(size_t)ti].clips==before.tracks[(size_t)ti].clips,"APPLY does not reproduce the ensemble performance");}
    {auto afro=newProject(afroHouseGenre);afro.sections={{Section::main,16,"Verse"},{Section::drop,16,"Drop"}};afro.normalise();generate(afro,Scope::song,0,0,777);
     bool offGrid=false;for(int ti:{12,13,14})for(const auto& c:afro.tracks[(size_t)ti].clips)for(const auto& n:c.notes)
        offGrid=offGrid||std::abs(n.start*4-std::round(n.start*4))>.01;
     require(offGrid,"tambourine, conga and cowbell stay on the bare grid");}
    // The Soulful verse dialogue survives a NEW TAKE of the keys alone: the keys keep the gesture the bass trades with
    // (the first attack of each traded bar stays on its 16th), as the bass, which keeps its take, still plays its half.
    {int checked=0;for(unsigned seed:{34255360u,34464818u,777u}){auto song=newProject((int)Genre::soulful);generate(song,Scope::song,0,0,seed);
        int si=0;while(si<(int)song.sections.size()&&song.sections[(size_t)si].type!=Section::main)++si;if(si>=(int)song.sections.size()||song.sections[(size_t)si].bars<8)continue;
        auto firsts=[&](){std::vector<long long> out;for(int bar=0;bar<3;++bar){long long first=99;for(const auto& n:song.tracks[0].clips[(size_t)si].notes){const long long st=std::llround(n.start*4)-bar*16;if(st>=0&&st<16)first=std::min(first,st);}out.push_back(first);}return out;};
        const auto before=firsts();regenerateClip(song,0,si,seed^0x1234u);
        require(firsts()==before,"keys and bass lose the verse dialogue after a keys NEW TAKE");++checked;}
     require(checked>0,"no Soulful verse to check the dialogue");}
    // The played bass phrases swing with the band: their 16ths after the beat sit as late as the hats' do.
    {auto song=newProject((int)Genre::soulful);generate(song,Scope::song,0,0,4242);
     auto lean=[&](int ti){double sum[2]{0,0};int count[2]{0,0};for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);
        for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const double b=(at+n.start)*4;const long long st=std::llround(b-.3);sum[st&1]+=b-(double)st;++count[st&1];}}
        return count[0]&&count[1]?sum[1]/count[1]-sum[0]/count[0]:0.;};
     const double hats=lean(8),bass=lean(1);require(hats>.02&&std::abs(bass-hats)<.025,"the played bass does not swing with the hats");}
    // The bass makes room for a four-on-the-floor kick: no bass note struck off the beat rings through the next kick.
    for(int genre:{(int)Genre::pianoHouse,(int)Genre::jackinHouse,(int)Genre::ninetiesHouse}){auto song=newProject(genre);generate(song,Scope::song,0,0,9001);
        std::vector<double> kicks;for(size_t ci=0;ci<song.tracks[4].clips.size();++ci){const double at=song.clipStart(4,(int)ci);for(const auto& n:song.tracks[4].clips[ci].notes)kicks.push_back(at+n.start);}
        std::sort(kicks.begin(),kicks.end());int over=0,offbeat=0;
        for(size_t ci=0;ci<song.tracks[1].clips.size();++ci){const double at=song.clipStart(1,(int)ci);for(const auto& n:song.tracks[1].clips[ci].notes){const double b=at+n.start,in=b-std::floor(b+1e-6);if(in<.05||in>.95)continue;++offbeat;
            const auto k=std::lower_bound(kicks.begin(),kicks.end(),b+.2);if(k==kicks.end()||*k>=b+n.length-1./32.)continue;
            if(std::abs(*k-std::round(*k))>.06)continue;   // a fill's off-beat kick, added at the section change
            if(std::abs(*k/4.-std::round(*k/4.))<.02&&b>=*k-1.)continue;   // a chord change anticipated on the last beat is tied into the bar
            int beats=0;const double bar=std::floor(*k/4.+1e-6)*4.;for(int q=0;q<4;++q){const auto it=std::lower_bound(kicks.begin(),kicks.end(),bar+q-.06);beats+=it!=kicks.end()&&*it<bar+q+.06;}if(beats>=4)++over;}}
        require(offbeat>0&&over==0,"an off-beat bass note rings through a four-on-the-floor kick");}
    // One song in about three reaches its last drop by subtraction (drums, bass and hook alone for four bars, the
    // band on the fifth); the others by addition. Both kinds exist, and the band always returns.
    {int subtract=0,add=0;for(unsigned seed=1;seed<=12;++seed){auto song=newProject((int)Genre::soulful);song.sections={{Section::intro,8,"Intro"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop 2"},{Section::outro,8,"Outro"}};song.normalise();generate(song,Scope::song,0,0,seed*7919u);
        const double from=song.sectionStart(3);auto plays=[&](int ti,double a,double b){for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes)if(at+n.start>=a-1./32.&&at+n.start<b-1./32.)return true;}return false;};
        if(!plays(17,from,from+16))continue;
        const bool bare=!plays(0,from,from+16)&&!plays(2,from,from+16)&&!plays(3,from,from+16);
        if(bare){++subtract;require(plays(4,from,from+16)&&plays(1,from,from+16)&&(plays(0,from+16,from+32)||plays(2,from+16,from+32)||plays(3,from+16,from+32)),"a subtracted climax loses its groove or never brings the band back");}else ++add;}
     require(subtract>0&&add>subtract,"the songs' climaxes are not a choice per song");}
    // The hook is teased in the break before a later drop: its first gesture, two bars before the drop, then silence.
    {int teased=0;for(unsigned seed=1;seed<=8;++seed){auto song=newProject((int)Genre::soulful);song.sections={{Section::intro,8,"Intro"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop 2"},{Section::outro,8,"Outro"}};song.normalise();generate(song,Scope::song,0,0,seed*104729u);
        const double drop=song.sectionStart(3),origin=song.sectionStart(1);std::vector<std::pair<double,int>> head,tease;
        for(size_t ci=0;ci<song.tracks[17].clips.size();++ci){const double at=song.clipStart(17,(int)ci);for(const auto& n:song.tracks[17].clips[ci].notes){const double b=at+n.start;
            if(b>=origin-1./32.&&b<origin+2-1./32.)head.push_back({b-origin,n.pitch});if(b>=drop-8-1./32.&&b<drop-1./32.)tease.push_back({b-(drop-8),n.pitch});}}
        int hook=0;for(size_t ci=0;ci<song.tracks[17].clips.size();++ci){const double at=song.clipStart(17,(int)ci);for(const auto& n:song.tracks[17].clips[ci].notes){const double b=at+n.start-origin;if(b>=-1./32.&&b<8-1./32.)++hook;}}
        if(hook<3||head.size()<2)continue;   // no hook to tease: the first drop's lead does not open with one
        require(tease.size()==head.size(),"the teased hook is not the hook's first gesture alone");
        for(size_t k=0;k<tease.size();++k)require(std::abs(tease[k].first-head[k].first)<.05,"the tease is not the hook's rhythm");++teased;}
     require(teased>0,"no break teases the hook");}
    // The same song on every platform: the same genre and seed write the same notes with GCC, Clang and MSVC
    // (an evaluation order left open by C++, or a library difference, once gave macOS other piano riffs).
    // Every genre, two seeds each.
    {static const std::uint32_t expected[32][18]{
        {0xd09a4e0cu,0x88dd9517u,0x4514354bu,0x61449e11u,0xc9eb92bcu,0x85893c85u,0x9bb47977u,0x67f80c33u,0xa6b1b879u,0xabcf799eu,0x67f80c33u,0x396cf80au,0x67f80c33u,0x5a75d352u,0x67f80c33u,0xacf91f19u,0x37bb13b2u,0x3b95f06cu},
        {0x8346ec9eu,0x6eaa0036u,0x63d46cceu,0xf046668fu,0xa04648efu,0xdb7a5b29u,0x3db3997fu,0x67f80c33u,0x8e23f972u,0xb9aa8f80u,0xabf67dffu,0xbdccab80u,0x67f80c33u,0x8a52e725u,0x67f80c33u,0x37f5d440u,0x04455469u,0x6c3e1571u},
        {0xa4b95e7fu,0x2284824du,0xa20df206u,0x7d0e313du,0xfd287631u,0x29ec407cu,0x62de684au,0x5edd011bu,0x3fe851b0u,0x96fbe16au,0x67f80c33u,0x67f80c33u,0x633a4843u,0xb8a79960u,0x67f80c33u,0x6db8969bu,0x41ab60a3u,0x3eb34201u},
        {0xab82e140u,0x88dd597au,0xa12058acu,0x778c8c5fu,0xabfb1ae4u,0xc45c1ed8u,0x8bf460beu,0x67f80c33u,0x25cb5b3eu,0xc5bfe124u,0x67f80c33u,0x8b2bc128u,0xc9b4cf9du,0x5d398067u,0x67f80c33u,0x3f47d04bu,0xf945e09fu,0x8194399au},
        {0x0b216830u,0xc71a3a22u,0xb47bc901u,0x956e2cafu,0x56957b38u,0xbfa28b3fu,0x93c92ae3u,0x6d96628bu,0x2e8f3f03u,0x34289531u,0x67f80c33u,0xabd5adf4u,0xc1dda2f4u,0x67f80c33u,0x67f80c33u,0xe718e942u,0x6eecfe65u,0x9391fb2fu},
        {0x987e737du,0x38b25f45u,0xc3b25b96u,0x94cbeb6fu,0x84fb4341u,0x955fc06cu,0xbd11fd56u,0xca2f1eeeu,0x7c536fe1u,0x4d6cdd27u,0x67f80c33u,0x0b7fde26u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x59fef1d6u,0x7ee64099u,0x3f853c50u},
        {0xe86cb72au,0xf40a310au,0x11c6a230u,0x1977dbecu,0xe86d4b5bu,0x53f53ea9u,0xb83cd45fu,0x67f80c33u,0x252d1732u,0x49ded8fdu,0x84b47120u,0x67f80c33u,0xd209335bu,0x67f80c33u,0x67f80c33u,0x0ab3e6dcu,0xc39ae10eu,0x90afa793u},
        {0xc1b08ab2u,0x86187441u,0xe862fb67u,0x1ae25db3u,0xcb8bbcccu,0x4a07e685u,0x59cd06d0u,0x4df5208au,0xadced207u,0x49448dd8u,0x5aeb9c55u,0x0916c41du,0x7923b412u,0x931449afu,0x1d1a6c14u,0xe4a6a84au,0xd597c22bu,0xc6dfe17bu},
        {0x03876044u,0x02b1819cu,0x67f80c33u,0xd339bb8bu,0x38eac3bfu,0x7de4eac2u,0xb453d315u,0x67f80c33u,0xc8acdc3au,0xe10d9025u,0xa56dd14au,0xa03c1a1du,0x67f80c33u,0x67f80c33u,0xaf9fa736u,0x591003ffu,0x673b3d70u,0x9094177du},
        {0xfa81feacu,0x276f7d39u,0x67f80c33u,0xb57fa60du,0x048b98dau,0x54fc7a7eu,0xda40d26du,0xfcf3cfc0u,0xf73c7148u,0xf32fced1u,0x6feee7ccu,0xaa305038u,0x5e093cf2u,0x67f80c33u,0x67f80c33u,0x43a588ebu,0x13b9f5f3u,0x576a163eu},
        {0xb3b5046au,0xbd3e7dabu,0x220c8813u,0xf923213du,0x421c61ccu,0x9b539772u,0x3eebf113u,0x67f80c33u,0xe8992a8du,0x3e4c7590u,0x67f80c33u,0x67f80c33u,0x046c3cb0u,0x67f80c33u,0x67f80c33u,0xa905e657u,0x69dfc508u,0x9c5a56b5u},
        {0x27dda4bdu,0x24b217d9u,0x780279d4u,0x05ea4c45u,0x1f2bf2d7u,0x1cefe12fu,0xe3894077u,0xd6b89418u,0x0260fc3bu,0x425be58du,0xb0145564u,0xbe5ccedbu,0x9f7f1fbeu,0x67f80c33u,0x67f80c33u,0xdb711c0cu,0x83dd89e2u,0xc20b6690u},
        {0x013b7c36u,0x045377b2u,0xc331f341u,0x693a0d7cu,0x47b4bb80u,0xba9b221fu,0x33aefb06u,0x2bfa900fu,0x6d2cb3bfu,0x29fa0348u,0x67f80c33u,0x4fefa2f0u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x0199acc2u,0xda12bf8bu},
        {0x0a6a9aadu,0x81d7fcf2u,0x48245c83u,0x0397c19au,0x6f4e0f07u,0x5b560954u,0x5418a8efu,0x683df2d4u,0x9291716eu,0x836a032du,0x67f80c33u,0xf76aa63du,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x6c37e218u,0xc84cd09bu},
        {0x1d82a6cau,0xe5fa845du,0xfe4ec753u,0x82041c60u,0x9c063272u,0x573da918u,0x20222c4eu,0x79e945b9u,0x99380c12u,0xb031d9a3u,0xd3a42393u,0x7f7aafb3u,0x67f80c33u,0x54866d34u,0x3e2243ecu,0xd03ff9adu,0xc0794ff3u,0x4a99afe4u},
        {0xb689c502u,0x772082fbu,0xd763d5dfu,0x624499d7u,0x06e1f14au,0xe7caa7b3u,0x00640886u,0x27271d4fu,0x9b8feabdu,0x8d67da0cu,0x67f80c33u,0x4d5a89bcu,0x67f80c33u,0xb6928a0fu,0x67f80c33u,0x67f80c33u,0xd0bec4a8u,0x4e145f50u},
        {0x04951b44u,0xd5540682u,0x037ae345u,0x90b28badu,0xd92f2e5bu,0xab1932c9u,0x93c92ae3u,0xb4f56d0bu,0xd4e33690u,0x677fafdau,0xb1e7df98u,0x67f80c33u,0x0a504c38u,0xd0f8f050u,0x8ffd1742u,0x352f8fadu,0x9e63edaeu,0x351f86d3u},
        {0x248a795bu,0x542e14eau,0xde6c32b2u,0xf03cf831u,0x9982349du,0x85eef4c0u,0xfd0e6644u,0xf261d45du,0xae5c6f59u,0x69955f4eu,0x643f3cb6u,0x67f80c33u,0x9a24a044u,0xeb629badu,0x2627056eu,0xb33a453bu,0x2bd7317cu,0x6c2568dcu},
        {0x5fc02ea6u,0xf8dd37d8u,0x7bb0f3d6u,0x23e143dau,0xa05350c7u,0xa862bb3eu,0x68bf2630u,0x67f80c33u,0x87b6a0fcu,0x6bc3db2cu,0xda41d720u,0x55922f60u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe4d740b3u,0x8e04ac76u,0x794df9cbu},
        {0x88a68551u,0xf2772a6au,0x41046d2bu,0xaca9265au,0x34c550dcu,0x2be55672u,0x4dcba9a9u,0x135505f5u,0xb44cdf12u,0x375890dfu,0x67f80c33u,0x96865481u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x5bd5d276u,0xde26ce3fu,0x56f3dc1bu},
        {0x75402a78u,0x20323d33u,0x7b9d2415u,0x52c5d36eu,0x6653d032u,0x5b0a7bdcu,0xcd6a0329u,0x09734b48u,0x417f29d1u,0xa0c496c8u,0x67f80c33u,0x67f80c33u,0xa38701b6u,0x8e1bc483u,0x67f80c33u,0xbc900413u,0x23730d0fu,0xc60ba473u},
        {0x3a4616d3u,0xe1edfb1cu,0x2adad313u,0x9295a815u,0xfb55b8d5u,0x923c2d6au,0x3f7f8383u,0xaad399bau,0xc544709bu,0x72eacb7cu,0x67f80c33u,0xac2bf3eau,0x40f769d1u,0x67f80c33u,0x67f80c33u,0x3bad1d96u,0xc0b7b654u,0x093ad9fdu},
        {0x453dc700u,0x298bf575u,0x83f1cde5u,0xe5647346u,0xe8913ad2u,0xc73d587au,0x2048890fu,0xdb5ace52u,0x4e500497u,0x7897179cu,0x67f80c33u,0x775ea212u,0x67f80c33u,0x50879ffcu,0x2d232086u,0x67f80c33u,0x633f9ee5u,0x49aff684u},
        {0x0e9113d0u,0xa4cb14eeu,0xcf278626u,0xa5fc3216u,0x116e68fcu,0xf5f6e94eu,0x67f80c33u,0x8e4d5beau,0xc799bd30u,0xdbeda8ceu,0x67f80c33u,0xfc250c96u,0x67f80c33u,0x8aa3ce7au,0x67f80c33u,0x67f80c33u,0x97d1d6f2u,0xc18fe725u},
        {0x29870c38u,0xfdc614dau,0x0910b8d1u,0x52144776u,0x682f04afu,0xe52bd770u,0x2adca2d7u,0x0f5b35b1u,0x8eddd766u,0x363c03d3u,0x67f80c33u,0xaadb0735u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xee971f90u,0xa96c8dc1u,0x4d6bcef4u},
        {0x50bfea39u,0x784030d6u,0x26fb85b4u,0x5f176bacu,0xed6454e7u,0xe7fa58e4u,0xad9f1bc4u,0x65a86d1au,0xc559a30cu,0xb782a9acu,0x67f80c33u,0xc2698f58u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xffcac233u,0x1b18e8f2u,0x303acad9u},
        {0xe74bfe14u,0x7d62ae91u,0x67f80c33u,0x2ee4211cu,0xce0ad639u,0xf2b11618u,0x64ac59e3u,0xbfb7fa1eu,0x70cd24dfu,0xd8a0ac5cu,0x751131e3u,0x3caa9ed2u,0x67f80c33u,0x67f80c33u,0xaa2c125au,0xf9fd6397u,0x19761448u,0xbea2b522u},
        {0x40553de0u,0xc55652c5u,0x67f80c33u,0x80d7da5du,0x04392b44u,0x647e9eacu,0xe8eba177u,0xbcd3b5a8u,0xa2f07fe4u,0x9237a42au,0xe1458628u,0xe3d72303u,0x09b691f3u,0x67f80c33u,0xbf4aa573u,0x4d0d797au,0x2a1b94e5u,0x798b3e6eu},
        {0x66acebeeu,0x258b7bd1u,0x67f80c33u,0xd1ad5245u,0x43da2935u,0x62cbd132u,0x3fb8d103u,0xb6ec52f2u,0xa1548ee6u,0xd6c4c9c0u,0x3af8c309u,0xc2a63d5au,0x1abe0ec4u,0x67f80c33u,0x67f80c33u,0x3f259477u,0x6dd600d5u,0x508f40bau},
        {0xe546c55au,0xa3d39763u,0x67f80c33u,0x716095f5u,0x0a5753e3u,0x6d7be25bu,0xfa315ecdu,0x64288876u,0xa28a1e86u,0x6a69ae5cu,0x23dbbef4u,0x795b8a9bu,0x925aa0a8u,0x67f80c33u,0x67f80c33u,0xab430d28u,0x7ae1928eu,0x4d0f1014u},
        {0xe2a3083fu,0x63dedd88u,0xfd43e98cu,0x4302256cu,0x4efef6f2u,0xd3928848u,0xcc59a664u,0x182c0d28u,0xa5f61d5au,0x161eb1a0u,0x67f80c33u,0xae40d1c5u,0xea3f3895u,0x0154c4a7u,0x3cf54133u,0x0ab0e8a6u,0x7d3f4ae6u,0xf474c9d3u},
        {0x45e0591au,0xeb40710au,0xbc8282f8u,0xe9b29dd0u,0xf4db8afdu,0x4bf94a97u,0x21cd9f58u,0x0bab64dbu,0x40dc6745u,0x94bf1370u,0x67f80c33u,0x9e594cfbu,0xefef2358u,0x3aaa25b8u,0x4c05c558u,0xfbbd6cdeu,0x3d7d3a76u,0xadeae7eau}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
