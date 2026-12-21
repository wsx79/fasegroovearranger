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
        {0xa1acba8cu,0x869767bfu,0xfa2591d1u,0xc3542ff2u,0x47eab2d2u,0x72f6bce1u,0x5c74525eu,0x67f80c33u,0xa6b1b879u,0x5039ae82u,0x67f80c33u,0xde699841u,0x67f80c33u,0xcbc7b3e8u,0x67f80c33u,0xacf91f19u,0xd8f9de5eu,0x0a9c6d62u},
        {0x650afa2bu,0xd50da584u,0x8ec9c2c6u,0x9335b97du,0xf5f40b52u,0xa5005a13u,0x1b87b97au,0x1e38ef2cu,0x8e23f972u,0x7cf72ed6u,0xabf67dffu,0xcd58fe0au,0x67f80c33u,0x187b153cu,0x67f80c33u,0x9f3ae35eu,0x80786d39u,0xee1689edu},
        {0xcd08ac2fu,0xaaf5d2e1u,0x2e30e4abu,0xbed93fd7u,0xeb5e32c5u,0x29ec407cu,0x62de684au,0x5edd011bu,0x63f80333u,0x24827de4u,0x67f80c33u,0x67f80c33u,0x20bed447u,0xe5a10482u,0x67f80c33u,0x7d30aaeau,0x41ab60a3u,0x449749cbu},
        {0x69700c82u,0x53219833u,0xc8a07a51u,0xb151200bu,0x8981794eu,0xc45c1ed8u,0x8bf460beu,0x67f80c33u,0x68349cfbu,0x0288feccu,0x67f80c33u,0x45214cdcu,0xa9107b63u,0x065eb79fu,0x67f80c33u,0x3f47d04bu,0x3ef99a1eu,0x3dbaff5cu},
        {0x9e7a0f85u,0x6c5c7545u,0x34eb5ad5u,0x937453a0u,0x82b44befu,0xcd717bd1u,0x93c92ae3u,0x78c1dadeu,0x18ed6ae8u,0x454a905du,0x67f80c33u,0x973f3e36u,0xc1dda2f4u,0x67f80c33u,0x67f80c33u,0x0b097300u,0xb56a377du,0xf4a1f31au},
        {0xa381e7b3u,0x38b25f45u,0xbcb7dc2cu,0x55d16b35u,0x3056a79eu,0xf549a152u,0xbd11fd56u,0xc1e904cbu,0x55bb7089u,0xc3a165fcu,0x67f80c33u,0x43eb1583u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x023083beu,0x041afdbdu,0x132944f8u},
        {0x28a02927u,0xf40a310au,0x77b46000u,0x35c7b5efu,0xafaa187bu,0x8c8ed35cu,0xe7a0d9e7u,0xddc46c4fu,0x638e73cbu,0x3cb47922u,0x84b47120u,0x67f80c33u,0xebe32ea5u,0x67f80c33u,0x67f80c33u,0x0ab3e6dcu,0x4016564cu,0x411665d0u},
        {0x880ea264u,0x3d20894eu,0x1ce69fb9u,0xf20a3f1eu,0x3b2c7463u,0x80ec2e48u,0x0552006bu,0xb2cde0e0u,0x3649dc93u,0x824ffe4fu,0x5aeb9c55u,0x0916c41du,0x86e25c40u,0x931449afu,0x1d1a6c14u,0x70e83c5fu,0xaf5ec97bu,0x53e3a9e3u},
        {0x6f58d1d8u,0x690b71edu,0x67f80c33u,0x0e29c296u,0xbc418227u,0xe2f2182cu,0xacce4679u,0x9876c18du,0x914fb26eu,0x7ea606f4u,0xa56dd14au,0x56225ac9u,0x67f80c33u,0x67f80c33u,0x72791123u,0xd2ce1630u,0x0d86108bu,0xf0231419u},
        {0x1d8ed15cu,0xfed98ff3u,0x67f80c33u,0xe4bead42u,0xde3399dcu,0xad4f4989u,0x91dba099u,0x839cf1e4u,0x76356481u,0x79373800u,0x6feee7ccu,0xbef26644u,0xb9f30aefu,0x67f80c33u,0x67f80c33u,0x064ebe84u,0x130ca7ecu,0xc373b9bdu},
        {0xf8fec3d2u,0xda9b41eeu,0x2c649b4du,0xb5642d25u,0xaf5b2ce8u,0x4d6ff8c4u,0x9cd694f1u,0x67f80c33u,0xb8bf95fcu,0xadfb76fau,0x67f80c33u,0x67f80c33u,0x8ad7a94fu,0x67f80c33u,0x67f80c33u,0xa905e657u,0x6a4ffeb4u,0x8cc2cad5u},
        {0x45b0fb0eu,0x97a5000fu,0x9c778e76u,0xc4ace871u,0x84ef718au,0x3db897c9u,0x19b86c19u,0x91ed78cbu,0x88bd8071u,0x5b15a267u,0xb0145564u,0xbe5ccedbu,0xcafbd5a9u,0x67f80c33u,0x67f80c33u,0xdb711c0cu,0x720ea7d1u,0x4adbd414u},
        {0xe8ba20c6u,0x045377b2u,0x362e8185u,0xbf45c289u,0x5449c928u,0xf8309769u,0xeee2cefeu,0xafd994bbu,0x3fe6e087u,0x8962e698u,0x67f80c33u,0x4fefa2f0u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xa4e75560u,0x14880408u},
        {0x14d9ba5au,0x81d7fcf2u,0xd973bf53u,0xbc2c9fb0u,0xcd651072u,0x1f4d7c77u,0x157060edu,0x9031bb17u,0xe5e37719u,0x5691005fu,0x67f80c33u,0xa5198f4fu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x7e485555u,0xa33cedb5u},
        {0x6cee6e31u,0xe5fa845du,0x8f9c92ebu,0x8859d0fbu,0x6dad3a2au,0x85bbfb15u,0x1958a343u,0xa605b036u,0x99380c12u,0xb7a04bbau,0xd3a42393u,0x9b544b40u,0x67f80c33u,0xd2238850u,0x9e491f04u,0x7c5ebc9bu,0x86c1826bu,0x24038ac5u},
        {0x75076a76u,0x772082fbu,0xbfb6cbdbu,0x41145b61u,0x9d61647au,0xa19fce73u,0xe7ccd29au,0x6d9a5b1cu,0x9b8feabdu,0x00646f34u,0x67f80c33u,0x11c936f7u,0x67f80c33u,0xf2486b0cu,0x98c57af0u,0x67f80c33u,0x7c3a0263u,0x44a92cfdu},
        {0x377d8f36u,0x1339fd0cu,0x4c3d3224u,0xe9a8a77cu,0xd14f38f0u,0x6467f592u,0x93c92ae3u,0xb4f56d0bu,0x077e13bau,0x5a1efd04u,0xb1e7df98u,0x67f80c33u,0x2590fa52u,0xc3799f21u,0x1310a0b5u,0xec8f5858u,0xf8050f24u,0x72e4c346u},
        {0x82fd0bc1u,0x92962989u,0xa821c290u,0xe0b93e1fu,0xef8ea052u,0x19033348u,0xfd0e6644u,0xf467678au,0x5aa40178u,0xc550436cu,0x643f3cb6u,0x67f80c33u,0x2ecf28c4u,0xdcc62f43u,0x3d52c90fu,0x15174248u,0x15c17f76u,0x1e8ee249u},
        {0xc8b99e9eu,0xf8dd37d8u,0x533e84a1u,0x74fc4c7bu,0x31abb899u,0x42209619u,0x380215c2u,0x67f80c33u,0xe6ed3c8fu,0x8861ae94u,0xda41d720u,0x734bf9a3u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x6e87c4abu,0x29fafbd3u,0x09047700u},
        {0xf4253e48u,0xf45fd06fu,0xc129dd55u,0xb51ededbu,0x5aaaf5fcu,0x97dce661u,0x82bf5e8fu,0xf2ecd1d1u,0xcb0cb7a7u,0x3c28fc10u,0x67f80c33u,0xcf61d249u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x5304e99fu,0x807952bdu,0xfbdf6a81u},
        {0x61e54e87u,0x20323d33u,0xa6251242u,0x6d746ef1u,0xe3ed3b45u,0xccc118adu,0x2c5e01f0u,0x41955d8au,0xfa23d109u,0xa5586d23u,0x67f80c33u,0x67f80c33u,0xa38701b6u,0x6737db23u,0x67f80c33u,0xbc900413u,0xc724fc14u,0x2a474228u},
        {0x22f207beu,0xe1edfb1cu,0x6af562f1u,0xe6403fbfu,0xcb29ef4au,0x1d4ffa7fu,0x3bd21f94u,0x10e14bbeu,0x4862e74cu,0x72eacb7cu,0x67f80c33u,0x671fc233u,0x40f769d1u,0x67f80c33u,0x67f80c33u,0x3bad1d96u,0x0f693a27u,0xda6cbbbbu},
        {0x3398a60du,0x298bf575u,0x4a2c0efbu,0xbeb77a6bu,0x623f4ae9u,0x0f450848u,0x70715b07u,0xc17dafa8u,0xe6858911u,0x6be05a0bu,0x67f80c33u,0x629d1e30u,0x67f80c33u,0x7c6d4ae9u,0x2e1988f6u,0x67f80c33u,0x4482bb65u,0xaa7a964bu},
        {0xe58d4d79u,0xa4cb14eeu,0x5437ec57u,0x9f921464u,0xea186321u,0xb904b1b7u,0x67f80c33u,0xa3b1abeau,0x19cc28e1u,0x3a54df5eu,0x67f80c33u,0x3c2d1863u,0x67f80c33u,0x19da81b7u,0x9896adf4u,0x67f80c33u,0x902dd498u,0x55dba1eeu},
        {0x3acb239eu,0xfdc614dau,0x5f59217au,0x78c244d7u,0xdb3fb69eu,0x296767b0u,0x2adca2d7u,0xb436e7b1u,0x3408637eu,0xa2767906u,0x67f80c33u,0xaec5714eu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xee971f90u,0xa96c8dc1u,0x25e91e5bu},
        {0xc8f625fcu,0x784030d6u,0xf2048e9au,0x38842b34u,0x3735b16fu,0xb36ab674u,0x9c482a28u,0xce929afdu,0x58d10cd3u,0x46a36859u,0x67f80c33u,0xc2698f58u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x3ffaf186u,0xfbdffd08u,0xca06f28au},
        {0x48a2b98cu,0x7d62ae91u,0x67f80c33u,0x2ee4211cu,0xce0ad639u,0xe9d33de3u,0x64ac59e3u,0xbfb7fa1eu,0x795acb13u,0xd8a0ac5cu,0x751131e3u,0x3caa9ed2u,0x67f80c33u,0x67f80c33u,0xaa2c125au,0x04e0df7eu,0x19761448u,0x2e19ab42u},
        {0xe0a19799u,0xc55652c5u,0x67f80c33u,0x80d7da5du,0x04392b44u,0xf6ca7ad8u,0xe8eba177u,0xbcd3b5a8u,0x6d6d8c1cu,0x72ecabd4u,0xe1458628u,0xe3d72303u,0x09b691f3u,0x67f80c33u,0xbf4aa573u,0x4d0d797au,0x2a1b94e5u,0x7f87cbc3u},
        {0xbc187874u,0x258b7bd1u,0x67f80c33u,0xd1ad5245u,0x43da2935u,0x36265dc4u,0x3fb8d103u,0xb6ec52f2u,0x9fea0f61u,0xd6c4c9c0u,0x3af8c309u,0xc2a63d5au,0x1abe0ec4u,0x67f80c33u,0x67f80c33u,0x82a242b3u,0x6dd600d5u,0x721103d3u},
        {0x23b2b972u,0xa3d39763u,0x67f80c33u,0x716095f5u,0x0a5753e3u,0x89d6f8e0u,0xfa315ecdu,0x64288876u,0xaf6a2991u,0x1ce7ba4fu,0x23dbbef4u,0x795b8a9bu,0x925aa0a8u,0x67f80c33u,0x67f80c33u,0x809fd185u,0x7ae1928eu,0x3039adb3u},
        {0x1148b042u,0x63dedd88u,0x22686b95u,0x677eddd3u,0xb123aa3fu,0x34c5b03fu,0x761e2f15u,0x81644eabu,0xa5f61d5au,0x0a32d514u,0x67f80c33u,0x85efa7e8u,0xea3f3895u,0x2d9141d7u,0x731d5f8cu,0xc29b17f1u,0xdc55bda6u,0x94b60794u},
        {0xc9e345dcu,0xeb40710au,0x0e319bf1u,0x086ed9bdu,0xb85585ffu,0x31e9109eu,0x5a80e135u,0xc3fdfe43u,0x40dc6745u,0xa102556cu,0x67f80c33u,0xa8a7eb99u,0xefef2358u,0x751251a8u,0x2c0b9eeau,0xce353790u,0x22c90301u,0x2e5bc244u}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
