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
        {0x8f2425e2u,0x17291bc4u,0x677158d0u,0xa96ad559u,0x47eab2d2u,0x6baf1ea6u,0xd3bbf70fu,0x67f80c33u,0xfaed76e1u,0x57fe0b80u,0x67f80c33u,0x5a0aff5eu,0x67f80c33u,0x8172e4ebu,0x67f80c33u,0xdde6e5acu,0xd8f9de5eu,0x6ec23ca5u},
        {0xc41bd404u,0x800597deu,0x426fb76cu,0x97580208u,0xf5f40b52u,0x6c12c0eeu,0x523f40e8u,0xc1c142c7u,0x7c53af02u,0xa73db1eau,0x67f80c33u,0xccecde36u,0x67f80c33u,0x7ee9f928u,0x67f80c33u,0x250454b3u,0x80786d39u,0x2afd8f8bu},
        {0x49d60d66u,0x7d0ea907u,0xbcf09ce5u,0xf25ff872u,0xeb5e32c5u,0x9caa2e3bu,0xffee050au,0x4b08863bu,0x1bd5b73au,0xfa12101eu,0x67f80c33u,0x67f80c33u,0x99911481u,0xf4c51154u,0x67f80c33u,0xa49e29f1u,0x41ab60a3u,0x1ccea165u},
        {0x2d5a9c90u,0xb09df4ffu,0x52625af2u,0xce15651du,0x8981794eu,0x1750465cu,0x8bf460beu,0x67f80c33u,0xd144fb9fu,0xec803fa7u,0x67f80c33u,0x45214cdcu,0x6ea2bf31u,0x065eb79fu,0x67f80c33u,0x884d6457u,0x3ef99a1eu,0xf8765511u},
        {0xbd2cadf9u,0x12e0ed0du,0x133f21ceu,0x3ca4aaa3u,0x82b44befu,0x6adea4ccu,0x93c92ae3u,0x984ea3a3u,0xb72e6b34u,0xb10b01d8u,0x67f80c33u,0xd5f18bd3u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xb35be316u,0xb56a377du,0x5ccadbabu},
        {0x76ec3fcau,0x3755ecddu,0x10f05355u,0x60199212u,0x3056a79eu,0x4b4a5140u,0xbd11fd56u,0xb87b5705u,0x1344d6dfu,0x130f3b88u,0x67f80c33u,0xad6eda84u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe1f8f218u,0x041afdbdu,0xb5d8cd44u},
        {0x71f77c91u,0xd0ba010bu,0x1cfc8e25u,0x830c3526u,0xafaa187bu,0x2d94fe07u,0x6fa1bd98u,0xb42571e0u,0x79803dd7u,0x8185582du,0x67f80c33u,0x67f80c33u,0xd87d693fu,0x67f80c33u,0x67f80c33u,0xd08a17deu,0x4016564cu,0xbcb9af7au},
        {0xfd1e3bd3u,0x62685727u,0x586b8f6bu,0x5620a401u,0x3b2c7463u,0x78a2cbf7u,0x50b90905u,0x31d6d1a9u,0x8983c858u,0x2731f1bdu,0x67f80c33u,0x6bd71aacu,0xb5a12c96u,0xe2acf4ebu,0x307ef4efu,0x84c94da4u,0xaf5ec97bu,0x3fe8ff6au},
        {0x0c7876cdu,0x43b183c3u,0x67f80c33u,0x214c7f33u,0xbc418227u,0xdd1144eau,0x2f79aa9eu,0x23f84aeau,0x914fb26eu,0x2b7832c6u,0x67f80c33u,0xf1658312u,0x67f80c33u,0x67f80c33u,0x292b9517u,0xc227f259u,0x0d86108bu,0x3eed55efu},
        {0xdf8478e9u,0x3d699814u,0x67f80c33u,0x4dc62750u,0xde3399dcu,0xfba3181bu,0x73f9558fu,0xb52e3901u,0x76356481u,0xb9865bf4u,0x67f80c33u,0x811aeefeu,0xf8493e63u,0x67f80c33u,0x67f80c33u,0x1440ecf3u,0x130ca7ecu,0x123f067cu},
        {0x6b1dc0b4u,0x13481d82u,0x2df8e30fu,0x81322ed5u,0xaf5b2ce8u,0x93bd3b81u,0xa89e0164u,0x67f80c33u,0xb8bf95fcu,0x2853c0a6u,0x67f80c33u,0x67f80c33u,0xfd742da7u,0x67f80c33u,0x67f80c33u,0x38e3a365u,0x6a4ffeb4u,0xaa644f0au},
        {0x7faf46b6u,0x3306201fu,0x5f28567au,0xaa84a800u,0x84ef718au,0x259fd460u,0x19b86c19u,0xffa8b681u,0x88bd8071u,0x6f878dd9u,0x67f80c33u,0x4ace49bfu,0x32d5503au,0x67f80c33u,0x67f80c33u,0x08d7778cu,0x720ea7d1u,0x308fa6eeu},
        {0x0f25d7b6u,0x8e1649d3u,0xddf361dau,0xd1b7f9d5u,0x5449c928u,0x05fc77a9u,0x0f3182beu,0x97534f3eu,0x09d0e31eu,0x199cacecu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xa4e75560u,0x0b169f19u},
        {0x1c7f908au,0x945b9a8cu,0xe055d7ecu,0x70d38263u,0xcd651072u,0xd608d3f2u,0xd011d27fu,0x75b6cb2cu,0x0afbbd0du,0x67af06efu,0x67f80c33u,0xbe2dbc26u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x7e485555u,0xc913350bu},
        {0x9b46bec2u,0x7258c60au,0xfc73dd70u,0xcdaf4efeu,0x6dad3a2au,0x8e506b51u,0xcf6370e6u,0xc1f1a195u,0x840bdac2u,0x6a989ee1u,0x67f80c33u,0x21231cfdu,0x67f80c33u,0xc7223c5du,0xd66c026du,0x2f5d45a9u,0x86c1826bu,0xc35db64eu},
        {0x48990219u,0x04383b18u,0x58053437u,0xc86aac04u,0x9d61647au,0x749ab913u,0xc87842b7u,0x89d45945u,0x0e34a58cu,0x8c37d4c8u,0x67f80c33u,0x4da3c2a1u,0x67f80c33u,0xd0858508u,0xee1e16bau,0x67f80c33u,0x7c3a0263u,0xa3e18d4au},
        {0x32c86274u,0x86feb00fu,0x2d3c64aeu,0x46ba247fu,0xd14f38f0u,0xff82983fu,0x93c92ae3u,0x80021483u,0xb31fc03du,0xb3f9a020u,0x67f80c33u,0x67f80c33u,0x78a5ed9fu,0xbe837a3du,0x5abca471u,0xd92826dau,0xf8050f24u,0xfdac315cu},
        {0xaee6f8f3u,0x9aefbf2au,0xfb3fe6c2u,0x6640255du,0xef8ea052u,0xef19f40du,0xfd0e6644u,0xcdb97799u,0x1e4e3072u,0xd62ed971u,0x67f80c33u,0x67f80c33u,0xe80dd095u,0x86c2f91bu,0x4794e659u,0xf2b005b8u,0x15c17f76u,0x9926ec7fu},
        {0xd89f100du,0xa3bffb29u,0x0ac2ac21u,0x0bb9bff6u,0x31abb899u,0x24402605u,0x17ee9d78u,0x67f80c33u,0xc65bebe8u,0xc0470808u,0x67f80c33u,0x21c83c17u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x352bf9a5u,0x29fafbd3u,0xa38b17a6u},
        {0xe0509964u,0xc805d8f2u,0xa8167234u,0xdbf6136cu,0x5aaaf5fcu,0xaf874e05u,0xff72a15cu,0x12319331u,0xb6549f2du,0x2afded71u,0x67f80c33u,0xcc1941b4u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x33fe35dau,0x807952bdu,0xe03ba5fdu},
        {0x8ccf8c8bu,0x82c24c80u,0x2194f7ecu,0xfe0a731cu,0xe3ed3b45u,0x073bc151u,0x11c10e98u,0x008f72f3u,0xf6f1d551u,0x3779fa9cu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x430126e6u,0x67f80c33u,0x27d03b7fu,0xc724fc14u,0x3a30f07fu},
        {0x9b58bdbcu,0x554ceb6fu,0x96dbc45fu,0xe5377043u,0xcb29ef4au,0x04734c1au,0xc381974cu,0xef70d35au,0xb7c4c92au,0xa61cab23u,0x67f80c33u,0xa38769d4u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x0846b4dcu,0x0f693a27u,0xb80b06b4u},
        {0xb4522a70u,0xa197b7efu,0xf860dae5u,0x8086bd04u,0x623f4ae9u,0x3f1a68e1u,0x70715b07u,0x122d8e7du,0xf7e3759du,0x585c37f9u,0x67f80c33u,0xeb4adbbcu,0x67f80c33u,0xa736732bu,0x707f46adu,0x67f80c33u,0x4482bb65u,0x540f91c1u},
        {0x098e839bu,0xd06b31a6u,0xd1243747u,0xa2106762u,0xea186321u,0xb1bf062cu,0x67f80c33u,0xd8312952u,0xa757a2ddu,0x5ce7fd75u,0x67f80c33u,0xdfe2cdceu,0x67f80c33u,0x8981c0dfu,0x8517394cu,0x67f80c33u,0x902dd498u,0xca512951u},
        {0xea8e1115u,0x95627058u,0x7347d056u,0xcac793b9u,0xdb3fb69eu,0x11f58b44u,0x3b94e820u,0xf5617d9eu,0x52f98ea6u,0xce75ea3bu,0x67f80c33u,0xc84f092au,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xc9fe8a84u,0xa96c8dc1u,0x0df127e2u},
        {0xde454296u,0xec3bdaa7u,0x047b3be6u,0x3e22f3b2u,0x3735b16fu,0x1b272212u,0x9c482a28u,0x1231ef47u,0x530ec230u,0xc4b4dfeeu,0x67f80c33u,0xb78befdeu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xb8661fb6u,0xfbdffd08u,0x542b90c5u},
        {0x63d8c7c6u,0x1ddfe255u,0x67f80c33u,0xb4f2b519u,0xce0ad639u,0xc7e44ca4u,0xc446fd37u,0x94242d5du,0x04206464u,0xc2b79a98u,0x303f2cb0u,0xef2a8bfcu,0x67f80c33u,0x67f80c33u,0x483c662au,0xfcbd80b5u,0x19761448u,0x4983b4cau},
        {0x7e28a203u,0x0d90d70eu,0x67f80c33u,0x8d850b52u,0x04392b44u,0xc913fe74u,0x9ca8162eu,0xf8e3bfcbu,0x6f3705bbu,0xe9067b90u,0x46fe9c1au,0x6931755bu,0x67f80c33u,0x67f80c33u,0xf2ade838u,0x6bafb92au,0x2a1b94e5u,0xc313de1au},
        {0x3d440208u,0x2e2e99dcu,0x67f80c33u,0x63048d34u,0x43da2935u,0x71159638u,0xd2c7fc0du,0xedc3af68u,0xd8a413f6u,0xa2b3076eu,0x6bde41deu,0x17697589u,0x50a78881u,0x67f80c33u,0x67f80c33u,0x7b63e23eu,0x6dd600d5u,0x736bdef5u},
        {0x9987dc61u,0xab834411u,0x67f80c33u,0x17a51dd3u,0x0a5753e3u,0x7ffcb837u,0x18db314eu,0x5329dde2u,0xfa7ec768u,0x9d980101u,0xb0b0dd28u,0xba2fc6b3u,0x626f246eu,0x67f80c33u,0x67f80c33u,0x12576e06u,0x7ae1928eu,0x1c5fb0c4u},
        {0x9eacb898u,0xefeab39fu,0x6b70f383u,0xfb70b752u,0xb123aa3fu,0xf3eb44c3u,0xce2a144eu,0x84200f04u,0xadc3b912u,0x8487cbfau,0x67f80c33u,0x969f205eu,0x67f80c33u,0xb7199606u,0x1b92d970u,0xea16045eu,0xdc55bda6u,0x25b96bfau},
        {0xee2d6639u,0x2758fc13u,0xe53dabaau,0xa90f16f9u,0xb85585ffu,0xc7dbbb62u,0x5a80e135u,0x5bdce3c4u,0x50f705bfu,0x65998b12u,0x67f80c33u,0xb67211bau,0x67f80c33u,0x7c4a7098u,0x7c285f22u,0x710d4e12u,0x22c90301u,0xc2eb33a6u}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
