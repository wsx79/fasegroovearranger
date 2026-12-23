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
struct Stroke{double beat=0,end=0;int low=127,high=0,loud=0;std::vector<std::pair<int,double>> voices;};   // each voice with the beat it stops at
using Line=std::map<long,Stroke>;   // by absolute 16th, a strum or a roll is one stroke
// what sounds between two beats of a track, as written, a loop clip repeated
Line strokesOf(const Project& p,int ti,double from,double to){
    Line line;if(ti<0||ti>=(int)p.tracks.size())return line;const auto& t=p.tracks[(size_t)ti];if(t.mute)return line;
    for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;
        for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(n.articulationKey||n.velocity<=0||b<from-.09||b>=to-.09)continue;
            auto& s=line[(long)std::floor(b*4+.36)];if(s.voices.empty())s.beat=b;s.voices.push_back({n.pitch,b+n.length});s.low=std::min(s.low,n.pitch);s.high=std::max(s.high,n.pitch);s.end=std::max(s.end,b+n.length);s.loud=std::max(s.loud,n.velocity);}}
    return line;
}
int sectionOf(const Project& p,Section type,bool last=false){int found=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==type){found=i;if(!last)break;}return found;}
bool chordTone(const sgk::Chord& ch,int pitch,bool seventh=true){const int r=((pitch-ch.rootPc)%12+12)%12;return r==0||r==ch.third%12||r==ch.fifth%12||(seventh&&ch.seventh>0&&r==ch.seventh%12);}
double overlap(const std::set<long>& a,const std::set<long>& b){if(a.empty()||b.empty())return 0;int both=0;for(long x:a)both+=(int)b.count(x);return 2.*both/double(a.size()+b.size());}
std::set<long> cell(const Line& line,long from,long steps){std::set<long> out;for(auto it=line.lower_bound(from);it!=line.end()&&it->first<from+steps;++it)out.insert(it->first-from);return out;}
long stepOf(const Project& p,int section){return std::lround(p.sectionStart(section)*4);}
std::pair<Line::const_iterator,Line::const_iterator> within(const Line& l,long from,long to){return {l.lower_bound(from),l.lower_bound(to)};}
double attacksIn(const Line& l,long from,long to){const auto [a,b]=within(l,from,to);return (double)std::distance(a,b);}
// the sections that stand for the song: the first verse, the first drop and the last
std::vector<int> landmarks(const Project& p){std::vector<int> out;for(int si:{sectionOf(p,Section::main),sectionOf(p,Section::drop),sectionOf(p,Section::drop,true)})if(si>=0&&std::find(out.begin(),out.end(),si)==out.end())out.push_back(si);return out;}
// one sounding voice, for what a grid of attacks cannot say
struct Held{double from=0,to=0;int pitch=0,velocity=0;};
std::vector<Held> heldOf(const Project& p,int ti,double from,double to){
    std::vector<Held> out;if(ti<0||ti>=(int)p.tracks.size())return out;const auto& t=p.tracks[(size_t)ti];if(t.mute)return out;
    for(size_t ci=0;ci<t.clips.size();++ci){const double at=p.clipStart(ti,(int)ci),len=p.clipLength(ti,(int)ci);if(at>=to||at+len<=from)continue;
        for(const auto& n:t.clips[ci].notes)if(!n.articulationKey&&n.velocity>0&&at+n.start<to&&at+n.start+n.length>from)out.push_back({at+n.start,at+n.start+n.length,n.pitch,n.velocity});}
    std::sort(out.begin(),out.end(),[](const Held& a,const Held& b){return a.from!=b.from?a.from<b.from:a.pitch<b.pitch;});return out;
}
bool rubs(int a,int b){const int d=std::abs(a-b);return d==1||d==13;}

bool sungBy(const Project& p,int songBar){return p.settings.vocalsPresent&&singerSings(p,songBar);}
// WHAT EACH STYLE LOOKS FOR, one row a style: how much every trait counts, the ranges a trait is good in and which hooks belong. They are
// working values of the arranger, read off the way the parts of each style are played, and the listening protocol (docs) is what corrects them.
struct Taste {
    std::array<double,SongReview::traits> weight;   // tune breath comp bassLine contrast theme development consonance topLine pocket dialogue
    double onKick[2],gate[2],silence[2],tension[2];  // the bass on the kick, its gate; the comp's silence in the verse; expressive rubs over the lead's strong notes
    std::array<double,SongReview::hookForms> form;   // an insistent riff, an open phrase, a sung line
    double loop;                                     // how much of itself the bass and the keys may repeat before it is monotony
};
const Taste& tasteOf(int genre){
    static const std::array<Taste,numGenres> rows{{
        {{1.6, .8,1.2, .8, .9,1.0, .9,1.2,1.0, .8, .7},{.12,.60},{.35,.80},{.25,.65},{.00,.12},{1.00,.95,1.00},.75},   // Piano House
        {{1.4,1.1,1.5, .9, .7,1.0, .8,1.3,1.2, .9, .8},{.15,.60},{.50,.90},{.25,.60},{.00,.18},{ .80,1.0,1.00},.70},   // Soulful
        {{1.0,1.0,1.1,1.2, .5, .7,1.2,1.2, .9,1.3,1.0},{.15,.65},{.55,.95},{.20,.70},{.00,.15},{1.00,1.0, .85},.95},   // Deep House
        {{1.4,1.0,1.0, .8, .9,1.0, .9,1.6,1.4, .6, .7},{.15,.65},{.50,.90},{.15,.50},{.01,.22},{ .80,.95,1.00},.70},   // Gospel
        {{1.0, .7,1.0,1.4, .9, .7, .9, .9, .5,1.5,1.3},{.12,.50},{.30,.70},{.45,.80},{.00,.10},{1.00,.95, .85},.75},   // Jackin' House
        {{1.2, .7,1.2,1.0,1.0, .9, .9,1.0, .9,1.4,1.1},{.10,.50},{.30,.75},{.35,.75},{.00,.10},{1.00,.95, .90},.75},   // Jackin' Piano
        {{1.1, .9,1.0,1.4, .8, .7, .9,1.0, .6,1.5,1.5},{.08,.45},{.30,.75},{.45,.85},{.00,.12},{1.00,1.0, .90},.65},   // Garage & UK
        {{ .9, .8, .7,1.1, .7, .6,1.0,1.0, .4,1.3,1.9},{.08,.50},{.30,.75},{.20,.70},{.00,.12},{1.00,1.0, .80},.95},   // Afro House
        {{1.2, .8,1.4,1.4, .9, .9, .8,1.0, .7,1.1, .9},{.20,.70},{.50,.90},{.25,.65},{.00,.12},{ .95,.95,1.00},.75},   // Funky & Disco
        {{1.7, .8,1.1, .7,1.1,1.0, .9,1.1, .9, .8, .7},{.15,.65},{.35,.80},{.30,.70},{.00,.10},{1.00,.95,1.00},.80},   // '90s Piano House
        {{1.1,1.1,1.2,1.2, .5, .8, .9,1.6,1.3,1.1,1.0},{.15,.60},{.50,.90},{.20,.60},{.01,.25},{ .80,1.0, .95},.65},   // Neo Soul & Broken
        {{1.3,1.2,1.0, .7, .4, .9,1.1,1.4,1.4, .5, .4},{.15,.75},{.55,1.0},{.10,.60},{.00,.20},{ .75,1.0,1.00},.85},   // Chill & Pads
        {{1.3, .7,1.2, .8,1.3, .9, .9,1.0, .5,1.0, .8},{.15,.60},{.30,.75},{.40,.80},{.00,.10},{1.00,.95, .85},.75},   // Dance Stabs
        {{ .8, .4, .4,1.0,1.1, .4,1.2, .7, .2,1.5,1.6},{.00,.50},{.20,.70},{.60,1.0},{.00,.15},{1.00,.80, .60},1.0},   // Techno
        {{1.3, .4, .5,1.3,1.4, .6,1.0, .8, .2,1.4,1.0},{.00,.50},{.25,.75},{.55,1.0},{.00,.12},{1.00,.90, .70},1.0},   // Electro House
        {{ .9, .8, .7,1.1, .7, .6,1.0,1.0, .5,1.3,1.9},{.08,.50},{.30,.80},{.20,.65},{.00,.12},{1.00,.95, .90},.95}}};   // Latin House
    return rows[(size_t)normaliseGenre(genre)];
}
// WHERE THE TUNE IS REALLY PLAYED. The phrase is two bars of the lead, from the first bar of a drop where it has something to say: a late entry
// is a choice, and the bars kept for a singer are not silence of the lead's (they are stepped over, and the phrase goes on after them). Three
// notes that come back are a riff. When the lead says nothing in any drop, a moving top line of the keys or the guitar that returns is the tune.
struct Motif {int track=-1,section=-1,bar=0;long at=-1;std::array<long,2> bars{-1,-1};Line line;std::vector<double> when;double after=0;};   // line: steps 0 to 31, beats from the phrase's own start; when: each stroke in the song; after: the silence behind it
Motif phraseFrom(const Project& p,const Line& line,int track,int si,int b){
    Motif m;const int bars=p.sections[(size_t)si].bars;const long first=stepOf(p,si);const int songBar=(int)std::lround(p.sectionStart(si)/4);const auto sung=[&](int k){return track==leadTrack&&sungBy(p,songBar+k);};
    if(sung(b))return m;int next=b+1;while(next<bars&&next<=b+4&&sung(next))++next;if(next>=bars||next>b+4)next=-1;m.track=track;m.section=si;m.bar=b;m.at=first+b*16L;m.bars={m.at,next<0?-1:first+next*16L};double end=0,stop=0;
    for(int k=0;k<2;++k){const long from=m.bars[(size_t)k];if(from<0)continue;const double move=k*4.-from/4.;stop=from/4.+4;for(auto [x,y]=within(line,from,from+16);x!=y;++x){auto n=x->second;m.when.push_back(n.beat);end=std::max(end,n.end);n.beat+=move;n.end+=move;m.line[x->first-from+k*16]=std::move(n);}}
    if(!m.line.empty()){const auto after=line.lower_bound(std::lround(stop*4));m.after=std::max(stop,after==line.end()?stop:after->second.beat)-end;}return m;
}
// How much of a phrase another one says again: the strokes on the grid, then the way the line moves between those they share. An upside-down
// outline on the same strokes is an answer, not a return. A machine's riff is its rhythm.
double saidAgain(const Motif& m,const Motif& other,bool machine){
    std::vector<std::pair<int,int>> both;for(const auto& n:m.line)if(const auto twin=other.line.find(n.first);twin!=other.line.end())both.push_back({n.second.high,twin->second.high});
    if(m.line.empty()||other.line.empty())return 0;const double rhythm=2.*(double)both.size()/double(m.line.size()+other.line.size());if(machine||both.size()<2)return machine?rhythm:0;
    double shape=0;for(size_t i=1;i<both.size();++i){const int d=both[i].first-both[i-1].first,e=both[i].second-both[i-1].second;shape+=d*e<0?0.:std::max(0.,1-std::abs(d-e)/5.);}shape/=double(both.size()-1);
    return shape<.5?.5*rhythm*shape:rhythm*(.6+.4*shape);
}
// THE TUNE CHANGES HANDS: a phrase of one drop heard again in another. The same outline on the same strokes is the return, full marks; the same strokes
// with another outline are an answer, half of them; a line with a rhythm of its own is a third voice, however busy. Where the hook is a rhythm (a machine,
// a figure on one or two notes) the strokes say it all.
double handedOn(const Line& tune,long from,const Line& other,long to,bool rhythmic){
    std::vector<std::pair<int,int>> both;int own=0,theirs=0;for(auto [x,y]=within(tune,from,from+32);x!=y;++x){++own;if(const auto twin=other.find(x->first-from+to);twin!=other.end())both.push_back({x->second.high,twin->second.high});}
    for(auto [x,y]=within(other,to,to+32);x!=y;++x)++theirs;if(!own||!theirs)return 0;const double strokes=2.*(double)both.size()/double(own+theirs);
    if(rhythmic||both.size()<3)return rhythmic?strokes:.5*strokes;
    double shape=0;for(size_t i=1;i<both.size();++i){const int d=both[i].first-both[i-1].first,e=both[i].second-both[i-1].second;shape+=(d==0)!=(e==0)?.3:d*e<0?0.:std::max(0.,1-std::abs(d-e)/5.);}shape/=double(both.size()-1);
    const double said=std::clamp((shape-.3)/.35,0.,1.);return strokes*(strokes<.6?.35+.65*said:.5+.5*said);
}
// WHO CARRIES THE TUNE. The phrases of the lead, the keys and the guitar are weighed on the same scale: does it come back (after its own length, two
// bars or more, or in a later drop, even in the hands of another player), does it move, and whose part is it. The lead is the one expected to
// sing, but four strokes on one note said once do not take the theme from a riff the band is playing. A riff on one note is a hook where the style
// is made of them. An accompaniment is not a tune: its top must move while the chord holds.
Motif findMotif(const Project& p,const Line& lead,const Line& keys,const Line& guitar){
    const bool machine=isElectronicGenre(p.settings.genre);const double insists=tasteOf(p.settings.genre).form[SongReview::riff];constexpr int reach=16;
    std::vector<int> drops;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop)drops.push_back(si);
    const std::array<std::pair<int,const Line*>,3> players{{{leadTrack,&lead},{0,&keys},{3,&guitar}}};
    // every phrase of the first half of each drop (the whole of it for a lead that waits), written down once
    std::vector<std::array<std::vector<Motif>,3>> said(drops.size());
    for(size_t d=0;d<drops.size();++d)for(size_t k=0;k<players.size();++k){const int bars=p.sections[(size_t)drops[d]].bars,to=k?std::min(bars,reach+8):bars;for(int b=0;b<to;++b)said[d][k].push_back(phraseFrom(p,*players[k].second,players[k].first,drops[d],b));}
    Motif best;double most=0;
    for(size_t d=0;d<drops.size();++d)for(size_t k=0;k<players.size();++k){const bool sings=k==0;const auto& own=said[d][k];
        for(size_t b=0;b<own.size()&&(sings||b<(size_t)reach);++b){const auto& m=own[b];if(m.line.size()<3||(!sings&&m.line.size()>16))continue;
            if(attacksIn(*players[k].second,m.at,m.at+16)<1)continue;
            std::set<int> tops;int moves=0;const Stroke* last=nullptr;const auto h=activeHarmony(p,m.section);size_t i=0;double was=0;
            for(const auto& n:m.line){tops.insert(n.second.high);const double at=m.when[i++];if(last&&last->high!=n.second.high){const auto x=chordAtBeat(h,was+.01),y=chordAtBeat(h,at+.01);moves+=sings||(x.rootPc==y.rootPc&&x.third==y.third);}last=&n.second;was=at;}
            if(!sings&&(tops.size()<3||!moves))continue;
            double back=0;for(size_t o=b+1;o<own.size();++o)if(o>=b+2||(sings&&p.settings.vocalsPresent))back=std::max(back,saidAgain(m,own[o],machine)-(o-b>8?.1:0.));
            if(sings&&back<.95)for(size_t q=1;q<players.size();++q)for(size_t o=b+2;o<said[d][q].size()&&o<(size_t)reach;++o)back=std::max(back,saidAgain(m,said[d][q][o],machine)-.1);   // (the hand that asks again in the same drop)
            for(size_t e=d+1;e<drops.size()&&back<.95;++e)for(size_t q=0;q<players.size();++q)for(size_t o=0;o<said[e][q].size()&&o<(size_t)reach;++o)back=std::max(back,saidAgain(m,said[e][q][o],machine)-.05);
            const bool returns=back>=.75;if(!returns&&(!sings||m.line.size()<4))continue;
            const double moving=tops.size()>=3?1.:tops.size()==2?.6:0.,riff=returns&&insists>=1?.6+.4*(insists>=1&&machine):0.;
            if(!returns&&tops.size()<2)continue;   // one note, said once, by nobody else's leave: a signal, not a hook
            const double claim=back+std::max(moving,riff)+(sings?.45:0.)-.15*(double)d-.01*(double)std::min<size_t>(b,8);
            if(claim>most+1e-9){most=claim;best=m;}}}
    return best;
}
// HOW FAR A BAR SAYS THE SAME THING, beyond the grid: where it strikes, then how it moves, how long it holds and how it ends. A stab on one or
// two notes is its rhythm, and the rhythm is enough.
double likeness(const Line& head,const Line& line,long from,bool stab){
    std::vector<std::pair<const Stroke*,const Stroke*>> both;double other=0;const Stroke* last=nullptr;const Stroke* before=nullptr;
    for(auto [x,y]=within(line,from,from+16);x!=y;++x){++other;before=last;last=&x->second;if(const auto twin=head.find(x->first-from);twin!=head.end())both.push_back({&twin->second,&x->second});}
    if(head.empty()||other<1)return 0;const double rhythm=2.*(double)both.size()/((double)head.size()+other);if(stab||both.size()<2)return stab?rhythm:.5*rhythm;
    double shape=0,length=0;for(size_t i=0;i<both.size();++i){const double a=std::max(.1,both[i].first->end-both[i].first->beat),b=std::max(.1,both[i].second->end-both[i].second->beat);length+=std::min(a,b)/std::max(a,b);
        if(i){const int d=both[i].first->high-both[i-1].first->high,e=both[i].second->high-both[i-1].second->high;shape+=d*e<0?0.:std::max(0.,1-std::abs(d-e)/5.);}}
    const auto end=std::prev(head.end());double close=.5*std::max(0.,1-std::abs(end->second.beat-(last->beat-from/4.)));
    if(before&&head.size()>1){const int d=end->second.high-std::prev(end)->second.high,e=last->high-before->high;close+=(d>0)==(e>0)&&(d<0)==(e<0)?.5:0.;}
    return rhythm*(.5+.5*(.6*shape/((double)both.size()-1)+.15*length/(double)both.size()+.25*close));
}
// HOW A MELODY GOES ON, in a stretch of it: how much its line still moves, from 0 (one note, however often) to 1 (three notes or more, moving)
double alive(const Line& line,long from,long steps){
    std::set<int> tops;int moves=0,n=0;const Stroke* last=nullptr;for(auto [x,y]=within(line,from,from+steps);x!=y;++x){tops.insert(x->second.high);moves+=last&&last->high!=x->second.high;last=&x->second;++n;}
    return n<2?0.:.5*std::min(1.,((double)tops.size()-1)/2.)+.5*std::min(1.,2.*moves/double(n-1));
}
// WHAT TO COMPARE BETWEEN THE FIRST DROP AND THE LAST: the opening, an answer in the middle, the cadence, only where both have the same place.
struct Passage {long a=0,b=0,steps=0;double weight=1;};
std::vector<Passage> passagesOf(const Project& p,int first,int last){
    std::vector<Passage> out;const bool inside2=first==last;long a=stepOf(p,first),b=stepOf(p,last);int x=p.sections[(size_t)first].bars,y=p.sections[(size_t)last].bars;if(inside2){x/=2;y=x;b=a+x*16L;}
    const int common=std::min(x,y),head=std::min(8,common);if(head<1)return out;out.push_back({a,b,head*16L,.5});
    if(common>=24)out.push_back({a+common/16*8*16L,b+common/16*8*16L,8*16L,.25});if(common>=12&&x%4==0&&y%4==0)out.push_back({a+(x-4)*16L,b+(y-4)*16L,4*16L,.25});return out;
}

// WHAT THE SONG SETS OUT TO DO, from its own character: bare, insistent or tense on purpose, and then judged for it.
struct Intent {double spare=0,insistent=0,tense=0;};
Intent intentOf(const Project& p){
    switch(songCharacterIndex(p)){
        case 0:return {0,.5,0};     // driving
        case 1:return {0,1,.6};     // aggressive
        case 2:return {.6,0,0};     // relaxed
        case 3:return {0,.2,.3};    // syncopated
        case 4:return {1,.6,0};     // minimal
        default:return {.2,0,.5};   // elegant
    }
}
}

// ---------------------------------------------------------------- the readings
CompSpace compSpace(const Project& p,int section){
    CompSpace x;if(section<0||section>=(int)p.sections.size()||p.tracks.size()<=(size_t)leadTrack)return x;
    const double from=p.sectionStart(section),to=p.sectionStart(section+1);const int bars=std::max(1,p.sections[(size_t)section].bars);
    const auto keys=strokesOf(p,0,from,to),guitar=strokesOf(p,3,from,to);
    for(int b=0;b<bars;++b){const long w=std::lround((from+b*4.)*4);long last=w-1,gap=0;for(long k=w;k<w+16;++k)if(keys.count(k)||guitar.count(k)){gap=std::max(gap,k-last-1);last=k;x.strokes+=1;}gap=std::max(gap,w+16-last-1);x.attackHoles+=gap>=5;}
    x.attackHoles/=bars;x.strokes/=bars;
    // the parts as they sound: an eighth of a beat at a time, every voice until it stops
    auto comp=heldOf(p,0,from,to);{const auto g=heldOf(p,3,from,to);comp.insert(comp.end(),g.begin(),g.end());}
    const auto melody=heldOf(p,leadTrack,from,to);const size_t slots=(size_t)std::lround((to-from)*8);std::vector<int> tune(slots,0);std::vector<char> sounding(slots,0),covered(slots,0);
    const auto slot=[&](double beat){return (size_t)std::clamp(std::lround((beat-from)*8),0L,(long)slots);};
    for(const auto& n:melody)for(size_t i=slot(n.from);i<slot(n.to);++i)tune[i]=std::max(tune[i],n.pitch);
    // where the lead rests a singer's bars ask for the same room, around the middle of a voice
    if(p.settings.vocalsPresent)for(size_t i=0;i<slots;++i)if(!tune[i]&&singerSings(p,(int)((from+i/8.)/4)))tune[i]=67;
    for(const auto& n:comp)for(size_t i=slot(n.from);i<slot(n.to);++i){sounding[i]=1;if(tune[i]&&std::abs(n.pitch-tune[i])<=4)covered[i]=1;}
    int sung=0,under=0,silent=0;for(size_t i=0;i<slots;++i){silent+=!sounding[i];sung+=tune[i]>0;under+=covered[i];}
    x.silence=slots?double(silent)/double(slots):1;x.covered=sung?double(under)/sung:0;return x;
}

VoiceClashes voiceClashes(const Project& p){
    VoiceClashes x;if(p.tracks.size()<=(size_t)leadTrack)return x;const double end=p.sectionStart((int)p.sections.size());
    const auto lead=heldOf(p,leadTrack,0,end);if(lead.empty())return x;
    std::array<std::vector<Held>,3> band{heldOf(p,0,0,end),heldOf(p,2,0,end),heldOf(p,3,0,end)};std::array<double,3> longest{};
    for(size_t k=0;k<band.size();++k)for(const auto& n:band[k])longest[k]=std::max(longest[k],n.to-n.from);
    // every voice of the band that sounds at a moment, notes struck earlier and still held included
    const auto grinds=[&](int pitch,double at){for(size_t k=0;k<band.size();++k){auto it=std::upper_bound(band[k].begin(),band[k].end(),at,[](double t,const Held& n){return t<n.from;});
            while(it!=band[k].begin()){--it;if(it->from<at-longest[k])break;if(it->to>at+.03&&rubs(it->pitch,pitch))return true;}}return false;};
    for(size_t i=0;i<lead.size();++i){const auto& n=lead[i];const double onGrid=std::abs(n.from-std::round(n.from));if(n.to-n.from<.5&&onGrid>.12)continue;++x.notes;
        double worst=0;bool settled=false,met=false;
        for(size_t k=0;k<band.size();++k){auto it=std::lower_bound(band[k].begin(),band[k].end(),n.from-longest[k],[](const Held& h,double t){return h.from<t;});
            for(;it!=band[k].end()&&it->from<n.to;++it){if(!rubs(it->pitch,n.pitch))continue;const double a=std::max(it->from,n.from),b=std::min(it->to,n.to),together=b-a;if(together<.12)continue;   // a passing brush is not heard as harmony
                // who moves out of it, and is it by step to a place that rests?
                bool resolved=false;
                if(n.to<=it->to+.1){for(size_t j=i+1;j<lead.size()&&lead[j].from<=n.to+.75;++j)if(lead[j].from>=n.from+.1){const int d=std::abs(lead[j].pitch-n.pitch);resolved=d>=1&&d<=2&&!grinds(lead[j].pitch,lead[j].from+.02);break;}}
                if(!resolved&&it->to<=n.to+.1)for(auto next=it+1;next!=band[k].end()&&next->from<=it->to+.75;++next){if(next->from<it->to-.12)continue;const int d=std::abs(next->pitch-it->pitch);if(d>=1&&d<=2&&!rubs(next->pitch,n.pitch)){resolved=true;break;}}
                if(resolved&&together<=2.1){settled=settled||together>=.2;}
                else if(together>=.5){met=true;worst=std::max(worst,together);}}}
        if(met){++x.persistent;x.longest=std::max(x.longest,worst);}else if(settled)++x.expressive;}
    return x;
}

BassTouch bassTouch(const Project& p){
    BassTouch x;if(p.tracks.size()<=(size_t)leadTrack)return x;int even=0;
    for(int si:landmarks(p)){const double from=p.sectionStart(si),to=p.sectionStart(si+1);const auto bass=strokesOf(p,1,from,to),kick=strokesOf(p,4,from,to);
        for(auto it=bass.begin();it!=bass.end();++it){const auto& n=it->second;const auto after=std::next(it);const double next=after==bass.end()?to:after->second.beat;++x.notes;
            x.onKick+=(double)kick.count(it->first);x.gate+=std::clamp((n.end-n.beat)/std::max(.1,std::min(next-n.beat,2.)),0.,1.);if(it->first%2==0){x.lay+=n.beat-it->first*.25;++even;}
            bool through=false,blurred=false;for(auto k=kick.upper_bound(it->first);k!=kick.end()&&k->second.beat<n.end-.05;++k){if(k->second.beat<n.beat+.12)continue;if(n.end-k->second.beat>=.33)through=true;else blurred=true;}
            x.crossing+=through;x.smear+=blurred&&!through;}}
    if(x.notes){x.onKick/=x.notes;x.gate/=x.notes;x.crossing/=x.notes;x.smear/=x.notes;if(even)x.lay/=even;}return x;
}

DrumTalk drumTalk(const Project& p){
    DrumTalk x;if(p.tracks.size()<=(size_t)leadTrack)return x;
    constexpr int loud=84;int syncopes=0,covered=0,replies=0,strokes=0,phrases=0;double phrased=0,spread=0,linked=0,imitated=0;int spreads=0,pairs=0,echoes=0,shared=0;std::set<long> lastReply;
    for(int si:landmarks(p)){const double from=p.sectionStart(si),to=p.sectionStart(si+1);const long first=stepOf(p,si);const int bars=p.sections[(size_t)si].bars;
        std::map<int,Line> lane;for(int ti=4;ti<16;++ti)lane[ti]=strokesOf(p,ti,from,to);const auto bass=strokesOf(p,1,from,to);const auto& kick=lane[4];
        const auto backbeat=[&](int ti,long k){const long s=((k-first)%16+16)%16;return (ti==5||ti==6)&&(s==4||s==12);};
        for(const auto& n:bass){if(n.first%4==0||kick.count(n.first))continue;++syncopes;bool hidden=false;for(int ti:{5,6,7,13,14,15}){const auto it=lane[ti].find(n.first);hidden|=it!=lane[ti].end()&&it->second.loud>=loud&&!backbeat(ti,n.first);}covered+=hidden;}
        // the two percussions that say most answer one another when they do not strike together
        std::vector<std::pair<int,std::set<long>>> talkers;for(int ti:{5,6,7,12,13,14,15}){std::set<long> said;for(const auto& n:lane[ti])if(!backbeat(ti,n.first)&&n.second.loud>=50)said.insert(n.first);if((int)said.size()>=bars)talkers.push_back({ti,said});}
        std::stable_sort(talkers.begin(),talkers.end(),[](const auto& a,const auto& b){return a.second.size()>b.second.size();});
        if(talkers.size()>1){const auto& ask=talkers[0].second;const auto& reply=talkers[1].second;std::array<int,17> far{};int apart=0;
            for(long k:reply){++strokes;if(ask.count(k)){const auto& a=lane[talkers[0].first][k];const auto& b=lane[talkers[1].first][k];shared+=a.loud>=95&&b.loud>=95;continue;}++replies;const auto before=ask.lower_bound(k);if(before==ask.begin())continue;const long d=k-*std::prev(before);if(d<=16){++far[(size_t)d];++apart;}}
            // the distance from a question to its answer: a pair that talks keeps one or two of them
            if(apart>=4){auto most=far;std::sort(most.rbegin(),most.rend());linked+=double(most[0]+most[1])/apart;++pairs;}
            double echo=0;for(long d=1;d<=8;++d){std::set<long> later;for(long k:ask)later.insert(k+d);echo=std::max(echo,overlap(later,reply));}imitated+=echo;++echoes;
            if(p.sections[(size_t)si].type==Section::drop){std::set<long> said;for(long k:reply)if(k-first<128)said.insert(k-first);if(lastReply.empty())lastReply=said;else x.evolution=1-overlap(lastReply,said);}}
        // the phrase of the style, two bars that come back and a bar that closes; Techno turns over eight bars. A close that repeats is not
        // monotony when the next phrase moves: it was preparing it.
        const auto bar=[&](int b){std::set<long> out;for(int ti=5;ti<16;++ti)for(const auto& n:cell(lane[ti],first+b*16L,16))out.insert(n+ti*100L);return out;};
        const int span=p.settings.genre==(int)Genre::techno&&bars>=16?8:4;const auto closes=[&](int b){return inside(1-overlap(bar(b+span/2-1),bar(b+span-1)),.03,.45,.12);};
        for(int b=0;b+span<=bars;b+=span){if(bar(b).empty()||bar(b+span-1).empty())continue;const bool more=b+2*span<=bars;double back=0;int n=0;if(span==4){back=overlap(bar(b),bar(b+2));n=1;}else for(int k=0;k<span-1;++k){back+=overlap(bar(b+k),more?bar(b+span+k):bar(b-span+k));++n;}
            ++phrases;phrased+=.6*inside(back/n,.8,1,.4)+.4*std::max(closes(b),more?closes(b+span):0.);}
        for(int ti:{8,11}){double sum=0,square=0;int n=0;for(const auto& s:lane[ti]){sum+=s.second.loud;square+=double(s.second.loud)*s.second.loud;++n;}if(n>=8){const double mean=sum/n;spread+=std::sqrt(std::max(0.,square/n-mean*mean))/mean;++spreads;}}}
    x.smothered=syncopes?double(covered)/syncopes:0;x.answered=strokes?double(replies)/strokes:-1;x.linked=pairs?linked/pairs:-1;x.imitation=echoes?imitated/echoes:0;x.accents=strokes?double(shared)/strokes:0;x.phrased=phrases?phrased/phrases:.5;x.dynamics=spreads?spread/spreads:0;return x;
}

DropLift dropLift(const Project& p){
    DropLift x;if(p.tracks.size()<=(size_t)leadTrack)return x;const int drop=sectionOf(p,Section::drop),verse=sectionOf(p,Section::main);if(drop<0||verse<0)return x;x.present=true;
    const double end=p.sectionStart((int)p.sections.size());const std::array<Line,4> band{strokesOf(p,0,0,end),strokesOf(p,1,0,end),strokesOf(p,3,0,end),strokesOf(p,leadTrack,0,end)};
    const auto density=[&](Section type){double n=0,bars=0;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==type){for(const auto& l:band)n+=attacksIn(l,stepOf(p,si),stepOf(p,si+1));bars+=p.sections[(size_t)si].bars;}return bars>0?n/bars:0.;};
    {const double v=density(Section::main);x.attacks=v>0?density(Section::drop)/v:1.;}
    const double at=p.sectionStart(drop);const long down=stepOf(p,drop);
    if(drop>0){const auto kick=strokesOf(p,4,std::max(0.,at-16),at+16);const double before=attacksIn(kick,down-16,down)/16.,after=attacksIn(kick,down,down+64)/64.;x.kick=after>0?std::clamp(1-before/after*.9,0.,1.):0;   // the kick that comes back
        double rings=0;for(int ti=0;ti<(int)p.tracks.size();++ti)if(ti!=16)for(const auto& n:heldOf(p,ti,std::max(0.,at-8),at))if(n.from<at-.05)rings=std::max(rings,std::min(at,n.to));x.pause=std::clamp((at-std::max(rings,at-8))/1.,0.,1.);
        const auto last=chordAtBeat(activeHarmony(p,drop-1),at-.1),first=chordAtBeat(activeHarmony(p,drop),at+.01);const int motion=((first.rootPc-last.rootPc)%12+12)%12;
        x.resolution=motion==0?.15:motion==5||motion==1||motion==11?1.:motion==7||motion==2||motion==10?.8:.6;
        const auto step=attacksIn(band[1],down,down+64)/4.,held=attacksIn(band[1],down-32,down)/2.;int low=127,was=127;for(auto [a,b]=within(band[1],down,down+64);a!=b;++a)low=std::min(low,a->second.low);for(auto [a,b]=within(band[1],down-32,down);a!=b;++a)was=std::min(was,a->second.low);
        x.bass=std::clamp((held<.5?.8:std::abs(step-held)/6.)+(low<was?.3:0.),0.,1.);}
    const auto top=[&](int si){std::vector<int> tops;for(auto [a,b]=within(band[3],stepOf(p,si),stepOf(p,si+1));a!=b;++a)tops.push_back(a->second.high);for(auto [a,b]=within(band[0],stepOf(p,si),stepOf(p,si+1));tops.size()<4&&a!=b;++a)tops.push_back(a->second.high);if(tops.empty())return 0;std::nth_element(tops.begin(),tops.begin()+(long)(tops.size()*3/4),tops.end());return tops[tops.size()*3/4];};
    const int up=top(drop)-top(verse);x.reach=std::clamp(up/5.,0.,1.);return x;
}

// ---------------------------------------------------------------- the print
SongPrint songPrint(const Project& p,const SongReview* known){
    SongPrint x;SongReview own;if(!known){own=reviewSong(p);known=&own;}const int firstDrop=sectionOf(p,Section::drop),drop=firstDrop>=0?firstDrop:sectionOf(p,Section::main);if(drop<0||p.tracks.size()<=(size_t)leadTrack)return x;
    x.valid=true;x.genre=p.settings.genre;x.character=songCharacterIndex(p);const double from=p.sectionStart(drop),to=from+std::min(8,p.sections[(size_t)drop].bars)*4.;const int bars=std::max(1,(int)std::lround((to-from)/4));
    const auto cellOf=[&](int ti){std::array<float,16> c{};for(const auto& e:strokesOf(p,ti,from,to))c[(size_t)(((e.first%16)+16)%16)]+=1.f/(float)bars;for(auto& v:c)v=std::min(1.f,v);return c;};
    x.keys=cellOf(0);x.bass=cellOf(1);x.guitar=cellOf(3);
    // the hook where it is played: eight bars from its entry
    const int tune=known->hookTrack>=0?known->hookTrack:leadTrack;const double sings=known->hookTrack>=0?known->hookStep/4.:from;const auto said=strokesOf(p,tune,sings,sings+(to-from));for(const auto& e:said)x.hook[(size_t)(((e.first%16)+16)%16)]=std::min(1.f,x.hook[(size_t)(((e.first%16)+16)%16)]+1.f/(float)bars);
    // the drums that make a groove its own: everything but the four on the floor and the hats' clock
    for(int ti:{5,6,7,10,11,13,14,15}){const auto c=cellOf(ti);for(size_t i=0;i<c.size();++i)x.drums[i]+=c[i]/4.f;}
    {int last=-1;size_t i=0;for(const auto& e:said){if(last>=0&&i<x.contour.size())x.contour[i++]=(float)std::clamp((e.second.high-last)/7.,-1.,1.);last=e.second.high;}}
    {const auto t=bassTouch(p);x.touch={(float)t.onKick,(float)t.gate,(float)std::min(1.,t.crossing*2),(float)std::clamp(t.lay*8,0.,1.)};}
    // the path the harmony walks, counted from the song's own key: two songs a tone apart are the same journey
    x.harmony.fill(-1);{size_t row=0;for(int si:{sectionOf(p,Section::main),sectionOf(p,Section::breakdown),firstDrop,sectionOf(p,Section::drop,true)}){if(si>=0){const auto h=activeHarmony(p,si);for(size_t k=0;k<4;++k){const double b=k*std::max(1,h.chordSteps)/4.;if(b>=p.sections[(size_t)si].bars*4.)break;
                    const auto ch=chordAtBeat(h,p.sectionStart(si)+b+.01);x.harmony[row*4+k]=((ch.rootPc-p.settings.key)%12+12)%12+(ch.third==4?12:0);}}++row;}}
    {const auto h=activeHarmony(p,drop);int changes=0;auto last=chordAtBeat(h,from+.01);for(double b=from+1;b<to;b+=1){const auto ch=chordAtBeat(h,b+.01);changes+=ch.rootPc!=last.rootPc||ch.third!=last.third;last=ch;}x.harmonicRhythm=std::min(1.f,(float)changes/(float)bars);}
    int all=0,drops=0;for(const auto& s:p.sections){all+=s.bars;if(s.type==Section::drop)drops+=s.bars;}x.bars=all;x.dropShare=all?(float)drops/(float)all:0.f;
    const double end=p.sectionStart((int)p.sections.size());const auto part=[](size_t i){constexpr int ids[]{0,1,2,3,leadTrack,4,5,11};return ids[i];};std::array<Line,8> band;for(size_t i=0;i<band.size();++i)band[i]=strokesOf(p,part(i),0,end);
    for(size_t i=0;i<band.size();++i)x.entries[i]=band[i].empty()?1.f:std::min(1.f,(float)band[i].begin()->first/(float)std::max(1.,end*4)*3.f);   // the first third of the song is where entries tell
    // the break: who is left, and how busy
    if(const int rest=sectionOf(p,Section::breakdown);rest>=0)for(size_t i=0;i<x.pause.size();++i)x.pause[i]=(float)std::min(1.,attacksIn(band[i],stepOf(p,rest),stepOf(p,rest+1))/p.sections[(size_t)rest].bars/8.);
    // what the last drop makes of the first
    if(const int last=sectionOf(p,Section::drop,true);firstDrop>=0&&last>firstDrop){const auto where=passagesOf(p,firstDrop,last);for(size_t i=0;i<x.growth.size();++i){double late=0,all=0;for(size_t k=0;k<where.size();++k){const auto a=cell(band[i],where[k].a,where[k].steps),b=cell(band[i],where[k].b,where[k].steps);const double moved=a.empty()&&b.empty()?0.:1-overlap(a,b);if(!k)x.growth[i]=(float)moved;else{late+=moved;all+=1;}}x.late[i]=all>0?(float)(late/all):x.growth[i];}}
    // who carries the first verse: the part with the most to say above the bass
    {const int verse=sectionOf(p,Section::main);double most=0;if(verse>=0)for(int ti:{0,2,3,leadTrack}){const double v0=p.sectionStart(verse);const auto line=strokesOf(p,ti,v0,v0+std::min(8,p.sections[(size_t)verse].bars)*4.);if((double)line.size()>most){most=(double)line.size();x.leader=ti;}}}
    x.hookForm=known->hookForm;
    return x;
}
double songDistance(const SongPrint& a,const SongPrint& b){
    if(!a.valid||!b.valid)return 1;
    const auto apart=[](const auto& x,const auto& y){double d=0,all=0;for(size_t i=0;i<x.size();++i){d+=std::abs(x[i]-y[i]);all+=std::max(std::abs(x[i]),std::abs(y[i]));}return all>0?std::min(1.,d/all):0.;};
    const auto spread=[](const auto& x,const auto& y,double scale){double d=0;for(size_t i=0;i<x.size();++i)d+=std::min(1.,std::abs(x[i]-y[i])*scale);return d/(double)x.size();};
    double path=0;{int same=0,n=0;for(size_t i=0;i<a.harmony.size();++i)if(a.harmony[i]>=0||b.harmony[i]>=0){++n;same+=a.harmony[i]==b.harmony[i];}if(n)path=1-double(same)/n;}
    // the first eight bars of the drop: the cells, the tune and the touch
    double d=.12*apart(a.keys,b.keys)+.10*apart(a.hook,b.hook)+.13*apart(a.contour,b.contour)+.08*apart(a.bass,b.bass)+.05*apart(a.guitar,b.guitar)+.09*apart(a.drums,b.drums)+.05*spread(a.touch,b.touch,2);
    // the rest of the song: the harmony's path, who comes in when, the break, what becomes of the last drop
    d+=.12*path+.02*std::min(1.,std::abs(a.harmonicRhythm-b.harmonicRhythm)*2.)+.06*spread(a.entries,b.entries,2)+.05*apart(a.pause,b.pause)+.03*spread(a.growth,b.growth,2)+.02*spread(a.late,b.late,2);
    d+=.02*std::min(1.,std::max(std::abs(a.dropShare-b.dropShare)*4.,std::abs(a.bars-b.bars)/48.))+.02*(a.leader!=b.leader)+.02*(a.character!=b.character)+.02*(a.hookForm!=b.hookForm);
    return d;
}

// ---------------------------------------------------------------- the review
namespace {
// THE TUNE, in the form it chose. An insistent riff lives on few notes that come back; an open phrase stops on a note that asks for the
// next one and answers itself differently; a sung line has a range one can hold in mind, one summit, leaps that turn back, an end at home.
std::array<double,SongReview::hookForms> hookOf(const Project& p,const Motif& tune){
    std::array<double,SongReview::hookForms> out{};std::vector<std::pair<long,int>> h;for(const auto& n:tune.line)h.push_back({n.first,n.second.high});if(h.size()<3)return out;
    int low=127,high=0,echoed=0,literal=0,first=0,turned=0,leaps=0,steps=0,tops=0;std::set<int> pitches;for(const auto& n:h){low=std::min(low,n.second);high=std::max(high,n.second);pitches.insert(n.second);}
    for(size_t i=0;i<h.size();++i){tops+=h[i].second==high;if(h[i].first<16){++first;const auto twin=std::find_if(h.begin(),h.end(),[&](const auto& o){return o.first==h[i].first+16;});echoed+=twin!=h.end();literal+=twin!=h.end()&&twin->second==h[i].second;}
        if(i+1<h.size()){const int d=h[i+1].second-h[i].second;steps+=d!=0&&std::abs(d)<=2;if(std::abs(d)>=5){++leaps;if(i+2<h.size()){const int e=h[i+2].second-h[i+1].second;turned+=e*d<=0;}}}}
    const double moves=(double)h.size()-1,echo=double(echoed)/std::max(1,first),range=high-low;const auto ch=chordAtBeat(activeHarmony(p,tune.section),tune.when.back()+.01);const int last=((h.back().second-ch.rootPc)%12+12)%12;
    const double rest=tune.after;
    out[SongReview::sung]=.26*std::min(1.,1.4*echo)+.18*inside(range,5,14,6)+.14*(tops<=2?1.:tops==3?.6:.2)+.14*(leaps?double(turned)/leaps:.7)+.14*inside(steps/moves,.25,.8,.35)+.14*(chordTone(ch,h.back().second)?1.:0.);
    out[SongReview::riff]=.38*std::min(1.,echo/.75)+.27*(pitches.size()<=4?1.:pitches.size()==5?.7:pitches.size()==6?.35:0.)+.20*inside(range,1,8,5)+.15*inside(moves/2,2.5,9,3);
    out[SongReview::open]=.28*(rest>=1?1.:rest>=.5?.65:.15)+.24*(last==0?.25:last==2||last==5||last==9||last==10||last==11?1.:.8)+.26*inside(double(literal)/std::max(1,first),.15,.75,.3)+.22*inside(range,4,14,5);
    return out;
}
}

SongReview reviewSong(const Project& p){
    SongReview r;if(p.tracks.size()<=(size_t)leadTrack)return r;auto& v=r.value;v.fill(.5);
    const auto& taste=tasteOf(p.settings.genre);const auto intent=intentOf(p);const int firstDrop=sectionOf(p,Section::drop),lastDrop=sectionOf(p,Section::drop,true);const bool machine=isElectronicGenre(p.settings.genre);
    const double end=p.sectionStart((int)p.sections.size());
    std::array<Line,4> band{strokesOf(p,0,0,end),strokesOf(p,1,0,end),strokesOf(p,3,0,end),strokesOf(p,leadTrack,0,end)};const auto& keys=band[0];const auto& bass=band[1];const auto& guitar=band[2];const auto& lead=band[3];
    const auto played=[&](int ti){return !p.tracks[(size_t)ti].mute;};
    // what the project itself imposes is not the candidate's fault: a locked part comes back the same in every version
    const auto kept=[&](int ti){const auto& t=p.tracks[(size_t)ti];if(t.locked)return true;bool any=false;for(size_t ci=0;ci<t.clips.size();++ci){const int si=p.sectionAtBeat(p.clipStart(ti,(int)ci)+.01);if(si>=0&&p.sections[(size_t)si].type==Section::drop){any=true;if(!t.clips[ci].locked)return false;}}return any;};
    const auto broken=[&](SongReview::Fault f,bool project){r.fault[f]=1;r.cause[f]=project?SongReview::imposed:SongReview::written;};
    const auto motif=firstDrop>=0?findMotif(p,lead,keys,guitar):Motif{};
    if(firstDrop>=0){const int bar=(int)std::lround(p.sectionStart(firstDrop)/4);for(int b=0;b<p.sections[(size_t)firstDrop].bars&&r.leadRoom<0;++b)if(!sungBy(p,bar+b))r.leadRoom=b;r.leadNotes=(int)attacksIn(lead,stepOf(p,firstDrop),stepOf(p,firstDrop+1));}
    if(motif.track>=0){r.hookTrack=motif.track;r.hookSection=motif.section;r.hookBar=motif.bar;r.hookStep=motif.at;}
    if(firstDrop>=0&&(played(leadTrack)||motif.track>=0)){const auto forms=hookOf(p,motif);double best=0;for(size_t f=0;f<forms.size();++f){const double fit=std::min(1.,taste.form[f]+(f==SongReview::riff?.2*intent.insistent:f==SongReview::open?.1*intent.tense:0.));if(forms[f]*fit>best){best=forms[f]*fit;r.hookForm=(int)f;}}
        v[SongReview::tune]=best;if(motif.track<0)broken(SongReview::noHook,kept(leadTrack));}
    // THE BREATH: in the drops the lead leaves a real silence in every four bars; an insistent song may hold on for eight
    {const int span=intent.insistent>=.5?8:4;int windows=0,rests=0;double still=0,whole=0;for(int si=0;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::drop)continue;const int bar=(int)std::lround(p.sectionStart(si)/4);const auto held=heldOf(p,leadTrack,p.sectionStart(si),p.sectionStart(si+1));
            for(int b=0;b<p.sections[(size_t)si].bars;++b){if(sungBy(p,bar+b))continue;const double w=(bar+b)*4.;double heard=0;for(const auto& n:held)heard+=std::max(0.,std::min(n.to,w+4)-std::max(n.from,w));whole+=4;still+=std::max(0.,4-heard);}   // (a singer's bars are not the lead's silence)
            for(int b=0;b+span<=p.sections[(size_t)si].bars;b+=span){const double w=p.sectionStart(si)+b*4.;double heard=w,gap=0;
                for(auto it=lead.lower_bound(std::lround(w*4));it!=lead.end()&&it->first<std::lround(w*4)+16L*span;++it){gap=std::max(gap,it->second.beat-heard);heard=std::max(heard,it->second.end);}gap=std::max(gap,w+4*span-heard);++windows;rests+=gap>=1.;}}
     v[SongReview::breath]=windows?.6*rests/windows+.4*inside(whole>0?still/whole:1.,.30+.1*intent.spare,.75+.2*intent.spare,.25):.5;}
    // THE COMP: holes between its attacks, silence that is really silent, and the melody's register left to the melody
    {CompSpace sum;double bars=0;for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const auto x=compSpace(p,si);const double b=p.sections[(size_t)si].bars*(type==Section::main?1.:.5);sum.attackHoles+=b*x.attackHoles;sum.silence+=b*x.silence;sum.covered+=b*x.covered;sum.strokes+=b*x.strokes;bars+=b;}
     if(bars>0)v[SongReview::comp]=.22*inside(sum.attackHoles/bars,.35-.1*intent.insistent,.95+.05*intent.spare,.35)+.18*inside(sum.strokes/bars,2.5-1.5*intent.spare-(machine?2.:0.),p.settings.genre==(int)Genre::discoHouse?14.:8.,4)+.30*inside(sum.silence/bars,taste.silence[0],std::min(1.,taste.silence[1]+.15*intent.spare),.3)+.30*inside(sum.covered/bars,0,.30,.45);}
    // THE BASS has its own line: it does not merely double the keys, it moves away from the root, its bars come back but not all alike
    {int all=0,doubled=0,rooted=0;std::map<std::set<long>,int> shapes;int bars=0,dropNotes=0;for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const auto h=activeHarmony(p,si);const auto [a,b]=within(bass,stepOf(p,si),stepOf(p,si+1));
            for(auto it=a;it!=b;++it){++all;dropNotes+=type==Section::drop;doubled+=(int)keys.count(it->first);rooted+=((it->second.low-chordAtBeat(h,it->second.beat+.02).rootPc)%12+12)%12==0;}
            for(int k=0;k<p.sections[(size_t)si].bars;++k){const auto c=cell(bass,stepOf(p,si)+k*16L,16);if(!c.empty()){++shapes[c];++bars;}}}
     if(all&&bars){int common=0;for(const auto& e:shapes)common=std::max(common,e.second);const double loop=std::min(1.,taste.loop+.2*intent.insistent);
        v[SongReview::bassLine]=.4*inside(double(doubled)/all,.12,.6,.35)+.3*inside(double(rooted)/all,machine?.4:.35-.1*intent.tense,machine||intent.spare>=1?1.:.85,.3)+.3*inside(double(common)/bars,.12,loop,.3);}
     else v[SongReview::bassLine]=0;
     if(played(1)&&firstDrop>=0&&!dropNotes)broken(SongReview::noBass,kept(1));}
    // THE CONTRAST: the drop arrives, by whatever means the song chose, and the break says less than it
    if(const auto lift=dropLift(p);lift.present){const double notes=std::clamp((lift.attacks-.97)/.14,0.,1.);
        const double sum=1.2*(intent.spare>=1?std::max(notes,.6):notes)+1.2*lift.kick+.8*lift.pause+.8*lift.reach+.8*lift.bass+.8*lift.resolution;
        double n=0,b=0,dn=0,db=0;for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::breakdown&&type!=Section::drop)continue;double x=0;for(const auto& l:band)x+=attacksIn(l,stepOf(p,si),stepOf(p,si+1));(type==Section::drop?dn:n)+=x;(type==Section::drop?db:b)+=p.sections[(size_t)si].bars;}
        v[SongReview::contrast]=.7*std::min(1.,sum/4.8)+.15*inside(lift.attacks,.85,1.7,.25)+.15*(b>0&&dn>0?inside(n/b/(dn/db),.15,.78,.3):.5);}
    // THE THEME goes round the band: the hook's rhythm is met in the keys or the guitar outside the drops
    // (and with it, for a tune that moves, its outline, its lengths and its ending)
    if(motif.track>=0){Line head;for(const auto& n:motif.line)if(n.first<16)head.insert(n);if(head.size()<2){head.clear();for(auto n:motif.line)if(n.first>=16){n.second.beat-=4;n.second.end-=4;head[n.first-16]=n.second;}}
        std::set<int> pitches;for(const auto& n:head)pitches.insert(n.second.high);const bool stab=machine||pitches.size()<=2;double sum=0,beaten=0;int n=0;
        if(head.size()>=2)for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type==Section::drop||type==Section::buildup)continue;double best=0,beat=0;
                for(int b=0;b<std::min(16,p.sections[(size_t)si].bars);++b)for(const Line* l:{&keys,&guitar,&lead}){best=std::max(best,likeness(head,*l,stepOf(p,si)+b*16L,stab));beat=std::max(beat,likeness(head,*l,stepOf(p,si)+b*16L,true));}sum+=best;beaten+=beat;++n;}
        // the two scales meet where the songs of each kind are: a riff on two notes has no advantage over a tune
        if(n){v[SongReview::theme]=stab?inside(sum/n,.90,1,.57):inside(sum/n,.72,1,.55);r.themeBeat=inside(beaten/n,.75,1,.45);}}
    // THE DEVELOPMENT: the last drop keeps the hook and changes what surrounds it, in the notes or in the chords under them
    // (a song with one drop develops inside it: its second half against its first)
    const bool within2=firstDrop>=0&&lastDrop==firstDrop&&p.sections[(size_t)firstDrop].bars>=16;
    // Not only as it opens: a change may wait for the middle of the drop or for its cadence, and the tune itself is heard to its last note.
    if(firstDrop>=0&&(lastDrop>firstDrop||within2)){const auto where=passagesOf(p,firstDrop,lastDrop);const long turn=motif.track>=0&&motif.section==firstDrop&&motif.bar<8?motif.bar*16L:0;const auto lineOf=[&](int ti)->const Line&{return ti==0?keys:ti==3?guitar:lead;};
        // the tune is followed where it goes: another player may bring it back
        int teller=motif.track>=0?motif.track:leadTrack;const Line& tune=lineOf(teller);std::set<int> tops;for(auto [x,y]=within(tune,where[0].a+turn,where[0].a+turn+32);x!=y;++x)tops.insert(x->second.high);const bool rhythmic=machine||tops.size()<=2;double hook=0;
        for(int ti:{teller,leadTrack,0,3}){const double x=handedOn(tune,where[0].a+turn,lineOf(ti),where[0].b+turn,rhythmic);if(x>hook+(ti==motif.track?0.:.2)){hook=x;teller=ti;}}
        const Line& told=lineOf(teller);const auto h1=activeHarmony(p,firstDrop),h2=activeHarmony(p,lastDrop);double change=0,all=0;
        Line kit;for(int ti:{5,6,7,8,9,10,11,12,13,14,15})for(const auto& n:strokesOf(p,ti,p.sectionStart(firstDrop),p.sectionStart(lastDrop+1)))kit.insert(n);   // the drums count too: a loop may stay as it is while they renew it
        for(const auto& w:where){double same=0;int n=0,moved=0,beats=0;for(const Line* l:{&keys,&bass,&guitar,const_cast<const Line*>(&kit)}){const auto x=cell(*l,w.a,w.steps),y=cell(*l,w.b,w.steps);if(x.empty()&&y.empty())continue;same+=overlap(x,y);++n;}
            for(double t=0;t<w.steps/4.;t+=1){++beats;const auto x=chordAtBeat(h1,w.a/4.+t+.01),y=chordAtBeat(h2,w.b/4.+t+.01);moved+=x.rootPc!=y.rootPc||x.third!=y.third;}
            change+=w.weight*((n?1-same/n:0)+.5*(beats?double(moved)/beats:0));all+=w.weight;}
        // HOW IT GOES ON AND HOW IT ENDS: past the opening the line of the last drop is still a line, half by half of what is left, and its last note
        // rests on the chord or closes as the first drop did. Said again as it was is no fault; gone flat is.
        double ending=1;if(motif.track>=0){std::set<int> notes;for(const auto& n:motif.line)notes.insert(n.second.high);const long from=stepOf(p,lastDrop)+(within2?p.sections[(size_t)firstDrop].bars*8L:0),to=stepOf(p,lastDrop+1),middle=from+32+(to-from-32)/2,first=stepOf(p,firstDrop),size=within2?from-first:stepOf(p,firstDrop+1)-first;
            const double model=alive(tune,first+32,size-32);double goes=0;int parts=0;
            for(const auto& [a,b]:{std::pair<long,long>{from+32,middle},{middle,to}}){if(b-a<32)continue;++parts;goes+=notes.size()<=2||model<=0?1.:std::min(1.,alive(told,a,b-a)/(.75*model));}
            double close=1;if(const auto end=told.lower_bound(to);end!=told.begin()){const auto last=std::prev(end);if(last->first>=from)close=notes.size()<=2||chordTone(chordAtBeat(h2,last->second.beat+.01),last->second.high)||[&]{const auto e=tune.lower_bound(first+size);return e!=tune.begin()&&std::prev(e)->second.high%12==last->second.high%12;}()?1.:.5;}
            ending=.8*(parts?goes/parts:1.)+.2*close;}
        v[SongReview::development]=.4*std::min(1.,hook/.8)+.25*ending+.35*inside(change/all,.08-.05*intent.insistent,.6,.25);}
    // CONSONANCE: a tension that resolves is a colour, one that stays is a wrong note
    {const auto x=voiceClashes(p);if(x.notes){const double stuck=double(x.persistent)/x.notes,lean=double(x.expressive)/x.notes;v[SongReview::consonance]=.8*std::max(0.,1-6.*stuck)+.2*inside(lean,taste.tension[0],taste.tension[1]+.06*intent.tense,.08);if(x.longest>=2&&x.persistent>=6&&stuck>.12)broken(SongReview::collision,kept(leadTrack)&&kept(0)&&kept(2)&&kept(3));}}
    // THE TOP LINE of the keys moves like a second melody: neither frozen nor jumping
    {int moves=0,still=0,near=0;const Stroke* last=nullptr;for(const auto& e:keys){if(e.second.voices.size()<2)continue;if(last&&e.second.beat-last->beat<=4){const int d=std::abs(e.second.high-last->high);++moves;still+=d==0;near+=d>0&&d<=4;}last=&e.second;}
     if(moves)v[SongReview::topLine]=.5*inside(double(still)/moves,.15,std::min(1.,taste.loop-.1+.2*intent.insistent),.3)+.5*std::min(1.,1.6*near/std::max(1,moves-still));}
    // THE POCKET: the bass meets the kick on some strokes and speaks between the others, with the touch of the style, and leaves the kick its return
    {const auto x=bassTouch(p);if(x.notes)v[SongReview::pocket]=.40*inside(x.onKick,taste.onKick[0],taste.onKick[1],.3)+.35*inside(x.gate,taste.gate[0],taste.gate[1]+.1*intent.spare,.3)+.25*std::max(0.,1-6.*x.smear);}
    // THE DIALOGUE: the percussions leave the bass its syncopations, answer one another and turn at the end of the phrase
    {const auto x=drumTalk(p);double sum=.40*std::max(0.,1-1.6*x.smothered)+.25*x.phrased+.15*inside(x.dynamics,.06,.40,.06),all=.80;if(x.answered>=0){sum+=.10*inside(x.answered,.55,1,.4);all+=.10;}if(x.linked>=0){sum+=.10*inside(std::max(x.linked,x.imitation),.55,1,.4);all+=.10;}v[SongReview::dialogue]=sum/all;}
    // a bar of a verse or a drop where nobody plays, the written stops before a drop apart
    {std::vector<char> heard((size_t)std::ceil(end/4)+1,0);for(int ti=0;ti<(int)p.tracks.size();++ti)if(ti!=16&&!p.tracks[(size_t)ti].mute)for(const auto& n:heldOf(p,ti,0,end))for(int b=std::max(0,(int)(n.from/4));b<=(int)((n.to-.02)/4)&&b<(int)heard.size();++b)heard[(size_t)b]=1;
     for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const int first=(int)std::lround(p.sectionStart(si)/4);for(int b=0;b<p.sections[(size_t)si].bars-2;++b)if(!heard[(size_t)(first+b)]){bool all=true;for(int ti=0;ti<trackCount;++ti)all=all&&(p.tracks[(size_t)ti].mute||kept(ti));broken(SongReview::emptyBar,all);}}}
    for(int c:r.cause)r.faults+=c==SongReview::written;
    double sum=0;for(size_t i=0;i<v.size();++i){r.score+=taste.weight[i]*v[i];sum+=taste.weight[i];}
    r.score/=sum;
    return r;
}

namespace {
template<class F> void eachRack(Project& p,F&& f){for(auto& t:p.tracks)f(t);f(p.masterEffects);for(auto& t:p.returnEffects)f(t);}
}
Project songDraft(Project& p){
    std::vector<std::string> aside;eachRack(p,[&](Track& t){aside.push_back(std::move(t.instrumentState));t.instrumentState.clear();for(auto& fx:t.effects){aside.push_back(std::move(fx.state));fx.state.clear();}});
    Project draft=p;size_t i=0;eachRack(p,[&](Track& t){t.instrumentState=std::move(aside[i++]);for(auto& fx:t.effects)fx.state=std::move(aside[i++]);});return draft;
}
void adoptPluginStates(Project& song,Project& from){
    const auto dress=[](Track& to,Track& own){to.instrumentState=std::move(own.instrumentState);own.instrumentState.clear();for(auto& fx:to.effects)if(auto* old=own.effect(fx.slot)){fx.state=std::move(old->state);old->state.clear();}};
    for(size_t i=0;i<std::min(song.tracks.size(),from.tracks.size());++i)dress(song.tracks[i],from.tracks[i]);
    dress(song.masterEffects,from.masterEffects);for(size_t i=0;i<song.returnEffects.size();++i)dress(song.returnEffects[i],from.returnEffects[i]);
}

void rememberOpenSong(std::vector<SongPrint>& heard,const Project& open){if(heard.empty())heard.push_back(songPrint(open));}
void rememberSong(std::vector<SongPrint>& heard,const SongPrint& song){heard.push_back(song);if(heard.size()>songsRemembered)heard.erase(heard.begin());}

std::uint32_t composeSong(Project& p,std::uint32_t seed,const std::vector<SongPrint>& recent,int candidates,SongChoice* report,const std::atomic<bool>* cancel){
    seed=std::max(seed,std::uint32_t(1));candidates=std::clamp(candidates,1,12);const auto stopped=[&]{return cancel!=nullptr&&cancel->load(std::memory_order_relaxed);};
    const Project bare=songDraft(p);
    struct Candidate{SongChoice::Entry entry;Project song;};std::vector<Candidate> pool((size_t)candidates);
    for(int i=0;i<candidates;++i)pool[(size_t)i].entry.seed=i?(scramble(seed+(std::uint32_t)i*0x9e3779b9U)|1U):seed;
    const auto write=[&](Candidate& c){if(stopped())return;c.song=bare;generateNewTake(c.song,Scope::song,0,0,c.entry.seed);if(stopped())return;c.entry.review=reviewSong(c.song);c.entry.print=songPrint(c.song,&c.entry.review);};
    // the candidates are independent copies: a few at a time, half the machine at most
    const size_t hands=std::clamp<size_t>(std::thread::hardware_concurrency()/2,1,4);
    for(size_t i=0;i<pool.size();i+=hands){std::vector<std::future<void>> jobs;for(size_t k=i+1;k<std::min(pool.size(),i+hands);++k)jobs.push_back(std::async(std::launch::async,[&write,&c=pool[k]]{write(c);}));write(pool[i]);for(auto& j:jobs)j.get();}
    if(stopped())return 0;
    // the closest of the last songs decides how new a candidate is; the better half is heard, and in it novelty counts as much as craft
    for(auto& c:pool){for(const auto& old:recent)if(old.valid&&old.genre==c.entry.print.genre)c.entry.novelty=std::min(c.entry.novelty,songDistance(old,c.entry.print));c.entry.value=c.entry.review.score+(recent.empty()?0.:.5*c.entry.novelty);}
    std::vector<size_t> order(pool.size());for(size_t i=0;i<order.size();++i)order[i]=i;
    // the marks are compared in whole steps of a billionth, so that near ties are ties for everyone and the seeds keep their order
    const auto mark=[](double x){return std::llround(x*1e9);};
    std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b){const auto& x=pool[a].entry.review;const auto& y=pool[b].entry.review;return x.faults!=y.faults?x.faults<y.faults:mark(x.score)>mark(y.score);});
    size_t heard=std::max<size_t>(1,(order.size()+1)/2);const int clean=pool[order[0]].entry.review.faults;while(heard>1&&pool[order[heard-1]].entry.review.faults>clean)--heard;
    std::stable_sort(order.begin(),order.begin()+(long)heard,[&](size_t a,size_t b){return mark(pool[a].entry.value)>mark(pool[b].entry.value);});
    auto& best=pool[order[0]];
    adoptPluginStates(best.song,p);
    const auto chosen=best.entry.seed;if(report){report->clean=0;for(const auto& c:pool)report->clean+=c.entry.review.faults==0;report->entries.clear();for(size_t i:order)report->entries.push_back(std::move(pool[i].entry));}
    p=std::move(best.song);return chosen;
}
}
