// SPDX-License-Identifier: AGPL-3.0-or-later
#include "SongChoice.h"
#include "ElectronicStyles.h"
#include "../../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include <algorithm>
#include <cmath>
#include <future>
#include <map>
#include <set>
#include <thread>

namespace fga {
namespace {
std::uint32_t scramble(std::uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
// a trait inside its good range scores 1, and falls to 0 over `slope` outside it
double inside(double x,double low,double high,double slope){return x<low?std::max(0.,1-(low-x)/slope):x>high?std::max(0.,1-(x-high)/slope):1.;}
struct Stroke{double beat=0,end=0;int low=127,high=0;std::vector<std::pair<int,double>> voices;};   // each voice with the beat it stops at
using Line=std::map<long,Stroke>;   // by absolute 16th, a strum or a roll is one stroke
// what sounds between two beats of a track, as written, a loop clip repeated
Line strokesOf(const Project& p,int ti,double from,double to){
    Line line;if(ti<0||ti>=(int)p.tracks.size())return line;const auto& t=p.tracks[(size_t)ti];if(t.mute)return line;
    for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;
        for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(n.articulationKey||n.velocity<=0||b<from-.09||b>=to-.09)continue;
            auto& s=line[(long)std::floor(b*4+.36)];if(s.voices.empty())s.beat=b;s.voices.push_back({n.pitch,b+n.length});s.low=std::min(s.low,n.pitch);s.high=std::max(s.high,n.pitch);s.end=std::max(s.end,b+n.length);}}
    return line;
}
int sectionOf(const Project& p,Section type,bool last=false){int found=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==type){found=i;if(!last)break;}return found;}
bool chordTone(const sgk::Chord& ch,int pitch,bool seventh=true){const int r=((pitch-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(seventh&&ch.seventh>0&&r==ch.seventh%12);}
double overlap(const std::set<long>& a,const std::set<long>& b){if(a.empty()||b.empty())return 0;int both=0;for(long x:a)both+=(int)b.count(x);return 2.*both/double(a.size()+b.size());}
std::set<long> cell(const Line& line,long from,long steps){std::set<long> out;for(auto it=line.lower_bound(from);it!=line.end()&&it->first<from+steps;++it)out.insert(it->first-from);return out;}
struct Weights{std::array<double,SongReview::traits> w;};
//                        tune breath comp bass contrast theme develop consonance top pocket
constexpr Weights sungWeights{{{1.6,1.0,1.1,.8,.8,1.0,.8,1.2,1.1,.7}}};
constexpr Weights grooveWeights{{{1.2,.8,1.0,1.1,1.0,.8,.9,1.0,.7,1.3}}};
constexpr Weights handsWeights{{{1.0,.8,.5,1.0,.8,.6,1.0,1.0,.4,1.3}}};   // Afro and Latin: the figures go round, the drums speak
constexpr Weights machineWeights{{{1.2,.4,.4,1.0,1.2,.5,1.1,.8,.2,1.4}}};
const Weights& weightsOf(int genre){
    if(isElectronicGenre(genre))return machineWeights;if(isAfroLatinGenre(genre))return handsWeights;
    switch(Genre(normaliseGenre(genre))){case Genre::soulful:case Genre::deepHouse:case Genre::gospel:case Genre::neoSoul:case Genre::chill:case Genre::pianoHouse:case Genre::ninetiesHouse:return sungWeights;default:return grooveWeights;}
}
}

SongPrint songPrint(const Project& p){
    SongPrint x;const int drop=sectionOf(p,Section::drop)>=0?sectionOf(p,Section::drop):sectionOf(p,Section::main);if(drop<0||p.tracks.size()<=(size_t)leadTrack)return x;
    x.valid=true;x.genre=p.settings.genre;x.character=songCharacterIndex(p);const double from=p.sectionStart(drop),to=from+std::min(8,p.sections[(size_t)drop].bars)*4.;const int bars=std::max(1,(int)std::lround((to-from)/4));
    const auto cellOf=[&](int ti){std::array<float,16> c{};for(const auto& e:strokesOf(p,ti,from,to))c[(size_t)(((e.first%16)+16)%16)]+=1.f/(float)bars;for(auto& v:c)v=std::min(1.f,v);return c;};
    x.keys=cellOf(0);x.bass=cellOf(1);x.guitar=cellOf(3);x.hook=cellOf(leadTrack);
    {const auto lead=strokesOf(p,leadTrack,from,from+8);int last=-1;size_t i=0;for(const auto& e:lead){if(last>=0&&i<x.contour.size())x.contour[i++]=(float)std::clamp((e.second.high-last)/7.,-1.,1.);last=e.second.high;}}
    {const auto kick=strokesOf(p,4,from,to),bass=strokesOf(p,1,from,to);int on=0;for(const auto& e:bass)on+=(int)kick.count(e.first);x.bassOnKick=bass.empty()?0.f:(float)on/(float)bass.size();}
    {const auto h=activeHarmony(p,drop);int changes=0;auto last=chordAtBeat(h,from+.01);for(double b=from+1;b<to;b+=1){const auto ch=chordAtBeat(h,b+.01);changes+=ch.rootPc!=last.rootPc||ch.third!=last.third;last=ch;}x.harmonicRhythm=std::min(1.f,(float)changes/(float)bars);}
    int all=0,drops=0;for(const auto& s:p.sections){all+=s.bars;if(s.type==Section::drop)drops+=s.bars;}x.bars=all;x.dropShare=all?(float)drops/(float)all:0.f;
    // who carries the first verse: the part with the most to say above the bass
    {const int verse=sectionOf(p,Section::main);double most=0;if(verse>=0)for(int ti:{0,2,3,leadTrack}){const double v0=p.sectionStart(verse);const auto line=strokesOf(p,ti,v0,v0+std::min(8,p.sections[(size_t)verse].bars)*4.);if((double)line.size()>most){most=(double)line.size();x.leader=ti;}}}
    // how the song opens: the first bar the kick plays, over the first sixteen
    {const auto kick=strokesOf(p,4,0,64);x.opening=kick.empty()?1.f:std::min(1.f,(float)kick.begin()->first/256.f);}
    return x;
}
double songDistance(const SongPrint& a,const SongPrint& b){
    if(!a.valid||!b.valid)return 1;
    const auto apart=[](const auto& x,const auto& y){double d=0,all=0;for(size_t i=0;i<x.size();++i){d+=std::abs(x[i]-y[i]);all+=std::max(std::abs(x[i]),std::abs(y[i]));}return all>0?std::min(1.,d/all):0.;};
    double d=.20*apart(a.keys,b.keys)+.16*apart(a.hook,b.hook)+.18*apart(a.contour,b.contour)+.12*apart(a.bass,b.bass)+.08*apart(a.guitar,b.guitar);
    d+=.05*std::min(1.,std::abs(a.bassOnKick-b.bassOnKick)*2.)+.05*std::min(1.,std::abs(a.harmonicRhythm-b.harmonicRhythm)*2.)+.05*(a.leader!=b.leader)+.05*(a.character!=b.character)+.03*std::min(1.,std::abs(a.opening-b.opening)*2.)+.03*std::min(1.,std::abs(a.bars-b.bars)/48.);
    return d;
}

SongReview reviewSong(const Project& p){
    SongReview r;if(p.tracks.size()<=(size_t)leadTrack)return r;auto& v=r.value;v.fill(.5);
    const int firstDrop=sectionOf(p,Section::drop),lastDrop=sectionOf(p,Section::drop,true),verse=sectionOf(p,Section::main);const bool machine=isElectronicGenre(p.settings.genre);
    const double end=p.sectionStart((int)p.sections.size());
    std::array<Line,4> band{strokesOf(p,0,0,end),strokesOf(p,1,0,end),strokesOf(p,3,0,end),strokesOf(p,leadTrack,0,end)};const auto& keys=band[0];const auto& bass=band[1];const auto& guitar=band[2];const auto& lead=band[3];const auto kick=strokesOf(p,4,0,end);
    const auto between=[&](const Line& l,int si){const long a=std::lround(p.sectionStart(si)*4),b=std::lround(p.sectionStart(si+1)*4);return std::pair{l.lower_bound(a),l.lower_bound(b)};};
    const auto count=[&](const Line& l,int si){const auto [a,b]=between(l,si);return (double)std::distance(a,b);};
    // THE TUNE: a second bar that answers the first, a range one can hold in mind, one summit, a leap that turns back, an end at home
    if(firstDrop>=0){const long from=std::lround(p.sectionStart(firstDrop)*4);std::vector<std::pair<long,int>> h;for(auto it=lead.lower_bound(from);it!=lead.end()&&it->first<from+32;++it)h.push_back({it->first-from,it->second.high});
        if(h.size()>=4){int low=127,high=0,echoed=0,first=0,turned=0,leaps=0,steps=0,tops=0;for(const auto& n:h){low=std::min(low,n.second);high=std::max(high,n.second);}
            for(size_t i=0;i<h.size();++i){tops+=h[i].second==high;if(h[i].first<16){++first;echoed+=std::any_of(h.begin(),h.end(),[&](const auto& o){return std::abs(o.first-h[i].first-16)<=0;});}
                if(i+1<h.size()){const int d=h[i+1].second-h[i].second;steps+=d!=0&&std::abs(d)<=2;if(std::abs(d)>=5){++leaps;if(i+2<h.size()){const int e=h[i+2].second-h[i+1].second;turned+=e*d<=0;}}}}
            const double moves=(double)h.size()-1;const auto ch=chordAtBeat(activeHarmony(p,firstDrop),p.sectionStart(firstDrop)+h.back().first*.25+.01);
            v[SongReview::tune]=.26*std::min(1.,1.4*echoed/std::max(1,first))+.18*inside(high-low,machine?3:5,machine?14:14,6)+.14*(tops<=2?1.:tops==3?.6:.2)+.14*(leaps?double(turned)/leaps:.7)+.14*inside(steps/moves,.25,.8,.35)+.14*(chordTone(ch,h.back().second)?1.:0.);}
        else {v[SongReview::tune]=0;++r.faults;}}
    // THE BREATH: in the drops the lead leaves a real silence in every four bars
    {int windows=0,rests=0;for(int si=0;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::drop)continue;for(int b=0;b+4<=p.sections[(size_t)si].bars;b+=4){const double w=p.sectionStart(si)+b*4.;double heard=w,gap=0;
                for(auto it=lead.lower_bound(std::lround(w*4));it!=lead.end()&&it->first<std::lround(w*4)+64;++it){gap=std::max(gap,it->second.beat-heard);heard=std::max(heard,it->second.end);}gap=std::max(gap,w+16-heard);++windows;rests+=gap>=1.;}}
     v[SongReview::breath]=windows?double(rests)/windows:.5;if(windows&&!machine&&rests*4<windows)++r.faults;}
    // THE COMP leaves holes: bars of the verses in which keys and guitar both stay out for a beat and a half
    {int bars=0,open=0;double strokes=0;for(int si=0;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::main)continue;for(int b=0;b<p.sections[(size_t)si].bars;++b){const long w=std::lround((p.sectionStart(si)+b*4.)*4);long last=w-1,gap=0;int n=0;
                for(long k=w;k<w+16;++k)if(keys.count(k)||guitar.count(k)){gap=std::max(gap,k-last-1);last=k;++n;}gap=std::max(gap,w+16-last-1);++bars;open+=gap>=5;strokes+=n;}}
     if(bars)v[SongReview::comp]=.6*inside(double(open)/bars,.35,.95,.35)+.4*inside(strokes/bars,2.5,8,4);}
    // THE BASS has its own line: it does not merely double the keys, it moves away from the root, its bars come back but not all alike
    {int all=0,doubled=0,rooted=0;std::map<std::set<long>,int> shapes;int bars=0;for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const auto h=activeHarmony(p,si);const auto [a,b]=between(bass,si);
            for(auto it=a;it!=b;++it){++all;doubled+=(int)keys.count(it->first);rooted+=((it->second.low-chordAtBeat(h,it->second.beat+.02).rootPc)%12+12)%12==0;}
            for(int k=0;k<p.sections[(size_t)si].bars;++k){const auto c=cell(bass,std::lround((p.sectionStart(si)+k*4.)*4),16);if(!c.empty()){++shapes[c];++bars;}}}
     if(all&&bars){int common=0;for(const auto& e:shapes)common=std::max(common,e.second);const double doubling=double(doubled)/all;
        v[SongReview::bassLine]=.4*inside(doubling,.15,.6,.35)+.3*inside(double(rooted)/all,machine?.4:.35,machine?1.:.85,.3)+.3*inside(double(common)/bars,.12,.7,.3);if(doubling>.95&&!machine)++r.faults;}
     else {v[SongReview::bassLine]=0;++r.faults;}}
    // THE CONTRAST: the drop says more than the verse, the break less than both
    const auto density=[&](Section type){double n=0,b=0;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==type){for(const auto& l:band)n+=count(l,si);b+=p.sections[(size_t)si].bars;}return b>0?n/b:0.;};
    {const double main=density(Section::main),drop=density(Section::drop),rest=density(Section::breakdown);if(main>0&&drop>0){v[SongReview::contrast]=.65*inside(drop/main,1.08,1.6,.2)+.35*(rest>0?inside(rest/drop,.2,.75,.3):.5);if(drop<main*.93)++r.faults;}}
    // THE THEME goes round the band: the hook's rhythm is met in the keys or the guitar outside the drops
    if(firstDrop>=0){const auto head=cell(lead,std::lround(p.sectionStart(firstDrop)*4),16);double sum=0;int n=0;if(head.size()>=2)for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type==Section::drop||type==Section::buildup)continue;double best=0;
                for(int b=0;b<std::min(16,p.sections[(size_t)si].bars);++b){const long w=std::lround((p.sectionStart(si)+b*4.)*4);for(const Line* l:{&keys,&guitar,&lead})best=std::max(best,overlap(head,cell(*l,w,16)));}sum+=best;++n;}
        if(n)v[SongReview::theme]=inside(sum/n,.75,1,.45);}
    // THE DEVELOPMENT: the last drop keeps the hook and changes what surrounds it
    if(firstDrop>=0&&lastDrop>firstDrop){const long a=std::lround(p.sectionStart(firstDrop)*4),b=std::lround(p.sectionStart(lastDrop)*4);const long steps=16L*std::min({8,p.sections[(size_t)firstDrop].bars,p.sections[(size_t)lastDrop].bars});
        const double hook=overlap(cell(lead,a,32),cell(lead,b,32));double same=0;int n=0;for(const Line* l:{&keys,&bass,&guitar}){const auto x=cell(*l,a,steps),y=cell(*l,b,steps);if(x.empty()&&y.empty())continue;same+=overlap(x,y);++n;}
        v[SongReview::development]=.5*std::min(1.,hook/.8)+.5*(n?inside(1-same/n,.08,.55,.2):0.);}
    // CONSONANCE: the lead's long or strong notes do not grind a semitone against the keys that sound under them
    {int strong=0,rubs=0;for(const auto& e:lead){const auto& n=e.second;if(e.first%4!=0&&n.end-n.beat<.5)continue;++strong;auto it=keys.upper_bound(e.first);if(it==keys.begin())continue;--it;
            rubs+=std::any_of(it->second.voices.begin(),it->second.voices.end(),[&](const auto& q){const int d=std::abs(q.first-n.high);return q.second>n.beat+.1&&(d==1||d==13);});}
     if(strong)v[SongReview::consonance]=std::max(0.,1-6.*rubs/strong);}
    // THE TOP LINE of the keys moves like a second melody: neither frozen nor jumping
    {int moves=0,still=0,near=0;const Stroke* last=nullptr;for(const auto& e:keys){if(e.second.voices.size()<2)continue;if(last&&e.second.beat-last->beat<=4){const int d=std::abs(e.second.high-last->high);++moves;still+=d==0;near+=d>0&&d<=4;}last=&e.second;}
     if(moves)v[SongReview::topLine]=.5*inside(double(still)/moves,.15,.6,.3)+.5*std::min(1.,1.6*near/std::max(1,moves-still));}
    // THE POCKET: the bass meets the kick on some strokes and speaks between the others
    {int on=0,all=0;for(int si:{verse,firstDrop,lastDrop}){if(si<0)continue;const auto [a,b]=between(bass,si);for(auto it=a;it!=b;++it){++all;on+=(int)kick.count(it->first);}}if(all)v[SongReview::pocket]=inside(double(on)/all,.12,.65,.3);}
    const auto& w=weightsOf(p.settings.genre).w;double sum=0;for(size_t i=0;i<w.size();++i){r.score+=w[i]*v[i];sum+=w[i];}r.score/=sum;
    return r;
}

std::uint32_t composeSong(Project& p,std::uint32_t seed,const std::vector<SongPrint>& recent,int candidates){
    if(!seed)seed=1;candidates=std::clamp(candidates,1,12);
    struct Candidate{std::uint32_t seed=0;Project song;SongReview review;SongPrint print;};std::vector<Candidate> pool((size_t)candidates);
    for(int i=0;i<candidates;++i)pool[(size_t)i].seed=i?(scramble(seed+(std::uint32_t)i*0x9e3779b9U)|1U):seed;
    const auto write=[&p](Candidate& c){c.song=p;generateNewTake(c.song,Scope::song,0,0,c.seed);c.review=reviewSong(c.song);c.print=songPrint(c.song);};
    // the candidates are independent copies: a few at a time, half the machine at most
    const size_t hands=std::clamp<size_t>(std::thread::hardware_concurrency()/2,1,4);
    for(size_t i=0;i<pool.size();i+=hands){std::vector<std::future<void>> jobs;for(size_t k=i+1;k<std::min(pool.size(),i+hands);++k)jobs.push_back(std::async(std::launch::async,[&write,&c=pool[k]]{write(c);}));write(pool[i]);for(auto& j:jobs)j.get();}
    // the closest of the last songs decides how new a candidate is; the better half is heard, and in it novelty counts as much as craft
    const auto novelty=[&](const Candidate& c){double d=1;for(const auto& old:recent)if(old.valid&&old.genre==c.print.genre)d=std::min(d,songDistance(old,c.print));return d;};
    std::vector<size_t> order(pool.size());for(size_t i=0;i<order.size();++i)order[i]=i;
    std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){const auto& x=pool[a].review;const auto& y=pool[b].review;return x.faults!=y.faults?x.faults<y.faults:x.score>y.score;});
    size_t heard=std::max<size_t>(1,(order.size()+1)/2);const int clean=pool[order[0]].review.faults;while(heard>1&&pool[order[heard-1]].review.faults>clean)--heard;
    size_t best=order[0];double most=-1;for(size_t i=0;i<heard;++i){const auto& c=pool[order[i]];const double value=c.review.score+(recent.empty()?0.:.5*novelty(c));if(value>most+1e-9){most=value;best=order[i];}}
    p=std::move(pool[best].song);return pool[best].seed;
}
}
