// FaseGroove Arranger
// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// THE COMPOSITION, measured: what a listener should find in any song, on many songs of every style. Each line prints its figure, so a
// change that weakens one of them is seen before it is heard.
#include "../Source/core/SongChoice.h"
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
    int afro=0,leaning=0,ghosts=0;double rims=0,doubled=0;                   // Afro: songs with a clap in the drop, on the three-three-two, on two and four with soft strokes between
    double grooveBars=0,crowded=0;                   // bars of verses and drops, and their odd 16ths where more melodic parts attack than the style allows
    double recalled=0,beside=0;                      // Latin: the lead's attacks outside the drops, and those a 16th beside a stroke of the clave
    int lifts=0,filled=0;                            // the lifts that keep their own drums: those whose last quarter plays the shaker or the hat at least as often as the third
    int stable=0,parts=0;                            // under a singer: parts written again alone, and those that come back the same
    void operator+=(const Tally& o){homes+=o.homes;whole+=o.whole;afro+=o.afro;leaning+=o.leaning;ghosts+=o.ghosts;rims+=o.rims;doubled+=o.doubled;grooveBars+=o.grooveBars;crowded+=o.crowded;recalled+=o.recalled;beside+=o.beside;lifts+=o.lifts;filled+=o.filled;openings+=o.openings;opened+=o.opened;back+=o.back;on+=o.on;returns+=o.returns;later+=o.later;grown+=o.grown;freeBars+=o.freeBars;sung+=o.sung;spoken+=o.spoken;holes+=o.holes;held+=o.held;stable+=o.stable;parts+=o.parts;plans+=o.plans;varied+=o.varied;breaths+=o.breaths;renewed+=o.renewed;pairs+=o.pairs;}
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
         if(genre==afroHouseGenre&&first>=0){std::map<long,int> strong,soft;const auto& clap=p.tracks[6].clips[(size_t)first].notes;int top=0;for(const auto& n:clap)top=std::max(top,n.velocity);for(const auto& n:clap)++(n.velocity*10>=top*7?strong:soft)[stepOf(n.start)%16];
            {const auto rim=strokes(p,7,first,0,p.sections[(size_t)first].bars),conga=strokes(p,13,first,0,p.sections[(size_t)first].bars);for(long k:rim){++t.rims;t.doubled+=conga.count(k);}}   // the rim, and its strokes that double the conga
            if(top){++t.afro;t.leaning+=strong[3]>0&&strong[6]>0&&!strong[4];t.ghosts+=strong[4]>0&&strong[12]>0&&soft[7]>0;}}}
        // the finished parts, theme and turns included, keep the style's interlock
        for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];const size_t room=isAfroLatinGenre(genre)?3:2;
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
int main(){try{
    Tally all;std::vector<std::future<Tally>> work;
    for(int lane=0;lane<4;++lane)work.push_back(std::async(std::launch::async,[lane]{Tally t;for(int g=lane;g<numGenres;g+=4)t+=listen(g);return t;}));
    for(auto& w:work)all+=w.get();
    std::cout<<"OPENING the hook speaks in the first four bars of "<<all.opened<<" of "<<all.openings<<" first drops\n"
             <<"RETURN the last drop's piano: "<<all.back/all.returns<<" of the first one's strokes at its opening, "<<all.on/all.returns<<" further on\n"
             <<"SENTENCE the harmony of a later verse has grown in "<<all.grown<<" of "<<all.later<<" songs\n"
             <<"SINGER "<<all.spoken<<" of "<<all.freeBars<<" free bars of the drops hold a phrase, "<<all.sung<<" notes where the voice sings; "<<all.stable<<" of "<<all.parts<<" parts agree\n"
             <<"PHRASES of varied length in "<<all.varied<<" of "<<all.plans<<" verses, "<<all.breaths<<" breathe before the turn, "<<all.renewed<<" of "<<all.pairs<<" later verses are sung otherwise\n"
             <<"INTERLOCK "<<all.crowded/all.grooveBars<<" crowded 16ths a bar with the theme on; CLAVE "<<all.beside/std::max(1.,all.recalled)<<" of a Latin verse lead's attacks beside a stroke; LIFT "<<all.filled<<" of "<<all.lifts<<" fill to the end\n"
             <<"HOME the last drop opens on the first one's call in "<<all.whole<<" of "<<all.homes<<" songs; AFRO CLAP "<<all.leaning<<" on the three-three-two, "<<all.ghosts<<" on two and four with ghosts, of "<<all.afro<<"; the rim doubles the conga on "<<all.doubled/std::max(1.,all.rims)<<" of its strokes\n"
             <<"BREATH a driving bass lets go and comes back in "<<all.holes<<" of "<<all.held<<" eighth bars\n";
    require(all.opened>=all.openings*.93,"a drop opens on its hook");
    require(all.back/all.returns>=.6&&all.back>all.on,"the last drop comes home, then goes on");
    require(all.grown*10>=all.later*6,"a later verse grows its harmony");
    require(all.spoken>=all.freeBars*.65&&all.sung==0,"the band answers the singer with its hook");
    require(all.stable==all.parts,"a part written again alone agrees with the song");
    require(all.plans>0&&all.varied==all.plans&&all.breaths==all.plans&&all.renewed==all.pairs,"a singer's phrases vary, breathe and change with the verse");
    require(all.homes>0&&all.whole*100>=all.homes*92,"the last drop opens on the first one's call");
    require(all.doubled<=all.rims*.2,"the Afro rim answers the conga");
    require(all.leaning>0&&all.ghosts>0,"the Afro clap leans on the figures of the style");
    require(all.crowded<=all.grooveBars*.008,"the interlock holds where the theme and the turn are written");
    require(all.recalled>0&&all.beside<=all.recalled*.08,"the Latin lead's recalls sit on the clave");
    require(all.lifts>0&&all.filled*10>=all.lifts*9,"a lift that keeps its drums goes on filling to the end");
    require(all.holes*10>=all.held*7,"a driving bass lets go before the phrase turns");
    std::cout<<"Composition checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
