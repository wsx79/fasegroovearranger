// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// Regression checks for user-reported arranger problems (loop, GENERATE SONG,
// instrument-panel changes and the MIDI editor's REGENERATE).
#pragma once
#include <functional>
namespace fixchecks {
inline std::vector<std::tuple<int,int,int,int>> trackPrint(const fga::Track& t){
    std::vector<std::tuple<int,int,int,int>> r;
    for(size_t c=0;c<t.clips.size();++c)for(const auto& n:t.clips[c].notes)r.emplace_back((int)c,(int)std::lround(n.start*960),n.pitch,n.lane);
    return r;
}
inline void verifyLoopControls(){
    auto p=fga::newProject(1);
    p.clearLoop();check(!p.loop&&!p.hasLoopRegion(),"clear loop removes the region");
    check(p.toggleLoop()&&p.loop&&p.loopStart==0&&p.loopEnd==p.length(),"loop on without a region loops the song");
    check(!p.toggleLoop()&&!p.loop&&p.hasLoopRegion(),"loop off keeps the region");
    p.setLoopRegion(16,32);check(p.loop&&p.loopStart==16&&p.loopEnd==32,"selection loop set");
    const auto looped=p;
    check(!p.toggleLoopRegion(16,32)&&!p.loop&&!p.hasLoopRegion(),"same selection again removes the loop");
    p.normalise();check(!p.loop&&!p.hasLoopRegion(),"removed loop stays removed after normalise");
    check(p.toggleLoopRegion(32,16)&&p.loop&&p.loopStart==16&&p.loopEnd==32,"selection loop can be set again");
    check(p.loop==looped.loop&&p.loopStart==looped.loopStart&&p.loopEnd==looped.loopEnd,"toggle round trip is undo-consistent");
    check(p.toggleLoopRegion(0,8)&&p.loopStart==0&&p.loopEnd==8,"another selection moves the loop instead of removing it");
    p.clearLoop();p.resizeSection(0,16);p.normalise();check(!p.loop&&!p.hasLoopRegion(),"cleared loop survives section edits");
    p.setLoopRegion(5,5);check(!p.loop&&!p.hasLoopRegion(),"empty selection does not create a loop");
}
inline void verifyGenerateSong(){
    // A genre change followed by GENERATE SONG builds the new genre's form.
    auto p=fga::newProject(1);const auto soulful=p.sections;
    fga::applyGenre(p,6);fga::generate(p,fga::Scope::song,0,0,4242);
    check(std::any_of(p.sections.begin(),p.sections.end(),[](const fga::SongSection& s){return s.name=="UK shuffle";}),"new song keeps the current genre's theme across alternate forms");
    check(std::none_of(p.sections.begin(),p.sections.end(),[](const fga::SongSection& s){return s.name=="Soulful verse"||s.name=="Soulful chorus";}),"new genre does not retain the previous genre's sections");
    verifyClubProject(p,6,"");
    // Timeline edits detach tracks; without locks a new song still varies the form.
    auto q=fga::newProject(1);q.detachTrack(4);q.detachTrack(0);
    std::vector<int> bars;for(const auto& s:q.sections)bars.push_back(s.bars);
    const auto kick=trackPrint(q.tracks[4]),piano=trackPrint(q.tracks[0]);
    fga::generate(q,fga::Scope::song,0,0,777);
    std::vector<int> after;for(const auto& s:q.sections)after.push_back(s.bars);
    check(after!=bars,"detached tracks no longer freeze the form");
    check(trackPrint(q.tracks[4])!=kick&&trackPrint(q.tracks[0])!=piano,"new song writes new parts");
    // Every press draws a new arrangement.
    auto a=q;fga::generate(a,fga::Scope::song,0,0,1001);auto b=a;fga::generate(b,fga::Scope::song,0,0,2002);
    check(trackPrint(a.tracks[4])!=trackPrint(b.tracks[4])||trackPrint(a.tracks[0])!=trackPrint(b.tracks[0]),"consecutive songs differ");
    // Locks keep both the structure and the locked notes.
    auto l=fga::newProject(1);l.tracks[4].clips[1].locked=true;const auto lockedClip=l.tracks[4].clips[1];const auto form=l.sections;
    fga::applyGenre(l,6);fga::generate(l,fga::Scope::song,0,0,31337);
    check(l.sections.size()==form.size()&&l.sections[1].name==form[1].name&&l.tracks[4].clips[1]==lockedClip,"locked clip keeps form and notes");
    // A form the user built is kept.
    auto u=fga::newProject(1);u.sections={{fga::Section::main,8,"Mine"},{fga::Section::drop,8,"Also mine"}};u.normalise();
    fga::applyGenre(u,6);fga::generate(u,fga::Scope::song,0,0,99);
    check(u.sections.size()==2&&u.sections[0].name=="Mine","user form survives a new song");
    (void)soulful;
}
inline void verifyInstrumentChanges(){
    auto p=fga::newProject(1);
    const auto bass=trackPrint(p.tracks[1]),piano=trackPrint(p.tracks[0]);
    bool grooveFollows=false;
    for(int pattern:{0,1,2,7}){auto q=p;q.tracks[0].engine.pattern=pattern;fga::applyInstrumentChange(q,0,false);if(trackPrint(q.tracks[0])!=piano)grooveFollows=true;check(trackPrint(q.tracks[1])==bass,"piano groove leaves bass notes alone");}
    check(grooveFollows,"piano groove change re-renders the piano part");
    auto again=p;fga::applyInstrumentChange(again,0,false);check(trackPrint(again.tracks[0])==piano,"applying unchanged settings keeps the take");
    // Harmony (key/scale/chords) also moves the parts that follow the chords.
    auto h=p;h.settings.key=(h.settings.key+5)%12;h.settings.scale=h.settings.scale==2?0:2;
    const auto strings=trackPrint(p.tracks[2]),guitar=trackPrint(p.tracks[3]);
    fga::applyInstrumentChange(h,0,true);
    check(trackPrint(h.tracks[0])!=piano&&trackPrint(h.tracks[1])!=bass,"harmony change re-renders piano and bass");
    check(strings.empty()||trackPrint(h.tracks[2])!=strings,"harmony change re-renders strings");
    check(guitar.empty()||trackPrint(h.tracks[3])!=guitar,"harmony change re-renders guitar");
    // Locks hold.
    auto k=p;k.tracks[1].locked=true;k.tracks[0].clips[1].locked=true;const auto lockedPiano=k.tracks[0].clips[1];
    k.settings.key=(k.settings.key+3)%12;fga::applyInstrumentChange(k,0,true);
    check(trackPrint(k.tracks[1])==bass&&k.tracks[0].clips[1]==lockedPiano,"locked track and clip ignore panel changes");
}
inline void verifyEditorRegenerate(){
    // The piano must hear the same bass figure on APPLY as on song creation.
    for(auto style:{fga::Genre::soulful,fga::Genre::gospel,fga::Genre::deepHouse,
                    fga::Genre::neoSoul,fga::Genre::discoHouse,fga::Genre::chill}){
        auto song=fga::newProject((int)style);
        fga::generate(song,fga::Scope::song,0,0,4242);
        for(int i=0;i<(int)song.sections.size();++i){
            if(song.sections[i].type!=fga::Section::drop)continue;
            const auto notes=song.tracks[0].clips[i].notes;
            const auto bass=song.tracks[1].clips;
            fga::generate(song,fga::Scope::clip,0,i,0);
            check(notes==song.tracks[0].clips[i].notes,"APPLY preserves the piano answer");
            fga::generateNewTake(song,fga::Scope::clip,0,i,17231);
            check(bass==song.tracks[1].clips,"new piano take preserves bass");
            break;
        }
    }
    auto p=fga::newProject(1);
    p.tracks[0].clips[1].notes.clear();const auto other=p.tracks[0].clips[2];const auto motif=p.tracks[0].clips[1].motifSeed;const auto engine=p.tracks[0].engine.pattern;
    check(fga::regenerateClip(p,0,1,12345),"editor regenerate runs");
    check(!p.tracks[0].clips[1].notes.empty()&&p.tracks[0].clips[1].motifSeed==motif&&p.tracks[0].engine.pattern==engine,"regenerate keeps the panel's take and settings");
    check(p.tracks[0].clips[2]==other,"regenerate touches only the edited clip");
    // The new notes are exactly what the current instrument settings render.
    auto q=p;fga::generate(q,fga::Scope::clip,0,1,0);check(q.tracks[0].clips[1].notes==p.tracks[0].clips[1].notes,"regenerated clip follows the instrument settings");
    p.tracks[0].engine.pattern=3;check(fga::regenerateClip(p,0,1,777),"regenerate after a panel change");
    auto r=p;r.tracks[0].clips[1].notes.clear();fga::generate(r,fga::Scope::clip,0,1,0);check(r.tracks[0].clips[1].notes==p.tracks[0].clips[1].notes,"regenerate uses the new groove setting");
    {   // Articulations touch only the takes a generation wrote, never a locked track or a locked CC1 curve.
        auto a=fga::newProject(0);auto& t=a.tracks[0];t.instrument="plugin";t.articulation=3;
        t.clips[1].notes={{0,.2,60,90,0},{.3,.2,62,90,0}};const auto hand=t.clips[1].notes;
        t.locked=true;fga::applyArticulation(a,0,1);check(a.tracks[0].clips[1].notes==hand,"a locked track keeps its note lengths under Legato");
        a.tracks[0].locked=false;fga::generate(a,fga::Scope::clip,0,0,5);check(a.tracks[0].clips[1].notes==hand,"regenerating one clip leaves the articulation of the others alone");
        a.tracks[0].articulation=1;auto& lane=a.tracks[0].clips[1].expression[1];lane.enabled=true;lane.locked=true;lane.points={{0,.3,0}};const auto curve=lane;
        fga::applyArticulation(a,0,1);check(a.tracks[0].clips[1].expression[1]==curve,"Dynamics keeps a locked CC1 curve");
    }
    {   // Latin House: guitar and lead answer the montuno only when the piano is heard.
        auto lp=fga::newProject(fga::latinHouseGenre);lp.tracks[0].mute=true;lp.settings.randomAutomation=false;fga::generate(lp);std::set<long> piano;int together=0;
        for(size_t ci=0;ci<lp.tracks[0].clips.size();++ci){const double at=lp.clipStart(0,(int)ci);for(const auto& n:lp.tracks[0].clips[ci].notes)piano.insert(std::lround((at+n.start)*4));}
        for(int ti:{3,fga::leadTrack})for(size_t ci=0;ci<lp.tracks[(size_t)ti].clips.size();++ci){const double at=lp.clipStart(ti,(int)ci);for(const auto& n:lp.tracks[(size_t)ti].clips[ci].notes)together+=piano.count(std::lround((at+n.start)*4))>0;}
        check(together>0,"a muted piano leaves the Latin guitar and lead whole");
    }
    {
        auto a=fga::newProject(0);auto& t=a.tracks[1];t.instrument="plugin";t.articulation=1;
        auto& c=t.clips[1];c.notes={{0,1./32.,24,90,0},{1,1./32.,25,90,0},{2,.2,60,90,0}};
        c.expression[1].enabled=true;c.expression[1].locked=true;c.expression[1].points={{0,.4,0}};const auto curve=c.expression[1];
        check(fga::setTrackArticulation(a,1,3)&&c.expression[1]==curve,"profile menu change preserves a locked CC1 lane");
        check(c.notes.size()==3&&c.notes[0].pitch==24&&c.notes[1].pitch==25,"Dynamics and Legato never identify musical C0/C#0 as keyswitches");
        t.locked=true;const auto before=c.notes;check(!fga::setTrackArticulation(a,1,0)&&c.notes==before&&c.expression[1]==curve,"locked track rejects profile changes");
        t.locked=false;check(fga::setTrackArticulation(a,1,2),"enable owned keyswitches");
        check(std::any_of(c.notes.begin(),c.notes.end(),[](const auto& n){return n.articulationKey;}),"keyswitches carry ownership");
        check(fga::setTrackArticulation(a,1,0)&&std::none_of(c.notes.begin(),c.notes.end(),[](const auto& n){return n.articulationKey;}),"Off removes only owned keyswitches");
        check(std::any_of(c.notes.begin(),c.notes.end(),[](const auto& n){return n.pitch==24&&!n.articulationKey;}),"Off preserves the musician's low note");
    }
    {
        bool responds=false;
        for(unsigned seed=1;seed<=8&&!responds;++seed){
            auto on=fga::newProject(fga::latinHouseGenre);on.settings.randomAutomation=false;on.settings.humanize=0;on.settings.swing=0;
            for(auto& t:on.tracks){t.engine.humanize=0;t.engine.swing=0;for(auto& c:t.clips)c.seed=seed;}
            auto off=on;off.tracks[0].mute=true;fga::generate(on);fga::generate(off);
            size_t heard=0,silent=0;for(const auto& c:on.tracks[3].clips)heard+=c.notes.size();for(const auto& c:off.tracks[3].clips)silent+=c.notes.size();
            responds=heard<silent;
        }
        check(responds,"audible Latin montuno thins weak guitar attacks; mute disables the interaction");
    }
    {   // VOCALS PRESENT: one project setting, read by every generation; OFF is the old behaviour.
        auto off=fga::newProject(1);off.settings.randomAutomation=false;check(!off.settings.vocalsPresent,"VOCALS PRESENT is off by default");
        auto on=off;on.settings.vocalsPresent=true;fga::generate(off,fga::Scope::song,0,0,4242);fga::generate(on,fga::Scope::song,0,0,4242);
        auto again=fga::newProject(1);again.settings.randomAutomation=false;fga::generate(again,fga::Scope::song,0,0,4242);
        check(again.tracks[fga::leadTrack].clips==off.tracks[fga::leadTrack].clips&&again.tracks[0].clips==off.tracks[0].clips,"VOCALS PRESENT off leaves generation as it was (deterministic)");
        check(on.settings.vocalsPresent,"VOCALS PRESENT survives a song generation");
        for(int ti:{1,4,5})check(on.tracks[(size_t)ti].clips==off.tracks[(size_t)ti].clips,"VOCALS PRESENT never touches kick, bass or the backbeat");
        size_t leadOn=0,leadOff=0;bool verseRoom=true,introSame=true;
        for(size_t ci=0;ci<on.tracks[fga::leadTrack].clips.size();++ci){leadOn+=on.tracks[fga::leadTrack].clips[ci].notes.size();leadOff+=off.tracks[fga::leadTrack].clips[ci].notes.size();
            const int si=on.sectionAtBeat(on.clipStart(fga::leadTrack,(int)ci)+.01);if(si<0)continue;const auto type=on.sections[(size_t)si].type;const double from=on.sectionStart(si),at=on.clipStart(fga::leadTrack,(int)ci);
            if(type==fga::Section::intro||type==fga::Section::outro)introSame=introSame&&on.tracks[fga::leadTrack].clips[ci]==off.tracks[fga::leadTrack].clips[ci];
            if(type==fga::Section::main)for(const auto& n:on.tracks[fga::leadTrack].clips[ci].notes)verseRoom=verseRoom&&((int)std::floor((at+n.start-from)/4+1e-9))%4>=2;}
        bool dropAnswer=false;
        for(size_t ci=0;ci<on.sections.size();++ci){
            if(on.sections[ci].type!=fga::Section::drop)continue;
            for(const auto& n:on.tracks[fga::leadTrack].clips[ci].notes){
                dropAnswer=true;
                check(std::fmod(n.start+.0625,16.)>=8.,"drop lead leaves the singer's first two bars free");
            }
        }
        check(dropAnswer,"the instrumental answer survives in the vocal drop");
        check(leadOn<leadOff,"VOCALS PRESENT thins the lead");check(verseRoom,"in a verse the lead answers only in the second half of each phrase");check(introSame,"intros and outros stay instrumental and unchanged");
        for(int ti:{0,2,3})for(size_t ci=0;ci<on.tracks[(size_t)ti].clips.size();++ci){const int si=on.sectionAtBeat(on.clipStart(ti,(int)ci)+.01);if(si<0||(on.sections[(size_t)si].type!=fga::Section::main&&on.sections[(size_t)si].type!=fga::Section::drop))continue;
            for(const auto& n:on.tracks[(size_t)ti].clips[ci].notes)check(n.pitch<84||on.tracks[(size_t)ti].clips[ci].locked,"keys, strings and guitar stay below the voice's presence range");}
        for(int phrase:{1,2}){auto moved=off;moved.settings.vocalsPresent=true;moved.settings.vocalPhrase=phrase;fga::generate(moved,fga::Scope::song,0,0,4242);bool room=true;
            for(size_t ci=0;ci<moved.tracks[fga::leadTrack].clips.size();++ci){const int si=moved.sectionAtBeat(moved.clipStart(fga::leadTrack,(int)ci)+.01);if(si<0||moved.sections[(size_t)si].type!=fga::Section::main)continue;const double from=moved.sectionStart(si),at=moved.clipStart(fga::leadTrack,(int)ci);
                for(const auto& n:moved.tracks[fga::leadTrack].clips[ci].notes){const int bar=(int)std::floor((at+n.start-from)/4+1e-9);room=room&&(phrase==1?bar%4<2:bar%8>=4);}}
            check(room,phrase==1?"singer on bars 3-4: the lead answers in bars 1-2":"8-bar phrases: the lead answers in bars 5-8");}
        auto regen=on;fga::generate(regen,fga::Scope::clip,fga::leadTrack,2,0);check(regen.tracks[fga::leadTrack].clips[2]==on.tracks[fga::leadTrack].clips[2],"a clip regeneration matches the song pass with VOCALS PRESENT");
        auto genre=on;fga::applyGenre(genre,7);check(genre.settings.vocalsPresent,"a genre change keeps VOCALS PRESENT");
        // the button on a song that is there
        auto toggled=off;fga::setVocals(toggled,true,toggled.settings.vocalPhrase);
        bool reshaped=toggled.tracks[fga::leadTrack].clips!=off.tracks[fga::leadTrack].clips;
        for(size_t ci=0;ci<toggled.tracks[fga::leadTrack].clips.size();++ci){const int si=toggled.sectionAtBeat(toggled.clipStart(fga::leadTrack,(int)ci)+.01);if(si<0||toggled.sections[(size_t)si].type!=fga::Section::main)continue;const double from=toggled.sectionStart(si),at=toggled.clipStart(fga::leadTrack,(int)ci);
            for(const auto& n:toggled.tracks[fga::leadTrack].clips[ci].notes)reshaped=reshaped&&((int)std::floor((at+n.start-from)/4+1e-9))%4>=2;}
        check(reshaped,"switching VOCALS PRESENT on an existing song reshapes it (the verse rule holds)");
    }
    {   // A section that returns varies: the lead an octave higher on odd returns, a layer entering late.
        auto r=fga::newProject(0);r.settings.randomAutomation=false;r.sections={{fga::Section::intro,8,"I"},{fga::Section::main,16,"A"},{fga::Section::drop,16,"D"},{fga::Section::main,16,"A2"},{fga::Section::drop,16,"D2"},{fga::Section::outro,8,"O"}};r.normalise();fga::generate(r,fga::Scope::song,0,0,77);
        auto top=[&](int ci){int t=0;for(const auto& n:r.tracks[fga::leadTrack].clips[(size_t)ci].notes)t=std::max(t,n.pitch);return t;};
        auto pcs=[&](int ti,int ci){std::set<int> s;for(const auto& n:r.tracks[(size_t)ti].clips[(size_t)ci].notes)s.insert(n.pitch%12);return s;};
        check(top(4)>=top(2)+7||top(2)+12>88||top(4)+12>88,"the second drop lifts the lead (when an octave up fits)");
        bool guitarLate=true;for(const auto& n:r.tracks[3].clips[3].notes)guitarLate=guitarLate&&n.start>=32-1./32.;check(guitarLate,"the returning verse brings the guitar in after eight bars");
        check(!r.tracks[0].clips[3].notes.empty()&&r.tracks[0].clips[3].notes!=r.tracks[0].clips[1].notes,"the returning verse's piano is not a copy");
        for(int ti:{0,fga::leadTrack}){const auto a=pcs(ti,2),b=pcs(ti,4);int common=0;for(int x:b)common+=a.count(x);check(common*10>=(int)b.size()*6,"a return keeps the harmony: its pitch classes are mostly the first one's");}
    }
    {   // Transitions into a drop: a genre-voiced percussion riser over the last two bars, on the grid, before the stop.
        for(int genre:{(int)fga::Genre::soulful,fga::afroHouseGenre,fga::deepHouseGenre}){auto t=fga::newProject(genre);t.settings.randomAutomation=false;
            t.sections={{fga::Section::intro,8,"I"},{fga::Section::main,16,"A"},{fga::Section::buildup,8,"U"},{fga::Section::drop,16,"D"},{fga::Section::outro,8,"O"}};t.normalise();fga::generate(t,fga::Scope::song,0,0,31);
            const int ti=genre==fga::afroHouseGenre?13:genre==fga::deepHouseGenre?11:15;const double finish=t.sectionStart(3)-t.sections[2].dropGap;int riser=0;bool grid=true,quiet=true;
            for(size_t ci=0;ci<t.tracks[(size_t)ti].clips.size();++ci){const double at=t.clipStart(ti,(int)ci);for(const auto& n:t.tracks[(size_t)ti].clips[ci].notes){const double x=at+n.start;
                if(x>=finish-8-1e-6&&x<finish){++riser;const auto& tc=t.tracks[(size_t)ti].clips[ci];const double g=std::round(x*4),sw=((long long)g&1)?.25/3.*fga::takeFeel(t.tracks[(size_t)ti].engine.swing,tc.feel[1],t.settings.swing):0.;grid=grid&&std::abs(x-(g/4+sw))<1e-6;}if(x>=finish&&x<t.sectionStart(3)-1./32.)quiet=false;}}
            check(riser>=16&&grid,"a riser builds over the last two bars into the drop, on the song's swung sixteenth grid");check(quiet,"the riser stops where the band stops");}
    }
    {   // Check the actual first buildup, including the stop and downstream phrasing passes.
        using G=fga::Genre;
        for(auto g:{G::afroHouse,G::latinHouse,G::techno,G::electroHouse,G::danceStabs}){
            auto p=fga::newProject((int)g);
            fga::generate(p,fga::Scope::song,0,0,4242);
            size_t i=1;
            while(i<p.sections.size()&&p.sections[i].type!=fga::Section::drop)++i;
            check(i<p.sections.size()&&p.sections[i-1].type==fga::Section::buildup,"test song has a buildup into the first drop");
            if(i==p.sections.size())continue;
            if(g==G::afroHouse||g==G::latinHouse){
                const auto& section=p.sections[i-1];
                const double stop=section.bars*4.-section.dropGap;
                int hits=0,soft=0,strong=0;
                for(const auto& n:p.tracks[13].clips[i-1].notes){
                    if(n.start<stop-4.-1e-6)continue;
                    check(n.start+n.length<=stop+1e-6,"congas leave the stop clear");
                    ++hits;
                    if(n.velocity<60)++soft;
                    if(n.velocity>85)++strong;
                }
                check(hits<16&&soft>=2&&strong>=2,"conga roll has rests, touches and accents");
            }else{
                const auto& notes=p.tracks[fga::leadTrack].clips[i-1].notes;
                if(g==G::techno)check(notes.empty(),"techno leaves the lead silent before the drop");
                else{
                    check(notes.size()==2||(g==G::danceStabs&&notes.size()==1),"short lead pickup");
                    for(const auto& n:notes)check(n.length<.25&&n.pitch==notes.front().pitch,"gated pickup stays on one pitch");
                }
            }
        }
    }
    {   // A recurring snare turnaround in the electronic drop yields to the groove.
        for(auto g:{fga::Genre::techno,fga::Genre::electroHouse,fga::Genre::soulful}){
            auto p=fga::newProject((int)g);
            fga::generate(p,fga::Scope::song,0,0,4242);
            size_t i=0;
            while(i<p.sections.size()&&p.sections[i].type!=fga::Section::drop)++i;
            check(i<p.sections.size(),"drum regression has a drop");
            if(i==p.sections.size())continue;
            if(g==fga::Genre::soulful){
                int accents=0;
                for(const auto& n:p.tracks[6].clips[i].notes)
                    if(n.start<8&&std::lround(n.start*4)%8==4&&n.velocity<127)++accents;
                std::vector<long> snare;
                for(const auto& n:p.tracks[5].clips[i].notes)
                    if(n.start<7.9&&n.velocity>=85)snare.push_back(std::lround(n.start));
                check(snare==std::vector<long>{1,3,5,7},"Soulful leaves room for the kick while keeping the snare backbeat");
                check(accents==4,"Soulful clap keeps all four backbeats with velocity headroom");
            }else{
                // (the figure is the song's own: what holds for every song is that the turn is a figure, and that the same bar later answers with less)
                int first=0,repeat=0;
                for(const auto& n:p.tracks[5].clips[i].notes){
                    const auto step=std::lround(n.start*4);
                    if(step>=16&&step<32)++first;
                    if(step>=48&&step<64)++repeat;
                }
                check(first>=4,"the electronic drop turns its first phrase on a snare figure");
                check(repeat>=1&&repeat<=2&&repeat<first,"a later snare answer leaves the groove its space");
            }
        }
    }
    {   // SUB BASS and COUNTER MELODY: added parts written from the band, following it on every regeneration.
        auto q=fga::newProject(0);q.settings.randomAutomation=false;fga::generate(q,fga::Scope::song,0,0,99);
        const int sub=q.addPartTrack(1),counter=q.addPartTrack(2);check(sub>=0&&counter>=0&&q.tracks[(size_t)sub].part==1&&q.tracks[(size_t)counter].part==2,"sub-bass and counter-melody tracks are added");
        struct Sung {double start,end;int pitch;};
        auto line=[&](int track){std::vector<Sung> v;for(size_t ci=0;ci<q.tracks[(size_t)track].clips.size();++ci){const double at=q.clipStart(track,(int)ci);for(const auto& n:q.tracks[(size_t)track].clips[ci].notes)if(!n.articulationKey&&n.velocity>0)v.push_back({at+n.start,at+n.start+n.length,n.pitch});}std::sort(v.begin(),v.end(),[](const Sung& x,const Sung& y){return x.start<y.start;});return v;};
        auto verify=[&](const char* when){size_t subNotes=0,counterNotes=0;int other=0,rubs=0,together=0,outside=0;bool rangeOk=true,quietOk=true,oneVoice=true;
            const auto bass=line(1),lead=line(fga::leadTrack);
            for(size_t ci=0;ci<q.tracks[(size_t)sub].clips.size();++ci){const double at=q.clipStart(sub,(int)ci);const auto type=q.sections[(size_t)q.sectionAtBeat(at+.01)].type;
                for(const auto& n:q.tracks[(size_t)sub].clips[ci].notes){++subNotes;const Sung* under=nullptr;for(const auto& b:bass)if(b.start<=at+n.start+.06)under=&b;
                    other+=!under||(under->pitch-n.pitch)%12!=0||n.pitch>under->pitch;rangeOk=rangeOk&&n.pitch>=24&&n.pitch<=43;
                    quietOk=quietOk&&type!=fga::Section::intro&&type!=fga::Section::outro&&type!=fga::Section::breakdown;}}
            double last=-1;for(const auto& n:line(counter)){++counterNotes;oneVoice=oneVoice&&n.start>=last-1e-6;last=n.end;const auto h=fga::activeHarmony(q,q.sectionAtBeat(n.start+.01));const auto& steps=sgk::scaleIntervals(h.scale);const auto ch=fga::chordAtBeat(h,n.start+.01);
                const int inKey=((n.pitch-h.key)%12+12)%12,inChord=((n.pitch-ch.rootPc)%12+12)%12;outside+=std::find(steps.begin(),steps.end(),inKey)==steps.end()&&inChord!=0&&inChord!=ch.third&&inChord!=ch.fifth&&inChord!=ch.seventh;
                for(const auto& m:lead)if(m.start<n.end-.05&&m.end>n.start+.05){const int apart=std::abs(m.pitch-n.pitch)%12;rubs+=apart==1||apart==11;together+=std::abs(m.start-n.start)<.06&&m.end-m.start<.5;}}
            check(subNotes>0&&counterNotes>0,when);check(other*50<=(int)subNotes&&rangeOk,"the sub says the bass line's own notes, an octave or two below");check(quietOk,"the sub rests in intros, outros and breaks");
            check(oneVoice&&outside==0,"the counter melody is one voice in the song's key");check(rubs*50<=(int)counterNotes,"the counter melody does not rub a semitone against the lead");check(together*10<=(int)counterNotes,"the counter melody moves where the lead holds or rests");};
        verify("both parts are written");
        {const auto& e=q.tracks[(size_t)sub].engine;check(e.pump>=.5&&e.pumpSource==1,"the sub is sidechained to the kick");
         std::vector<double> kicks;for(size_t ci=0;ci<q.tracks[4].clips.size();++ci){const double at=q.clipStart(4,(int)ci);for(const auto& n:q.tracks[4].clips[ci].notes)kicks.push_back(at+n.start);}
         bool aligned=true;for(size_t ci=0;ci<q.tracks[(size_t)sub].clips.size();++ci){const double at=q.clipStart(sub,(int)ci);for(const auto& n:q.tracks[(size_t)sub].clips[ci].notes){const double x=at+n.start;for(double k:kicks)if(std::abs(k-x)<=1./32.&&std::abs(k-x)>1e-9&&x>at+1e-9)aligned=false;}}
         check(aligned,"a sub attack near a kick starts exactly on it");}
        fga::generate(q,fga::Scope::track,fga::leadTrack,0,1234);verify("a new lead rewrites the counter melody");
        auto again=q;fga::generate(again,fga::Scope::track,counter,0,0);check(again.tracks[(size_t)counter].clips==q.tracks[(size_t)counter].clips,"regenerating the counter melody alone is deterministic");
        for(int track:{sub,counter}){auto fresh=q;fga::generateNewTake(fresh,fga::Scope::track,track,0,4711);check(fresh.tracks[(size_t)track].clips!=q.tracks[(size_t)track].clips,"a new version of an added part is another part");
            for(int ti=0;ti<fga::trackCount;++ti)check(fresh.tracks[(size_t)ti].clips==q.tracks[(size_t)ti].clips,"...and leaves the band as it was");}
        // the parts belong to the song, not to their neighbours: they stay the same when another added track goes, and the sub plays when the bass is muted
        auto fewer=q;fewer.tracks.erase(fewer.tracks.begin()+sub);fewer.normalise();fga::generate(fewer);auto whole=q;fga::generate(whole);
        check(fewer.tracks[(size_t)sub].part==2&&fewer.tracks[(size_t)sub].clips==whole.tracks[(size_t)counter].clips,"deleting the sub does not rewrite the counter melody");
        for(int kind:{1,2}){auto two=fga::newProject(1);two.settings.randomAutomation=false;const int first=two.addPartTrack(kind),second=two.addPartTrack(kind);fga::generate(two,fga::Scope::song,0,0,8263917u);
            check(two.tracks[(size_t)first].clips!=two.tracks[(size_t)second].clips,"two parts of a kind are two ideas");const auto kept=two.tracks[(size_t)second].clips;two.deleteMidiTrack(first);
            fga::generate(two,fga::Scope::track,first,0,0);check(two.tracks[(size_t)first].clips==kept,"deleting the first of two parts of a kind leaves the other as it was");fga::generate(two);check(two.tracks[(size_t)first].clips==kept,"...and so does APPLY on the song");
            const int third=two.addPartTrack(kind);check(third>=0&&two.tracks[(size_t)third].partId!=two.tracks[(size_t)first].partId,"a part added later has its own number");}
        // a new take of one clip of the band: the parts follow it there, and what you wrote by hand elsewhere stays
        for(unsigned seed:{19791u,415627u,8263917u}){auto song=fga::newProject(1);song.settings.randomAutomation=false;const int low1=song.addPartTrack(1),tune=song.addPartTrack(2);fga::generate(song,fga::Scope::song,0,0,seed);std::vector<int> drops;for(int si=0;si<(int)song.sections.size();++si)if(song.sections[(size_t)si].type==fga::Section::drop)drops.push_back(si);
            check(drops.size()>1,"the song has two drops");const auto here=(size_t)drops[0],far=(size_t)drops[1];auto mine=song;for(int ti:{low1,tune}){auto& notes=mine.tracks[(size_t)ti].clips[far].notes;check(!notes.empty(),"the parts play in the second drop");notes.front().pitch+=2;}
            for(int source:{0,1,(int)fga::leadTrack}){auto after=mine;check(fga::regenerateClip(after,source,(int)here,47111u),"a clip of the band is written again");
                for(int ti:{low1,tune})for(size_t ci=0;ci<after.tracks[(size_t)ti].clips.size();++ci)if(ci!=here)check(after.tracks[(size_t)ti].clips[ci].notes==mine.tracks[(size_t)ti].clips[ci].notes,"a new take of one clip leaves the added parts of the other sections as they are");
                if(source==1)check(after.tracks[(size_t)low1].clips[here].notes!=mine.tracks[(size_t)low1].clips[here].notes,"the sub follows the new bass where it changed");}
            auto edited=mine;fga::generateNewTake(edited,fga::Scope::track,1,0,991u);check(edited.tracks[(size_t)low1].clips[far].notes==mine.tracks[(size_t)low1].clips[far].notes&&edited.tracks[(size_t)low1].clips[here].notes!=mine.tracks[(size_t)low1].clips[here].notes,"a new bass line takes along the clips of the sub you have not retouched");}
        // however low the bass goes the sub is never over it
        for(int genre:{1,13,14}){auto deep=fga::newProject(genre);deep.sections={{fga::Section::main,8,"A"}};deep.normalise();fga::generate(deep,fga::Scope::song,0,0,5);auto& bass=deep.tracks[1].clips[0];bass.notes.clear();int k=0;for(int pitch:{19,21,23,24,31,40})bass.notes.push_back({k++*4.,2.,pitch,100,0});bass.locked=true;const int under=deep.addPartTrack(1);
            check(!deep.tracks[(size_t)under].clips[0].notes.empty(),"the sub plays under a very low bass");for(const auto& n:deep.tracks[(size_t)under].clips[0].notes){const int said=bass.notes[(size_t)std::min(5,(int)((n.start+.1)/4.))].pitch;check(n.pitch<=said&&(said-n.pitch)%12==0,"the sub is never over the bass");}}
        auto quiet=q;quiet.tracks[1].mute=true;fga::generate(quiet);size_t low=0;for(const auto& c:quiet.tracks[(size_t)sub].clips)low+=c.notes.size();check(low>0,"the sub plays the line of a bass that is muted");
    }
    // APPLY WRITES THE SONG OF THESE SETTINGS, whatever they were before: the same notes as with nothing remembered, and the first song again when the setting goes back.
    for(int genre:{1,9,13}){auto song=fga::newProject(genre);song.settings.randomAutomation=false;song.addPartTrack(1);song.addPartTrack(2);fga::generateNewTake(song,fga::Scope::song,0,0,6151u+(unsigned)genre);
        const auto same=[](const fga::Project& a,const fga::Project& b){for(size_t ti=0;ti<a.tracks.size();++ti)for(size_t ci=0;ci<a.tracks[ti].clips.size();++ci)if(a.tracks[ti].clips[ci].notes!=b.tracks[ti].clips[ci].notes)return false;return true;};
        const std::pair<const char*,std::function<void(fga::Project&)>> edits[]{{"key",[](fga::Project& p){p.settings.key=(p.settings.key+7)%12;}},{"tempo",[](fga::Project& p){p.settings.bpm+=2;}},{"bass mode",[](fga::Project& p){p.settings.bassMode=(p.settings.bassMode+1)%7;}},
            {"strings",[](fga::Project& p){p.settings.stringsMode=(p.settings.stringsMode+3)%11;}},{"keys muted",[](fga::Project& p){p.tracks[0].mute=true;}},{"lead muted",[](fga::Project& p){p.tracks[(size_t)fga::leadTrack].mute=true;}}};
        for(const auto& [name,edit]:edits){auto edited=song;edit(edited);fga::generate(edited);auto bare=edited;for(auto& t:bare.tracks)for(auto& c:t.clips){c.bandSource=c.bandResult=c.takeSource=0;c.notes.clear();}fga::generate(bare);check(same(edited,bare),name);
            edited.settings=song.settings;for(size_t ti=0;ti<song.tracks.size();++ti)edited.tracks[ti].mute=song.tracks[ti].mute;fga::generate(edited);check(same(edited,song),name);}}
    // the singer leaves and comes back: the same song (what is kept of the melody for the band is this song's, its piano too)
    for(int genre:{0,1,5}){auto song=fga::newProject(genre);song.settings.randomAutomation=false;song.settings.guitarLead=genre==5;song.settings.vocalsPresent=true;fga::generate(song,fga::Scope::song,0,0,2931u);auto back=song;
        for(bool singer:{false,true}){back.settings.vocalsPresent=singer;fga::generate(back);}for(int ti=0;ti<fga::trackCount;++ti)check(back.tracks[(size_t)ti].clips==song.tracks[(size_t)ti].clips,"VOCALS PRESENT off and on gives the song back");}
    // the button on, then off: the song she came into; what you wrote on the bass or closed with a lock stays yours
    for(int genre:{1,7,13}){auto song=fga::newProject(genre);song.settings.randomAutomation=false;song.addPartTrack(1);song.addPartTrack(2);fga::generate(song,fga::Scope::song,0,0,2931u);auto sung=song;fga::setVocals(sung,true,song.settings.vocalPhrase);
        auto applied=sung;fga::generate(applied);for(size_t ti=0;ti<song.tracks.size();++ti)check(applied.tracks[ti].clips==sung.tracks[ti].clips,"VOCALS PRESENT writes what APPLY writes");
        fga::setVocals(sung,false,song.settings.vocalPhrase);for(size_t ti=0;ti<song.tracks.size();++ti)check(sung.tracks[ti].clips==song.tracks[ti].clips,"VOCALS PRESENT on and off gives the song back");
        auto edited=song;edited.tracks[1].clips[1].notes.clear();edited.tracks[0].locked=true;const auto bass=edited.tracks[1].clips,keys=edited.tracks[0].clips;fga::setVocals(edited,true,1);
        check(edited.tracks[1].clips==bass,"VOCALS PRESENT leaves the bass you edited");check(edited.tracks[0].clips==keys,"VOCALS PRESENT leaves a locked track");}
    // DENSITY, SWING and FEEL write what APPLY writes, with a singer too
    for(int genre:{1,8}){auto song=fga::newProject(genre);song.settings.randomAutomation=false;song.settings.vocalsPresent=true;fga::generate(song,fga::Scope::song,0,0,733u);song.settings.density=.8;fga::applyGlobalFeel(song,fga::densityFeel);
        auto again=song;fga::generate(again);for(int ti=0;ti<fga::trackCount;++ti)check(again.tracks[(size_t)ti].clips==song.tracks[(size_t)ti].clips,"APPLY after DENSITY changes nothing under a singer");}
    // Drums too.
    auto d=fga::newProject(1);d.tracks[4].clips[2].notes.clear();check(fga::regenerateClip(d,4,2,55)&&!d.tracks[4].clips[2].notes.empty(),"drum clip regenerates");
    // Locks: nothing changes.
    auto l=fga::newProject(1);l.tracks[0].clips[1].locked=true;const auto locked=l.tracks[0].clips[1];
    check(!fga::regenerateClip(l,0,1,9)&&l.tracks[0].clips[1]==locked,"locked clip refuses regenerate");
    l.tracks[1].locked=true;const auto lockedTrack=l.tracks[1].clips[1];check(!fga::regenerateClip(l,1,1,9)&&l.tracks[1].clips[1]==lockedTrack,"locked track refuses regenerate");
    check(!fga::regenerateClip(l,0,99,9),"missing clip refuses regenerate");
}
inline void verifyUserReportedFixes(){verifyLoopControls();verifyGenerateSong();verifyInstrumentChanges();verifyEditorRegenerate();}
}
