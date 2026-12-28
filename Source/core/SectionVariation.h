// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// VARIATION BETWEEN SECTIONS: how far a verse or a drop goes from the first of its kind. A section of Project.cpp, which includes it once; not a header for anybody else.
//
// The song is always written the same way, and that is the middle of the range. Closer, a later section takes up the first one, chords included, the whole band
// together, so what was in tune there is in tune here; the drums keep their own last phrase, because it leads into what follows: every one but the
// last drop, or that one too. Further, the accompaniment of the later sections is another take of the same players, written to the same bass, melody and chords.
//
// Each clip that is heard otherwise keeps the notes it was written with (Clip::own), and each section its chords (SongSection::own). The generator reads those, never
// what the variation made of them: a part written again alone is still the song's, and going back to the middle gives back the song note for note. Where something
// in a section is yours (a note you moved, a lock, a take you asked for by itself) and its chords are those of the first, the section stays as you hear it.
constexpr int variationAsWritten=2;
static thread_local bool variationRests=false;   // (a song written beside this one, to read something in it)
static bool returnsLater(const Project& p,int si,int& first){   // the section and the first of its kind
    const auto type=p.sections[(size_t)si].type;if(type!=Section::main&&type!=Section::drop)return false;
    for(first=0;first<si;++first)if(p.sections[(size_t)first].type==type)return true;return false;
}
static bool followsForm(const Track& t){return hasGenerator(t)&&!t.freeTimeline;}
static bool sameChords(const Project& p,int a,int b){const auto x=activeHarmony(p,a),y=activeHarmony(p,b);return x.key==y.key&&x.scale==y.scale&&x.chordSteps==y.chordSteps&&sameHarmony(x,y);}
// The section as it is heard becomes the section as it is written.
static void keepAsHeard(Project& p,int si){
    if(si<0||si>=(int)p.sections.size()||!p.sections[(size_t)si].own)return;p.sections[(size_t)si].own.reset();
    for(auto& t:p.tracks)if(!t.freeTimeline&&si<(int)t.clips.size()){auto& c=t.clips[(size_t)si];c.own={};c.stands=true;}
}
static bool holdsYours(const Project& p,int si){
    for(const auto& t:p.tracks){if(isDrumTrack(t.kind))continue;if(t.freeTimeline){if(hasGenerator(t)&&!t.clips.empty())return true;continue;}if(si>=(int)t.clips.size())continue;const auto& c=t.clips[(size_t)si];if((t.locked||c.locked)&&!c.notes.empty())return true;if(c.own.shown&&c.own.shown!=engineOutput(c.notes))return true;}
    return false;
}
// Whether the later section can take the chords of the first: only those the generator gave it, and over nothing that was written on them by somebody else.
static bool takesChords(const Project& p,int si){
    const auto& h=p.sections[(size_t)si].harmony;if(h.enabled&&!h.automatic)return false;const double from=p.sectionStart(si),to=p.sectionStart(si+1);
    for(int ti=0;ti<(int)p.tracks.size();++ti){const auto& t=p.tracks[(size_t)ti];if(isDrumTrack(ti))continue;
        for(int ci=0;ci<(int)t.clips.size();++ci){const auto& c=t.clips[(size_t)ci];if(p.clipStart(ti,ci)>=to-1e-6||p.clipStart(ti,ci)+p.clipLength(ti,ci)<=from+1e-6||(c.notes.empty()&&c.audioOffset<0))continue;
            if(!followsForm(t)||t.locked||!writable(c)||c.stands)return false;}}
    return true;
}
// The first section said again in the later ones. Read in `song`, written in `heard`.
static void takeUpFirst(const Project& song,Project& heard,bool drops){
    constexpr double phrase=32.,early=.2;   // (a note played a little before the bar belongs to it)
    if(song.settings.vocalsPresent&&song.settings.vocalPhrase>=3)return;   // the singer's bars are the song's: a verse is not sung where the first was
    const auto moment=playedMoment(song);int lastDrop=-1;for(int si=0;si<(int)song.sections.size();++si)if(song.sections[(size_t)si].type==Section::drop)lastDrop=si;
    for(int si=1;si<(int)song.sections.size();++si){int first=0;if(!returnsLater(song,si,first))continue;const auto &here=song.sections[(size_t)si],&there=song.sections[(size_t)first];
        const int sources=there.bars/8;if((here.type==Section::drop&&!drops&&si==lastDrop)||here.energy!=there.energy||!sources)continue;
        const bool same=sameChords(song,first,si);if(!same&&!takesChords(song,si))continue;
        const auto chords=activeHarmony(song,first);const int cycle=std::max(1,std::clamp(chords.chordCount,1,8)*chords.chordSteps);const bool round=sources*128%cycle==0;const int phrases=(here.bars+7)/8;
        if(!same&&phrases>sources&&!round)continue;
        if(!same){auto& s=heard.sections[(size_t)si];s.own=SongSection::OwnChords{here.harmony,there.harmony};s.harmony=there.harmony;}
        for(size_t ti=0;ti<song.tracks.size();++ti){const auto& t=song.tracks[ti];if(t.locked||!followsForm(t)||si>=(int)t.clips.size())continue;const auto &from=t.clips[(size_t)first],&own=t.clips[(size_t)si];
            if(!writable(own)||own.stands||from.loopLength>0||from.audioOffset>=0)continue;const bool drum=isDrumTrack((int)ti);const double length=song.clipLength((int)ti,si);
            std::vector<int> source((size_t)phrases,-1);   // of each phrase, which one of the first section it says; -1 its own
            for(int w=0;w<phrases;++w){const bool last=w+1==phrases,marked=moment.kind!=Moment::none&&moment.section==si&&w*128L<moment.to+64&&(w+1)*128L>moment.from;   // (the moment, and the four bars after it, where something comes of it)
                if((same||drum)&&last&&!(marked&&!same))continue;if(same&&marked)continue;if(w>=sources&&!round)continue;source[(size_t)w]=w%sources;}
            const auto at=[&](double beat){return std::clamp((int)std::floor((beat+early)/phrase),0,phrases-1);};
            const auto stops=[&](int w){while(w+1<phrases&&(source[(size_t)w]<0?source[(size_t)w+1]<0:source[(size_t)w+1]==source[(size_t)w]+1))++w;return w+1==phrases?length:(w+1)*phrase-1./32.;};   // (where what it was playing goes no further)
            std::vector<Note> notes;std::vector<VolumePoint> bends;const bool bend=autoBendLane(own.expression[2])&&autoBendLane(from.expression[2])&&!own.expression[2].locked;
            const auto say=[&](Note n,int w){const double end=stops(w);if(n.start>=end)return;n.length=std::min(n.length,end-n.start);notes.push_back(n);};
            for(const auto& n:own.notes)if(source[(size_t)at(n.start)]<0)say(n,at(n.start));
            if(bend)for(const auto& q:own.expression[2].points)if(source[(size_t)at(q.beat)]<0)bends.push_back(q);
            for(int w=0;w<phrases;++w){const int k=source[(size_t)w];if(k<0)continue;const double shift=(w-k)*phrase;const auto inside=[&](double beat){return beat+early>=k*phrase&&beat+early<(k+1)*phrase;};
                for(auto n:from.notes)if(inside(n.start)){n.start=std::max(0.,n.start+shift);say(n,w);}
                if(bend)for(auto q:from.expression[2].points)if(inside(q.beat)&&q.beat+shift<length){q.beat=std::max(0.,q.beat+shift);bends.push_back(q);}}
            if(!drum&&here.dropGap>0){const double stop=length-here.dropGap;notes.erase(std::remove_if(notes.begin(),notes.end(),[&](const Note& n){return n.start>=stop-1./32.;}),notes.end());for(auto& n:notes)n.length=std::min(n.length,std::max(1./32.,stop-n.start));}   // (the band stops before the drop as it was to)
            auto& c=heard.tracks[ti].clips[(size_t)si];inOrder(notes);c.notes=std::move(notes);
            if(bend){std::stable_sort(bends.begin(),bends.end(),[](const VolumePoint& x,const VolumePoint& y){return x.beat<y.beat;});c.expression[2].points=std::move(bends);c.expression[2].enabled=own.expression[2].enabled||from.expression[2].enabled;}
            tidyNotes(c,length);}}
}
// How often `notes`, played by this track in this section, hold a semitone against the rest of the band.
static int rubsIn(const Project& p,int track,int si,const std::vector<Note>& notes){
    const double from=p.sectionStart(si),to=p.sectionStart(si+1);int rubs=0;
    for(int ti=0;ti<(int)p.tracks.size();++ti){if(ti==track||!isHarmonicTrack(p.tracks[(size_t)ti].kind)||p.tracks[(size_t)ti].vocalChops)continue;for(const auto& o:soundingNotes(p,ti)){if(o.to<=from||o.from>=to)continue;
        for(const auto& n:notes)if(!n.articulationKey&&std::abs(o.pitch-n.pitch)%12==1&&std::min(o.to,from+n.start+n.length)-std::max(o.from,from+n.start)>.3)++rubs;}}
    return rubs;
}
// Another take of the accompaniment for the later sections, each player hearing the ones before.
static void otherTakes(const Project& song,Project& heard,bool more){
    auto take=song;for(int ti:more?std::vector<int>{1,0,3,4+(int)fgd::Lane::shaker,4+(int)fgd::Lane::conga}:std::vector<int>{0,3}){
        if(ti>=(int)take.tracks.size())continue;auto& t=take.tracks[(size_t)ti];auto& e=t.engine;
        if(t.locked||!followsForm(t)||(e.pattern>=0&&!e.patternAuto)||e.riffSeed||std::any_of(e.segmentLocked.begin(),e.segmentLocked.end(),[](bool on){return on;}))continue;   // (what you chose for this player stays)
        const auto written=t;
        for(std::uint32_t attempt=0;attempt<3;++attempt){t=written;const auto idea=mix(song.settings.seed^(0x6a09e667U+(std::uint32_t)ti*0x9e3779b1U+attempt*0x3c6ef372U))|1U;if(e.pattern>=0)e.pattern=curatedGroove(ti,song.settings.genre,idea,e.pattern);
            for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!writable(c))continue;c.motifSeed=idea;c.seed=isDrumTrack(ti)?idea:mix(idea+(std::uint32_t)ci*977U)|1U;}
            writeTakes(take,Scope::track,ti,0,0,-1);if(isDrumTrack(ti))break;
            int later=0,taken=0;for(int si=1;si<(int)song.sections.size();++si){int first=0;if(!returnsLater(song,si,first)||si>=(int)t.clips.size()||written.clips[(size_t)si].notes.empty())continue;++later;const auto &was=written.clips[(size_t)si].notes,&now=t.clips[(size_t)si].notes;taken+=now!=was&&rubsIn(song,ti,si,now)<=rubsIn(song,ti,si,was);}
            if(taken*2>=later)break;}}   // (an idea that most of the sections cannot take is not the one)
    for(int si=1;si<(int)song.sections.size();++si){int first=0;if(!returnsLater(song,si,first))continue;
        for(size_t ti=0;ti<song.tracks.size();++ti){const auto& t=song.tracks[ti];if(t.locked||!followsForm(t)||si>=(int)t.clips.size()||!writable(t.clips[(size_t)si])||t.clips[(size_t)si].stands)continue;
            auto& c=heard.tracks[ti].clips[(size_t)si];const auto& other=take.tracks[ti].clips[(size_t)si];if(other.notes==c.notes)continue;
            if(!isDrumTrack((int)ti)&&rubsIn(heard,(int)ti,si,other.notes)>rubsIn(heard,(int)ti,si,c.notes))continue;   // (not at the price of a semitone against the band)
            c.notes=other.notes;c.expression[2]=other.expression[2];}}
}
// Runs `write` on the song as it was written, then lets each clip it wrote be heard as the variation asks. The clips it did not write sound as before, to the note.
template<class F> static void varied(Project& p,Scope scope,int track,int section,F&& write){
    if(variationRests){write();return;}
    using Id=std::pair<int,int>;std::map<Id,Clip> shown;
    for(int si=0;si<(int)p.sections.size();++si){auto& s=p.sections[(size_t)si];if(!s.own)continue;
        if(!(s.harmony==s.own->heard)||holdsYours(p,si))keepAsHeard(p,si);   // (chords you changed since are yours: the section stays on them)
        else{s.harmony=s.own->written;s.own.reset();}}
    for(int ti=0;ti<(int)p.tracks.size();++ti){auto& t=p.tracks[(size_t)ti];if(t.locked)continue;
        for(int ci=0;ci<(int)t.clips.size();++ci){auto& c=t.clips[(size_t)ci];if(!c.own.shown||c.locked)continue;
            if(!t.freeTimeline&&c.own.shown==engineOutput(c.notes)){shown[{ti,ci}]=c;c.notes=std::move(c.own.notes);c.expression[2]=std::move(c.own.bend);}   // (edited since, by hand or by a change of the form: these are its notes now)
            c.own={};}}
    const int far=std::clamp(p.settings.variation,0,4)-variationAsWritten;
    if(!far&&shown.empty()){write();return;}
    if(!far)shown.clear();std::map<Id,std::uint64_t> before;const size_t form=p.sections.size();for(const auto& [id,c]:shown)before[id]=engineOutput(p.tracks[(size_t)id.first].clips[(size_t)id.second].notes);
    {struct Rest {bool was=variationRests;Rest(){variationRests=true;}~Rest(){variationRests=was;}} rest;write();
     if(p.sections.size()!=form)shown.clear();
     if(far){auto heard=p;if(far<0)takeUpFirst(p,heard,far<-1);else otherTakes(p,heard,far>1);p.sections=heard.sections;
        for(int ti=0;ti<(int)p.tracks.size();++ti)for(int ci=0;ci<(int)p.tracks[(size_t)ti].clips.size();++ci){auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];auto& other=heard.tracks[(size_t)ti].clips[(size_t)ci];
            const auto was=before.find({ti,ci});const bool wrote=editableTake(p,scope,track,section,ti,ci)||(was!=before.end()&&was->second!=engineOutput(c.notes));
            if(wrote)shown.erase({ti,ci});if(!wrote||other.notes==c.notes)continue;
            c.own.notes=std::move(c.notes);c.own.bend=c.expression[2];c.notes=std::move(other.notes);c.expression[2]=std::move(other.expression[2]);c.own.shown=engineOutput(c.notes);}}}
    for(auto& [id,c]:shown){auto& t=p.tracks[(size_t)id.first];if(id.second<(int)t.clips.size()&&before[id]==engineOutput(t.clips[(size_t)id.second].notes)){auto& now=t.clips[(size_t)id.second];now.own=std::move(c.own);now.notes=std::move(c.notes);now.expression[2]=std::move(c.expression[2]);}}
}
void applyVariation(Project& p){p.normalise();varied(p,Scope::song,0,0,[]{});p.normalise();}
