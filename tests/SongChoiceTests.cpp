// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/core/SongChoice.h"
#include "../Source/core/ElectronicStyles.h"
#include "BandProject.h"
#include "../ThirdParty/fasegroovepiano/Source/engine/GrooveEngine.h"
#include <algorithm>
#include <chrono>
#include <future>
#include <cmath>
#include <iostream>
#include <map>
#include <thread>
#include <mutex>
#include <atomic>
#include <array>
#include <set>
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
// THE HOOK IS LOOKED FOR WHERE IT IS PLAYED, and what is missing is told apart from what waits, what another part plays and what the project keeps
static void motifs(){
    const auto lead=[](Project& p,int drop,int bar,std::initializer_list<std::pair<double,int>> notes,int ti=leadTrack){for(const auto& n:notes)p.tracks[(size_t)ti].clips[(size_t)drop].notes.push_back({bar*4.+n.first,.4,n.second,96,0});};
    const std::initializer_list<std::pair<double,int>> tune{{0,72},{1.5,75},{2.5,79},{4,77}},cell{{0,72},{1.5,75},{3,72}};
    for(int bar:{0,2,5}){auto p=blank(0);const int drop=sectionLike(p,Section::drop);lead(p,drop,bar,tune);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.hookBar==bar&&r.hookTrack==leadTrack&&r.value[SongReview::tune]>0,"a tune is a tune from any bar of the drop");}
    {auto p=blank(0);const auto r=reviewSong(p);require(r.fault[SongReview::noHook]&&r.cause[SongReview::noHook]==SongReview::written&&r.hookTrack<0&&r.leadNotes==0,"a drop with nothing to sing has no hook");
     p.tracks[leadTrack].locked=true;const auto kept=reviewSong(p);require(kept.fault[SongReview::noHook]&&kept.cause[SongReview::noHook]==SongReview::imposed&&kept.faults==r.faults-1,"an empty lead kept by a lock is not the version's fault");}
    {auto once=blank(0);const int drop=sectionLike(once,Section::drop);auto back=once;lead(once,drop,2,cell);lead(back,drop,2,cell);lead(back,drop,6,cell);require(reviewSong(once).fault[SongReview::noHook]&&!reviewSong(back).fault[SongReview::noHook]&&reviewSong(back).hookBar==2,"three notes are a riff when they come back");}
    {auto p=blank(0);const int drop=sectionLike(p,Section::drop);lead(p,drop,0,tune,0);require(reviewSong(p).fault[SongReview::noHook],"four chords are not a tune");lead(p,drop,4,tune,0);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.hookTrack==0,"the piano may say the hook");}
    // WHO CARRIES THE TUNE: the three players are read on one scale
    {const std::initializer_list<std::pair<double,int>> rise{{0,72},{1.5,75},{2.5,79}},fall{{0,79},{1.5,75},{2.5,72}},knock{{0,76},{.25,76},{.5,76},{.75,76}};const auto drop=[](const Project& p){return sectionLike(p,Section::drop);};
     // four strokes on one note do not take the theme from a riff the piano is playing, and the riff keeps its marks
     {auto p=blank(1);const int d=drop(p);lead(p,d,0,rise,0);lead(p,d,4,rise,0);const auto plain=reviewSong(p);lead(p,d,0,knock);const auto r=reviewSong(p);require(plain.hookTrack==0&&r.hookTrack==0&&r.value[SongReview::tune]==plain.value[SongReview::tune],"a knocking lead does not hide the piano's riff");}
     // while a lead that sings takes it back
     {auto p=blank(1);const int d=drop(p);for(int b:{0,4}){lead(p,d,b,rise,0);lead(p,d,b,tune);}require(reviewSong(p).hookTrack==leadTrack,"a lead that sings carries the tune");}
     // and an insistent note is a hook where the style is made of them
     {auto p=blank(13);const int d=drop(p);for(int b=0;b<8;b+=2)lead(p,d,b,{{0,76},{.75,76},{1.5,76},{2.5,76}});const auto r=reviewSong(p);require(r.hookTrack==leadTrack&&!r.fault[SongReview::noHook],"a machine's riff may stay on its note");}
     // a phrase comes back after its own length, whoever plays it
     for(int ti:{(int)leadTrack,0,3})for(int after:{2,3,4,8}){auto p=blank(1);const int d=drop(p);lead(p,d,0,rise,ti);lead(p,d,after,rise,ti);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.hookTrack==ti&&r.hookBar==0,"a figure is recognised when it comes back, on any instrument");}
     // the same strokes upside down are not a return
     {auto p=blank(1);const int d=drop(p);lead(p,d,0,rise);lead(p,d,2,fall);require(reviewSong(p).fault[SongReview::noHook],"an upside-down outline is not the figure again");}
     // the theme may change hands in the last drop
     {auto p=blank(1);p.sections={{Section::main,8,"Main"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop"}};p.normalise();lead(p,1,0,rise,0);lead(p,3,0,rise,3);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.hookTrack==0,"a theme that changes instrument is the same theme");}
     // passed to another player it is a return, an answer or a third voice, and they are not worth the same; a riff on its rhythm is the riff whatever its notes
     {const std::initializer_list<std::pair<double,int>> other{{.5,75},{1.,72},{2.,75},{3.25,72}},hit{{0,72},{.75,72},{1.5,72},{2.5,75}},turned{{0,75},{.75,75},{1.5,75},{2.5,72}};
      const auto passed=[&](const std::initializer_list<std::pair<double,int>>& call,const std::initializer_list<std::pair<double,int>>& back,int ti){auto p=blank(1);p.sections={{Section::main,8,"Main"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop"}};p.normalise();lead(p,1,0,call);lead(p,1,4,call);lead(p,3,0,back,ti);return reviewSong(p).value[SongReview::development];};
      for(int ti:{(int)leadTrack,0,3}){const double same=passed(rise,rise,ti),answer=passed(rise,fall,ti),third=passed(rise,other,ti);require(same>answer+.1&&answer>third+.1,"a return, an answer and a third voice are told apart");
        require(std::abs(passed(hit,hit,ti)-passed(hit,turned,ti))<1e-9&&passed(hit,hit,ti)>passed(hit,other,ti)+.2,"a rhythmic riff is known by its strokes");}}
     // chords that come back are an accompaniment, whether their top stays or follows the harmony
     {auto still=blank(1);const int d=drop(still);auto moving=still;const auto h=activeHarmony(moving,d);const double from=moving.sectionStart(d);for(int b=0;b<16;++b)for(double k:{0.,1.5,2.5}){const int root=60+chordAtBeat(h,from+b*4.+k+.01).rootPc;for(int q:{0,4,7}){still.tracks[0].clips[(size_t)d].notes.push_back({b*4.+k,.4,60+q,90,0});moving.tracks[0].clips[(size_t)d].notes.push_back({b*4.+k,.4,root+q,90,0});}}
      require(reviewSong(still).fault[SongReview::noHook]&&reviewSong(moving).fault[SongReview::noHook],"an accompaniment is not promoted to a tune");}}
    // THE LAST ANSWER IS HEARD: the lead of the last drop held on one note past its first two bars
    for(unsigned seed:{19791u,415627u}){auto p=samples::band(1);generateNewTake(p,Scope::song,0,0,seed);auto flat=p;int last=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::drop)last=i;for(auto& n:flat.tracks[leadTrack].clips[(size_t)last].notes)if(n.start>=8)n.pitch=76;
        require(reviewSong(flat).value[SongReview::development]<reviewSong(p).value[SongReview::development]-.1,"an answer gone flat is heard in the development");}
    // and a tune said again as it was is no fault when the rhythm section changes under it
    {auto p=blank(1);p.sections={{Section::main,8,"Main"},{Section::drop,16,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,16,"Drop"}};p.normalise();for(int si:{1,3})for(int b=0;b<16;b+=2)lead(p,si,b,tune);auto renewed=p;for(int b=0;b<16;++b)for(double k:{0.,1.,2.5})for(int si:{1,3}){p.tracks[1].clips[(size_t)si].notes.push_back({b*4.+k,.4,36,100,0});renewed.tracks[1].clips[(size_t)si].notes.push_back({b*4.+k+(si==3&&k>0?.25:0.),.4,36,100,0});}
     require(reviewSong(renewed).value[SongReview::development]>reviewSong(p).value[SongReview::development]&&reviewSong(renewed).value[SongReview::development]>.9,"a tune may come back as it was over a renewed groove");}
    // A SINGER'S PAUSE KEEPS THE RIFF WHOLE: in a machine's drop the free bars hold a figure, not its downbeat
    for(unsigned seed:{70394475u,70656853u,3241510119u}){auto p=samples::band(13);p.settings.vocalsPresent=true;p.settings.vocalPhrase=4;generateNewTake(p,Scope::song,0,0,seed);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.leadNotes>=2*p.sections[(size_t)sectionLike(p,Section::drop)].bars/3&&r.value[SongReview::tune]>.4,"the riff is heard in the singer's pauses");}
    // THE LAST DROP DOES NOT START WITH A PLAYER LESS than the first had: the guitar is there within its first eight bars (a club drop may strip
    // itself on purpose for the first four, and everybody comes back together)
    {int worse=0,all=0;for(int g:{0,1,3,7,10,11})for(bool voice:{false,true}){auto p=samples::band(g);p.settings.vocalsPresent=voice;p.settings.vocalPhrase=4;generateNewTake(p,Scope::song,0,0,19791);int first=-1,last=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::drop){if(first<0)first=i;last=i;}const auto early=[&](int si){for(const auto& n:p.tracks[3].clips[(size_t)si].notes)if(!n.articulationKey&&n.start<32)return true;return false;};if(last>first&&early(first)){++all;worse+=!early(last);}}
     require(all>=8&&worse==0,"the last drop opens with the whole band");}
    // with a singer the lead's bars are the ones left to it: the phrase waits for them, and goes on after the next words
    {auto p=blank(0);p.settings.vocalsPresent=true;p.settings.vocalPhrase=0;const int drop=sectionLike(p,Section::drop);lead(p,drop,2,tune);const auto r=reviewSong(p);require(!r.fault[SongReview::noHook]&&r.leadRoom==2&&r.hookBar==2,"the singer's bars are not the lead's silence");}
    int hooks=0,all=0;for(int g=0;g<numGenres;++g)for(int phrase:{0,4}){auto p=samples::band(g);p.settings.vocalsPresent=true;p.settings.vocalPhrase=phrase;SongChoice seen;std::vector<SongPrint> heard;rememberOpenSong(heard,p);composeSong(p,19791,heard,3,&seen);for(const auto& e:seen.entries){++all;hooks+=!e.review.fault[SongReview::noHook];}
        require(!seen.entries[0].review.fault[SongReview::noHook]&&seen.entries[0].review.value[SongReview::tune]>.2,"with a singer the kept song has its hook");}
    std::cout<<"SINGER hooks heard "<<hooks<<" of "<<all<<"\n";require(hooks*20>=all*19,"with a singer the hook is still heard");
    // the theme is more than its rhythm: the same strokes on an upside-down outline recall it less, and a stab is its rhythm alone
    const auto theme=[&](int genre,int flat){auto p=blank(genre);const int drop=sectionLike(p,Section::drop);lead(p,drop,0,tune);lead(p,drop,1,tune);for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type!=Section::drop)for(const auto& n:tune)if(n.first<4)p.tracks[0].clips[(size_t)si].notes.push_back({n.first,.4,flat?132-n.second:n.second-12,90,0});return reviewSong(p).value[SongReview::theme];};
    require(theme(1,0)>.99&&theme(1,1)<theme(1,0)-.1,"another outline on the same strokes is not the same theme");require(theme(13,1)>.99,"a machine's stab is its rhythm");
    // a late change of the last drop is heard, in the review and in the distance
    {auto p=blank(7);p.sections={{Section::main,16,"Main"},{Section::drop,24,"Drop"},{Section::breakdown,8,"Break"},{Section::drop,24,"Drop"}};p.normalise();require(p.sections[3].bars==24,"the form is the one asked for");
     for(int si:{1,3})for(int b=0;b<24;++b)for(int ti:{0,1,3,leadTrack})for(double k:{0.,1.5,3.})p.tracks[(size_t)ti].clips[(size_t)si].notes.push_back({b*4.+k,.4,ti==1?40:64+int(k*2),90,0});
     auto late=p;for(int ti:{0,1,3})for(auto& n:late.tracks[(size_t)ti].clips[3].notes)if(n.start>=32)n.start+=.5;auto cadence=p;for(int ti:{0,1,3})for(auto& n:cadence.tracks[(size_t)ti].clips[3].notes)if(n.start>=80)n.start+=.5;
     const auto same=songPrint(p);require(reviewSong(late).value[SongReview::development]>reviewSong(p).value[SongReview::development]&&reviewSong(cadence).value[SongReview::development]>reviewSong(p).value[SongReview::development],"a drop may change after its opening");
     require(songDistance(same,songPrint(late))>0&&songDistance(same,songPrint(cadence))>0,"and the distance hears it");}
}
// THE BAND SHARES THE TUNE, on whole songs: who asks again at the fifth bar, how the lead moves, how the accents stand and whether an answer is heard.
static void exchange(){
    struct Hit{double at,end;int low,high,level;};using Part=std::map<long,Hit>;
    const auto part=[](const Project& p,int ti,int si){Part out;const double a=p.sectionStart(si),b=a+p.sections[(size_t)si].bars*4.;const auto& t=p.tracks[(size_t)ti];for(size_t ci=0;ci<t.clips.size();++ci){const double o=p.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const double x=o+n.start;if(n.articulationKey||n.velocity<45||x<a-.06||x>=b-.06)continue;const long k=(long)std::floor((x-a)*4+.35);auto [e,fresh]=out.insert({k,{x-a,x-a+n.length,n.pitch,n.pitch,n.velocity}});if(!fresh){e->second.low=std::min(e->second.low,n.pitch);e->second.high=std::max(e->second.high,n.pitch);e->second.level=std::max(e->second.level,n.velocity);e->second.end=std::max(e->second.end,x-a+n.length);}}}return out;};
    int songs=0,handed=0,kept=0,wide=0,replies=0,covered=0,sunk=0;double spread=0;int parts=0;double late=0;int leaned=0;std::array<double,2> climb{};int climbs=0;
    const auto rise=[&](const Project& p,int last){const auto line=part(p,leadTrack,last);const long bars=p.sections[(size_t)last].bars,from=bars/8*64;std::array<double,2> sum{};std::array<int,2> n{};for(const auto& e:line){const int k=e.first<64?0:e.first>=from&&e.first<from+std::max(4L,bars/16*4)*16?1:-1;if(k>=0){sum[(size_t)k]+=e.second.high;++n[(size_t)k];}}if(n[0]&&n[1])for(size_t k:{0,1})climb[k]+=sum[k]/n[k];++climbs;};
    for(int g:{0,1,3,8,10,11,13,14})for(unsigned seed:{19791u,415627u,8263917u,5748931u}){auto p=samples::band(g);p.settings.vocalsPresent=false;generateNewTake(p,Scope::song,0,0,seed);std::vector<int> drops;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::drop)drops.push_back(i);
        const int first=drops.front(),last=drops.back();const auto tune=part(p,leadTrack,first);const bool machine=isElectronicGenre(g);
        const auto count=[](const Part& l,long a,long b){return (int)std::distance(l.lower_bound(a),l.lower_bound(b));};
        if(!machine&&p.sections[(size_t)first].bars>=16){++songs;if(count(tune,64,79)>=2)++kept;else{std::set<long> head;for(const auto& e:tune)if(e.first<14)head.insert(e.first);int most=0;for(int ti:{0,3}){const auto other=part(p,ti,first);int said=0;for(long k:head)said+=(int)other.count(64+k);most=std::max(most,said);}
                handed+=most*3>=(int)head.size()*2&&count(tune,79,96)>0;}}
        for(int si:drops){const auto line=part(p,leadTrack,si);const Hit* was=nullptr;for(const auto& e:line){if(was&&e.second.at-was->at<=2.05)wide+=std::abs(e.second.high-was->high)>12;sunk+=machine&&e.second.low<48;was=&e.second;}
            if(machine)continue;const auto keys=part(p,0,si),guitar=part(p,3,si);
            for(const auto& e:keys){if(e.second.high-e.second.low<3||count(line,e.first-1,e.first+2))continue;++replies;for(long d:{0,1,-1})if(const auto q=guitar.find(e.first+d);q!=guitar.end()){covered+=q->second.high>=e.second.high-1&&q->second.low<=e.second.high+4;break;}}
            if(keys.size()>=8){double mean=0,sum=0;for(const auto& e:keys)mean+=e.second.level;mean/=(double)keys.size();for(const auto& e:keys)sum+=(e.second.level-mean)*(e.second.level-mean);spread+=std::sqrt(sum/(double)keys.size());++parts;}}
        if(g==10)for(const auto& e:tune)if(e.first%2==0){late+=e.second.at-e.first/4.;++leaned;}
        if(g==1||g==11)rise(p,last);}
    require(handed>=songs/5&&kept>=songs/4&&handed+kept==songs,"the hook's second question goes round the band ("+std::to_string(handed)+" handed, "+std::to_string(kept)+" kept of "+std::to_string(songs)+")");
    require(wide<=2,"the lead keeps its phrase in one register ("+std::to_string(wide)+")");require(sunk==0,"a machine's lead stays above the bass");
    require(replies>200&&covered*100<=replies*8,"an answer of the keys is heard past the guitar ("+std::to_string(covered)+" of "+std::to_string(replies)+")");
    require(parts&&spread/parts>=15.5,"the strong strokes stand out from the others ("+std::to_string(spread/parts)+")");
    require(leaned&&late/leaned>=.03,"the Neo Soul lead leans back");// (on twenty-eight songs: a hook that opens on its highest note cannot climb over it, and eight songs were too few to tell)
    for(int g:{1,11})for(unsigned seed=1;seed<=10;++seed){auto p=samples::band(g);p.settings.vocalsPresent=false;generateNewTake(p,Scope::song,0,0,seed);int last=-1;for(int i=0;i<(int)p.sections.size();++i)if(p.sections[(size_t)i].type==Section::drop)last=i;if(last>=0)rise(p,last);}
    require(climbs==28&&climb[1]-climb[0]>=climbs*1.2,"the last drop of the sung styles climbs ("+std::to_string((climb[1]-climb[0])/climbs)+")");
}
// the theme passes from hand to hand as a melody, the hook's answer rhymes with its question, and the players are people: each song's own
static void hands(){
    const auto stepOf=[](double b){return (long)std::floor(b*4+.36);};
    int handed=0,still=0,moves=0,followed=0,hooks=0,rhymed=0,players=0,early=0;double loose=0;std::map<long,int> entries;std::set<long> places;
    for(int g:{0,1,2,3,4,5,6,8,9,10,11,12})for(unsigned seed:{4242u,90001u,1717u,60013u}){auto p=samples::band(g);p.settings.vocalsPresent=false;generate(p,Scope::song,0,0,seed);int drop=0;while(p.sections[(size_t)drop].type!=Section::drop)++drop;
        std::map<long,int> line;bool fifth=false;long in=99;for(const auto& n:p.tracks[(size_t)leadTrack].clips[(size_t)drop].notes){const long k=stepOf(n.start);if(n.velocity<=40)continue;if(k<32)line[k]=std::max(line[k],n.pitch);fifth=fifth||(k>=64&&k<76);if(k>=76&&k<96)in=std::min(in,k-80);}
        std::vector<std::pair<long,int>> head;int again=0;for(const auto& e:line)if(e.first<16){head.push_back(e);again+=(int)line.count(e.first+16);}++hooks;rhymed+=again*2>=(int)head.size();
        if(!fifth){++handed;++entries[in];std::vector<std::pair<int,int>> said;for(int ti:{0,3}){std::map<long,int> top;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)drop].notes)if(const long k=stepOf(n.start)-64;k>=0&&k<16&&n.velocity>40)top[k]=std::max(top[k],n.pitch);
                std::vector<std::pair<int,int>> now;for(const auto& e:head)if(top.count(e.first))now.push_back({e.second,top[e.first]});if(now.size()>said.size())said=now;}
            std::set<int> asked,heard;for(const auto& e:said){asked.insert(e.first);heard.insert(e.second);}still+=asked.size()>1&&heard.size()<2;
            for(size_t i=1;i<said.size();++i){const int x=said[i].first-said[i-1].first,y=said[i].second-said[i-1].second;++moves;followed+=(x>0)==(y>0)&&(x<0)==(y<0);}}
        const auto keys=[&](const Project& q){std::vector<double> at;for(size_t ci=0;ci<q.sections.size();++ci){if(q.sections[ci].type!=Section::drop&&q.sections[ci].type!=Section::main)continue;auto notes=q.tracks[0].clips[ci].notes;std::stable_sort(notes.begin(),notes.end(),[](const Note& a,const Note& b){return a.start<b.start;});double last=-1;
                for(const auto& n:notes){if(n.start-last<.11)continue;last=n.start;const long k=stepOf(n.start);early+=k%16==0&&n.start<k/4.-.02;if(k%2==0)at.push_back(n.start-k/4.);}}return at;};
        const auto at=keys(p);if(at.size()<20)continue;double mean=0,sum=0;for(double x:at)mean+=x;mean/=(double)at.size();for(double x:at)sum+=(x-mean)*(x-mean);loose+=std::sqrt(sum/(double)at.size());++players;places.insert(std::lround(mean*200));}
    require(handed>=10&&still==0&&followed*10>=moves*8,"the hand that takes the theme says its melody ("+std::to_string(followed)+" of "+std::to_string(moves)+", "+std::to_string(still)+" still)");
    int most=0;for(const auto& e:entries)most=std::max(most,e.second);require(entries.size()>=4&&most<=6+handed/4,"the lead does not always answer on the same stroke");
    require(rhymed*10>=hooks*7,"the hook's answer rhymes with its question ("+std::to_string(rhymed)+" of "+std::to_string(hooks)+")");
    require(players&&loose/players>=.008&&loose/players<=.03&&places.size()>=9&&early==0,"the keys are a player, another one in every song ("+std::to_string(loose/players)+", "+std::to_string(places.size())+")");
    // HUMANIZE at zero: the same song with nobody off the written time
    auto strict=samples::band(4);generate(strict,Scope::song,0,0,4242u);auto free=strict;strict.settings.humanize=0;applyGlobalFeel(strict,humanizeFeel);free.settings.humanize=.2;applyGlobalFeel(free,humanizeFeel);
    const auto spreadOf=[&](const Project& q){std::map<long,std::vector<double>> by;for(size_t ci=0;ci<q.sections.size();++ci)if(q.sections[ci].type==Section::drop)for(const auto& n:q.tracks[0].clips[ci].notes)by[stepOf(n.start)%2].push_back(n.start-stepOf(n.start)/4.);double worst=0;for(auto& e:by){double m=0,v=0;for(double x:e.second)m+=x;m/=(double)e.second.size();for(double x:e.second)v+=(x-m)*(x-m);worst=std::max(worst,std::sqrt(v/(double)e.second.size()));}return worst;};
    require(spreadOf(strict)<spreadOf(free)*.6,"HUMANIZE at zero keeps the hands on the written time ("+std::to_string(spreadOf(strict))+" against "+std::to_string(spreadOf(free))+")");
}
static void percussion(){
    // an answer that keeps its distance is a dialogue, the same gaps at random are only gaps
    const auto pair=[](bool random){auto p=blank(7);const int drop=sectionLike(p,Section::drop);const int bars=p.sections[(size_t)drop].bars;unsigned x=77;for(int b=0;b<bars;++b){for(int k:{0,8}){p.tracks[13].clips[(size_t)drop].notes.push_back({b*4.+k*.25,.1,60,100,0});x=x*1103515245u+12345u;const int far=random?1+int((x>>16)%7):4;p.tracks[14].clips[(size_t)drop].notes.push_back({b*4.+(k+far)*.25,.1,60,90,0});}}return drumTalk(p);};
    const auto talk=pair(false),gaps=pair(true);require(talk.answered==1&&gaps.answered==1,"both leave the other its strokes");require(talk.linked>.99&&talk.imitation>.99&&gaps.linked<.7&&gaps.imitation<.6,"only one of them answers");
    // Techno turns over eight bars: a slow figure that comes back whole is a phrase
    const auto loop=[](int genre){auto p=blank(genre);for(auto& s:p.sections)s.bars=16;p.normalise();generate(p,Scope::song,0,0,5);for(auto& t:p.tracks)for(auto& c:t.clips)c.notes.clear();for(int si=0;si<(int)p.sections.size();++si)for(int b=0;b<16;++b)for(int k=0;k<4;++k)p.tracks[11].clips[(size_t)si].notes.push_back({b*4.+k+((b%8)*3+k*(b%8))%4*.25,.1,60,90,0});return drumTalk(p).phrased;};
    require(loop(13)>loop(4)+.1,"an eight-bar figure is not disorder in Techno");
}
static void drafts(){
    // the plugins' states stay with the open project while the song is written, and pass to the song that replaces it
    auto open=newProject(4);generateNewTake(open,Scope::song,0,0,31);const std::string big(3000000,'x');open.tracks[0].instrumentState=big;open.masterEffects.instrumentState="m";
    auto draft=songDraft(open);require(open.tracks[0].instrumentState==big&&open.masterEffects.instrumentState=="m","the open project keeps its plugin states");require(draft.tracks[0].instrumentState.empty()&&sameSong(draft,open),"the copy has the music and not the states");
    const auto untouched=draft;std::atomic<bool> stop{true};require(composeSong(draft,5,{},songCandidates,nullptr,&stop)==0&&sameSong(draft,untouched),"a stopped choice leaves the project as it was");
    SongChoice seen;const auto seed=composeSong(draft,5,{},songCandidates,&seen);require(seen.clean>0&&seen.clean<=songCandidates&&seen.entries[0].review.faults==0,"a clean version is kept when there is one");require(seed!=0&&(int)seen.entries.size()==songCandidates&&seen.entries[0].seed==seed,"every version is reported, the kept one first");
    // the runner-up is a song of its own, written again from its seed
    auto second=untouched;generateNewTake(second,Scope::song,0,0,seen.entries[1].seed);require(!sameNotes(second,draft)&&std::abs(reviewSong(second).score-seen.entries[1].review.score)<1e-9,"the runner-up comes back from its seed");
    // the replay is the same whatever was written before on the draft: same project, same seed, same history
    auto again=untouched;require(composeSong(again,5)==seed&&sameNotes(again,draft),"the same press writes the same song");
    // a song close to one just heard gives way
    std::vector<SongPrint> heard;rememberOpenSong(heard,untouched);rememberOpenSong(heard,draft);require(heard.size()==1,"the song that was open is remembered once");for(int i=0;i<12;++i)rememberSong(heard,seen.entries[0].print);require(heard.size()==songsRemembered,"the last eight songs are remembered");auto other=untouched;require(composeSong(other,5,heard)!=seed,"the song just heard is not offered again");
    adoptPluginStates(draft,open);require(draft.tracks[0].instrumentState==big&&draft.masterEffects.instrumentState=="m"&&open.tracks[0].instrumentState.empty(),"the new song takes the states over");
}
// EVERY STYLE HAS ITS OWN VOICE: from the same seed two styles do not open on the same rhythm (a chance in hundreds, not one
// in twenty); the guitar's hand swings (down on the beat, up between the beats); Techno's last drop is not its first one again
static void voices(){
    const auto stepOf=[](double b){return (long)std::floor(b*4+.36);};
    constexpr unsigned seeds[]{4242u,90001u,60013u,77244u};constexpr int count=4;
    std::array<std::array<std::set<long>,count>,numGenres> opening;int beats=0,beatsUp=0,offs=0,offsUp=0,told=0,again=0;std::mutex door;
    std::atomic<int> next{0};std::vector<std::thread> hands;
    for(int w=0;w<4;++w)hands.emplace_back([&]{for(int i;(i=next++)<numGenres*count;){const int g=i/count;auto p=newProject(g);p.settings.vocalsPresent=false;generate(p,Scope::song,0,0,seeds[i%count]);
        int first=-1,last=-1;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==Section::drop){if(first<0)first=k;last=k;}if(first<0)continue;
        for(const auto& n:p.tracks[(size_t)leadTrack].clips[(size_t)first].notes)if(const long k=stepOf(n.start);k>=0&&k<64&&n.velocity>40)opening[(size_t)g][(size_t)(i%count)].insert(k);
        int b=0,bu=0,o=0,ou=0,t=0,a=0;
        if(!isElectronicGenre(g))for(size_t ci=0;ci<p.sections.size();++ci){const auto type=p.sections[ci].type;if(type!=Section::main&&type!=Section::drop)continue;auto notes=p.tracks[3].clips[ci].notes;
            std::stable_sort(notes.begin(),notes.end(),[](const Note& x,const Note& y){return x.start<y.start;});
            for(size_t x=0;x<notes.size();){size_t y=x+1;while(y<notes.size()&&notes[y].start-notes[x].start<.11)++y;const auto by=[](const Note& l,const Note& r){return l.pitch<r.pitch;};
                const auto low=std::min_element(notes.begin()+(long)x,notes.begin()+(long)y,by),high=std::max_element(notes.begin()+(long)x,notes.begin()+(long)y,by);
                if(y-x>1&&high->velocity>40&&std::abs(high->start-low->start)>.003){const bool up=high->start<low->start;const long k=stepOf(notes[x].start)%4;if(k==0){++b;bu+=up;}else if(k==2&&high->length<.9&&g!=(int)Genre::ukGarage&&g!=(int)Genre::jackinHouse&&g!=(int)Genre::pianoJack&&g!=(int)Genre::discoHouse){++o;ou+=up;}}
                x=y;}}
        if(g==technoGenre&&last!=first)for(int ti:{0,3}){const auto four=[&](int si,int bar){std::set<std::pair<long,int>> e;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(const long k=stepOf(n.start)-bar*16L;k>=0&&k<64&&n.velocity>40)e.insert({k,n.pitch});return e;};
            for(int bar=0;bar+4<=std::min(p.sections[(size_t)first].bars,p.sections[(size_t)last].bars);bar+=4){const auto was=four(first,bar),now=four(last,bar);if(was.empty()&&now.empty())continue;++t;a+=was==now;}}
        std::lock_guard<std::mutex> lock(door);beats+=b;beatsUp+=bu;offs+=o;offsUp+=ou;told+=t;again+=a;}});
    for(auto& h:hands)h.join();
    int pairs=0,bar=0,four=0;for(int s=0;s<count;++s)for(int g=0;g<numGenres;++g)for(int o=g+1;o<numGenres;++o){const auto &x=opening[(size_t)g][(size_t)s],&y=opening[(size_t)o][(size_t)s];if(x.empty()||y.empty())continue;++pairs;four+=x==y;
        bar+=std::set<long>(x.begin(),x.lower_bound(16))==std::set<long>(y.begin(),y.lower_bound(16));}
    std::cout<<"VOICES same four bars "<<four<<", same bar "<<bar<<" of "<<pairs<<"; strums up on the beat "<<beatsUp<<" of "<<beats<<", off it "<<offsUp<<" of "<<offs<<"; Techno told again "<<again<<" of "<<told<<"\n";
    require(pairs>400&&four*200<=pairs&&bar*50<=pairs,"two styles do not open on the same rhythm ("+std::to_string(four)+", "+std::to_string(bar)+" of "+std::to_string(pairs)+")");
    require(beats>500&&beatsUp*50<=beats&&offs>300&&offsUp*10>=offs*8,"the guitar strums down on the beat and up between ("+std::to_string(beatsUp)+" of "+std::to_string(beats)+", "+std::to_string(offsUp)+" of "+std::to_string(offs)+")");
    require(told>=12&&again*2<=told,"Techno's last drop goes somewhere ("+std::to_string(again)+" of "+std::to_string(told)+")");
}
// THE BAND TALKS, on whole songs: the lead steps no wider than an octave, heard as one line from the first section to the last (eight known songs with it); where the band turns its phrase
// the bass strikes with it or answers it within an 8th, and does neither every time; the drops of a song do not all open with the same players; the last drop says the call again and
// another answer; the comp comes forward where the melody rests; the machines' second verse is not the first one again, and Electro's last drop does not stand still.
static void talks(){
    const auto stepOf=[](double b){return (long)std::floor(b*4+.36);};const auto wideSteps=[](const Project& p){int wide=0;std::vector<Note> n;const auto& t=p.tracks[(size_t)leadTrack];   // (the line as it is exported: across the sections too)
        for(size_t ci=0;ci<t.clips.size();++ci)for(auto x:t.clips[ci].notes)if(!x.articulationKey){x.start+=p.clipStart(leadTrack,(int)ci);n.push_back(x);}
        std::stable_sort(n.begin(),n.end(),[](const Note& a,const Note& b){return a.start<b.start;});for(size_t i=1;i<n.size();++i)wide+=n[i].start-n[i-1].start>=.09&&n[i].start-n[i-1].start<=2.05&&std::abs(n[i].pitch-n[i-1].pitch)>12;return wide;};
    std::mutex door;std::atomic<int> next{0};int wide=0,turns=0,met=0,answered=0,entered=0,songsIn=0,sameEntry=0,noFull=0,returns=0,sameAnswer=0,otherCall=0,clusters=0,compared=0,forward=0,verses=0,copied=0,told=0,stood=0;double rideFirst=0,rideLast=0;int doors=0,sameDoor=0,drops0=0,bassLands=0,comped=0,chordLands=0,rubs=0,figures=0,stuck=0;std::vector<std::thread> hands;
    static constexpr std::pair<int,unsigned> known[]{{8,15485871u},{9,30971735u},{12,61943464u},{11,15485873u},{11,19791u},{11,415627u},{10,19791u},{4,2950579123u}};constexpr int extra=(int)std::size(known),count=4;
    for(int w=0;w<4;++w)hands.emplace_back([&]{for(int i;(i=next++)<extra+numGenres*count;){const int g=i<extra?known[i].first:(i-extra)/count;const unsigned seed=i<extra?known[i].second:77231u*(unsigned)((i-extra)%count+1)+13u;
        auto p=samples::band(g);p.settings.vocalsPresent=false;generate(p,Scope::song,0,0,seed);const int w0=wideSteps(p);int n=0,m=0,an=0,v=0,c0=0,t0=0,s0=0;double r0=0,r1=0;
        const auto figure=[&](int ti,int si,int from,int bars){std::set<std::pair<long,int>> e;for(const auto& x:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(const long k=stepOf(x.start)-from*16L;k>=0&&k<bars*16L&&x.velocity>40)e.insert({k,x.pitch});return e;};
        const unsigned home=songAccentCell(p);int firstVerse=-1,lastVerse=-1,lastDrop=-1,drops=0;
        for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type==Section::main){if(firstVerse<0)firstVerse=si;lastVerse=si;}if(type==Section::drop){lastDrop=si;++drops;}
            if((type!=Section::main&&type!=Section::drop)||isElectronicGenre(g)||g==latinHouseGenre)continue;std::set<long> on;for(const auto& x:p.tracks[1].clips[(size_t)si].notes)if(x.velocity>40)on.insert(stepOf(x.start));
            for(int bar=0;bar<p.sections[(size_t)si].bars;++bar){const unsigned added=phraseAccentCell(p,si,bar)&~home;for(int k=0;k<16;++k)if((added>>k)&1u){++n;const long at=bar*16L+k;const bool with=on.count(at)>0;m+=with;an+=!with&&(on.count(at+1)||on.count(at+2));}}}
        if(isElectronicGenre(g)&&lastVerse!=firstVerse&&p.sections[(size_t)lastVerse].bars>=8&&p.sections[(size_t)lastVerse].bars<=p.sections[(size_t)firstVerse].bars){const int both=p.sections[(size_t)lastVerse].bars;++v;c0+=figure(1,firstVerse,0,both)==figure(1,lastVerse,0,both);}
        if(g==electroHouseGenre&&drops>1){const int bars=p.sections[(size_t)lastDrop].bars;for(int ti:{0,3})for(int bar=8;bar+4<bars;bar+=4){const auto was=figure(ti,lastDrop,bar-8,4),now=figure(ti,lastDrop,bar,4);if(was.empty()&&now.empty())continue;++t0;s0+=was==now;}
            for(const auto& x:p.tracks[10].clips[(size_t)lastDrop].notes){const int bar=(int)(x.start/4);r0+=bar<7;r1+=bar>=bars-8&&bar<bars-1;}}
        // the drops: how each is reached, and who strikes its first stroke (a last drop that opens on drums, bass and hook alone has no chord on purpose; Techno never has)
        int in=0;std::vector<int> entries;int dr=0,pairs=0,twice=0,bl=0,cm=0,cl=0,rb=0,fg=0,st=0,before=0;for(int si=1;si<(int)p.sections.size();++si){if(p.sections[(size_t)si].type!=Section::drop||p.sections[(size_t)si-1].type==Section::drop)continue;const int gap=p.sections[(size_t)si-1].dropGap;if(dr++){++pairs;twice+=gap>0&&gap==before;}before=gap;
            const auto strikes=[&](int ti,double to){for(const auto& x:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(x.start<to&&x.velocity>40)return true;return false;};bl+=strikes(1,.14);
            {int who=0;for(int ti:{0,1,2,3,leadTrack})who=who*2+strikes(ti,.14);entries.push_back(who);in+=strikes(4,.14)&&(who||g==technoGenre);}if(g!=technoGenre&&(strikes(0,15)||strikes(2,15)||strikes(3,15))){++cm;cl+=strikes(0,.14)||strikes(2,.14)||strikes(3,.14);}}
        // the pad against a chord the keys push over the bar line; and the tune, where it says four times the same note or swings five times between two
        for(size_t si=0;si<p.sections.size();++si){for(const auto& k:p.tracks[0].clips[si].notes)if(std::fmod(k.start+.02,4.)>=3.4)for(const auto& x:p.tracks[2].clips[si].notes){const int d=std::abs(x.pitch-k.pitch);rb+=(d==1||d==13)&&x.start<k.start+.13&&std::min(x.start+x.length,k.start+k.length)-k.start>=.2;}
            if(p.sections[si].type!=Section::drop||g==technoGenre)continue;std::vector<Note> l;for(const auto& x:p.tracks[(size_t)leadTrack].clips[si].notes)if(x.velocity>40&&!x.articulationKey)l.push_back(x);std::stable_sort(l.begin(),l.end(),[](const Note& a,const Note& b){return a.start<b.start;});
            for(size_t k=3;k<l.size();++k){++fg;const auto q=[&](size_t b){return l[k-b].pitch;};st+=l[k].start-l[k-3].start<=6&&q(0)==q(1)&&q(0)==q(2)&&q(0)==q(3);if(k>3)st+=l[k].start-l[k-4].start<=6&&q(0)!=q(1)&&q(0)==q(2)&&q(0)==q(4)&&q(1)==q(3);}}
        // the last drop: the call as it was, the answer not
        int ret=0,sa=0,oc=0;if(drops>1){int firstDrop=0;while(p.sections[(size_t)firstDrop].type!=Section::drop)++firstDrop;if(p.sections[(size_t)lastDrop].bars>=8){++ret;sa+=figure(leadTrack,firstDrop,0,4)==figure(leadTrack,lastDrop,0,4)&&!figure(leadTrack,lastDrop,0,4).empty();oc+=figure(leadTrack,firstDrop,0,1)!=figure(leadTrack,lastDrop,0,1);}}
        // two voices of the pad a semitone apart; and the touch of the comp: under the melody and in its rests, section by section
        int cs=0,cp=0,fw=0;for(size_t si=0;si<p.sections.size();++si){const auto& pad=p.tracks[2].clips[si].notes;for(size_t a=0;a<pad.size();++a)for(size_t b=0;b<pad.size();++b)cs+=pad[b].pitch-pad[a].pitch==1&&std::abs(pad[a].start-pad[b].start)<.12&&std::min(pad[a].length,pad[b].length)>=.25;
            const auto type=p.sections[si].type;if(isElectronicGenre(g)||(type!=Section::main&&type!=Section::drop))continue;const auto& tune=p.tracks[(size_t)leadTrack].clips[si].notes;const auto sung=[&](double b){return std::any_of(tune.begin(),tune.end(),[&](const Note& x){return x.start<b+.3&&x.start+x.length>b-.1;});};
            double under=0,rest=0;int nu=0,nr=0;for(const auto& x:p.tracks[0].clips[si].notes)if(x.velocity>45){if(sung(x.start)){under+=x.velocity;++nu;}else{rest+=x.velocity;++nr;}}if(nu>=24&&nr>=24){++cp;fw+=rest/nr>under/nu;}}
        std::lock_guard<std::mutex> lock(door);wide+=w0;if(i<extra)continue;answered+=an;entered+=in;if(entries.size()>1){++songsIn;sameEntry+=std::set<int>(entries.begin(),entries.end()).size()==1;noFull+=std::none_of(entries.begin(),entries.end(),[&](int who){return (who&8)&&(g==technoGenre||(who&22));});}returns+=ret;sameAnswer+=sa;otherCall+=oc;clusters+=cs;compared+=cp;forward+=fw;drops0+=dr;doors+=pairs;sameDoor+=twice;bassLands+=bl;comped+=cm;chordLands+=cl;rubs+=rb;figures+=fg;stuck+=st;turns+=n;met+=m;verses+=v;copied+=c0;told+=t0;stood+=s0;rideFirst+=r0;rideLast+=r1;}});
    for(auto& h:hands)h.join();
    std::cout<<"TALKS lead steps over an octave "<<wide<<"; the bass at the band's turn "<<met<<" and in answer "<<answered<<" of "<<turns<<"; machine verses said again "<<copied<<" of "<<verses<<"; Electro's last drop, phrases that stand still "<<stood<<" of "<<told<<", ride "<<rideFirst<<" to "<<rideLast<<"\n";
    std::cout<<"DROPS reached twice the same way "<<sameDoor<<" of "<<doors<<"; bass on the first stroke "<<bassLands<<" of "<<drops0<<", chord "<<chordLands<<" of "<<comped<<"; pad against a pushed chord "<<rubs<<"; hook notes that stand still "<<stuck<<" of "<<figures<<"\n";
    std::cout<<"ROOM songs whose drops all open alike "<<sameEntry<<" of "<<songsIn<<", without a full entrance "<<noFull<<"; last drop with the first answer "<<sameAnswer<<", with another call "<<otherCall<<" of "<<returns<<"; semitones in the pad "<<clusters<<"; keys forward in the rests "<<forward<<" of "<<compared<<"\n";
    require(doors>50&&sameDoor==0,"two drops of a song are not reached through the same stop ("+std::to_string(sameDoor)+" of "+std::to_string(doors)+")");
    require(entered==drops0,"every drop has its kick and somebody else on the first stroke ("+std::to_string(entered)+" of "+std::to_string(drops0)+")");
    require(bassLands*20>=drops0*11&&bassLands*20<=drops0*17&&chordLands*20>=comped*13,"most drops land with their bass and their chord, not all of them (bass "+std::to_string(bassLands)+" of "+std::to_string(drops0)+", chord "+std::to_string(chordLands)+" of "+std::to_string(comped)+")");
    require(songsIn>40&&sameEntry*5<=songsIn*2&&noFull*10<=songsIn,"the drops of a song do not all open alike ("+std::to_string(sameEntry)+", without a full one "+std::to_string(noFull)+", of "+std::to_string(songsIn)+")");
    require(returns>40&&sameAnswer*50<=returns&&otherCall*10<=returns,"the last drop has the same call and another answer ("+std::to_string(sameAnswer)+", "+std::to_string(otherCall)+" of "+std::to_string(returns)+")");
    require(clusters*4<=drops0,"the pad does not hold a semitone ("+std::to_string(clusters)+")");require(compared>100&&forward*5>=compared*4,"the comp comes forward where the melody rests ("+std::to_string(forward)+" of "+std::to_string(compared)+")");
    require(rubs<=90,"the pad lets go where the keys push the next chord ("+std::to_string(rubs)+")");require(figures>5000&&stuck*500<=figures,"the hook says a figure twice and moves on ("+std::to_string(stuck)+" of "+std::to_string(figures)+")");
    require(wide==0,"no step of the lead is wider than an octave ("+std::to_string(wide)+")");
    require(turns>200&&met*100>=turns*35&&met*100<=turns*70&&answered*100>=turns*20&&(met+answered)*100>=turns*70,"the bass strikes with the band's turn or answers it, and does neither every time ("+std::to_string(met)+" and "+std::to_string(answered)+" of "+std::to_string(turns)+")");
    require(verses>3&&copied==0,"a machine's verse comes back changed ("+std::to_string(copied)+" of "+std::to_string(verses)+")");
    require(told>0&&stood*5<=told&&rideLast>=rideFirst*1.3,"Electro's last drop grows to its end ("+std::to_string(stood)+" of "+std::to_string(told)+")");
}
// while the singer sings, the piano and the guitar stay under the octave of the words; in the bars left free they come back to it
static void underSinger(){int sung=0,answers=0;for(int g:{(int)Genre::pianoHouse,(int)Genre::pianoJack,(int)Genre::ninetiesHouse})for(unsigned seed:{77244u,154475u}){auto p=samples::band(g);p.settings.vocalsPresent=true;generate(p,Scope::song,0,0,seed);
        for(int ti:{0,3})for(int si=0;si<(int)p.sections.size();++si){const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)continue;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(n.pitch>=76)++(singerSings(p,(int)std::floor((p.sectionStart(si)+n.start+.09)/4.))?sung:answers);}}
    std::cout<<"UNDER THE SINGER notes in the octave of the words "<<sung<<", in the free bars "<<answers<<"\n";
    require(sung==0&&answers>100,"the band leaves the singer the octave of the words ("+std::to_string(sung)+", free "+std::to_string(answers)+")");}
// a third held under E3 growls: the pad and the guitar open the chord there
static void openLow(){int close=0,held=0;for(int g:{(int)Genre::soulful,(int)Genre::pianoJack,(int)Genre::discoHouse})for(unsigned seed:{19791u,415627u}){auto p=samples::band(g);p.settings.vocalsPresent=false;generate(p,Scope::song,0,0,seed);
        for(int ti:{2,3})for(const auto& c:p.tracks[(size_t)ti].clips)for(size_t i=0;i<c.notes.size();++i)for(size_t j=0;j<c.notes.size();++j){const auto& a=c.notes[i];const auto& b=c.notes[j];if(a.articulationKey||b.articulationKey||a.pitch>=52||b.pitch<=a.pitch||std::abs(a.start-b.start)>=.12||a.length<.5||b.length<.5)continue;++held;close+=b.pitch-a.pitch<5;}}
    std::cout<<"OPEN BELOW held pairs under E3 "<<held<<", a third or less "<<close<<"\n";
    require(held>100&&close*50<=held,"held chords open under E3 ("+std::to_string(close)+" of "+std::to_string(held)+")");}
// THE SONG GOES SOMEWHERE, on seeds nobody tuned it on: the last drop's phrases are not the first drop's again (the melody says something else, or another player does), nor the drop's own again in its last eight bars; Gospel and Neo Soul do not let the
// same note fall to the same place time after time; the bass does not make the same gesture at every turn of the band; a snare written again alone is the song's snare, though it listens to
// the bass. And the song breathes: the returns of the hook do not all go on, nor all stop; where the melody is silent and the first drop was not, a hand says the hook, and the other hand
// lets it speak; two strokes said together are not taken for an answer; and no note of the melody is held into a semitone of the pad.
static void develops(){
    const auto stepOf=[](double b){return (long)std::floor(b*4+.36);};std::vector<std::pair<int,unsigned>> songs;for(int g=0;g<numGenres;++g)if(!isElectronicGenre(g))for(unsigned k=1;k<=(g==(int)Genre::gospel||g==(int)Genre::neoSoul?8u:4u);++k)songs.push_back({g,k*104729u+77u});
    std::mutex door;std::atomic<size_t> next{0};int phrases=0,again=0,ends=0,sameEnd=0,falls=0,mostFalls=0,turns=0,inRow=0,longest=0,rests=0,spoken=0,nods=0,long4=0,denser=0,thinner=0,grinds=0,snares=0,otherSnare=0;double tunes=0;std::vector<std::thread> work;
    for(int w=0;w<4;++w)work.emplace_back([&]{for(size_t i;(i=next++)<songs.size();){const int g=songs[i].first;auto p=samples::band(g);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generate(p,Scope::song,0,0,songs[i].second);
        int first=-1,last=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop){if(first<0)first=si;last=si;}
        const auto say=[&](int si,int phrase){std::map<long,std::set<int>> r;for(const auto& n:p.tracks[(size_t)leadTrack].clips[(size_t)si].notes)if(const long k=stepOf(n.start)-phrase*64L;k>=0&&k<64&&!n.articulationKey&&n.velocity>40)r[k].insert(n.pitch);return r;};
        const auto apart=[](std::map<long,std::set<int>> a,std::map<long,std::set<int>> b){std::set<long> at;for(const auto& e:a)at.insert(e.first);for(const auto& e:b)at.insert(e.first);int d=0;for(long k:at)d+=a[k]!=b[k];return d;};
        int ph=0,ag=0,en=0,se=0,fa=0,most=0,tu=0,row=0,run=0,re=0,sp=0,no=0,lo=0,de=0,th=0,gr=0,sn=0;
        if(first>=0&&last!=first){const int bars=p.sections[(size_t)last].bars;
            const auto strokes=[&](int ti,int si,long from,long to){std::set<long> s;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(const long k=stepOf(n.start);!n.articulationKey&&n.velocity>40&&k>=from&&k<to)s.insert(k);return s;};
            // the hook's first bar, said by one hand over the melody's silence: nearly all its strokes, two bars after it was asked
            const auto handSays=[&](int phrase){const long o=phrase*64L;if(!strokes(leadTrack,last,o+32,o+60).empty())return false;const auto head=strokes(leadTrack,first,0,16);for(int ti:{0,3}){const auto hand=strokes(ti,last,o+32,o+48);size_t both=0;for(long k:head)both+=hand.count(o+32+k);if(both+1>=std::min<size_t>(head.size(),6))return true;}return false;};
            for(int phrase:{0,2})if(bars>=phrase*4+4&&p.sections[(size_t)first].bars>=phrase*4+4){const auto me=say(last,phrase);if(me.size()<2)continue;++ph;ag+=apart(me,say(first,phrase))<=2&&!handSays(phrase);}
            if(bars>=32)if(const auto me=say(last,6);me.size()>=2){++en;int least=99;for(int q=0;q<6;++q)least=std::min(least,apart(me,say(last,q)));se+=least<=2;}
            for(int phrase=0;phrase*4+4<=bars;++phrase){const long o=phrase*64L;const auto tune=strokes(leadTrack,last,o+32,o+60);
                if(phrase*4+4<=p.sections[(size_t)first].bars){const auto was=strokes(leadTrack,first,o+32,o+60).size();de+=tune.size()>was;th+=tune.size()<was;}
                if((phrase==0||phrase==2||phrase==6)&&tune.empty()&&!isAfroLatinGenre(g)&&!strokes(leadTrack,first,32,60).empty()){++re;sp+=handSays(phrase);}
                std::set<long> bar;for(long k:tune)if(k>=o+48)bar.insert(k);if(bar.size()>=2)for(int ti:{0,3})if(strokes(ti,last,*bar.begin(),*bar.rbegin()+1)==bar)++(bar.size()==2?no:lo);}
            }
        {std::vector<Note> pad;for(size_t ci=0;ci<p.tracks[2].clips.size();++ci)for(auto n:p.tracks[2].clips[ci].notes){n.start+=p.clipStart(2,(int)ci);pad.push_back(n);}
            for(size_t ci=0;ci<p.tracks[(size_t)leadTrack].clips.size();++ci)for(const auto& n:p.tracks[(size_t)leadTrack].clips[ci].notes){const double from=p.clipStart(leadTrack,(int)ci)+n.start;gr+=std::any_of(pad.begin(),pad.end(),[&](const Note& x){const int d=std::abs(x.pitch-n.pitch);return (d==1||d==13)&&std::min(from+n.length,x.start+x.length)-std::max(from,x.start)>=.35;});}}
        if(g==(int)Genre::gospel||g==(int)Genre::neoSoul){std::vector<Note> line;for(size_t ci=0;ci<p.tracks[(size_t)leadTrack].clips.size();++ci)for(auto n:p.tracks[(size_t)leadTrack].clips[ci].notes)if(!n.articulationKey&&n.velocity>40){n.start+=p.clipStart(leadTrack,(int)ci);line.push_back(n);}
            std::stable_sort(line.begin(),line.end(),[](const Note& a,const Note& b){return a.start<b.start;});std::map<std::pair<int,int>,int> pair;
            for(size_t k=0;k+1<line.size();++k){const auto& a=line[k];const auto& b=line[k+1];const int si=p.sectionAtBeat(a.start+.01),to=p.sectionAtBeat(b.start+.01);if(si<0||to<0)continue;const auto was=chordAtBeat(activeHarmony(p,si),a.start+.01),now=chordAtBeat(activeHarmony(p,to),b.start+.01);
                const int fall=a.pitch-b.pitch,in=((a.pitch-now.rootPc)%12+12)%12,out=((b.pitch-now.rootPc)%12+12)%12;if((was.rootPc==now.rootPc&&was.third==now.third)||fall<1||fall>2||(in!=5&&in!=2)||(out!=0&&out!=now.third%12)||a.length<.4||b.start-a.start-a.length>.3)continue;
                /* (held over the change: a note that stops before the new chord comes, as in a hook said again, resolves nothing) */const auto under=chordAtBeat(activeHarmony(p,to),a.start+a.length-.09);if(p.sectionAtBeat(a.start+a.length-.09)!=to||under.rootPc!=now.rootPc)continue;++fa;most=std::max(most,++pair[{a.pitch,b.pitch}]);}}
        if(g!=latinHouseGenre){const unsigned home=songAccentCell(p);std::string said;for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if(sec.type!=Section::main&&sec.type!=Section::drop)continue;std::set<long> on;for(const auto& n:p.tracks[1].clips[(size_t)si].notes)if(n.velocity>40&&!n.articulationKey)on.insert(stepOf(n.start));
                for(int bar=1;bar+(sec.dropGap>0||sec.preDropSilence?1:0)<sec.bars;++bar){const unsigned added=phraseAccentCell(p,si,bar)&~home;int step=15;while(step>0&&!((added>>step)&1u))--step;if(!step)continue;const long at=bar*16L+step;said+=on.count(at)?'T':on.count(at+1)||on.count(at+2)?'A':'r';}}
            tu=(int)said.size();for(size_t k=2;k<said.size();++k)row+=said[k]==said[k-1]&&said[k]==said[k-2];char last='r';int same=0;for(const char one:said)if(one!='r'){same=one==last?same+1:1;last=one;run=std::max(run,same);}}
        {auto alone=p;generate(alone,Scope::track,5,0,0);sn=!sameNotes(p,alone);}
        std::lock_guard<std::mutex> lock(door);phrases+=ph;again+=ag;ends+=en;sameEnd+=se;falls+=fa;mostFalls=std::max(mostFalls,most);turns+=tu;inRow+=row;longest=std::max(longest,run);rests+=re;spoken+=sp;nods+=no;long4+=lo;denser+=de;thinner+=th;grinds+=gr;++tunes;++snares;otherSnare+=sn;}});
    for(auto& h:work)h.join();
    std::cout<<"DEVELOPS last drop's phrases as in the first "<<again<<" of "<<phrases<<", its last eight bars heard before "<<sameEnd<<" of "<<ends<<"; Gospel and Neo Soul resolutions "<<falls<<", the same one at most "<<mostFalls<<" times; bass three gestures alike in a row "<<inRow<<" of "<<turns<<", at most "<<longest<<" across the rests; closes with more strokes than the first drop's "<<denser<<", with fewer "<<thinner<<"; silences where a hand says the hook "<<spoken<<" of "<<rests<<"; hands on the melody's bar, two strokes "<<nods<<", more "<<long4<<"; melody held against the pad "<<grinds<<" in "<<tunes<<" songs; snare alone unlike the song's "<<otherSnare<<" of "<<snares<<"\n";
    require(phrases>100&&again*40<=phrases,"the last drop's phrases are developed ("+std::to_string(again)+" of "+std::to_string(phrases)+" as in the first)");
    require(ends>20&&sameEnd*4<=ends,"the last eight bars of a long drop say something else ("+std::to_string(sameEnd)+" of "+std::to_string(ends)+")");
    require(falls>=24&&mostFalls<=3,"Gospel and Neo Soul let their notes fall, not always the same one ("+std::to_string(falls)+", at most "+std::to_string(mostFalls)+" times)");
    require(turns>400&&inRow*10<=turns,"the bass does not make the same gesture turn after turn ("+std::to_string(inRow)+" of "+std::to_string(turns)+")");
    require(longest<=4,"nor more than four times in a row, whatever rests lie between ("+std::to_string(longest)+")");
    require(denser>40&&thinner>40&&denser<=thinner*2&&thinner<=denser*3,"the returns of the hook go on here and close early there ("+std::to_string(denser)+" and "+std::to_string(thinner)+")");
    require(spoken*10>=rests*8,"where the melody stops for two bars a hand says the hook ("+std::to_string(spoken)+" of "+std::to_string(rests)+")");   // (the other rooms it leaves: answers())
    require(nods<=10,"two strokes together are not an answer ("+std::to_string(nods)+")");
    require(grinds*2<=tunes,"the melody is not held into a semitone of the pad ("+std::to_string(grinds)+" in "+std::to_string((int)tunes)+" songs)");
    require(otherSnare==0,"a snare written again alone is the song's ("+std::to_string(otherSnare)+")");
}
// two halves that do not depend on each other, two tests: how the band plays together (--band) and what the choice of a song keeps (--choice)
// WHO SPEAKS WHERE THE MELODY LEAVES ROOM in the last drop: two bars at the end of a phrase, the bar that opens it, the one after its own, or the third, when the melody closes in the fourth. A hand is heard to answer when it has the
// strokes of what it repeats, all but one, and its shape; and to be clear when the other hand is not above it. What it takes to say it is never paid with the accompaniment: with the
// answering clip emptied and locked, or too narrow a register to say anything, the other hand still plays; with a valid answer locked there, it writes what it had written
static std::map<long,int> topVoices(const Project& p,int ti,int si,long from,long to,int over){std::map<long,int> m;for(const auto& n:p.tracks[(size_t)ti].clips[(size_t)si].notes)if(!n.articulationKey&&n.velocity>over)if(const long k=(long)std::floor(n.start*4+.36);k>=from&&k<to){auto& q=m[k];q=std::max(q,n.pitch);}return m;}
static void answers(){
    struct Room {long from=0,to=0;std::vector<std::pair<long,int>> say;int who=-1;bool covered=false;};
    const auto rooms=[](const Project& p,int first,int last){std::vector<Room> out;for(int phrase=0;phrase*4+4<=p.sections[(size_t)last].bars;++phrase){const long o=phrase*64L;const auto tune=[&](long a,long b){return topVoices(p,leadTrack,last,o+a,o+b,40);};
            Room room;const auto hook=topVoices(p,leadTrack,first,0,16,40);const auto own=tune(0,16);const std::map<long,int>* say=nullptr;std::map<long,int> second;long by=0;
            if(tune(32,60).empty()){room.from=o+32;room.to=o+60;say=&hook;by=o+32;}
            else if(phrase&&tune(0,14).empty()&&!tune(14,32).empty()){room.from=o;room.to=o+14;say=&hook;by=o;}
            else if(tune(16,30).empty()&&!own.empty()){room.from=o+16;room.to=o+30;say=&own;by=16;}
            else if(tune(32,46).empty()&&!tune(46,60).empty()){room.from=o+32;room.to=o+46;say=&hook;by=o+32;second=tune(16,30);}   // (what it repeats is the hook's first bar, or the bar just heard)
            else continue;
            for(int turn=0;turn<(second.size()>=3?2:1)&&room.who<0;++turn){room.say.clear();if(turn){say=&second;by=16;}
            for(const auto& e:*say)if(room.say.size()<6)room.say.push_back({e.first+by,e.second});if(room.say.size()<2)continue;
            for(int ti:{0,3}){const auto hand=topVoices(p,ti,last,room.from-1,room.to+2,30);std::vector<int> line;size_t met=0;for(const auto& e:room.say){int q=-1;for(long d:{0,1,-1})if(const auto it=hand.find(e.first+d);q<0&&it!=hand.end())q=it->second;line.push_back(q);met+=q>=0;}
                int pairs=0,same=0;for(size_t i=1;i<line.size();++i)if(line[i]>=0&&line[i-1]>=0){const int a=room.say[i].second-room.say[i-1].second,b=line[i]-line[i-1];++pairs;same+=((a>0)-(a<0)==(b>0)-(b<0))||std::abs(a-b)<=2;}
                if(room.who<0&&met>=2&&met+1>=room.say.size()&&same*3>=pairs*2)room.who=ti;}}
            if(room.say.size()<2)continue;
            if(room.who>=0){const auto me=topVoices(p,room.who,last,room.from,room.to,30),other=topVoices(p,room.who?0:3,last,room.from,room.to,30);int over=0;for(const auto& e:other)for(const auto& f:me)over+=std::abs(e.first-f.first)<=1&&e.second>=f.second-1;room.covered=over*3>=(int)me.size();}
            out.push_back(room);}
        return out;};
    std::vector<std::pair<int,unsigned>> songs{{(int)Genre::deepHouse,415627},{(int)Genre::pianoJack,8263917},{(int)Genre::gospel,11137310}};for(int g=0;g<numGenres;++g)if(!isElectronicGenre(g)&&!isAfroLatinGenre(g))for(unsigned k=1;k<=3;++k)songs.push_back({g,k*104729u+77u});
    std::mutex door;std::atomic<size_t> next{0};int all=0,said=0,covered=0,gone=0,other=0,narrow=0;std::map<int,int> places;std::string where;std::vector<std::future<void>> work;
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(size_t i;(i=next++)<songs.size();){auto p=samples::band(songs[i].first);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generate(p,Scope::song,0,0,songs[i].second);
        int first=-1,last=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop){if(first<0)first=si;last=si;}if(first<0||last==first)continue;
        int a=0,s=0,c=0,lost=0,moved=0,low=0;std::string here;std::map<int,int> at;
        for(const auto& room:rooms(p,first,last)){++a;++at[(int)(room.from/16)];if(room.who<0)continue;++s;c+=room.covered;const int hand=room.who,back=hand?0:3;const auto plays=[&](const Project& x){return topVoices(x,back,last,room.from,room.to,30).size();};
            // (emptied and locked: nobody can answer. The other hand comes back with a take of its own)
            auto empty=p;auto& taken=empty.tracks[(size_t)hand].clips[(size_t)last];taken.notes.clear();taken.locked=true;auto alone=empty;generate(empty,Scope::clip,back,last,952801);const auto around=topVoices(empty,back,last,room.from-16,room.from,30).size()+topVoices(empty,back,last,room.to,room.to+16,30).size();if(around>=5&&plays(empty)<=2){   // (a hole: it plays before and after, and not there)
                ++lost;here+=" "+std::to_string(songs[i].first)+"/"+std::to_string(songs[i].second)+" bar "+std::to_string((int)(p.sectionStart(last)/4)+(int)(room.from/16)+1);}
            auto held=p;held.tracks[(size_t)hand].clips[(size_t)last].locked=true;generate(held,Scope::clip,back,last,0);moved+=!(held.tracks[(size_t)back].clips[(size_t)last].notes==p.tracks[(size_t)back].clips[(size_t)last].notes);
            auto tight=p;for(int ti:{0,3}){auto& e=tight.tracks[(size_t)ti].engine;e.rangeLow=e.rangeHigh=std::clamp(48,e.rangeLow,e.rangeHigh);}generate(tight,Scope::section,0,last,0);size_t strokes=0;for(int ti:{0,3})strokes+=topVoices(tight,ti,last,room.from,room.to,30).size();low+=strokes==0;}
        std::lock_guard<std::mutex> lock(door);all+=a;said+=s;covered+=c;gone+=lost;other+=moved;narrow+=low;where+=here;for(const auto& e:at)places[e.first]+=e.second;}}));
    for(auto& f:work)f.get();
    std::cout<<"ANSWERS "<<said<<" of "<<all<<" rooms the melody leaves in the last drop, in "<<places.size()<<" different bars; under the other hand "<<covered<<"; the other hand gone where the answer cannot be "<<gone<<where<<", changed beside a locked answer "<<other<<", nobody playing in a narrow register "<<narrow<<"\n";
    require(all>=30&&said*20>=all*19,"where the melody leaves room a hand answers with its strokes and its shape ("+std::to_string(said)+" of "+std::to_string(all)+")");
    require(places.size()>=8,"the room is not always in the same bar ("+std::to_string(places.size())+")");
    require(covered*25<=said,"the answer is not under the other hand ("+std::to_string(covered)+" of "+std::to_string(said)+")");
    require(gone==0,"no answer, no room taken: the accompaniment stays ("+std::to_string(gone)+where+")");require(other==0,"beside a locked answer the other hand writes the song's ("+std::to_string(other)+")");require(narrow==0,"a register too narrow for the answer leaves the accompaniment ("+std::to_string(narrow)+")");
}
// WHERE THE LAST DROP RESTS: no bar of a long one is silent in most songs, and in Afro and Latin the congas answer with the strokes of what the melody said, over the rest of their bar
static void restsAndDrums(){
    constexpr size_t congaTrack=13;   // (kick, snare, clap, rim, closed and open hat, ride, shaker, tambourine, conga: the tenth lane, after keys, bass, pad and guitar)
    std::vector<std::pair<int,unsigned>> songs;for(int g=0;g<numGenres;++g)if(!isElectronicGenre(g))for(unsigned k=1;k<=(isAfroLatinGenre(g)?8u:5u);++k)songs.push_back({g,k*104729u+77u});
    std::mutex door;std::atomic<size_t> next{0};std::map<int,std::pair<int,int>> silent;int rooms=0,drums=0,loud=0,soft=0,loudN=0,softN=0;std::vector<std::future<void>> work;
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(size_t i;(i=next++)<songs.size();){auto p=samples::band(songs[i].first);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generate(p,Scope::song,0,0,songs[i].second);
        int first=-1,last=-1;for(int si=0;si<(int)p.sections.size();++si)if(p.sections[(size_t)si].type==Section::drop){if(first<0)first=si;last=si;}if(first<0||last==first)continue;const int bars=p.sections[(size_t)last].bars;
        const auto sung=[&](long a,long b){return topVoices(p,leadTrack,last,a,b,40);};int ro=0,dr=0,lo=0,so=0,ln=0,sn=0;std::vector<int> quiet;
        for(int bar=0;bar<bars;++bar)quiet.push_back(sung(bar*16L,bar*16L+14).empty());
        if(isAfroLatinGenre(songs[i].first))for(int phrase=1;phrase*4+4<bars;++phrase){const long o=phrase*64L;const bool waits=sung(o,o+14).empty()&&!sung(o+14,o+32).empty(),leaves=sung(o+32,o+60).empty()&&!sung(o+16,o+32).empty(),gives=!waits&&!leaves&&sung(o+16,o+30).empty()&&!sung(o,o+14).empty()&&!sung(o+30,o+60).empty();if(!waits&&!leaves&&!gives)continue;
            auto hook=topVoices(p,leadTrack,first,0,14,40);if(gives){hook.clear();for(const auto& e:sung(o,o+14))hook[e.first-o]=e.second;}   // (the bar it has just heard)
            if(hook.size()<3||hook.size()>6||p.tracks[congaTrack].clips[(size_t)last].notes.size()<4)continue;++ro;const long at=o+(waits?0:gives?16:32);std::map<long,int> heard;for(const auto& n:p.tracks[congaTrack].clips[(size_t)last].notes)if(const long k=(long)std::floor(n.start*4+.36)-at;k>=0&&k<14)heard[k]=std::max(heard[k],n.velocity);
            size_t met=0;for(const auto& e:heard)if(hook.count(e.first)){++met;lo+=e.second;++ln;}else{so+=e.second;++sn;}dr+=met+1>=hook.size();}
        std::lock_guard<std::mutex> lock(door);for(int bar=0;bar<bars;++bar){++silent[bar].first;silent[bar].second+=quiet[(size_t)bar];}rooms+=ro;drums+=dr;loud+=lo;soft+=so;loudN+=ln;softN+=sn;}}));
    for(auto& f:work)f.get();int worst=0,most=0;for(const auto& e:silent)if(e.second.first>=20&&e.second.second*100/e.second.first>most){most=e.second.second*100/e.second.first;worst=e.first+1;}
    std::cout<<"RESTS the bar of the last drop most often silent is "<<worst<<", in "<<most<<"% of the songs; the congas answer in "<<drums<<" of "<<rooms<<" rooms, velocity "<<(loudN?loud/loudN:0)<<" on the hook's strokes and "<<(softN?soft/softN:0)<<" beside them\n";
    require(most<=45,"the last drop does not rest in the same bar in most songs (bar "+std::to_string(worst)+", "+std::to_string(most)+"%)");
    require(rooms>=12&&drums*10>=rooms*9,"in Afro and Latin the congas answer the melody ("+std::to_string(drums)+" of "+std::to_string(rooms)+")");require(loudN&&(!softN||loud/loudN>=soft/softN+20),"and their answer stands out of their pattern");
}
// EVERY PART WRITTEN AGAIN ALONE IS THE SONG'S, note for note, and nothing else moves: the ones that once came back with a note less in the last bar of a section, and others
static void everyPartAlone(){
    std::vector<std::pair<int,unsigned>> songs{{(int)Genre::soulful,314264},{(int)Genre::chill,314264},{(int)Genre::danceStabs,209535},{(int)Genre::gospel,837909},{(int)Genre::jackinHouse,418993},{(int)Genre::pianoJack,104806},{(int)Genre::pianoJack,314264},{(int)Genre::afroHouse,209535},{(int)Genre::afroHouse,314264},{(int)Genre::latinHouse,104806},{(int)Genre::latinHouse,209535},{(int)Genre::techno,104806}};
    std::mutex door;std::atomic<size_t> next{0};std::string where;int parts=0;std::vector<std::future<void>> work;
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(size_t i;(i=next++)<songs.size();){auto p=newProject(songs[i].first);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generate(p,Scope::song,0,0,songs[i].second);std::string here;int n=0;
        for(int ti=0;ti<=leadTrack;++ti){if(ti==16)continue;auto alone=p;generate(alone,Scope::track,ti,0,0);++n;if(!sameNotes(p,alone))here+=" "+std::to_string(songs[i].first)+"/"+std::to_string(songs[i].second)+" "+p.tracks[(size_t)ti].name;}
        std::lock_guard<std::mutex> lock(door);where+=here;parts+=n;}}));for(auto& f:work)f.get();
    std::cout<<"ALONE "<<parts<<" parts written again"<<(where.empty()?", all as in the song":", unlike the song:"+where)<<"\n";require(where.empty(),"a part written again alone is the song's:"+where);
}
// NOBODY IS HELD A SEMITONE FROM THE MELODY, in the songs a review found them in and in others, and what moves by step stays
static void freeOfTheTune(){
    const std::vector<std::pair<int,unsigned>> songs{{(int)Genre::gospel,6614831},{(int)Genre::latinHouse,19791},{(int)Genre::soulful,415627},{(int)Genre::deepHouse,415627},{(int)Genre::chill,19791},{(int)Genre::chill,523722},{(int)Genre::afroHouse,209535},{(int)Genre::neoSoul,415627},{(int)Genre::gospel,418993},{(int)Genre::pianoHouse,399787},{(int)Genre::discoHouse,104806},{(int)Genre::ninetiesHouse,209535}};
    std::vector<VoiceClashes> read(songs.size());std::atomic<size_t> next{0};std::vector<std::future<void>> work;
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(size_t i;(i=next++)<songs.size();){auto p=newProject(songs[i].first);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generate(p,Scope::song,0,0,songs[i].second);read[i]=voiceClashes(p);}}));for(auto& f:work)f.get();
    int stay=0,move=0;std::string where;for(size_t i=0;i<songs.size();++i){stay+=read[i].persistent;move+=read[i].expressive;if(read[i].persistent)where+=" "+std::to_string(songs[i].first)+"/"+std::to_string(songs[i].second);}
    std::cout<<"FREE OF THE TUNE "<<stay<<" semitones held against the melody in "<<songs.size()<<" songs, "<<move<<" that resolve\n";require(stay==0,"no voice is held a semitone from the melody"+where);require(move>=6,"suspensions and appoggiaturas stay ("+std::to_string(move)+")");
}
// THE HOOK IS LEARNT, AND THE LIFT LEADS TO IT: the fifth bar of the first drop says the first one again, note for note, where the lead asks over the same chords; the riff of
// Techno and Electro comes round every two bars; no long note of the melody stays outside its chord without resolving; and the keys of a lift rise, a step back at most (a long
// one may take breath once, half way), by roads and basses that change from song to song
static void learnt(){
    std::mutex door;std::atomic<int> next{0};std::vector<std::future<void>> work;int asked=0,again=0,rounds=0,back=0,strays=0,songs=0,lifts=0,falls=0,high=0;std::set<std::string> roads,basses;int laddered=0;
    const auto step=[](double b){return (long)std::floor(b*4+.36);};
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(int i;(i=next++)<numGenres*4;){const int genre=i%numGenres;auto p=samples::band(genre);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generateNewTake(p,Scope::song,0,0,unsigned(i/numGenres)*104729u+977u);
        const bool riff=isElectronicGenre(genre),afro=isAfroLatinGenre(genre);const auto& lead=p.tracks[(size_t)leadTrack];int a=0,s=0,r=0,k=0,out=0,l=0,f=0,h=0,ladder=0;std::set<std::string> ways,lows;
        const auto bar=[&](int si,long from,long to){std::set<std::pair<long,int>> v;for(const auto& n:lead.clips[(size_t)si].notes)if(const long q=step(n.start);!n.articulationKey&&n.velocity>40&&q>=from&&q<to)v.insert({q-from,n.pitch});return v;};
        int drop=0;while(drop<(int)p.sections.size()&&p.sections[(size_t)drop].type!=Section::drop)++drop;
        if(drop<(int)p.sections.size()&&p.sections[(size_t)drop].bars>=8){const auto harmony=activeHarmony(p,drop);const double at=p.sectionStart(drop);bool same=true;for(int q=0;q<8;++q){const auto x=chordAtBeat(harmony,at+q/2.+.02),y=chordAtBeat(harmony,at+16.+q/2.+.02);same=same&&x.rootPc==y.rootPc&&x.third==y.third&&x.fifth==y.fifth&&x.seventh==y.seventh;}
            const auto first=bar(drop,0,16),fifth=bar(drop,64,80);if(!riff&&same&&first.size()>=2&&fifth.size()>=2){++a;s+=first==fifth;}
            if(riff){std::set<long> call;for(const auto& n:first)call.insert(n.first);for(long b:{2,4}){std::set<long> now;for(const auto& n:bar(drop,b*16,b*16+16))now.insert(n.first);if(call.size()<2)continue;++r;k+=now==call;}}}
        for(int si=0;si<(int)p.sections.size();++si){const auto harmony=activeHarmony(p,si);const double at=p.sectionStart(si);const auto type=p.sections[(size_t)si].type;
            if(!riff&&type!=Section::buildup){auto v=lead.clips[(size_t)si].notes;std::sort(v.begin(),v.end(),[](const Note& x,const Note& y){return x.start<y.start;});
                for(size_t j=0;j<v.size();++j){const auto& n=v[j];if(n.velocity<=40||n.articulationKey||n.length<.45)continue;const auto x=chordAtBeat(harmony,at+n.start+.06);const int iv=((n.pitch-x.rootPc)%12+12)%12;if(iv==x.seventh||iv==x.sixth||iv==x.ninth||iv==x.eleventh||iv==x.thirteenth)continue;
                    const bool foreign=x.third==4?iv==1||iv==5||iv==8:x.third==3?iv==1||iv==4||iv==8:iv==1||iv==3||iv==4||iv==8;if(!foreign||(j+1<v.size()&&v[j+1].pitch!=n.pitch&&std::abs(v[j+1].pitch-n.pitch)<=2&&v[j+1].start-n.start<2))continue;
                    const auto y=chordAtBeat(harmony,std::min(at+n.start+n.length+.05,at+p.sections[(size_t)si].bars*4.-.01));const int then=((n.pitch-y.rootPc)%12+12)%12;out+=y.rootPc==x.rootPc||(then!=0&&then!=y.third&&then!=y.fifth&&then!=y.seventh);}}
            if(type!=Section::buildup||afro||p.sections[(size_t)si].bars<4||si+1>=(int)p.sections.size()||p.sections[(size_t)si+1].type!=Section::drop)continue;const int bars=p.sections[(size_t)si].bars;std::vector<std::pair<int,int>> top;
            for(int b=0;b<bars;++b){int t=-1;for(const auto& n:p.tracks[0].clips[(size_t)si].notes)if(!n.articulationKey&&n.velocity>30&&n.start>=b*4-.1&&n.start<b*4+3.9)t=std::max(t,n.pitch);if(t>0)top.push_back({b,t});}
            if(top.size()<2)continue;++l;for(size_t j=1;j<top.size();++j)f+=top[j].second<top[j-1].second-2&&!(bars>=16&&top[j].first==bars/2);h+=top.back().second-top.front().second>=5;
            std::string road;int was=-1;for(double b=0;b<bars*4.;b+=2){const auto x=chordAtBeat(harmony,at+b+.05);if(x.rootPc!=was){road+=std::to_string(((x.rootPc-harmony.key)%12+12)%12)+" ";was=x.rootPc;}}ways.insert(road);
            std::string low;for(const auto& n:p.tracks[1].clips[(size_t)si].notes)if(!n.articulationKey&&n.start<32&&n.velocity>30)low+=std::to_string(step(n.start))+" ";lows.insert(low);++ladder;}
        std::lock_guard<std::mutex> lock(door);asked+=a;again+=s;rounds+=r;back+=k;strays+=out;++songs;lifts+=l;falls+=f;high+=h;roads.insert(ways.begin(),ways.end());basses.insert(lows.begin(),lows.end());laddered+=ladder;}}));
    for(auto& f:work)f.get();
    std::cout<<"LEARNT the fifth bar says the first again in "<<again<<" of "<<asked<<" songs; the riff comes round "<<back<<" times of "<<rounds<<"; long notes outside the chord "<<strays<<" in "<<songs<<" songs; lifts "<<lifts<<", falls over a tone "<<falls<<", climbing a fourth or more "<<high<<", roads "<<roads.size()<<", basses "<<basses.size()<<" of "<<laddered<<"\n";
    require(asked>=20&&again*10>=asked*9,"the hook is said twice before it changes ("+std::to_string(again)+" of "+std::to_string(asked)+")");require(rounds>=8&&back*10>=rounds*8,"the riff of Techno and Electro comes round ("+std::to_string(back)+" of "+std::to_string(rounds)+")");
    require(strays*2<=songs,"a long note of the melody belongs to its chord ("+std::to_string(strays)+" in "+std::to_string(songs)+" songs)");require(falls==0&&high*10>=lifts*8,"a lift rises ("+std::to_string(falls)+" falls, "+std::to_string(high)+" of "+std::to_string(lifts)+" climb)");
    require(roads.size()>=20&&basses.size()*10>=(size_t)laddered*3,"lifts take different roads ("+std::to_string(roads.size())+" roads, "+std::to_string(basses.size())+" basses)");
}
// OUTSIDE THE DROPS THE SONG SINGS TOO: the break says the drop's hook at half its speed, held, above the band and not under it; the verse has a tune that comes back; the last note of a phrase is not a click.
static void sings(){
    std::mutex door;std::atomic<int> next{0};std::vector<std::future<void>> work;double strokes=0,bars=0,dropStrokes=0,dropBars=0,sounding=0,covered=0,fromHook=0,sung=0,notes=0,tuned=0;int phrases=0,ends=0,clicks=0,songs=0,answered=0;
    const auto step=[](double b){return (long)std::floor(b*4+.36);};
    for(int w=0;w<4;++w)work.push_back(std::async(std::launch::async,[&]{for(int i;(i=next++)<numGenres*4;){const int genre=i%numGenres;if(isElectronicGenre(genre))continue;auto p=samples::band(genre);p.settings.vocalsPresent=false;p.settings.randomAutomation=false;generateNewTake(p,Scope::song,0,0,unsigned(i/numGenres)*104729u+977u);
        const auto& lead=p.tracks[(size_t)leadTrack];double st=0,ba=0,ds=0,db=0,so=0,co=0,fh=0,su=0,no=0,tu=0;int ph=0,en=0,cl=0,an=0;std::set<long> hook;std::map<long,int> tune;
        for(size_t si=0;si<p.sections.size()&&hook.empty();++si)if(p.sections[si].type==Section::drop)for(long from=0;from<128&&hook.size()<3;from+=32){hook.clear();for(const auto& n:lead.clips[si].notes)if(const long k=step(n.start)-from;!n.articulationKey&&n.velocity>40&&k>=0&&k<32)hook.insert(k);}
        for(size_t si=0;si<p.sections.size();++si){const auto type=p.sections[si].type;const int length=p.sections[si].bars;auto v=lead.clips[si].notes;v.erase(std::remove_if(v.begin(),v.end(),[](const Note& n){return n.articulationKey||n.velocity<=40;}),v.end());std::sort(v.begin(),v.end(),[](const Note& a,const Note& b){return a.start<b.start;});if(v.empty()||length<8)continue;
            std::set<long> on;for(const auto& n:v)on.insert(step(n.start));if(type==Section::drop){ds+=(double)on.size();db+=length;}
            if(type==Section::main){for(int b=0;b+4<=length;b+=4){std::map<long,int> now;for(const auto& n:v)if(const long k=step(n.start)-b*16L;k>=0&&k<32)now[k]=std::max(now[k],n.pitch);if(now.size()<3)continue;if(tune.empty()){tune=now;continue;}++ph;no+=(double)(now.size()+tune.size())/2;for(const auto& n:now){const auto x=tune.find(n.first);tu+=x!=tune.end()&&x->second==n.second;}}
                for(size_t k=0;k<v.size();++k)if((k+1<v.size()?v[k+1].start:length*4.)-v[k].start>=2){++en;cl+=v[k].length<.13;}}
            if(type!=Section::breakdown)continue;st+=(double)on.size();ba+=length;for(const auto k:on){++su;const long at=k%64/2;fh+=k%2==0&&(hook.count(at)||hook.count(at+16));}
            for(const auto& n:v)for(double b=n.start+.05;b<n.start+n.length-.05;b+=.25){++so;bool above=false;for(int ti:{0,2,3})for(const auto& o:p.tracks[(size_t)ti].clips[si].notes)above=above||(!o.articulationKey&&o.velocity>40&&o.pitch>n.pitch&&o.start<=b&&o.start+o.length>b);co+=above;}
            // the piano speaks where the lead is silent for two bars
            for(int b=2;b+2<=length;b+=2){const double from=b*4.;if(std::any_of(v.begin(),v.end(),[&](const Note& n){return n.start<from+7.9&&n.start+n.length>from+.05;}))continue;std::set<long> hits;for(const auto& n:p.tracks[0].clips[si].notes)if(!n.articulationKey&&n.velocity>40&&n.start>=from-.1&&n.start<from+7.9)hits.insert(step(n.start));an+=hits.size()>=4;}}
        std::lock_guard<std::mutex> lock(door);strokes+=st;bars+=ba;dropStrokes+=ds;dropBars+=db;sounding+=so;covered+=co;fromHook+=fh;sung+=su;notes+=no;tuned+=tu;phrases+=ph;ends+=en;clicks+=cl;answered+=an;++songs;}}));
    for(auto& f:work)f.get();const auto percent=[](double a,double b){return (int)std::lround(100*a/std::max(1.,b));};
    std::cout<<"SINGS the break's lead strikes "<<strokes/std::max(1.,bars)<<" times a bar, the drop's "<<dropStrokes/std::max(1.,dropBars)<<"; "<<percent(fromHook,sung)<<"% of its strokes are the hook's at half speed; the band is above it "<<percent(covered,sounding)<<"% of the time; the piano answers "<<answered<<" times; the verse's tune comes back in "<<phrases<<" phrases with "<<percent(tuned,notes)<<"% of its notes; phrases that end on a click "<<clicks<<" of "<<ends<<", in "<<songs<<" songs\n";
    require(strokes/std::max(1.,bars)<.7*dropStrokes/std::max(1.,dropBars)&&fromHook>=.8*sung,"the break sings the hook, slowly ("+std::to_string(percent(fromHook,sung))+"%)");require(covered<=.3*sounding,"the break's melody is on top ("+std::to_string(percent(covered,sounding))+"% covered)");
    require(phrases>=60&&tuned>=.6*notes,"the verse has a tune that comes back ("+std::to_string(percent(tuned,notes))+"% of its notes)");require(ends>=100&&clicks*20<=ends,"a phrase does not end on a click ("+std::to_string(clicks)+" of "+std::to_string(ends)+")");
}
int main(int argc,char** argv){const std::string part=argc>1?argv[1]:"";try{
    if(part!="--choice"){std::vector<std::future<void>> parts;for(auto* f:{readings,motifs,exchange,hands,percussion,drafts,underSinger,openLow})parts.push_back(std::async(std::launch::async,f));voices();talks();develops();answers();freeOfTheTune();restsAndDrums();learnt();sings();everyPartAlone();for(auto& x:parts)x.get();}
    if(part=="--band"){std::cout<<"Band checks passed\n";return 0;}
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
    // (that is the players' doing; a producer also gives a hand a figure of its own, a pulse or a held chord, and the hook is met less often, not never)
    for(bool produced:{false,true}){double theme=0;int n=0;for(int genre=0;genre<numGenres;++genre){for(unsigned seed=1;seed<=3;++seed){auto p=produced?newProject(genre):samples::band(genre);generate(p,Scope::song,0,0,seed*7717u);theme+=reviewSong(p).themeBeat;++n;}}
        std::cout<<"THEME "<<theme/n<<"\n";require(theme/n>=(produced?.45:.75),"the hook goes round the band");}
    std::cout<<"Song choice checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}}
