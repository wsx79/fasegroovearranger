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
// a song with nothing written on it: the readings are checked on bars anyone can count
static Project blank(int genre){auto p=newProject(genre);generateNewTake(p,Scope::song,0,0,5);p.settings.vocalsPresent=false;for(auto& t:p.tracks)for(auto& c:t.clips)c.notes.clear();return p;}
static int sectionLike(const Project& p,Section type){for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==type)return i;return -1;}
static bool sameSong(const Project& a,const Project& b){return sameNotes(a,b)&&a.settings.seed==b.settings.seed&&a.settings.key==b.settings.key&&a.sections.size()==b.sections.size();}
static void readings(){
    // two identical attacks with opposite lengths are two opposite silences
    auto p=blank(2);const int drop=sectionLike(p,Section::drop);const int bars=p.sections[(size_t)drop].bars;auto longer=p,shorter=p;
    for(int b=0;b<bars;++b)for(int q:{57,60,64}){longer.tracks[0].clips[(size_t)drop].notes.push_back({b*4.,3.9,q,90,0});shorter.tracks[0].clips[(size_t)drop].notes.push_back({b*4.,.25,q,90,0});}
    const auto held=compSpace(longer,drop),struck=compSpace(shorter,drop);
    require(held.attackHoles==struck.attackHoles&&held.strokes==struck.strokes,"a held and a short chord attack alike");require(held.silence<.1&&struck.silence>.85,"and leave opposite silences");
    // the melody's register is a third reading: the same silence, under the tune or on it
    for(auto* song:{&longer,&shorter})for(int b=0;b<bars;++b)song->tracks[leadTrack].clips[(size_t)drop].notes.push_back({b*4.+1,2,76,90,0});auto over=longer;for(auto& n:over.tracks[0].clips[(size_t)drop].notes)n.pitch+=12;
    require(compSpace(longer,drop).covered==0&&compSpace(over,drop).covered>.9&&std::abs(compSpace(over,drop).silence-held.silence)<1e-9,"a chord in the tune's register covers it");
    // a suspension resolves by step, a collision stays; both are the same semitone
    auto rub=blank(10);const int at=sectionLike(rub,Section::drop);auto stay=rub;const auto put=[&](Project& s,int ti,double from,double len,int q){s.tracks[(size_t)ti].clips[(size_t)at].notes.push_back({from,len,q,90,0});};
    put(rub,0,0,4,64);put(rub,leadTrack,0,1,65);put(rub,leadTrack,1,2,67);put(stay,0,0,4,64);put(stay,leadTrack,0,3,65);
    const auto sung=voiceClashes(rub),stuck=voiceClashes(stay);require(sung.expressive==1&&sung.persistent==0,"a delay that resolves by step is expression");require(stuck.persistent==1&&stuck.expressive==0&&stuck.longest>2.9,"one that stays is a collision");
    // a voice struck earlier and still held is heard: the lead comes in against it two beats later
    auto late=blank(10);put(late,0,0,4,64);put(late,leadTrack,2,2,65);require(voiceClashes(late).persistent==1,"voices struck earlier are still sounding");
    // a drop with fewer notes than its verse still lands: silence, kick, bass and harmony speak
    auto spare=blank(13);const int first=sectionLike(spare,Section::drop),verse=sectionLike(spare,Section::main);require(first>0&&verse>=0,"a form with a verse and a drop");const int size=spare.sections[(size_t)first].bars;
    for(int b=0;b<spare.sections[(size_t)verse].bars;++b)for(int k=0;k<8;++k)spare.tracks[0].clips[(size_t)verse].notes.push_back({b*4.+k*.5,.2,60,80,0});
    for(int b=0;b<size;++b)for(int k=0;k<4;++k){spare.tracks[4].clips[(size_t)first].notes.push_back({b*4.+k,.2,36,110,0});if(k==0)spare.tracks[1].clips[(size_t)first].notes.push_back({b*4.,.5,36,100,0});}
    const auto lift=dropLift(spare);require(lift.present&&lift.attacks<.5&&lift.kick>.9&&lift.pause>.9&&lift.bass>.7,"a bare drop lands without more notes");
    // distance is on the whole form: another first or last drop, another key
    auto song=newProject(2);int last=-1;for(unsigned k=1;k<=12;++k){generateNewTake(song,Scope::song,0,0,k*7717u);last=-1;for(int i=0;i<(int)song.sections.size();++i)if(song.sections[(size_t)i].type==Section::drop)last=i;if(last>sectionLike(song,Section::drop))break;}const auto print=songPrint(song);auto later=song;require(last>sectionLike(song,Section::drop),"a form with two drops");
    for(int ti:{0,3,leadTrack})later.tracks[(size_t)ti].clips[(size_t)last].notes.clear();require(songDistance(print,songPrint(later))>.005,"another last drop is another song");
    auto higher=song;higher.settings.key=(higher.settings.key+3)%12;for(int ti:{0,1,2,3,leadTrack})for(auto& c:higher.tracks[(size_t)ti].clips)for(auto& n:c.notes)n.pitch+=3;
    require(songDistance(print,songPrint(higher))<.08,"the same song in another key is the same song");
    // three forms of hook, all met among the genres
    std::array<int,SongReview::hookForms> forms{};for(int g=0;g<numGenres;++g)for(unsigned k=1;k<=2;++k){auto q=newProject(g);generateNewTake(q,Scope::song,0,0,k*7717u);++forms[(size_t)reviewSong(q).hookForm];}
    for(int n:forms)require(n>=3,"riffs, open phrases and sung lines are all written");
}
static void drafts(){
    // the plugins' states stay with the open project while the song is written, and pass to the song that replaces it
    auto open=newProject(4);generateNewTake(open,Scope::song,0,0,31);const std::string big(3000000,'x');open.tracks[0].instrumentState=big;open.masterEffects.instrumentState="m";
    auto draft=songDraft(open);require(open.tracks[0].instrumentState==big&&open.masterEffects.instrumentState=="m","the open project keeps its plugin states");require(draft.tracks[0].instrumentState.empty()&&sameSong(draft,open),"the copy has the music and not the states");
    const auto untouched=draft;std::atomic<bool> stop{true};require(composeSong(draft,5,{},songCandidates,nullptr,&stop)==0&&sameSong(draft,untouched),"a stopped choice leaves the project as it was");
    SongChoice seen;const auto seed=composeSong(draft,5,{},songCandidates,&seen);require(seed!=0&&(int)seen.entries.size()==songCandidates&&seen.entries[0].seed==seed,"every version is reported, the kept one first");
    // the runner-up is a song of its own, written again from its seed
    auto second=untouched;generateNewTake(second,Scope::song,0,0,seen.entries[1].seed);require(!sameNotes(second,draft)&&std::abs(reviewSong(second).score-seen.entries[1].review.score)<1e-9,"the runner-up comes back from its seed");
    // the replay is the same whatever was written before on the draft: same project, same seed, same history
    auto again=untouched;require(composeSong(again,5)==seed&&sameNotes(again,draft),"the same press writes the same song");
    // a song close to one just heard gives way
    std::vector<SongPrint> heard{seen.entries[0].print};auto other=untouched;require(composeSong(other,5,heard)!=seed,"the song just heard is not offered again");
    adoptPluginStates(draft,open);require(draft.tracks[0].instrumentState==big&&draft.masterEffects.instrumentState=="m"&&open.tracks[0].instrumentState.empty(),"the new song takes the states over");
}
int main(){try{
    readings();drafts();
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
