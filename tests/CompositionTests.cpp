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
    int stable=0,parts=0;                            // under a singer: parts written again alone, and those that come back the same
    void operator+=(const Tally& o){openings+=o.openings;opened+=o.opened;back+=o.back;on+=o.on;returns+=o.returns;later+=o.later;grown+=o.grown;freeBars+=o.freeBars;sung+=o.sung;spoken+=o.spoken;holes+=o.holes;held+=o.held;stable+=o.stable;parts+=o.parts;plans+=o.plans;varied+=o.varied;breaths+=o.breaths;renewed+=o.renewed;pairs+=o.pairs;}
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
        if(seed<=2)for(int ti:{0,3})if(genre==latinHouseGenre||genre==afroHouseGenre){auto again=p;generate(again,Scope::track,ti,0,0);++t.parts;bool same=true;for(size_t c=0;c<p.tracks[(size_t)ti].clips.size();++c)same=same&&again.tracks[(size_t)ti].clips[c].notes==p.tracks[(size_t)ti].clips[c].notes;t.stable+=same;}
        if(seed<=2)for(int ti:{0,1,3,leadTrack}){auto again=v;generate(again,Scope::track,ti,0,0);++t.parts;bool same=true;for(size_t c=0;c<v.tracks[(size_t)ti].clips.size();++c)same=same&&again.tracks[(size_t)ti].clips[c].notes==v.tracks[(size_t)ti].clips[c].notes;t.stable+=same;}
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
             <<"BREATH a driving bass lets go and comes back in "<<all.holes<<" of "<<all.held<<" eighth bars\n";
    require(all.opened>=all.openings*.93,"a drop opens on its hook");
    require(all.back/all.returns>=.6&&all.back>all.on,"the last drop comes home, then goes on");
    require(all.grown*10>=all.later*6,"a later verse grows its harmony");
    require(all.spoken>=all.freeBars*.65&&all.sung==0,"the band answers the singer with its hook");
    require(all.stable==all.parts,"a part written again alone agrees with the song");
    require(all.plans>0&&all.varied==all.plans&&all.breaths==all.plans&&all.renewed==all.pairs,"a singer's phrases vary, breathe and change with the verse");
    require(all.holes*10>=all.held*7,"a driving bass lets go before the phrase turns");
    std::cout<<"Composition checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
