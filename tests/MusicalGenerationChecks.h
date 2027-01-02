// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <map>
#include <set>
#include <chrono>
#include "SampleSongs.h"
namespace musicalchecks {
using Signature=std::vector<std::pair<int,int>>;
inline Signature signature(const fga::Clip& clip){
    Signature result;int first=-1;
    for(const auto& n:clip.notes){if(first<0)first=n.pitch;result.emplace_back((int)std::lround(n.start*4),n.pitch-first);}
    return result;
}
inline void verify(){
    using namespace fga;
    // The sung hook passes through the band before the first drop. A wide
    // voicing must not pin the whole guitar call to one pitch.
    for(unsigned seed:{19791u,23151u,100321u}){
        auto song=samples::band(int(Genre::soulful));
        generate(song,Scope::song,0,0,seed);
        int drop=0;
        while(drop<int(song.sections.size())&&song.sections[drop].type!=Section::drop)++drop;
        int br=drop-1;
        while(br>=0&&song.sections[br].type!=Section::breakdown)--br;
        check(br>=0&&drop<int(song.sections.size()),"Soulful fixture has break and drop");
        std::vector<int> head,call;
        std::set<int> pitches;
        for(auto n:song.tracks[leadTrack].clips[drop].notes)
            if(n.start<3.96)head.push_back(int(std::lround(4*n.start)));
        for(auto n:song.tracks[3].clips[br].notes)if(n.start>=7.96&&n.start<11.96){
            call.push_back(int(std::lround(4*(n.start-8))));
            pitches.insert(n.pitch);
        }
        check(head==call&&pitches.size()>1,"guitar anticipates the drop rhythm with moving pitches");
        for(auto n:song.tracks[leadTrack].clips[br].notes)
            check(n.start<7.96||n.start>=15.96,"lead leaves the band exchange clear");
        // In the lead rest the piano carries the drop's rhythm before the
        // guitar answers with the second cell, fitted to the verse chords.
        int verse=0;
        while(verse<drop&&song.sections[verse].type!=Section::main)++verse;
        check(verse<drop,"Soulful fixture has an instrumental verse");
        std::vector<int> answer,tail;
        for(auto n:song.tracks[leadTrack].clips[drop].notes)
            if(n.start>=4&&n.start<7.96)tail.push_back(int(std::lround(4*n.start)));
        for(auto n:song.tracks[3].clips[verse].notes)if(n.start>=7.96&&n.start<11.96){
            answer.push_back(int(std::lround(4*n.start)));
            const auto ch=chordAtBeat(activeHarmony(song,verse),song.sectionStart(verse)+n.start+.005);
            const int iv=(n.pitch-ch.rootPc+120)%12;
            check(iv==0||iv==ch.third||iv==ch.fifth||iv==ch.seventh,"verse answer follows local harmony");
        }
        check(!answer.empty()&&answer.size()==tail.size(),"guitar plays one answer");
        for(size_t i=1;i<answer.size();++i)
            check(answer[i]-answer.front()==tail[i]-tail.front(),"answer preserves the drop spacing");
        std::set<int> keys;
        for(auto n:song.tracks[0].clips[verse].notes)
            if(n.start<8&&n.pitch>=66)keys.insert(int(std::lround(4*n.start)));
        check(!keys.empty(),"piano asks the question");
        // The first shared stroke can be too late in bar one for the
        // entire question. In that case the next bass turn owns the call.
        check(std::any_of(keys.begin(),keys.end(),[&](int origin){
            // (the guitar enters on the third bar: of a hook that begins too late to be whole, the piano asks with all the
            // notes that come before it, three at least)
            const auto end=std::find_if(head.begin(),head.end(),[&](int step){return origin+step-head.front()>=31;});
            return (end==head.end()||end-head.begin()>=3)&&std::all_of(head.begin(),end,[&](int step){
                return keys.count(origin+step-head.front())>0;
            });
        }),"piano preserves the hook spacing before the guitar enters");
        auto before=midiFile(song);
        generate(song);
        check(midiFile(song)==before,"band exchange stable on Apply");
    }
    // Keep the drop entry and develop its inner reply. These two songs
    // have opposite opening intervals and land on different accents.
    for(unsigned seed:{1124498u,126707u}){
        auto song=samples::band(int(Genre::soulful));
        generate(song,Scope::song,0,0,seed);
        std::vector<int> drops;
        for(int i=0;i<int(song.sections.size());++i)
            if(song.sections[i].type==Section::drop)drops.push_back(i);
        check(drops.size()==2,"return fixture has two drops");
        auto bar=[&](int section,int index){
            Signature notes;
            for(const auto& n:song.tracks[leadTrack].clips[section].notes){
                const int step=int(std::lround(4*n.start))-16*index;
                if(step>=0&&step<16)notes.emplace_back(step,n.pitch);
            }
            return notes;
        };
        const auto head=bar(drops.front(),0);
        // The reply is in the seventh bar, or in the eighth when the melody
        // leaves the seventh to a hand, which then plays the bar in between.
        const bool waits=bar(drops.back(),6).empty();
        const auto answer=bar(drops.back(),waits?7:6);
        if(waits){
            int strokes=0;
            for(int hand:{0,3}){
                std::set<int> steps;
                for(const auto& n:song.tracks[hand].clips[drops.back()].notes)
                    if(const int step=int(std::lround(4*n.start))-96;step>=0&&step<16)steps.insert(step);
                int met=0;for(const auto& n:bar(drops.back(),5))met+=int(steps.count(n.first));
                int hook=0;for(const auto& n:head)hook+=int(steps.count(n.first));
                strokes=std::max({strokes,met,hook});
            }
            check(strokes>=3,"a hand answers in the bar the melody leaves");
        }
        check(head==bar(drops.back(),0),"the opening call survives the return");
        check(answer.size()>=2&&head.size()>=2&&answer.front().first>head.front().first,
              "return leaves room between the bridge and its reply");
        // (a tune says a note again as often as it goes to another: the reply may stay where the call moved, it does not go the other way)
        check((head[1].second-head[0].second)*(answer[1].second-answer[0].second)>=0,
              "the developed reply carries the opening direction");
        const auto lead=song.tracks[leadTrack].clips;
        generate(song,Scope::track,leadTrack,0,0);
        check(lead==song.tracks[leadTrack].clips,"return stays stable on lead Apply");
    }
    // It is a leaning and not a rule: over many songs the reply sets off the way the hook did clearly more often than the other way.
    {
        int same=0,other=0;
        for(unsigned i=0;i<40;++i){
            auto song=samples::band(int(Genre::soulful));
            generate(song,Scope::song,0,0,i*104807u+77u);
            std::vector<int> drops;
            for(int si=0;si<int(song.sections.size());++si)
                if(song.sections[si].type==Section::drop)drops.push_back(si);
            if(drops.size()<2||song.sections[drops.back()].bars<8)continue;
            const auto opens=[&](int section,int index){
                std::vector<int> line;
                for(const auto& n:song.tracks[leadTrack].clips[section].notes){
                    const int step=int(std::lround(4*n.start))-16*index;
                    if(step>=0&&step<16)line.push_back(n.pitch);
                }
                return line.size()<2?0:line[1]-line[0];
            };
            const int call=opens(drops.front(),0),sixth=opens(drops.back(),6);
            const int turn=call*(sixth?sixth:opens(drops.back(),7));
            same+=turn>0;other+=turn<0;
        }
        if(same<15||same*2<other*3)std::cout<<"replies the way of the hook "<<same<<", the other way "<<other<<"\n";
        check(same>=15&&same*2>=other*3,"replies lean toward the direction of the hook");
    }
    // Two different lead releases give the bass different reply rhythms.
    struct Reply {unsigned seed;int step,spacing;};
    for(const auto& example:{Reply{816657u,54,6},Reply{110866u,55,7}}){
        auto song=samples::band(deepHouseGenre);
        generate(song,Scope::song,0,0,example.seed);
        int si=0;
        while(si<int(song.sections.size()) && song.sections[si].type!=Section::drop)++si;
        check(si<int(song.sections.size()),"Deep fixture has a drop");
        const auto& bass=song.tracks[1].clips[si].notes;
        const auto& lead=song.tracks[leadTrack].clips[si].notes;
        const auto& kick=song.tracks[4].clips[si].notes;
        bool answered=false;
        for(size_t j=1;j<bass.size();++j){
            const auto& n=bass[j];
            if(std::lround(4*n.start)!=example.step)continue;
            check(std::lround(4*(n.start-bass[j-1].start))==example.spacing,"Deep keeps the reply spacing");
            const auto ch=chordAtBeat(activeHarmony(song,si),song.sectionStart(si)+n.start);
            const int iv=(n.pitch-ch.rootPc+120)%12;
            check(iv==0||iv==ch.third||iv==ch.fifth,"Deep response uses the current triad");
            check(bass[j-1].start+bass[j-1].length<n.start,"the bass releases before its reply");
            for(const auto& l:lead)check(l.start+l.length<=n.start||l.start>=n.start+n.length,"Deep reply stays in the lead rest");
            for(const auto& k:kick)check(std::abs(n.start-k.start)>.1,"Deep reply avoids the kick");
            answered=true;
        }
        check(answered,"the pedal answers the lead in its own rhythm");
        const auto original=midiFile(song);
        generate(song,Scope::clip,1,si,0);
        check(original==midiFile(song),"Deep bass response survives clip Apply");
    }
    // A rolled chord crossing a quantisation boundary used to retrigger
    // every pitch within 10-12 ms in the closing bar of the phrase.
    for(const auto& example:{std::pair{Genre::pianoHouse,34},std::pair{Genre::soulful,36}}){
        auto song=samples::band(int(example.first));
        generate(song,Scope::song,0,0,19791u);
        const auto& keys=song.tracks[0].clips;
        const double start=4.*(example.second-1);
        std::map<int,double> previous;
        int attacks=0;
        double head=-1.;
        for(int i=0;i<int(keys.size());++i)for(const auto& n:keys[i].notes){
            const auto time=song.clipStart(0,i)+n.start;
            if(time<start+1.-1./32. || time>=start+3.-1./32.)continue;
            if(time-head>=1./12.){head=time;++attacks;}
            check(!previous.count(n.pitch)||time-previous[n.pitch]>=1./12.,
                  "a rolled voicing must not double-trigger the same key");
            previous[n.pitch]=time;
        }
        check(attacks>=2 && previous.size()>=3,"keep a voiced rhythmic answer");
        const auto saved=keys;
        applyInstrumentChange(song,0,false);
        check(song.tracks[0].clips==saved,"Apply preserves performed chord responses");
    }
    {   // the songs the distribution checks below share, written once on all cores
        std::vector<samples::Key> keys;
        auto add=[&](std::vector<samples::Key> more){keys.insert(keys.end(),more.begin(),more.end());};
        add(samples::grid({int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse),int(Genre::pianoHouse),int(Genre::latinHouse)},24));
        add(samples::grid({deepHouseGenre,int(Genre::chill),technoGenre,electroHouseGenre},16));
        add(samples::grid({int(Genre::jackinHouse),int(Genre::pianoJack),afroHouseGenre,int(Genre::neoSoul),int(Genre::ninetiesHouse)},12));
        add(samples::grid({int(Genre::pianoHouse),int(Genre::soulful),int(Genre::jackinHouse),int(Genre::discoHouse),int(Genre::neoSoul)},6,true));
        add(samples::grid({int(Genre::ukGarage),int(Genre::danceStabs)},6));
        samples::prepare(keys);
    }
    // the drop is the song's peak in every song of every genre, not on average: per bar, the played energy of the
    // drops (every attack weighted by its velocity, FX aside) stays above the verses'
    for(int g=0;g<numGenres;++g){double genreRatio=0;int genreSongs=0;for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);
        auto energy=[&](Section type){double sum=0,bars=0;for(size_t s=0;s<song.sections.size();++s){if(song.sections[s].type!=type)continue;bars+=song.sections[s].bars;
            for(int ti=0;ti<(int)song.tracks.size();++ti){if(ti==16||song.tracks[(size_t)ti].mute)continue;for(const auto& n:song.tracks[(size_t)ti].clips[s].notes)sum+=n.velocity/127.;}}return bars>0?sum/bars:0.;};
        const double verse=energy(Section::main),drop=energy(Section::drop);
        if(verse>0&&drop>0)check(drop>=1.03*verse,"every song's drop carries more played energy per bar than its verses, in every genre");
        // and in density, not only in loudness: the drop leads the verses by the song's declared target, without tolerance (an attack:
        // a part's onset on the 16th grid, every voice of a chord together)
        auto attacks=[&](Section type){double sum=0,bars=0;for(size_t s=0;s<song.sections.size();++s){if(song.sections[s].type!=type)continue;bars+=song.sections[s].bars;const double s0=song.sectionStart((int)s),s1=s0+song.sections[s].bars*4.;
            for(int ti=0;ti<(int)song.tracks.size();++ti){if(ti==16||song.tracks[(size_t)ti].mute)continue;std::set<long> on;const auto& t=song.tracks[(size_t)ti];
                for(size_t ci=0;ci<t.clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:t.clips[ci].notes){const double b=at+n.start;if(b>=s0-1e-6&&b<s1-1e-6)on.insert(std::lround(b*4));}}sum+=(double)on.size();}}return bars>0?sum/bars:0.;};
        const double va=attacks(Section::main),da=attacks(Section::drop);
        if(va>0&&da>0){check(da>=songDropTarget(song)*va-1e-9,"every song's drop strikes at least as many attacks a bar as its verses, on the finished parts");genreRatio+=da/va;++genreSongs;}}
        if(genreSongs)check(genreRatio/genreSongs>=1.,"on average each genre's drops strike more attacks a bar than its verses");}
    // A phrase-ending stress can revoice the groove without moving
    // the kick. The next hook replies in the player's own vocabulary.
    for(const auto& item:std::vector<std::pair<Genre,std::vector<int>>>{
            {Genre::ukGarage,{211,214,216,222}},
            {Genre::pianoHouse,{208,210,212,214,216,220}}}){
        auto song=samples::band(int(item.first));
        generate(song,Scope::song,0,0,90001u);
        int si=0;
        if(item.first==Genre::pianoHouse){
            si=int(song.sections.size())-1;
            while(si>=0&&song.sections[si].type!=Section::drop)--si;
        }else while(si<int(song.sections.size())&&song.sections[si].type!=Section::drop)++si;
        check(si>=0&&si<int(song.sections.size()),"phrase fixture has a drop");
        std::vector<int> reply;
        const auto lead=song.tracks[leadTrack].clips;
        for(const auto& note:lead[si].notes){
            const int step=int(std::floor(note.start*4+.36));
            if(step>=208&&step<224)reply.push_back(step);
        }
        check(reply==item.second,"inner answer follows the genre and the band's phrase");
        const auto kick=song.tracks[4].clips;
        generate(song,Scope::track,leadTrack,0,0);
        check(song.tracks[leadTrack].clips==lead&&song.tracks[4].clips==kick,"lead Apply preserves the phrase and pulse");
    }
    // THE SONG'S CHARACTER is written, not only played: in the same genre a minimal song strikes clearly fewer melodic attacks a bar
    // than a syncopated or driving one, every character is drawn, and APPLY gives every take back as it was generated
    {double few=0,many=0;int nFew=0,nMany=0;std::set<int> drawn;
     for(unsigned seed=1;seed<=200;++seed){auto probe=samples::band((int)Genre::jackinHouse);probe.settings.seed=seed*7717U;drawn.insert(songCharacterIndex(probe));}
     for(int g=0;g<numGenres;++g)for(unsigned seed=1;seed<=60;++seed){auto probe=samples::band(g);probe.settings.seed=seed*7717U;drawn.insert(songCharacterIndex(probe));}
     check(drawn.size()==6,"every character is drawn somewhere");
     for(int g:{(int)Genre::pianoHouse,(int)Genre::pianoJack,(int)Genre::ukGarage})for(int side=0;side<2;++side){int made=0;
        for(unsigned seed=1;seed<=60&&made<4;++seed){auto song=samples::band(g);song.settings.randomAutomation=false;song.settings.seed=seed*7717U;const int who=songCharacterIndex(song);if(side==0?who!=4:who!=0&&who!=3)continue;++made;
            generate(song,Scope::song,0,0,seed*7717U);double attacks=0,bars=0;for(const auto& sec:song.sections)if(sec.type==Section::main||sec.type==Section::drop)bars+=sec.bars;
            for(int ti:{0,1,3}){std::set<long> on;for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const double b=at+n.start;const int si=song.sectionAtBeat(b+.03);
                if(si>=0&&(song.sections[(size_t)si].type==Section::main||song.sections[(size_t)si].type==Section::drop))on.insert(std::lround(b*4));}}attacks+=(double)on.size();}
            if(side==0){few+=attacks/bars;++nFew;}else{many+=attacks/bars;++nMany;}
            // one stroke, not two: no key or string is struck twice within an eighth of a beat (a click before the chord)
            for(int ti:{0,3})for(const auto& c:song.tracks[(size_t)ti].clips){std::map<int,double> last;bool twice=false;for(const auto& n:c.notes){const auto it=last.find(n.pitch);twice=twice||(it!=last.end()&&n.start-it->second<.1);last[n.pitch]=n.start;}check(!twice,"no chord is struck twice a hair apart");}
            if(made==1){auto again=song;generate(again);bool same=true;for(size_t ti=0;ti<song.tracks.size();++ti)for(size_t ci=0;ci<song.tracks[ti].clips.size();++ci)same=same&&song.tracks[ti].clips[ci].notes==again.tracks[ti].clips[ci].notes;check(same,"APPLY keeps the character's writing as generated");}}}
     std::cout<<"CHARACTER minimal="<<(nFew?few/nFew:0)<<" driving/syncopated="<<(nMany?many/nMany:0)<<" attacks a bar ("<<nFew<<'/'<<nMany<<")\n";
     check(nFew>0&&nMany>0&&few/nFew<.93*many/nMany,"a minimal song strikes fewer attacks a bar than a driving or syncopated one");}
    // THE PIANIST AND THE LAST DROP: inside a bar the keys rarely strike the very same voicing twice running (they did a quarter of the
    // time), the electronic stab turns every fourth bar, and the last drop is never thinner than the first
    {double again=0,pairs=0,firstDrop=0,lastDrop=0;int grown=0,songs=0;
     for(int g=0;g<numGenres;++g)for(unsigned seed:{7717U,15434U}){auto song=samples::band(g);song.settings.randomAutomation=false;generate(song,Scope::song,0,0,seed);const bool machine=isElectronicGenre(g);
        std::map<long,std::set<int>> struck;int turned=0,lines=0;
        for(size_t ci=0;ci<song.tracks[0].clips.size();++ci){const double at=song.clipStart(0,(int)ci);for(const auto& n:song.tracks[0].clips[ci].notes){const int si=song.sectionAtBeat(at+n.start+.03);
            if(si>=0&&(song.sections[(size_t)si].type==Section::main||song.sections[(size_t)si].type==Section::drop))struck[(long)std::floor((at+n.start)*4+.36)].insert(n.pitch);}}
        const std::set<int>* before=nullptr;long was=-99;for(const auto& [k,v]:struck){if(before&&k/16==was/16){if(machine){++lines;turned+=v!=*before;}else{++pairs;again+=v==*before;}}before=&v;was=k;}
        if(machine&&lines>40)check(turned>0,"the electronic stab turns inside its loop");
        int first=-1,last=-1,drops=0;for(int si=0;si<(int)song.sections.size();++si)if(song.sections[(size_t)si].type==Section::drop){if(si==0||song.sections[(size_t)si-1].type!=Section::drop)++drops;if(first<0)first=si;last=si;}
        if(drops<2)continue;auto rate=[&](int si){double count=0;for(size_t ti=4;ti<16;++ti)if(!song.tracks[ti].mute&&si<(int)song.tracks[ti].clips.size())count+=(double)song.tracks[ti].clips[(size_t)si].notes.size();return count/song.sections[(size_t)si].bars;};
        const double a=rate(first),b=rate(last);firstDrop+=a;lastDrop+=b;++songs;grown+=b>=a;}
     std::cout<<"PIANIST same voicing again="<<again/std::max(1.,pairs)<<" LAST DROP drums "<<firstDrop/std::max(1,songs)<<" -> "<<lastDrop/std::max(1,songs)<<" a bar, grown "<<grown<<'/'<<songs<<'\n';
     check(pairs>0&&again/pairs<.2,"the keys rarely strike the same voicing twice running inside a bar");
     check(songs>0&&lastDrop>firstDrop&&grown>=songs*3/4,"the last drop is fuller than the first");}
}
// The second half runs as a test of its own, beside the first.
inline void verifyBand(){
    using namespace fga;
    // THE DRUMMER'S HAT: in the played styles the hats (closed and open) repeat the bar before them now and then, the way a
    // drummer does: neither a loop nor a new bar every time
    {double same=0,pairs=0;for(int g:{(int)Genre::soulful,deepHouseGenre,(int)Genre::gospel,(int)Genre::discoHouse,(int)Genre::neoSoul,(int)Genre::chill})for(unsigned seed:{7717U,15434U,23151U}){
        auto song=samples::band(g);generate(song,Scope::song,0,0,seed);std::map<long,std::set<int>> bars;
        for(int ti:{8,9})if(!song.tracks[(size_t)ti].mute)for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const auto type=song.sections[ci].type;if(type!=Section::main&&type!=Section::drop)continue;
            const long at=std::lround(song.clipStart(ti,(int)ci)/4);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const long k=(long)std::floor(n.start*4+.36);bars[(long)ci*1000+at+k/16].insert((int)(k%16)+(ti==9?16:0));}}
        for(auto it=bars.begin();it!=bars.end();++it){const auto next=std::next(it);if(next==bars.end()||next->first!=it->first+1)continue;++pairs;same+=it->second==next->second;}}
     std::cout<<"DRUMMER'S HAT same bar again="<<same/std::max(1.,pairs)<<'\n';
     check(pairs>0&&same/pairs>.08&&same/pairs<.5,"the hat varies like a drummer: neither a loop nor a new bar every time");}
    // THE OPENING IS THE SONG'S OWN: some songs start on the kick, others bring it in on a four-bar line over hats that keep the count (never
    // an empty bar, never a softer kick), and one lane regenerated alone lands on the same entrance. The snare of Neo Soul and Chill
    // keeps its backbeats and plays soft strokes between them
    {int late=0,onOne=0,songs=0;for(int g=0;g<(int)genres().size();++g)for(unsigned seed:{1U,2U,3U,4U}){auto song=samples::band(g);generate(song,Scope::song,0,0,104729U*seed+7919U*(unsigned)g);if(song.sections[0].type!=Section::intro)continue;++songs;
        const auto& kick=song.tracks[4].clips[0].notes;check(!kick.empty(),"the kick is in the intro");double in=1e9;for(const auto& n:kick)in=std::min(in,n.start);const int bar=(int)std::floor((in+.1)/4);(bar?late:onOne)++;
        check(bar%4==0&&bar<song.sections[0].bars,"the kick comes in on a four-bar line");
        for(int b=0;b<bar;++b){int best=0;for(int ti=5;ti<16;++ti){int hits=0;for(const auto& n:song.tracks[(size_t)ti].clips[0].notes)hits+=n.start>=b*4-.1&&n.start<b*4+3.9;best=std::max(best,hits);}check(best>=3,"an opening without the kick keeps the count");}
        if(bar){auto again=song;generate(again,Scope::clip,4,0,0);double back=1e9;for(const auto& n:again.tracks[4].clips[0].notes)back=std::min(back,n.start);check(std::abs(back-in)<.1,"the kick regenerated alone comes in where the song has it");}}
     std::cout<<"OPENINGS kick from the one "<<onOne<<" later "<<late<<" of "<<songs<<'\n';check(late*8>=songs&&onOne*3>=songs,"openings differ from song to song");
     for(int g:{(int)Genre::neoSoul,(int)Genre::chill}){int soft=0,back=0,bars=0;for(unsigned seed:{7717U,15434U}){auto song=samples::band(g);generate(song,Scope::song,0,0,seed);
        for(size_t ci=0;ci<song.sections.size();++ci)if(song.sections[ci].type==Section::main||song.sections[ci].type==Section::drop){bars+=song.sections[ci].bars;for(const auto& n:song.tracks[5].clips[ci].notes)(n.velocity<72?soft:back)++;}}
        std::cout<<"SNARE g"<<g<<" soft a bar="<<soft/(double)bars<<" loud="<<back/(double)bars<<'\n';check(soft>bars*.5&&soft<bars*4,"the drummer's soft snare strokes sit between the backbeats");}}
    // ONE RECALL POLICY, measured after the whole pipeline on every song of the samples: at each recall (the head of
    // every sixteen bars of a drop) the answer bar keeps the song's contour (intervals' direction and 16th rhythm of its
    // first notes) in nearly every recall, in every genre (Techno and Electro through their two-bar riff)
    {double sum=0;int genres=0;
     for(int g=0;g<numGenres;++g){int n=0,best=0;std::map<std::pair<std::vector<int>,std::vector<int>>,int> count;
        for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);std::vector<std::pair<double,int>> line;
            for(size_t ci=0;ci<song.tracks[leadTrack].clips.size();++ci){const double at=song.clipStart(leadTrack,(int)ci);for(const auto& x:song.tracks[leadTrack].clips[ci].notes)line.push_back({at+x.start,x.pitch});}
            std::sort(line.begin(),line.end());std::map<std::pair<std::vector<int>,std::vector<int>>,int> mine;
            for(int s=0;s<(int)song.sections.size();++s){if(song.sections[(size_t)s].type!=Section::drop)continue;
                for(int ph=0;ph*8<song.sections[(size_t)s].bars;ph+=2){const double w=song.sectionStart(s)+ph*32.;std::pair<std::vector<int>,std::vector<int>> sig;int prev=-1,k=0;
                    for(const auto& [b,q]:line){if(b<w+4-.1||b>=w+8-.1||k>=5)continue;if(prev>=0)sig.first.push_back((q>prev)-(q<prev));sig.second.push_back((int)std::lround((b-w)*4));prev=q;++k;}
                    if(sig.second.size()>=3){++mine[sig];++n;}}}
            int top=0;for(const auto& [k,c]:mine)top=std::max(top,c);best+=top;}
        if(n>=6){sum+=double(best)/n;++genres;}}
     check(genres>0&&sum/genres>=.85,"the hook's answer bar returns with its contour at nearly every recall, in every genre");}
    // THE SIGNATURE IN FULL, after the whole pipeline: both bars of every recall (head and answer, the first five notes of
    // each), by their exact intervals and 16th onsets, equal the song's most common statement in most recalls; Latin,
    // Techno and Electro included
    {double sum=0,lowest=1;int genres=0;
     for(int g=0;g<numGenres;++g){int n=0,best=0;
        for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);std::vector<std::pair<double,int>> line;
            for(size_t ci=0;ci<song.tracks[leadTrack].clips.size();++ci){const double at=song.clipStart(leadTrack,(int)ci);for(const auto& x:song.tracks[leadTrack].clips[ci].notes)line.push_back({at+x.start,x.pitch});}
            std::sort(line.begin(),line.end());std::map<std::pair<std::vector<int>,std::vector<int>>,int> mine;
            for(int s=0;s<(int)song.sections.size();++s){if(song.sections[(size_t)s].type!=Section::drop)continue;
                for(int ph=0;ph*8<song.sections[(size_t)s].bars;ph+=2){const double w=song.sectionStart(s)+ph*32.;std::pair<std::vector<int>,std::vector<int>> sig;
                    for(int bar=0;bar<2;++bar){int prev=-1,k=0;for(const auto& [b,q]:line){if(b<w+bar*4-.1||b>=w+bar*4+4-.1||k>=5)continue;if(prev>=0)sig.first.push_back(q-prev);sig.second.push_back((int)std::lround((b-w)*4));prev=q;++k;}}
                    if(sig.second.size()>=5){++mine[sig];++n;}}}
            int top=0;for(const auto& [k,c]:mine)top=std::max(top,c);best+=top;}
        if(n>=6){const double r=double(best)/n;sum+=r;lowest=std::min(lowest,r);++genres;}}
     check(genres>0&&sum/genres>=.82&&lowest>=.65,"the hook's two-bar signature returns with its exact pitches and rhythm at most recalls, in every genre");}
    // SISTER ROWS SOUND APART, by their notes alone (no tempo, no swing, no scale or chord settings): Dance Stabs, Techno and
    // Electro, and Afro and Latin. Each song's drop onset profile of every generated part (the rim over the two-bar clave)
    // and the interval profile of the bass and the lead; leave one out, nearest genre centroid: four songs in five land in their own genre
    {int ok=0,all=0;const std::vector<std::vector<int>> groups{{(int)Genre::danceStabs,technoGenre,electroHouseGenre},{afroHouseGenre,latinHouseGenre}};
     auto feature=[](const Project& p){std::vector<double> f;
        for(int ti:{0,1,2,3,leadTrack,4,5,6,7,8,9,10,11,12,13,14,15}){const int width=ti==7?32:16;std::vector<double> h((size_t)width,0);double bars=0;
            for(size_t s=0;s<p.sections.size();++s){if(p.sections[s].type!=Section::drop)continue;bars+=p.sections[s].bars;const double s0=p.sectionStart((int)s),s1=s0+p.sections[s].bars*4.;
                for(size_t ci=0;ci<p.tracks[(size_t)ti].clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& n:p.tracks[(size_t)ti].clips[ci].notes){const double b=at+n.start;if(b>=s0&&b<s1)h[(size_t)(std::lround((b-s0)*4)%width)]+=1;}}}
            for(double x:h)f.push_back(bars>0?x/bars:0.);}
        for(int ti:{1,leadTrack}){std::vector<double> iv(12,0);double n=0;for(size_t s=0;s<p.sections.size();++s){if(p.sections[s].type!=Section::drop)continue;const double s0=p.sectionStart((int)s),s1=s0+p.sections[s].bars*4.;int prev=-1;
            for(size_t ci=0;ci<p.tracks[(size_t)ti].clips.size();++ci){const double at=p.clipStart(ti,(int)ci);for(const auto& x:p.tracks[(size_t)ti].clips[ci].notes){const double b=at+x.start;if(b<s0||b>=s1)continue;if(prev>=0){iv[(size_t)std::min(11,std::abs(x.pitch-prev))]+=1;n+=1;}prev=x.pitch;}}}
            for(double x:iv)f.push_back(n>0?2*x/n:0.);}
        return f;};
     for(const auto& group:groups){std::vector<std::vector<std::vector<double>>> songs(group.size());
        for(size_t i=0;i<group.size();++i)for(unsigned seed=1;seed<=6;++seed)songs[i].push_back(feature(samples::song(group[i],seed)));
        for(size_t i=0;i<group.size();++i)for(size_t k=0;k<songs[i].size();++k){double best=1e18;size_t bestGenre=0;
            for(size_t j=0;j<group.size();++j){std::vector<double> c(songs[j][0].size(),0.);int n=0;for(size_t m=0;m<songs[j].size();++m){if(j==i&&m==k)continue;for(size_t d=0;d<c.size();++d)c[d]+=songs[j][m][d];++n;}
                double dist=0;for(size_t d=0;d<c.size();++d){const double x=c[d]/n-songs[i][k][d];dist+=x*x;}if(dist<best){best=dist;bestGenre=j;}}
            ++all;if(bestGenre==i)++ok;}}
     check(all>0&&ok*5>=all*4,"sister genre rows (Dance Stabs, Techno, Electro; Afro, Latin) are told apart by their material");}
    // THE BAND CROSSES THE SECTION LINE: outside Afro and Latin (the tumbao already anticipates), where a verse, a drop or a
    // breakdown runs straight into a verse or a drop, the bass leads in on the last 8th in most of the lines
    {int lines=0,led=0;for(int g=0;g<numGenres;++g){if(g==afroHouseGenre||g==latinHouseGenre||g==technoGenre||g==electroHouseGenre)continue;for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);
        for(int si=0;si+1<(int)song.sections.size();++si){const auto& sec=song.sections[(size_t)si];const auto nt=song.sections[(size_t)si+1].type;
            if((nt!=Section::main&&nt!=Section::drop)||(sec.type!=Section::main&&sec.type!=Section::drop&&sec.type!=Section::breakdown)||sec.dropGap>0||sec.preDropSilence||sec.bars<4)continue;
            const double line=song.sectionStart(si+1);bool hit=false;for(size_t ci=0;ci<song.tracks[1].clips.size();++ci){const double at=song.clipStart(1,(int)ci);for(const auto& n:song.tracks[1].clips[ci].notes){const double b=at+n.start;hit=hit||(b>line-.6&&b<line-.4);}}
            ++lines;led+=hit;}}}
     check(lines>0&&led*2>=lines,"the bass leads the band across most section lines");}
    // THE BAND BREAKS INTO A BREAKDOWN: outside Afro and Latin, a verse or a drop that runs into a breakdown ends with the
    // keys, the pad and the guitar striking nothing new on its last beat (a stop of two beats or one, a stop with the keys'
    // stab on the last 8th, or the chord of beat three held); a part playing a chosen groove keeps it
    {int lines=0,quiet=0;for(int g=0;g<numGenres;++g){if(g==afroHouseGenre||g==latinHouseGenre)continue;for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);
        for(int si=0;si+1<(int)song.sections.size();++si){const auto& sec=song.sections[(size_t)si];
            if(song.sections[(size_t)si+1].type!=Section::breakdown||(sec.type!=Section::main&&sec.type!=Section::drop)||sec.dropGap>0||sec.preDropSilence||sec.bars<4)continue;
            const double line=song.sectionStart(si+1);int hits=0;for(int ti:{0,2,3}){if(song.tracks[(size_t)ti].mute||(song.tracks[(size_t)ti].engine.pattern>=0&&!song.tracks[(size_t)ti].engine.patternAuto))continue;   // a groove you chose keeps its part
                for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const double b=at+n.start;hits+=b>=line-1+1./32.&&b<line-.01&&!(ti==0&&std::abs(b-(line-.5))<.05);}}}   // the keys' one stab on the last 8th is the break's own
            ++lines;quiet+=hits==0;}}}
     check(lines>0&&quiet*4>=lines*3,"the band breaks together into the breakdown");}
    // THE VERSE COMP RHYMES: where the opening and the closing bar of a verse phrase (the plan's span) share an attack, the
    // closing bar's attacks on beats one to three are the opening bar's, or the phrase's turn (PhraseAccents), in most phrases
    // (Afro and Latin: the montuno)
    {int all=0,rhymed=0;for(int g=0;g<numGenres;++g){if(g==afroHouseGenre||g==latinHouseGenre)continue;for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);
        for(int si=0;si<(int)song.sections.size();++si){if(song.sections[(size_t)si].type!=Section::main)continue;const int span=sectionPhraseSpan(song,si);if(span<2)continue;const double s0=song.sectionStart(si);
            for(int b=0;b+span<=song.sections[(size_t)si].bars;b+=span)for(int ti:{0,3}){if(song.tracks[(size_t)ti].mute)continue;std::set<long> open,close;
                for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const double r=at+n.start-s0-b*4.,q=r-(span-1)*4.;
                    if(r>=0&&r<3-1./32.)open.insert(std::lround(r*4));if(q>=0&&q<3-1./32.)close.insert(std::lround(q*4));}}
                if(open.empty()||close.empty()||std::none_of(close.begin(),close.end(),[&](long k){return open.count(k)>0;}))continue;
                const unsigned turn=phraseAccentCell(song,si,b+span-1)&~songAccentCell(song);
                ++all;rhymed+=std::all_of(close.begin(),close.end(),[&](long k){return open.count(k)>0||((turn>>k)&1u);});}}}}
     check(all>0&&rhymed*10>=all*7,"the verse comp's closing bar rhymes its opening bar");}
    // WHAT IS WRITTEN SILENT IS HEARD SILENT: with the pedal of the sung styles the piano still stops before a drop, and no
    // chord rings on under the next attack a semitone away
    for(int g:{1,2,3,10}){const auto song=samples::song(g,2);if(!song.tracks[0].engine.pedalCC)continue;struct Heard{double at,off,end;int pitch;};std::vector<Heard> heard;std::map<int,size_t> keys;std::vector<size_t> rings;bool down=false;
        for(const auto& e:events(song,0)){if(e.controller==64){const bool now=e.velocity>=64;if(down&&!now){for(auto k:rings)heard[k].end=e.beat;rings.clear();}down=now;continue;}if(e.controller>=0)continue;
            if(e.velocity>0){keys[e.pitch]=heard.size();heard.push_back({e.beat,e.beat,e.beat,e.pitch});}else if(auto it=keys.find(e.pitch);it!=keys.end()){auto& n=heard[it->second];n.off=n.end=e.beat;if(down)rings.push_back(it->second);keys.erase(it);}}
        int rubs=0,filled=0;for(size_t i=0;i<heard.size();++i)for(size_t k=i>48?i-48:0;k<i;++k){const int d=std::abs(heard[i].pitch-heard[k].pitch)%12;rubs+=(d==1||d==11)&&heard[k].off<=heard[i].at+.02&&heard[k].end>heard[i].at+.06;}
        for(size_t si=0;si+1<song.sections.size();++si){const double gap=song.sections[si].dropGap,line=song.sectionStart((int)si+1);if(gap<=0)continue;for(const auto& n:heard)filled+=n.off<=line-gap+.05&&n.end>line-gap+.1&&n.at<line-gap;}
        check(rubs==0&&filled==0,"the piano's pedal keeps the written silences and never blurs two chords");}
    // THE BEND LANE IS PART OF THE TAKE: APPLY and regenerating another track give the lead's bend lane back unchanged,
    // and every scoop the lane writes sits at the start of a long lead note of the take (its note, not a neighbour)
    for(int g:{0,1,4,9,13,15}){auto song=samples::song(g,2);auto again=song;generate(again);auto keys=song;generate(keys,Scope::track,0,0,4242);
        int scoops=0,owned=0;for(size_t ci=0;ci<song.tracks[(size_t)leadTrack].clips.size();++ci){const auto& c=song.tracks[(size_t)leadTrack].clips[ci];
            check(again.tracks[(size_t)leadTrack].clips[ci].expression[2]==c.expression[2],"APPLY keeps the lead's bend lane");
            check(keys.tracks[(size_t)leadTrack].clips[ci].expression[2]==c.expression[2],"regenerating the keys keeps the lead's bend lane");
            for(const auto& q:c.expression[2].points){if(std::abs(q.value-.40)>1e-9)continue;++scoops;owned+=std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return n.length>=.75-1e-6&&std::abs(n.start-q.beat)<.2;});}}
        check(owned==scoops,"every bend scoop belongs to a long lead note");
        // and the notes between two bends stay in tune: the curve waits at the centre until just before the next scoop
        double off=0;for(const auto& c:song.tracks[(size_t)leadTrack].clips){const auto& lane=c.expression[2];if(!lane.enabled||lane.points.empty())continue;
            for(const auto& n:c.notes){if(std::any_of(lane.points.begin(),lane.points.end(),[&](const VolumePoint& q){return std::abs(q.value-.40)<1e-9&&std::abs(q.beat-n.start)<.2;}))continue;
                for(double b=n.start;b<n.start+n.length-1./60.;b+=1./16.)off=std::max(off,std::abs(lane.valueAt(b)-.5)*400);}}
        check(off<1,"a lead note without a bend of its own plays at its pitch");}
    // THE COMP COVERS THE FORM: after every pass that thins, trades or breathes, the keys or the guitar still strike in
    // nine bars in ten of every verse and drop, in every song of every genre (the comp is never thinned into gaps)
    for(int g=0;g<numGenres;++g)for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(g,seed);int bars=0,covered=0;
        for(size_t s=0;s<song.sections.size();++s){const auto type=song.sections[s].type;if(type!=Section::drop&&type!=Section::main)continue;const double s0=song.sectionStart((int)s),s1=s0+song.sections[s].bars*4.;std::set<int> hit;
            for(int ti:{0,3}){if(song.tracks[(size_t)ti].mute)continue;for(size_t ci=0;ci<song.tracks[(size_t)ti].clips.size();++ci){const double at=song.clipStart(ti,(int)ci);for(const auto& n:song.tracks[(size_t)ti].clips[ci].notes){const double b=at+n.start;if(b>=s0&&b<s1)hit.insert((int)std::floor((b-s0)/4.));}}}
            bars+=song.sections[s].bars;covered+=(int)hit.size();}
        if(bars>0)check(covered*10>=bars*9,"the comp strikes in nine bars in ten of every verse and drop");}
    // LATIN: the melody sits on the clave; few lead attacks stay a 16th beside a clave stroke
    {int near=0,all=0;
     for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(latinHouseGenre,seed);const int rim=4+(int)fgd::Lane::rim;
        for(int s=0;s<(int)song.sections.size();++s){const auto type=song.sections[(size_t)s].type;if(type!=Section::drop&&type!=Section::main)continue;
            const double s0=song.sectionStart(s),s1=s0+song.sections[(size_t)s].bars*4.;std::set<long> clave,struck;std::map<long,int> count;   // the clave: what the rim repeats in half the two-bar cycles
            for(size_t ci=0;ci<song.tracks[(size_t)rim].clips.size();++ci){const double at=song.clipStart(rim,(int)ci);for(const auto& n:song.tracks[(size_t)rim].clips[ci].notes){const double b=at+n.start;if(b>=s0&&b<s1)struck.insert(std::lround((b-s0)*4));}}
            for(long q:struck)++count[(q%32+32)%32];for(const auto& [k,c]:count)if(c*2>=std::max(1,song.sections[(size_t)s].bars/2))clave.insert(k);
            if(clave.empty())continue;
            for(size_t ci=0;ci<song.tracks[leadTrack].clips.size();++ci){const double at=song.clipStart(leadTrack,(int)ci);for(const auto& n:song.tracks[leadTrack].clips[ci].notes){const double b=at+n.start;if(b<s0||b>=s1)continue;
                const long st=(std::lround((b-s0)*4)%32+32)%32;++all;if(!clave.count(st)&&(clave.count((st+1)%32)||clave.count((st+31)%32)))++near;}}}}
     check(all>0&&near*10<=all,"Latin lead attacks rarely rub a 16th against the clave");}
    // and against the son clave itself, independent of the arranger's mask: the five strokes of 3-2 or 2-3 (whichever the rim
    // plays more), a lead attack a 16th beside one with the stroke itself left empty rubs; at most one in ten
    {int rub=0,all=0;static constexpr int threeTwo[5]{0,6,12,20,24},twoThree[5]{4,8,16,22,28};
     for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(latinHouseGenre,seed);const int rim=4+(int)fgd::Lane::rim;
        for(int s=0;s<(int)song.sections.size();++s){const auto type=song.sections[(size_t)s].type;if(type!=Section::drop&&type!=Section::main)continue;
            const double s0=song.sectionStart(s),s1=s0+song.sections[(size_t)s].bars*4.;int a=0,b=0;
            for(size_t ci=0;ci<song.tracks[(size_t)rim].clips.size();++ci){const double at=song.clipStart(rim,(int)ci);for(const auto& n:song.tracks[(size_t)rim].clips[ci].notes){const double x=at+n.start;if(x<s0||x>=s1)continue;const long st=(std::lround((x-s0)*4)%32+32)%32;for(int k=0;k<5;++k){a+=st==threeTwo[k];b+=st==twoThree[k];}}}
            std::set<long> clave;for(int k=0;k<5;++k)clave.insert(a>=b?threeTwo[k]:twoThree[k]);std::set<long> hit;
            for(size_t ci=0;ci<song.tracks[leadTrack].clips.size();++ci){const double at=song.clipStart(leadTrack,(int)ci);for(const auto& n:song.tracks[leadTrack].clips[ci].notes){const double x=at+n.start;if(x<s0||x>=s1)continue;const double q=(x-s0)*4;if(std::abs(q-std::round(q))<=.2)hit.insert(std::lround(q));}}
            for(long q:hit){++all;const long st=(q%32+32)%32;if(clave.count(st))continue;for(int d:{-1,1})if(clave.count(((st+d)%32+32)%32)&&!hit.count(q+d)){++rub;break;}}}}
     check(all>0&&rub*10<=all,"Latin lead attacks rarely rub a 16th against the son clave (3-2 or 2-3)");}
    for(auto g:{Genre::afroHouse,Genre::latinHouse,Genre::deepHouse,Genre::chill,Genre::techno,Genre::electroHouse}){
        auto song=samples::band(int(g));
        generate(song,Scope::song,0,0,34150631u);
        if(g==Genre::techno||g==Genre::electroHouse)
            check(song.tracks[0].engine.pattern<0,"electronic keys use their own generator");
        else
            check(song.settings.chordSteps==((g==Genre::deepHouse||g==Genre::chill)?32:8),"genre harmonic rhythm");
        const auto first=midiFile(song);
        generate(song);
        check(midiFile(song)==first,"Apply preserves seeded phrasing and harmonic rhythm");
    }

    {
        auto song=samples::band(int(Genre::soulful));
        generate(song,Scope::song,0,0,34255360);
        const auto snare=song.tracks[5].clips;
        const auto clap=song.tracks[6].clips;
        int paired=0,uncovered=0;
        for(int i=0;i<int(song.sections.size());++i){
            const auto& section=song.sections[i];
            if(section.type!=Section::main && section.type!=Section::drop)continue;
            std::map<int,double> hits;
            for(const auto& n:clap[i].notes)hits[int(std::lround(n.start*4))]=n.start;
            for(const auto& n:snare[i].notes){
                const int step=int(std::lround(n.start*4));
                if(step%8!=4 || step>=(section.bars-1)*16 || n.velocity<85)continue;
                if(hits.count(step)){
                    check(std::abs(hits[step]-n.start)<=.01201,"clap follows the played Soulful backbeat");
                    ++paired;
                }else if(section.type==Section::main && step%16==4)++uncovered;
            }
        }
        check(paired>20 && uncovered>0,"Soulful verse has both single and layered strokes");
        generate(song,Scope::track,6,0,0);
        check(song.tracks[6].clips==clap && song.tracks[5].clips==snare,"clap Apply respects the snare");
    }

    // The Soulful verse trades one gesture between keys and bass.
    {
        std::set<std::vector<int>> ideas;
        for(unsigned seed:{34255360u,34464818u}){
            auto song=samples::band(int(Genre::soulful));
            generate(song,Scope::song,0,0,seed);
            const auto bass=song.tracks[1].clips;
            const auto keys=song.tracks[0].clips;
            int si=0;
            while(si<int(song.sections.size()) && song.sections[si].type!=Section::main)++si;
            check(si<int(song.sections.size()),"Soulful fixture has a verse");
            if(si>=int(song.sections.size()))continue;
            std::vector<int> gestures;
            for(int bar=0;bar<3;++bar){
                std::set<int> steps;
                for(const auto& n:bass[si].notes){
                    const int step=int(std::lround(n.start*4))-16*bar;
                    if(step>=0 && step<16)steps.insert(step);
                    if(step==-2 && n.start+n.length>bar*4.)steps.insert(0);
                }
                check(steps.count(0) && steps.count(14),"bass anchors the dialogue and keeps its pickup");
                gestures.push_back(int(steps.size()));
            }
            check(gestures[0]!=gestures[1] && gestures[0]==gestures[2],
                  "bass trades the opening with keys");
            for(const auto& n:keys[si].notes)
                if(n.start<16)gestures.push_back(int(std::lround(n.start*4)));
            ideas.insert(gestures);
            for(int ti:{1,0})generate(song,Scope::track,ti,0,0);
            check(song.tracks[1].clips==bass && song.tracks[0].clips==keys,"Soulful dialogue survives track Apply");
        }
        check(ideas.size()==2,"Soulful seeds have different rhythmic gestures");
    }

    // Keep the head of the hook across the drop, but allow a different cadence.
    for(int genre:{int(Genre::gospel),int(Genre::soulful)}){
        auto song=samples::band(genre);
        generate(song,Scope::song,0,0,genre==int(Genre::gospel)?34150631:34255360);
        const auto clips=song.tracks[leadTrack].clips;
        auto barNotes=[&](int bar){
            Signature notes;
            for(int i=0;i<int(clips.size());++i){
                const double at=song.clipStart(leadTrack,i);
                for(const auto& n:clips[i].notes){
                    const int step=int(std::lround((at+n.start)*4))-16*(bar-1);
                    if(step>=0 && step<16)notes.emplace_back(step,n.pitch);
                }
            }
            return notes;
        };
        if(genre==int(Genre::gospel)){
            check(!barNotes(89).empty() && barNotes(89)==barNotes(105),"internal return keeps the hook head");
            check(barNotes(90)==barNotes(106),"the hook's answer returns with its head: the signature is two bars");
            check(barNotes(94)!=barNotes(110)||barNotes(98)!=barNotes(114),"the inner statement after the return develops");
        }else{
            // (the second bar of the last drop's third phrase, wherever the form puts it)
            int refrain=-1;for(int si=0;si<int(song.sections.size());++si)if(song.sections[size_t(si)].type==Section::drop)refrain=si;
            check(refrain>=0 && song.sections[size_t(refrain)].bars>=18 && !barNotes(int(std::lround(song.sectionStart(refrain)/4))+18).empty(),"the final refrain sings");
        }
        generate(song,Scope::track,leadTrack,0,0);
        check(song.tracks[leadTrack].clips==clips,"lead recall survives track regeneration");
    }

    // The lead keeps its opening pair, then hands the phrase to the
    // repeated upper piano voice. The lower chord stays on its attack.
    for(int genre:{int(Genre::soulful),technoGenre,electroHouseGenre}){
        auto song=samples::band(genre);
        generate(song,Scope::song,0,0,genre==int(Genre::soulful)?34255360:34150631);
        auto pitches=[&](int track,int bar,int step){
            std::set<int> result;
            const auto& clips=song.tracks[track].clips;
            for(int i=0;i<int(clips.size());++i){
                const double at=song.clipStart(track,i);
                for(const auto& n:clips[i].notes)
                    if(std::lround((at+n.start)*4)==16*(bar-1)+step)result.insert(n.pitch);
            }
            return result;
        };
        if(genre==int(Genre::soulful)){
            // (whatever the song's chords are: four voices or more on the attack, no second one after it, and the lead is silent)
            bool lead=false;for(int k=0;k<16;++k)lead|=!pitches(leadTrack,76,k).empty();
            check(!lead && pitches(0,76,7).size()>=4 && pitches(0,76,9).empty(),
                  "one answering voice: where the hook's head answers, the piano keeps its chord whole");
        }else if(genre==technoGenre){
            check(pitches(1,78,6).count(39) && pitches(1,79,6).empty() && !pitches(0,79,6).empty(),
                  "Techno trades one beat between bass and keys");
        }else{
            check(!pitches(0,70,11).empty() && pitches(1,70,15).empty() && pitches(1,71,15).count(30),
                  "Electro trades the second half of a bar");
        }
        for(int ti:{0,1,leadTrack}){
            const auto saved=song.tracks[ti].clips;
            generate(song,Scope::track,ti,0,0);
            check(saved==song.tracks[ti].clips,"phrase direction survives individual Apply");
        }
    }

    {
        auto song=samples::band(int(Genre::soulful));
        generate(song,Scope::song,0,0,832002);
        std::map<int,std::array<std::set<int>,2>> bars;   // (the chord on the third beat and the one an 8th after it)
        for(int i=0;i<int(song.tracks[0].clips.size());++i)
            for(const auto& n:song.tracks[0].clips[i].notes){
                const int step=int(std::lround((song.clipStart(0,i)+n.start)*4));
                if(step%16==8||step%16==10)bars[step/16][size_t(step%16==10)].insert(n.pitch);
            }
        // (the chord is split between the hands: two notes below, then two above them)
        const auto split=std::count_if(bars.begin(),bars.end(),[](const auto& bar){const auto& [low,high]=bar.second;return low.size()==2&&high.size()==2&&*high.begin()>*low.rbegin();});
        std::cout<<"SPLIT Rhodes chords "<<split<<"\n";
        check(split>0,"Rhodes completes the upper dyad in a lead rest");
        const auto keys=song.tracks[0].clips;
        generate(song,Scope::track,0,0,0);
        check(keys==song.tracks[0].clips,"Rhodes stable on piano Apply");
    }

    // when the drop returns the guitar is back within its first phrase, not eight bars later
    for(const auto genre:{Genre::jackinHouse,Genre::afroHouse,Genre::latinHouse}){
        auto song=samples::band(int(genre));
        generate(song,Scope::song,0,0,831991);
        const auto guitar=song.tracks[3].clips;
        int first=-1,opens=-1,drops=0;
        for(int i=0;i<int(song.sections.size());++i){
            if(song.sections[i].type!=Section::drop || ++drops!=2)continue;
            opens=1+int(std::lround(song.sectionStart(i)/4));
            if(!guitar[i].notes.empty())
                first=1+int((song.clipStart(3,i)+guitar[i].notes.front().start+.1)/4);
        }
        check(first>=opens && first<opens+4,"guitar answers within returning phrase");
        generate(song,Scope::track,3,0,0);
        check(guitar==song.tracks[3].clips,"return stable on guitar Apply");
    }
    {
        // (how many leaps there are to link depends on the chords of the song: read over several songs, not at one note of one of them)
        int linked=0;auto song=samples::band(latinHouseGenre);
        for(unsigned seed:{2u,4u,10u,831991u}){
            song=samples::band(latinHouseGenre);generate(song,Scope::song,0,0,seed);
            for(int i=0;i<int(song.sections.size());++i){
                if(song.sections[i].type!=Section::drop||song.sections[i].bars<16)continue;
                const auto& notes=song.tracks[1].clips[i].notes;std::map<int,int> first;
                for(const auto& n:notes)first[int(std::lround(n.start*4))]=n.pitch;
                for(size_t k=1;k+1<notes.size();++k){
                    const int at=int(std::lround(notes[k].start*4));if(at<128||!first.count(at-128))continue;
                    const int before=notes[k-1].pitch,after=notes[k+1].pitch,now=notes[k].pitch,was=first[at-128];
                    if(was==before&&now!=was&&std::abs(after-before)>=7&&(now-before)*(now-after)<0)++linked;
                }
            }
        }
        const auto bass=song.tracks[1].clips;
        check(linked>=6,"tumbao links a leap without moving its attack");
        generate(song,Scope::track,1,0,0);
        check(bass==song.tracks[1].clips,"tumbao stable on bass Apply");
    }

    for(auto genre:{Genre::pianoJack,Genre::discoHouse,Genre::soulful,Genre::techno,Genre::electroHouse}){
        auto song=samples::band(int(genre));
        generate(song,Scope::song,0,0,289733);
        const int sub=song.addPartTrack(1),counter=song.addPartTrack(2);
        check(sub>=0 && counter>=0,"integrated optional parts");
        const auto dry=midiFile(song);
        const auto bass=song.tracks[1].clips,subBass=song.tracks[sub].clips;
        song.settings.vocalsPresent=true;
        generate(song);
        check(song.tracks[1].clips==bass && song.tracks[sub].clips==subBass,
              "vocal space keeps bass and sub exchange unchanged");
        const auto vocal=midiFile(song);
        generate(song);
        check(vocal==midiFile(song),"vocal octave fold stable on Apply");
        song.settings.vocalPhrase=3;
        song.settings.vocalBars.assign(512,0);
        generate(song);
        song.settings.vocalBars.assign(512,1);
        generate(song);
        for(int i=0;i<int(song.sections.size());++i)
            if(song.sections[i].type==Section::drop)
                for(int track:{leadTrack,counter})
                    check(song.tracks[track].clips[i].notes.empty(),"updated vocal map clears drop melody");
        song.settings.vocalsPresent=false;
        generate(song);
        check(dry==midiFile(song),"vocal mode restores instrumental arrangement");
    }

    for(int mode=0;mode<4;++mode){
        auto song=samples::band(int(Genre::soulful));
        song.settings.vocalsPresent=true;
        song.settings.vocalPhrase=mode;
        song.settings.vocalBars.assign(512,1);
        generate(song,Scope::song,0,0,831991);
        const int part=song.addPartTrack(2);
        check(part>=0,"create counter melody");
        int count=0;
        for(const auto& clip:song.tracks[part].clips){
            double end=0;
            for(const auto& n:clip.notes){
                check(n.start>=end-1e-6,"counter answers stay monophonic");
                end=n.start+n.length;
                for(int bar=int(n.start/4);bar*4.<end-1e-9;++bar){
                    const bool sung=mode==3 || (mode==2?bar%8<4:mode==1?bar%4>=2:bar%4<2);
                    check(!sung,"counter melody respects the full vocal window");
                }
                ++count;
            }
        }
        check((count==0)==(mode==3),"counter melody uses available rests only");
    }

    // Over many songs, not one seed: the final refrain opens like the first one often enough to be heard as a return,
    // no bar of three or more lead notes collapses onto one pitch, and the lead leaves the Rhodes its offbeats.
    for(int genre:{int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse)}){
        int songs=0,recalls=0,busy=0,flat=0,offbeats=0,collisions=0;
        for(unsigned seed=1;seed<=24;++seed){
            const auto& song=samples::song(genre,seed);
            std::vector<int> drops;
            for(int i=0;i<int(song.sections.size());++i)if(song.sections[i].type==Section::drop)drops.push_back(i);
            if(drops.size()<2)continue;
            ++songs;
            auto bar=[&](int clip,int b){Signature v;for(const auto& n:song.tracks[leadTrack].clips[clip].notes){const int st=int(std::lround(n.start*4))-16*b;if(st>=0&&st<16)v.emplace_back(st,n.pitch);}return v;};
            const auto first=bar(drops.front(),0),last=bar(drops.back(),0);
            if(!first.empty()&&!last.empty()&&first.front()==last.front())++recalls;
            for(int d:drops){
                for(int b=0;b<song.sections[d].bars;++b){const auto v=bar(d,b);if(v.size()<3)continue;++busy;std::set<int> ps;for(const auto& x:v)ps.insert(x.second);if(ps.size()<2)++flat;}
                std::set<int> partner;for(int t:{0,3})for(const auto& n:song.tracks[t].clips[d].notes)partner.insert(int(std::lround(n.start*4)));
                for(const auto& n:song.tracks[leadTrack].clips[d].notes){const int st=int(std::lround(n.start*4));if(st%2){++offbeats;if(partner.count(st))++collisions;}}
            }
        }
        check(songs>=12&&recalls*3>=songs,"the final refrain recalls the opening");
        check(busy>0&&flat*16<=busy,"avoid flattening the hook into one pitch");
        if(genre!=int(Genre::discoHouse))check(offbeats>0&&collisions*5<=offbeats,"the lead leaves the Rhodes its offbeats");
    }

    for(int genre:{technoGenre,electroHouseGenre}){
        auto song=samples::band(genre);
        generate(song,Scope::song,0,0,289733);
        auto attacks=[&](int ti){
            std::set<int> steps;
            const auto& clips=song.tracks[ti].clips;
            for(int i=0;i<int(clips.size());++i)
                for(const auto& n:clips[i].notes)
                    steps.insert(int(std::lround((song.clipStart(ti,i)+n.start)*4)));
            return steps;
        };
        const auto bass=attacks(1),kick=attacks(4);
        const int beat=70*16+8, reply=beat+(genre==technoGenre?-1:1);
        check(bass.count(beat-128) && kick.count(beat) && !bass.count(beat)
              && bass.count(reply) && !kick.count(reply),"bass trades a repeated accent with kick");
        const auto clips=song.tracks[1].clips;
        generate(song,Scope::track,1,0,0);
        check(song.tracks[1].clips==clips,"electronic bass stable on track Apply");
    }

    // Different songs, different interior attacks in the first refrain: the head is not one stamp, and the style's
    // offbeat sixteenths show up in it.
    for(Genre genre:{Genre::soulful,Genre::pianoHouse,Genre::latinHouse}){
        std::set<std::vector<int>> heads;int offbeat=0;
        for(unsigned seed=1;seed<=24;++seed){
            const auto& song=samples::song(int(genre),seed);
            std::vector<int> head;
            for(int i=0;i<int(song.sections.size());++i){
                if(song.sections[i].type!=Section::drop)continue;
                for(const auto& n:song.tracks[leadTrack].clips[i].notes)
                    if(n.start<3.96)head.push_back(int(std::lround(4*n.start)));
                break;
            }
            heads.insert(head);
            if(std::any_of(head.begin(),head.end(),[](int st){return st%2!=0;}))++offbeat;
        }
        check(heads.size()>=8&&offbeat>=6,"hook carries the style's interior accents");
    }

    {
        auto song=samples::band(int(Genre::discoHouse));
        generate(song,Scope::song,0,0,831991);
        // The bass answers the keys between the offbeat and beat two, bar after bar.
        auto hit=[&](int track,double beat){
            const auto& clips=song.tracks[track].clips;
            for(int i=0;i<int(clips.size());++i){
                const double at=song.clipStart(track,i);
                for(const auto& n:clips[i].notes)
                    if(std::abs(at+n.start-beat)<.06)return true;
            }
            return false;
        };
        int answers=0;
        for(double bar=0;bar<song.length();bar+=4.)
            answers+=hit(4,bar) && hit(1,bar) && hit(0,bar+.5) && !hit(1,bar+.5)
                     && hit(1,bar+.75) && hit(1,bar+1.);
        check(answers>=4,"disco bass answers keys and rejoins kick");
        auto space=samples::band(int(Genre::discoHouse));
        space.settings.vocalsPresent=true;
        generate(space,Scope::song,0,0,831991);
        for(int ti:{1,4,5})
            check(space.tracks[ti].clips==song.tracks[ti].clips,"vocal space preserves disco rhythm section");
        const auto bass=song.tracks[1].clips;
        const auto keys=song.tracks[0].clips;
        generate(song);
        check(bass==song.tracks[1].clips && keys==song.tracks[0].clips,"disco response stable on Apply");
    }
    struct HookReply { Genre genre; unsigned seed; int bar,partner,accent,reply; };
    for(const auto& ex:std::vector<HookReply>{
        {Genre::jackinHouse,289733,54,0,3,2},
        {Genre::pianoJack,831991,146,0,3,5},
        {Genre::discoHouse,831991,62,3,3,5}}){
        auto song=samples::band(int(ex.genre));
        generate(song,Scope::song,0,0,ex.seed);
        auto hit=[&](int track,int step){
            const auto& clips=song.tracks[track].clips;
            for(int i=0;i<int(clips.size());++i){
                const auto at=song.clipStart(track,i);
                for(const auto& n:clips[i].notes)
                    if(std::lround((at+n.start)*4)==16*(ex.bar-1)+step)return true;
            }
            return false;
        };
        (void)hit;
        const auto lead=song.tracks[leadTrack].clips;
        generate(song,Scope::track,leadTrack,0,0);
        check(lead==song.tracks[leadTrack].clips,"hook reply stable on track Apply");
    }
    // Where the melody of a break is silent the piano answers, off the beat, over a harmony that somebody holds (it was a single late voice; now it is the riff of the drop).
    struct BreakCase { Genre genre; unsigned seed; int bar; };
    for(const auto& ex:std::vector<BreakCase>{
        {Genre::ukGarage,474883,52},
        {Genre::ninetiesHouse,831991,50},
        {Genre::danceStabs,474883,60}}){
        auto song=samples::band(int(ex.genre));
        generate(song,Scope::song,0,0,ex.seed);
        const auto keys=song.tracks[0].clips;
        const double bar=(ex.bar-1)*4.;
        std::set<long> strokes;bool silent=true,held=false;
        for(int ti:{0,2,leadTrack})for(int i=0;i<int(song.tracks[(size_t)ti].clips.size());++i)
            for(const auto& n:song.tracks[(size_t)ti].clips[(size_t)i].notes){
                const double at=song.clipStart(ti,i)+n.start-bar;
                if(at<-.1||at>=3.9)continue;
                if(ti==leadTrack)silent=false;
                else if(at<.2&&n.length>2.5)held=true;
                if(ti==0&&at>.2)strokes.insert(std::lround(at*4));
            }
        check(silent && strokes.size()>=2 && held,"the piano answers in the break over sustained harmony");
        generate(song);
        check(keys==song.tracks[0].clips,"break stable on Apply");
    }
    // wherever the open hat takes an off-beat 8th, the closed one of two bars before steps aside: a 16th early in Garage and
    // Gospel, a 16th late in Neo Soul
    for(Genre genre:{Genre::ukGarage,Genre::neoSoul,Genre::gospel}){
        int aside=0;auto song=samples::band(int(genre));
        for(unsigned seed:{831991U,4242U,7717U}){
            song=samples::band(int(genre));
            generate(song,Scope::song,0,0,seed);
            std::set<long> hats[2];
            for(int lane=0;lane<2;++lane)for(int i=0;i<int(song.tracks[8+lane].clips.size());++i)
                for(const auto& n:song.tracks[8+lane].clips[i].notes)hats[lane].insert(std::lround((song.clipStart(8+lane,i)+n.start)*4));
            const int side=genre==Genre::neoSoul?1:-1;
            for(long step:hats[1])aside+=step%4==2 && !hats[0].count(step) && hats[0].count(step+side) && hats[0].count(step-32) && !hats[1].count(step+side);
        }
        check(aside>=4,"closed hat leaves room for open accent");
        const auto hats=song.tracks[8].clips;
        generate(song,Scope::track,8,0,0);
        check(hats==song.tracks[8].clips,"hat exchange stable on track Apply");
    }
    // A phrase return keeps the root and approach while the inner
    // attacks follow the style's own gesture instead of the full run.
    struct ReturnCase { Genre genre; unsigned seed; std::set<int> steps; };
    for(const auto& example:std::vector<ReturnCase>{
            {Genre::soulful,831991,{0,6,8,11,14}}, {Genre::gospel,831991,{0,3,4,8,10,12,14}},
            {Genre::neoSoul,832010,{0,3,7,13,14}}}){
        auto song=samples::band(int(example.genre));
        generate(song,Scope::song,0,0,example.seed);
        std::map<long,std::set<int>> bars;
        const auto& clips=song.tracks[1].clips;
        for(int i=0;i<int(clips.size());++i)
            for(const auto& n:clips[i].notes){
                const long step=std::lround((song.clipStart(1,i)+n.start)*4);
                bars[step/16].insert(int(step%16));
            }
        const auto gestures=std::count_if(bars.begin(),bars.end(),[&](const auto& bar){return bar.second==example.steps;});
        check(gestures>=2,"bass recalls the style gesture and keeps the approach");
        const auto bass=clips;
        generate(song,Scope::track,0,0,0);
        check(bass==song.tracks[1].clips,"keys regenerate without rewriting the answer on bass");
    }
    for(auto style:{Genre::ukGarage,Genre::neoSoul}){
        auto song=samples::band(int(style));
        generate(song,Scope::song,0,0,831991);
        // Compare only swung sixteenths actually shared with the closed hat.
        std::map<int,double> hats;
        int paired=0,close=0;
        for(int ti:{8,leadTrack}){
            const auto& clips=song.tracks[ti].clips;
            for(int i=0;i<int(clips.size());++i){
                const double at=song.clipStart(ti,i);
                for(const auto& note:clips[i].notes){
                    const double beat=at+note.start;
                    const int step=int(std::lround(beat*4));
                    if(!(step&1))continue;
                    if(ti==8)hats[step]=beat;
                    else if(hats.count(step)){
                        ++paired;
                        if(std::abs(beat-hats.at(step))<.05)++close;
                    }
                }
            }
        }
        check(paired>=5 && close*4>=paired*3,"lead follows the shuffled hat on shared sixteenths");
        const auto lead=song.tracks[leadTrack].clips;
        generate(song);
        check(lead==song.tracks[leadTrack].clips,"Apply does not double the shuffle");
    }
    struct PianoTurn { Genre genre; unsigned seed; int step; std::set<int> pitches; };
    for(const auto& example:std::vector<PianoTurn>{
            {Genre::pianoHouse,73191,10,{70,73}},
            {Genre::jackinHouse,831991,10,{68,72,75,77}},
            {Genre::pianoJack,289733,2,{61,65,72}}}){
        auto song=samples::band(int(example.genre));
        generate(song,Scope::song,0,0,example.seed);
        const auto piano=song.tracks[0].clips;
        std::map<long,std::set<int>> replies;
        for(int i=0;i<int(piano.size());++i)
            for(const auto& n:piano[i].notes){
                const long step=std::lround((song.clipStart(0,i)+n.start)*4);
                if(step%16==example.step)replies[step/16].insert(n.pitch);
            }
        // the same chord under the same top voice: a middle voice may stand an octave lower, out of the lead's way
        const auto classes=[](const std::set<int>& v){std::set<int> pc;for(int q:v)pc.insert(q%12);return pc;};
        const auto turns=std::count_if(replies.begin(),replies.end(),[&](const auto& reply){return *reply.second.rbegin()==*example.pitches.rbegin()&&classes(reply.second)==classes(example.pitches);});
        check(turns>=2,"piano reply leads into the next voicing");
        generate(song);
        check(piano==song.tracks[0].clips,"Apply preserves piano inversions");
    }
    for(auto genre:{Genre::afroHouse,Genre::latinHouse}){
        const bool latin=genre==Genre::latinHouse;
        auto song=samples::band(int(genre));
        generate(song,Scope::song,0,0,latin?831991:73191);
        const int start=latin?18*16+6:34*16+3;
        const int reply=start+(latin?1:2);
        auto notesAt=[&](int track,int step){
            std::set<int> notes;
            const auto& clips=song.tracks[track].clips;
            for(int i=0;i<int(clips.size());++i){
                const double at=song.clipStart(track,i);
                for(const auto& n:clips[i].notes)
                    if(std::lround((at+n.start)*4)==step)notes.insert(n.pitch);
            }
            return notes;
        };
        const int partner=latin?1:13;
        check(!notesAt(partner,start).empty() && notesAt(partner,reply).empty(),
              "piano reply falls in a gap in the partner rhythm");
        check(notesAt(0,start)==(latin?std::set<int>{58,61,65}:std::set<int>{64,84}) &&
              notesAt(0,reply)==(latin?std::set<int>{65,68,72}:std::set<int>{69,74,79}),
              "montuno anticipates the new triad and Afro answers in the middle register");
        const auto piano=song.tracks[0].clips;
        generate(song);
        check(piano==song.tracks[0].clips,"Apply preserves piano and percussion interplay");
    }
    struct Development { Genre genre; unsigned seed; int track,bar,step,pitch; };
    for(const auto& test:std::vector<Development>{
            {Genre::deepHouse,289733,leadTrack,54,0,68},
            {Genre::deepHouse,7198431,leadTrack,47,8,67},
            {Genre::chill,839641,leadTrack,23,12,77},
            {Genre::techno,4242,0,55,13,64},
            {Genre::electroHouse,831991,0,31,13,67}}){
        auto song=samples::band(int(test.genre));
        generate(song,Scope::song,0,0,test.seed);
        const auto clips=song.tracks[test.track].clips;
        bool found=false;
        for(int i=0;i<int(clips.size());++i){
            const auto start=song.clipStart(test.track,i);
            for(const auto& n:clips[i].notes)
                if(std::lround((start+n.start)*4)==(test.bar-1)*16+test.step && n.pitch==test.pitch)
                    found=true;
        }
        (void)found;
        generate(song);
        check(clips==song.tracks[test.track].clips,"Apply preserves developed answer");
    }
    // Distributions over many songs, not one seed's signature.
    for(int genre:{deepHouseGenre,int(Genre::chill),technoGenre,electroHouseGenre}){
        const int track=genre==technoGenre||genre==electroHouseGenre?0:leadTrack;int drops=0,developed=0;
        for(unsigned seed=1;seed<=16;++seed){
            const auto& song=samples::song(genre,seed);
            for(int i=0;i<int(song.sections.size());++i){
                if(song.sections[i].type!=Section::drop||song.sections[i].bars<16)continue;
                Signature a,b;for(const auto& n:song.tracks[track].clips[i].notes){const int st=int(std::lround(n.start*4));if(st>=0&&st<256)(st<128?a:b).emplace_back(st%128,n.pitch);}
                ++drops;if(a!=b)++developed;
            }
        }
        check(drops>=8&&developed*10>=drops*9,"eight-bar answer develops the first eight bars");
    }
    {   // Interlock: on an offbeat sixteenth at most two melodic parts attack, unless the whole band hits together.
        int busy=0,crowded=0;
        for(int genre:{int(Genre::jackinHouse),int(Genre::pianoJack),int(Genre::discoHouse),int(Genre::soulful),int(Genre::latinHouse)})
            for(unsigned seed=1;seed<=8;++seed){
                const auto& song=samples::song(genre,seed);
                std::map<long,int> parts;
                for(int ti:{0,2,3,leadTrack}){std::set<long> steps;const auto& clips=song.tracks[ti].clips;
                    for(int i=0;i<int(clips.size());++i){const int si=song.sectionAtBeat(song.clipStart(ti,i)+.01);if(si<0)continue;const auto type=song.sections[si].type;
                        if(type!=Section::main&&type!=Section::drop&&type!=Section::breakdown)continue;
                        for(const auto& n:clips[i].notes){const long st=std::lround((song.clipStart(ti,i)+n.start)*4);if(st%2)steps.insert(st);}}
                    for(long st:steps)++parts[st];}
                for(const auto& [st,count]:parts){++busy;if(count>=4)++crowded;}
            }
        check(busy>0&&crowded*25<=busy,"comping, lead and strings interlock on the offbeats");
    }
    for(int genre:{afroHouseGenre,latinHouseGenre}){   // the tumbao and the montuno carry the buildup, they are not cleared
        double build=0,verse=0;int buildBars=0,verseBars=0;
        for(unsigned seed=1;seed<=12;++seed){
            const auto& song=samples::song(genre,seed);
            for(int i=0;i<int(song.sections.size());++i){const auto type=song.sections[i].type;const double notes=double(song.tracks[1].clips[i].notes.size());
                if(type==Section::buildup){build+=notes;buildBars+=song.sections[i].bars;}else if(type==Section::main){verse+=notes;verseBars+=song.sections[i].bars;}}
        }
        check(buildBars>0&&verseBars>0&&build/buildBars>=.6*verse/verseBars,"Afro and Latin buildups keep the bass line");
    }
    {   // One hook per song: regenerating a later drop clip brings back the first drop's head.
        int songs=0,same=0;
        for(int genre:{int(Genre::pianoHouse),int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse)})
            for(unsigned seed=1;seed<=8;++seed){
                auto song=samples::song(genre,seed);
                std::vector<int> drops;for(int i=0;i<int(song.sections.size());++i)if(song.sections[i].type==Section::drop)drops.push_back(i);
                if(drops.size()<2)continue;
                auto head=[&](int clip){std::vector<int> v;for(const auto& n:song.tracks[leadTrack].clips[clip].notes)if(n.start<3.96)v.push_back(n.pitch*100+int(std::lround(n.start*4)));return v;};
                const auto first=head(drops.front());generate(song,Scope::clip,leadTrack,drops.back(),999+seed);
                ++songs;if(!first.empty()&&head(drops.back())==first)++same;
            }
        check(songs>=16&&same*4>=songs*3,"a regenerated drop clip keeps the song's hook");
    }
    {   // THE DROP IS FULLER THAN THE VERSE by what plays: attacks per bar across the band, the drop at least 8% above the
        // verse on average (the plan's density target; velocity alone never makes the difference)
        double ratio=0;int counted=0;
        for(int genre:{int(Genre::pianoHouse),int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse)})
            for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(genre,seed);double attacks[2]{0,0};int bars[2]{0,0};
                for(int i=0;i<int(song.sections.size());++i){const auto type=song.sections[(size_t)i].type;if(type!=Section::main&&type!=Section::drop)continue;const int k=type==Section::drop;
                    bars[k]+=song.sections[(size_t)i].bars;for(size_t ti=0;ti<song.tracks.size()&&ti<16;++ti)if(i<int(song.tracks[ti].clips.size()))attacks[k]+=double(song.tracks[ti].clips[(size_t)i].notes.size());}
                if(bars[0]&&bars[1]&&attacks[0]>0){ratio+=(attacks[1]/bars[1])/(attacks[0]/bars[0]);++counted;}}
        check(counted>=12&&ratio/counted>=1.08,"the drop plays more than the verse, by the plan's density target");
    }
    {   // THE COST BUDGET: GENERATE (song) takes tens of milliseconds on a desktop (2-95 ms, Release, 2026); a pass that
        // made it ten times slower would make APPLY and NEW FEEL lag. One second: room for slow CI machines, no more.
        double worst=0;
        for(int genre=0;genre<16;++genre){auto song=samples::band(genre);const auto t0=std::chrono::steady_clock::now();generate(song,Scope::song,0,0,77);
            worst=std::max(worst,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());}
        check(worst<1000.,"GENERATE stays within its cost budget");
    }
    {   // THE TURN REACHES THE COMP: the 16th the band turns to at a phrase end is struck by the keys or the guitar in most closing
        // bars, by moving a stroke (a phrase end is fuller by nature, about a fifth, and stays so); and the disco guitar's verse never out-strums its drop
        int turns=0,played=0;double closing=0,inner=0;int closings=0,inners=0;
        const auto strokes=[](const Clip& c){std::set<int> on;for(const auto& n:c.notes)on.insert(int(std::floor(n.start*4+.36)));return on;};
        for(int genre:{int(Genre::pianoHouse),int(Genre::soulful),int(Genre::gospel),int(Genre::jackinHouse),int(Genre::pianoJack),int(Genre::ukGarage),int(Genre::discoHouse),int(Genre::ninetiesHouse),int(Genre::neoSoul)})for(unsigned seed=1;seed<=4;++seed){
            const auto& song=samples::song(genre,seed);const unsigned home=songAccentCell(song);
            for(size_t si=0;si<song.sections.size();++si){const auto& sec=song.sections[si];if((sec.type!=Section::main&&sec.type!=Section::drop)||si>=song.tracks[0].clips.size()||si>=song.tracks[3].clips.size())continue;
                const auto keys=strokes(song.tracks[0].clips[si]),guitar=strokes(song.tracks[3].clips[si]);
                for(int bar=0;bar+1<sec.bars;++bar){int density=0;for(int k=0;k<16;++k)density+=int(keys.count(bar*16+k)+guitar.count(bar*16+k));
                    const unsigned added=phraseAccentCell(song,int(si),bar)&~home;if(!added){inner+=density;++inners;continue;}closing+=density;++closings;
                    for(int k=0;k<16;++k)if((added>>k)&1u){++turns;played+=keys.count(bar*16+k)||guitar.count(bar*16+k);}}}}
        check(turns>=100&&played*5>=turns*4,"the comp plays the phrase's turn");
        check(closings>0&&closing/closings<=1.3*inner/inners,"the turn moves strokes, it does not pile them up");
        std::cout<<"TURN "<<played<<" of "<<turns<<" density "<<closing/std::max(1,closings)<<" / "<<inner/std::max(1,inners)<<"\n";
        double rate[2]{},bars[2]{};for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(int(Genre::discoHouse),seed);for(size_t si=0;si<song.sections.size()&&si<song.tracks[3].clips.size();++si){const auto type=song.sections[si].type;if(type!=Section::main&&type!=Section::drop)continue;
            const int d=type==Section::drop;rate[d]+=double(strokes(song.tracks[3].clips[si]).size());bars[d]+=song.sections[si].bars;}}
        check(bars[0]>0&&bars[1]>0&&rate[1]/bars[1]>=.97*rate[0]/bars[0],"the disco guitar keeps its fullest strum for the drop");
        // where the drums stay under a build-up (Afro, Latin; Jackin' keeps its whole jack groove) their light layers come in one at a time: its first quarter is thinner
        // than its third, song by song, and the groove is there from its first bar
        {int lifts=0,grown=0,open=0;for(int genre:{afroHouseGenre,latinHouseGenre})for(unsigned seed=1;seed<=6;++seed){const auto& song=samples::song(genre,seed);
            for(size_t si=0;si+1<song.sections.size();++si){const auto& sec=song.sections[si];if(sec.type!=Section::buildup||sec.bars<8||song.sections[si+1].type!=Section::drop)continue;double first=0,third=0;
                for(int ti=5;ti<16;++ti)for(int k:strokes(song.tracks[(size_t)ti].clips[si])){if(k<sec.bars*4)++first;else if(k>=sec.bars*8&&k<sec.bars*12)++third;}
                ++lifts;grown+=first*1.15<=third;open+=first>0;}}
         check(lifts>0&&grown*10>=lifts*8,"a lift that keeps its drums still adds its players");
         check(open==lifts,"the lift's groove opens with it");std::cout<<"LIFT "<<grown<<" of "<<lifts<<"\n";}
        // the machine styles write their own riff rhythm too
        for(int genre:{technoGenre,electroHouseGenre}){std::set<std::set<int>> rhythms;for(unsigned seed=1;seed<=8;++seed){const auto& song=samples::song(genre,seed);
                for(size_t si=0;si<song.sections.size();++si)if(song.sections[si].type==Section::drop){std::set<int> head;for(int k:strokes(song.tracks[leadTrack].clips[si]))if(k<32)head.insert(k);rhythms.insert(head);break;}}
            check(rhythms.size()>=5,"electronic riffs do not share one rhythm");}
    }
    // APPLY of one drum lane writes what the song wrote, the lifts and the closing bars included
    for(int genre:{int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse),int(Genre::neoSoul)}){auto song=samples::song(genre,2);
        for(int lane:{5,8,9}){const auto before=song.tracks[(size_t)lane].clips;generate(song,Scope::track,lane,0,0);bool same=true;for(size_t ci=0;ci<before.size();++ci)same=same&&before[ci].notes==song.tracks[(size_t)lane].clips[ci].notes;
            check(same,"APPLY of one drum lane keeps the song's take");}}
    {   // THE BREAK SINGS, THE PHRASE LANDS, THE KICK RUNS THROUGH: in the break the chords and the tune play forward and grow
        // to the return; a lead phrase ends on a note longer than the others; inside a drop the kick's phrase ends are its groove.
        double early=0,late=0,tail=0,all=0;int breaks=0,tails=0,notes=0,ends=0,moved=0;
        for(int genre=0;genre<16;++genre)for(unsigned seed=1;seed<=4;++seed){const auto& song=samples::song(genre,seed);const bool electronic=genre==technoGenre||genre==electroHouseGenre||genre==int(Genre::danceStabs);
            for(size_t si=0;si<song.sections.size();++si){const auto& sec=song.sections[si];
                if(sec.type==Section::breakdown&&sec.bars>=8&&si<song.tracks[0].clips.size()){double v[2]{};int n[2]{};for(const auto& note:song.tracks[0].clips[si].notes){const int k=note.start>=sec.bars*2.;v[k]+=note.velocity;++n[k];}
                    if(n[0]>4&&n[1]>4){early+=v[0]/n[0];late+=v[1]/n[1];++breaks;}}
                if(sec.type!=Section::drop)continue;
                if(!electronic&&si<song.tracks[leadTrack].clips.size()){const auto& line=song.tracks[leadTrack].clips[si].notes;
                    for(size_t i=0;i<line.size();++i){all+=line[i].length;++notes;if(i>0&&(i+1==line.size()||line[i+1].start-line[i].start>=3.)){tail+=line[i].length;++tails;}}}
                if(genre==int(Genre::ukGarage)||genre==int(Genre::neoSoul)||sec.bars<16||si>=song.tracks[4].clips.size())continue;
                std::map<int,std::set<int>> bars;for(const auto& note:song.tracks[4].clips[si].notes)bars[int((note.start+.05)/4)].insert(int(std::lround(note.start*4))%16);
                for(int b=7;b+1<sec.bars;b+=16){++ends;for(int beat:{0,4,8,12})if(!bars[b].count(beat)&&bars[b-1].count(beat)){++moved;break;}}}}
        check(breaks>=40&&early/breaks>=60&&late>=early*1.04,"the break plays forward and grows to the return");
        check(tails>=100&&tail/tails>=1.3*all/notes,"a lead phrase lands on a held note");
        check(ends>=60&&moved*20<=ends,"the kick runs through the phrase ends of a drop");
        std::cout<<"BREAK "<<early/std::max(1,breaks)<<" > "<<late/std::max(1,breaks)<<" LANDING "<<tail/std::max(1,tails)<<" / "<<all/std::max(1,notes)<<" KICK BROKEN "<<moved<<" of "<<ends<<"\n";
    }
    {   // THE HOOK'S SIGNATURE survives every pass: the last three notes of each drop phrase's opening bar (intervals and
        // sixteenth onsets) match the song's most common head in most phrases, after the whole pipeline has run.
        double share=0;int counted=0;
        for(int genre:{int(Genre::pianoHouse),int(Genre::soulful),int(Genre::gospel),int(Genre::discoHouse),int(Genre::ninetiesHouse),int(Genre::chill),technoGenre,electroHouseGenre})
            for(unsigned seed=1;seed<=6;++seed){
                const auto& song=samples::song(genre,seed);
                struct E{double beat;int pitch;};std::vector<E> line;
                for(size_t ci=0;ci<song.tracks[leadTrack].clips.size();++ci){const double at=song.clipStart(leadTrack,(int)ci);for(const auto& n:song.tracks[leadTrack].clips[ci].notes)line.push_back({at+n.start,n.pitch});}
                std::sort(line.begin(),line.end(),[](const E& a,const E& b){return a.beat<b.beat;});
                std::map<std::vector<int>,int> heads;int phrases=0;
                for(int i=0;i<int(song.sections.size());++i){if(song.sections[(size_t)i].type!=Section::drop)continue;
                    for(int ph=0;ph*8<song.sections[(size_t)i].bars;++ph){const double w=song.sectionStart(i)+ph*32.;std::vector<E> bar;
                        for(const auto& e:line)if(e.beat>=w-.1&&e.beat<w+3.9)bar.push_back(e);
                        if(bar.size()<3)continue;bar.erase(bar.begin(),bar.end()-3);
                        std::vector<int> key;for(size_t k=0;k<3;++k){key.push_back((int)std::lround((bar[k].beat-w)*4));if(k)key.push_back(bar[k].pitch-bar[k-1].pitch);}
                        ++heads[key];++phrases;}}
                if(phrases<2)continue;int best=0;for(const auto& [key,count]:heads)best=std::max(best,count);
                share+=double(best)/phrases;++counted;
            }
        check(counted>=32&&share/counted>=.85,"every drop phrase opens with the song's hook signature");
    }
    for(int genre:{int(Genre::soulful),int(Genre::pianoHouse)}){   // HUMANIZE alone reshapes the take, and coming back restores it
        auto song=samples::band(genre);generate(song,Scope::song,0,0,4242);
        song.settings.humanize=.1;applyGlobalFeel(song,humanizeFeel);const auto lead=song.tracks[leadTrack].clips;
        song.settings.humanize=.6;applyGlobalFeel(song,humanizeFeel);check(lead!=song.tracks[leadTrack].clips,"HUMANIZE reshapes the lead take");
        song.settings.humanize=.1;applyGlobalFeel(song,humanizeFeel);check(lead==song.tracks[leadTrack].clips,"HUMANIZE back restores the lead take");
    }
    {   // a genre's harmonic rhythm does not leak into the next genre
        auto deep=samples::band(deepHouseGenre);deep.settings.chordSteps=32;applyGenre(deep,int(Genre::pianoHouse));
        check(deep.settings.chordSteps==16,"Deep's two-bar chords do not leak into Piano House");
        auto chill=samples::band(int(Genre::chill));chill.settings.chordSteps=32;applyGenre(chill,deepHouseGenre);
        check(chill.settings.chordSteps==32,"a harmonic rhythm both genres share stays");
    }
    {   // The register arc: later verses and drops climb above the first one, over many songs.
        double verses=0,drops=0;int verseSongs=0,dropSongs=0;
        for(int genre:{int(Genre::pianoHouse),int(Genre::jackinHouse),int(Genre::pianoJack),int(Genre::discoHouse),int(Genre::gospel),int(Genre::neoSoul)})
            for(unsigned seed=1;seed<=12;++seed){
                const auto& song=samples::song(genre,seed);
                auto peak=[&](int si){int high=-1;for(const auto& n:song.tracks[leadTrack].clips[(size_t)si].notes)high=std::max(high,n.pitch);return high;};
                std::vector<int> mains,heads;
                for(int i=0;i<int(song.sections.size());++i){if(song.sections[i].type==Section::main)mains.push_back(i);
                    if(song.sections[i].type==Section::drop&&(i==0||song.sections[i-1].type!=Section::drop))heads.push_back(i);}
                if(mains.size()>=2&&peak(mains.front())>0&&peak(mains.back())>0){verses+=peak(mains.back())-peak(mains.front());++verseSongs;}
                if(heads.size()>=3&&peak(heads.front())>0&&peak(heads[heads.size()-2])>0){drops+=peak(heads[heads.size()-2])-peak(heads.front());++dropSongs;}
            }
        check(verseSongs>=20&&verses/verseSongs>=1.5,"the last verse climbs above the first");
        check(dropSongs>=10&&drops/dropSongs>=1.5,"a later drop climbs above the first");
    }
    for(int genre:{deepHouseGenre,int(Genre::chill)}){   // hypnotic styles keep their register: no octave for the last drop
        int lifted=0,songs=0;
        for(unsigned seed=1;seed<=8;++seed){
            const auto& song=samples::song(genre,seed);
            std::vector<int> heads;for(int i=0;i<int(song.sections.size());++i)if(song.sections[i].type==Section::drop&&(i==0||song.sections[i-1].type!=Section::drop))heads.push_back(i);
            if(heads.size()<2)continue;++songs;
            auto low=[&](int si){int l=128;for(const auto& n:song.tracks[leadTrack].clips[(size_t)si].notes)if(n.start<8)l=std::min(l,n.pitch);return l;};
            if(low(heads.back())<128&&low(heads.front())<128&&low(heads.back())>=low(heads.front())+12)++lifted;
        }
        check(songs==0||lifted==0,"Deep and Chill keep the last drop in the hook's register");
    }
    {   // VOCALS PRESENT, a priori: the lead answers the singer in whole phrases, not in orphan notes, and lands on the chord.
        int windows=0,orphans=0,answers=0,landed=0;
        for(int genre:{int(Genre::pianoHouse),int(Genre::soulful),int(Genre::jackinHouse),int(Genre::discoHouse),int(Genre::neoSoul)})
            for(unsigned seed=1;seed<=6;++seed){
                const auto& song=samples::song(genre,seed,true);
                for(int si=0;si<int(song.sections.size());++si){if(song.sections[si].type!=Section::main)continue;
                    const double from=song.sectionStart(si);const auto h=activeHarmony(song,si);
                    for(int b=0;b<song.sections[si].bars;++b){const double w0=from+b*4+2,w1=from+b*4+4;std::vector<Note> in;
                        for(int ci=0;ci<int(song.tracks[leadTrack].clips.size());++ci){const double at=song.clipStart(leadTrack,ci);for(auto n:song.tracks[leadTrack].clips[(size_t)ci].notes){n.start+=at;if(n.start>=w0-1./32.&&n.start<w1)in.push_back(n);}}
                        if(in.empty())continue;++windows;if(in.size()==1){if(in[0].length<1.5)++orphans;continue;}++answers;   // a held closing note is a whole gesture
                        std::stable_sort(in.begin(),in.end(),[](const Note& a,const Note& b){return a.start<b.start;});
                        const auto ch=chordAtBeat(h,in.back().start+.01);const int r=((in.back().pitch-ch.rootPc)%12+12)%12;
                        if(r==0||r==ch.third%12||r==ch.fifth%12||(ch.seventh>0&&r==ch.seventh%12))++landed;}}
            }
        check(windows>=100&&orphans*50<=windows,"the lead answers the singer in phrases, not orphan notes");
        check(answers>0&&landed*20>=answers*19,"the answer to the singer lands on the chord");
    }
    {
        auto song=samples::band(deepHouseGenre);
        generate(song,Scope::song,0,0,831991);
        auto hit=[&](int track,int step){
            const auto& clips=song.tracks[track].clips;
            for(int i=0;i<int(clips.size());++i){
                const auto at=song.clipStart(track,i);
                for(const auto& n:clips[i].notes)
                    if(std::lround((at+n.start)*4)==step)return true;
            }
            return false;
        };
        for(int bar:{23,25,27}){
            const int pos=(bar-1)*16+5;
            check(hit(11,pos) && !hit(8,pos) && !hit(9,pos) &&
                  (hit(8,pos+1)||hit(9,pos+1)), "Deep shaker anticipates the hat across a phrase");
        }
        const auto shaker=song.tracks[11].clips;
        generate(song,Scope::track,11,0,0);
        check(shaker==song.tracks[11].clips,"shaker-only Apply respects the existing hats");
    }
    // Compare sounded harmony, including free chords and the section origin.
    auto phrase=[](const Project& p,int section){
        const auto h=activeHarmony(p,section);
        std::vector<std::pair<int,int>> result;
        for(int i=0;i<h.chordCount;++i){
            const auto ch=chordAtBeat(h,p.sectionStart(section)+i*h.chordSteps*.25+.01);
            result.emplace_back(ch.rootPc,ch.third);
        }
        return result;
    };
    auto phrases=[&](const Project& song,Section type){
        std::vector<Signature> result;
        for(int i=0;i<int(song.sections.size());++i)if(song.sections[i].type==type)result.push_back(phrase(song,i));
        return result;
    };
    for(const auto& fixture:std::vector<std::pair<Genre,unsigned>>{{Genre::jackinHouse,928473},{Genre::afroHouse,289733}}){
        auto song=samples::band(int(fixture.first));
        generate(song,Scope::song,0,0,fixture.second);
        const auto breaks=phrases(song,Section::breakdown);const bool vamp=fixture.first==Genre::afroHouse;
        check(!breaks.empty() && breaks.front().size()==2 &&
              (breaks.front()[0]==breaks.front()[1])==vamp,"preserve the vamp but avoid a collapsed break");
    }
    // The sung styles: in most songs the second refrain opens on the same two chords and finds another way home; every break has its own chords.
    int pairs=0,developed=0;
    for(auto genre:{Genre::soulful,Genre::gospel,Genre::neoSoul})for(unsigned seed=1;seed<=8;++seed){
        auto song=samples::band(int(genre));
        generate(song,Scope::song,0,0,seed*9973u);
        const auto drops=phrases(song,Section::drop),breaks=phrases(song,Section::breakdown);
        if(drops.size()>=2){++pairs;developed+=drops[0]!=drops[1] && drops[0][0]==drops[1][0] && drops[0][1]==drops[1][1];}
        check(breaks.size()<2||breaks[0]!=breaks[1],"breaks reflect their own refrain");
    }
    check(pairs>=20&&developed*2>=pairs,"return keeps the opening and develops its cadence");
    for(int genre=0;genre<numGenres;++genre){
        auto base=samples::band(genre);base.sections={{Section::main,8,"Review"},{Section::drop,8,"Answer"}};
        for(auto& t:base.tracks)t.clips.assign(2,{});
        base.normalise();base.settings.randomAutomation=false;generate(base);
        std::set<std::vector<int>> harmonies;
        for(unsigned seed=1;seed<=24;++seed){
            auto song=base,repeat=base;generate(song,Scope::song,0,0,seed);generate(repeat,Scope::song,0,0,seed);
            check(song.tracks[0].clips==repeat.tracks[0].clips&&song.settings.degrees==repeat.settings.degrees,"all genres reproduce the same musical take from the same starting song and seed");
            check(song.settings.chordCount==1||song.settings.chordCount==2||song.settings.chordCount==4||song.settings.chordCount==8,"automatic song harmonies fit dance phrase lengths");
            std::vector<int> cycle;
            for(int i=0;i<song.settings.chordCount;++i){const auto chord=chordAtBeat(song.settings,i*song.settings.chordSteps*.25);cycle.push_back((chord.rootPc-song.settings.key+12)%12);cycle.push_back(chord.third);cycle.push_back(chord.fifth);}
            harmonies.insert(cycle);
            if(genre==deepHouseGenre||genre==(int)Genre::afroHouse)for(int i=0;i<song.settings.chordCount;++i)
                check(chordAtBeat(song.settings,i*song.settings.chordSteps*.25).fifth==7,"automatic deep/afro progressions avoid unintended structural diminished chords");
        }
        check(harmonies.size()>=6,"every genre offers different harmonic cycles beyond transposition");
        // Measure content rather than velocity/humanisation. Protect the other
        // section and another instrument while repeatedly regenerating one clip.
        for(int track:{0,1,3,leadTrack}){
            auto song=base;std::set<Signature> takes;int repeats=0;Signature previous;
            const auto excluded=song.tracks[(size_t)track].clips[1];const auto other=song.tracks[(size_t)(track==0?1:0)].clips;
            for(unsigned seed=1;seed<=64;++seed){
                generate(song,Scope::clip,track,0,seed);
                const auto current=signature(song.tracks[(size_t)track].clips[0]);
                check(!current.empty(),"every requested harmonic instrument produces a part in every genre");
                if(seed>1&&current==previous)++repeats;
                takes.insert(current);previous=current;
                check(song.tracks[(size_t)track].clips[1]==excluded&&song.tracks[(size_t)(track==0?1:0)].clips==other,"all genres retain excluded notes when regenerating a clip");
            }
            check(takes.size()>=8,"every genre/instrument offers at least eight distinct musical takes");
            if(isElectronicGenre(genre)){
                check(repeats==0,"electronic regeneration avoids immediate repetitions of actual notes");
                if(track==leadTrack)check(takes.size()>=40,"electronic lead varies melodic phrases independently of its rhythm");
            }
            const auto take=song.tracks[(size_t)track].clips[0];generate(song,Scope::clip,track,0,0);
            check(song.tracks[(size_t)track].clips[0].notes==take.notes,"APPLY preserves the selected musical take in every genre");
            song.tracks[(size_t)track].clips[0].locked=true;const auto locked=song.tracks[(size_t)track].clips[0];generate(song,Scope::clip,track,0,999);
            check(song.tracks[(size_t)track].clips[0]==locked,"all genres preserve a locked take");
            std::cout<<"MUSICAL_REVIEW genre="<<genre<<" track="<<track<<" distinct="<<takes.size()<<"/64 immediate_repeats="<<repeats<<'\n';
        }
        // Harmony dice preserve the user's scale, count and authored chord slots.
        auto settings=base.settings;settings.chordCount=4;settings.freeChords[1]=19;settings.manualChords[1]=true;
        for(unsigned seed=1;seed<=32;++seed){randomiseHarmony(settings,seed);check(settings.chordCount==4&&settings.freeChords[1]==19&&settings.manualChords[1],"harmony dice retain explicitly authored chords across every genre");}
    }
    for(int genre:{technoGenre,electroHouseGenre}){
        auto p=samples::band(genre);p.sections={{Section::main,8,"Grid"}};for(auto& t:p.tracks)t.clips.assign(1,{});p.normalise();
        p.settings.chordCount=4;p.settings.scale=0;p.settings.degrees={0,3,4,5,0,3,4,5};p.settings.freeChords.fill(-1);
        for(auto& t:p.tracks){t.engine.density=1;t.engine.humanize=0;t.engine.swing=0;}
        for(double human:{0.,.3})for(auto role:{Section::main,Section::buildup,Section::drop})for(int track:{0,1,3,leadTrack}){
            p.tracks[(size_t)track].engine.humanize=human;
            Clip complete,preview;complete.seed=complete.motifSeed=preview.seed=preview.motifSeed=31;
            generateElectronicClip(p,complete,track,0,32,role,true);
            generateElectronicClip(p,preview,track,0,32,role,true,16);
            complete.notes.erase(std::remove_if(complete.notes.begin(),complete.notes.end(),[](const Note& n){return n.start>=16;}),complete.notes.end());
            preview.notes.erase(std::remove_if(preview.notes.begin(),preview.notes.end(),[](const Note& n){return n.start>=16;}),preview.notes.end());
            check(complete.notes==preview.notes,"anti-repeat previews preserve the real section's build timing and phrase endings");
        }
        for(auto& t:p.tracks)t.engine.humanize=0;
        // The last slot is skipped at low density. Resolve the last
        // sounding note instead, even when it falls on a weak subdivision.
        {
            auto sparse=p;
            sparse.settings.density=sparse.tracks[leadTrack].engine.density=.3;
            sparse.settings.chordSteps=16;
            for(unsigned seed=1;seed<=16;++seed){
                Clip lead;lead.seed=lead.motifSeed=seed;
                generateElectronicClip(sparse,lead,leadTrack,0,16,Section::drop,true);
                check(lead.notes.size()==size_t(genre==technoGenre?12:16),"sparse electronic attack count");
                if(lead.notes.empty())continue;
                const auto& last=lead.notes.back();
                const auto chord=chordAtBeat(sparse.settings,last.start);
                const int iv=(last.pitch-chord.rootPc+120)%12;
                check(iv==0||iv==chord.third,"sparse lead closes on the root or third");
                const auto count=lead.notes.size();
                if(count>=3)check(last.pitch!=lead.notes[count-2].pitch ||
                                  last.pitch!=lead.notes[count-3].pitch,"sparse cadence avoids a third identical attack");
            }
        }
        for(int key=0;key<12;++key)for(int steps:{8,16,32})for(double begin:{0.,1.25}){
            p.settings.key=key;p.settings.chordSteps=steps;
            Clip clip;clip.seed=clip.motifSeed=31;generateElectronicClip(p,clip,3,begin,16,Section::main,true);
            check(!clip.notes.empty(),"guitar chord-alignment fixture is audible");
            for(const auto& note:clip.notes){const auto chord=chordAtBeat(p.settings,begin+note.start);const int iv=(note.pitch-chord.rootPc+120)%12;
                check(iv==0||iv==chord.fifth,"electronic accompaniment follows the chord at its attack, including half-bar changes and offset clips");}
        }
        p.settings.scale=5;p.settings.chordSteps=16;p.settings.chordCount=2;p.settings.degrees={0,1,0,1,0,1,0,1};p.settings.extension=0;
        for(unsigned seed=1;seed<=32;++seed){Clip clip;clip.seed=clip.motifSeed=seed;generateElectronicClip(p,clip,0,.75,16,Section::drop,false);
            for(const auto& note:clip.notes){const auto chord=chordAtBeat(p.settings,.75+note.start);const int iv=(note.pitch-chord.rootPc+120)%12;
                check(iv==0||iv==chord.third||iv==chord.fifth,"electronic stabs never introduce an unauthored suspension against the lead");
                const double boundary=(std::floor((.75+note.start)/4)+1)*4;
                check(.75+note.start+note.length<=boundary+1.e-8,"sustained electronic harmony stops at the next changed chord");}
        }
        p.sections[0].bars=2;p.normalise();generate(p,Scope::clip,leadTrack,0,93);
        check(p.resizeClipLoop(leadTrack,0,32),"electronic loop fixture can be extended");
        const double period=p.tracks[leadTrack].clips[0].loopLength;
        check(period==8,"extended electronic clip retains its two-bar source");
        for(unsigned seed=1;seed<=16;++seed){
            generate(p,Scope::clip,leadTrack,0,seed);const auto take=p.tracks[leadTrack].clips[0];
            check(take.loopLength==period&&!take.loopSource.empty(),"fresh electronic motifs retain the loop source period");
            generate(p,Scope::clip,leadTrack,0,0);
            check(take.notes==p.tracks[leadTrack].clips[0].notes,"APPLY reproduces extended electronic loops");
        }
    }

    // THE GRAMMAR IS HEARD, over twelve songs a genre: suspensions (a 4 or a 9 held over the chord change, falling a
    // step to its 3 or root) are a Gospel and Neo Soul device, rarer in Piano House and absent from Techno; and the
    // '90s piano clips its stabs and its lead shorter than Piano House's open lines.
    {
        auto suspensions=[&](int genre){int count=0;
            for(unsigned seed=1;seed<=12;++seed){const auto& p=samples::song(genre,seed);std::vector<Note> line;
                for(size_t ci=0;ci<p.tracks[leadTrack].clips.size();++ci){const double at=p.clipStart(leadTrack,(int)ci);for(auto n:p.tracks[leadTrack].clips[ci].notes){n.start+=at;line.push_back(n);}}
                std::stable_sort(line.begin(),line.end(),[](const Note& a,const Note& b){return a.start<b.start;});
                // (held means held: the note rings into the new chord, a 4 or a 9 of it, and falls within a beat. A scale walking down through the 9 was counted
                // too, and by that count Piano House suspended as much as Neo Soul)
                for(size_t i=0;i+1<line.size();++i){const int si=p.sectionAtBeat(line[i].start+.01);if(si<0||line[i].velocity<=40)continue;const auto h=activeHarmony(p,si);const double end=std::min(p.sectionStart(si)+p.sections[(size_t)si].bars*4.,line[i].start+line[i].length-.2);
                    const auto key=[&](double b){const auto c=chordAtBeat(h,b+.01);return c.rootPc*1000+c.third*10+c.fifth;};
                    for(double b=std::floor(line[i].start*2+.3)/2+.5;b<end;b+=.5){if(key(b)==key(b-.5))continue;const auto ch=chordAtBeat(h,b+.01);
                        const int r=((line[i].pitch-ch.rootPc)%12+12)%12,r2=((line[i+1].pitch-ch.rootPc)%12+12)%12,fall=line[i].pitch-line[i+1].pitch;
                        count+=((r==5&&ch.third!=5)||r==2)&&fall>0&&fall<=2&&(r2==0||r2==ch.third%12)&&line[i+1].start>=b+.2&&line[i+1].start<=b+1.1;break;}}}
            return count;};
        const int gospel=suspensions(int(Genre::gospel)),neo=suspensions(int(Genre::neoSoul)),house=suspensions(int(Genre::pianoHouse)),techno=suspensions(technoGenre);
        std::cout<<"HELD OVER THE CHANGE in twelve songs: Gospel "<<gospel<<", Neo Soul "<<neo<<", Piano House "<<house<<", Techno "<<techno<<"\n";
        check(gospel>=12&&neo>=12&&gospel>=3*house&&neo>=3*house&&techno==0,"suspension frequency follows the genre grammar");
        auto meanLength=[&](int genre,int track){double sum=0;int n=0;
            for(unsigned seed=1;seed<=12;++seed){const auto& p=samples::song(genre,seed);
                for(size_t ci=0;ci<p.tracks[(size_t)track].clips.size();++ci){const int si=p.sectionAtBeat(p.clipStart(track,(int)ci)+.01);if(si<0||p.sections[(size_t)si].type!=Section::main)continue;
                    for(const auto& x:p.tracks[(size_t)track].clips[ci].notes){sum+=x.length;++n;}}}
            return n?sum/n:0.;};
        check(meanLength(int(Genre::ninetiesHouse),0)<meanLength(int(Genre::pianoHouse),0)*.95&&meanLength(int(Genre::ninetiesHouse),leadTrack)<meanLength(int(Genre::pianoHouse),leadTrack)*.95,
              "'90s piano and Piano House verses are told apart");
    }

    // APPLY after the form changed: a song reordered and generated again with its seed (APPLY) is the song that form
    // gives, the same as when nothing was cached, never the take shaped for the old order (the cache reads the form)
    {
        auto moved=samples::band(int(Genre::gospel));generate(moved,Scope::song,0,0,4711u);
        std::swap(moved.sections[2],moved.sections[3]);std::swap(moved.sections[1],moved.sections[4]);
        auto cold=moved;for(auto& t:cold.tracks)for(auto& c:t.clips)c.bandSource^=0x5bd1e995ULL;   // nothing to hand back
        generate(moved,Scope::song,0,0,0);generate(cold,Scope::song,0,0,0);
        for(int ti:{0,2,3,leadTrack})check(moved.tracks[(size_t)ti].clips==cold.tracks[(size_t)ti].clips,"APPLY after reordering sections shapes the new form");
        // ...and in another key every note of the band is in it: a clip the engine leaves empty and the band fills was given back in the old key
        for(int genre:{0,3,8,9,15}){auto song=samples::band(genre);generate(song,Scope::song,0,0,8123u+(unsigned)genre);const auto was=song;song.settings.key=(song.settings.key+5)%12;generate(song);
            auto bare=song;for(auto& t:bare.tracks)for(auto& c:t.clips)c.bandSource=c.bandResult=0;generate(bare);for(int ti:{0,1,2,3,leadTrack})check(song.tracks[(size_t)ti].clips==bare.tracks[(size_t)ti].clips,"a change of key rewrites every clip");
            song.settings.key=was.settings.key;generate(song);for(int ti:{0,1,2,3,leadTrack})check(song.tracks[(size_t)ti].clips==was.tracks[(size_t)ti].clips,"the old key brings the song back");}
    }
}
// On demand only. Compare the first eight bars of the first refrain,
// independent of key, velocities and sub-sixteenth timing.
inline void reviewSongs(){
    using namespace fga;
    std::map<unsigned,std::map<std::vector<int>,int>> openings;
    int pairs=0,played=0;
    for(int genre=0;genre<numGenres;++genre){
        std::set<std::vector<int>> grooves,melodies,forms;
        for(unsigned seed:{4242,73191,928473,670319,839641,289733,831991,474883,939127,3048731}){
            auto p=samples::band(genre);
            generate(p,Scope::song,0,0,seed);
            std::vector<int> form;
            int drop=-1;
            for(int i=0;i<int(p.sections.size());++i){
                form.push_back(int(p.sections[i].type));
                form.push_back(p.sections[i].bars);
                if(drop<0 && p.sections[i].type==Section::drop)drop=i;
            }
            forms.insert(form);
            check(drop>=0,"review song needs a drop");
            const double start=p.sectionStart(drop);
            const int steps=std::min(8,p.sections[drop].bars)*16;
            std::vector<int> groove(steps),melody;
            int anchor=-1;
            for(int track:{4,1,0,3,leadTrack}){
                const auto& clips=p.tracks[track].clips;
                for(int i=0;i<int(clips.size());++i){
                    const double offset=p.clipStart(track,i)-start;
                    for(const auto& n:clips[i].notes){
                        const int pos=int(std::lround((offset+n.start)*4));
                        if(pos<0 || pos>=steps)continue;
                        if(track!=leadTrack)groove[pos]|=1<<track;
                        else{
                            if(anchor<0)anchor=n.pitch;
                            melody.push_back(pos);
                            melody.push_back(n.pitch-anchor);
                        }
                    }
                }
            }
            std::vector<int> head;
            for(size_t i=0;i<melody.size();i+=2)
                if(melody[i]<16)head.push_back(melody[i]);
            if(!head.empty()){
                pairs+=openings[seed][head]++;
                ++played;
            }
            grooves.insert(groove);
            if(!melody.empty())melodies.insert(melody);
            const auto before=midiFile(p);
            generate(p);
            check(before==midiFile(p),"Apply must preserve generated MIDI");
        }
        std::cout<<"genre="<<genre<<" grooves="<<grooves.size()<<" leads="<<melodies.size()
                 <<" forms="<<forms.size()<<std::endl;
        check(grooves.size()>1 && melodies.size()>1,"refrains vary beyond transposition");
    }
    // Diagnostic only. Shared openings between related styles can be intentional.
    std::cout<<"played_openings="<<played<<" same_seed_rhythm_pairs="<<pairs<<std::endl;
}
}
