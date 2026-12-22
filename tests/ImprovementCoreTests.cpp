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
    // What a musician reads first off a drop, on songs written from scratch: the hook says its head again after four bars, the band keeps its accents
    // under the ceiling of the velocity range, a stab has a body. (Techno and Electro have a grammar of their own)
    {int empty=0,heads=0,same=0,asked=0,top=0,struck=0,thin=0,stabs=0,over=0;
     for(int genre=0;genre<16;++genre){if(isElectronicGenre(genre))continue;for(unsigned seed:{4242u,90001u}){auto song=newProject(genre);song.settings.vocalsPresent=false;generate(song,Scope::song,0,0,seed);
        bool first=true;for(size_t si=0;si<song.sections.size();++si){if(song.sections[si].type!=Section::drop)continue;
            if(first&&song.sections[si].bars>=8){std::set<long> head,back;for(const auto& n:song.tracks[(size_t)leadTrack].clips[si].notes){const long st=(long)std::floor(n.start*4+.36);if(n.velocity<=50)continue;if(st<32)head.insert(st);else if(st>=64&&st<96)back.insert(st-64);}
                bool one=false,five=false;for(long s:head)one=one||s<16;for(long s:back)five=five||s<16;
                if(one){++heads;empty+=!five;for(long s:head){++asked;same+=(int)back.count(s);}}}
            first=false;
            for(int ti:{0,1,3,leadTrack})for(const auto& n:song.tracks[(size_t)ti].clips[si].notes){if(n.articulationKey)continue;++struck;top+=n.velocity>=122;}
            for(int ti:{0,3})for(const auto& n:song.tracks[(size_t)ti].clips[si].notes)if(!n.articulationKey&&n.velocity>60){++stabs;thin+=n.length<.15;}}
        const auto last=song.sections.back();if(genre!=(int)Genre::gospel&&genre!=(int)Genre::neoSoul&&genre!=(int)Genre::chill)for(int ti:{0,1,2,3,leadTrack})for(const auto& n:song.tracks[(size_t)ti].clips.back().notes)over+=n.start+n.length>last.bars*4.-32+1e-8;}}
     std::cout<<"hook: "<<heads<<" heads, "<<empty<<" silent at bar five, "<<100*same/std::max(1,asked)<<"% said again; strokes at the ceiling "<<100.*top/struck<<"%; thin stabs "<<100.*thin/stabs<<"%; notes held into the mix-out "<<over<<"\n";
     require(heads>=16&&empty==0,"the hook falls silent where its phrase starts again");
     require(same*100>=asked*60,"the hook does not say its head again after four bars");
     require(top*200<=struck,"the band is flat against the top of the velocity range");
     require(thin*20<=stabs,"stabs too short to have a body");
     require(over==0,"a stroke is held into the rhythm-only end of the outro");}
    // The hook arrives in time: the first drop of a new song does not wait for the fourth minute, what stands before it is still a whole introduction, a form
    // written by hand is not touched, and a target length is still met
    {double latest=0;for(int genre=0;genre<16;++genre)for(unsigned seed=1;seed<=6;++seed){auto song=newProject(genre);generate(song,Scope::song,0,0,seed*7717u);
        int bars=0;for(const auto& sec:song.sections){if(sec.type==Section::drop)break;require(sec.bars>=8,"a section before the first drop lost its phrase");bars+=sec.bars;}
        const double minutes=bars*4/song.settings.bpm;latest=std::max(latest,minutes);require(minutes<=2.75,"the first drop comes too late");require(bars>=24,"the first drop comes with no introduction");
        if(seed==1&&genre%4==1){auto asked=newProject(genre);asked.settings.targetEnabled=true;asked.settings.targetSeconds=390;asked.settings.targetToleranceSeconds=5;generate(asked,Scope::song,0,0,seed*7717u);
            require(std::abs(asked.secondsAt(asked.length())-390)<=5+1e-6,"the hook in time moved the target length");}
        if(seed==1&&genre%4==3){auto mine=newProject(genre);mine.sections={{Section::intro,32,"A"},{Section::main,64,"B"},{Section::breakdown,16,"C"},{Section::main,40,"D"},{Section::drop,16,"E"},{Section::outro,16,"F"}};for(auto& t:mine.tracks)t.clips.assign(6,{});mine.normalise();
            generate(mine,Scope::song,0,0,77u);require(mine.sections.size()==6&&mine.sections[4].type==Section::drop,"a form written by hand was rearranged");}}
     std::cout<<"the latest first drop: minute "<<latest<<"\n";}
    // The same song on every platform: the same genre and seed write the same notes with GCC, Clang and MSVC
    // (an evaluation order left open by C++, or a library difference, once gave macOS other piano riffs).
    // Every genre, two seeds each.
    {static const std::uint32_t expected[32][18]{
        {0x2abe32e1u,0x916bb8b5u,0x322431d8u,0x1850ed77u,0xedf975eau,0xd157cd46u,0xb44abec7u,0x67f80c33u,0x98ec9011u,0xce282bc3u,0x67f80c33u,0x1e8b40fau,0x67f80c33u,0xc0c1f71eu,0x67f80c33u,0x6a59cad8u,0x015c2f76u,0x9c5c4a49u},
        {0xda0abd08u,0xf4d1193bu,0xf25ae9acu,0xdd52cd72u,0xa04648efu,0x5955492au,0x3db3997fu,0x67f80c33u,0x9f83e737u,0x94135725u,0xfc0ab9f8u,0xdb34a20bu,0x67f80c33u,0x8a52e725u,0x67f80c33u,0x37f5d440u,0xcd9035f2u,0x83f8b6a9u},
        {0xc7c9474au,0xd36eeccdu,0x0d23748bu,0x20f1141fu,0x880768d2u,0x79e37ff8u,0x3b6faca5u,0xd042b672u,0xcdaa8d8du,0x8eb1e302u,0x67f80c33u,0x67f80c33u,0x884f7da5u,0x3c1706fcu,0x67f80c33u,0xea83b386u,0x72a5ea71u,0x68df0af9u},
        {0x6bd6cebdu,0xc19c6efeu,0x51eac3ddu,0x9a92e58eu,0xabfb1ae4u,0xe2bf3fe5u,0x8bf460beu,0x67f80c33u,0x08fa6353u,0x23fb7598u,0x67f80c33u,0x8b2bc128u,0xc8baa611u,0x5d398067u,0x67f80c33u,0x3f47d04bu,0xc2909ea5u,0x9c887017u},
        {0x8d181105u,0xe2b53182u,0xe9ec6e93u,0xaac239ffu,0x575281feu,0xacaef0c8u,0x93c92ae3u,0x420ff09fu,0x3c3c2c79u,0x0d94bc0eu,0x67f80c33u,0x283783d3u,0x0ae805bbu,0x67f80c33u,0x67f80c33u,0x946044c4u,0xae8c7657u,0xa5537934u},
        {0xf261f772u,0x9d85e92au,0xa1648ae2u,0xda20cae7u,0x808ac700u,0x1a30d9a5u,0xbd11fd56u,0xf829d59fu,0x9fd8aa1du,0x93baf0beu,0x67f80c33u,0x8c78028cu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x1d1a4121u,0xb61d7330u,0xeff45e62u},
        {0xbfe11e47u,0x8e2d252fu,0x2d9cb5d4u,0x26ae26d5u,0xe86d4b5bu,0xaebe76ecu,0xb83cd45fu,0x67f80c33u,0xbc4d8af9u,0xcd5f34c4u,0x6cdbcde2u,0x67f80c33u,0x76aeb13du,0x67f80c33u,0x67f80c33u,0x0ab3e6dcu,0x886b9ba5u,0xa477c7a0u},
        {0x63bd969eu,0xebf04f7fu,0x1df6eb72u,0xefda7067u,0xcb8bbcccu,0x4ccdc189u,0x59cd06d0u,0x4df5208au,0x9316c9a3u,0xb41a1bf2u,0x2f25c1c8u,0x0916c41du,0xd1671ecbu,0x931449afu,0x1d1a6c14u,0xe4a6a84au,0x2eb7f7f8u,0xd9bab4abu},
        {0x35f234beu,0x2c17899fu,0x67f80c33u,0x44b91d60u,0x033a5d4au,0x858cfff5u,0x7d4185b1u,0x67f80c33u,0x9d54e00du,0x823486a4u,0xc9ac3ee2u,0xb40aa7eau,0x67f80c33u,0x67f80c33u,0x03500a4fu,0x2b474b2cu,0x4a3a8895u,0x1dc2eb87u},
        {0x658498a4u,0x69816db4u,0x67f80c33u,0xd700e083u,0x048b98dau,0xe6f3f05eu,0xda40d26du,0xfcf3cfc0u,0x39bdefb7u,0xa349f155u,0xdb2a02ceu,0x92d6640bu,0x28f1cb8cu,0x67f80c33u,0x67f80c33u,0x43a588ebu,0xd8f0d850u,0x48feba73u},
        {0x1cfc1b42u,0x2a461a92u,0x6e1e686fu,0x38f8929fu,0xa1595c7du,0x1f7a3e31u,0xed22c479u,0x67f80c33u,0x418ec14au,0x6e4eac1fu,0x67f80c33u,0x67f80c33u,0x413cd994u,0x67f80c33u,0x67f80c33u,0x71889795u,0x7d0cda94u,0xf964423cu},
        {0xd97d4c54u,0xa7ef7bb3u,0x3c00415fu,0x28ffd0efu,0x1f2bf2d7u,0xb6ab1a4cu,0xe3894077u,0xd6b89418u,0x0260fc3bu,0xde71c414u,0xa04c51b3u,0xbe5ccedbu,0x9f7f1fbeu,0x67f80c33u,0x67f80c33u,0xdb711c0cu,0xba59df26u,0x48e3b003u},
        {0x87529480u,0x33aaf6d1u,0x409ea84fu,0xda11075eu,0x5ff861c5u,0x7b20987bu,0x6f2c29f6u,0x744cfef9u,0x489a5f0bu,0xc26df26cu,0x67f80c33u,0x4fefa2f0u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x7e7d6e99u,0xe5252b01u},
        {0x269429dcu,0x591ff8d9u,0xe5f13cbcu,0xa69fda8eu,0x6f4e0f07u,0x18ec24ccu,0xad6dbc65u,0x41200ecbu,0xadf71135u,0x3c2f0897u,0x67f80c33u,0xd5f61c4bu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x3845cffeu,0xfa96a7c2u},
        {0x584d88afu,0x152218f6u,0x24cd795bu,0xb4f57015u,0x81af4c46u,0xb5caf296u,0x60fdaa9eu,0x42b3b118u,0x9ae64d7au,0xeca364f9u,0xa6b5e624u,0x4f93ab51u,0x67f80c33u,0x609fc344u,0xe1670d77u,0xf9146865u,0xecf8691cu,0x2d01fcd8u},
        {0xf7a8e37cu,0x2ab06258u,0x34aafcfau,0x4c98a5b7u,0x06e1f14au,0xe7caa7b3u,0xfd445f4cu,0x27271d4fu,0x9b8feabdu,0x069b5781u,0x67f80c33u,0x491a695fu,0x67f80c33u,0xe5c93ec5u,0x67f80c33u,0x67f80c33u,0x980ed33bu,0x4d6a8364u},
        {0x81d15ef2u,0x42aa3823u,0xef6a423au,0x2ffcc240u,0x78c621b7u,0x1d30aba2u,0x93c92ae3u,0xb6269eb6u,0x9deef056u,0x5f04e4b3u,0xd9988619u,0x67f80c33u,0xaa8ae605u,0x41dbd004u,0xaa8067b7u,0xc34d495cu,0x03b942a5u,0x7b93c7e1u},
        {0x1ffad849u,0xcf3463f0u,0x48e7f55fu,0xcc49fb88u,0x9982349du,0x557901b1u,0xfd0e6644u,0xf261d45du,0xe660383cu,0xe314916au,0xa4412156u,0x67f80c33u,0xf04358f7u,0xeb629badu,0xbdabd6ebu,0xb33a453bu,0xe10d71a0u,0xaa759d8bu},
        {0xc33d6116u,0xa77ddf2fu,0x90a9759au,0xdd4a3990u,0xddc09e21u,0x3ef72b91u,0xcdc45be9u,0x67f80c33u,0x8cf4c9edu,0xd1fd8afcu,0xa1bc73c1u,0x292d3123u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xf7ec013au,0x9e4ace50u,0x85633ed2u},
        {0x0ab14073u,0x6a541dd0u,0x98533977u,0x2b2dbe35u,0x9a2e2dafu,0x0735250cu,0xfc8ccdddu,0x8b9c5db3u,0x868f627fu,0x4bf65f3cu,0x67f80c33u,0xcaf26bc3u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xd503be12u,0x9fb62f03u,0x72e3f2d3u},
        {0x00b9b08eu,0xe09d62d8u,0x6e6f36c9u,0x29823400u,0x6653d032u,0x5b0a7bdcu,0xcd6a0329u,0x09734b48u,0xc3b5819fu,0x9c262313u,0x67f80c33u,0x67f80c33u,0xcd298024u,0x8e1bc483u,0x67f80c33u,0xbc900413u,0xa3dd34eau,0x501125a8u},
        {0x6fd272bbu,0x5a401426u,0xc8f9316bu,0xe366fdbdu,0xfb55b8d5u,0xd40d4191u,0x3f7f8383u,0xaad399bau,0xac1ee25du,0xcfcba098u,0x67f80c33u,0x89b22cd9u,0xc908e74eu,0x67f80c33u,0x67f80c33u,0x99148cb1u,0x311476cau,0x02003c90u},
        {0xa66c0cfbu,0x894a76f1u,0x403fb042u,0x5aa4418bu,0xfd1cabb1u,0x5abc5bd1u,0x72b4af98u,0x7541175au,0xf2b8c1fbu,0xd46008b8u,0x67f80c33u,0x1669b731u,0x67f80c33u,0xb7848487u,0xc91070c9u,0x67f80c33u,0xe18d3e7au,0x05f5598bu},
        {0xa7865c69u,0xdc36bcbcu,0x0bd150d3u,0xc4c3e467u,0x69653b84u,0x24a9cc92u,0x67f80c33u,0x1ae9457cu,0x241fbf25u,0xa06d2144u,0x67f80c33u,0x0fa8a6dfu,0x67f80c33u,0xd95682c9u,0x56e69e54u,0x67f80c33u,0x8fabdcddu,0x58c2cf89u},
        {0x68000e24u,0xb53c3ab5u,0xfbf862d1u,0x3c6d80b5u,0xd5744b29u,0x2eee4a92u,0x57a5a1b1u,0x9ce5d06au,0x1e3de677u,0x8a1933c7u,0x67f80c33u,0x9fda6b90u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xba1064cbu,0x6d638fa3u,0xfb7c2c35u},
        {0x4414ef38u,0xb0edbb01u,0x93b55a14u,0x629bb881u,0x782137dfu,0x3044ee42u,0xdc7fccd1u,0xebc22c05u,0xdf675b90u,0x8a84c338u,0x67f80c33u,0x8f6df3c3u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x500ee421u,0xa6369cbau,0x78b0f61fu},
        {0xab9d4885u,0x7402b5ceu,0x67f80c33u,0x7e12deaeu,0x27bc5c91u,0x14915f96u,0x5e6cd1cfu,0x12eff0f5u,0xee68b354u,0x12c38294u,0xcb798990u,0x481cb411u,0x67f80c33u,0x67f80c33u,0x660a7cc0u,0x5c03d1a8u,0x5b1ee4a2u,0x4086ff14u},
        {0x5dcfd3e5u,0x189ee8d6u,0x67f80c33u,0x80d7da5du,0x04392b44u,0xba856e52u,0xf5eaaf4au,0xbcd3b5a8u,0x5c1b2895u,0xa11666b2u,0xe1458628u,0xfdcd49b2u,0x2e91571au,0x67f80c33u,0xb8aa33b4u,0x4b47cda3u,0xd634adcau,0x7582e8bcu},
        {0xad8dad9bu,0x820ce13au,0x67f80c33u,0xc20a376au,0xe46987f1u,0xe17027a6u,0x456c015cu,0xbdb70ec3u,0xe2daf442u,0x54369a73u,0x628a7520u,0xa9dfd044u,0x32b3ddf5u,0x67f80c33u,0x67f80c33u,0x93ceff08u,0x08c7395eu,0xbd411666u},
        {0x937d9e89u,0xf41bfbedu,0x67f80c33u,0x716095f5u,0x0a5753e3u,0xc252f0fdu,0xb4287d79u,0x64288876u,0xf5f668e4u,0x53cb0101u,0x23dbbef4u,0xd2a218f2u,0xb03b78f7u,0x67f80c33u,0x67f80c33u,0xd5f3ce82u,0x0568ae70u,0xcbfde4d5u},
        {0x5ab0f451u,0xae8c0118u,0xa069f7ffu,0x7622ab7cu,0xabbd8f87u,0x01dd5d23u,0xecf9b458u,0xd01b424cu,0x73494e3au,0xe26086e3u,0x67f80c33u,0x5df61d7au,0x5f0a5671u,0x271f658bu,0x887e25f9u,0x88ad37cbu,0x10c014d1u,0x9fb3b82eu},
        {0x25c1bf37u,0xff9da8e5u,0x8e6d4d40u,0x2f4358bcu,0xf4db8afdu,0xe31b9450u,0x21cd9f58u,0x9a1c9965u,0x40dc6745u,0x71fd0d41u,0x67f80c33u,0x6a12e648u,0xb82e3e21u,0x867eff54u,0x96c6975bu,0xc61eb2e7u,0x0735f49au,0x8343b374u}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
