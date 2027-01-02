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
    p=previous;p.settings.grooveEnabled=true;p.settings.grooveOffsets.fill(.04);p.settings.grooveAccents.fill(.6);generate(p,Scope::track,0,0,0);for(int c:{1,2})require(p.tracks[0].clips[(size_t)c].notes!=previous.tracks[0].clips[(size_t)c].notes,"groove template has no effect");   // (the song's keys are silent in its verse: they play the lift and the drop)
    require(p.tracks[1].clips==previous.tracks[1].clips,"groove modifies an excluded track");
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
        {0xeb244171u,0x22cbb948u,0x15cf45d1u,0x91329989u,0x46637543u,0xa1925286u,0x17cb09a0u,0x67f80c33u,0xc8cdf971u,0xe60180ccu,0x0efdaaacu,0xee090019u,0x67f80c33u,0xfe4c8d0bu,0x67f80c33u,0xa390af6bu,0x1c5e1131u,0xc97df6f6u},
        {0xe4b671f9u,0x434a50c2u,0xdc6023f4u,0x046d86aeu,0xba9d9548u,0xc0ab5687u,0xfaf3df2cu,0x67f80c33u,0x818456b5u,0xa1e09f94u,0x98430c5fu,0xaafddd6au,0x67f80c33u,0xfd466ee0u,0x67f80c33u,0x81f76e6bu,0xa8cbbbbeu,0x98c762ddu},
        {0x85d218c2u,0x092b2312u,0x06c3041bu,0xc4a80fdcu,0xe8e6c08eu,0xfec8ac46u,0x7ead152bu,0x1ee641adu,0x79d06445u,0x5aebdddbu,0x94b543b7u,0x67f80c33u,0xae8c68feu,0x993484e5u,0x67f80c33u,0x0b07f25bu,0xa7e8b9f6u,0x94ccbeb1u},
        {0x0103137au,0xefd89ef1u,0x77cfb78bu,0x57a0eed1u,0xa3eaf0e2u,0x52557f4eu,0xa413059eu,0xeac27a24u,0x1b7eb70cu,0x8653ebf4u,0x0a77f085u,0x8b2bc128u,0x5d740e4du,0x255119f2u,0x67f80c33u,0x34d1f8b0u,0x20100d63u,0x23bb97f4u},
        {0x132a2870u,0x61d8cc70u,0x575daef4u,0xf5d2f659u,0x105fd315u,0x2ba75dc3u,0x218e107eu,0x2745c9bbu,0xbb617115u,0x540130e8u,0x67f80c33u,0xc4e67721u,0x57c2f5fau,0xd2868a19u,0xfd1bc189u,0x18c2b0ccu,0xac7f1455u,0xd8e2e2eau},
        {0x4f161dcbu,0xbba06c6fu,0x7445b021u,0xfc64801fu,0x793e0c1au,0xde9e5c90u,0xc52c3e1bu,0x8a0c83a1u,0xc6b95122u,0xf08c616eu,0x67f80c33u,0x250383ccu,0xc7fd76deu,0x67f80c33u,0x67f80c33u,0xee064f8au,0xbe00e108u,0x42302ff1u},
        {0x171e7427u,0x3713fc83u,0x64825ab0u,0xe024629bu,0xe9e2d5c1u,0x4f6bc237u,0xe17c2467u,0x67f80c33u,0x63067eb7u,0x91684947u,0xad2f6786u,0x67f80c33u,0x1867ad0eu,0xb5f30a2fu,0xc1a49b5du,0xdf7d0161u,0x58bc58e1u,0x44ba4309u},
        {0xdaa82419u,0x90cbb53cu,0x7491676fu,0x65304da0u,0x788fc3f8u,0xc6850348u,0xcb3aaa2cu,0x4df5208au,0x734e9594u,0x376f1334u,0x29c8b7fcu,0x0dfcb43fu,0x657585bcu,0x67f80c33u,0x67f80c33u,0x341072b5u,0xf626ca97u,0x142701a3u},
        {0x25d13061u,0x7d3556a7u,0x67f80c33u,0x65f9076eu,0x033a5d4au,0x41853546u,0xeae3d8bfu,0x67f80c33u,0xb202f03cu,0x1456f6ecu,0x802d3ab9u,0x00417639u,0x67f80c33u,0x67f80c33u,0xfd0151b1u,0x6d661b3du,0xe9310cb4u,0x1a56b245u},
        {0x7ebf3856u,0x8f5d0799u,0x67f80c33u,0x74af3f1cu,0x3e997381u,0x7a91cab6u,0xd9d5728cu,0xa005184au,0x1c8c684au,0x32fbfe96u,0x140a8a0bu,0x174374e2u,0x315cce9bu,0x67f80c33u,0x67f80c33u,0x38a69af4u,0x5899de09u,0x0f87e2d5u},
        {0x360b4eb8u,0x995c76a7u,0x30cb6f3cu,0xb6ed5172u,0x6df6dfa5u,0x811048b6u,0x2e64701eu,0x67f80c33u,0x92e1f6a8u,0x795c03dcu,0x20a0d0a2u,0x67f80c33u,0x24309d1eu,0x67f80c33u,0x67f80c33u,0xd57cac6au,0x237fc6efu,0x417b0a9bu},
        {0xb1285314u,0xff0442e7u,0x8b4fa84cu,0x5dc947feu,0x60a3003bu,0x984722b5u,0xf44c8b1du,0xd6b89418u,0x44a02529u,0xfc5b519eu,0x58df51a3u,0x52a6db5eu,0xe54028f8u,0x67f80c33u,0x67f80c33u,0xbd9bf94bu,0x859f3eb7u,0x82a0c7f3u},
        {0x1719250du,0xa551ca9cu,0xbc88b975u,0x6eaba185u,0xf8348e46u,0x17f04b85u,0x3b0a64acu,0x5468e764u,0x9ed0f216u,0xf09d6bdeu,0x67f80c33u,0x6881260eu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe800167cu,0x1749e816u},
        {0xc03986d7u,0xc9ea7578u,0x92e114b6u,0xbf949278u,0x4a26c616u,0x0bd3a078u,0x423a056fu,0xf9befd78u,0x8ec1be4cu,0xe6e19aadu,0x67f80c33u,0xb443f835u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x9b74897du,0xd00c2628u},
        {0x3dfea4d1u,0x962da237u,0xeb62a930u,0x935b7b73u,0x6362e34fu,0xb2eac999u,0xb384a67du,0xc7b07198u,0x1a7328a2u,0xcbd00bdeu,0x67f80c33u,0x3dbed2dfu,0xa439affcu,0xa3b8163au,0xe1670d77u,0x3c2db564u,0x51e096c3u,0xbea3407cu},
        {0x491d72d0u,0x4dc46b9bu,0x7acaea74u,0xef8201d2u,0x44ff02acu,0xf2f957e8u,0x60246642u,0x6fde7aacu,0x93bb7a28u,0x7fc85532u,0x67f80c33u,0xecabbb7bu,0xbf1424f7u,0x361e69deu,0x0c276ffdu,0xa1384093u,0x68d06abcu,0x2051e539u},
        {0xe634edc2u,0x7e7681a9u,0xafb40711u,0x0068c03du,0x66ac4a2fu,0x4f8bec14u,0xd324f353u,0x67f80c33u,0x7e4ac0a5u,0x1aef4b89u,0x524a41c9u,0x67f80c33u,0x72d31de6u,0x58cda965u,0x091d1fb4u,0x73475586u,0x2e50fa69u,0xea006adfu},
        {0x15bec463u,0xfb5f4f5bu,0xad0a762au,0x18bef058u,0xac91f8e2u,0x4dde0360u,0x95191428u,0xd7941bffu,0xe8f1dffbu,0x2cfd429au,0x7e377c83u,0x67f80c33u,0xa56860b2u,0x2161402fu,0x6c06da5eu,0x12eb362bu,0x1f697dfeu,0xdc75f37cu},
        {0xe396bcccu,0xb5d2b6aeu,0xb0b11e6cu,0xf29f5cdbu,0x4b79b859u,0xfe5e9b52u,0x8512ac6cu,0x67f80c33u,0xbc94f7beu,0x1ac264c2u,0x9225fbb3u,0xa86d86abu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe8676c33u,0xbadc7b93u,0x393f6fedu},
        {0x51e39dd0u,0xf8d00a02u,0x60f57680u,0xe022679fu,0xdef1a990u,0x313e245au,0xc6f34abau,0xc9bf7a3du,0x35696352u,0xea0a3232u,0x1682d52du,0xac5c250eu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe3e33dafu,0x7340b3bbu,0xe9d38332u},
        {0x286cd165u,0xc6b70ccdu,0x852ae95cu,0x11901696u,0x7a80e6d6u,0x6d87bca1u,0x677a8e43u,0x6a69eceeu,0x86fb1b2du,0x9c262313u,0x67f80c33u,0x67f80c33u,0x9e334786u,0x20970adbu,0x67f80c33u,0xbd89e358u,0xb6a23d6au,0x639290dfu},
        {0x27e53c08u,0xd6e89bd1u,0xea1351acu,0xd8a6071bu,0x50a7eea0u,0x99041b7cu,0x6d2a4222u,0xaad399bau,0xca9752dau,0xcfcba098u,0x67f80c33u,0x0e1aa896u,0x4253d2eau,0x67f80c33u,0x67f80c33u,0x8a372130u,0xc1a3b7f5u,0x0fe22498u},
        {0x7fcb902fu,0xa158fa64u,0x7aaf1250u,0xfbf24698u,0x8274cf5eu,0x89b6b026u,0x04d00e5bu,0xc08393c7u,0x04433f5fu,0xd1e39dbdu,0x67f80c33u,0x9ac41a41u,0xd0e91257u,0x2f402f08u,0x6e846f6eu,0x67f80c33u,0x69c8155fu,0x067ff9dbu},
        {0x2f198f8fu,0x6323b0c2u,0x2f0563a4u,0x14cc1054u,0x484a44d7u,0xaa1642c4u,0x67f80c33u,0x69ed9731u,0x49fd916eu,0x5e2f1bc3u,0x67f80c33u,0xdf8dd557u,0xbb202f15u,0xd95682c9u,0x56e69e54u,0x67f80c33u,0x0e2c7276u,0xbb3a01bcu},
        {0xe9aa129eu,0xc89194f4u,0xb0765917u,0x3a2d53b2u,0x225e1be9u,0xa1c4fae8u,0xb48fc97cu,0x3c788636u,0xdcac115bu,0x4a8f6499u,0x3453204fu,0x2781bb83u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xbefe01edu,0x10ff7cecu,0x15907fe7u},
        {0x3b85f97fu,0xb9c1a0edu,0x24b271a0u,0xe51b4c23u,0x0a3c4a58u,0x9ab55ae6u,0x486cb95cu,0x4cfde5b0u,0xea094d2cu,0x5d6d21bbu,0x63283e6du,0xb3fd8ad5u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0xe7407aacu,0x33537215u,0xba2fb454u},
        {0xbe937063u,0x5b6d72e0u,0x67f80c33u,0x14074643u,0x0a89c64fu,0xf339ef89u,0x31626dc3u,0x109534dbu,0x76c3d13cu,0xa3a32d2du,0x60b3875fu,0xf01abd64u,0x67f80c33u,0x67f80c33u,0xb555de95u,0xf4039403u,0xfb98e492u,0xe2e2e91fu},
        {0x686cc741u,0x8a2585adu,0x67f80c33u,0xdb6b9547u,0xb9c60a1au,0xc3f9eebcu,0x8bfa7c0du,0x5b079629u,0x9bfb8da4u,0xca3b5dd3u,0xe1458628u,0x42d53f52u,0x2e91571au,0x67f80c33u,0xb8aa33b4u,0xa4c415e9u,0xd634adcau,0x83d498d4u},
        {0x0c47538eu,0xed885fd1u,0x67f80c33u,0x4938f190u,0xbf2daf9fu,0xc6465337u,0xa29011b8u,0x67550104u,0x1d60e8d5u,0x856c9ac3u,0x9de3c72fu,0x26f7d029u,0xd6c1f8aeu,0x67f80c33u,0x67f80c33u,0xa095566bu,0xc11f67acu,0x50248db8u},
        {0x52fae87bu,0x8f473b28u,0x67f80c33u,0x227673aeu,0x25499658u,0x3f282386u,0xa1290dadu,0x01ca4a50u,0x19d390f8u,0xbebb57d1u,0x04f1f102u,0x29523818u,0x23c87b94u,0x67f80c33u,0x67f80c33u,0x6d372e8du,0x88d10b65u,0x91269b76u},
        {0x292cc054u,0x2287a216u,0xc3986857u,0xc92923c4u,0xa357dbbau,0x32bc0497u,0x53c88b4au,0xdd91d036u,0x55aa2982u,0xabc661beu,0x67f80c33u,0x6715bba7u,0xf6116cffu,0xe54ae0eeu,0x42e08717u,0x1361e25du,0xd9f9c31bu,0x09ff7657u},
        {0xf9bbdd8bu,0xb55a2807u,0x1dfaa344u,0xb233a08bu,0x63c696f5u,0xcf2a4220u,0x2c183300u,0x0308c6cbu,0x0890700du,0x92a54d8du,0x67f80c33u,0x87e7bb86u,0x12e543fbu,0xb42f91e0u,0x25c0fd85u,0x2207d6eeu,0x493ad1bau,0xb3041030u}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
