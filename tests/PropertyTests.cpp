// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// What must be true of every song, whatever the style, the seed and the locks: nothing locked or outside the scope ever changes, the same request gives the
// same notes, the sub stays under the bass, the variation between sections and FEEL never lose the song as it was written, and a structure is laid down as it is.
#include "../Source/core/Project.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <random>
#include <string>
using namespace fga;
namespace {
long failures=0;
void check(bool ok,const std::string& what){if(ok)return;if(++failures<=20)std::cerr<<"FAIL "<<what<<"\n";}
Project written(int genre,std::uint32_t seed,bool chops=false){auto p=newProject(genre);p.settings.randomAutomation=false;p.addPartTrack(1);p.addPartTrack(2);if(chops)p.addVocalChopsTrack();generate(p,Scope::song,0,0,seed);return p;}
bool sameNotes(const Project& a,const Project& b){
    if(a.tracks.size()!=b.tracks.size()||a.sections.size()!=b.sections.size())return false;
    for(size_t t=0;t<a.tracks.size();++t){if(a.tracks[t].clips.size()!=b.tracks[t].clips.size())return false;for(size_t c=0;c<a.tracks[t].clips.size();++c)if(!(a.tracks[t].clips[c].notes==b.tracks[t].clips[c].notes)||!(a.tracks[t].clips[c].expression==b.tracks[t].clips[c].expression))return false;}
    for(size_t s=0;s<a.sections.size();++s)if(!(a.sections[s].harmony==b.sections[s].harmony))return false;
    return true;
}
int subOverBass(const Project& p){int over=0;for(size_t a=trackCount;a<p.tracks.size();++a)if(p.tracks[a].part==1)for(size_t c=0;c<p.tracks[a].clips.size();++c){const double at=p.clipStart((int)a,(int)c);
    for(const auto& n:p.tracks[a].clips[c].notes)for(size_t k=0;k<p.tracks[1].clips.size();++k){const double from=p.clipStart(1,(int)k);for(const auto& b:p.tracks[1].clips[k].notes)over+=from+b.start<at+n.start+n.length-.06&&at+n.start<from+b.start+b.length-.06&&n.pitch>b.pitch;}}return over;}
void locks(int genre){
    for(int s=1;s<=2;++s){std::mt19937 dice((unsigned)(s*7919+genre));const auto song=written(genre,(std::uint32_t)(s*104729+genre),s%2==1);check(subOverBass(song)==0,"the sub stays under the bass, genre "+std::to_string(genre));
        for(int k=0;k<5;++k){auto p=song;p.settings.variation=(int)(dice()%5);if(p.settings.variation!=2)applyVariation(p);
            for(auto& t:p.tracks){if(dice()%8==0)t.locked=true;for(auto& c:t.clips)if(dice()%5==0)c.locked=true;}
            const auto scope=(Scope)(dice()%4);const int track=(int)(dice()%p.tracks.size()),at=scope==Scope::section||scope==Scope::clip?(int)(dice()%p.sections.size()):0;const std::uint32_t seed=dice()%3?dice()|1U:0U;
            const auto before=p;generate(p,scope,track,at,seed);auto again=before;generate(again,scope,track,at,seed);
            const auto where=" genre "+std::to_string(genre)+" seed "+std::to_string(s)+" run "+std::to_string(k)+" scope "+std::to_string((int)scope)+" variation "+std::to_string(p.settings.variation);
            check(sameNotes(p,again),"the same request gives the same notes,"+where);
            for(size_t t=0;t<p.tracks.size();++t){const auto &was=before.tracks[t],&now=p.tracks[t];if(was.clips.size()!=now.clips.size()){check(false,"clips are kept,"+where);continue;}
                for(size_t c=0;c<was.clips.size();++c){const bool inside=scope==Scope::song||(scope==Scope::track&&(int)t==track)||(scope==Scope::section&&(int)c==at)||(scope==Scope::clip&&(int)t==track&&(int)c==at);
                    if(was.locked||was.clips[c].locked)check(was.clips[c].notes==now.clips[c].notes,"a locked clip never changes,"+where+" track "+std::to_string(t));
                    else if(!inside&&!now.part)check(   /* (the sub and the counter-melody follow the parts they are written on) */was.clips[c].notes==now.clips[c].notes,"nothing outside the scope changes,"+where+" track "+std::to_string(t));}}}}
}
void variation(int genre){
    const auto song=written(genre,(std::uint32_t)(7919+genre),genre%2==0);std::vector<double> likeness;
    for(int level=0;level<5;++level){auto p=song;p.settings.variation=level;applyVariation(p);const auto where=" at level "+std::to_string(level)+", genre "+std::to_string(genre);
        if(level==2)check(sameNotes(p,song),"the middle is the song as it is written"+where);
        check(subOverBass(p)==0,"the sub stays under the bass"+where);
        for(int t:{4})for(size_t c=0;level>2&&c<p.tracks[(size_t)t].clips.size();++c)check(p.tracks[(size_t)t].clips[c].notes==song.tracks[(size_t)t].clips[c].notes,"the kick stays"+where);
        auto whole=p;generate(whole);check(sameNotes(whole,p),"APPLY on the song changes nothing"+where);
        for(int t:{0,1,leadTrack,trackCount+1}){auto one=p;generate(one,Scope::track,t,0,0);check(sameNotes(one,p),"APPLY on a track changes nothing"+where+" track "+std::to_string(t));}
        auto back=whole;back.settings.variation=2;applyVariation(back);check(sameNotes(back,song),"the song comes back note for note"+where);
        // a note moved by hand in a later section is heard until that section is written again
        int last=-1;for(size_t s=1;s<p.sections.size();++s)if(p.sections[s].type==Section::drop)last=(int)s;
        if(last>0&&!p.tracks[1].clips[(size_t)last].notes.empty()){auto hand=p;auto& c=hand.tracks[1].clips[(size_t)last];c.notes.front().velocity=c.notes.front().velocity>64?31:101;const auto mine=c.notes;generate(hand,Scope::track,0,0,0);check(hand.tracks[1].clips[(size_t)last].notes==mine,"an edited clip is not taken back"+where);}
        double same=0,all=0;std::vector<int> first(6,-1);for(size_t s=0;s<p.sections.size();++s){const auto type=p.sections[s].type;if(type!=Section::main&&type!=Section::drop)continue;auto& f=first[(size_t)type];if(f<0){f=(int)s;continue;}
            const double span=std::min(p.sections[(size_t)f].bars,p.sections[s].bars)*4.;for(int t:{0,1,3}){const auto &a=p.tracks[(size_t)t].clips[(size_t)f].notes,&b=p.tracks[(size_t)t].clips[s].notes;for(const auto& n:b)if(n.start<span){++all;same+=std::any_of(a.begin(),a.end(),[&](const Note& m){return m.pitch==n.pitch&&std::abs(m.start-n.start)<.13;});}}}
        likeness.push_back(all>0?same/all:1);}
    check(likeness[0]>=likeness[1]-1e-9&&likeness[1]>=likeness[2]-1e-9&&likeness[4]<=likeness[2]+.02,"the levels go from the same to another, genre "+std::to_string(genre)+": "+std::to_string(likeness[0])+" "+std::to_string(likeness[1])+" "+std::to_string(likeness[2])+" "+std::to_string(likeness[3])+" "+std::to_string(likeness[4]));
}
// FEEL is how the notes are played: at any value the same pitches in the same places, back to the note at the value it had, and the kick is the clock.
void feel(int genre){
    const auto song=written(genre,(std::uint32_t)(31*genre+5),genre%4==0);const double drawn=song.settings.humanize;const auto where=", genre "+std::to_string(genre);
    const auto at=[&](double value){auto p=song;p.settings.humanize=value;applyGlobalFeel(p,humanizeFeel);return p;};const auto still=at(0);std::vector<double> timing,level;
    for(double value:{0.,drawn*.5,drawn,(1.+drawn)*.5,1.}){const auto p=at(value);const auto here=" at FEEL "+std::to_string((int)std::lround(value*100))+where;double t=0,v=0;long count=0;bool same=true;
        for(size_t ti=0;ti<p.tracks.size();++ti){if(p.tracks[ti].vocalChops)continue;for(size_t c=0;c<p.tracks[ti].clips.size();++c){auto a=song.tracks[ti].clips[c].notes,b=p.tracks[ti].clips[c].notes,z=still.tracks[ti].clips[c].notes;same=same&&a.size()==b.size()&&a.size()==z.size();if(!same)break;
            const auto byPitch=[](std::vector<Note>& n){std::stable_sort(n.begin(),n.end(),[](const Note& x,const Note& y){return x.pitch!=y.pitch?x.pitch<y.pitch:x.start<y.start;});};byPitch(a);byPitch(b);byPitch(z);
            for(size_t i=0;i<a.size();++i){same=same&&a[i].pitch==b[i].pitch&&std::abs(a[i].start-b[i].start)<.12;const double ms=(b[i].start-z[i].start)*60000/p.settings.bpm;t+=ms*ms;v+=(b[i].velocity-z[i].velocity)*(b[i].velocity-z[i].velocity);++count;}}}
        check(same,"FEEL never changes a note"+here);check(subOverBass(p)==0,"the sub stays under the bass"+here);timing.push_back(std::sqrt(t/std::max(1L,count)));level.push_back(std::sqrt(v/std::max(1L,count)));
        for(size_t c=0;c<p.tracks[4].clips.size();++c)check(p.tracks[4].clips[c].notes==song.tracks[4].clips[c].notes,"FEEL never touches the kick"+here);
        if(value==drawn)check(sameNotes(p,song),"at the FEEL it was drawn with the song is as it was"+here);
        auto whole=p;generate(whole);check(sameNotes(whole,p),"APPLY on the song changes nothing"+here);auto one=p;generate(one,Scope::track,genre%4,0,0);check(sameNotes(one,p),"APPLY on a track changes nothing"+here);
        auto back=p;back.settings.humanize=drawn;applyGlobalFeel(back,humanizeFeel);check(sameNotes(back,song),"the song comes back note for note"+here);}
    check(timing[1]>0&&timing[1]<timing[2]&&timing[2]<timing[4]&&level[2]<level[3]&&level[3]<level[4],"FEEL goes up little by little"+where+": "+std::to_string(timing[1])+" "+std::to_string(timing[2])+" "+std::to_string(timing[4])+" ms, "+std::to_string(level[2])+" "+std::to_string(level[3])+" "+std::to_string(level[4]));
    // what you moved by hand, and what is locked, is not written again
    auto hand=song;auto& mine=hand.tracks[1].clips[2];if(!mine.notes.empty())mine.notes.front().pitch=std::min(127,mine.notes.front().pitch+1);hand.tracks[3].locked=true;auto turned=hand;turned.settings.humanize=drawn>.5?0:1;applyGlobalFeel(turned,humanizeFeel);
    bool kept=turned.tracks[1].clips[2].notes.size()==mine.notes.size();for(size_t i=0;kept&&i<mine.notes.size();++i)kept=turned.tracks[1].clips[2].notes[i].pitch==mine.notes[i].pitch;check(kept,"FEEL plays the notes you moved, it does not write them again"+where);
    check(turned.tracks[3].clips==hand.tracks[3].clips,"FEEL leaves a locked track alone"+where);
}
// Drums, accompaniment and lead each at their own variation, and chords that keep clear of the lead: only the notes concerned change, and all of it can be taken back.
int rubs(const Project& p){int out=0;const auto& lead=p.tracks[(size_t)leadTrack];for(int t:{0,3})for(size_t c=0;c<lead.clips.size();++c)for(const auto& a:p.tracks[(size_t)t].clips[c].notes)for(const auto& b:lead.clips[c].notes){const int d=std::abs(a.pitch-b.pitch);out+=(d==1||d==13)&&std::min(a.start+a.length,b.start+b.length)-std::max(a.start,b.start)>.19;}return out;}
void groups(int genre){
    const auto song=written(genre,(std::uint32_t)(613*genre+29));const auto groupOf=[](const Project& p,size_t t){return isDrumTrack((int)t)?0:(int)t==leadTrack||p.tracks[t].part==2?2:1;};
    for(int g=0;g<3;++g)for(int level:{0,4}){auto p=song;p.settings.variationOf[(size_t)g]=level;applyVariation(p);const auto where=" group "+std::to_string(g)+" level "+std::to_string(level)+", genre "+std::to_string(genre);bool drums=true;
        for(size_t t=0;t<p.tracks.size();++t)if(groupOf(p,t)!=g&&(isDrumTrack((int)t)||g==0))for(size_t c=0;c<p.tracks[t].clips.size();++c)drums=drums&&p.tracks[t].clips[c].notes==song.tracks[t].clips[c].notes;
        check(drums,"the drums and the rest of the band vary each on their own,"+where);check(subOverBass(p)==0,"the sub stays under the bass,"+where);
        auto whole=p;generate(whole);check(sameNotes(whole,p),"APPLY on the song changes nothing,"+where);auto back=p;back.settings.variationOf={-1,-1,-1};applyVariation(back);check(sameNotes(back,song),"the song comes back note for note,"+where);}
    auto full=song;full.settings.partsClear=false;applyVariation(full);const auto where=", genre "+std::to_string(genre);long chords=0,left=0;
    for(size_t t=0;t<full.tracks.size();++t)for(size_t c=0;c<full.tracks[t].clips.size();++c){const auto &a=full.tracks[t].clips[c].notes,&b=song.tracks[t].clips[c].notes;if(t==0||t==3){chords+=(long)a.size();left+=(long)b.size();}else check(a==b,"only the chords give way"+where);}
    check(left<=chords&&left>=chords*.98,"the chords lose only the notes that rub"+where);check(rubs(song)<=rubs(full),"fewer rubs with the lead"+where);
    auto again=full;again.settings.partsClear=true;applyVariation(again);check(sameNotes(again,song),"clear, full and clear again: the same notes"+where);
}
// A section or a clip applied by itself is the one the whole song has.
void scopes(int genre){
    const auto song=written(genre,(std::uint32_t)(271*genre+3));const auto where=", genre "+std::to_string(genre);
    for(int s=0;s<(int)song.sections.size();++s){auto p=song;generate(p,Scope::section,0,s,0);check(sameNotes(p,song),"APPLY on section "+std::to_string(s)+" changes nothing"+where);const int t=std::array<int,6>{0,1,3,5,8,leadTrack}[(size_t)(s+genre)%6];auto q=song;generate(q,Scope::clip,t,s,0);check(sameNotes(q,song),"APPLY on clip "+std::to_string(s)+" of track "+std::to_string(t)+" changes nothing"+where);}
    const int at=(int)song.sections.size()/2;auto fresh=song;generate(fresh,Scope::section,0,at,(std::uint32_t)(977+genre));auto again=fresh;generate(again,Scope::section,0,at,0);check(sameNotes(again,fresh),"APPLY on a new section changes nothing"+where);
}
void structures(int genre){
    const auto song=written(genre,(std::uint32_t)(77+genre)),model=written((genre+5)%16,(std::uint32_t)(99+genre));auto p=song;const auto where=", genre "+std::to_string(genre);
    const auto laid=[&](const Project& q){bool ok=q.sections.size()==model.sections.size();for(size_t s=0;ok&&s<q.sections.size();++s)ok=q.sections[s].type==model.sections[s].type&&q.sections[s].bars==model.sections[s].bars&&q.sections[s].name==model.sections[s].name;return ok;};
    check(applyForm(p,model.sections,5)&&laid(p),"a structure is laid down as it is"+where);generate(p,Scope::song,0,0,(std::uint32_t)(1234+genre));check(laid(p),"a new song keeps the structure that was asked for"+where);
    auto locked=song;locked.tracks[1].clips[0].locked=true;const auto kept=locked;check(!applyForm(locked,model.sections,5)&&sameNotes(locked,kept),"a structure never moves what is locked"+where);
    auto radio=song;radio.settings.targetEnabled=true;radio.settings.targetSeconds=210;check(rearrangeSong(radio,11)&&std::abs(radio.secondsAt(radio.length())-210)<12,"the ready length is met"+where);
}
}
int main(int argc,char** argv){
    const std::string what=argc>1?argv[1]:"--all";
    for(int genre=0;genre<16;++genre){if(what=="--locks"||what=="--all")locks(genre);if(what=="--variation"||what=="--all")variation(genre);if(what=="--structures"||what=="--all")structures(genre);
        if(what=="--feel"||what=="--all")feel(genre);if(what=="--groups"||what=="--all")groups(genre);if(what=="--scopes"||what=="--all")scopes(genre);}
    std::cout<<(failures?"FAILED ":"passed ")<<what<<" on 16 styles, "<<failures<<" failures\n";return failures?1:0;
}
