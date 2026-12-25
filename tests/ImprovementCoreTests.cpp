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
        {0x9c6a0654u,0xa86237bau,0xf3a75d0fu,0x5faeecc5u,0x46637543u,0x8fcc5ecdu,0xbd1d28b2u,0x67f80c33u,0x0a0a8b12u,0x2dd9e6e4u,0xb1e7df98u,0x8fa1ad6cu,0x67f80c33u,0xdd9cc1aeu,0x67f80c33u,0xf8186f26u,0xd30e6723u,0x55339b83u},
        {0xa2c2da0fu,0x69e5dccau,0x235b30a3u,0x70712074u,0x1bc88771u,0xa1d87152u,0x99264ce3u,0x67f80c33u,0x80181566u,0xc5c456dcu,0xfc0ab9f8u,0x55f17d63u,0x67f80c33u,0x15a19401u,0x67f80c33u,0x37f5d440u,0xcd9035f2u,0x86f76ee3u},
        {0x7d6c8b10u,0x6f53fda4u,0x6a086f5cu,0x5edc7319u,0xe8e6c08eu,0x0f046f4fu,0x50778b28u,0x1ee641adu,0xa2ade7e5u,0xeda85aecu,0x26c8eeb3u,0x67f80c33u,0x88b30252u,0xad2b9dfau,0x67f80c33u,0xd61f7829u,0x4d820a8fu,0x65aff350u},
        {0x5556ba52u,0x6ed43319u,0x1d03ca72u,0x3ac1069bu,0x2be5eb3eu,0x77a0718bu,0x516fbd3au,0xeac27a24u,0x63db6aa8u,0x7faf3175u,0x7cdeeb86u,0x8b2bc128u,0x8b4869feu,0x48e5539cu,0x67f80c33u,0x96cf1c6bu,0x5e8e6f16u,0xfcc71d60u},
        {0x529aa7ecu,0x6b73d372u,0x5ae8a192u,0x9aae55deu,0x105fd315u,0x91180f55u,0x218e107eu,0xf0a674dfu,0xe15e4f07u,0xd0b795d1u,0x67f80c33u,0xbf3e7922u,0x0ae805bbu,0xd2868a19u,0xfd1bc189u,0x946044c4u,0xae8c7657u,0xfc284209u},
        {0xb39dbc3eu,0x5b2f6d20u,0x9d729da1u,0x9ef5b8c0u,0x668623aeu,0xd9433bd0u,0xc52c3e1bu,0x6122c6cfu,0x4afa034fu,0x511664beu,0x67f80c33u,0xde7df127u,0xf5ca4c98u,0x67f80c33u,0x67f80c33u,0xad09fd11u,0x6e824f0au,0x225225a0u},
        {0x6343485eu,0x81776249u,0xed116796u,0xb2a6258bu,0xd0273d05u,0x64dfc1c7u,0x92fb4875u,0x67f80c33u,0x05ee8ad0u,0xcd5f34c4u,0x6cdbcde2u,0x67f80c33u,0x29e8f6edu,0xb5f30a2fu,0xc1a49b5du,0xebfe9f95u,0x886b9ba5u,0xb3f119d2u},
        {0xe048d3edu,0xd0955654u,0x729cf638u,0x2a77d6d0u,0x2cb60dfcu,0x347b0a2eu,0x2a08dac9u,0x4df5208au,0x97be7d10u,0x642a20afu,0x2f25c1c8u,0x6a0a769au,0x83cd7e64u,0x67f80c33u,0x67f80c33u,0xa8f7d68eu,0xffa8c750u,0xa9fab85du},
        {0xd48bc027u,0xdc13cf65u,0x67f80c33u,0xf39fca29u,0x033a5d4au,0x88c99d31u,0xfc147770u,0x67f80c33u,0x58b3f067u,0x03b849c1u,0xc9ac3ee2u,0x9b82d86du,0x67f80c33u,0x67f80c33u,0x08a966d8u,0x2b474b2cu,0x4a3a8895u,0xec2453f4u},
        {0x729513d2u,0x2b80c891u,0x67f80c33u,0x50b61e34u,0x3e997381u,0x67c7ab98u,0xbb28aa01u,0xa005184au,0x0c94063fu,0x063db2f7u,0xdb2a02ceu,0xd4e3991au,0x42f89f3du,0x67f80c33u,0x67f80c33u,0xaaf20e84u,0xd8f0d850u,0x25403cbfu},
        {0x81d5437eu,0x7006cf9au,0x4b35c523u,0x45565351u,0x6df6dfa5u,0xdc7c3f82u,0xadf02f66u,0x67f80c33u,0x5af645c6u,0xa97e8b28u,0x4eafda4du,0x67f80c33u,0x432fecbcu,0x67f80c33u,0x67f80c33u,0xc7e0fd01u,0x1a4a25f3u,0xa8fd5c44u},
        {0xbaa00769u,0xd7b9d29au,0xf50ea008u,0x517d03c3u,0x6fe71cb0u,0x431d4b34u,0xd8539947u,0xd6b89418u,0xe4664a99u,0x2a8e61bcu,0xa04c51b3u,0xfab357e4u,0x9f7f1fbeu,0x67f80c33u,0x67f80c33u,0xdb711c0cu,0xba59df26u,0x842f0ceau},
        {0x3978cbd0u,0x338bf216u,0x31a52356u,0x50fda7eeu,0x5ff861c5u,0x7dcc2e30u,0x6f2c29f6u,0x744cfef9u,0x320e5cfau,0xc26df26cu,0x67f80c33u,0x4fefa2f0u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x7e7d6e99u,0x7187bf2du},
        {0x93ed4bd0u,0x441c0121u,0x972b2b1bu,0x26a7edabu,0x6f4e0f07u,0xae48aeebu,0xad6dbc65u,0x41200ecbu,0x0e13affdu,0x3b01151du,0x67f80c33u,0x2ca10dd2u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x3845cffeu,0xaa479f15u},
        {0x1c986298u,0x1c1b8842u,0x7f2094c9u,0x57a0ec9cu,0x81af4c46u,0x74aba8a7u,0xefe55e9au,0xa4ab30c2u,0x9ae64d7au,0xeca364f9u,0x67f80c33u,0x3b7d8516u,0x7f0fa184u,0x149b8b2eu,0xe1670d77u,0xb4c9c8aau,0xecf8691cu,0x89f5ab47u},
        {0x759fd47au,0x869a4a99u,0xfc9b63e1u,0x4831cad6u,0x301366c2u,0x3303ea83u,0x96e53a08u,0x0aee4475u,0x313c8440u,0x440dd32eu,0x67f80c33u,0x1d3221c3u,0x1fb448b2u,0xea50650au,0x0c276ffdu,0xa1384093u,0x999c3f60u,0x34150bdeu},
        {0x008b353fu,0x9d0f4fd7u,0xf7e983a2u,0x248dba58u,0xb79c0d0eu,0x978fa2efu,0xd324f353u,0x67f80c33u,0xdd2d8722u,0x5f04e4b3u,0xd9988619u,0x67f80c33u,0x92a86bbau,0x8bc54f42u,0x900ed803u,0xb22da88du,0x03b942a5u,0xacab2251u},
        {0x80c771a8u,0xb9fe0078u,0xd3687bdcu,0xd8821d07u,0x61f22139u,0xd91525b3u,0x95191428u,0xf261d45du,0x4be2e1fbu,0x6fe00981u,0xa4412156u,0x67f80c33u,0xaf6ad3d7u,0xf65b106fu,0xf78cf039u,0x1f2b50a8u,0xe10d71a0u,0xe6379af7u},
        {0x47f10fdau,0x901298d7u,0x12ca44ecu,0xc5e6cb3cu,0x4b79b859u,0x245c1176u,0x7c868577u,0x67f80c33u,0xcc396bdcu,0xd1fd8afcu,0xa1bc73c1u,0x292d3123u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x87d97949u,0x9e4ace50u,0x9a1c4bd5u},
        {0x00225f23u,0xff33868au,0x811ee4eau,0x49b39899u,0x43705899u,0x0c430546u,0x6f66c45du,0x135505f5u,0x3714bac8u,0x58b42c2fu,0xc8ce4363u,0xbf15c4afu,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x2d0a39b4u,0xcd9035f2u,0x325ab116u},
        {0x420ebd7eu,0x70f785f9u,0x60bf36c7u,0x684e702cu,0x6653d032u,0x302e01c4u,0x379f3f81u,0x09734b48u,0xb49190c6u,0x9c262313u,0x67f80c33u,0x67f80c33u,0xcd298024u,0x0a256defu,0x67f80c33u,0xbd89e358u,0xa3dd34eau,0x1174c14bu},
        {0x58ad846eu,0xabc6244bu,0x7daaf075u,0x0036b32du,0xfb55b8d5u,0xd40d4191u,0x3f7f8383u,0xaad399bau,0xc656cc3bu,0xcfcba098u,0x67f80c33u,0x2773497bu,0xc908e74eu,0x67f80c33u,0x67f80c33u,0x8a372130u,0x311476cau,0xf2f0b19eu},
        {0xf6c7ec37u,0x08f973dbu,0x9ef2c30du,0x29c786e3u,0x8274cf5eu,0xacf93832u,0x873fbd4bu,0x1166b5b9u,0x6dba723bu,0xd1e39dbdu,0x67f80c33u,0xe92b23f0u,0xb590e19cu,0x408db9ceu,0xcde7aa9au,0x67f80c33u,0xb9cb4032u,0x1cfcf85du},
        {0xea8c3277u,0x138f63d3u,0x1b4e55f2u,0xfed3a67bu,0x484a44d7u,0x21f72dceu,0x67f80c33u,0x53f9f880u,0xebcb6221u,0xe3816df8u,0x67f80c33u,0xdebccdbcu,0x661ff51au,0xd95682c9u,0x56e69e54u,0x67f80c33u,0x93e61bedu,0xa0956fb6u},
        {0x812a5b91u,0x3455a9c3u,0x4855f069u,0xe4f6dab2u,0x225e1be9u,0x40ad9e35u,0x7ffd5dd9u,0xa1ca30a8u,0x48b022ffu,0x00a4bd8bu,0x519fc98du,0x44cbe2b4u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x341d5504u,0x2e380ccbu,0xfdbce05du},
        {0xe7c1783du,0xcba9b24cu,0x658aef48u,0x805d4533u,0x117ab7eeu,0x979af61fu,0xf4109676u,0xd1832b05u,0x2003844bu,0x27f0c042u,0x5f14dd91u,0x5b2185c6u,0x67f80c33u,0x67f80c33u,0x67f80c33u,0x6b6db37cu,0xa2a6509fu,0xf27c5739u},
        {0x935b99bau,0xb47dd04eu,0x67f80c33u,0x6f909cd1u,0x01f09274u,0xf339ef89u,0x31626dc3u,0x109534dbu,0xf4e92215u,0xa3a32d2du,0x60b3875fu,0xf01abd64u,0x67f80c33u,0x67f80c33u,0xb555de95u,0xf4039403u,0xfb98e492u,0xef403445u},
        {0x3cc70831u,0x0894dae4u,0x67f80c33u,0xd3cc0b44u,0x4486d453u,0xc3f9eebcu,0x8bfa7c0du,0x5b079629u,0x2fcef4fau,0xca3b5dd3u,0xe1458628u,0x42d53f52u,0x2e91571au,0x67f80c33u,0xb8aa33b4u,0xa4c415e9u,0xd634adcau,0x3b6b3f05u},
        {0xa4163c5bu,0x651f9e1eu,0x67f80c33u,0x3b46f8b3u,0x4a94168au,0xec25a028u,0x6b1eb088u,0x17acac40u,0x9ea21064u,0xea89e6f5u,0xf01e5145u,0x66673f4eu,0xaafb3e58u,0x67f80c33u,0x67f80c33u,0xe8838de4u,0x6aa0d43eu,0xd4f88a3cu},
        {0x1ac8e792u,0x80d469a5u,0x67f80c33u,0xe2e48cd7u,0xa501a87du,0xd5c93963u,0x12760a41u,0x32896ea0u,0x223bb66fu,0x5dab64d1u,0x6b9f4701u,0xae487751u,0xb03b78f7u,0x67f80c33u,0x67f80c33u,0x1089bb7eu,0x0568ae70u,0x33151a43u},
        {0x19f0777fu,0xf16333b3u,0x1747e1a6u,0xf27264d6u,0xa357dbbau,0x01dd5d23u,0xb1976db1u,0x0489b3bau,0x74a76bafu,0xe26086e3u,0x67f80c33u,0x8a648ab7u,0x5f0a5671u,0xd7d44b9fu,0xa4a9c793u,0x13f7b9bau,0x10c014d1u,0x44e21820u},
        {0x86da1269u,0xafa8c667u,0x1bb1126eu,0xf92c8ca5u,0x51a58bd6u,0xe31b9450u,0x94a42a68u,0x1bb4ed95u,0x8cab71f8u,0x9ec8fd14u,0x67f80c33u,0xe012ea4fu,0xb82e3e21u,0xc037159au,0x47488710u,0xb1f5386fu,0x0735f49au,0xa07aa28eu}};
     static const unsigned seeds[2]{4242u,90001u};std::string differ;
     for(int row=0;row<32;++row){const int genre=row/2;auto song=newProject(genre);generate(song,Scope::song,0,0,seeds[row%2]);
        for(int ti=0;ti<18&&ti<(int)song.tracks.size();++ti){unsigned long long h=1469598103934665603ULL;
            for(const auto& c:song.tracks[(size_t)ti].clips)for(const auto& n:c.notes)for(long long v:{std::llround(n.start*960),std::llround(n.length*960),(long long)n.pitch,(long long)n.velocity}){h^=(unsigned long long)v;h*=1099511628211ULL;}
            if((std::uint32_t)(h^(h>>32))!=expected[row][ti])differ+=" genre "+std::to_string(genre)+" seed "+std::to_string(seeds[row%2])+" track "+std::to_string(ti);}}
     if(!differ.empty())throw std::runtime_error("this platform writes other notes than Linux:"+differ);}
    std::cout<<"PASS section harmony/scopes, transitions/locks, extracted groove, MIDI expression/export/split, audio fades, ensemble performance\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
