// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// EVERYBODY IN TUNE WITH EVERYBODY. A section of Project.cpp, which includes it once; not a header for anybody else.
//
// The last reading of the harmony, on the notes as they will sound. The passes before it make a new song agree with itself; a part asked for again by itself arrives in a band that has already
// played and cannot move, so the part that arrives is the one that listens: to the melody, the bass and every other hand, whoever they are. It does four things.
//   A chord has its third (or the fourth of a sus). Fifth, seventh and ninth alone are another chord over this bass: where nobody sounds the third, an inner finger of the hand does.
//   In one hand no two fingers are a semitone (or a ninth of it) apart: a major seventh beside its own root, a thirteenth beside the seventh. The plainer of the two goes to its octave, or is left out.
//   No note stands a semitone from another player's: a hand takes the nearest tone of the chord that is free, the melody the nearest note of its scale.
//   A bass note that only leads to the next chord is short: held for a beat under this one it is a wrong note, and becomes a tone of the chord.
// The ninth right under the minor third stays inside one hand: it is how that chord is played.
struct InTune {
    Project& p;const std::function<bool(int,int)>& mine;
    struct Heard {double from,to;int pitch,track;};
    static constexpr int players[]{1,2,3,0,leadTrack};   // the bass first, on the chord alone: its line is the same whoever plays over it. Then who yields: the pad to everybody, the guitar, the keys; the melody last
    std::vector<Heard> band;double longest=0;
    void listen(int but){band.clear();longest=0;for(int ti:players)if(ti!=but&&ti<(int)p.tracks.size()&&p.tracks[(size_t)ti].instrument!="sample")for(const auto& n:soundingNotes(p,ti)){band.push_back({n.from,n.to,n.pitch,ti});longest=std::max(longest,n.to-n.from);}
        std::stable_sort(band.begin(),band.end(),[](const Heard& a,const Heard& b){return a.from<b.from;});}
    // how long `q` stands against the others, and from when
    double against(int ti,int q,double from,double to,double* since=nullptr) const {
        double sum=0;if(since)*since=to;for(auto it=std::lower_bound(band.begin(),band.end(),from-longest-1e-9,[](const Heard& h,double b){return h.from<b;});it!=band.end()&&it->from<to;++it){const int d=std::abs(it->pitch-q);if(d!=1&&d!=13&&d!=25)continue;
            const double a=std::max(from,it->from),both=std::min(to,it->to)-a;
            if(brushes(ti,it->track,d,both,std::abs(from-it->from)))continue;sum+=both;if(since)*since=std::min(*since,a);}
        return sum;}
    static bool brushes(int ti,int other,int d,double both,double apart){const bool low=ti==1||other==1;return d==25?!low||both<.35:low?both<.3:both<(apart<.11?.1:.2);}
    // a suspension, an appoggiatura: half a beat at most between the melody and a hand, and the first of the two to leave goes at once, by step, to a note that rests. That is not out of tune, it is what a melody is for
    bool leans(int ti,const std::vector<Note>& notes,size_t i,double at) const {
        const auto& n=notes[i];const double from=at+n.start,to=from+n.length;bool any=false;
        for(auto it=std::lower_bound(band.begin(),band.end(),from-longest-1e-9,[](const Heard& h,double b){return h.from<b;});it!=band.end()&&it->from<to;++it){const int d=std::abs(it->pitch-n.pitch);if(d!=1&&d!=13&&d!=25)continue;
            const double both=std::min(to,it->to)-std::max(from,it->from);if(brushes(ti,it->track,d,both,std::abs(from-it->from)))continue;if((ti==leadTrack)==(it->track==leadTrack)||ti==1||it->track==1||both>.55)return false;
            const auto rests=[&](int q,int stays){const int step=std::abs(q-stays);return step!=1&&step!=13&&step!=25;};bool home=false;
            if(to<=it->to+.1){for(size_t j=i+1;j<notes.size();++j){const auto& o=notes[j];if(o.start<std::max(n.start+.1,n.start+n.length-.12))continue;if(o.start>n.start+n.length+.2)break;const int step=std::abs(o.pitch-n.pitch);if(step>=1&&step<=2&&rests(o.pitch,it->pitch)&&against(ti,o.pitch,at+o.start,at+o.start+o.length)<=0){home=true;break;}if(ti==leadTrack)break;}}
            else for(auto next=it+1;next!=band.end()&&next->from<=it->to+.2;++next){if(next->track!=it->track||next->from<std::max(it->from+.1,it->to-.12))continue;const int step=std::abs(next->pitch-it->pitch);if(step>=1&&step<=2&&rests(next->pitch,n.pitch)){home=true;break;}if(it->track==leadTrack)break;}
            if(!home)return false;any=true;}
        return any;}
    bool sounds(int pc,double from,double to) const {for(auto it=std::lower_bound(band.begin(),band.end(),from-longest-1e-9,[](const Heard& h,double b){return h.from<b;});it!=band.end()&&it->from<to;++it)if(pitchClass(it->pitch)==pc&&std::min(to,it->to)-std::max(from,it->from)>=std::min(.2,(to-from)*.5))return true;return false;}
    // (a stroke just before a change, and held into it, belongs to the chord it announces)
    sgk::Chord chord(int si,double from,double to) const {const auto now=chordAtBeat(activeHarmony(p,si),from);if(to-from<.3)return now;const double later=std::min(from+.5,to-.02);const int then=p.sectionAtBeat(later);if(then<0)return now;const auto next=chordAtBeat(activeHarmony(p,then),later);return next.rootPc==now.rootPc&&next.third==now.third?now:next;}
    static bool tone(const sgk::Chord& ch,int q){const int r=pitchClass(q-ch.rootPc);if(r==0)return true;for(int k=0;k<ch.tones.size;++k)if(ch.tones[k]%12==r)return true;return false;}
    static int weight(const sgk::Chord& ch,int q){const int r=pitchClass(q-ch.rootPc);return isGuide(ch,r)?3:tone(ch,q)&&r!=0&&r!=ch.fifth%12?2:tone(ch,q)?1:0;}   // what the chord would miss most
    static bool beside(const sgk::Chord& ch,int low,int high){const int d=high-low;if(d!=1&&d!=13)return false;
        const int r=pitchClass(low-ch.rootPc);if(d==1&&low>=55&&r==2&&ch.third==3)return false;   // the ninth under the minor third
        return !(r==0&&tone(ch,high));}   // (a flat ninth the chord asks for)
    void hand(int ti,Clip& c,double at){
        auto& notes=c.notes;inOrder(notes);std::vector<char> gone(notes.size(),0);bool any=false;const auto theme=handOver(p);
        const auto sings=[&](const Note& n){if(theme.track!=ti||theme.section<0)return false;const double b=at+n.start-p.sectionStart(theme.section);return b>=16.-.09&&b<20.-.09;};
        const auto voices=[&](size_t i){int k=0;for(size_t j=0;j<notes.size();++j)k+=!gone[j]&&!notes[j].articulationKey&&std::abs(notes[j].start-notes[i].start)<.11;return k;};
        // is there room in the hand for `q`: not on a finger, not beside one, not thick in the low octaves
        const auto room=[&](size_t i,int q){const auto& n=notes[i];if(q<36||q>100)return false;for(size_t j=0;j<notes.size();++j){const auto& o=notes[j];if(j!=i&&!gone[j]&&o.pitch==q&&std::abs(o.start-n.start)<.14)return false;if(j==i||gone[j]||o.articulationKey||o.start>=n.start+n.length-.02||o.start+o.length<=n.start+.02)continue;const int d=std::abs(o.pitch-q);if(d<2||d==13||(d<5&&std::min(o.pitch,q)<50))return false;}return true;};
        // (the highest finger of a build-up is the one that climbs: it never steps back, and is never left out)
        const auto climbs=[&](size_t i){const int si=p.sectionAtBeat(at+notes[i].start+.03);if(si<0||p.sections[(size_t)si].type!=Section::buildup)return false;for(size_t j=0;j<notes.size();++j)if(!gone[j]&&notes[j].pitch>notes[i].pitch&&std::abs(notes[j].start-notes[i].start)<.11)return false;return true;};
        const auto move=[&](size_t i,bool octaves){const int floor=climbs(i)?notes[i].pitch:0;auto& n=notes[i];const double from=at+n.start,to=from+n.length;const int si=p.sectionAtBeat(from+.03);if(si<0)return false;const auto ch=chord(si,from+.05,to);
            int low=127,top=0;for(size_t j=0;j<notes.size();++j)if(!gone[j]&&j!=i&&std::abs(notes[j].start-n.start)<.11){low=std::min(low,notes[j].pitch);top=std::max(top,notes[j].pitch);}
            if(octaves)for(int q:{n.pitch-12,n.pitch+12})if(q>=48&&q>=floor&&(low>top||(q>=low-5&&q<=(n.pitch>top?top+5:top)))&&room(i,q)&&against(ti,q,from,to)<=0){n.pitch=q;return true;}
            for(int d:{-1,1,-2,2,-3,3,-4,4,-5,5})if(const int q=n.pitch+d;q>=floor&&(n.pitch>top||q<=top)&&tone(ch,q)&&room(i,q)&&against(ti,q,from,to)<=0){n.pitch=q;return true;}
            return false;};
        for(size_t i=0;i<notes.size();){size_t end=i;while(end<notes.size()&&notes[end].start-notes[i].start<.11)++end;const size_t first=i;i=end;const double from=at+notes[first].start;const int si=p.sectionAtBeat(from+.12);if(si<0)continue;
            double to=from;for(size_t k=first;k<end;++k)to=std::max(to,at+notes[k].start+notes[k].length);
            const auto ch=chord(si,from+.12,to);if(ch.third<0)continue;const int third=ch.third%12;std::set<int> said;int top=0;bool other=false;
            for(size_t k=first;k<end;++k){const auto& n=notes[k];other=other||n.articulationKey||sings(n);said.insert(pitchClass(n.pitch-ch.rootPc));top=std::max(top,n.pitch);}
            for(size_t k=first;k-->0&&at+notes[k].start>from-.55;)if(pitchClass(notes[k].pitch-ch.rootPc)==third)said.insert(third);   // (the same hand has just said it)
            if(other||said.size()<3||said.count(third)||sounds(pitchClass(ch.rootPc+third),from,to))continue;
            size_t who=notes.size();int where=0;double least=1e9;
            for(size_t k=first;k<end;++k){const auto& n=notes[k];const int r=pitchClass(n.pitch-ch.rootPc);for(int d:{-1,1,-2,2,-3,3,-4,4,-5,5}){const int q=n.pitch+d;if(pitchClass(q-ch.rootPc)!=third||q>top+2||(climbs(k)&&q<n.pitch))continue;
                const double cost=std::abs(d)+(n.pitch==top?4.:0.)+(r==0||r==ch.fifth%12?0.:isGuide(ch,r)?5.:2.);if(cost<least&&room(k,q)&&against(ti,q,at+n.start,at+n.start+n.length)<=0){least=cost;who=k;where=q;}}}
            if(who<notes.size()){notes[who].pitch=where;any=true;}}
        for(size_t i=0;i<notes.size();++i)for(size_t j=i+1;j<notes.size()&&!gone[i]&&notes[j].start<notes[i].start+notes[i].length-.08;++j){if(gone[j]||notes[i].articulationKey||notes[j].articulationKey)continue;
            const auto &a=notes[i],&b=notes[j];if(a.start+a.length-b.start<.1||b.length<.1)continue;const double when=at+b.start;const int si=p.sectionAtBeat(when+.03);if(si<0)continue;const auto ch=chord(si,when+.05,at+std::min(a.start+a.length,b.start+b.length));if(!beside(ch,std::min(a.pitch,b.pitch),std::max(a.pitch,b.pitch)))continue;
            any=true;if(b.start-a.start>=.11){notes[i].length=std::max(.1,b.start-a.start-.02);continue;}   // (a line: the note before lets go)
            const size_t yields=weight(ch,a.pitch)<weight(ch,b.pitch)?i:weight(ch,a.pitch)>weight(ch,b.pitch)?j:a.pitch<b.pitch?i:j;if(!move(yields,true))gone[climbs(yields)?yields==i?j:i:yields]=1;}
        for(size_t i=0;i<notes.size();++i){auto& n=notes[i];if(gone[i]||n.articulationKey)continue;const double from=at+n.start,to=from+n.length;double since=to;if(against(ti,n.pitch,from,to,&since)<=0||leans(ti,notes,i,at))continue;any=true;
            if(const bool line=voices(i)<2||sings(n);line){if(!step(ti,n,from,to,[&](int q){return room(i,q);})&&since-from>.15)n.length=since-from-.02;continue;}
            if(move(i,false))continue;if(since-from>=.75)n.length=since-from-.03;else if(voices(i)>1){if(climbs(i))n.length=std::min(n.length,.2);else gone[i]=1;}}
        if(!any)return;std::vector<Note> kept;for(size_t i=0;i<notes.size();++i)if(!gone[i])kept.push_back(notes[i]);notes=std::move(kept);}
    // a note of a line goes by step to one of its scale that is free: a long one to a tone of the chord if there is one
    template<class Room> bool step(int ti,Note& n,double from,double to,Room&& room,int before=-1,int after=-1){
        const int si=p.sectionAtBeat(from+.03);if(si<0)return false;const auto h=activeHarmony(p,si);const auto ch=chord(si,from+.05,to);const auto& iv=sgk::scaleIntervals(h.scale);int best=-1;double least=1e9;
        for(int d:{-1,1,-2,2,-3,3,-4,4}){const int q=n.pitch+d;const bool own=tone(ch,q);if(!own&&std::find(iv.begin(),iv.end(),pitchClass(q-h.key))==iv.end())continue;if(!room(q)||against(ti,q,from,to)>0)continue;
            double cost=std::abs(d)+(own?0.:to-from>.7?3.:1.);if(before>=0){if((q-before)*(n.pitch-before)<0)cost+=1.5;if(q==before&&n.pitch!=before)cost+=2;if(std::abs(q-before)>std::max(9,std::abs(n.pitch-before)))cost+=3;}if(after>=0){if((after-q)*(after-n.pitch)<0)cost+=1.5;if(q==after&&n.pitch!=after)cost+=2;if(std::abs(after-q)>std::max(9,std::abs(after-n.pitch)))cost+=3;}
            if(cost<least){least=cost;best=q;}}
        if(best<0)return false;n.pitch=best;return true;}
    void melody(Clip& c,double at){
        auto& notes=c.notes;inOrder(notes);
        // (the same note four times, or two in turn for five, is a tune that has stopped: a note moved for the harmony does not do that to it)
        const auto stops=[&](size_t i,int q){const auto at=[&](size_t k){return k==i?q:notes[k].pitch;};for(size_t k=std::max<size_t>(i,3);k<=i+4&&k<notes.size();++k){if(k-i<=3&&notes[k].start-notes[k-3].start<=6&&at(k)==at(k-1)&&at(k)==at(k-2)&&at(k)==at(k-3))return true;
            if(k>3&&notes[k].start-notes[k-4].start<=6&&at(k)!=at(k-1)&&at(k)==at(k-2)&&at(k)==at(k-4)&&at(k-1)==at(k-3))return true;}return false;};
        for(size_t i=0;i<notes.size();++i){auto& n=notes[i];if(n.articulationKey)continue;const double from=at+n.start,to=from+n.length;const int si=p.sectionAtBeat(from+.03);const bool rises=si>=0&&p.sections[(size_t)si].type==Section::buildup;double since=to;if(against(leadTrack,n.pitch,from,to,&since)<=0||leans(leadTrack,notes,i,at))continue;
            if(since-from>=.5){n.length=since-from-.03;continue;}   // (the note was there first: it lets go)
            if(!step(leadTrack,n,from,to,[&](int q){return q>=48&&q<=96&&!stops(i,q)&&!(rises&&i&&q<notes[i-1].pitch);},i?notes[i-1].pitch:-1,i+1<notes.size()?notes[i+1].pitch:-1)&&since-from>.15)n.length=since-from-.02;}}
    void bass(Clip& c,double at){
        const auto m=momentPlace(p);   // (where the bass says the hook with the melody it says the melody's notes)
        for(auto& n:c.notes){if(n.articulationKey||n.length<.3)continue;const double from=at+n.start;const int si=p.sectionAtBeat(from+.03);if(si<0)continue;if(m.kind==Moment::sings&&m.section==si){const long k=gridStep(from-p.sectionStart(si));if(k>=m.from&&k<m.to)continue;}const auto ch=chord(si,from+.05,from+n.length);if(tone(ch,n.pitch)||!(tone(ch,n.pitch-1)||tone(ch,n.pitch+1)))continue;
            int best=-1;for(int d=1;d<=7&&best<0;++d)for(int q:{n.pitch-d,n.pitch+d}){const int r=pitchClass(q-ch.rootPc);if(best<0&&q>=28&&q<=55&&(r==0||r==ch.fifth%12||(ch.third>0&&r==ch.third%12)))best=q;}
            if(best>0)n.pitch=best;}}
    void everybody(){
        for(int ti:players){if(!writtenByBand(p,ti)||p.tracks[(size_t)ti].freeTimeline)continue;auto& clips=p.tracks[(size_t)ti].clips;bool heard=false;
            for(int ci=0;ci<(int)clips.size();++ci){auto& c=clips[(size_t)ci];if(!playable(c)||!mine(ti,ci))continue;if(!heard){listen(ti);heard=true;}const double at=p.clipStart(ti,ci);
                const auto was=c.notes;if(ti==leadTrack)melody(c,at);else if(ti==1)bass(c,at);else hand(ti,c,at);
                if(!(was==c.notes)){inOrder(c.notes);tidyNotes(c,p.clipLength(ti,ci));if(c.bandResult)c.bandResult=engineOutput(c.notes);}}}}   // (as the project stores them: the next APPLY finds the take it left)
};
static void inTune(Project& p,const std::function<bool(int,int)>& mine){if((int)p.tracks.size()>leadTrack)InTune{p,mine,{},0}.everybody();}
