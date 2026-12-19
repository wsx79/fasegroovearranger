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
        {0xae033099u,0x769d7d69u,0xaceec2afu,0x847e0cb7u,0xb959d5f8u,0xf1c13882u,0x8f5dd604u,0x67f80c33u,0xfaed76e1u,0xe6e84d5au,0x67f80c33u,0xcb087dc8u,0x67f80c33u,0xbaefb98cu,0x67f80c33u,0xdde6e5acu,0xd8f9de5eu,0x6dfa692bu},
        {0x41b81a39u,0x3c61eda3u,0x87348c06u,0xaa2b17c0u,0xa8e39e7au,0xf1eb8f43u,0x0a9328cbu,0xc1c142c7u,0x7c53af02u,0x76c5c5e9u,0x67f80c33u,0xeb34cd5cu,0x67f80c33u,0xc67cc55fu,0x67f80c33u,0x250454b3u,0x80786d39u,0x417f0a28u},
        {0x4274c350u,0xff6f3a0bu,0x2a9372c6u,0xea41e92du,0x75bb80e2u,0x1638d12eu,0x684cf8d2u,0x4b08863bu,0xf1b55c7du,0xda36a0a9u,0x67f80c33u,0x67f80c33u,0xe6daced7u,0x3d64e9e9u,0x67f80c33u,0x2e216eb6u,0x41ab60a3u,0xe5e7699du},
        {0x3844365du,0xed94f5fau,0xc0050dbbu,0xf1071f35u,0xeb2314e7u,0x1d421a62u,0x12f6ea6cu,0x67f80c33u,0xcd19e827u,0x74b8f240u,0x67f80c33u,0x45214cdcu,0x673a213bu,0x7317b4d1u,0x67f80c33u,0x884d6457u,0x3ef99a1eu,0xca972101u},
        {0x074d8507u,0xc32b610bu,0xeab54f57u,0x15572a26u,0x9635080au,0x214a0d07u,0x93c92ae3u,0x4e905080u,0xe1021f75u,0xeac3507bu,0x67f80c33u,0x03113dacu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xdae24babu,0xb56a377du,0x3b1f4d72u},
        {0xbc8696a6u,0x6659bd0cu,0x040336bbu,0xa4d16104u,0x93a7e70cu,0x704661a1u,0xbd11fd56u,0x5c0316e9u,0x5501029bu,0x38be178au,0x67f80c33u,0xb83ffcaau,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xb83c1936u,0x041afdbdu,0x00efa9b8u},
        {0xd7f1f465u,0xb1d53c6au,0x9576fae1u,0x96525f8eu,0x6989463du,0xe050c410u,0x49af3479u,0xb42571e0u,0x01974de3u,0x5f17e144u,0x67f80c33u,0x67f80c33u,0xb84d4e0au,0x67f80c33u,0x67f80c33u,0x1cdce048u,0x4016564cu,0x6be8e262u},
        {0xb25c1f81u,0x6721db0bu,0x2daa1681u,0x86429b60u,0xa71ed50au,0xa233abd9u,0x034b47e3u,0x31d6d1a9u,0x8ea5be52u,0xa699e33au,0x67f80c33u,0x6bd71aacu,0x9f083589u,0xe2acf4ebu,0x307ef4efu,0x84c94da4u,0xaf5ec97bu,0x4f8d41e5u},
        {0xf25132a7u,0x08e4902du,0x67f80c33u,0x6b62ae58u,0x567b12c4u,0xf3053ba3u,0x73f6cff9u,0x23f84aeau,0x985bbf7au,0xa28fc249u,0x67f80c33u,0x4ac6cce3u,0x67f80c33u,0x67f80c33u,0x53b2357au,0xc53a0ce0u,0x0d86108bu,0x9bfb9512u},
        {0xac2081b3u,0xae4febadu,0x67f80c33u,0x03b42965u,0x352c962cu,0xe95f2ce3u,0x58697fffu,0xb52e3901u,0x9eaee650u,0xf39355e4u,0x67f80c33u,0xaf5bb05bu,0xb3536103u,0x67f80c33u,0x67f80c33u,0x1440ecf3u,0x130ca7ecu,0x108b3105u},
        {0xcb34ac4fu,0x404c6505u,0xb0b91832u,0x199e553du,0x5ac43693u,0xb5962f99u,0x72220696u,0x67f80c33u,0x3ce17537u,0x940e19ecu,0x67f80c33u,0x67f80c33u,0x40086b5bu,0x67f80c33u,0x67f80c33u,0x38e3a365u,0x6a4ffeb4u,0x685fa4acu},
        {0x50737c14u,0xcc456ab4u,0x2834cd33u,0x1f75ea4bu,0xe999e5f0u,0x47dd61bfu,0x880846ffu,0xffa8b681u,0x4ec3b311u,0x7d0ee098u,0x67f80c33u,0x4ace49bfu,0xd08eb418u,0x67f80c33u,0x67f80c33u,0x08d7778cu,0x720ea7d1u,0xd0593fd8u},
        {0x3c34ae6au,0x5c695382u,0xe36b9e2fu,0xf3c0e9c1u,0xd66e7a07u,0x70c77666u,0x0f3182beu,0x8ddb9767u,0x304e2c61u,0xfc64c26fu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xa4e75560u,0xadc494aau},
        {0xb7256006u,0xaf6fd2ebu,0x2d785367u,0xa1feeb78u,0xc26c6062u,0x8716560bu,0xd011d27fu,0x51460451u,0xff698c33u,0x01a635eeu,0x67f80c33u,0xbe2dbc26u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x7e485555u,0xf8bfb98fu},
        {0xc25a49abu,0xffc818acu,0x7a4c331au,0x1f71ed0bu,0x8a79854eu,0xad59970cu,0x1fb1b146u,0xe0e68fadu,0x840bdac2u,0x69c49f72u,0x67f80c33u,0x2d662754u,0x67f80c33u,0x50725affu,0xd66c026du,0x85631a91u,0x86c1826bu,0xa92ffbb1u},
        {0x3cb3515du,0x3b7ee30du,0xca1ad7e9u,0x339051b6u,0x5da2e0beu,0xffca1ec5u,0x22d9ad53u,0xb620c6b9u,0x0e34a58cu,0xf41c6814u,0x67f80c33u,0x0ed84234u,0x67f80c33u,0xd5259372u,0xee1e16bau,0x67f80c33u,0x7c3a0263u,0xcbacc7d2u},
        {0x41b817ffu,0xdaf0f9ffu,0x2c3dd962u,0x9ba8a078u,0x294ab187u,0xc5e22627u,0x93c92ae3u,0x80021483u,0x565fac48u,0xa268ee1fu,0x67f80c33u,0x67f80c33u,0x0e83e4cfu,0xd25261b3u,0x7f9fc6dcu,0xd92826dau,0xf8050f24u,0xb6b1a294u},
        {0xb2201447u,0xa6eb2d35u,0xd69f24a4u,0x61dd88c7u,0xfac15884u,0xd5152304u,0xfd0e6644u,0xcdb97799u,0x9c00acebu,0xfd01dfafu,0x67f80c33u,0x67f80c33u,0xe125607fu,0xd27c02fbu,0x63e04932u,0xf2b005b8u,0x15c17f76u,0xac67b35du},
        {0xb92dee24u,0xbe35fc11u,0x38d5ea11u,0x77a36010u,0x6a5296bbu,0xf76d3c31u,0x17289c26u,0x67f80c33u,0x51a29841u,0xe5f5bb41u,0x67f80c33u,0x81ac5dc9u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x352bf9a5u,0x29fafbd3u,0x6039b672u},
        {0x0bd93179u,0xeba70851u,0x04d89996u,0x30b62d9eu,0x5c8caf35u,0xdd497cb1u,0xc34619e3u,0x12319331u,0x79479a08u,0x952433e1u,0x67f80c33u,0xd9af90ceu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x96d73880u,0x807952bdu,0x65fe0ab9u},
        {0x0e42d4bbu,0xd0402a08u,0x22c6b283u,0xe8d09009u,0x9b2d76efu,0xb0587557u,0xb883e2a0u,0x62e28612u,0xfa7ef6bbu,0x3779fa9cu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x427588aau,0x67f80c33u,0x27d03b7fu,0xc724fc14u,0x8e19e255u},
        {0xafdd715du,0xd9238587u,0xaca54293u,0x821f8767u,0x2f57a18au,0x77fe7127u,0xc381974cu,0x47f39668u,0xefa0b933u,0xa61cab23u,0x67f80c33u,0xfb98895fu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x0846b4dcu,0x0f693a27u,0x8c43746du},
        {0x61c1191du,0x68d4871bu,0x537a56c7u,0x7d49e3e1u,0xdf383baeu,0xa39caa97u,0xc757fc25u,0x122d8e7du,0xf7e3759du,0x5068891du,0x67f80c33u,0x2cdb06abu,0x67f80c33u,0x25ba6db9u,0x707f46adu,0x67f80c33u,0x4482bb65u,0x40040988u},
        {0x3d5ad45eu,0xff8f2c21u,0x321984c0u,0x69e4b7aau,0xff061b28u,0xb1bf062cu,0x67f80c33u,0x78bfee4du,0xa757a2ddu,0x029fe02du,0x67f80c33u,0x056f3040u,0x67f80c33u,0x8981c0dfu,0x8517394cu,0x67f80c33u,0x902dd498u,0x228eb21cu},
        {0x503ac8f4u,0x4218bf96u,0x6add15aau,0x4b5f2b1eu,0x24b62736u,0xc9c4f39cu,0x9c44a3e9u,0x9ba9f7dau,0x1abe253bu,0x8a1f2cfau,0x67f80c33u,0x3be6467cu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x34909416u,0x5c131ce2u,0x9ec3fc98u},
        {0x6b9b6448u,0x12b97849u,0x8e404309u,0xf40c497fu,0xdbb680e2u,0x17e38ca9u,0x275de85au,0x3d43a5c8u,0xdcc921d7u,0x802db599u,0x67f80c33u,0xb78befdeu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xb8661fb6u,0xfbdffd08u,0x79fe032cu},
        {0x11e8955du,0x28b5ec46u,0x67f80c33u,0x1f33ea3du,0xeec3219eu,0x891cf92fu,0x9a1e2c41u,0xe4fed1dbu,0x61145ff1u,0xb9675547u,0x303f2cb0u,0x34c886ddu,0x67f80c33u,0x67f80c33u,0x483c662au,0x1f215458u,0x19761448u,0x9a1c1052u},
        {0x0e6ef61fu,0x39a9ccb6u,0x67f80c33u,0xb710a70eu,0x001ea7eeu,0x15b3024au,0x99bbe3beu,0x4b300ffeu,0x3564a0a9u,0x4b23b5f0u,0x46fe9c1au,0xa89dfebdu,0x67f80c33u,0x67f80c33u,0xf2ade838u,0xe18093a1u,0x2a1b94e5u,0x4cb0e9b5u},
        {0xb8f359f8u,0xf7a96aaeu,0x67f80c33u,0x12047f3fu,0x8c97fae8u,0x6c6a1ce8u,0x4a4bb4d2u,0xf5ecb128u,0xe3fc03aeu,0xdb63062du,0x6bde41deu,0xc21dae6cu,0x50a78881u,0x67f80c33u,0x67f80c33u,0xa506c849u,0x6dd600d5u,0x0283ed05u},
        {0xce7b15c6u,0x85f28adau,0x67f80c33u,0xbc025a7cu,0xf12093a6u,0xa6e9f813u,0x2af04868u,0x99c9a466u,0x5699febcu,0x017a4427u,0xb0b0dd28u,0x65a0b246u,0x626f246eu,0x67f80c33u,0x67f80c33u,0xd8300943u,0x7ae1928eu,0x2f6ace86u},
        {0x331b8a6fu,0x384426abu,0xfbd987d0u,0x6143a6ecu,0xfd1cc664u,0xdfcf824fu,0x898ace9cu,0xabd231b6u,0xadc3b912u,0xe7191b7bu,0x67f80c33u,0xdc5d23b8u,0x67f80c33u,0xb2035b6au,0x095afe4fu,0x4af07e92u,0xdc55bda6u,0xaada499eu},
        {0x97616db1u,0x32e30d37u,0x7f89a838u,0x88f7a421u,0x92e547dbu,0xc7dbbb62u,0x90658505u,0x7a9c755fu,0x50f705bfu,0x1b925451u,0x67f80c33u,0x36c6b7bbu,0x67f80c33u,0x6463958bu,0xecdba165u,0xb7bcd394u,0x22c90301u,0xc68e154cu}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
