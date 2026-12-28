// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// THE ADDED PARTS: a sub bass and a counter melody, written from the finished band. A section of Project.cpp, which includes it once
// after the passes it reads (what sounds, the moments of the last drop, the singer's bars); not a header for anybody else.
//
// Both follow the band on every generation, and a part written again alone is the song's: they read only the notes, the form, the
// harmony and their own take. A new take of the track gives all its clips one new idea; a new take of a clip gives it to that clip.

// The take an added part plays from: the clip's own when it was asked for, or the song's. A part is known by its kind and its number among its own
// kind: adding or deleting another track does not change it.
static std::uint32_t partSalt(const Project& p,int ti){const auto& t=p.tracks[(size_t)ti];return (std::uint32_t)(t.part*64+std::max(0,t.partId))*131U;}
static std::uint32_t partIdea(const Project& p,int ti,const Clip& c){return c.motifSeed?c.motifSeed:mix(p.settings.seed+partSalt(p,ti)+0x5c0ffee1U);}
static void newPartTakes(Project& p,Scope scope,int track,std::uint32_t seed){
    if(!seed||(scope!=Scope::song&&scope!=Scope::track))return;
    for(int ti=trackCount;ti<(int)p.tracks.size();++ti){auto& t=p.tracks[(size_t)ti];if(t.part<=0||t.locked||(scope==Scope::track&&ti!=track))continue;
        for(auto& c:t.clips)if(!c.locked)c.motifSeed=scope==Scope::song?0:mix(seed+partSalt(p,ti))|1U;}
}

// ---- SUB BASS: the bass player's own line, an octave or two below, without its ornaments.
// It says the note the bass says (the fundamental of a third or a fifth in the bass is that third or fifth: a held root under it
// is two low notes that beat against each other), each note always in the same low octave. The short notes between the beats
// belong to the bass alone. Three hands, by style and take: held (each note rings to the next), tight (as short as the
// bass, a repeated note struck again) and steady (tight, and only where the note changes or the beat falls).
// Some takes also say the last sixteenth before a beat, the one that pushes the bass into it.
// Where the bass lives in the sub's own octave (Techno, Electro) a copy of it would only be louder: there the sub is the floor under the line, held or steady.
enum class SubHand {held,tight,steady};
struct SubTake {SubHand hand=SubHand::held;bool pushes=false;};
static SubTake subTake(int genre,std::uint32_t idea,bool floor){
    using H=SubHand;const auto g=(Genre)normaliseGenre(genre);const bool slow=g==Genre::deepHouse||g==Genre::chill||g==Genre::neoSoul||g==Genre::gospel||g==Genre::soulful;
    const bool machine=g==Genre::techno||g==Genre::electroHouse||g==Genre::ukGarage||isAfroLatinGenre(genre);const auto roll=mix(idea^0x243f6a88U)%8U;
    const H hand=floor?(roll<5?H::held:H::steady):slow?(roll<5?H::held:roll<7?H::steady:H::tight):machine?(roll<4?H::tight:roll<6?H::steady:H::held):roll<3?H::steady:roll<6?H::tight:H::held;
    return {hand,hand!=H::held&&mix(idea^0xa4093822U)%2U==0};
}
// Where the sub lives: the octave from its lowest note (D1 to G1), the one that this song's bass line crosses least, so that a step stays a step, and
// where fewest notes are the bass's own pitch. And whether most of them are all the same: the bass is the low end already.
struct SubRegister {int low=29;bool floor=false;int at(int pitch)const{int q=low+pitchClass(pitch-low);while(q>pitch)q-=12;return q;}};   // (never over the bass, however low it goes)
static SubRegister subRegister(const std::vector<SoundingNote>& bass){
    SubRegister best;long least=-1;for(int low:{29,30,28,31,27,26}){SubRegister r;r.low=low;long way=0,same=0;int was=-1;
        for(const auto& b:bass){const int q=r.at(b.pitch);same+=q==b.pitch;if(was>=0)way+=std::max(0,std::abs(q-was)-std::abs(((b.pitch-was)%12+18)%12-6));was=q;}
        r.floor=same*5>=(long)bass.size()*3&&!bass.empty();if(least<0||way+2*same<least){least=way+2*same;best=r;}}return best;
}
static void writeSub(const Project& p,int si,double at,double until,const SubTake& take,const SubRegister& home,const std::vector<SoundingNote>& bass,const std::vector<SoundingNote>& kick,std::vector<Note>& out){
    // phase with the kick: an attack within a 32nd of a kick starts exactly on it, so the two fundamentals begin together
    const auto onKick=[&](double beat){auto it=std::lower_bound(kick.begin(),kick.end(),beat-1./32.,[](const SoundingNote& s,double b){return s.from<b;});return it!=kick.end()&&std::abs(it->from-beat)<=1./32.?it->from:beat;};
    const auto h=activeHarmony(p,si);std::vector<SoundingNote> line;   // one voice: of two notes together the lower
    for(const auto& b:bass)if(b.from>=at-1e-9&&b.from<until-1./16.){if(!line.empty()&&b.from-line.back().from<.1)continue;line.push_back(b);}
    double lastAttack=-9;int under=128;   // (under: the lowest note the bass has said since the sub's last one, and the sub has not)
    const auto close=[&](double end){if(!out.empty()&&at+out.back().start+out.back().length>end)out.back().length=end-at-out.back().start;};
    for(size_t i=0;i<line.size();++i){const auto& b=line[i];const double next=i+1<line.size()?line[i+1].from:until,room=next-b.from;
        const int pc=b.pitch%12;const auto chord=chordAtBeat(h,b.from+.02);const bool chordal=pc==chord.rootPc%12||pc==(chord.rootPc+chord.fifth)%12;const bool beat=gridStep(b.from)%4==0;
        const bool ringing=!out.empty()&&out.back().pitch%12==pc&&out.back().pitch<=b.pitch&&out.back().pitch<=under;   // (it does not ring on over a bass that went below it)
        const bool push=take.pushes&&room>.2&&i+1<line.size()&&gridStep(next)%4==0;
        if(!out.empty()&&room<.3&&!beat&&!push){   // a passing sixteenth: the low end rests for it, or rings on under its own octave
            if(!ringing){close(b.from-1./32.);under=std::min(under,b.pitch);}continue;}
        if(!out.empty()&&room<.55&&!beat&&!chordal&&!push){close(b.from-1./32.);under=std::min(under,b.pitch);continue;}
        const double from=std::max(at,onKick(b.from));double end=std::min({b.to,next,until});
        if(ringing){const double silence=from-(at+out.back().start+out.back().length);
            if(take.hand==SubHand::held&&silence<.6){out.back().length=std::max(out.back().length,end-at-out.back().start);continue;}
            if((take.hand==SubHand::steady&&!beat&&silence<.3)||from-lastAttack<.45){out.back().length=std::max(out.back().length,end-at-out.back().start);continue;}}
        const int pitch=home.at(b.pitch);
        close(from-1./32.);
        if(take.hand==SubHand::held)end=std::min({std::max(end,b.from+std::min(room,1.)),next,until});
        out.push_back({from-at,std::max(.18,end-from-1./32.),pitch,beat?102:96,0});lastAttack=from;under=128;}
    for(size_t i=0;i+1<out.size();++i)out[i].length=std::min(out[i].length,out[i+1].start-out[i].start);
}

// ---- COUNTER MELODY: a second tune, under or over the first.
// It moves while the melody holds or rests and holds while the melody moves, by step, in thirds and sixths with it and where possible
// against its direction, and its outline is that of her phrase; it has a figure of two bars that comes back, answered at the end of each eight. The figure is chosen for the
// song: of a style's figures, the one that best fits the holes of this melody. Long lines where the lead sings, clipped answers
// where it is chopped, a loop in the machines, the clave in Afro and Latin.
static const std::vector<const char*>& counterFigures(int genre){   // two bars of 16ths: x strikes, - holds
    static const std::vector<const char*> line{
        "....x-------x-x-x-----------....","......x-x-x-------------x---x---","x-----------x---x-------x-x-....","........x---x---x-----------x---",
        "..x-----x-------..x-----x-------","x-------------x-x-------------..","......x---x-x-------....x-x-x---","............x-x-x---x-------...."},
    strings{
        "x-----------x-x-x-----------....","........x-x-x-x-x-----------....","x---x---x-------x-----------....","......x-x-------......x-x-------",
        "....x-x-x---x-------........x-x-","x-------..x-x-x-x-------........","x-----x---------x-----x---x-----"},
    clipped{
        "......x..x..x---......x..x--....","..x..x..x---......x..x--........","...x..x-....x.x-....x-......x.x-","......x.x..x..x-......x-........",
        "x-..x..x..x-......x...x-........","..........x..x..x-....x..x--....","....x..x..x---..x-......x..x...."},
    loop{
        "..x...x...x..x....x...x...x.....","...x..x....x..x....x..x....x....","x..x..x.........x..x..x.........","......x...x.......x...x...x.....",
        "....x..x....x.......x..x....x...","x.....x...x.....x.....x...x..x.."},
    clave{   // the side of three first
        "......x-....x-......x---x-......","x-....x-....x---........x---....","..x-..x-..x-....x---......x-....","......x..x..x---....x-..x---....","x..x..x---......x---x-......x..."};
    switch((Genre)normaliseGenre(genre)){
        case Genre::soulful:case Genre::deepHouse:case Genre::neoSoul:case Genre::chill:return line;
        case Genre::gospel:case Genre::pianoHouse:case Genre::discoHouse:case Genre::ninetiesHouse:return strings;
        case Genre::techno:case Genre::electroHouse:return loop;
        case Genre::afroHouse:case Genre::latinHouse:return clave;
        default:return clipped;}
}
struct CounterStroke {long k;long length;};   // 16ths, inside the two bars
static std::vector<CounterStroke> counterStrokes(const char* figure,bool turned){   // turned: the clave's side of two first
    std::vector<CounterStroke> v;for(long k=0;k<32;++k){const char c=figure[turned?(k+16)%32:k];if(c=='x')v.push_back({k,1});else if(c=='-'&&!v.empty()&&v.back().k+v.back().length==k)++v.back().length;}return v;
}
struct CounterIdea {const char* figure=nullptr;const char* answer=nullptr;bool turned=false,above=false;std::uint32_t shape=0,call=0,close=0;};   // (call, close: which way the line goes at each note, in the figure and where an eight closes)
static CounterIdea counterIdea(const Project& p,const std::vector<SoundingNote>& lead,std::uint32_t seed){
    const auto& figures=counterFigures(p.settings.genre);CounterIdea idea;idea.shape=mix(seed^0x85a308d3U);const auto g=(Genre)normaliseGenre(p.settings.genre);
    const auto roll=mix(seed^0x13198a2eU);idea.above=g==Genre::discoHouse||g==Genre::gospel||g==Genre::pianoHouse?roll%3U!=0:roll%3U==0;
    if(isAfroLatinGenre(p.settings.genre)){const auto clave=songClaveOf(p);idea.turned=clave[4]&&clave[8];}
    // the melody's attacks and the time it sounds, over the two bars, in every verse and drop
    std::array<int,32> strikes{},sounds{};int cycles=0;
    const auto sings=[&](int si){const auto type=p.sections[(size_t)si].type;return type==Section::main||type==Section::drop;};
    for(int si=0;si<(int)p.sections.size();++si)if(sings(si)&&!lead.empty())cycles+=p.sections[(size_t)si].bars/2;
    for(const auto& n:lead){const int si=p.sectionAtBeat(n.from+.05);if(!sings(si))continue;const double at=p.sectionStart(si);
        const long k=std::max(0L,gridStep(n.from-at)),end=std::max(k+1,std::lround((n.to-at)*4));++strikes[(size_t)(k%32)];for(long q=k;q<end&&q<k+32;++q)++sounds[(size_t)(q%32)];}
    // its outline is the melody's: the ups and downs of the phrase that opens the first drop, upside down while it goes along with her and as she sings them where it closes
    idea.call=idea.shape;idea.close=mix(idea.shape);
    for(auto type:{Section::drop,Section::main}){int si=0;while(si<(int)p.sections.size()&&p.sections[(size_t)si].type!=type)++si;if(si==(int)p.sections.size())continue;
        const double at=p.sectionStart(si);std::uint32_t ups=0;int moves=0,was=-1;for(const auto& n:lead)if(n.from>=at-.05&&n.from<at+16.&&moves<8){if(was>=0&&n.pitch!=was){if(n.pitch>was)ups|=1U<<moves;++moves;}was=n.pitch;}
        if(moves<3)continue;std::uint32_t line=0;for(int i=0;i<15;++i)if((ups>>(i%moves))&1U)line|=2U<<i;idea.close=line;idea.call=~line;break;}   // (the first note of the line comes from nowhere)
    std::vector<double> cost;
    for(size_t i=0;i<figures.size();++i){double c=2.*((mix(seed+(std::uint32_t)i*0x9e3779b9U)&0xff)/255.);const auto line=counterStrokes(figures[i],idea.turned);
        if(cycles)for(const auto& s:line){const double struck=(double)strikes[(size_t)s.k]/cycles,heard=(double)sounds[(size_t)s.k]/cycles;c+=(3.*struck-.6*std::max(0.,heard-struck)-.5*std::max(0.,1.-heard))*4./(double)line.size();}cost.push_back(c);}
    const auto best=(size_t)(std::min_element(cost.begin(),cost.end())-cost.begin());idea.figure=figures[best];cost[best]=1e9;idea.answer=figures[(size_t)(std::min_element(cost.begin(),cost.end())-cost.begin())];return idea;
}
// The pitches of one figure: every note is weighed with the melody, the hands and the note before it, and the whole phrase is chosen at
// once, so a leap is taken only where it opens onto something.
struct CounterEar {const Settings& harmony;const std::vector<SoundingNote>& lead;const SoundingParts& band;double home;std::uint32_t shape;};
static bool chordTone(const sgk::Chord& ch,int pitch){return inChord(ch,pitchClass(pitch-ch.rootPc));}
// a semitone that is heard even in passing: rubsAgainst refuses the held ones, and of the quick ones the line prefers another note where there is one
static bool brushesAgainst(const SoundingParts& parts,int pitch,double from,double to){
    bool brushes=false;for(const auto& part:parts)eachSounding(part,from,to,[&](const SoundingNote& o){const int apart=std::abs(o.pitch-pitch);brushes=brushes||((apart==1||apart==13)&&std::min(o.to,to)-std::max(o.from,from)>.1);});return brushes;
}
static const SoundingNote* melodyAt(const std::vector<SoundingNote>& lead,double beat){const SoundingNote* now=nullptr;eachSounding(lead,beat,beat+.05,[&](const SoundingNote& n){now=&n;});return now;}
static std::vector<int> counterPitches(const std::vector<Note>& line,const CounterEar& ear){   // (line: absolute starts; -1 where nothing fits)
    constexpr int reach=8,width=reach*2+1;constexpr double never=1e6;const int low=(int)std::lround(ear.home)-reach;const auto& iv=sgk::scaleIntervals(ear.harmony.scale);
    std::vector<std::array<double,width>> cost(line.size());std::vector<std::array<int,width>> from(line.size());std::vector<std::array<char,width>> refused(line.size());   // (it grinds, or it is no chord note where one is asked for)
    for(size_t i=0;i<line.size();++i){const auto& n=line[i];const double end=n.start+n.length;const auto ch=chordAtBeat(ear.harmony,n.start+.02),then=chordAtBeat(ear.harmony,end-.05);const bool weighs=n.length>=.7||gridStep(n.start)%4==0;const auto* sung=melodyAt(ear.lead,n.start+.02);
        const auto* before=i?melodyAt(ear.lead,line[i-1].start+.02):nullptr;const int way=(ear.shape>>(i%16))&1U?1:-1;
        for(int j=0;j<width;++j){const int q=low+j;double c=.12*std::abs(q-ear.home);const int pc=pitchClass(q-ear.harmony.key);const bool tone=chordTone(ch,q);
            const bool no=(!tone&&weighs)||rubsAgainst(ear.band,q,n.start,end);refused[i][(size_t)j]=no;if(no||(!tone&&std::find(iv.begin(),iv.end(),pc)==iv.end()))c+=never;
            if(!no&&brushesAgainst(ear.band,q,n.start,end))c+=4.;
            if(!tone)c+=1.2;else if(pitchClass(q-ch.rootPc)==0)c+=i+1==line.size()?0.:.7;
            if(n.length>=.7&&!chordTone(then,q))c+=2.;
            if(sung){const int apart=std::abs(q-sung->pitch)%12;c+=apart==0?2.5:apart==2||apart==10?1.5:apart==5||apart==6||apart==7?.6:0.;if(std::abs(q-sung->pitch)<3)c+=1.;}
            if(i==0){cost[i][(size_t)j]=c;from[i][(size_t)j]=-1;continue;}
            double best=1e18;int prev=0;for(int k=0;k<width;++k){const int d=j-k,a=std::abs(d);double step=cost[i-1][(size_t)k]+(a==0?1.8:a<=2?0.:a<=4?.8:a==5?1.6:a==7?2.6:3.5+.4*a);
                if(a&&(d>0?1:-1)!=way)step+=1.3;if(a&&sung&&before&&sung!=before&&(sung->pitch-before->pitch)*d>0)step+=.6;if(step<best){best=step;prev=k;}}
            cost[i][(size_t)j]=best+c;from[i][(size_t)j]=prev;}}
    std::vector<int> out(line.size(),-1);if(line.empty())return out;int j=(int)(std::min_element(cost.back().begin(),cost.back().end())-cost.back().begin());
    for(size_t i=line.size();i-->0;j=from[i][(size_t)j])out[i]=refused[i][(size_t)j]?-1:low+j;
    return out;
}
// Where it plays: from the middle of the first verse and of the first drop (it arrives), then whole; the first half of a build-up; the
// breaks; not the intro or the outro. DENSITY says how many of the phrases of an eight are spoken: the first, the third, the fourth, the second.
static bool counterSpeaks(const Project& p,int si,int window,double density){
    const auto type=p.sections[(size_t)si].type;const int windows=std::max(1,p.sections[(size_t)si].bars/2);if(type==Section::intro||type==Section::outro)return false;
    if(type==Section::buildup&&window*2>=windows)return false;
    if(type==Section::main||type==Section::drop){int before=0,all=0;for(size_t k=0;k<p.sections.size();++k)if(p.sections[k].type==type){++all;before+=(int)k<si;}if(!before&&all>1&&window*2<windows)return false;}
    static constexpr double asks[4]{0.,.7,.15,.35};return density+1e-9>=asks[window%4];
}
static void writeCounter(const Project& p,int si,double at,double until,double density,double swing,const CounterIdea& idea,const SoundingParts& band,std::vector<Note>& out){
    const auto h=activeHarmony(p,si);const auto& lead=band.front();const double from=p.sectionStart(si);
    double home=0;int sung=0;for(const auto& n:lead)if(n.from>=at&&n.from<until){home+=n.pitch;++sung;}home=(sung?home/sung:72.)+(idea.above?6.:-7.);home=std::clamp(home,63.,76.);
    const auto moment=playedMoment(p);const auto silent=[&](double beat){const long k=gridStep(beat-from);if(moment.kind!=Moment::none&&moment.section==si&&k>=moment.from&&k<moment.to)return true;return p.settings.vocalsPresent&&sungBar(p,(int)std::floor((beat-from)/4.+1e-6),(int)std::floor(beat/4.+1e-6));};
    const auto strikes=[&](double beat){bool on=false;eachSounding(lead,beat-.1,beat+.1,[&](const SoundingNote& n){on=on||std::abs(n.from-beat)<.13;});return on;};
    const auto hurries=[&](double beat){bool on=false;eachSounding(lead,beat-.1,beat+.1,[&](const SoundingNote& n){on=on||(std::abs(n.from-beat)<.13&&n.to-n.from<.5);});return on;};const bool clave=isAfroLatinGenre(p.settings.genre);
    for(int window=(int)std::floor((at-from)/8.+1e-6);from+window*8.<until-1.;++window){const double a=from+window*8.;if(!counterSpeaks(p,si,window,density))continue;
        std::vector<Note> say;const bool closes=window%4==3;
        for(auto s:counterStrokes(closes?idea.answer:idea.figure,idea.turned)){Note n;
            // (a long one does not come in on a quick note of the melody: it enters an 8th or a 16th to the side, where she holds or rests. The clave stays the clave)
            if(s.length>=4&&!clave&&hurries(a+s.k*.25))for(long d:{2L,-2L,1L,-1L}){const double to=a+(s.k+d)*.25;if(s.k+d<0||to<at||strikes(to)||(d<0&&!say.empty()&&to<say.back().start+say.back().length))continue;s.k+=d;s.length-=d;break;}
            n.start=a+s.k*.25+(s.k%2?swing:0.);double end=std::min(a+(s.k+s.length)*.25,until);
            if(n.start<at-1e-9||n.start>=until-.2||silent(n.start)||(s.length<4&&strikes(n.start)))continue;   // (a short stroke leaves the melody its own)
            for(double b=std::floor(n.start/4.+1e-6)*4.+4.;b<end-1e-6;b+=4.)if(silent(b+.01)){end=b;break;}
            n.length=std::max(.12,end-n.start-(s.length<2?.02:.05));say.push_back(n);}
        if(say.size()<2)continue;const auto pitches=counterPitches(say,{h,lead,band,home,closes?idea.close:idea.call});
        if(std::count_if(pitches.begin(),pitches.end(),[](int q){return q>=0;})<2)continue;int top=0;for(int q:pitches)top=std::max(top,q);bool first=true;
        for(size_t i=0;i<say.size();++i){if(pitches[i]<0)continue;auto n=say[i];n.pitch=pitches[i];n.velocity=std::clamp(80+(first?8:0)+(n.pitch==top?6:0)-(i+1==say.size()?5:0)-(gridStep(n.start)%2?5:0)+(int)(mix(idea.shape+(std::uint32_t)i*7919U)%5U)-2,40,110);n.start-=at;out.push_back(n);first=false;}}
}

// The parts of the band the added ones are written from, as they sounded at one moment: compared before and after a generation, they say which bars have changed.
struct PartSources {
    std::map<int,std::vector<SoundingNote>> notes;   // by track: only those that somebody here listens to
    PartSources()=default;
    explicit PartSources(const Project& p){bool sub=false,counter=false;for(const auto& t:p.tracks){sub=sub||(t.part==1&&!t.locked);counter=counter||(t.part==2&&!t.locked);}listen(p,sub,counter);}
    PartSources(const Project& p,bool sub,bool counter){listen(p,sub,counter);}
    const std::vector<SoundingNote>& of(int ti)const{static const std::vector<SoundingNote> none;const auto it=notes.find(ti);return it==notes.end()?none:it->second;}
private:
    void listen(const Project& p,bool sub,bool counter){
        if(sub){notes[1]=soundingNotes(p,1,true);notes[4]=soundingNotes(p,4);}   // (the sub says a muted bass too: that is how one hears it alone)
        if(counter)for(int ti:{leadTrack,0,2,3})notes[ti]=soundingNotes(p,ti);}
};
static bool heardAlike(const std::vector<SoundingNote>& a,const std::vector<SoundingNote>& b,double from,double to){   // the same notes between two beats
    const auto first=[&](const std::vector<SoundingNote>& v){return std::lower_bound(v.begin(),v.end(),from,[](const SoundingNote& n,double beat){return n.from<beat;});};
    auto x=first(a),y=first(b);for(;;++x,++y){const bool more=x!=a.end()&&x->from<to,other=y!=b.end()&&y->from<to;if(!more||!other)return more==other;if(x->from!=y->from||x->to!=y->to||x->pitch!=y->pitch)return false;}
}
// What was asked for is written. After a new take of the band (before: how it sounded until then) the parts follow it where it changed, and only
// where they are still what was written here: a clip you retouched is yours until you ask for it.
static void generateParts(Project& p,Scope scope,int track,int section,int lastClip,const PartSources* before){
    struct Target {int ti,ci;double at,length;};std::vector<Target> targets;bool sub=false,counter=false;std::optional<PartSources> after;
    if(before&&!before->notes.empty())after.emplace(p);
    for(int ti=trackCount;ti<(int)p.tracks.size();++ti){const auto& t=p.tracks[(size_t)ti];if(t.part<=0||t.locked)continue;
        for(int ci=0;ci<(int)t.clips.size();++ci){const auto& c=t.clips[(size_t)ci];if(!writable(c))continue;const double at=p.clipStart(ti,ci),length=p.clipLength(ti,ci);   // (a looped or audio clip keeps what it has)
            const auto changed=[&]{for(int source:t.part==1?std::vector<int>{1,4}:std::vector<int>{leadTrack,0,2,3})if(!heardAlike(before->of(source),after->of(source),at,at+length))return true;return false;};
            if(!editableTake(p,scope,track,section,ti,ci,lastClip)&&!(after&&c.bandResult&&c.bandResult==engineOutput(c.notes)&&changed()))continue;
            targets.push_back({ti,ci,at,length});(t.part==1?sub:counter)=true;}}
    if(targets.empty())return;
    const PartSources now=after?std::move(*after):PartSources(p,sub,counter);
    // a take of one clip or section leaves the line of the others as it is: its idea and its octave are still those of the song it came into
    const PartSources& song=before&&!before->notes.empty()&&(scope==Scope::clip||scope==Scope::section)?*before:now;
    const auto home=subRegister(song.of(1));const SoundingParts band{now.of(leadTrack),now.of(0),now.of(2),now.of(3)};std::map<std::uint32_t,CounterIdea> ideas;   // (clips that share a take share its idea)
    for(const auto& [ti,ci,at,length]:targets){auto& t=p.tracks[(size_t)ti];auto& c=t.clips[(size_t)ci];const int si=std::clamp(p.sectionAtBeat(at+.01),0,(int)p.sections.size()-1);const auto type=p.sections[(size_t)si].type;
        const auto idea=partIdea(p,ti,c);double until=partUntil(p,si,at+length);c.notes.clear();
        if(t.part==1){   // silent in intros, outros and breaks, and in the second half of a build-up: the drop brings it back
            const bool rests=type==Section::intro||type==Section::outro||type==Section::breakdown;
            if(type==Section::buildup&&si+1<(int)p.sections.size()&&p.sections[(size_t)si+1].type==Section::drop)until=std::min(until,p.sectionStart(si)+p.sections[(size_t)si].bars/2*4.);
            if(!rests&&until>at)writeSub(p,si,at,until,subTake(p.settings.genre,idea,home.floor),home,now.of(1),now.of(4),c.notes);
        }else{
            if(!ideas.count(idea))ideas[idea]=counterIdea(p,song.of(leadTrack),idea);
            writeCounter(p,si,at,until,std::clamp(takeFeel(t.engine.density,c.feel[0],p.settings.density),0.,1.),lateBy(p,t,c),ideas[idea],band,c.notes);}
        tidyNotes(c,length);c.bandResult=engineOutput(c.notes);}
}
