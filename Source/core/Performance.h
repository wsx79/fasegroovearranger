// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// FEEL, AND PARTS THAT STAY CLEAR OF THE MELODY. A section of Project.cpp, which includes it once; not a header for anybody else.
//
// A take is always written at the FEEL it was drawn with (Clip::feelWritten), whatever the knob says now, so turning the knob can never change a note: it changes how
// the notes are played. At the FEEL of the take they are played as written; below, what the players added (their wander, their habits, the swell of the phrase,
// the touch of each stroke) is taken away little by little, and at 0 nobody leaves the groove; above, there is more of it, and the accents and the articulation
// follow the phrase. The same song, the same FEEL and the same seed always play the same way. The kick is the clock: FEEL never touches it.
//
// Like the variation between sections, what is heard differs from what is written only in Clip::notes; Clip::own keeps the notes of the take.
static double feelOf(const Project& p,const Track& t,const Clip& c){return std::clamp(takeFeel(t.engine.humanize,c.feel[2],p.settings.humanize),0.,1.);}
void rememberFeel(Project& p){for(auto& t:p.tracks)if(hasGenerator(t))for(auto& c:t.clips)if(c.feelWritten<0)c.feelWritten=feelOf(p,t,c);}
// A loop and the vocal chops are played by those who write them: they are written again at the new FEEL.
static bool playsItself(const Track& t,const Clip& c){return c.loopLength>0||t.vocalChops;}
// While a take is being written, every clip is at the FEEL it was written at; afterwards the knobs stand where they were.
struct AsWritten {
    Project& p;std::vector<std::pair<size_t,double>> knobs;
    explicit AsWritten(Project& project):p(project){}
    AsWritten(const AsWritten&)=delete;AsWritten& operator=(const AsWritten&)=delete;
    void begin(){
        for(size_t ti=0;ti<p.tracks.size();++ti){auto& t=p.tracks[ti];if(!hasGenerator(t))continue;bool other=false;
            for(auto& c:t.clips){const double now=feelOf(p,t,c);if(c.feelWritten<0||playsItself(t,c))c.feelWritten=now;other=other||c.feelWritten!=now;}
            if(!other)continue;for(auto& c:t.clips){c.feelAsked=c.feel[2];c.feel[2]=c.feelWritten;}knobs.push_back({ti,t.engine.humanize});t.engine.humanize=-1;}
    }
    ~AsWritten(){for(const auto& [ti,knob]:knobs){auto& t=p.tracks[ti];t.engine.humanize=knob;for(auto& c:t.clips)if(c.feelAsked>-2){c.feel[2]=c.feelAsked;c.feelAsked=-2;}}
        rememberFeel(p);}   // (a clip the new form has added)
};
// The accompaniment gives way to the melody: a voice of a chord that would hold a semitone or a minor ninth against the lead, or against a line another hand plays alone, stops where
// that note comes, or is left out where it is struck with it. Two voices of the chord always stay, and so
// does a rub that moves on by step: a suspension, an appoggiatura. `may`: the clips the generator wrote.
static void keepPartsClear(Project& p,const std::function<bool(int,int)>& may){
    constexpr double held=.19;const std::vector<int> hands{0,3};
    // a line: strokes of one voice, or of two an octave apart
    const auto lineOf=[&](int ti){SoundingParts out(1);if(ti>=(int)p.tracks.size()||p.tracks[(size_t)ti].mute)return out;auto& t=p.tracks[(size_t)ti];
        for(size_t ci=0;ci<t.clips.size();++ci){auto c=t.clips[ci];const double at=p.clipStart(ti,(int)ci);for(const auto& a:compStrokes(c,at)){if(a.v.size()>2||(a.v.size()==2&&(c.notes[a.v[1]].pitch-c.notes[a.v[0]].pitch)%12))continue;for(size_t i:a.v)out[0].push_back({at+c.notes[i].start,at+c.notes[i].start+c.notes[i].length,c.notes[i].pitch});}}
        std::sort(out[0].begin(),out[0].end(),[](const SoundingNote& a,const SoundingNote& b){return a.from!=b.from?a.from<b.from:a.pitch<b.pitch;});return out;};
    const auto lead=soundingNotes(p,leadTrack);
    for(int ti:hands){if(ti>=(int)p.tracks.size())continue;auto& t=p.tracks[(size_t)ti];SoundingParts melody{lead,lineOf(ti==0?3:0)[0]};if(ti==3)melody.push_back(soundingNotes(p,0));   // (the guitar is the smaller hand: it gives way to the piano's chords too)
        for(size_t ci=0;ci<t.clips.size();++ci){auto& c=t.clips[ci];if(!may(ti,(int)ci)||!playable(c))continue;const double at=p.clipStart(ti,(int)ci);inOrder(c.notes);std::vector<char> gone(c.notes.size(),0);bool any=false;
            for(const auto& a:compStrokes(c,at)){size_t left=a.v.size();
                for(size_t k=a.v.size();k-->0;){auto& n=c.notes[a.v[k]];const double from=at+n.start,to=from+n.length;double meets=to;
                    for(const auto& part:melody)eachSounding(part,from,to,[&](const SoundingNote& o){if(semitoneApart(o.pitch,n.pitch)&&std::min(o.to,to)-std::max(o.from,from)>held&&!lineMovesOn(part,o,n.pitch,from,to)&&!voiceMovesOn(c,a.v[k],at,o))meets=std::min(meets,std::max(o.from,from));});
                    if(meets>=to)continue;
                    if(meets-from>=std::max(.24,n.length*.45)){n.length=meets-from-1./64.;any=true;}   // (it has been heard: it lifts as the melody comes in)
                    else if(left>2){gone[a.v[k]]=1;--left;any=true;}}}
            if(!any)continue;std::vector<Note> kept;for(size_t i=0;i<c.notes.size();++i)if(!gone[i])kept.push_back(c.notes[i]);c.notes=std::move(kept);tidyNotes(c,p.clipLength(ti,(int)ci));}}
}
// The clip as it is played at the FEEL asked for. `from` is the player whose time it keeps: its own, or the bass for the sub written under it.
static void playAtFeel(const Project& p,int ti,int ci,int from,double was,double now,Clip& c){
    if(ti==4||c.notes.empty()||std::abs(now-was)<.0005)return;
    const auto &t=p.tracks[(size_t)ti],&player=p.tracks[(size_t)from];const bool drum=isDrumTrack(ti),added=t.part==2||ti>=trackCount&&t.part!=1,machine=isElectronicGenre(p.settings.genre),line=ti==1||ti==leadTrack||t.part>0;
    const double begin=p.clipStart(ti,ci),beats=p.clipLength(ti,ci),beat=60000./std::max(30.,p.bpmAt(begin)),swing=lateBy(p,t,c);
    const double less=now<was?1.-now/std::max(.001,was):0.,more=now>was?(now-was)/(1.-was):0.;   // (how much of what was played is taken away, how much is added)
    const auto clock=clockSeedOf(p,player),own=mix(clock^0x7a3d1c59U^(std::uint32_t)from*0x9e3779b1U);const auto time=ensembleTime(p,from,was);const auto seed=identity(p).seed;
    const bool hand=!machine&&!added&&(from==0||from==1||from==3)&&writtenByBand(p,from);const auto who=playerOf(p,from);const double amount=std::min(2.,was*5.);
    // how far this part goes at 100 % beyond what it was written with, in milliseconds; and how much its level moves
    const double reach=(machine?.45:1.)*(from==1?8.:from==0||from==3?22.:from==2?18.:from==leadTrack||added?18.:from==5||from==6?7.:from==8||from==9||from==10?8.:from==16?0.:12.);
    const bool backbeat=from==5||from==6;
    inOrder(c.notes);struct Move {double was,now;};std::vector<Move> moves;double before=-1,beforeWas=-1;std::vector<double> starts(c.notes.size()),ends(c.notes.size());
    for(size_t i=0;i<c.notes.size();++i){starts[i]=c.notes[i].start;ends[i]=starts[i]+c.notes[i].length;}
    for(size_t i=0;i<c.notes.size();){size_t j=i+1;while(j<c.notes.size()&&starts[j]-starts[i]<.11&&(!drum||starts[j]-starts[i]<.05))++j;   // (a chord, a strum: one stroke)
        const double at=starts[i],absolute=begin+at;const long k=std::lround((absolute-.02)*4);const double groove=k*.25+((k&1)?swing:0.)-begin;const bool onGroove=std::abs(at-groove)<.07;const double place=onGroove?groove:at;
        const long bar16=((k%16)+16)%16;const int si=p.sectionAtBeat(absolute+1./32.);const auto stroke=playedStroke(clock,from,begin+std::max(0.,place));double move=0;
        if(less>0&&!added){
            double late=time.pocket+wander(clock,begin+std::max(0.,place))*time.drift*time.coupling;if(late<0&&bar16==0)late=0;late=std::clamp(late,from==1||from==leadTrack?-1.5:0.,time.pocket+time.drift)/beat;
            if(hand&&si>=0)if(const auto habit=handLate(who,seed,from,k-std::lround(p.sectionStart(si)*4),amount))late+=*habit;
            move=-late*less;if(onGroove&&std::abs(at-late-groove)<.012)move+=(groove-(at-late))*less;   // (what is left of it, by a hair: at 0 the stroke is on the groove)
        }
        if(more>0){   // the slow wander of the hand inside the phrase, the habit of this step, and the phrase that leans forward and settles
            const double habit=(int)(mix(own^(std::uint32_t)(((k%32)+32)%32)*0x85ebca6bU)%2001)/1000.-1.,x=(double)(((k%128)+128)%128)/128.;
            double ms=reach*(.55*wander(own,begin+std::max(0.,place)*.5)+.5*habit*(bar16%4==0?.5:1.)+(drum?0.:.3*(x<.7?-x:x>.88?(x-.88)*5.:-.7+(x-.7)*3.)));
            if(from==1&&bar16%4==0)ms*=.3;   // (on the beat the bass is with the kick)
            if(bar16==0)ms=std::max(0.,ms*.5);move+=ms*more/beat;}
        double start=std::max(0.,at+move);if(beforeWas>=0&&at-beforeWas>1./64.)start=std::max(start,before+std::min(.045,(at-beforeWas)*.5));start=std::min(start,std::max(0.,beats-1./32.));move=start-at;before=start;beforeWas=at;
        if(moves.empty()||at-moves.back().was>1e-6)moves.push_back({at,start});
        const double swell=phraseSwell(p,begin,std::max(0.,place),beats);const double follows=j<c.notes.size()?starts[j]-at:beats-at;
        for(size_t n=i;n<j;++n){auto& note=c.notes[n];if(note.articulationKey){note.start=std::max(0.,note.start+move);continue;}
            const double end=ends[n];const int level=note.velocity;double velocity=level;
            if(less>0&&!added&&!machine)velocity=(velocity-stroke.velocity*less)/(1.+(swell-1.)*less);
            if(more>0){const double lean=bar16==0?6.:bar16==8?3.:bar16%4==0?0.:bar16%2==0?-2.5:-6.;velocity=velocity*(1.+(swell-1.)*more*(machine?.4:1.))+more*(stroke.velocity*1.2+(backbeat?0.:drum?lean*.5:lean));}
            note.velocity=std::max(1,bandLevel(velocity,ti));if(backbeat)note.velocity=level>=85?std::max(note.velocity,86):std::min(note.velocity,84);   // (a ghost never becomes a backbeat, or the reverse)
            note.start=std::clamp(note.start+move,0.,std::max(0.,beats-1./64.));
            double length=note.length>=.5?end-note.start:note.length;   // (a held note ends where it ended)
            if(note.length<.5&&!drum){if(less>0&&!added)length/=1.+(stroke.gate-1.)*less;
                if(more>0){const bool steps=line&&j<c.notes.size()&&std::abs(c.notes[j].pitch-note.pitch)<=2&&follows<=.55;length*=steps?1.+.35*more:1.-(bar16%4==0?.05:.22)*more;if(steps)length=std::min(length,follows+.02);}   // (a step is tied, a leap and an upbeat are let go)
                length=std::min(length,note.length<.25?.249:.499);}
            note.length=std::max(1./64.,std::min(length,beats-note.start));}
        i=j;}
    // Two strokes that did not touch do not touch now; a line stays one voice.
    for(size_t i=0;i<c.notes.size();++i)for(size_t j=i+1;j<c.notes.size()&&starts[j]<ends[i]+.12;++j)if((line||c.notes[j].pitch==c.notes[i].pitch)&&starts[j]-starts[i]>1./64.&&ends[i]<=starts[j]+1e-6&&!c.notes[i].articulationKey&&!c.notes[j].articulationKey){
        c.notes[i].length=std::max(1./64.,std::min(c.notes[i].length,c.notes[j].start-c.notes[i].start-(ends[i]<starts[j]-1e-6?1./64.:0.)));break;}
    // The bend goes with the note it bends.
    if(autoBendLane(c.expression[2])&&!c.expression[2].locked&&!moves.empty()){auto& points=c.expression[2].points;const auto were=points;for(auto& q:points){const auto next=std::upper_bound(moves.begin(),moves.end(),q.beat+1e-6,[](double b,const Move& m){return b<m.was;});
        const auto &a=next==moves.begin()?moves.front():*(next-1);double by=a.now-a.was;if(next!=moves.end()&&next!=moves.begin()&&next->was>a.was){const double x=(q.beat-a.was)/(next->was-a.was);by+=(next->now-next->was-by)*x;}q.beat=std::clamp(q.beat+by,0.,beats);}
        for(size_t i=0;i+1<points.size();++i)if(!scoopStart(points[i])&&scoopStart(points[i+1])&&were[i+1].beat-were[i].beat<=scoopLead+1e-9)points[i].beat=std::max(0.,points[i+1].beat-(were[i+1].beat-were[i].beat));   // (the wheel rests right before the scoop)
        normaliseExpression(c,beats);}
    tidyNotes(c,beats);
}
