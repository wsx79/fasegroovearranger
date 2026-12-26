// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/core/Project.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include <cmath>
#include <map>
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
    {// A clip stretched over the next one, exactly to where one of its notes ends: nothing is left of that note, and nothing may hang.
     Project cover;cover.normalise();auto& part=cover.tracks[17];part.freeTimeline=true;Clip below,above;above.position=60;above.span=19.5;above.notes={{0,1,60,100,0}};
     below.position=72;below.span=12;below.notes={{2.527281298,1.482625764,72,108,0},{6.5245247373,std::nextafter(7.5,8.)-6.5245247373,72,89,0},{std::nextafter(12.,0.),1,74,90,0}};part.clips={above,below};
     std::map<int,int> on;int strokes=0;for(const auto& e:events(cover,17)){if(e.controller>=0)continue;if(e.velocity>0){++on[e.pitch];++strokes;}else --on[e.pitch];require(on[e.pitch]>=0,"a release plays before its attack under a covering clip");}
     require(strokes==1,"a note with nothing left under a covering clip still plays");for(const auto& [pitch,left]:on)require(left==0,"a note hangs under a covering clip");}
    Project c;c.normalise();c.tracks[0].freeTimeline=true;Clip clip;clip.span=8;clip.notes={{0,8,60,100,0}};clip.expression[0].enabled=true;clip.expression[0].points={{0,1,0},{4,1,0},{4.25,0,0}};clip.expression[2].enabled=true;clip.expression[2].points={{0,.5,0},{4,1,0},{8,.5,0}};c.tracks[0].clips={clip};const auto e=events(c,0);require(std::any_of(e.begin(),e.end(),[](const TimedEvent& x){return x.controller==64&&x.velocity==127;}),"sustain curve omitted");require(std::any_of(e.begin(),e.end(),[](const TimedEvent& x){return x.controller==128&&x.velocity>8192;}),"pitch bend omitted");const auto midi=midiFile(c,0);require(std::find(midi.begin(),midi.end(),0xe0)!=midi.end(),"export lost pitch bend status");require(c.splitClip(0,0,3)==1,"expression split failed");require(std::abs(c.tracks[0].clips[1].expression[2].valueAt(0)-clip.expression[2].valueAt(3))<1e-9,"expression split lost chase value");
    clip.audioOffset=2;clip.audioDuration=4;clip.clipFadeIn=.4;clip.clipFadeOut=.7;c.tracks[0].clips={clip};c.splitClip(0,0,3);require(c.tracks[0].clips[0].clipFadeIn==.4&&c.tracks[0].clips[0].clipFadeOut==0&&c.tracks[0].clips[1].clipFadeIn==0&&c.tracks[0].clips[1].clipFadeOut==.7,"split did not preserve only outer user fades");
    c.tracks[0].clips[0].span=maxClipBeats;c.tracks[0].clips[0].expression[2].points={{0,.5,0},{maxClipBeats,.6,0}};const auto bounded=events(c,0);require(bounded.size()<20000,"long MIDI curve expansion is not bounded");

    // Section harmony must reach guitar/lead as well as the piano engines.
    {auto scoped=newProject(1);scoped.sections={{Section::main,3,"A"},{Section::main,4,"B"}};scoped.normalise();for(auto& t:scoped.tracks){t.engine.pattern=0;t.engine.riffSeed=123;t.engine.pedalCC=true;}generate(scoped);
     auto global=scoped;auto& h=scoped.sections[1].harmony;h.enabled=true;h.key=6;h.scale=0;h.chordCount=2;h.chordSteps=32;h.degrees={0,4,0,0,0,0,0,0};
     global.settings=resolveSectionHarmony(scoped,1);generate(scoped,Scope::section,0,1,0);generate(global,Scope::section,0,1,0);
     for(int track:{0,1,2,3,leadTrack})require(!scoped.tracks[(size_t)track].clips[1].notes.empty()&&scoped.tracks[(size_t)track].clips[1].notes==global.tracks[(size_t)track].clips[1].notes,"section harmony diverges from equivalent global harmony");
     // The pedal follows the section's own harmony: a chord ringing towards its change (beat 20: eight beats into the section) lifts there.
     auto& bars=scoped.tracks[0].clips[1];bars.locked=true;bars.loopSource.clear();bars.loopLength=bars.loopPhase=0;bars.notes.clear();for(int pitch:{60,64,67}){bars.notes.push_back({6.5,1.2,pitch,90,0});bars.notes.push_back({8.6,.25,pitch,90,0});}
     const auto lifts=[](const Project& song){std::vector<double> at;bool down=false;for(const auto& e:events(song,0))if(e.controller==64){if(e.velocity<64&&down)at.push_back(e.beat);down=e.velocity>=64;}return at;};
     const auto own=lifts(scoped);scoped.sections[1].harmony.chordSteps=64;const auto longer=lifts(scoped);
     require(std::any_of(own.begin(),own.end(),[](double b){return std::abs(b-20)<1e-8;})&&std::none_of(longer.begin(),longer.end(),[](double b){return std::abs(b-20)<1e-8;})&&std::any_of(longer.begin(),longer.end(),[](double b){return std::abs(b-20.6)<1e-8;}),"section pedal ignores chord duration");}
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
    // In the club styles about one song in five reaches its last drop by subtraction (drums, bass and hook alone for four bars, the
    // band on the fifth); the others by addition. Both kinds exist, and the band always returns. A chorus or an anthem never strips.
    for(auto genre:{Genre::jackinHouse,Genre::gospel}){int subtract=0,add=0;for(unsigned seed=1;seed<=(genre==Genre::gospel?8u:20u);++seed){auto song=newProject((int)genre);song.sections={{Section::intro,8,"Intro"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop 2"},{Section::outro,8,"Outro"}};song.normalise();generate(song,Scope::song,0,0,seed*7919u);
        const double from=song.sectionStart(3);auto plays=[&](int ti,double a,double b){for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes)if(at+n.start>=a-1./32.&&at+n.start<b-1./32.)return true;}return false;};
        if(!plays(17,from,from+16))continue;
        const bool bare=!plays(0,from,from+16)&&!plays(2,from,from+16)&&!plays(3,from,from+16);
        if(bare){++subtract;require(plays(4,from,from+16)&&plays(1,from,from+16)&&(plays(0,from+16,from+32)||plays(2,from+16,from+32)||plays(3,from+16,from+32)),"a subtracted climax loses its groove or never brings the band back");}else ++add;}
     if(genre==Genre::gospel)require(subtract==0&&add>0,"a gospel song opens its final chorus without the band");
     else require(subtract>0&&add>subtract,"the songs' climaxes are not a choice per song");}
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
    // What a musician reads first off a drop, on songs written from scratch: the hook is said again after four bars, by the lead or by the hand that takes it, the band keeps its accents
    // under the ceiling of the velocity range, a stab has a body. (Techno and Electro have a grammar of their own)
    {int empty=0,heads=0,handed=0,same=0,asked=0,top=0,struck=0,thin=0,stabs=0,over=0;
     for(int genre=0;genre<16;++genre){if(isElectronicGenre(genre))continue;for(unsigned seed:{4242u,90001u}){auto song=newProject(genre);song.settings.vocalsPresent=false;generate(song,Scope::song,0,0,seed);
        bool first=true;for(size_t si=0;si<song.sections.size();++si){if(song.sections[si].type!=Section::drop)continue;
            if(first&&song.sections[si].bars>=8){std::set<long> head,back;for(const auto& n:song.tracks[(size_t)leadTrack].clips[si].notes){const long st=(long)std::floor(n.start*4+.36);if(n.velocity<=50)continue;if(st<32)head.insert(st);else if(st>=64&&st<96)back.insert(st-64);}
                bool one=false,five=false;for(long s:head)one=one||s<16;for(long s:back)five=five||s<16;
                // (the keys or the guitar may ask in its place: then theirs are the strokes that say it)
                if(one&&!five){long call=0;for(long s:head)call+=s<16;for(int ti:{0,3}){std::set<long> hand;for(const auto& n:song.tracks[(size_t)ti].clips[si].notes){const long st=(long)std::floor(n.start*4+.36);if(!n.articulationKey&&n.velocity>50&&st>=64&&st<80)hand.insert(st-64);}
                        long said=0;for(long s:head)said+=s<16&&hand.count(s);if(!five&&said*3>=call*2){five=true;++handed;back.insert(hand.begin(),hand.end());}}}
                if(one){++heads;empty+=!five;for(long s:head){++asked;same+=(int)back.count(s);}}}
            first=false;
            for(int ti:{0,1,3,leadTrack})for(const auto& n:song.tracks[(size_t)ti].clips[si].notes){if(n.articulationKey)continue;++struck;top+=n.velocity>=122;}
            for(int ti:{0,3})for(const auto& n:song.tracks[(size_t)ti].clips[si].notes)if(!n.articulationKey&&n.velocity>60){++stabs;thin+=n.length<.15;}}
        const auto last=song.sections.back();if(genre!=(int)Genre::gospel&&genre!=(int)Genre::neoSoul&&genre!=(int)Genre::chill)for(int ti:{0,1,2,3,leadTrack})for(const auto& n:song.tracks[(size_t)ti].clips.back().notes)over+=n.start+n.length>last.bars*4.-32+1e-8;}}
     std::cout<<"hook: "<<heads<<" heads, "<<empty<<" silent at bar five, "<<handed<<" asked by another hand, "<<100*same/std::max(1,asked)<<"% said again; strokes at the ceiling "<<100.*top/struck<<"%; thin stabs "<<100.*thin/stabs<<"%; notes held into the mix-out "<<over<<"\n";
     require(heads>=16&&empty==0,"the hook falls silent where its phrase starts again");require(handed>0&&handed*3<=heads*2,"the same player asks again in every song");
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
    // The hook comes back in every song, the hand keeps its grip and the tune can be sung: two drops at least in every genre and never two of them with
    // the same build-up alone in between (the jack goes from groove to groove); a guitar chord repeated within the bar keeps its strings; no step of the lead is wider than an octave
    {int once=0,rushed=0,heads=0,cut=0;double steps=0,wide=0,again=0,moved=0;for(int genre=0;genre<16;++genre)for(unsigned seed=1;seed<=4;++seed){auto song=newProject(genre);generate(song,Scope::song,0,0,seed*15485863u+(unsigned)genre);
        int drops=0;const auto& form=song.sections;for(size_t i=0;i<form.size();++i)if(form[i].type==Section::drop&&(!i||form[i-1].type!=Section::drop)){++drops;rushed+=genre!=(int)Genre::jackinHouse&&i>1&&form[i-1].type==Section::buildup&&form[i-2].type==Section::drop;}once+=drops<2;
        for(size_t si=0;si<form.size();++si){auto line=song.tracks[17].clips[si].notes;std::stable_sort(line.begin(),line.end(),[](const Note& x,const Note& y){return x.start<y.start;});
            for(size_t i=1;i<line.size();++i){const double gap=line[i].start-line[i-1].start;if(gap>=.09&&gap<=2.05){++steps;wide+=std::abs(line[i].pitch-line[i-1].pitch)>12;}}
            if(form[si].type==Section::drop&&form[si].bars>=16){auto bar=[&](int b){std::vector<int> r;for(const auto& n:line){const int t=(int)std::lround(4*n.start)-16*b;if(t>=0&&t<16)r.push_back(t);}return r;};
                const auto opening=bar(0),later=bar(8);if(!later.empty()){++heads;cut+=opening.size()<later.size()&&(opening.empty()||opening.front()>later.front());}}
            if(form[si].type!=Section::main&&form[si].type!=Section::drop)continue;
            auto strum=song.tracks[3].clips[si].notes;std::stable_sort(strum.begin(),strum.end(),[](const Note& x,const Note& y){return x.start<y.start;});std::vector<std::pair<double,std::set<int>>> chords;
            for(const auto& n:strum){if(n.velocity<40||n.articulationKey)continue;if(chords.empty()||n.start-chords.back().first>.09)chords.push_back({n.start,{}});chords.back().second.insert(n.pitch);}
            for(size_t i=1;i<chords.size();++i){const auto &x=chords[i-1],&y=chords[i];if(x.second.size()<3||y.second.size()<3||y.first-x.first>2.05)continue;std::set<int> p,q;for(int k:x.second)p.insert(k%12);for(int k:y.second)q.insert(k%12);if(p==q){++again;moved+=x.second!=y.second;}}}}
     std::cout<<"songs with one drop "<<once<<", rushed returns "<<rushed<<"; drops that open on a cut hook "<<cut<<'/'<<heads<<"; lead steps over an octave "<<100*wide/std::max(1.,steps)<<"%; repeated guitar chords that move "<<100*moved/std::max(1.,again)<<"%\n";
     require(heads>100&&cut==0,"a drop opens without the first notes of its hook");
     require(once==0,"a song says its hook once and leaves");require(rushed==0,"two drops without a floor between them");
     require(steps>2000&&wide==0,"the lead jumps more than an octave");require(again>500&&moved<=again*.12,"the guitar changes the octave of a voice inside the same chord");
     // a song saved with the old single-drop form is still the factory's: GENERATE SONG gives it the second return
     auto old=newProject((int)Genre::soulful);old.sections={{Section::intro,32,"Intro"},{Section::breakdown,8,"First break"},{Section::main,32,"Soulful verse"},{Section::main,16,"Answer"},{Section::breakdown,16,"Soul break"},{Section::buildup,8,"Lift"},{Section::drop,32,"Soulful chorus"},{Section::outro,32,"Outro"}};
     for(auto& t:old.tracks)t.clips.assign(old.sections.size(),{});old.normalise();generate(old,Scope::song,0,0,4242u);int drops=0;for(const auto& sec:old.sections)drops+=sec.type==Section::drop;require(drops>=2,"an old factory form is taken for a handwritten one");}
    // The same song on every platform: the same genre and seed write the same notes with GCC, Clang and MSVC
    // (an evaluation order left open by C++, or a library difference, once gave macOS other piano riffs).
    // Every genre, two seeds each.
    {static const std::uint32_t expected[32][18]{
        {0xf92a2a3au,0xa976a6bfu,0x0f1a71cfu,0xabf50767u,0x46637543u,0xa1925286u,0x17cb09a0u,0x67f80c33u,0xe4481e03u,0xe60180ccu,0xb1e7df98u,0x456dcca4u,0x67f80c33u,0xfe4c8d0bu,0x67f80c33u,0xa390af6bu,0x1c5e1131u,0x846477eau},
        {0x14c1bdbcu,0x0f2ba39au,0x31f45819u,0x5753b878u,0x1bc88771u,0xc0ab5687u,0xfaf3df2cu,0x67f80c33u,0x4931fee3u,0xa1e09f94u,0x36300614u,0xe00c87c7u,0x67f80c33u,0xfd466ee0u,0x67f80c33u,0x81f76e6bu,0xa8cbbbbeu,0x071b83dfu},
        {0xcd3f1c18u,0x2a97b140u,0x39f5cdb0u,0x2f9c2269u,0xe8e6c08eu,0xb0d366d6u,0x868ec48eu,0x1ee641adu,0xf2c9941bu,0xf0ca6a9du,0x2e135972u,0x67f80c33u,0x6a983892u,0xd5199686u,0x67f80c33u,0x0b07f25bu,0xa7e8b9f6u,0xee25ec89u},
        {0x08be68edu,0x0388aab5u,0xa9004ccbu,0xc067f1f2u,0x2be5eb3eu,0x92c24052u,0xbdb548f8u,0xeac27a24u,0xc837cbf2u,0xdd3a4e2au,0x4f043988u,0x8b2bc128u,0x101115b3u,0xa516c659u,0x67f80c33u,0x34d1f8b0u,0x20100d63u,0xc412b4fcu},
        {0xff469c94u,0x5e6e7738u,0x034a8211u,0x374b20c5u,0x105fd315u,0xbedabf42u,0x218e107eu,0x2745c9bbu,0xebcc2e3fu,0x16743b69u,0x67f80c33u,0xf26cd6a7u,0xdbd67f34u,0xd2868a19u,0xfd1bc189u,0x991eea56u,0xac7f1455u,0x9032a627u},
        {0xfd762ed3u,0xbefb98adu,0x4a568cb0u,0x0990e99bu,0x668623aeu,0x3c1ce6d0u,0xc52c3e1bu,0x8a0c83a1u,0xf758c58bu,0xf08c616eu,0x67f80c33u,0xc7877aa4u,0xf5ca4c98u,0x67f80c33u,0x67f80c33u,0xee064f8au,0xbe00e108u,0xabb6e35eu},
        {0xdd58727bu,0x356e5353u,0x77ffd085u,0xabd2fe78u,0xd0273d05u,0xe00402beu,0x025936d4u,0x67f80c33u,0x27de0c66u,0xa5c8a9acu,0x6aea85d7u,0x67f80c33u,0xd4cc1f34u,0xb5f30a2fu,0xc1a49b5du,0xdf7d0161u,0x58bc58e1u,0xaa0eb968u},
        {0xe3f6d17du,0x74715662u,0x159e73f5u,0x1bc303b5u,0x2cb60dfcu,0x182dbfb1u,0x38933cdfu,0x4df5208au,0x8582d9f5u,0x376f1334u,0x469cabc4u,0x4c53ffc3u,0x57f1ee3cu,0x67f80c33u,0x67f80c33u,0x341072b5u,0xf626ca97u,0xe38bf76du},
        {0x9ac1272au,0x79ffc7acu,0x67f80c33u,0x41e75ce9u,0x033a5d4au,0x61c51caeu,0xad6de761u,0x67f80c33u,0x9a18d2f6u,0xa5ce6d42u,0xf7271841u,0xb862a9f3u,0x67f80c33u,0x67f80c33u,0xf19f2d95u,0x6d661b3du,0xe9310cb4u,0xf2c9bf4du},
        {0xf0def6c4u,0x971b543bu,0x67f80c33u,0x30df8e49u,0x3e997381u,0x4b0ad678u,0x3585baacu,0xa005184au,0x85c5501du,0xe79ad885u,0x64a17947u,0xc40c1490u,0xd16eca86u,0x67f80c33u,0x67f80c33u,0x38a69af4u,0x5899de09u,0xac183511u},
        {0x01540e9bu,0x72cc54d6u,0xfdf02359u,0xf5ac0e7au,0x6df6dfa5u,0xcd9bbd7cu,0x2e64701eu,0x67f80c33u,0xd24f926cu,0x795c03dcu,0x4eafda4du,0x67f80c33u,0x6b6d51eau,0x67f80c33u,0x67f80c33u,0xd57cac6au,0x237fc6efu,0x026a90bbu},
        {0x21229928u,0xfa801169u,0xf0f9c579u,0xf11d877eu,0x6fe71cb0u,0x984722b5u,0xf44c8b1du,0xd6b89418u,0x207a1c0cu,0xfc5b519eu,0x240c9449u,0xc1d7e983u,0x593ba526u,0x67f80c33u,0x67f80c33u,0xbd9bf94bu,0x859f3eb7u,0x21b0ba17u},
        {0xbd2c4293u,0x56663213u,0xe56b7008u,0xd7c81cc7u,0x7df306e2u,0x53ee988bu,0x7d467158u,0x35110c8du,0x72abd2c6u,0x8e2ecc78u,0x67f80c33u,0xde3d9781u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe800167cu,0xd28b86d6u},
        {0x3aadca48u,0xd0cfe026u,0xe0a572adu,0x7b7bbd85u,0xe1deb72bu,0xd501df66u,0x423a056fu,0xf9befd78u,0xe2d839b2u,0xe6e19aadu,0x67f80c33u,0xbc341a4fu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x9b74897du,0x7835b86du},
        {0xcfe5ef9du,0x9887483eu,0x4c146d75u,0x54c68b63u,0xd52ce980u,0xdc9851ebu,0x262e4a5bu,0x6723c549u,0x87011688u,0x388517eau,0x67f80c33u,0xd23c6e86u,0x341d2cb6u,0xb0f97a00u,0xe1670d77u,0x82fe5db8u,0x51e096c3u,0xd716a59bu},
        {0x4a2cc358u,0xdc90ea08u,0xdb227712u,0x678390f6u,0x1cab5d42u,0x71af79f2u,0xaedc4f7bu,0x03c9933du,0xb69e6176u,0x0140d4aau,0x67f80c33u,0x565c3c82u,0x665e94e4u,0x44633544u,0x0c276ffdu,0xa1384093u,0x68d06abcu,0xb215d65au},
        {0xe33c1842u,0x98ce4f18u,0xec423f20u,0x1cefab59u,0xb8823b26u,0x882c97d9u,0xd324f353u,0x67f80c33u,0x454513c5u,0x1aef4b89u,0x3f49c8e3u,0x67f80c33u,0xa28c932eu,0x58cda965u,0x091d1fb4u,0x73475586u,0x2e50fa69u,0x2e2058c4u},
        {0x8a53717eu,0x78290d77u,0x3abefb89u,0x0e5446cbu,0x8336f31du,0x4dde0360u,0x95191428u,0xd7941bffu,0x27a05ca4u,0x2cfd429au,0xa4412156u,0x67f80c33u,0x8ed474e4u,0x2161402fu,0x6c06da5eu,0x12eb362bu,0x1f697dfeu,0x3d7dea3fu},
        {0xd99ea957u,0xf39b40fcu,0x4c6955abu,0xf95f776bu,0x4b79b859u,0xebf37662u,0x8512ac6cu,0x67f80c33u,0x711d9cb6u,0x1ac264c2u,0xa1bc73c1u,0xf0587e5du,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe8676c33u,0xbadc7b93u,0x166253aau},
        {0x9bd5c034u,0xdebfad4du,0xcb18a32bu,0x88ae204au,0x43705899u,0x52659865u,0xc6f34abau,0xc9bf7a3du,0xe445cce0u,0xea0a3232u,0x9beea258u,0x005340f2u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe3e33dafu,0x7340b3bbu,0x71f5e1f3u},
        {0x4c338c9bu,0xcd71e970u,0xbcfed10bu,0xe3651478u,0xa6237510u,0xe2bfd351u,0x677a8e43u,0x6a69eceeu,0xc3be03ceu,0x9c262313u,0x67f80c33u,0x67f80c33u,0xcd298024u,0x20970adbu,0x67f80c33u,0xbd89e358u,0xb6a23d6au,0x9b49b65cu},
        {0x1169b7ceu,0xe2d95646u,0x45c436f3u,0x135c9d8au,0x4e842764u,0x99041b7cu,0x6d2a4222u,0xaad399bau,0x43285846u,0xcfcba098u,0x67f80c33u,0x5f65ecbbu,0xc908e74eu,0x67f80c33u,0x67f80c33u,0x8a372130u,0xc1a3b7f5u,0x03695a8eu},
        {0x042591a5u,0xfc425d3fu,0x7b356935u,0x4dee323eu,0x8274cf5eu,0x89b6b026u,0x04d00e5bu,0xc08393c7u,0x5b3b86dfu,0xd1e39dbdu,0x67f80c33u,0x350710f9u,0xb590e19cu,0x2f402f08u,0x6e846f6eu,0x67f80c33u,0x69c8155fu,0xb13cd8c3u},
        {0x660195b3u,0xee18ff9du,0x8ac9f792u,0xc2f6325du,0x484a44d7u,0xaa1642c4u,0x67f80c33u,0x69ed9731u,0x8c328c02u,0x5e2f1bc3u,0x67f80c33u,0x73ac8f21u,0x8cfbd2f0u,0xd95682c9u,0x56e69e54u,0x67f80c33u,0x0e2c7276u,0x5ce948eeu},
        {0xf31c96b0u,0xe893f226u,0x6074ebb6u,0x04dd51c9u,0x225e1be9u,0xa1c4fae8u,0xb48fc97cu,0x3c788636u,0x4f398ee1u,0x4a8f6499u,0x0120dd12u,0xa7352488u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xbefe01edu,0x10ff7cecu,0x39358793u},
        {0x6d0e27b3u,0xe09b55c4u,0xd4ea19b5u,0x98309f31u,0x117ab7eeu,0xf407d830u,0x486cb95cu,0x4cfde5b0u,0x5abe3f78u,0x5d6d21bbu,0x5f14dd91u,0xe9fa9373u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe7407aacu,0x33537215u,0xef068433u},
        {0x935b99bau,0x47fbb344u,0x67f80c33u,0x6f909cd1u,0x01f09274u,0xf339ef89u,0x31626dc3u,0x109534dbu,0xed931bb8u,0xa3a32d2du,0x60b3875fu,0xf01abd64u,0x67f80c33u,0x67f80c33u,0xb555de95u,0xf4039403u,0xfb98e492u,0xef403445u},
        {0x3cc70831u,0x82f7bbb5u,0x67f80c33u,0xd3cc0b44u,0x4486d453u,0xc3f9eebcu,0x8bfa7c0du,0x5b079629u,0x73e5bcb2u,0xca3b5dd3u,0xe1458628u,0x42d53f52u,0x2e91571au,0x67f80c33u,0xb8aa33b4u,0xa4c415e9u,0xd634adcau,0x3b6b3f05u},
        {0x6db3655au,0x013b2a46u,0x67f80c33u,0xefca9328u,0xfe512128u,0xc6465337u,0xa29011b8u,0x67550104u,0x036eec87u,0x856c9ac3u,0x9de3c72fu,0x26f7d029u,0xd6c1f8aeu,0x67f80c33u,0x67f80c33u,0xa095566bu,0xc11f67acu,0x2e3d3132u},
        {0x4831eeaeu,0x9d61cd37u,0x67f80c33u,0xbbbfd139u,0xb67a919cu,0x3f282386u,0xa1290dadu,0x01ca4a50u,0x03b682b5u,0x2fc4bc02u,0xcdbaceb8u,0x3aa94285u,0xb7286c8bu,0x67f80c33u,0x67f80c33u,0x4bc9ba7eu,0x88d10b65u,0x26b744b1u},
        {0x59fc6dfbu,0x64dff76fu,0xa15db273u,0x0fd83b4fu,0xa357dbbau,0x32bc0497u,0x53c88b4au,0xdd91d036u,0x15b684f2u,0xabc661beu,0x67f80c33u,0x9e002455u,0x5f0a5671u,0x6903bef3u,0x42e08717u,0x1361e25du,0xd9f9c31bu,0x10e99139u},
        {0x3105c0f3u,0x7e3d0190u,0xdaa99186u,0x4f1d2ffdu,0x51a58bd6u,0xcf2a4220u,0xc8165db3u,0x585575acu,0x45122797u,0x92a54d8du,0x67f80c33u,0xa77ef888u,0xb82e3e21u,0xbf78a154u,0x72dca772u,0x0e570063u,0x493ad1bau,0xbe4a4702u}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
