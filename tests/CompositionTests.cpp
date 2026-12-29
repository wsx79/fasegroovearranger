// FaseGroove Arranger
// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// THE COMPOSITION, measured: what a listener should find in any song, on many songs of every style. Each line prints its figure, so a
// change that weakens one of them is seen before it is heard.
#include "../Source/core/SongChoice.h"
#include "../Source/core/ElectronicStyles.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include <algorithm>
#include <cmath>
#include <future>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
using namespace fga;
static void require(bool b,const std::string& s){if(!b)throw std::runtime_error(s);}
static long stepOf(double beat){return (long)std::floor(beat*4+.36);}
static std::set<long> strokes(const Project& p,int track,int section,int from,int to){
    std::set<long> out;for(const auto& n:p.tracks[(size_t)track].clips[(size_t)section].notes){const long k=stepOf(n.start);if(k>=from*16L&&k<to*16L)out.insert(k-from*16L);}return out;
}
static double shared(const std::set<long>& a,const std::set<long>& b){if(a.empty()||b.empty())return 0;double n=0;for(long x:a)n+=b.count(x);return 2*n/double(a.size()+b.size());}
static int sectionOf(const Project& p,Section type,bool last=false){int out=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==type){out=i;if(!last)break;}return out;}
struct Tally{
    double openings=0,opened=0;                      // first drops, and those whose melody speaks in the first four bars
    double back=0,on=0;int returns=0;                // the piano of the last drop against the first one's: the opening bars, the later ones
    int later=0,grown=0;                             // songs with a later verse, and those where its harmony has grown
    double freeBars=0,sung=0,spoken=0;               // under a singer: free bars in the drops, notes in the sung ones, free bars with a phrase
    int holes=0,held=0;                              // a driving bass: eighth bars of sixteen, and those it leaves open in their second half
    int plans=0,varied=0,breaths=0,renewed=0,pairs=0; // phrases of varied length: verses, those with two lengths or more, whose eighth bars are free; later verses, those sung otherwise
    int homes=0,whole=0;                             // songs whose first drop opens on a call of three notes or more, and those whose last drop opens on the same one
    double rims=0,doubled=0;                         // Afro: the rim's strokes in the first drop, and those that double the conga
    double grooveBars=0,crowded=0;                   // bars of verses and drops, and their odd 16ths where more melodic parts attack than the style allows
    double recalled=0,beside=0;                      // Latin: the lead's attacks outside the drops, and those a 16th beside a stroke of the clave
    double bars=0,unsaid=0;                          // every section: bars, and off-beats struck by more parts than the style and the song's accents allow
    double verseBars=0,over=0,rhyme=0;int rhymed=0;  // the verses' bars, those over the style's budget; how the closing bars rhyme, outside the theme and the turn
    double latin=0,rubs=0;                           // Latin, wherever the rim says a clave: the lead's and the guitar's strokes, and those a 16th beside it
    int lifts=0,filled=0;                            // the lifts that keep their own drums: those whose last quarter plays the shaker or the hat at least as often as the third
    int stable=0,parts=0;                            // under a singer: parts written again alone, and those that come back the same
    void operator+=(const Tally& o){bars+=o.bars;unsaid+=o.unsaid;verseBars+=o.verseBars;over+=o.over;rhyme+=o.rhyme;rhymed+=o.rhymed;latin+=o.latin;rubs+=o.rubs;homes+=o.homes;whole+=o.whole;rims+=o.rims;doubled+=o.doubled;grooveBars+=o.grooveBars;crowded+=o.crowded;recalled+=o.recalled;beside+=o.beside;lifts+=o.lifts;filled+=o.filled;openings+=o.openings;opened+=o.opened;back+=o.back;on+=o.on;returns+=o.returns;later+=o.later;grown+=o.grown;freeBars+=o.freeBars;sung+=o.sung;spoken+=o.spoken;holes+=o.holes;held+=o.held;stable+=o.stable;parts+=o.parts;plans+=o.plans;varied+=o.varied;breaths+=o.breaths;renewed+=o.renewed;pairs+=o.pairs;}
};
static Tally listen(int genre){
    Tally t;const bool handed=isAfroLatinGenre(genre),machine=isElectronicGenre(genre);
    for(unsigned seed=1;seed<=8;++seed){auto p=newProject(genre);p.settings.randomAutomation=false;generate(p,Scope::song,0,0,seed*7717u);
        const int first=sectionOf(p,Section::drop),last=sectionOf(p,Section::drop,true),verse=sectionOf(p,Section::main);if(first<0)continue;
        ++t.openings;t.opened+=strokes(p,leadTrack,first,0,4).size()>=4;
        if(last>first&&!handed&&p.sections[(size_t)first].bars>=16&&p.sections[(size_t)last].bars>=16){const auto a=strokes(p,0,first,0,3),b=strokes(p,0,last,0,3);if(!a.empty()&&!b.empty()){t.back+=shared(a,b);t.on+=shared(strokes(p,0,first,8,16),strokes(p,0,last,8,16));++t.returns;}}
        {const auto words=[&](int si){std::string x;for(int b=0;b<8;++b)x+=chordNameAt(p,p.sectionStart(si)+b*4+.01)+" ";return x;};bool more=false,other=false;
         for(int si=verse+1;verse>=0&&si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::main&&p.sections[(size_t)si].bars>=8&&p.sections[(size_t)verse].bars>=8){more=true;other=other||words(si)!=words(verse);}
         if(genre!=int(Genre::deepHouse)&&genre!=int(Genre::chill)&&!handed&&!machine){t.later+=more;t.grown+=other;}}
        const int who=songCharacterIndex(p);
        if(!handed&&!machine&&genre!=int(Genre::deepHouse)&&genre!=int(Genre::chill)&&(who==0||who==1||who==3))for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=Section::main&&sec.type!=Section::drop)continue;
            for(int bar=7;bar+1<sec.bars;bar+=16){const auto s=strokes(p,1,si,bar,bar+1);if(s.empty())continue;++t.held;t.holes+=std::none_of(s.begin(),s.end(),[](long k){return k>=8&&k<13;})&&s.lower_bound(13)!=s.end();}}
        // the same song under a singer
        auto v=newProject(genre);v.settings.randomAutomation=false;v.settings.vocalsPresent=true;v.settings.vocalPhrase=seed%2?0:4;generate(v,Scope::song,0,0,seed*7717u);
        for(int si=0;si<(int)v.sections.size();++si)if(v.sections[(size_t)si].type==Section::drop)for(int b=0;b<v.sections[(size_t)si].bars;++b){const double notes=(double)strokes(v,leadTrack,si,b,b+1).size();const int bar=(int)std::lround(v.sectionStart(si)/4)+b;if(singerSings(v,bar))t.sung+=notes;else{++t.freeBars;t.spoken+=notes>=2;}}
        for(int si=0;si<(int)v.sections.size();++si){const auto type=v.sections[(size_t)si].type;if(type==Section::intro||type==Section::outro||type==Section::drop)continue;const int origin=(int)std::lround(v.sectionStart(si)/4);
            for(int b=0;b<v.sections[(size_t)si].bars;++b)if(singerSings(v,origin+b))t.sung+=(double)strokes(v,leadTrack,si,b,b+1).size();}
        if(v.settings.vocalPhrase==4){std::string before;for(int si=0;si<(int)v.sections.size();++si){const auto& sec=v.sections[(size_t)si];if(sec.type!=Section::main||sec.bars<16)continue;const int origin=(int)std::lround(v.sectionStart(si)/4);
                std::string plan;std::set<int> lengths;int run=0;bool open=true;for(int b=0;b<16;++b){const bool sings=singerSings(v,origin+b);plan+=sings?'1':'0';open=open&&!(b%8==7&&sings);if(sings)++run;else if(run){lengths.insert(run);run=0;}}
                ++t.plans;t.varied+=lengths.size()>=2;t.breaths+=open;if(!before.empty()){++t.pairs;t.renewed+=plan!=before;}before=plan;}}
        // the call comes home: the last drop opens on the first one's hook, note for note
        {const int first=sectionOf(p,Section::drop),last=sectionOf(p,Section::drop,true);if(first>=0&&last>first){const auto call=[&](int si){std::set<std::pair<long,int>> out;for(const auto& n:p.tracks[(size_t)leadTrack].clips[(size_t)si].notes)if(stepOf(n.start)<16)out.insert({stepOf(n.start),n.pitch});return out;};
            const auto a=call(first);if(a.size()>=3){++t.homes;t.whole+=a==call(last);}}
         if(genre==afroHouseGenre&&first>=0){const auto rim=strokes(p,7,first,0,p.sections[(size_t)first].bars),conga=strokes(p,13,first,0,p.sections[(size_t)first].bars);for(long k:rim){++t.rims;t.doubled+=conga.count(k);}}}
        // the finished parts, theme and turns included, keep the style's interlock
        for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];const size_t room=isAfroLatinGenre(genre)?3:2;
            {std::map<long,size_t> on;std::map<long,int> load;for(int ti:{0,2,3,leadTrack})for(long k:strokes(p,ti,si,0,sec.bars)){++on[k];++load[k/16];}t.bars+=sec.bars;
             for(const auto& [k,n]:on)if(k%4&&k%16<14)t.unsaid+=n>room+(k%2==0&&((phraseAccentCell(p,si,(int)(k/16))>>(k%16))&1u)?1:0);
             if(sec.type==Section::main){t.verseBars+=sec.bars;for(const auto& [b,n]:load)t.over+=n>verseBudget(genre).first;for(int ti:{0,3}){t.rhyme+=verseRhyming(p,si,ti);++t.rhymed;}}}
            if(genre==latinHouseGenre&&(sec.type==Section::main||sec.type==Section::drop)&&sec.bars>=8){static constexpr int three[5]{0,6,12,20,24},two[5]{4,8,16,22,28};std::map<long,int> rim;for(long k:strokes(p,7,si,0,sec.bars))++rim[k%32];
                const auto held=[&](int k){return rim[k]*2>=sec.bars/2;};int a=0,b=0;for(int k=0;k<5;++k){a+=held(three[k]);b+=held(two[k]);}if(std::max(a,b)>=3){std::set<long> clave;for(int k=0;k<5;++k)clave.insert(a>=b?three[k]:two[k]);
                    const int son=a>=b?6:22;if(held(son+1)&&!held(son)){clave.erase(son);clave.insert(son+1);}
                    for(int ti:{3,leadTrack}){const auto line=strokes(p,ti,si,0,sec.bars);for(long k:line){++t.latin;t.rubs+=!clave.count(k%32)&&((clave.count((k+1)%32)&&!line.count(k+1))||(clave.count((k+31)%32)&&!line.count(k-1)));}}}}
            if(sec.type==Section::main||sec.type==Section::drop){t.grooveBars+=sec.bars;std::map<long,size_t> on;for(int ti:{0,2,3,leadTrack})for(long k:strokes(p,ti,si,0,sec.bars))++on[k];for(const auto& e:on)t.crowded+=e.first%2!=0&&e.second>room;}
            if(genre==latinHouseGenre&&sec.type==Section::main){   // the side of the clave is the one the rim plays there
                static constexpr int three[5]{0,6,12,20,24},two[5]{4,8,16,22,28};std::map<long,int> rim;for(long k:strokes(p,7,si,0,sec.bars))++rim[k%32];int a=0,b=0;for(int k=0;k<5;++k){a+=rim[three[k]];b+=rim[two[k]];}
                std::set<long> clave;for(int k=0;k<5;++k)clave.insert(a>=b?three[k]:two[k]);const auto lead=strokes(p,leadTrack,si,0,sec.bars);
                for(long k:lead){++t.recalled;t.beside+=!clave.count(k%32)&&((clave.count((k+1)%32)&&!lead.count(k+1))||(clave.count((k+31)%32)&&!lead.count(k-1)));}}
            if(sec.type==Section::buildup&&sec.bars>=8&&isAfroLatinGenre(genre)){const auto shaker=strokes(p,11,si,0,sec.bars);double third=0,last=0;for(long k:shaker){const long q=k/(sec.bars*4L);third+=q==2;last+=q==3;}++t.lifts;t.filled+=last>=third*.8;}}
        if(seed<=2)for(int ti:{0,3})if(genre==latinHouseGenre||genre==afroHouseGenre){auto again=p;generate(again,Scope::track,ti,0,0);++t.parts;bool same=true;for(size_t c=0;c<p.tracks[(size_t)ti].clips.size();++c)same=same&&again.tracks[(size_t)ti].clips[c].notes==p.tracks[(size_t)ti].clips[c].notes;t.stable+=same;}
        if(seed<=2)for(int ti:{0,1,3,leadTrack}){auto again=v;generate(again,Scope::track,ti,0,0);++t.parts;bool same=true;for(size_t c=0;c<v.tracks[(size_t)ti].clips.size();++c)same=same&&again.tracks[(size_t)ti].clips[c].notes==v.tracks[(size_t)ti].clips[c].notes&&again.tracks[(size_t)ti].clips[c].expression==v.tracks[(size_t)ti].clips[c].expression;t.stable+=same;}
    }
    return t;
}
// EVERY AFRO SONG HAS ITS OWN DRUMS: half of them had the same clap and all of them the same open hat. Over forty-eight new songs, the first two
// bars of the first drop: no backbeat returns in more than one song out of five, the snare takes part, no 16th of the congas is everybody's; the last drop claps with both hands.
static void afroKits(){
    static constexpr int songs=48;std::vector<Project> made(songs);std::vector<std::future<void>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[&made,lane]{for(int i=lane;i<songs;i+=4){auto p=newProject(afroHouseGenre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);made[(size_t)i]=std::move(p);}}));
    for(auto& w:work)w.get();
    std::map<std::string,int> backbeats;std::map<long,int> hands;int full=0,snares=0,both=0,returns=0,renewed=0,level=0;
    for(const auto& p:made){const int first=sectionOf(p,Section::drop),last=sectionOf(p,Section::drop,true);require(first>=0,"an Afro song has a drop");
        // the strokes that make the backbeat: those of the clap and the snare near the louder of the two
        const auto said=[](const Project& q,int ti,int si){std::string x(32,'.');int top=0;
            for(int hand:{5,6})for(const auto& n:q.tracks[(size_t)hand].clips[(size_t)si].notes)top=std::max(top,n.velocity);
            for(const auto& n:q.tracks[(size_t)ti].clips[(size_t)si].notes){const long k=stepOf(n.start);if(k>=0&&k<32&&n.velocity*10>=top*6)x[(size_t)k]='x';}
            return x;};
        ++backbeats[said(p,6,first)+said(p,5,first)];{const auto open=strokes(p,9,first,0,2);full+=open.size()==8;}snares+=said(p,5,first).find('x')!=std::string::npos;for(long k:strokes(p,13,first,0,2))if(k<16||!strokes(p,13,first,0,2).count(k-16))++hands[k%16];
        if(last>first){++returns;const auto clap=strokes(p,6,last,0,2),snare=strokes(p,5,last,0,2);both+=!clap.empty()&&!snare.empty();}
        for(const auto& c:p.tracks[4].clips)for(const auto& n:c.notes)level+=std::abs(n.start-std::round(n.start))<.05&&n.velocity<100&&p.sections[(size_t)(&c-p.tracks[4].clips.data())].type!=Section::buildup;
        auto again=p;generateNewTake(again,Scope::track,6,0,p.settings.seed*31u+77u);renewed+=said(again,6,first)!=said(p,6,first);}
    int most=0,common=0;for(const auto& b:backbeats)most=std::max(most,b.second);for(const auto& h:hands)common=std::max(common,h.second);
    std::cout<<"AFRO "<<backbeats.size()<<" backbeats in "<<songs<<" songs, the commonest in "<<most<<"; a snare in "<<snares<<"; the four off-beats of the open hat in "<<full<<"; the congas' commonest 16th in "<<common<<"; both hands in "<<both<<" of "<<returns<<" last drops; a new take of the clap is another one in "<<renewed<<"\n";
    require(backbeats.size()>=20&&most*5<=songs,"every Afro song has its own backbeat");
    require(snares*2>=songs,"the Afro snare takes part");
    require(full*4>=songs&&full*4<=songs*3,"the Afro open hat has more than one figure");
    require(common*4<=songs*3,"no 16th belongs to every song's congas");
    require(returns>0&&both==returns,"the last Afro drop claps with both hands");
    require(renewed*4>=songs*3,"a new take of the clap is another clap");
    require(level==0,"the Afro kick keeps its level");
}
// THE MACHINES TOO: every Techno and Electro song answered every other bar of its drop with the same snare and turned the phrase with the same four strokes.
static void machineTurns(){
    for(int genre:{technoGenre,electroHouseGenre}){std::map<std::string,int> snares;std::vector<std::future<std::string>> work;static constexpr int songs=24;
        for(int i=0;i<songs;++i)work.push_back(std::async(std::launch::async,[genre,i]{auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);const int first=sectionOf(p,Section::drop);std::string x(64,'.');for(long k:strokes(p,5,first,0,4))x[(size_t)k]='x';return x;}));
        int most=0;for(auto& w:work)most=std::max(most,++snares[w.get()]);std::cout<<"SNARE of "<<genres()[(size_t)genre]<<": "<<snares.size()<<" figures in "<<songs<<" songs, the commonest in "<<most<<"\n";
        require(snares.size()>=8&&most*4<=songs,"every "+genres()[(size_t)genre]+" song has its own snare");}
}
// JACKIN': THE DROP OPENS THE HATS. The open hat struck the same off-beats in the verse, in the drop and in the last drop of every song.
static void jackinDrops(){
    std::vector<std::future<int>> work;static constexpr int songs=24;
    for(int i=0;i<songs;++i)work.push_back(std::async(std::launch::async,[i]{auto p=newProject((int)Genre::jackinHouse);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);
        const int verse=sectionOf(p,Section::main),first=sectionOf(p,Section::drop);int last=first;for(int s=0;s<(int)p.sections.size();++s)if(p.sections[(size_t)s].type==Section::drop)last=s;
        const auto a=strokes(p,9,verse,0,4),b=strokes(p,9,first,0,4),c=strokes(p,9,last,0,4);return (a.size()<b.size()?1:0)+(last!=first&&c!=b?2:0)+(last==first?4:0);}));
    int opens=0,grows=0,single=0;for(auto& w:work){const int x=w.get();opens+=x&1;grows+=x>>1&1;single+=x>>2&1;}
    std::cout<<"JACKIN the drop opens the hats in "<<opens<<" of "<<songs<<" songs, the last one pushes in "<<grows<<" of "<<songs-single<<"\n";
    require(opens*4>=songs*3&&grows==songs-single,"a Jackin' drop opens the hats");
}
// A PART WRITTEN AGAIN ALONE IS THE SONG'S: a clap, a shaker, a tom or a rim that read another lane before that lane was finished came back with other strokes.
static void aloneAsInTheSong(){
    const std::vector<std::pair<int,std::vector<int>>> cases{{(int)Genre::soulful,{0,8,16,41,62}},{deepHouseGenre,{2,34,39,41,57}},{(int)Genre::jackinHouse,{14}},{(int)Genre::chill,{63}},{(int)Genre::latinHouse,{0,3,7}},{(int)Genre::discoHouse,{8}},{afroHouseGenre,{1,8,14,18,28,30,34}}};
    std::vector<std::future<std::string>> work;for(const auto& [genre,songs]:cases)for(int i:songs)work.push_back(std::async(std::launch::async,[genre=genre,i]{auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);
        for(int ti:{2,3,5,6,7,8,9,10,11,12,13,14,15}){auto again=p;generate(again,Scope::track,ti,0,0);for(size_t c=0;c<p.tracks[(size_t)ti].clips.size();++c)if(again.tracks[(size_t)ti].clips[c].notes!=p.tracks[(size_t)ti].clips[c].notes)return genres()[(size_t)genre]+" "+std::to_string(i)+" "+p.tracks[(size_t)ti].name;}return std::string();}));
    std::string bad;for(auto& w:work){const auto x=w.get();if(!x.empty())bad+=" "+x+";";}require(bad.empty(),"a part written again alone is the song's:"+bad);
}
// THE REST OF THE SONG IS ITS OWN TOO. The loop of the drop was different in every song; what stands around it was not: the chords of the refrain were seven in thirty-two songs, the drums
// opened, broke, climbed and left in the same way, the clap was the same one. Twenty-four new songs of each style, counted by what a listener would call the same.
struct Outline{std::string refrain,clap,intro,outro,lift,lift2,breaks,breaks2,pace;bool minor=false,rides=false;int held=0,ground=0,struck=0,turns=0,told=0;};
static Outline outline(int genre,int i){
    auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);Outline o;o.minor=sgk::scaleIsMinor(p.settings.scale);const int drop=sectionOf(p,Section::drop);
    const auto figure=[&](std::initializer_list<int> lanes,int si,int from,int to){std::string x;for(int ti:lanes){for(long k:strokes(p,ti,si,from,to))x+=std::to_string(k)+",";x+=";";}return x;};
    {const auto h=activeHarmony(p,drop);for(int k=0;k<h.chordCount;++k)o.refrain+=std::to_string(h.degrees[(size_t)k])+"/"+std::to_string(h.freeChords[(size_t)k])+" ";o.refrain+=std::to_string(h.scale);}
    // how long the chords last: in the refrain, and in the first verse against it
    const auto pace=[&](int si){const auto h=activeHarmony(p,si);std::string x;int run=0;const int n=std::clamp(h.chordCount,1,8);for(int k=0;k<n;++k){run+=h.chordSteps;if(k+1<n&&h.degrees[(size_t)k]==h.degrees[(size_t)k+1]&&h.freeChords[(size_t)k]==h.freeChords[(size_t)k+1])continue;x+=std::to_string(run/4)+"+";run=0;}return x;};
    o.pace=pace(drop);{const int verse=sectionOf(p,Section::main);o.rides=verse>=0&&pace(verse)=="8+8+"&&o.pace!="8+8+";}
    // where the chord changes on beat three the bass says the new root (the tonic held below is Afro House's own; in the eighth bar, where it has let go, it says it coming back); and no hand of the band strikes a semitone with another
    if(!isElectronicGenre(genre)&&genre!=(int)Genre::latinHouse)for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;const auto h=activeHarmony(p,si);if((type!=Section::main&&type!=Section::drop)||h.chordSteps!=8||p.tracks[1].clips[(size_t)si].notes.empty())continue;
        for(int bar=0;bar<p.sections[(size_t)si].bars;++bar){const double at=p.sectionStart(si)+bar*4+2;const auto now=chordAtBeat(h,at+.05),was=chordAtBeat(h,at-.05);if(now.rootPc==was.rootPc)continue;++o.turns;
            for(const auto& n:p.tracks[1].clips[(size_t)si].notes)if(n.start>bar*4+1.4&&n.start<bar*4+(bar%16==7?4.:3.15)&&((n.pitch-now.rootPc)%12==0||(genre==(int)Genre::afroHouse&&(n.pitch-p.settings.key)%12==0))){++o.told;break;}}}
    if(!isElectronicGenre(genre))for(int si=0;si<(int)p.sections.size();++si){const auto step=[](const Note& n){return (long)std::floor(n.start*4+.36);};
        for(int a:{3,2})for(int b:{1,leadTrack,0})for(const auto& m:p.tracks[(size_t)a].clips[(size_t)si].notes)for(const auto& n:p.tracks[(size_t)b].clips[(size_t)si].notes){const int d=std::abs(m.pitch-n.pitch);if((d!=1&&d!=13)||step(m)!=step(n))continue;
            const auto ch=chordAtBeat(activeHarmony(p,si),p.sectionStart(si)+m.start+.05);if(ch.third==3&&((std::min(m.pitch,n.pitch)-ch.rootPc)%12+12)%12==2)continue;++o.struck;}}
    // who plays, four bars at a time: an edge of the song is the order in which the hands come in and leave, not the ghosts of a shaker
    const auto who=[&](int si,int from,int bars){std::string x;for(int at=0;at<2;++at)for(int ti=5;ti<16;++ti)x+=strokes(p,ti,si,from+at*bars,from+(at+1)*bars).size()>=2?'x':'.';return x;};
    o.clap=figure({6},drop,0,2);if(o.clap==";")o.clap=figure({5},drop,0,2);   // (where the clap is silent the snare has the backbeat)
    o.intro=who(0,0,4);{const int last=(int)p.sections.size()-1;o.outro=who(last,p.sections[(size_t)last].bars-8,4);}
    int lifts=0,breaks=0;for(int si=0;si<(int)p.sections.size();++si){const int bars=p.sections[(size_t)si].bars;const auto type=p.sections[(size_t)si].type;
        if(type==Section::buildup&&bars>=4&&++lifts<=2)(lifts==1?o.lift:o.lift2)=figure({4,5,6,15},si,0,2)+figure({4,5,6,15},si,bars-2,bars);
        if(type==Section::breakdown&&bars>=8&&++breaks<=2)(breaks==1?o.breaks:o.breaks2)=[&]{std::string x;for(int half=0;half<2;++half)for(int ti=0;ti<=leadTrack;++ti){if(ti==16)continue;const auto n=strokes(p,ti,si,half*bars/2,(half+1)*bars/2).size();x+=n?'x':'.';}return x;}();
        // the guitar and the pad against the bass and the hands: a semitone held for half a beat or more; and the lift's bass under the held chord
        for(int a:{3,2})for(int b:{1,0,3})if(a!=b)for(const auto& m:p.tracks[(size_t)a].clips[(size_t)si].notes)for(const auto& n:p.tracks[(size_t)b].clips[(size_t)si].notes){if(std::abs(m.pitch-n.pitch)!=1)continue;
            const double from=std::max(m.start,n.start),both=std::min(m.start+m.length,n.start+n.length)-from;if(both<.5)continue;const auto ch=chordAtBeat(activeHarmony(p,si),p.sectionStart(si)+from+.1);
            if(b!=1&&ch.third==3&&((std::min(m.pitch,n.pitch)-ch.rootPc)%12+12)%12==2)continue;++o.held;o.ground+=type==Section::buildup&&b==1;}}
    return o;
}
static void everySongItsOutline(){
    static constexpr int songs=24;struct Style{Genre genre;int refrains,claps,edges,lifts,breaks,minor,paces=0;};   // the least number of different ones in twenty-four songs (0: not asked)
    static constexpr Style styles[]{{Genre::pianoHouse,14,8,7,16,0,4,3},{Genre::soulful,14,8,7,16,0,4,3},{Genre::gospel,14,8,7,16,0,0,3},{Genre::discoHouse,14,8,7,16,0,0,3},{Genre::ninetiesHouse,14,8,7,16,0,4,3},{Genre::danceStabs,14,8,7,16,0,0,3},
        {Genre::jackinHouse,14,8,7,0,0,0,3},{Genre::deepHouse,0,8,7,16,0,0},{Genre::latinHouse,14,8,0,0,0,0},{Genre::afroHouse,0,0,0,0,0,0},{Genre::techno,0,0,7,0,8,0},{Genre::electroHouse,0,0,7,0,8,0}};
    static constexpr int count=(int)(sizeof(styles)/sizeof(styles[0]));std::vector<Outline> made((size_t)(count*songs));std::vector<std::future<void>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[&made,lane]{for(int k=lane;k<(int)made.size();k+=4)made[(size_t)k]=outline((int)styles[k/songs].genre,k%songs);}));
    for(auto& w:work)w.get();
    std::string bad;int held=0,ground=0,struck=0,turns=0,told=0;
    for(int g=0;g<count;++g){int rides=0;std::map<std::string,int> pace;const auto& st=styles[g];std::map<std::string,int> refrain,clap,intro,outro,lift,pause;int minor=0,twice=0;
        for(int i=0;i<songs;++i){const auto& o=made[(size_t)(g*songs+i)];++refrain[o.refrain];++clap[o.clap];++intro[o.intro];++outro[o.outro];++lift[o.lift];++pause[o.breaks];minor+=o.minor;twice+=(!o.lift2.empty()&&o.lift2==o.lift)||(st.breaks&&!o.breaks2.empty()&&o.breaks2==o.breaks);held+=o.held;ground+=o.ground;struck+=o.struck;turns+=o.turns;told+=o.told;rides+=o.rides;++pace[o.pace];}
        const auto most=[](const std::map<std::string,int>& m){int n=0;for(const auto& x:m)n=std::max(n,x.second);return n;};const auto name=genres()[(size_t)(int)st.genre];
        std::cout<<"OUTLINE of "<<name<<": refrains "<<refrain.size()<<" (the commonest in "<<most(refrain)<<"), claps "<<clap.size()<<" ("<<most(clap)<<"), openings "<<intro.size()<<" ("<<most(intro)<<"), closings "<<outro.size()<<" ("<<most(outro)<<"), lifts "<<lift.size()<<" ("<<most(lift)<<"), breaks "<<pause.size()<<" ("<<most(pause)<<"); in a minor key "<<minor<<", chord rhythms "<<pace.size()<<" ("<<most(pace)<<"), a verse that rides in "<<rides<<"; the same lift or break twice in "<<twice<<"\n";
        const auto ask=[&](const char* what,const std::map<std::string,int>& m,int least){if(least&&((int)m.size()<least||most(m)*2>songs))bad+=" "+name+" "+what+";";};
        ask("refrain",refrain,st.refrains);ask("clap",clap,st.claps);ask("opening",intro,st.edges);ask("closing",outro,st.edges);ask("lift",lift,st.lifts);ask("break",pause,st.breaks);if((int)pace.size()<st.paces||(st.paces&&(rides<2||rides*2>songs)))bad+=" "+name+" chord rhythm;";
        if(st.minor&&(minor<st.minor||minor>songs-st.minor))bad+=" "+name+" keys;";if(st.lifts&&twice*8>songs)bad+=" "+name+" says the same lift or break twice;";}
    std::cout<<"HANDS a semitone held by the guitar or the pad "<<held<<" times in "<<count*songs<<" songs, against the bass of a lift "<<ground<<"; struck with another part "<<struck<<" times\n"<<"TURNS the bass says "<<told<<" of "<<turns<<" chords that begin on beat three\n";
    require(bad.empty(),"every song has its own outline:"+bad);
    require(held*20<=count*songs&&ground==0,"two hands do not hold a semitone");require(struck<=count*songs,"the guitar and the pad do not strike a semitone with another part");
    require(turns>400&&told*10>=turns*9,"the bass says the second chord of a bar");
}
// PEOPLE PLAY IT: a pair of hats that is open or closed and never both, two hands of a tenth on the keys, strings that move by the near way and keep a semitone clear of the keys and the melody, a bass that jumps an octave and not a thirteenth,
// and an inner voice of the keys that is not struck a semitone from the melody.
struct Played{int opens=0,both=0,chords=0,wide=0,moves=0,far=0,steps=0,leaps=0,struck=0;double grind=0,beats=0;Played& operator+=(const Played& o){opens+=o.opens;both+=o.both;chords+=o.chords;wide+=o.wide;moves+=o.moves;far+=o.far;steps+=o.steps;leaps+=o.leaps;struck+=o.struck;grind+=o.grind;beats+=o.beats;return *this;}};
static Played played(int genre,int i){
    auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);Played o;if(i==1){p.settings.swing=.2;p.settings.density=.7;applyGlobalFeel(p,densityFeel|swingFeel);}   // (the header's controls write the band again: the same people play it)
    for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;const auto h=activeHarmony(p,si);
        struct Stroke{double at;std::vector<int> v;};const auto lane=[&](int ti,double wide){auto notes=p.tracks[(size_t)ti].clips[(size_t)si].notes;std::stable_sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});std::vector<Stroke> out;
            for(const auto& n:notes){if(n.articulationKey)continue;if(out.empty()||n.start-out.back().at>wide)out.push_back({n.start,{}});out.back().v.push_back(n.pitch);}for(auto& x:out)std::sort(x.v.begin(),x.v.end());return out;};
        const auto step=[](double b){return (long)std::floor(b*4+.36);};std::set<long> closed;for(const auto& x:lane(8,.02))closed.insert(step(x.at));for(const auto& x:lane(9,.02)){++o.opens;o.both+=(int)closed.count(step(x.at));}
        std::map<long,int> tune;for(const auto& x:lane(leadTrack,.02))tune[step(x.at)]=x.v.back();
        for(const auto& x:lane(0,.11)){if(x.v.size()<3)continue;++o.chords;bool fits=false;for(size_t q=0;q<=x.v.size();++q)fits=fits||(q<=5&&x.v.size()-q<=5&&(q==0||x.v[q-1]-x.v[0]<=14)&&(q==x.v.size()||x.v.back()-x.v[q]<=14));o.wide+=!fits;
            const auto t=tune.find(step(x.at));if(t==tune.end())continue;const auto ch=chordAtBeat(h,p.sectionStart(si)+x.at+.05);for(size_t k=0;k+1<x.v.size();++k){const int d=std::abs(x.v[k]-t->second);o.struck+=(d==1||d==13)&&!(ch.third==3&&((std::min(x.v[k],t->second)-ch.rootPc)%12+12)%12==2);}}
        {const auto pad=lane(2,.11);for(size_t k=1;k<pad.size();++k){++o.moves;o.far+=std::min(std::abs(pad[k].v.back()-pad[k-1].v.back()),std::abs(pad[k].v[0]-pad[k-1].v[0]))>9;}}
        o.beats+=p.sections[(size_t)si].bars*4;for(const auto& n:p.tracks[2].clips[(size_t)si].notes)for(int ti:{0,leadTrack})for(const auto& other:p.tracks[(size_t)ti].clips[(size_t)si].notes){const int d=std::abs(n.pitch-other.pitch);if(d!=1&&d!=13)continue;
            const double both=std::min(n.start+n.length,other.start+other.length)-std::max(n.start,other.start);if(both>.1)o.grind+=both;}
        {const auto bass=lane(1,.02);for(size_t k=1;k<bass.size();++k)if(bass[k].at-bass[k-1].at<=1.05){++o.steps;o.leaps+=std::abs(bass[k].v[0]-bass[k-1].v[0])>12;}}}
    return o;
}
// The header's SWING, DENSITY and FEEL write the band again by a road of their own: with nothing moved it must be the same song, the bass and its early changes included.
static bool sameBand(int genre){
    auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,7932u);auto q=p;applyGlobalFeel(q,swingFeel);
    const auto hits=[](const Project& x,int ti){std::set<std::pair<long,int>> o;for(size_t c=0;c<x.tracks[(size_t)ti].clips.size();++c)for(const auto& n:x.tracks[(size_t)ti].clips[c].notes)o.insert({(long)std::floor((x.clipStart(ti,(int)c)+n.start)*4+.36),n.pitch});return o;};
    for(int ti=0;ti<=leadTrack;++ti)if(hits(p,ti)!=hits(q,ti)){std::cerr<<genres()[(size_t)genre]<<" track "<<ti<<" changes with the header's swing\n";return false;}
    return true;
}
static void peoplePlayIt(){
    {std::vector<std::future<bool>> same;for(int lane=0;lane<4;++lane)same.push_back(std::async(std::launch::async,[lane]{bool ok=true;for(int g=lane;g<numGenres;g+=4)ok=sameBand(g)&&ok;return ok;}));bool ok=true;for(auto& s:same)ok=s.get()&&ok;require(ok,"the header's swing, set again as it is, keeps every note of the band");}
    std::vector<int> styles;for(int g=0;g<numGenres;++g)if(!isElectronicGenre(g))styles.push_back(g);static constexpr int songs=6;std::vector<Played> made(styles.size()*songs);std::vector<std::future<void>> work;
    for(size_t lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[&made,&styles,lane]{for(size_t k=lane;k<made.size();k+=4)made[k]=played(styles[k/songs],(int)(k%songs));}));for(auto& w:work)w.get();
    std::string bad;for(size_t g=0;g<styles.size();++g){Played o;for(size_t i=0;i<songs;++i)o+=made[g*songs+i];const auto name=genres()[(size_t)styles[g]];
        std::cout<<"PLAYED "<<name<<": open hats "<<o.opens<<" with the closed one "<<o.both<<"; chords "<<o.chords<<" too wide "<<o.wide<<", a semitone from the tune "<<o.struck<<"; pad moves "<<o.moves<<" far "<<o.far<<", beats against the keys or the tune "<<o.grind<<" of "<<o.beats<<"; bass "<<o.steps<<" leaps "<<o.leaps<<"\n";
        if(o.both)bad+=" "+name+" hats;";if(o.wide*25>o.chords)bad+=" "+name+" hands;";if(o.far*25>o.moves)bad+=" "+name+" strings;";if(o.grind*250>o.beats)bad+=" "+name+" strings against the hands;";if(o.leaps*50>o.steps)bad+=" "+name+" bass;";if(o.struck*100>o.chords)bad+=" "+name+" tune;";}
    require(bad.empty(),"the parts can be played by people:"+bad);
}
// THE LAST DROP IS THE SAME SONG, AND SOMETHING HAPPENS IN IT ONCE: the bass comes back on its own line; for a bar the band strikes one rhythm together, or for two the bass says the hook with the
// melody, or it is silent and comes back; under a Techno riff the floor moves. And the congas keep every stroke wherever their lane is on the MIDI keyboard.
struct Return{bool drops=false,moment=false,ground=false;double bass=0;int hats=0;};
static Return lastReturnOf(int genre,int i){
    auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);Return o;int first=-1,last=-1;for(int s=0;s<(int)p.sections.size();++s)if(p.sections[(size_t)s].type==Section::drop){if(first<0)first=s;last=s;}
    const auto step=[](const Note& n){return (long)std::floor(n.start*4+.36);};const auto at=[&](int ti,int si){std::map<long,int> x;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)si].notes)x[step(n)]=n.pitch;return x;};
    for(size_t s=0;s<p.sections.size();++s){const auto open=at(9,(int)s);for(const auto& c:at(8,(int)s))o.hats+=(int)open.count(c.first);}
    if(first==last||p.sections[(size_t)last].bars<16)return o;o.drops=true;const int bars=p.sections[(size_t)last].bars;const auto bass=at(1,last),was=at(1,first),lead=at(leadTrack,last),hat=at(8,last);
    {int in=0,all=0;for(long k=0;k<128;++k){const bool a=bass.count(k)>0,b=was.count(k)>0;in+=a&&b;all+=a||b;}o.bass=all?(double)in/all:1;}
    const auto range=[](const std::map<long,int>& x,long from,long to){return std::vector<std::pair<long,int>>(x.lower_bound(from),x.lower_bound(to));};
    // (a hand that joins the melody: the same strokes, below it, by steps that are a third to a sixth away; the band that stops: one stroke a bar from the bass and the hands, and no small percussion)
    const auto keys=at(0,last),guitar=at(3,last),shaker=at(11,last);
    for(int bar=0;bar+2<=bars;bar+=2){const long k=bar*16L;const auto tune=range(lead,k,k+32);if(tune.size()<4)continue;
        for(const auto* hand:{&keys,&guitar}){const auto h=range(*hand,k,k+32);size_t met=0;for(const auto& x:tune)met+=std::any_of(h.begin(),h.end(),[&](const auto& y){const int under=x.second-y.second;return y.first==x.first&&under>=3&&under<=9;});o.moment=o.moment||(met*4>=tune.size()*3&&h.size()<=tune.size()+1);}
        const auto stopped=[&](const std::map<long,int>& x){return range(x,k+3,k+15).empty()&&range(x,k+19,k+29).empty();};o.moment=o.moment||(tune.size()>=5&&stopped(bass)&&stopped(keys)&&stopped(guitar)&&range(hat,k+3,k+29).empty()&&range(shaker,k+3,k+29).empty());}
    for(int bar=2;bar<bars;++bar){const long k=bar*16L;const auto b=range(bass,k,k+14);
        if(bar%2==1&&b.size()>=3&&range(hat,k,k+12).empty()&&!range(hat,k-16,k-4).empty()){for(int ti:{5,6,13}){const auto s=range(at(ti,last),k,k+14);size_t met=0;for(const auto& x:b)met+=std::any_of(s.begin(),s.end(),[&](const auto& y){return y.first==x.first;});o.moment=o.moment||met==b.size();}}
        if(bar%2==0){const auto two=range(bass,k,k+32),tune=range(lead,k,k+32);bool same=two.size()>=4&&two.size()==tune.size();for(size_t j=0;same&&j<two.size();++j)same=two[j].first==tune[j].first&&(tune[j].second-two[j].second)%12==0;
            o.moment=o.moment||same||(range(bass,k,k+30).empty()&&!range(bass,k+30,k+32).empty()&&!range(bass,k-16,k).empty());}}
    {const long mid=(bars>=32?16:8)*16L;const auto pc=[&](long from){std::map<int,int> n;for(const auto& x:range(bass,from,from+128))++n[x.second%12];int best=0;for(const auto& x:n)if(x.second>n[best])best=x.first;return best;};o.ground=pc(0)!=pc(mid);}
    return o;
}
// THE DROP IS THE ARRIVAL: the bass of the build-up stays under the line it announces, and the first two bars of a drop are not the weakest of its phrase
// (every phrase used to swell from its softest bar); the hook leaps once a bar at most, but for the stabs.
static void dropsArriveInFull(){
    struct Song {int builds=0,loud=0,bars=0,leaps=0;double in=0,rest=0;bool played=true;};static constexpr int songs=3;std::vector<Song> made((size_t)(numGenres*songs));std::vector<std::future<void>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[&made,lane]{for(size_t k=(size_t)lane;k<made.size();k+=4){const int g=(int)k/songs;auto p=newProject(g);p.settings.randomAutomation=false;generate(p,Scope::song,0,0,(unsigned)(k%songs)*7919u+101u);auto& o=made[k];o.played=!isElectronicGenre(g);
        const auto mean=[&](int ti,int si,double from,double to){double sum=0;int n=0;for(const auto& x:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(!x.articulationKey&&x.velocity>40&&x.start>=from&&x.start<to){sum+=x.velocity;++n;}return n?sum/n:0.;};bool hook=false;
        for(int si=0;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::drop)continue;
            if(si&&p.sections[(size_t)si-1].type==Section::buildup){const double lift=mean(1,si-1,0.,1e9);std::vector<int> v;for(const auto& x:p.tracks[1].clips[(size_t)si].notes)v.push_back(x.velocity);std::sort(v.begin(),v.end());if(lift>0&&v.size()>8){++o.builds;o.loud+=lift>=v[v.size()*3/4];}}
            if(p.sections[(size_t)si].bars>=8)for(int ti:{0,1}){const double in=mean(ti,si,0.,8.),rest=mean(ti,si,8.,32.);if(in>0&&rest>0){o.in+=in;o.rest+=rest;}}
            if(!hook&&g!=(int)Genre::danceStabs){hook=true;for(int bar=0;bar<2;++bar){std::map<long,int> line;for(const auto& x:p.tracks[(size_t)leadTrack].clips[(size_t)si].notes)if(x.start>=bar*4.-.1&&x.start<bar*4.+3.9){auto& q=line[std::lround(x.start*4)];q=std::max(q,x.pitch);}int was=-1,wide=0;for(const auto& [at,q]:line){wide+=was>=0&&std::abs(q-was)>=5;was=q;}++o.bars;o.leaps+=wide>=3;}}}}}));for(auto& w:work)w.get();
    int builds=0,loud=0,bars=0,leaps=0;double in=0,rest=0;for(const auto& o:made){builds+=o.builds;loud+=o.loud;if(!o.played)continue;in+=o.in;rest+=o.rest;bars+=o.bars;leaps+=o.leaps;}
    std::cout<<"ARRIVES build-ups whose bass is louder than the drop's strong strokes "<<loud<<" of "<<builds<<"; the drop's first two bars at "<<(rest>0?in/rest*100:0)<<"% of the six that follow; hook bars with three leaps "<<leaps<<" of "<<bars<<"\n";
    require(builds>20&&loud*10<=builds,"the bass of a build-up stays under the drop");require(rest>0&&in>=rest*.96,"a drop comes in full");require(bars>40&&leaps*20<=bars,"a hook leaps once, and then it walks");
}
static void songHasItsMoment(){
    static constexpr int songs=8;std::vector<Return> made((size_t)(numGenres*songs));std::vector<std::future<void>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[&made,lane]{for(size_t k=(size_t)lane;k<made.size();k+=4)made[k]=lastReturnOf((int)k/songs,(int)k%songs);}));for(auto& w:work)w.get();
    int drops=0,moments=0,hats=0,grounds=0,technos=0;std::string bad;
    for(int g=0;g<numGenres;++g){double bass=0;int n=0;for(int i=0;i<songs;++i){const auto& o=made[(size_t)(g*songs+i)];hats+=o.hats;if(!o.drops)continue;++n;bass+=o.bass;if(g==(int)Genre::techno){++technos;grounds+=o.ground;}if(!isElectronicGenre(g)){++drops;moments+=o.moment;}}
        if(n&&bass/n<(g==(int)Genre::electroHouse?.5:.6))bad+=" "+genres()[(size_t)g]+" "+std::to_string(bass/n)+";";}   // (Electro House goes on to another line after six bars: that is the style)
    std::cout<<"MOMENT the last drop has its own bar in "<<moments<<" of "<<drops<<" songs; the floor moves under "<<grounds<<" of "<<technos<<" Techno riffs; hats struck open and closed "<<hats<<"\n";
    require(hats==0,"a pair of hats is open or closed, in a machine too");require(bad.empty(),"the last drop comes back on the song's bass line:"+bad);
    require(drops>80&&moments*100>=drops*95,"something happens once in the last drop");require(technos>0&&grounds*10>=technos*7,"the floor moves under a Techno riff");
}
// The Latin bass leans into a chord that changes in the middle of the bar: its stroke on the "and" of two has the new root and is still ringing when the chord comes, and beat three is not struck for it.
static void tumbaoLeansIn(){
    std::vector<std::future<std::array<int,4>>> work;for(int i=0;i<8;++i)work.push_back(std::async(std::launch::async,[i]{std::array<int,4> x{};auto p=newProject((int)Genre::latinHouse);generateNewTake(p,Scope::song,0,0,(unsigned)i*7919u+13u);
        for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;const auto h=activeHarmony(p,si);if((type!=Section::main&&type!=Section::drop)||h.chordSteps>8)continue;
            for(int bar=0;bar<p.sections[(size_t)si].bars;++bar){const double b=bar*4+2,at=p.sectionStart(si);const auto now=chordAtBeat(h,at+b+.01);if(now.rootPc==chordAtBeat(h,at+b-.01).rootPc)continue;++x[0];bool leans=false,says=false,three=false;
                for(const auto& n:p.tracks[1].clips[(size_t)si].notes){const bool root=((n.pitch-now.rootPc)%12+12)%12==0;if(root&&n.start>b-.6&&n.start<b-.2&&n.start+n.length>b+.05)leans=true;if(root&&n.start>=b-.1&&n.start<b+1.1)says=true;three=three||std::abs(n.start-b)<.1;}x[1]+=leans;x[2]+=leans||says;x[3]+=three;}}return x;}));
    std::array<int,4> all{};for(auto& w:work){const auto x=w.get();for(size_t k=0;k<4;++k)all[k]+=x[k];}std::cout<<"TUMBAO of "<<all[0]<<" chords that begin on beat three the bass says "<<all[2]<<", leaning into "<<all[1]<<"; beat three struck "<<all[3]<<" times\n";
    require(all[0]>200&&all[2]*100>=all[0]*85&&all[1]*10>=all[0]*7&&all[3]*4<=all[0],"the tumbao leans into the change and leaves beat three");
}
// The singer takes the melody's place, not the rhythm section's: the bass and the snare play the same song with and without, and a part written again alone under the singer is the song's.
static void singerKeepsTheRhythm(){
    std::vector<std::future<std::string>> work;for(int genre:{(int)Genre::soulful,(int)Genre::pianoHouse,(int)Genre::discoHouse,(int)Genre::ninetiesHouse})work.push_back(std::async(std::launch::async,[genre]{
        for(unsigned seed:{13u,7932u}){auto p=newProject(genre),v=p;v.settings.vocalsPresent=true;generateNewTake(p,Scope::song,0,0,seed);generateNewTake(v,Scope::song,0,0,seed);auto on=p;rememberMelody(on);on.settings.vocalsPresent=true;
            for(int ti:{1,5,6}){auto alone=v;generate(alone,Scope::track,ti,0,0);auto turned=on;generate(turned,Scope::track,ti,0,0);
                for(size_t c=0;c<p.tracks[(size_t)ti].clips.size();++c){const auto& was=p.tracks[(size_t)ti].clips[c].notes;if(v.tracks[(size_t)ti].clips[c].notes!=was||alone.tracks[(size_t)ti].clips[c].notes!=was||turned.tracks[(size_t)ti].clips[c].notes!=was)
                    return genres()[(size_t)genre]+" "+std::to_string(seed)+" "+p.tracks[(size_t)ti].name;}}}
        return std::string();}));
    std::string bad;for(auto& w:work)if(const auto x=w.get();!x.empty())bad+=" "+x+";";require(bad.empty(),"the bass and the backbeat are the same with the singer:"+bad);
}
static void congasEverywhere(){
    std::vector<std::future<std::string>> work;for(int genre:{(int)Genre::afroHouse,(int)Genre::latinHouse})for(unsigned seed:{19791u,415627u})work.push_back(std::async(std::launch::async,[genre,seed]{
        const auto song=[&]{auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,seed);return p;}();const auto hits=[](const Project& p,int ti){std::pair<int,int> n;for(const auto& c:p.tracks[(size_t)ti].clips)for(const auto& x:c.notes){++n.first;n.second+=x.velocity;}return n;};
        for(int base:{0,1,126,127}){auto p=song;p.tracks[13].engine.midiNote=base;generate(p,Scope::track,13,0,0);if(hits(p,13)!=hits(song,13))return genres()[(size_t)genre]+" "+std::to_string(seed)+" on note "+std::to_string(base);}
        // (and the tom and the cowbell step back for congas that play, not for a lane that is off)
        auto off=newProject(genre);off.tracks[13].mute=true;generateNewTake(off,Scope::song,0,0,seed);if(hits(off,15).second+hits(off,14).second<hits(song,15).second+hits(song,14).second)return genres()[(size_t)genre]+" "+std::to_string(seed)+" leaves a hole";return std::string();}));
    std::string bad;for(auto& w:work)if(const auto x=w.get();!x.empty())bad+=" "+x+";";require(bad.empty(),"the congas keep their strokes on every note:"+bad);
}
// THE BEND IS THE NOTE'S: whatever happens to the lane, the generated curve comes back the same from the finished melody
static void bendsFollowTheNotes(){
    int lanes=0;for(int genre:{int(Genre::soulful),int(Genre::gospel),int(Genre::chill)})for(unsigned seed=1;seed<=2;++seed){auto p=newProject(genre);p.settings.randomAutomation=false;generate(p,Scope::song,0,0,seed*7919u);
        const auto curve=[](const Project& x){std::vector<std::pair<double,double>> out;for(const auto& c:x.tracks[(size_t)leadTrack].clips)for(const auto& q:c.expression[2].points)out.push_back({q.beat,q.value});return out;};const auto was=curve(p);lanes+=!was.empty();
        for(const auto scope:{Scope::song,Scope::track})for(const bool lost:{true,false}){auto q=p;for(auto& c:q.tracks[(size_t)leadTrack].clips){if(lost)c.expression[2]={};else for(auto& x:c.expression[2].points)x.value=.5+(x.value-.5)*.3;}
            generate(q,scope,leadTrack,0,0);const auto now=curve(q);require(now.size()==was.size(),"a lost or old bend comes back with APPLY");for(size_t i=0;i<now.size();++i)require(std::abs(now[i].first-was[i].first)<1e-9&&std::abs(now[i].second-was[i].second)<1e-9,"the bend is the one of the notes");}}
    require(lanes>=4,"the sung styles bend");
}
// THE UNREPEATED MOMENT, BETWEEN SONGS: not only that the last drop has one, but that it is not the same thing in the same bar from song to song
static void momentsDiffer(){
    std::vector<std::future<void>> work;for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[lane]{for(int genre=lane;genre<numGenres;genre+=4){std::map<int,int> kinds,bars;std::set<std::pair<int,int>> both;int songs=0;
        for(unsigned seed=1;seed<=14;++seed){auto p=newProject(genre);p.settings.randomAutomation=false;generate(p,Scope::song,0,0,seed*9973u+31u);const auto m=lastDropMoment(p);if(m.second<0)continue;++songs;++kinds[m.first];++bars[m.second];both.insert(m);
            if(m.first==10){const int last=sectionOf(p,Section::drop,true);require(strokes(p,4,last,m.second,m.second+1).empty()&&!strokes(p,4,last,m.second+1,m.second+2).empty(),"the kick is out for its bar and back after it");}}
        const auto most=[](const std::map<int,int>& x){int n=0;for(const auto& [k,v]:x)n=std::max(n,v);return n;};const auto name="style "+std::to_string(genre)+": "+std::to_string(songs)+" moments, "+std::to_string(both.size())+" different, most in one bar "+std::to_string(most(bars))+", of one kind "+std::to_string(most(kinds));
        require(songs>=10,name);require((int)both.size()*2>=songs&&most(bars)*2<=songs+1&&most(kinds)*4<=songs*3,"the moments differ between songs, "+name);}}));
    for(auto& w:work)w.get();
}
int main(){try{
    bendsFollowTheNotes();momentsDiffer();
    dropsArriveInFull();songHasItsMoment();singerKeepsTheRhythm();tumbaoLeansIn();congasEverywhere();peoplePlayIt();afroKits();machineTurns();jackinDrops();aloneAsInTheSong();everySongItsOutline();
    Tally all;std::vector<std::future<Tally>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[lane]{Tally t;for(int g=lane;g<numGenres;g+=4)t+=listen(g);return t;}));
    for(auto& w:work)all+=w.get();
    std::cout<<"OPENING the hook speaks in the first four bars of "<<all.opened<<" of "<<all.openings<<" first drops\n"
             <<"RETURN the last drop's piano: "<<all.back/all.returns<<" of the first one's strokes at its opening, "<<all.on/all.returns<<" further on\n"
             <<"SENTENCE the harmony of a later verse has grown in "<<all.grown<<" of "<<all.later<<" songs\n"
             <<"SINGER "<<all.spoken<<" of "<<all.freeBars<<" free bars of the drops hold a phrase, "<<all.sung<<" notes where the voice sings; "<<all.stable<<" of "<<all.parts<<" parts agree\n"
             <<"PHRASES of varied length in "<<all.varied<<" of "<<all.plans<<" verses, "<<all.breaths<<" breathe before the turn, "<<all.renewed<<" of "<<all.pairs<<" later verses are sung otherwise\n"
             <<"INTERLOCK "<<all.crowded/all.grooveBars<<" crowded 16ths a bar with the theme on; CLAVE "<<all.beside/std::max(1.,all.recalled)<<" of a Latin verse lead's attacks beside a stroke; LIFT "<<all.filled<<" of "<<all.lifts<<" fill to the end\n"
             <<"LAST READING "<<all.unsaid/all.bars<<" off-beats a bar over the ceiling in every section; "<<all.over/all.verseBars<<" of the verses' bars over the budget; RHYME "<<all.rhyme/all.rhymed<<"; Latin beside the clave "<<all.rubs/std::max(1.,all.latin)<<"\n"
             <<"HOME the last drop opens on the first one's call in "<<all.whole<<" of "<<all.homes<<" songs; AFRO the rim doubles the conga on "<<all.doubled/std::max(1.,all.rims)<<" of its strokes\n"
             <<"BREATH a driving bass lets go and comes back in "<<all.holes<<" of "<<all.held<<" eighth bars\n";
    require(all.opened>=all.openings*.93,"a drop opens on its hook");
    require(all.back/all.returns>=.6&&all.back>all.on,"the last drop comes home, then goes on");
    require(all.grown*10>=all.later*8,"a later verse grows its harmony");
    require(all.spoken>=all.freeBars*.65&&all.sung==0,"the band answers the singer with its hook");
    require(all.stable==all.parts,"a part written again alone agrees with the song");
    require(all.plans>0&&all.varied==all.plans&&all.breaths==all.plans&&all.renewed==all.pairs,"a singer's phrases vary, breathe and change with the verse");
    require(all.homes>0&&all.whole*100>=all.homes*92,"the last drop opens on the first one's call");
    require(all.doubled<=all.rims*.2,"the Afro rim answers the conga");
    require(all.crowded<=all.grooveBars*.008,"the interlock holds where the theme and the turn are written");
    require(all.unsaid<=all.bars*.03,"the ceiling holds in every section of the finished song");
    require(all.over<=all.verseBars*.06,"the verses keep to their one budget");
    require(all.rhyme>=all.rhymed*.97,"the closing bars of the verses rhyme");
    require(all.latin>0&&all.rubs<=all.latin*.02,"the Latin lead and guitar sit on the clave, in the verses and in the drops");
    require(all.recalled>0&&all.beside<=all.recalled*.08,"the Latin lead's recalls sit on the clave");
    require(all.lifts>0&&all.filled*10>=all.lifts*9,"a lift that keeps its drums goes on filling to the end");
    require(all.holes*10>=all.held*9,"a driving bass lets go before the phrase turns");
    std::cout<<"Composition checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
