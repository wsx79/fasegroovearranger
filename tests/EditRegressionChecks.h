// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// Defects found by editing songs at random and by reading the code: each check failed before its fix.
void verifyEditRegressions(){
    using namespace fga;
    auto empty=[](std::vector<SongSection> form){auto p=newProject();p.sections=std::move(form);for(auto& t:p.tracks){t.freeTimeline=false;t.clips.clear();}p.normalise();for(auto& t:p.tracks){t.volume={};t.panAutomation={};for(auto& c:t.clips){c.notes.clear();c.expression={};}}return p;};
    // THE CURVES MOVE WITH THE NOTES. A line whose every beat has its own bend: wherever a note is after the edit, it keeps it.
    {
        auto line=[&]{auto p=empty({{Section::main,4,"Main"},{Section::breakdown,4,"Break"}});p.tracks[leadTrack].freeTimeline=false;auto& c=p.tracks[leadTrack].clips[0];
            for(int b=0;b<16;++b)c.notes.push_back({(double)b,.9,48+b,90,0});auto& bend=c.expression[2];bend.enabled=true;for(int b=0;b<16;++b){bend.points.push_back({(double)b,.2+b*.03,0});bend.points.push_back({b+.8,.2+b*.03,0});}
            auto& pedal=c.expression[0];pedal.enabled=true;for(int b=0;b<16;++b){pedal.points.push_back({(double)b,b%3==0?1.:0.,0});pedal.points.push_back({b+.9,b%3==0?1.:0.,0});}return p;};
        auto own=[](const Project& p,int track,int clip){int notes=0;const auto& c=p.tracks[(size_t)track].clips[(size_t)clip];   // a note's pitch says which beat it was, so which bend and pedal it had
            for(const auto& n:c.notes){if(n.length<.5)continue;const int b=n.pitch-48;const double at=n.start+.4;++notes;
                if(std::abs(c.expression[2].valueAt(at)-(.2+b*.03))>1e-6||(c.expression[0].valueAt(at)>=.5)!=(b%3==0))return -1;}return notes;};
        auto whole=line();check(own(whole,leadTrack,0)==16,"every note of the test line has its own bend and pedal");
        auto trimmed=line();trimmed.detachTrack(leadTrack);check(trimmed.trimClipStart(leadTrack,0,5)&&trimmed.clipStart(leadTrack,0)==5&&own(trimmed,leadTrack,0)==11,"trimming a clip's front edge moves bend and pedal with the notes");
        auto shorter=line();check(shorter.resizeClipLoop(leadTrack,0,6)&&own(shorter,leadTrack,0)==6,"a shortened clip keeps the curves it shows");
        check(shorter.resizeClipLoop(leadTrack,0,16)&&own(shorter,leadTrack,0)==16,"extending a shortened clip brings its curves back with its notes");
        auto looped=line();check(looped.resizeClipLoop(leadTrack,0,40)&&own(looped,leadTrack,0)==40,"a loop repeats its curves with its notes");
        auto front=looped;front.detachTrack(leadTrack);check(front.trimClipStart(leadTrack,0,7)&&own(front,leadTrack,0)==33,"trimming the front of a loop keeps every repeat's curves");
        check(front.trimClipStart(leadTrack,0,2)&&own(front,leadTrack,0)==38,"extending the front of a loop writes the repeats before it, curves included");
        auto split=line();const int second=split.splitClip(leadTrack,0,6);check(second>0&&own(split,leadTrack,0)==6&&own(split,leadTrack,second)==10,"a split leaves each half its curves");
        VolumeAutomation curved;curved.enabled=true;curved.points={{0,0,.7},{8,1,-.5},{12,.25,0}};const auto part=curved.between(3,11);bool same=true;for(double b=0;b<=8;b+=.125)same=same&&std::abs(part.valueAt(b)-curved.valueAt(b+3))<1e-9;
        check(same,"a piece of a bent curve is the same curve");
    }
    // THE GENERATED BENDS FOLLOW THEIR NOTES when a note is moved, shortened, transposed or deleted by hand.
    {
        auto song=newProject(1);song.sections={{Section::intro,8,"Intro"},{Section::main,16,"Main"},{Section::drop,16,"Drop"}};song.normalise();const auto before=song;bool found=false;
        for(int seed=1;seed<=12&&!found;++seed){song=before;song.settings.seed=(std::uint32_t)seed*7919;generate(song,Scope::song,0,0,0);
            for(auto& c:song.tracks[leadTrack].clips){auto scoop=[](const Clip& x,double at){for(const auto& q:x.expression[2].points)if(std::abs(q.beat-at)<.05&&std::abs(q.value-.40)<1e-9)return true;return false;};
                int bent=-1;for(size_t i=0;i<c.notes.size();++i)if(c.notes[i].length>=1.5&&c.notes[i].start>1&&scoop(c,c.notes[i].start)&&c.notes[i].start+c.notes[i].length<c.span+64){bent=(int)i;break;}
                if(bent<0||c.expression[2].points.size()<8)continue;found=true;const auto notes=c.notes;const double at=notes[(size_t)bent].start;const auto points=c.expression[2].points;
                auto moved=c;moved.notes[(size_t)bent].start-=.5;bendsFollowNotes(moved,notes);check(scoop(moved,at-.5)&&!scoop(moved,at)&&moved.expression[2].points.size()==points.size(),"a scoop moves with its note");
                auto higher=c;higher.notes[(size_t)bent].pitch+=2;bendsFollowNotes(higher,notes);check(higher.expression[2].points==points,"a transposed note keeps its bend");
                auto softer=c;for(auto& n:softer.notes)n.velocity=std::max(1,n.velocity-9);bendsFollowNotes(softer,notes);check(softer.expression[2].points==points,"a change of velocity leaves the bends as they are");
                auto cut=c;cut.notes[(size_t)bent].length=.5;bendsFollowNotes(cut,notes);double last=0;for(const auto& q:cut.expression[2].points)if(q.beat>=at-1e-9&&q.beat<at+notes[(size_t)bent].length)last=std::max(last,q.beat);
                check(scoop(cut,at)&&last<=at+.5&&std::abs(cut.expression[2].valueAt(at+.5)-.5)<1e-9,"a shortened note ends its bend, back at its pitch");
                auto gone=c;gone.notes.erase(gone.notes.begin()+bent);bendsFollowNotes(gone,notes);check(!scoop(gone,at),"a deleted note takes its bend away");
                auto drawn=c;for(auto& q:drawn.expression[2].points)q.curve=0;const auto mine=drawn.expression[2].points;drawn.notes.erase(drawn.notes.begin()+bent);bendsFollowNotes(drawn,notes);clearGeneratedBends(drawn);check(drawn.expression[2].points==mine,"a bend curve you drew is never touched");
                auto old=song;const auto ci=(size_t)(&c-song.tracks[leadTrack].clips.data());auto& saved=old.tracks[leadTrack].clips[ci].expression[2].points;const auto rests=[](const VolumePoint& q){return q.value==.5;};
                for(size_t i=0;i+1<saved.size();)if(rests(saved[i])&&std::abs(saved[i+1].value-.40)<1e-9&&std::abs(saved[i+1].beat-saved[i].beat-1./64.)<1e-9)saved.erase(saved.begin()+(long)i);else ++i;
                const bool stripped=saved.size()<points.size();old.normalise();check(stripped&&saved==points,"a project saved with curves that slid between two bends is put right when it opens");
                auto other=c;clearGeneratedBends(other);check(other.expression[2].points.empty()&&!other.expression[2].enabled,"new notes do not inherit the bends of the old ones");break;}}
        check(found,"a sung lead with a scooped long note is found");
    }
    // THE PIANO'S PEDAL ties a held chord to the next attack and leaves stabs, written rests and the end of a section dry.
    {
        auto p=empty({{Section::main,4,"Main"},{Section::drop,4,"Drop"}});p.settings.chordSteps=16;p.tracks[0].engine.pedalCC=true;auto& c=p.tracks[0].clips[0];
        auto chord=[&](double at,double length){for(int pitch:{60,64,67})c.notes.push_back({at,length,pitch,90,0});};
        chord(0,1.1);chord(2,.25);chord(2.75,.7);chord(6.5,1.2);chord(8.6,.3);chord(11.4,1.1);chord(13.25,1.);c.notes.push_back({14.75,.2,72,90,0});p.normalise();
        std::vector<std::pair<double,double>> held;double down=-1;for(const auto& e:events(p,0))if(e.controller==64){if(e.velocity>=64){if(down<0)down=e.beat;}else if(down>=0){held.push_back({down,e.beat});down=-1;}}
        const auto pedalled=[&](double from,double to){return std::any_of(held.begin(),held.end(),[&](const auto& x){return x.first>from&&x.first<from+.3&&std::abs(x.second-to)<1e-9;});};
        check(pedalled(0,2),"a held chord is tied to the next attack, where the pedal lifts");
        check(pedalled(6.5,8),"the pedal lifts where the harmony changes");
        check(pedalled(11.4,13.25),"a chord struck ahead of the change rings on into its own harmony");
        check(pedalled(13.25,14.75)&&held.size()==4&&down<0,"stabs, long rests and the end of the section stay dry");
    }
    // THE BASS ON THE KICK: a repeated note moved onto the kick starts there whole, and the note before it ends there.
    {
        auto p=empty({{Section::drop,4,"Drop"}});p.settings.swing=0;p.settings.humanize=0;for(int track:{1,4}){auto& e=p.tracks[(size_t)track].engine;e.humanize=0;e.swing=0;e.realism=false;}
        for(int b=0;b<16;++b){p.tracks[4].clips[0].notes.push_back({(double)b,.25,36,110,0});p.tracks[1].clips[0].notes.push_back({b+(b?.02:0.),b<15?1.:.9,36,96,0});}
        p.normalise();std::map<int,int> sounding;int struck=0;double shortest=9;double on=0;
        for(const auto& e:events(p,1)){if(e.controller>=0)continue;if(e.velocity>0){if(++sounding[e.pitch]>1)shortest=0;on=e.beat;++struck;}else{--sounding[e.pitch];shortest=std::min(shortest,e.beat-on);}}
        check(struck==16&&shortest>.7,"a repeated bass note on the kick is never cut by the release of the one before");
    }
    // A RELEASE AND THE NEXT ATTACK OF THE SAME KEY at the same instant: the release comes first, whatever the last decimal says.
    {
        auto p=empty({{Section::main,4,"Main"}});auto& c=p.tracks[0].clips[0];   // first+(second-first) is one step past `second` for these two starts
        const double first=0.057300219652667447,second=0.24769871493837595;c.notes={{first,1,60,90,0},{second,1,60,90,0}};
        p.normalise();int down=0;bool clean=true;for(const auto& e:events(p,0)){if(e.controller>=0||e.pitch!=60)continue;down+=e.velocity>0?1:-1;clean=clean&&down>=0&&down<=1;}
        check(clean&&down==0,"notes that touch are released before they are struck again");
    }
    // MOVING A SECTION under a free clip that lies across the place it goes to: the clip is cut there, nothing is covered.
    {
        bool apart=true,whole=true;
        for(int from=0;from<4;++from)for(int to=0;to<4;++to){if(from==to)continue;
            auto p=empty({{Section::intro,4,"A"},{Section::main,4,"B"},{Section::drop,4,"C"},{Section::outro,4,"D"}});p.detachTrack(3);auto& t=p.tracks[3];t.clips.clear();
            Clip across;across.position=8;across.span=48;for(int b=0;b<48;++b)across.notes.push_back({(double)b,.5,40+b%12,90,0});t.clips={across};p.normalise();
            p.moveGuide(from,to);size_t after=0;double end=0;for(const auto& c:p.tracks[3].clips){apart=apart&&c.position>=end-1e-9;end=c.position+c.span;after+=c.notes.size();}whole=whole&&after==48;}
        check(apart&&whole,"a moved section never covers a free clip that crosses it");
    }
    // THE SHORTEST NOTE is one tick: a cut or a copy of its clip keeps it, wherever it starts.
    {
        auto p=empty({{Section::main,4,"A"},{Section::drop,4,"B"}});p.detachTrack(0);Clip part;part.span=16;for(int b=0;b<15;++b)part.notes.push_back({b+.25,1./960.,40+b,90,0});
        p.tracks[0].clips={part};p.normalise();const bool copied=p.duplicateSection(0);size_t notes=0;for(const auto& c:p.tracks[0].clips)notes+=c.notes.size();
        check(copied&&notes==30,"a copied section keeps the notes of one tick");
    }
    // NAMES ARE CUT BETWEEN LETTERS: an accent is two bytes, and half of one made the project impossible to save.
    {
        auto p=empty({{Section::main,4,"Main"}});std::string name;for(int i=0;i<100;++i)name+="\xc3\xa8";p.tracks[0].clips[0].name="x"+name;p.normalise();const auto& cut=p.tracks[0].clips[0].name;
        int half=0;for(size_t i=0;i<cut.size();){const unsigned char ch=(unsigned char)cut[i];const size_t length=ch<0x80?1:ch<0xe0?2:ch<0xf0?3:4;if(ch>=0x80&&ch<0xc0)++half;if(i+length>cut.size())++half;i+=length;}
        check(cut.size()<=128&&cut.size()>=120&&half==0,"a long accented clip name is cut between two letters");
    }
}
