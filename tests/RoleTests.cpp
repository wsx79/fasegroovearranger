// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// WHAT A PRODUCER MAKES OF THE BAND (BandJobs.h): who carries the record, who supports it, who is silent, and that it is another story in another song and in another take.
// The craft of the players, every one of them at work in every section, is checked in the other tests (BandProject.h).
#include "BandProject.h"
#include "../Source/core/ElectronicStyles.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
using namespace fga;
static void require(bool b,const std::string& s){if(!b)throw std::runtime_error(s);}
static std::mutex door;
template<class F> static void inParallel(int n,F f){std::atomic<int> next{0};std::vector<std::thread> work;std::exception_ptr bad;for(int w=0;w<4;++w)work.emplace_back([&]{try{for(int i;(i=next++)<n;)f(i);}catch(...){std::lock_guard<std::mutex> lock(door);bad=std::current_exception();next=n;}});for(auto& t:work)t.join();if(bad)std::rethrow_exception(bad);}
static long stepOf(double b){return (long)std::floor(b*4+.36);}
static Project song(int genre,unsigned seed){auto p=newProject(genre);p.settings.randomAutomation=false;generate(p,Scope::song,0,0,seed);return p;}
static char letter(const Clip& c){return c.job>0?(char)(c.job&127):'W';}
static bool body(Section s){return s==Section::main||s==Section::drop;}
// where a part strikes in a section, as the 16ths of its first eight bars: the figure you remember
static std::set<long> figure(const Clip& c){std::set<long> s;for(const auto& n:c.notes)if(!n.articulationKey&&n.velocity>30&&n.start<32)s.insert(stepOf(n.start));return s;}
static double unlike(const std::set<long>& a,const std::set<long>& b){if(a.empty()&&b.empty())return 0;int both=0;for(long k:a)both+=(int)b.count(k);return 1.-double(both)/double(a.size()+b.size()-both);}

// THE KEYS REST, LAY DOWN AND RUN: over sixty-four songs, in windows of two bars of every verse and drop
static void roles(){
    int windows=0,silent=0,one=0,fast=0,strokes=0,on=0,songs=0;std::map<char,int> keys;std::array<int,4> out{},all{};double semis=0;int falls=0,lifts=0,climbs=0,grows=0,breaks=0;double accent=0;int parts=0;
    inParallel(numGenres*4,[&](int i){const int g=i%numGenres;const auto p=song(g,(unsigned)(i*7919+101));int w=0,s=0,o=0,f=0,st=0,be=0,fa=0,li=0,cl=0,gr=0,br=0,pa=0;std::map<char,int> k;std::array<int,4> ou{},al{};double ac=0;int gri=0;
        for(size_t si=0;si<p.sections.size();++si){const auto type=p.sections[si].type;const auto& c=p.tracks[0].clips[si];
            if(body(type)){++k[c.notes.empty()?'-':letter(c)];int q=0;for(int ti:{0,1,2,3}){++al[(size_t)q];ou[(size_t)q++]+=p.tracks[(size_t)ti].clips[si].notes.empty();}
                std::map<long,int> level;for(const auto& n:c.notes)if(!n.articulationKey&&n.velocity>30)level[stepOf(n.start)]=std::max(level[stepOf(n.start)],n.velocity);
                for(int b=0;b+2<=p.sections[si].bars;b+=2){int hits=0;for(auto x=level.lower_bound(b*16L);x!=level.end()&&x->first<(b+2)*16L;++x)++hits;++w;s+=hits==0;o+=hits>0&&hits<=2;f+=hits>=16;}
                for(const auto& e:level){++st;be+=e.first%4==0;}
                if(level.size()>=8){double m=0,v=0;for(const auto& e:level)m+=e.second;m/=(double)level.size();for(const auto& e:level)v+=(e.second-m)*(e.second-m);ac+=std::sqrt(v/(double)level.size());++pa;}}
            const int bars=p.sections[si].bars;
            if(type==Section::buildup&&bars>=4&&!isAfroLatinGenre(g)&&si+1<p.sections.size()&&p.sections[si+1].type==Section::drop){std::vector<std::pair<int,int>> top;for(int b=0;b<bars;++b){int t=-1;for(const auto& n:c.notes)if(!n.articulationKey&&n.velocity>30&&n.start>=b*4-.1&&n.start<b*4+3.9)t=std::max(t,n.pitch);if(t>0)top.push_back({b,t});}
                if(top.size()>1){++li;for(size_t j=1;j<top.size();++j)fa+=top[j].second<top[j-1].second-2&&!(bars>=16&&top[j].first==bars/2);cl+=top.back().second-top.front().second>=5;}}
            if(type==Section::breakdown&&bars>=8){double a=0,b=0;for(int ti:{0,2,3,(int)leadTrack})for(const auto& n:p.tracks[(size_t)ti].clips[si].notes)(n.start<bars*2?a:b)+=n.length*n.velocity;if(a>0){++br;gr+=b>=a*.8;}}}
        // (no note of the melody is held into a semitone of the pad, the keys or the guitar: a semitone, a ninth, and the octaves of it)
        std::vector<std::array<double,3>> held;for(int ti:{0,2,3})for(size_t ci=0;ci<p.tracks[(size_t)ti].clips.size();++ci)for(const auto& n:p.tracks[(size_t)ti].clips[ci].notes)if(!n.articulationKey)held.push_back({p.clipStart(ti,(int)ci)+n.start,p.clipStart(ti,(int)ci)+n.start+n.length,(double)n.pitch});
        for(size_t ci=0;ci<p.tracks[(size_t)leadTrack].clips.size();++ci)for(const auto& n:p.tracks[(size_t)leadTrack].clips[ci].notes){const double from=p.clipStart(leadTrack,(int)ci)+n.start;gri+=std::any_of(held.begin(),held.end(),[&](const auto& x){const int d=std::abs((int)x[2]-n.pitch);return (d==1||d==13)&&std::min(from+n.length,x[1])-std::max(from,x[0])>=.5;});}
        std::lock_guard<std::mutex> lock(door);++songs;windows+=w;silent+=s;one+=o;fast+=f;strokes+=st;on+=be;falls+=fa;lifts+=li;climbs+=cl;grows+=gr;breaks+=br;accent+=ac;parts+=pa;semis+=gri;for(const auto& e:k)keys[e.first]+=e.second;for(size_t q=0;q<4;++q){out[q]+=ou[q];all[q]+=al[q];}});
    const auto pc=[](double a,double b){return (int)std::lround(100*a/std::max(1.,b));};
    std::cout<<"ROLES "<<songs<<" songs; two bars of the keys: silent "<<pc(silent,windows)<<"%, one or two strokes "<<pc(one,windows)<<"%, sixteen or more "<<pc(fast,windows)<<"%; on the beat "<<pc(on,strokes)<<"%; sections without keys "<<pc(out[0],all[0])<<"%, bass "<<pc(out[1],all[1])<<"%, pad "<<pc(out[2],all[2])<<"%, guitar "<<pc(out[3],all[3])
        <<"%; lifts "<<lifts<<" falls "<<falls<<" climb "<<climbs<<"; breaks that keep growing "<<grows<<" of "<<breaks<<"; accents "<<accent/std::max(1,parts)<<"; melody held against a semitone "<<semis<<"; keys' jobs";for(const auto& e:keys)std::cout<<" "<<e.first<<e.second;std::cout<<"\n";
    require(pc(silent,windows)>=6&&pc(one,windows)>=12&&pc(fast,windows)>=6,"the keys rest, lay a chord down and run");require(pc(on,strokes)>=28&&pc(on,strokes)<=65,"the keys stand on the beat as much as off it");
    require(keys.size()>=8,"the keys have many ways of playing");for(const auto& e:keys)require(e.second*4<=all[0]+all[0]/5,std::string("no way of playing is the keys' habit: ")+e.first);
    require(pc(out[1],all[1])<=12,"the bass is the floor of the record");require(pc(out[3],all[3])>=8&&pc(out[3],all[3])<=60&&pc(out[2],all[2])<=75,"guitar and pad come and go");
    require(lifts>=20&&falls*25<=lifts&&climbs*10>=lifts*8,"a lift rises ("+std::to_string(falls)+" falls, "+std::to_string(climbs)+" of "+std::to_string(lifts)+")");require(grows*10>=breaks*8,"a break grows ("+std::to_string(grows)+" of "+std::to_string(breaks)+")");
    require(accent/parts>=10,"the strong strokes stand out");require(semis*4<=songs,"the melody is not held into a semitone of the band ("+std::to_string(semis)+")");
}
// ANOTHER TAKE IS ANOTHER PART, AND ANOTHER SONG ANOTHER RECORD: how far the figures go, and every part where the job is asked
static void variety(){
    std::array<int,4> apart{},n{};std::array<int,4> songFar{},songN{};static constexpr int parts[4]{0,1,3,leadTrack};
    inParallel(numGenres*3,[&](int i){const int g=i%numGenres;const auto p=song(g,(unsigned)(i*104729+77));const auto other=song(g,(unsigned)(i*104729+78));std::array<int,4> f{},m{},sf{},sn{};
        for(int k=0;k<4;++k){auto q=p;generate(q,Scope::track,parts[k],0,(unsigned)(i*31+k+5));double d=0;int c=0;for(size_t si=0;si<p.sections.size();++si)if(body(p.sections[si].type)){d+=unlike(figure(p.tracks[(size_t)parts[k]].clips[si]),figure(q.tracks[(size_t)parts[k]].clips[si]));++c;}++m[(size_t)k];f[(size_t)k]+=d/std::max(1,c)>=.5;
            for(size_t ti=0;ti<p.tracks.size();++ti)if((int)ti!=parts[k])for(size_t ci=0;ci<p.tracks[ti].clips.size();++ci)require(q.tracks[ti].clips[ci].job==p.tracks[ti].clips[ci].job,"a new take of one part leaves the others their jobs");
            const auto first=[&](const Project& x,Section t){for(size_t si=0;si<x.sections.size();++si)if(x.sections[si].type==t)return figure(x.tracks[(size_t)parts[k]].clips[si]);return std::set<long>{};};++sn[(size_t)k];sf[(size_t)k]+=(unlike(first(p,Section::main),first(other,Section::main))+unlike(first(p,Section::drop),first(other,Section::drop)))/2>=.5;}
        std::lock_guard<std::mutex> lock(door);for(size_t k=0;k<4;++k){apart[k]+=f[k];n[k]+=m[k];songFar[k]+=sf[k];songN[k]+=sn[k];}});
    const char* name[4]{"keys","bass","guitar","lead"};std::cout<<"VARIETY another take is another figure:";for(size_t k=0;k<4;++k)std::cout<<" "<<name[k]<<" "<<apart[k]<<"/"<<n[k];std::cout<<"; another song:";for(size_t k=0;k<4;++k)std::cout<<" "<<name[k]<<" "<<songFar[k]<<"/"<<songN[k];std::cout<<"\n";
    require(apart[0]*10>=n[0]*7,"a new take of the keys is another part");require(apart[2]*10>=n[2]*5,"a new take of the guitar is another part");require(apart[1]*10>=n[1]*3,"a new take of the bass is another line");require(songFar[0]*10>=songN[0]*7&&songFar[2]*10>=songN[2]*6&&songFar[1]*10>=songN[1]*4,"another song of the style is another record");
}
// THE JOB STAYS WITH THE TAKE: APPLY writes the same song, whatever was remembered and after a singer came and went; a part asked for by itself is heard; a lock is a lock; nobody is silent from the first
// bar to the last; a song without a producer, or saved before there was one, is written as it was
static void keeps(){
    inParallel(numGenres*2,[&](int i){const int g=i%numGenres;const auto p=song(g,(unsigned)(i*15485863+9));const auto same=[&](const Project& a,const Project& b){for(size_t ti=0;ti<a.tracks.size();++ti)if(!(a.tracks[ti].clips==b.tracks[ti].clips))return false;return true;};
        auto again=p;generate(again);require(same(p,again),"APPLY writes the same song");for(int ti:{0,1,2,3,(int)leadTrack}){auto q=p;applyInstrumentChange(q,ti,false);require(same(p,q),"APPLY on one part leaves the song as it is");}
        auto bare=p;for(auto& t:bare.tracks)for(auto& c:t.clips){c.bandSource=c.bandResult=c.takeSource=0;c.notes.clear();}generate(bare);require(same(p,bare),"the song comes back from its settings and its jobs");
        auto sung=p;for(bool singer:{true,false}){sung.settings.vocalsPresent=singer;generate(sung);}require(same(p,sung),"a singer comes and goes: the same song");
        auto chords=p;const int was=p.settings.extension;for(int x:{(was+1)%3,was}){chords.settings.extension=x;applyInstrumentChange(chords,0,true);}require(chords.tracks[0].clips==p.tracks[0].clips&&chords.tracks[2].clips==p.tracks[2].clips&&chords.tracks[3].clips==p.tracks[3].clips,"other chords and back: the same parts");
        for(int ti:{0,1,3,(int)leadTrack}){bool heard=false;for(size_t si=0;si<p.sections.size();++si)heard=heard||(!p.tracks[(size_t)ti].clips[si].notes.empty());require(heard,"everybody in the band plays somewhere");}
        int drop=0;while(drop<(int)p.sections.size()&&p.sections[(size_t)drop].type!=Section::drop)++drop;if(drop<(int)p.sections.size())for(int ti:{0,1,3})for(unsigned s:{5u,91u,700u}){auto q=p;generate(q,Scope::clip,ti,drop,s+(unsigned)i);require(!q.tracks[(size_t)ti].clips[(size_t)drop].notes.empty(),"a part asked for by itself is heard");
            for(size_t si=0;si<p.sections.size();++si)if((int)si!=drop)require(q.tracks[(size_t)ti].clips[si]==p.tracks[(size_t)ti].clips[si],"one clip written again leaves the others");}
        auto held=p;held.tracks[0].clips[1].locked=true;const auto kept=held.tracks[0].clips[1];generate(held,Scope::track,0,0,4711u);require(held.tracks[0].clips[1]==kept,"a locked clip keeps its notes and its job");
        // (no producer: nobody has a job; given to a song of before, none is invented by an APPLY)
        auto free=samples::band(g);free.settings.randomAutomation=false;generate(free,Scope::song,0,0,(unsigned)(i*15485863+9));for(const auto& t:free.tracks)for(const auto& c:t.clips)require(c.job<=0,"without a producer nobody is given a job");
        auto old=free;old.settings.producer=true;generate(old);require(same(free,old),"a song from before the producer stays as it was");
        // (the instrument is still yours: a lane you have closed is closed)
        if(isElectronicGenre(g)){auto q=p;q.tracks[3].engine.laneMute.fill(true);applyInstrumentChange(q,3,false);for(const auto& c:q.tracks[3].clips)require(c.notes.empty(),"muted lanes are silent");}
        // (the snare of the styles that have a drummer: written again by itself it is another passage, and stays what it is under an APPLY. In Neo Soul and Chill two and four are always there: the soft strokes change)
        if(g==(int)Genre::soulful||g==(int)Genre::gospel||g==(int)Genre::deepHouse||g==(int)Genre::discoHouse||g==(int)Genre::neoSoul||g==(int)Genre::chill){
            int verse=0;while(verse<(int)p.sections.size()&&p.sections[(size_t)verse].type!=Section::main)++verse;const auto strokes=[&](const Project& q){std::set<long> at;for(const auto& n:q.tracks[5].clips[(size_t)verse].notes)if(n.velocity>50||g>=(int)Genre::neoSoul)at.insert(std::lround(n.start*4));return at;};
            std::set<std::set<long>> heard;for(unsigned s=1;s<=8;++s){auto q=p;generate(q,Scope::clip,5,verse,s*7919u);heard.insert(strokes(q));auto apply=q;generate(apply,Scope::clip,5,verse,0);require(strokes(apply)==strokes(q),"the snare keeps its passage");}require(heard.size()>=3,"another take of the snare is another passage");}
        // (DENSITY is still DENSITY)
        const auto busy=[&](double d){auto q=p;q.settings.density=d;applyGlobalFeel(q,densityFeel);size_t n=0;for(int ti:{0,3})for(const auto& c:q.tracks[(size_t)ti].clips)n+=figure(c).size();return n;};
        const auto low=busy(.15),high=busy(.95);require(low<high,"DENSITY moves the strokes of the keys and the guitar");});
    std::cout<<"KEEPS the songs are the same after APPLY, a singer, other chords; clips, locks, old songs and DENSITY as promised\n";
}
// THE DROP IS STILL THE DROP: the whole band strikes more there than in the verse
static void energy(){
    int songs=0,more=0;inParallel(numGenres*3,[&](int i){const auto p=song(i%numGenres,(unsigned)(i*32452843+3));std::array<double,2> sum{},bars{};for(size_t si=0;si<p.sections.size();++si){const auto t=p.sections[si].type;if(!body(t))continue;const size_t k=t==Section::drop;bars[k]+=p.sections[si].bars;for(int ti=0;ti<trackCount;++ti)for(const auto& n:p.tracks[(size_t)ti].clips[si].notes)sum[k]+=n.velocity*n.velocity;}
        std::lock_guard<std::mutex> lock(door);if(bars[0]>0&&bars[1]>0){++songs;more+=sum[1]/bars[1]>sum[0]/bars[0];}});
    std::cout<<"ENERGY the drops are fuller than the verses in "<<more<<" of "<<songs<<" songs\n";require(more*20>=songs*19,"the drop is fuller than the verse");
}
// EVERYBODY IN TUNE (InTune.h): in the song, and above all when a part is written again by itself and arrives among parts that cannot move. Semitones and ninths between two players, a quarter of a beat or
// more together, counted for a whole song; then the colours of the chords; then the verses, where somebody has to be there after eight bars of bass and drums.
static int rubs(const Project& p){
    struct Sound{double from,to;int pitch,track;};std::vector<Sound> all;for(int ti:{0,2,3,(int)leadTrack}){const auto& t=p.tracks[(size_t)ti];if(t.mute)continue;for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes)if(!n.articulationKey)all.push_back({at+n.start,at+n.start+n.length,n.pitch,ti});}}
    std::stable_sort(all.begin(),all.end(),[](const Sound& a,const Sound& b){return a.from<b.from;});int count=0;
    for(size_t i=0;i<all.size();++i)for(size_t j=i+1;j<all.size()&&all[j].from<all[i].to;++j){const int d=std::abs(all[i].pitch-all[j].pitch);if((d==1||d==13)&&all[i].track!=all[j].track&&std::min(all[i].to,all[j].to)-all[j].from>=.25)++count;}
    return count;
}
static void tune(){
    const auto sour=[](const std::string& name){return name.find("maj7sus")!=std::string::npos||name.find("maj9sus")!=std::string::npos||name.find("(maj7")!=std::string::npos;};
    inParallel(numGenres,[&](int g){if(isElectronicGenre(g))return;const auto base=newProject(g).settings;for(int scale=0;scale<13;++scale)for(int extension:{1,2,3,4,6,8,9,10}){auto s=base;s.scale=scale;s.extension=extension;s.chordCount=8;s.freeChords.fill(-1);
        for(size_t i=0;i<s.degrees.size();++i)s.degrees[i]=(int)(i%7);for(const auto& name:chordNames(s))require(!sour(name),"no sour colour in the chords: "+name+", style "+std::to_string(g)+", scale "+std::to_string(scale)+", colour "+std::to_string(extension));}});
    int written=0,again=0,songs=0,naked=0,worst=0;inParallel(numGenres*2,[&](int i){const int g=i%numGenres;auto p=song(g,(unsigned)(i*49979687+5));const int one=rubs(p);
        for(size_t si=0;si<p.sections.size();++si)for(const auto& name:chordNames(resolveSectionHarmony(p,(int)si)))require(!sour(name),"no sour colour in the chords: "+name);
        int run=0,longest=0;for(size_t si=0;si<p.sections.size();++si){const auto& sec=p.sections[si];if(!body(sec.type)){run=0;continue;}for(int b=0;b+4<=sec.bars;b+=4){int there=0;for(int ti:{0,2,3,(int)leadTrack}){const auto& notes=p.tracks[(size_t)ti].clips[si].notes;there+=std::any_of(notes.begin(),notes.end(),[&](const Note& n){return n.start<b*4+15.9&&n.start+n.length>b*4+.3;});}run=there>1?0:run+4;longest=std::max(longest,run);}}
        auto q=p;for(int ti:{0,3,2,(int)leadTrack})generate(q,Scope::track,ti,0,(unsigned)(i*7919+ti*131+1));const int two=rubs(q);
        std::lock_guard<std::mutex> lock(door);++songs;written+=one;again+=two;if(g!=(int)Genre::techno&&g!=(int)Genre::electroHouse){naked+=longest>12;worst=std::max(worst,longest);}});
    std::cout<<"TUNE semitones between two players, in a song "<<(double)written/songs<<", with every part written again by itself "<<(double)again/songs<<"; bass and drums with one player or none: at most "<<worst<<" bars, over twelve in "<<naked<<" songs\n";
    require(written<=songs*3,"a song is in tune");require(again<=songs*4,"a part written again by itself is in tune with the others");require(naked*6<=songs&&worst<=24,"somebody comes in over the bass and the drums");
}
int main(int argc,char** argv){try{const std::string part=argc>1?argv[1]:"";
    if(part.empty()||part=="--roles"){roles();energy();}if(part.empty()||part=="--variety")variety();if(part.empty()||part=="--keeps")keeps();if(part.empty()||part=="--tune")tune();
    std::cout<<"Role checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
