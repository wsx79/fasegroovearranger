// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/core/SongChoice.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace fga;
static void require(bool b,const std::string& s){if(!b)throw std::runtime_error(s);}
static bool sameNotes(const Project& a,const Project& b){
    if(a.tracks.size()!=b.tracks.size()||a.sections.size()!=b.sections.size())return false;
    for(size_t t=0;t<a.tracks.size();++t){if(a.tracks[t].clips.size()!=b.tracks[t].clips.size())return false;for(size_t c=0;c<a.tracks[t].clips.size();++c)if(!(a.tracks[t].clips[c].notes==b.tracks[t].clips[c].notes))return false;}
    return true;
}
int main(){try{
    double chosen=0,plain=0,chosenNear=0,plainNear=0;int chosenFaults=0,songs=0;
    for(int genre=0;genre<numGenres;++genre){
        auto start=newProject(genre);start.settings.randomAutomation=false;
        // the chosen song is an ordinary song: the seed it returns writes it again, note for note, and the choice repeats itself
        if(genre%4==0){auto a=start,b=start,again=start;const auto seed=composeSong(a,4242);require(composeSong(b,4242)==seed&&sameNotes(a,b),"the choice repeats itself");
            generateNewTake(again,Scope::song,0,0,seed);require(sameNotes(a,again),"the chosen seed writes the chosen song");
            // APPLY on a chosen song changes nothing
            auto applied=a;generate(applied,Scope::song,0,0,0);require(sameNotes(a,applied),"APPLY keeps the chosen song");
            // a locked part is never rewritten by the choice
            auto locked=a;locked.tracks[1].locked=true;const auto bass=locked.tracks[1].clips;composeSong(locked,99);
            size_t kept=0;for(const auto& c:bass)kept+=std::any_of(locked.tracks[1].clips.begin(),locked.tracks[1].clips.end(),[&](const Clip& x){return x.notes==c.notes;});require(kept==bass.size(),"a locked bass keeps its notes");}
        // five songs in a row, chosen and plain
        for(int mode=0;mode<2;++mode){auto p=start;std::vector<SongPrint> seen;for(unsigned k=1;k<=5;++k){if(mode)composeSong(p,k*7717u,seen);else generateNewTake(p,Scope::song,0,0,k*7717u);
                const auto review=reviewSong(p);const auto print=songPrint(p);require(print.valid&&songDistance(print,print)<1e-9,"a song is at no distance from itself");double near=1;for(const auto& old:seen)near=std::min(near,songDistance(old,print));
                (mode?chosen:plain)+=review.score;if(!seen.empty())(mode?chosenNear:plainNear)+=near;if(mode){chosenFaults+=review.faults;++songs;}seen.push_back(print);}}
    }
    std::cout<<"CHOICE score "<<plain/songs<<" -> "<<chosen/songs<<" nearest "<<plainNear/(songs*.8)<<" -> "<<chosenNear/(songs*.8)<<" faults "<<chosenFaults<<" of "<<songs<<"\n";
    require(chosen>plain+.02*songs,"the choice keeps better songs");require(chosenNear>plainNear,"the choice keeps songs further apart");require(chosenFaults*50<=songs,"a faulty song is left aside");
    // WHAT THE CHOICE COSTS: songCandidates songs written and read, a few at a time: never more than that many songs one after the other
    {using clock=std::chrono::steady_clock;const auto ms=[](clock::time_point a){return std::chrono::duration<double,std::milli>(clock::now()-a).count();};double one=0,choice=0;
     for(int genre:{0,4,10,15}){auto p=newProject(genre),q=p;const auto a=clock::now();for(unsigned k=1;k<=3;++k)generateNewTake(p,Scope::song,0,0,k*991u);one+=ms(a)/3;const auto b=clock::now();composeSong(q,991);choice+=ms(b);}
     std::cout<<"COST one song "<<one/4<<" ms, GENERATE "<<choice/4<<" ms for "<<songCandidates<<" versions\n";require(choice<=one*songCandidates*1.6+400,"GENERATE costs no more than the versions it writes");}
    // ONE IDEA THROUGH THE SONG: outside Afro and Latin the hook's rhythm is met in the band away from the drops
    double theme=0;int n=0;for(int genre=0;genre<numGenres;++genre){for(unsigned seed=1;seed<=3;++seed){auto p=newProject(genre);generate(p,Scope::song,0,0,seed*7717u);theme+=reviewSong(p).value[SongReview::theme];++n;}}
    std::cout<<"THEME "<<theme/n<<"\n";require(theme/n>=.75,"the hook goes round the band");
    std::cout<<"Song choice checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
