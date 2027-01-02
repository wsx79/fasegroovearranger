// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
// WHAT KIND OF RECORD IS IT. A section of Project.cpp, which includes it once; not a header for anybody else.
//
// Before anybody plays, a producer decides who the record belongs to: in one the piano carries it, in another it lays a chord and leaves, in a third it is silent until the break.
// The passes that write the parts make every note right; they do not decide that, and left alone every part talks all the time, in the middle of its range, off the beat.
// So each song draws one production among those its style knows, and the production gives every player a job in every section. A job is a way of playing (how much silence, how long
// the notes, on the beat or off it, which register, chords or single notes), written here from figures a player would recognise, on the song's chords.
// 'W' leaves the part as the band wrote it. The job stays with the clip (Clip::job): an APPLY keeps it, a new take of a part draws another one.
//
// Keys:   W as written, F a riff that stands on the beat, P pulsing chords, O the off-beats, H slow chords that move, A one chord and its silence, S a stab, R answers only,
//         B broken chords, fast or slow, L a line of single notes, M chords rolled from the bottom (the breaks), U the climb of a build-up, - silent.
// Guitar: W, C short chops, L a muted line, B open arpeggios, A a chord left ringing, R licks in the melody's rests, -.
// Bass:   W, R the root held, Q on the beat, O between the kicks, D few notes and a hole, 8 octaves, K walking, N running sixteenths.
// Pad:    W, A the whole chord held, T one high line, E repeated bows, -.
// Lead:   W, C the call alone (the answer is somebody else's), T from the second half of the section on, G long notes, -; w, c, t, g the same an octave down.
struct Production {const char *keys[6],*guitar[6],*bass[6],*pad[6],*lead[6];};   // first verse, the other verses, first drop, the other drops, the last one, the breaks
static const std::array<Production,14>& productions(){
    static const std::array<Production,14> rows{{
        // 0 the piano's record: the verse waits for it
        {{"-A","SA","FP","FW","FP","MF"},{"-L","CL","L-","CB","WC","-"},{"RQ","W","OQ","OQ","W8","W"},{"-","AT","A","A","AW","WA"},{"-G","C-","CT","C","W","W"}},
        // 1 the melody's: the band lays the floor
        {{"A-","HP","PH","PB","PF","HA"},{"-","LB","CL","CW","CW","-"},{"W","WR","WQ","WQ","W","W"},{"A-","A","AT","AT","AE","WA"},{"C","W","W","W","W","W"}},
        // 2 the bass's: a stab and a lot of air
        {{"-","SR","S","SB","SF","AH"},{"-","L","LC","LC","LC","-"},{"WN","WN","WN","WN","WN","W"},{"-","-A","A","A","AE","AW"},{"-","C-","C","T","W","W"}},
        // 3 a conversation: the piano speaks where the singer breathes
        {{"A","RH","R","RF","RP","HM"},{"-C","C","C","LC","CW","-"},{"RQ","KW","WK","WK","W","W"},{"A","A","A","AT","A","AW"},{"C","C","W","C","W","W"}},
        // 4 running keys over long notes
        {{"-A","SL","B","B","BF","BM"},{"-","-L","A","C","C","-"},{"RQ","RQ","WQ","WQ","W","W"},{"-","A","A-","AT","AE","WA"},{"-","G-","GC","C","W","W"}},
        // 5 a figure that never stops, and things that come and go over it
        {{"L","LB","L","LS","LB","AL"},{"-A","A","C-","CB","BW","-"},{"D","DW","WQ","WQ","W","W"},{"-","A","A","A","AT","AW"},{"-","-","C","T","W","W"}},
        // 6 the guitar's
        {{"-","AO","-O","PO","OP","MR"},{"WL","W","W","W","W","W"},{"W","W8","8W","8W","W8","W"},{"-","-A","A","A","AT","AW"},{"-","C-","C","W","W","W"}},
        // 7 bare: drums and bass until the drop opens
        {{"-","-S","P","PF","PF","HP"},{"-","L","C","C","CW","-"},{"WQ","WQ","QO","QO","W8","W"},{"-","-","A","A","AT","AW"},{"-","G-","CT","W","W","W"}},
        // 8 off-beat keys
        {{"-","RH","O","OP","OF","AO"},{"L","L","-L","L","LC","-"},{"Q8","Q8","8W","8W","8W","W"},{"-","A","T-","T","TA","WA"},{"C-","C-","W","C","W","W"}},
        // 9 everything is kept for the last chorus
        {{"A","SL","S","PH","FP","MH"},{"-","L","LA","C","WC","-"},{"DR","Q","WO","WO","W8","W"},{"-","A","A","A","AT","AW"},{"-","G","C","C","W","W"}},
        // 10 a slow hand: chords that move under the voice
        {{"H","H","HR","HB","HP","MH"},{"-A","B","-A","B","CB","-"},{"RK","K","KW","KW","W","W"},{"-","-A","A","A","AT","AW"},{"C","W","W","C","W","W"}},
        // 11 strings in front
        {{"-","BS","PO","PF","FP","AB"},{"C","C","C","CW","W","-"},{"8Q","8W","8W","8W","8W","W"},{"T","T","E","E","ET","W"},{"-","C-","C","T","W","W"}},
        // 12 stop and go: a phrase, a hole, a phrase
        {{"S","RS","F","FB","FB","RA"},{"-L","L","R","R","RC","-"},{"D","DQ","Q","WQ","W","W"},{"-","A","E-","A","A","W"},{"-","C-","C","C","W","W"}},
        // 13 the groove's: everybody pushes the same way, but only when the drop opens
        {{"HR-A","HO","W","W","W","HM"},{"L","LC","-W","W","WC","-"},{"RQ","W","W","W","W","W"},{"-","A","A-","A","AE","A"},{"-","C","C","WT","W","W"}}}};
    return rows;
}
// what each style's records are like, and the ways of playing that belong to it
struct HouseStyle {std::vector<int> records;const char *keys,*guitar,*bass;};
static const HouseStyle& houseStyle(int genre){
    static const std::vector<HouseStyle> rows{
        {{0,0,1,4,7,8,9,12,13},"WFPAHBRSOM-U","WCL-RB","WRQO8DN"},      // Piano House
        {{1,3,3,10,10,0,6,9,13},"WHARBSMP-UO","WCBAR-L","WRQKD"},        // Soulful
        {{2,5,5,3,4,9,10,12},"SALBRHW-MO","L-BACW","WRDKQ"},              // Deep House
        {{10,10,0,3,1,9,13},"WHPARBM-US","WCBAR-L","WRQK"},               // Gospel
        {{2,2,12,7,5,6,8,13},"SWROF-LA","WCL-R","WQ8NDK"},                // Jackin'
        {{0,7,12,8,2,13,1},"FWSPROB-AUM","WCL-R","WQ8NK"},                // Piano Jack
        {{2,8,3,12,5,1,13},"SOWRA-LBM","WCL-RB","WDRQ"},                  // UK Garage
        {{5,5,2,4,3,9,13},"LWBSA-RM","LB-WRA","WDRK"},                    // Afro House
        {{11,11,6,6,1,8,0,13},"OPWFSR-AB","WCL-R","W8QK"},                // Funky & Disco
        {{0,0,8,7,12,1,9,13},"WFPOSAB-MRU","WCL-R","WQO8D"},              // '90s Piano House
        {{10,10,3,3,1,5,13},"HRAWSBM-L","BACWR-L","WRDK"},                // Neo Soul
        {{10,4,3,5,1,9},"AHBMRLW-","BAR-LW","RDWK"},                      // Chill
        {{12,2,0,8,7,9,13},"SFWPO-ABU","-WCL","WNO8QD"},                  // Dance Stabs
        {{2,5,5,12,13,13},"SL-AW","-W","WND"},                            // Techno
        {{2,7,12,1,9,13},"SPW-AFB","-WL","WNOQD"},                        // Electro House
        {{13,13,10,3,2,9,5,1},"WHSRAL-B","WRCL-B","WRD"}};                  // Latin House
    return rows[(size_t)std::clamp(genre,0,(int)rows.size()-1)];
}
// the nearest thing a style has to what the record asks
static char jobIn(const char* knows,char want){
    static const std::pair<char,const char*> instead[]{{'W',"FPHSA"},{'F',"PHSOW"},{'P',"HFOWS"},{'O',"SPW"},{'H',"APW"},{'A',"HS-"},{'S',"AOW"},{'R',"SA"},{'B',"LRHW"},{'L',"BSR"},{'M',"AHW"},{'U',"W"},
        {'C',"LW"},{'Q',"W"},{'8',"QW"},{'D',"RW"},{'K',"RW"},{'N',"W"}};
    const auto has=[&](char x){for(const char* k=knows;*k;++k)if(*k==x)return true;return false;};
    if(has(want))return want;for(const auto& row:instead)if(row.first==want)for(const char* k=row.second;*k;++k)if(has(*k))return *k;
    return 'W';
}
static int productionOf(std::uint32_t take,int genre){const auto& s=houseStyle(genre);return s.records[mix(take^0x6a09e667U)%s.records.size()];}
static char jobAlone(const Project& p,int ti,int si,std::uint32_t take){
    const auto type=p.sections[(size_t)si].type;int seen=0,drops=0;for(int k=0;k<(int)p.sections.size();++k)if(p.sections[(size_t)k].type==type){if(k<si)++seen;++drops;}
    int slot=0;switch(type){case Section::main:slot=seen?1:0;break;case Section::drop:slot=drops>1&&seen==drops-1?4:seen?3:2;break;case Section::breakdown:slot=5;break;
        case Section::buildup:{const auto roll=mix(take^0x1f83d9abU^unsigned(ti))%4;if(isElectronicGenre(p.settings.genre))return 'W';return ti==0?"WUPU"[roll]:ti==2?"WAEA"[roll]:'W';}
        case Section::intro:slot=1;break;case Section::outro:slot=3;break;}
    const auto& x=productions()[(size_t)productionOf(take,p.settings.genre)];const auto& s=houseStyle(p.settings.genre);
    if(ti==1&&(slot==3||slot==4))slot=2;   // (the bass line of the drop is the record's: it comes back as it was)
    if(ti==0&&type==Section::outro)slot=4;   // (the way out goes on from the last drop)
    const char* choice=ti==0?x.keys[slot]:ti==1?x.bass[slot]:ti==2?x.pad[slot]:ti==3?x.guitar[slot]:x.lead[slot];
    char job=choice[mix(take^(0xbb67ae85U+(std::uint32_t)ti*0x3c6ef372U))%std::strlen(choice)];
    job=ti==0?jobIn(s.keys,job):ti==1?jobIn(s.bass,job):ti==3?jobIn(s.guitar,job):job;
    if(type==Section::intro||type==Section::outro){if(ti==leadTrack||ti==2||job=='-')job='W';}   // (the mix passages keep their own way in and out)
    return job;
}
// A DROP BELONGS TO SOMEBODY: where the keys only lay a stab or a chord and the guitar is out, the melody is whole.
static char jobFor(const Project& p,int ti,int si,std::uint32_t take,bool asked=false){
    char job=jobAlone(p,ti,si,take);if(asked&&job=='-')for(unsigned k=1;k<9&&job=='-';++k)job=jobAlone(p,ti,si,mix(take+k));if(asked&&job=='-')job='W';   // (a part asked for by itself is there to be heard)
    // A VERSE IS NOT A HOLE: where the keys wait or only lay a chord, the guitar has something to say (not in the record that is bare on purpose, nor in the machines')
    if(ti==3&&job=='-'&&p.sections[(size_t)si].type==Section::main&&!isElectronicGenre(p.settings.genre)&&productionOf(take,p.settings.genre)!=7&&std::strchr("-A",jobAlone(p,0,si,take)))job=jobIn(houseStyle(p.settings.genre).guitar,"LBCLBC"[mix(take^0x923f82a4U)%6]);
    if(ti!=leadTrack)return job;
    const auto in=[](char x,const char* set){return std::strchr(set,x)!=nullptr;};if(p.sections[(size_t)si].type==Section::drop&&job!='W'&&!in(jobAlone(p,0,si,take),"WFPBL")&&!in(jobAlone(p,3,si,take),"WB"))job='W';
    // (two songs in five are sung in the chest: a small letter is the same job an octave down)
    return job!='-'&&p.sections[(size_t)si].type!=Section::intro&&p.sections[(size_t)si].type!=Section::outro&&mix(take^0x748f82eeU)%5<2?(char)(job+32):job;
}
// The job as it is done with a singer: she has the melody, and wants chords under her, not another tune. (The job itself stays: she may leave.)
// The player whose own controls you have moved (the lanes, the inversions, the strum, the order of the segments) plays as they say: no figure is laid over them.
static bool tuned(const Track& t){
    const auto& e=t.engine;const EngineOptions as;return e.laneLevel!=as.laneLevel||e.laneOctave!=as.laneOctave||e.laneShift!=as.laneShift||e.laneSwing!=as.laneSwing||e.laneMute!=as.laneMute||e.inversions!=as.inversions
        ||e.segments!=as.segments||e.segmentLocked!=as.segmentLocked||e.topLine!=as.topLine||e.approach!=as.approach||e.strumDirection!=as.strumDirection||e.movement!=as.movement;
}
static char jobWith(const Settings& s,int ti,Section type,char job){return !s.vocalsPresent||((type==Section::intro||type==Section::outro)&&ti!=leadTrack)?job:ti==leadTrack?'W':ti==0&&(job=='B'||job=='L'||job=='F')?jobIn(houseStyle(s.genre).keys,'H'):job;}
// The clip keeps the letter and the kind of section it was given for: a verse that becomes a drop has another job to do.
static char jobOf(const Clip& c){return c.job>0?(char)(c.job&127):'W';}
static int jobFor(char letter,Section type){return letter+128*((int)type+1);}
static bool jobFits(const Clip& c,Section type){return c.job==0||(c.job>0&&(c.job<128||c.job/128==(int)type+1));}
static bool hasJobs(int ti){return ti>=0&&(ti<4||ti==leadTrack);}
// The jobs are given out when a song, a part or a clip is written anew, and to the clips that never had one. A new take of one part has another job where it is heard most.
static void giveJobs(Project& p,Scope scope,int track,int section,std::uint32_t seed,int lastClip){
    if(!p.settings.producer){for(int ti=0;ti<(int)p.tracks.size();++ti)if(hasJobs(ti))for(int ci=0;ci<(int)p.tracks[(size_t)ti].clips.size();++ci){auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];if(c.job<0||editableTake(p,scope,track,section,ti,ci,lastClip))c.job=0;}return;}   // (nobody is given one)
    for(int ti=0;ti<(int)p.tracks.size();++ti){if(!hasJobs(ti))continue;auto& t=p.tracks[(size_t)ti];const int n=(int)std::min(t.clips.size(),p.sections.size());if(t.freeTimeline)continue;
        const bool alone=seed&&scope!=Scope::song,single=alone&&scope!=Scope::track;std::uint32_t take=p.settings.seed;
        if(seed&&scope==Scope::song)take=seed;
        else if(alone){   // (the same job again is not a new take: up to two dozen draws, for another one in most of the verses and drops)
            int most=-1;std::uint32_t best=mix(seed);for(unsigned k=0;k<24;++k){take=mix(seed+k*0x9e3779b9U);int other=0,all=0;for(int ci=0;ci<n;++ci)if(editableTake(p,scope,track,section,ti,ci,lastClip)){const auto type=p.sections[(size_t)ci].type;if(scope==Scope::track&&type!=Section::drop&&type!=Section::main)continue;const int counts=type==Section::drop?2:1;all+=counts;if(jobFor(p,ti,ci,take,single)!=jobOf(t.clips[(size_t)ci]))other+=counts;}
                if(other>most){most=other;best=take;}if(other*4>=all*3)break;}
            take=best;}
        // (one clip written again is another way of playing it, always: a stab and a chord in the same place are not two. One time in three it is what the record would have asked there; the others, whatever the style knows)
        const auto another=[&](char was,char now,int ci){const auto kind=[](char x){return x=='S'||x=='A'?'A':x;};const auto type=p.sections[(size_t)ci].type;const bool asked=(type!=Section::main&&type!=Section::drop)||mix(take^0x510e527fU)%3==0;if(ti==leadTrack||(asked&&kind(now)!=kind(was)))return now;const auto& s=houseStyle(p.settings.genre);const std::string knows=ti==0?s.keys:ti==1?s.bass:ti==3?s.guitar:std::string("WAE");
            for(unsigned k=0,from=mix(take^(std::uint32_t)ci);k<knows.size();++k)if(const char x=knows[(from+k)%knows.size()];x!='-'&&x!='U'&&x!='M'&&kind(x)!=kind(was))return x;return now;};
        for(int ci=0;ci<n;++ci){auto& c=t.clips[(size_t)ci];const auto type=p.sections[(size_t)ci].type;const bool mine=editableTake(p,scope,track,section,ti,ci,lastClip);
            if(c.job<0||(mine&&!jobFits(c,type)))c.job=jobFor(jobFor(p,ti,ci,seed&&scope==Scope::song?seed:p.settings.seed),type);if(!seed||!mine)continue;
            const char was=jobOf(c);char now=jobFor(p,ti,ci,take,single);
            if(ti==leadTrack&&single){const char letter=(char)std::toupper(now);now=type==Section::drop&&letter!='C'?'W':letter;if(was>='a')now=(char)std::tolower(now);}   // (one clip of the melody, written again, is sung in the register of the others, and the hook of a drop is the song's)
            if(single&&type!=Section::buildup&&type!=Section::intro&&type!=Section::outro)now=another(was,now,ci);
            c.job=jobFor(now,type);}
        // (nobody is in the band to be silent from the first bar to the last)
        bool heard=false;int first=-1;for(int ci=0;ci<n;++ci){const auto& c=t.clips[(size_t)ci];const auto type=p.sections[(size_t)ci].type;if(jobOf(c)!='-'&&(type==Section::main||type==Section::drop))heard=true;else if(jobOf(c)=='-'&&editableTake(p,scope,track,section,ti,ci,lastClip)&&(first<0||(type==Section::drop&&p.sections[(size_t)first].type!=Section::drop)))first=ci;}
        if(!heard&&first>=0){auto& c=t.clips[(size_t)first];c.job=jobFor('W',p.sections[(size_t)first].type);}}
    // THE DRUMMER TOO: the snare and the hats of a new song play the passage the song drew; written again by themselves they play another one (playedDrums), the same for the lanes written together
    if(seed)for(int ti:{5,8,9})if(ti<(int)p.tracks.size()&&!p.tracks[(size_t)ti].freeTimeline)for(int ci=0;ci<(int)p.tracks[(size_t)ti].clips.size();++ci)if(auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];editableTake(p,scope,track,section,ti,ci,lastClip)){
        const int was=std::max(0,c.job);c.job=0;if(scope!=Scope::song)for(unsigned k=0;k<8&&(c.job==0||c.job==was);++k)c.job=1+(int)(mix(mix(seed+k*0x9e3779b9U)^(std::uint32_t)ci*0x85ebca6bU)%997);}
}
namespace {
// A figure is written on the 16ths of one bar or two: X a strong stroke, x a stroke, o a soft one, - the note goes on, . silence.
struct Stroke {int step=0,steps=1,weight=1;char sign='x';};
static std::vector<Stroke> readFigure(const char* f){
    std::vector<Stroke> out;int k=0;for(const char* q=f;*q;++q){if(*q=='|'||*q==' ')continue;if(*q=='-'){if(!out.empty())++out.back().steps;}else if(*q!='.')out.push_back({k,1,*q=='X'||*q=='R'?2:*q=='o'?0:1,*q});++k;}return out;
}
static int figureBars(const char* f){int k=0;for(const char* q=f;*q;++q)k+=*q!='|'&&*q!=' ';return std::max(1,k/16);}
template<size_t N> static const char* pick(const char* const (&pool)[N],std::uint32_t roll){return pool[roll%N];}
// The player at work on one clip: where it is, its chords, its touch.
struct BandPlayer {
    const Project& p;const Clip& c;int ti,si;double at,len,late,level;Settings h;std::uint32_t take;std::vector<Note> out;std::vector<int> hand;
    Section type()const{return p.sections[(size_t)si].type;}
    int bars()const{return std::max(1,(int)std::lround(len/4));}
    std::uint32_t roll(std::uint32_t salt)const{return mix(take^salt);}
    sgk::Chord chord(double beat)const{return chordAtBeat(h,at+std::clamp(beat,0.,std::max(0.,len-.02))+.01);}
    static bool same(const sgk::Chord& a,const sgk::Chord& b){return a.rootPc==b.rootPc&&a.third==b.third&&a.fifth==b.fifth&&a.seventh==b.seventh;}
    double changes(double beat)const{const auto now=chord(beat);for(double b=(std::floor(beat*2+1e-6)+1)/2;b<len-1e-6;b+=.5)if(!same(now,chord(b)))return b;return len;}
    // a stroke just before a change belongs to the chord it announces
    sgk::Chord under(double beat,double length)const{const double to=changes(beat);return to-beat<=.5+1e-6&&beat+length>to-.02&&to<len?chord(to):chord(beat);}
    double time(int step)const{return step/4.+(step%2?late:0.);}
    void play(double start,double length,int pitch,double strength){if(start<-1e-6||start>=len-.05||length<.05)return;Note n;n.start=std::max(0.,start);n.length=std::min(length,len-n.start);n.pitch=std::clamp(pitch,0,127);n.velocity=std::clamp((int)std::lround(strength*level),1,120);n.lane=c.notes.empty()?0:c.notes.front().lane;out.push_back(n);}
    static std::vector<int> intervals(const sgk::Chord& ch,int voices){   // what matters first: the third and the seventh, then the fifth, the root, the colour
        std::vector<int> v;const auto put=[&](int i){if(i<0)return;i%=12;for(int o:v)if(o==i||(std::abs(o-i)==1)||std::abs(o-i)==11)return;v.push_back(i);};
        put(ch.third>=0?ch.third:ch.fifth);put(ch.seventh>=0?ch.seventh:ch.sixth>=0?ch.sixth:0);put(ch.fifth);if(ch.seventh>=0&&voices>=4)put(ch.ninth);put(0);put(ch.fifth);if((int)v.size()>voices)v.resize((size_t)voices);return v;
    }
    // the chord in the hand: the inversion that lies closest to the last one and to the register
    std::vector<int> grip(const sgk::Chord& ch,int voices,int centre){
        auto v=intervals(ch,voices);std::vector<int> best;double least=1e9;std::vector<int> pc;for(int i:v)pc.push_back((ch.rootPc+i)%12);std::sort(pc.begin(),pc.end());
        if(hand.size()==pc.size()){std::vector<int> held;for(int q:hand)held.push_back(pitchClass(q));std::sort(held.begin(),held.end());if(held==pc)return hand;}   // (the same chord again is the same hand)
        for(size_t r=0;r<pc.size();++r)for(int base=24;base<=96;base+=12){std::vector<int> w;int last=-1;for(size_t k=0;k<pc.size();++k){int q=base+pc[(r+k)%pc.size()];while(q<=last)q+=12;w.push_back(q);last=q;}
            double mean=0,move=0,tight=0;for(int q:w)mean+=q;mean/=(double)w.size();for(int q:w){int d=99;for(int o:hand)d=std::min(d,std::abs(o-q));if(!hand.empty())move+=std::min(d,12);}
            for(size_t k=1;k<w.size();++k)tight+=w[k]-w[k-1]<(w[k-1]<52?5:2)?8:0;const double cost=std::abs(mean-centre)*(hand.empty()?2.:1.)+move*.8+tight;if(cost<least){least=cost;best=w;}}
        hand=best;return best;
    }
    std::vector<int> ladder(const sgk::Chord& ch,int from,int count)const{std::vector<int> v;const auto tones=intervals(ch,4);for(int q=from;(int)v.size()<count&&q<108;++q)for(int i:tones)if(pitchClass(q-ch.rootPc)==i){v.push_back(q);break;}if(v.empty())v.push_back(from);return v;}
    static bool tone(const sgk::Chord& ch,int pitch){const int x=pitchClass(pitch-ch.rootPc);return inChord(ch,x)||(ch.ninth>=0&&x==ch.ninth%12);}
    static int settle(const sgk::Chord& ch,int pitch){if(tone(ch,pitch)||(!tone(ch,pitch-1)&&!tone(ch,pitch+1)))return pitch;for(int d:{-1,1,-2,2})if(tone(ch,pitch+d))return pitch+d;return pitch;}
    std::vector<int> scale()const{   // five notes of the key that never argue
        const bool minor=sgk::scaleIsMinor(h.scale);return minor?std::vector<int>{0,3,5,7,10}:std::vector<int>{0,2,4,7,9};}
    int degree(int index,int centre)const{const auto s=scale();int tonic=h.key;while(tonic<centre-9)tonic+=12;const int o=(int)std::floor(index/5.);return tonic+o*12+s[(size_t)(index-o*5)];}
    void chordStroke(double start,double length,const std::vector<int>& v,double strength,double roll=0){for(size_t k=0;k<v.size();++k)play(start+roll*(double)k,std::max(.1,length-roll*(double)k),v[k],strength*(k+1==v.size()?1.:k==0?.92:.86));}
    double weight(int w)const{return w==2?1.15:w==1?.9:.56;}
};
// how much the melody speaks between two beats of the clip
static double speaks(const std::vector<SoundingNote>& tune,double from,double to){double s=0;eachSounding(tune,from,to,[&](const SoundingNote& n){s+=std::min(n.to,to)-std::max(n.from,from);});return s;}
// the last bar of a phrase: as it is, half of it silent, or a run that leads on
enum class Turn {none,rest,run};
static Turn turnAt(const BandPlayer& x,int bar){const int n=x.bars();if(bar==n-1&&n>=4){const auto r=x.roll(0x2c5bd1e9U+(unsigned)x.si*97U)%5;return r<2?Turn::run:r<4?Turn::rest:Turn::none;}
    if(bar%8==7){const auto r=x.roll(0x517cc1b7U+(unsigned)(bar/8))%4;return r==0?Turn::run:r<3?Turn::rest:Turn::none;}if(bar%4==3){const auto r=x.roll(0x27220a95U)%4;return r==0?Turn::rest:Turn::none;}return Turn::none;}
static void runUp(BandPlayer& x,int bar,int centre,int kind){   // a run of chord tones into the next phrase
    const double to=(bar+1)*4.;const auto ch=x.chord(to-.6);const auto v=x.ladder(ch,centre-5,8);static const char* const shapes[]{"........01234567","............2345","..........0.2.4.","........5.4.3.2.","............6420","........02132435"};
    for(const auto& s:readFigure(shapes[(size_t)kind%6]))x.play(bar*4.+x.time(s.step),.22+.25*(s.steps-1),v[(size_t)std::clamp(s.sign-'0',0,(int)v.size()-1)],.72+.03*(s.step-8));
}
// chords on a figure: the heart of the riff, the pulse, the off-beats, the stab and the slow chords
struct ChordPlay {int voices=3,centre=63;double gate=.9;bool sings=false,octave=false;double roll=0;bool runs=true;bool left=false;};   // (left: the other hand puts the root where the right one is silent)
static void chordsOn(BandPlayer& x,const char* figure,const char* second,const ChordPlay& how){
    const int n=x.bars();const auto contour=x.roll(0x3b0e61c5U);
    for(int bar=0;bar<n;++bar){const char* f=(bar/8)%2&&second?second:figure;const int span=figureBars(f);const auto turn=turnAt(x,bar);int count=0;unsigned struck=0;
        for(const auto& s:readFigure(f)){if(s.step/16!=bar%span)continue;const int in=s.step%16;if(turn==Turn::rest&&in>=8)continue;if(turn==Turn::run&&how.runs&&in>=8)continue;
            const double start=bar*4.+x.time(in);double length=s.steps==1?.2:s.steps*.25*how.gate;const auto ch=x.under(start,length);const double change=x.changes(start+.02);if(change-start>.55)length=std::min(length,change-start);
            auto v=x.grip(ch,how.voices,how.centre+((bar/8)%2&&how.sings?3:0));
            if(how.sings&&v.size()>=2){const int step=(int)((contour>>((count%8)*2))%3)-1;if(step){const auto rungs=x.ladder(ch,v[v.size()-2]+2,4);size_t k=0;while(k+1<rungs.size()&&rungs[k]<v.back())++k;const int to=(int)k+step;if(to>=0&&to<(int)rungs.size())v.back()=rungs[(size_t)to];}}
            if(how.octave&&!v.empty())v.push_back(v.back()-12<v.front()?v.back()+12:v.back());std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());
            x.chordStroke(start,length,v,x.weight(s.weight),how.roll);++count;struck|=1U<<in;}
        if(how.left)for(int in=0;in<16;in+=2){if((struck>>in)&1U||(turn!=Turn::none&&in>=8))continue;const bool beat=in%4==0;if(!beat&&((contour>>(in/2))&3U))continue;const auto ch=x.chord(bar*4.+x.time(in));int q=45;while(pitchClass(q-ch.rootPc))++q;if(!x.hand.empty()&&q>=x.hand.front())q-=12;if(q>=43)x.play(bar*4.+x.time(in),beat?.45:.2,q,beat?.86:.68);}
        if(turn==Turn::run&&how.runs&&how.centre<76)runUp(x,bar,how.centre+5,(int)(x.roll(0x71374491U)%6));}
}
// one chord, and the silence after it
static void anchor(BandPlayer& x,int voices,int centre,int way,double roll){
    const int n=x.bars();for(double b=0;b<x.len-1e-6;){const double next=std::min(x.changes(b+.01),x.len);const int bar=(int)(b/4+1e-6);const double room=next-b;
        const double length=way==0?room-.05:way==1?std::min(room-.05,2.5):way==2?std::min(room-.05,.9):std::min(room-.05,room*.75);
        const bool rests=n>=8&&bar%4==3&&way!=0&&x.roll(0x19a4c116U)%2;if(!rests){x.chordStroke(b,length,x.grip(x.chord(b),voices,centre),.95,roll);
            if(way==3&&room>=3.9){const auto v=x.ladder(x.chord(b),centre+4,4);const int k=(int)(x.roll(0x5cb0a9dcU+(unsigned)(bar%4))%4);x.play(b+3,.9,v[(size_t)k],.7);}}
        b=next-b>8?b+8:next;}
}
static void brokenChords(BandPlayer& x,int centre,std::uint32_t r){
    static const char* const flow[]{"0.1.2.3.4.3.2.1.","0123432101234321","4321432143214321","0120120120120123","0.2.4.2.3.1.2.4.","02132435........","01234567........","0.3.1.3.2.3.1.3.","43210...43210...","0.12.0.12.0.12.3","..0123....0123..","7.6.5.4.3.2.1.0.","0.24.24.0.24.24.","012345654321....","3210321032103210","0123.123.123.123","02130213.2130213","4.3.2.1.4.3.21.0","012.123.234.345."};
    const size_t first=r%std::size(flow),other=(first+1+(r>>8)%(std::size(flow)-1))%std::size(flow);const bool ring=(r>>16)%3==0,hole=(r>>18)%2;const int n=x.bars();
    for(int bar=0;bar<n;++bar){const auto turn=turnAt(x,bar);if(hole&&bar%4==2+(int)((r>>20)%2)){x.chordStroke(bar*4.,1.8,x.grip(x.chord(bar*4.),3,centre),.9);continue;}
        for(const auto& s:readFigure(flow[(bar/8)%2?other:first])){if(turn==Turn::rest&&s.step>=8)continue;const double start=bar*4.+x.time(s.step);const auto v=x.ladder(x.under(start,.25),centre-6+((bar/8)%2?3:0),8);
            x.play(start,ring?std::max(.3,std::min(x.changes(start+.02),(bar+1)*4.)-start-.03):s.step%2||s.steps<2?.2:.42,v[(size_t)std::clamp(s.sign-'0',0,(int)v.size()-1)],(s.step%4==0?1.02:s.step%2==0?.86:.72)+(s.step<8?.0:.03));}}
}
static void singleLine(BandPlayer& x,int centre,std::uint32_t r,bool muted){
    static const char* const lines[]{"0..3..2.0.....4.|0..3..2.5.......","4...3.2...0.....|4...3.2...5.....","0.2.3.......3.2.|0.2.5...........","0---..2-3---....|5---..3-2---....","..0...2...3...2.|..0...2...5...4.",
        "0.0.3.0.2.0.3.0.|0.0.3.0.5.4.3.2.","5..4..3.2.......|5..4..3.0.......","0...............|..2.3.5-........","3.2.0...3.2.0...|3.2.0...2.3.5...","0..0..2.0..0..3.|0..0..2.0..5..4.","2-------3---2---|0-------........","5.4.5.4.2.......|5.4.5.7.4......."};
    const char* f=lines[r%std::size(lines)];const bool doubled=!muted&&(r>>8)%3==0,longer=!muted&&(r>>10)%2;const int n=x.bars(),hole=(r>>12)%3?4+(int)((r>>14)%2)*4:99;
    for(int bar=0;bar<n;++bar){if(bar%hole==hole-1&&n>=8)continue;const bool up=n>=16&&bar>=n/2&&(r>>16)%2;
        for(const auto& s:readFigure(f)){if(s.step/16!=bar%2)continue;const double start=bar*4.+x.time(s.step%16);const int q=x.settle(x.under(start,.3),x.degree(s.sign-'0',centre)+(up?12:0));const double length=s.steps>1?s.steps*.25-.04:longer?.45:.2;
            x.play(start,length,q,s.step%4==0?1.:.86);if(doubled)x.play(start,length,q+12,.74);}}
}
// it speaks only where the melody breathes
static void answers(BandPlayer& x,int voices,int centre,std::uint32_t r,const std::vector<SoundingNote>& tune,bool lick){
    static const char* const words[]{"........X-..x-..","......x.X-..x---","....X-..x.x.X---","..x.X-....x.X-..","........x.x.x.X-","....x...x...X---","..........x.X---","x.x.X-----......"};
    static const char* const licks[]{"........4.3.2-0-","......0123--....","........2.3.5---","....5.4.3.2.0---","..........0.23--","........0.2.0.3-","........76543---","....3--.2--.0---"};
    const int n=x.bars(),floor=(int)((r>>6)%3);int said=0;
    for(int from=0;from<n;from+=4){const int to=std::min(n,from+4);std::vector<std::pair<double,int>> rooms;for(int bar=from;bar<to;++bar)rooms.push_back({speaks(tune,x.at+bar*4.+1.,x.at+bar*4.+4.)-(bar%2?.35:0.),bar});std::stable_sort(rooms.begin(),rooms.end(),[](auto& a,auto& b){return a.first<b.first;});
        const size_t often=(r>>9)%3==0?1:2;for(size_t k=0;k<std::min(often,rooms.size());++k){const int bar=rooms[k].second;const auto pickOne=(r>>12)+(unsigned)(said++%2)*3U;
            if(lick||(r>>20)%3==0){for(const auto& s:readFigure(licks[pickOne%std::size(licks)])){const double start=bar*4.+x.time(s.step);const int q=x.settle(x.under(start,.3),x.degree(s.sign-'0',centre));x.play(start,s.steps==1?.22:s.steps*.25-.04,q,.9+.02*(s.step/4));}}
            else for(const auto& s:readFigure(words[pickOne%std::size(words)])){const double start=bar*4.+x.time(s.step),length=s.steps==1?.2:s.steps*.25-.04;x.chordStroke(start,length,x.grip(x.under(start,length),voices,centre),x.weight(s.weight));}}
        if(!lick&&floor){const int step=floor==1?4:2;for(int bar=from;bar<to;bar+=step)if(std::none_of(rooms.begin(),rooms.begin()+(long)std::min(often,rooms.size()),[&](auto& a){return a.second==bar;}))x.chordStroke(bar*4.,floor==1?3.6:1.4,x.grip(x.chord(bar*4.),voices,centre-3),.72);}}
}
static void rolled(BandPlayer& x,std::uint32_t r,bool sung){
    const double step=(r%3==0)?.25:(r%3==1)?.5:.07;const int from=(r>>4)%2?45:50;for(double b=0;b<x.len-1e-6;){const double next=std::min({x.changes(b+.01),x.len,b+8.});const auto ch=x.chord(b);std::vector<int> v;int root=from;while(pitchClass(root-ch.rootPc))++root;v.push_back(root);if(ch.fifth>=0)v.push_back(root+ch.fifth%12);
        for(int q:x.ladder(ch,root+12,4))v.push_back(q);for(size_t k=0;k<v.size();++k)if(b+step*(double)k<next-.3)x.play(b+step*(double)k,next-b-step*(double)k-.06,v[k],.74+.05*(double)k);
        const int bar=(int)(b/4+1e-6);if(!sung&&next-b>=3.9&&bar%2==1){const auto top=x.ladder(ch,root+24,4);x.play(b+2.5,.45,top[(r>>8)%4],.8);x.play(b+3,.95,top[((r>>8)+1)%4],.88);}b=next;}
}
static void climb(BandPlayer& x,int centre,bool pulse){
    const int n=x.bars();int top=0;for(int bar=0;bar<n;++bar){const double done=(double)bar/n;const char* f=pulse?done<.5?"X---x---X---x---":done<.75?"X-..x-..X-..x-..":"X.x.X.x.X.x.X.x.":done<.5?"X-------X-------":done<.75?"X-..X-..X-..X-..":"X.x.x.x.X.x.x.x.";for(const auto& s:readFigure(f)){const double start=bar*4.+x.time(s.step),length=s.steps==1?.22:s.steps*.25-.05;auto v=x.grip(x.under(start,length),3,centre+(int)(done*12));for(int up=1;up<=12&&v.back()<top;++up){x.hand.clear();v=x.grip(x.under(start,length),3,centre+(int)(done*12)+up);}top=std::max(top,v.back()-1);x.hand.clear();x.chordStroke(start,length,v,x.weight(s.weight)*(.72+.4*done));}}
}
static void keysAtWork(BandPlayer& x,char job,std::uint32_t r,const std::vector<SoundingNote>& tune,int genre){
    static const char* const riffs[]{"X-..X-..x.x.X-..|X-..X-..x.x.x...","X.x.X-....x.X-..|X.x.X-........x.","X---..x.X---....|X---..x.x-x-x---","X.X.X...X.X.X...|X.X.X...x---x---","X...X...X..x..x.|X...X...x-------","X-..x-..X-....x.|X-..x-....x.x...",
        "X---x.x.X-......|x.x.X---....x---","X..X..X-....X-..|X..X..X-........","....X...X.x.X...|....X...X-------","X-----X-....X-..|X-----X-x-..X-..","X.......X.x.x...|X.......x.X.X-..","x.x.x.X-....X---|x.x.x.X-........"};
    static const char* const pulses[]{"X-..x-..X-..x-..","X--.x--.X--.x--.","X.x.x.x.X.x.x.x.","X-..x-..X-..x.x.","X---x---X-..x-..","x-..X-..x-..X-..","X--.x--.X--.x.x.|X--.x--.X-------"};
    static const char* const offs[]{"..x...x...x...x.","..x-..x-..x-..x-","..X...x...X...xx","..x-..x-..x-....","..X...X...X.x.X.|..X...X...X....."};
    static const char* const slow[]{"X-------x---x---|X-----------x---","X-----x---------|X-----x-----x---","X---x---X-------|x---x---X-------","X-----------x---|X-----------x-x-","X-------X-------|X-------x---x---","X-----x-X-------|x-----x-X-----..","X-------........|X---x---X-......"};
    static const char* const stabs[]{"......X.........|................","X...............|..........x.....","...X..X.........|...X............","X..x............|................","....X.......X...|....X.......X...",".......X........|.......X......x.","X...............|X...............","..X...........X.|................","X-..............|....x-..........",
        "..........X..X..|................","....X...........|....X.......x...","X.x.x...........|................"};
    const auto g=(Genre)normaliseGenre(genre);const int low=g==Genre::chill||g==Genre::deepHouse||g==Genre::neoSoul?-2:0;static constexpr int seats[]{56,60,62,64,68,73};const int seat=seats[(r>>5)%6]+low,middle=std::clamp(seat,58,67);   // (the register is the song's: a low hand, the middle, a high one)
    const int voices=3+(int)((r>>9)%2);const double roll=(r>>11)%3==0?.03:0;const auto a=r>>13;
    switch(job){
        case 'F':chordsOn(x,pick(riffs,a),pick(riffs,a+5),{voices,std::clamp(seat,60,70),.92,true,(r>>20)%2==0,0,true,(r>>24)%5<3});break;
        case 'P':if(x.type()==Section::buildup){climb(x,middle-3,true);break;}chordsOn(x,pick(pulses,a),pick(pulses,a+2),{voices,middle,.9,(r>>21)%2==0,(r>>22)%3==0,0,true,(r>>24)%5<3});break;
        case 'O':chordsOn(x,pick(offs,a),pick(offs,a+1),{3,std::clamp(seat,60,72),.85,false,false,0,false});break;
        case 'H':chordsOn(x,pick(slow,a),pick(slow,a+3),{voices,middle,.97,true,false,roll});break;
        case 'S':chordsOn(x,pick(stabs,a),(r>>23)%3?pick(stabs,a+4):nullptr,{voices,seat,.95,false,false,0,false});break;
        case 'A':anchor(x,voices,middle,(int)((r>>15)%4),roll);break;
        case 'R':answers(x,voices,std::clamp(seat,60,72),r,tune,false);break;
        case 'B':brokenChords(x,std::clamp(seat,60,72),a);break;
        case 'L':singleLine(x,std::clamp(seat,60,73),a,false);break;
        case 'M':rolled(x,r,speaks(tune,x.at,x.at+x.len)>x.len*.15);break;
        case 'U':climb(x,middle,false);break;
        default:break;}
}
static void guitarAtWork(BandPlayer& x,char job,std::uint32_t r,const std::vector<SoundingNote>& tune){
    static const char* const chops[]{"....x.......x...","..x...x...x...x.","....x..x....x...","....X.......X.x.",".......x......x.|.......x........","....x...........|....x.......x..x","xo.ox.o.xo.ox.o.","....X---....X---","..x-..x-..x-..x-","X--.x-..x--.x-..","x-.xx-..x-.xx-x.|x-.xx-..x-x-...."};
    const auto a=r>>7;switch(job){
        case 'C':chordsOn(x,pick(chops,a),nullptr,{3,64+(int)((r>>3)%3)*3,.8,false,false,.012,false});break;
        case 'L':singleLine(x,(r>>3)%2?52:57,a,true);break;
        case 'B':brokenChords(x,60,(a&~(7U<<16))|(3U<<16));break;
        case 'A':anchor(x,3,62,(r>>3)%2?0:3,.04);break;
        case 'R':answers(x,2,(r>>3)%2?64:69,r,tune,true);break;
        default:break;}
}
static void bassAtWork(BandPlayer& x,char job,std::uint32_t r){
    static const char* const roots[]{"r---------------","r-------------a-","r-----------5-a-","r-------r-----a-","r-----r---------|r-----r-----a---"};
    static const char* const beats[]{"r-..r-..r-..r-..","r-..r-..r-..r-a-","r--.r--.r--.8.5.","r-..r-..r.r.r-..","r.r.r-..r.r.r-..","r.rrr.rrr.rrr.rr","r.r.r.r.r.r.r.a.","r---r---r---a---"};
    static const char* const between[]{"..r-..r-..r-..r-","..r-..r-..r-..8-","..r-..r-..r-..5-","..r...r...r.r.r.","..r-..r-..r-..r-|..r-..r-..5-..a-"};
    static const char* const few[]{"r--...r-........|................","r-----....r---..|......a-........","r---............|..........5-r-a-","......r---......|r---............","r.r...r---......|............r.a.","r-----------....|....r---........"};
    static const char* const octaves[]{"r.8.r.8.r.8.r.8.","r.8.r.8.r.8.a.8.","r...8...r...8.5.","r.r.8.r.r.r.8.5.","r.8.r.8.r.8.5.a."};
    static const char* const walks[]{"r-..3-..5-..a-..","r---5---8---a---","r-..r.3.5-..a-..","r-----3-5---a---","r---3---5-6-a---"};
    static const char* const runs[]{".rrr.rrr.rrr.rrr","..rr..rr..rr..rr","r.rr..r.r.rr..r.",".r.r.r.r.r.r.r8r","r..r..r.r..r..r."};
    const char* f=nullptr,*g=nullptr;const auto a=r>>5;switch(job){case 'R':f=pick(roots,a);g=pick(roots,a+1);break;case 'Q':f=pick(beats,a);g=pick(beats,a+1);break;case 'O':f=pick(between,a);g=pick(between,a+2);break;case 'D':f=g=pick(few,a);break;
        case '8':f=pick(octaves,a);g=pick(octaves,a+1);break;case 'K':f=pick(walks,a);g=pick(walks,a+2);break;case 'N':f=pick(runs,a);g=pick(runs,a+1);break;default:return;}
    const int n=x.bars();const bool drum=job=='D';for(int bar=0;bar<n;++bar){const char* now=(bar/4)%2?g:f;const int span=figureBars(now);const auto turn=drum?Turn::none:turnAt(x,bar);
        for(const auto& s:readFigure(now)){if(s.step/16!=bar%span)continue;const int in=s.step%16;if(turn==Turn::rest&&in>=12)continue;const double start=bar*4.+x.time(in);const auto ch=x.under(start,s.steps*.25);int root=31;while(pitchClass(root-ch.rootPc))++root;int q=root;
            const double change=x.changes(start+.02);
            switch(s.sign){case '8':q=root+12;break;case '5':q=root+(ch.fifth>=0?ch.fifth%12:7);if(q>45)q-=12;break;case '3':q=root+(ch.third>=0?ch.third%12:0);break;case '6':q=root+(ch.seventh>=0?ch.seventh%12:9);break;
                case 'a':{const auto next=x.chord((bar+1)*4.);int to=31;while(pitchClass(to-next.rootPc))++to;if(BandPlayer::same(next,ch)||bar+1>=n){q=root+(ch.fifth>=0?ch.fifth%12:7);if(q>44)q-=12;}else q=to+(to>=root?-1:1)*((x.roll(0x9b05688cU)>>3)%2+1);
                    if(q<28)q+=12;break;}default:break;}
            double length=s.steps==1?.19:s.steps*.25-.06;if(change-start>.3&&s.sign!='a')length=std::min(length,change-start);
            x.play(start,length,q,s.sign=='r'?(in%4==0?1.02:.94):s.sign=='a'?.86:.92);}}
}
static void padAtWork(BandPlayer& x,char job,std::uint32_t r){
    static constexpr int seats[]{58,62,66,70};const int n=x.bars();
    if(job=='A'){const bool waits=n>=16&&r%3==0;const double from=waits?n/2*4.:0.;for(double b=from;b<x.len-1e-6;){const double next=std::min({x.changes(b+.01),x.len,b+16.});x.chordStroke(b,next-b-.03,x.grip(x.chord(b),3+(int)((r>>4)%2),seats[(r>>6)%4]),.9);b=next;}}
    else if(job=='T'){int last=76+(int)((r>>3)%7);for(double b=0;b<x.len-1e-6;){const double next=std::min({x.changes(b+.01),x.len,b+8.});const auto ch=x.chord(b);int best=last;for(int d=0;d<7;++d){if(BandPlayer::tone(ch,last+d)&&last+d<=86){best=last+d;break;}if(BandPlayer::tone(ch,last-d)&&last-d>=70){best=last-d;break;}}
            x.play(b,next-b-.03,best,.84);if((r>>5)%2)x.play(b,next-b-.03,best-12,.66);last=best;if((r>>7)%2&&next-b>=3.9){const auto v=x.ladder(ch,best+1,1);if(v.front()<=87){x.out.back().length=std::min(x.out.back().length,2.9);if((r>>5)%2&&x.out.size()>1)x.out[x.out.size()-2].length=x.out.back().length;x.play(b+3,.95,v.front(),.8);}}b=next;}}
    else if(job=='E'){static const char* const bows[]{"X.x.x.x.X.x.x.x.","X-..x-..X-..x.x.","..x...x...x...x.","x.xx..x.x.xx..x.","X-----x.X-----x."};chordsOn(x,pick(bows,r>>4),nullptr,{2,70,.85,true,false,0,false});}
}
}
// DENSITY: under the middle the light strokes are left out, and then the ones off the beat; over it a stroke is struck again in the room after it. By the place in two bars, so a figure stays a figure.
static void asBusyAs(BandPlayer& x,char job,double density){
    if(std::abs(density-.55)<.02||x.out.empty())return;const auto place=[&](double at){return gridStep(at)%32;};const auto dice=[&](long k,std::uint32_t salt){return mix(x.take^salt^(std::uint32_t)k*0x9e3779b1U)%1000/1000.;};
    std::stable_sort(x.out.begin(),x.out.end(),[](const Note& a,const Note& b){return a.start<b.start;});std::vector<Note> out;
    if(density<.55){const double out16=std::min(1.,(.55-density)*2.4),out8=std::min(1.,(.55-density)*1.5),out4=std::max(0.,(.3-density)*1.6);
        for(const auto& n:x.out){const long k=place(n.start);if(k%16!=0&&dice(k,0xa54ff53aU)<(k%2?out16:k%4?out8:out4))continue;out.push_back(n);}if(out.empty())return;}
    else{out=x.out;if(std::strchr("AHMTGDR",job)&&job!='D'){if(density<.75)return;}const double more=std::min(1.,(density-.55)*2.2);
        for(size_t i=0;i<x.out.size();){size_t e=i;while(e<x.out.size()&&x.out[e].start-x.out[i].start<.1)++e;const double next=e<x.out.size()?x.out[e].start:x.len,at=x.out[i].start;const long k=place(at);
            if(next-at>=.95&&dice(k,0x510e527fU)<more)for(size_t j=i;j<e;++j){auto n=x.out[j];n.start+=.5;n.length=std::min(n.length,.2);n.velocity=std::max(1,n.velocity-12);out.push_back(n);for(auto& o:out)if(o.pitch==n.pitch&&o.start<n.start-.3&&o.start+o.length>n.start-.02)o.length=n.start-o.start-.03;}i=e;}}
    x.out=std::move(out);
}
// THEY PLAY TOGETHER: a chord a 16th beside the stroke of the bass or of the melody is neither with them nor an answer to them, it is a smudge. Place by place of the two-bar figure, and the same
// for the whole section so that a riff stays a riff, the hand puts its stroke on theirs. What falls on a beat does not move, nor does a stroke leave its bar, or land beside another of its own.
static void onTheirAccents(BandPlayer& x,const std::vector<std::vector<SoundingNote>>& others){
    if(x.out.empty())return;const auto stepOf=[](double b){return gridStep(b);};std::vector<std::set<long>> heard;
    for(const auto& line:others){std::set<long> on;for(const auto& n:line)if(n.from>=x.at-.1&&n.from<x.at+x.len-.1)on.insert(stepOf(n.from-x.at));if(on.size()>4&&(double)on.size()<x.len*2.5)heard.push_back(std::move(on));}   // (a running line is a texture, not an accent)
    if(heard.empty())return;std::array<std::vector<size_t>,32> figure;for(size_t i=0;i<x.out.size();++i){const long k=stepOf(x.out[i].start);if(k>=0)figure[(size_t)(k%32)].push_back(i);}
    std::array<bool,32> struck{};for(size_t q=0;q<32;++q)struck[q]=!figure[q].empty();
    const auto fits=[&](size_t q,int by){double sum=0;std::set<long> places;for(size_t i:figure[q])places.insert(stepOf(x.out[i].start));for(long k:places)for(const auto& on:heard)sum+=on.count(k+by)?1.:on.count(k+by-1)||on.count(k+by+1)?-.7:0.;return sum/(double)places.size();};
    for(size_t q=1;q<32;++q){if(!struck[q]||q%4==0)continue;const double stay=fits(q,0);int best=0;double most=stay+.45;
        for(int by:{-1,1}){const int to=(int)q+by;if(to/16!=(int)q/16||to<0||to>31||struck[(size_t)to]||(to+by>=0&&to+by<32&&struck[(size_t)(to+by)]))continue;const double there=fits(q,by);if(there>most){most=there;best=by;}}
        if(!best)continue;const size_t to=(size_t)((int)q+best);const double move=x.time((int)to%16)-x.time((int)q%16)+(double)((int)to/16-(int)q/16)*4.;for(size_t i:figure[q])x.out[i].start+=move;figure[to]=std::move(figure[q]);figure[q].clear();struck[to]=true;struck[q]=false;}
    std::stable_sort(x.out.begin(),x.out.end(),[](const Note& a,const Note& b){return a.start<b.start;});
    for(size_t i=0;i<x.out.size();++i)for(size_t j=i+1;j<x.out.size()&&x.out[j].start<x.out[i].start+x.out[i].length;++j)if(x.out[j].pitch==x.out[i].pitch&&x.out[j].start>x.out[i].start+.1){x.out[i].length=std::max(.1,x.out[j].start-x.out[i].start-.03);break;}
}
// A bass note struck off the beat lets go where a kick on all four falls: the two do not sound at once.
static void underKick(const Project& p,double at,std::vector<Note>& notes){
    std::vector<double> kicks;for(const auto& k:soundingNotes(p,4))kicks.push_back(k.from);std::sort(kicks.begin(),kicks.end());const auto struck=[&](double b){const auto k=std::lower_bound(kicks.begin(),kicks.end(),b-.06);return k!=kicks.end()&&*k<b+.06;};
    for(auto& n:notes){const double b=at+n.start,in=b-std::floor(b+1e-6);if(in<.05||in>.95)continue;const auto k=std::lower_bound(kicks.begin(),kicks.end(),b+.2);if(k==kicks.end()||*k>=b+n.length-1./32.||std::abs(*k-std::round(*k))>.06)continue;
        const double bar=std::floor(*k/4.+1e-6)*4.;if(struck(bar)&&struck(bar+1)&&struck(bar+2)&&struck(bar+3))n.length=std::max(.12,*k-b-.04);}
}
static bool leadIsHigh(const Project& p){if(!writtenByBand(p,leadTrack))return false;const auto& t=p.tracks[(size_t)leadTrack];double sum=0,all=0;int least=127;for(const auto& c:t.clips)for(const auto& n:c.notes){sum+=n.pitch;++all;least=std::min(least,n.pitch);}const int octave=t.engine.globalOctave*12;return all>0&&sum/all-octave>=71&&least-octave>=64;}
static bool bassIsHigh(const Project& p){double sum=0,all=0;if(writtenByBand(p,1))for(const auto& c:p.tracks[1].clips)if(jobOf(c)=='W')for(const auto& n:c.notes){sum+=n.pitch*n.length;all+=n.length;}return all>0&&sum/all>=44.5;}
// NOBODY LEANS ON A SEMITONE: a note held a semitone, or a ninth and two octaves of it, from what the others hold takes another tone of its chord, or is left out where its chord can do without.
static void clearOf(const Project& p,int ti,int si,double at,double len,std::vector<Note>& notes,std::initializer_list<int> others,bool whole){
    std::vector<SoundingNote> heard;for(int o:others)for(const auto& n:soundingNotes(p,o))if(n.to>at&&n.from<at+len)heard.push_back(n);if(heard.empty())return;std::stable_sort(heard.begin(),heard.end(),[](const SoundingNote& a,const SoundingNote& b){return a.from<b.from;});
    const auto h=activeHarmony(p,si);const auto leans=[&](double from,double to,int q){double sum=0;for(const auto& o:heard){if(o.from>=to)break;if(o.to<=from)continue;const int d=std::abs(o.pitch-q);if(whole?d%12==1:d==1||d==13)if(const double both=std::min(to,o.to)-std::max(from,o.from);both>=.2)sum+=both;}return sum;};
    std::vector<Note> kept;for(size_t i=0;i<notes.size();++i){auto n=notes[i];const double from=at+n.start,to=from+n.length;if(n.articulationKey||n.length<.3||leans(from,to,n.pitch)<.3){kept.push_back(n);continue;}
        const auto ch=chordAtBeat(h,from+.05);int beside=0;const auto taken=[&](int q){for(size_t j=0;j<notes.size();++j)if(j!=i&&notes[j].start<n.start+n.length-.02&&notes[j].start+notes[j].length>n.start+.02&&std::abs(notes[j].pitch-q)<2)return true;return false;};
        for(size_t j=0;j<notes.size();++j)beside+=j!=i&&std::abs(notes[j].start-n.start)<.1;int best=-1;
        for(int d:{-1,1,-2,2,-3,3,-4,4,-5,5})if(const int q=n.pitch+d;inChord(ch,pitchClass(q-ch.rootPc))&&!taken(q)&&leans(from,to,q)<.1){best=q;break;}
        if(best>0){n.pitch=best;kept.push_back(n);}else if(beside<2)kept.push_back(n);}
    notes=std::move(kept);
}
// SOMEBODY IS THERE. Every player may be silent, and now and then all of them were: the bass, the drums and one guitar for thirty-two bars. A bare groove is a place to breathe for eight bars (four if
// there is nothing at all over the bass); after that one of those who were waiting comes in with the plainest part he has, a chord held or struck and left, and goes as soon as the others are back.
// Read on the finished parts, section after section, so the same player comes in when his part is written again by itself. Techno lives on that emptiness; Electro takes twice the time.
static void somebodyThere(Project& p,const std::array<std::vector<double>,4>& loudness,const std::function<bool(int,int)>& mine){
    const auto g=styleOf(p);if(!p.settings.producer||g==Genre::techno||(int)p.tracks.size()<=leadTrack)return;const int most=g==Genre::electroHouse?4:2;const auto style=houseStyle(p.settings.genre);
    const auto plays=[&](int ti,int si,double from){const auto& t=p.tracks[(size_t)ti];if(t.mute||t.freeTimeline)return false;if(si>=(int)t.clips.size())return false;const auto& c=t.clips[(size_t)si];if(c.loopLength>0||c.audioOffset>=0)return true;
        return std::any_of(c.notes.begin(),c.notes.end(),[&](const Note& n){return !n.articulationKey&&n.start<from+15.9&&n.start+n.length>from+.3;});};
    for(int ti:{0,2,3,leadTrack})if(p.tracks[(size_t)ti].freeTimeline)return;
    int bare=0,empty=0;for(int si=0;si<(int)p.sections.size();++si){const auto& sec=p.sections[(size_t)si];if((sec.type!=Section::main&&sec.type!=Section::drop)||sec.bars<4){bare=empty=0;continue;}
        const int blocks=sec.bars/4;int from=-1;bool nobody=false;
        const auto comesIn=[&](int first,int end){
            const auto roll=mix(p.settings.seed^0x3c6ef372U^(std::uint32_t)si*0x9e3779b1U);static constexpr int waiting[][3]{{2,0,3},{0,2,3},{0,3,2},{2,3,0}};
            for(int ti:waiting[(roll>>4)%4]){auto& t=p.tracks[(size_t)ti];if(!writtenByBand(p,ti)||si>=(int)t.clips.size()||!mine(ti,si)||tuned(t)||(ti==2&&p.settings.stringsMode==0))continue;auto& c=t.clips[(size_t)si];if(!writable(c)||c.span>0||c.job<=0)continue;   // (a song from before the jobs stays as it was)
                bool silent=true;for(int k=first;k<end;++k)silent=silent&&!plays(ti,si,k*16.);if(!silent)continue;const double at=p.sectionStart(si),len=sec.bars*4.,in=first*16.,out=std::min(end*16.,len-std::min((double)sec.dropGap,len));
                char job=ti==2?'A':ti==3?jobIn(style.guitar,(roll>>7)%2?'A':'C'):jobIn(style.keys,(roll>>7)%3==0?'S':(roll>>7)%3==1?'H':'A');if(job=='-'||job=='W')job=ti==3?'C':'S';
                BandPlayer x{p,c,ti,si,at,len,lateBy(p,t,c),si<(int)loudness[(size_t)ti].size()&&loudness[(size_t)ti][(size_t)si]>0?std::clamp(loudness[(size_t)ti][(size_t)si]*.94,52.,86.):70.,activeHarmony(p,si),mix((c.motifSeed?c.motifSeed:p.settings.seed)^((std::uint32_t)ti*0x85ebca6bU)),{},{}};
                const auto r=mix(x.take^((std::uint32_t)job*0x2545f491U)^0x44U);if(ti==0)keysAtWork(x,job,r,soundingNotes(p,leadTrack),p.settings.genre);else if(ti==3)guitarAtWork(x,job,r,soundingNotes(p,leadTrack));else padAtWork(x,job,r);
                const int low=t.engine.rangeLow,high=std::min(t.engine.rangeHigh,ti==2?127:96);std::vector<Note> part;
                for(auto n:x.out){if(n.start<in-.05||n.start>=out-.05){if(n.start<in&&n.start+n.length>in+1.&&ti==2){n.length-=in-n.start;n.start=in;}else continue;}n.length=std::min(n.length,out-n.start);while(n.pitch>high&&n.pitch-12>=low)n.pitch-=12;while(n.pitch<low&&n.pitch+12<=high)n.pitch+=12;
                    if(p.settings.grooveEnabled){const int slot=((int)std::llround(n.start*4)%16+16)%16;n.start=std::max(0.,n.start+p.settings.grooveOffsets[(size_t)slot]);}part.push_back(n);}
                if(part.empty())continue;clearOf(p,ti,si,at,len,part,{leadTrack,0,3},true);if(part.empty())continue;
                c.notes.insert(c.notes.end(),part.begin(),part.end());inOrder(c.notes);tidyNotes(c,len);if(c.bandResult)c.bandResult=engineOutput(c.notes);return true;}
            return false;};
        for(int k=0;k<=blocks;++k){int there=2;if(k<blocks){there=0;for(int ti:{0,2,3,leadTrack})there+=plays(ti,si,k*16.);}
            bool wait=there<=1;if(wait){++bare;empty=there?0:empty+1;wait=bare<=most&&empty<=1;if(!wait&&from<0)from=k;if(!wait)nobody=nobody||!there;}
            if(!wait&&there<=1)continue;
            if(from>=0){const bool alone=nobody&&comesIn(from,k)&&k-from>2;if(alone)comesIn(from+2,k);else if(!nobody)comesIn(from,k);from=-1;nobody=false;bare=empty=0;}   // (where there was nobody, a second one follows after eight bars)
            if(there>1)bare=empty=0;}}
}
// Everybody at work, in the order they listen to each other: the melody, then the bass, the keys, the guitar, the pad. Only the takes this generation wrote.
static void bandJobs(Project& p,Scope scope,int track,int section,int lastClip,const std::set<std::pair<int,int>>& given,bool baritone,bool soprano,const std::array<std::vector<double>,4>& loudness){
    if((int)p.tracks.size()<=leadTrack)return;
    // (a bass line that lives above the lowest string's octave is a baritone: the whole song goes down)
    if(baritone&&writtenByBand(p,1)){auto& t=p.tracks[1];for(size_t ci=0;ci<t.clips.size();++ci)if(jobOf(t.clips[ci])=='W'&&!given.count({1,(int)ci})&&writable(t.clips[ci])&&editableTake(p,scope,track,section,1,(int)ci,lastClip)){int least=127;for(const auto& n:t.clips[ci].notes)least=std::min(least,n.pitch);if(least>=40)for(auto& n:t.clips[ci].notes)n.pitch-=12;else for(auto& n:t.clips[ci].notes)if(n.pitch>=48)n.pitch-=12;}}
    // THE BASS STANDS ON ITS NOTE: root and fifth in turn all the way through is the exercise of a method. Most fifths become the note before them, struck again, and some of them its octave; the
    // one that leads to another chord stays. By the place in two bars, so a line that returns is the same line. The tumbao lives on that fifth, and a bass that walks is meant to move.
    if(writtenByBand(p,1)&&p.settings.genre!=latinHouseGenre&&!isElectronicGenre(p.settings.genre))for(int ci=0;ci<(int)p.tracks[1].clips.size();++ci){auto& c=p.tracks[1].clips[(size_t)ci];if(jobOf(c)!='W'||c.job<=0||!playable(c)||c.span>0||given.count({1,ci})||!editableTake(p,scope,track,section,1,ci,lastClip))continue;
        const double at=p.clipStart(1,ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto h=activeHarmony(p,si);inOrder(c.notes);for(size_t k=1;k<c.notes.size();++k){auto& n=c.notes[k];const int before=c.notes[k-1].pitch,gap=std::abs(n.pitch-before);if(gap<5||gap==12||gap>19)continue;
            const auto ch=chordAtBeat(h,at+n.start+.03);if(pitchClass(n.pitch-ch.rootPc)==0||!hasTone(ch,before)||n.start-c.notes[k-1].start>1.6)continue;const auto next=chordAtBeat(h,at+n.start+1.03);if(next.rootPc!=ch.rootPc)continue;
            const auto roll=mix(p.settings.seed^0x2f6b9d3aU^(std::uint32_t)(gridStep(n.start)%32)*0x9e3779b1U)%100;if(roll<62)n.pitch=before;else if(roll<76&&before+12<=52)n.pitch=before+12;}}
    const auto theme=handOver(p);
    for(int ti:{leadTrack,1,0,3,2}){if(!writtenByBand(p,ti)||p.tracks[(size_t)ti].freeTimeline)continue;auto& t=p.tracks[(size_t)ti];const auto tune=ti==0||ti==3?soundingNotes(p,leadTrack):std::vector<SoundingNote>{};
        for(int ci=0;ci<(int)t.clips.size();++ci){auto& c=t.clips[(size_t)ci];if(jobOf(c)=='W'||!writable(c)||c.span>0||given.count({ti,ci})||!editableTake(p,scope,track,section,ti,ci,lastClip))continue;
            const double at=p.clipStart(ti,ci),len=p.clipLength(ti,ci);const int si=p.sectionAtBeat(at+.01);if(si<0)continue;const auto type=p.sections[(size_t)si].type;const char job=jobWith(p.settings,ti,type,jobOf(c));if(job=='W'||(job!='-'&&tuned(t)))continue;
            if(std::any_of(c.notes.begin(),c.notes.end(),[](const Note& n){return n.articulationKey;}))continue;
            if(ti==leadTrack){auto& notes=c.notes;const int bars=std::max(1,(int)std::lround(len/4));if(job>='a'&&soprano){for(auto& n:notes)n.pitch-=12;if(c.bandResult)c.bandResult=engineOutput(notes);}const char low=job;const char job=low>='a'?(char)(low-32):low;if(job=='W')continue;if(type==Section::breakdown||type==Section::buildup||notes.empty())continue;const auto bar=[](const Note& n){return (int)std::floor((n.start+.1)/4);};
                const auto leaves=[&](const Note& n){const int b=bar(n);return job=='-'||(job=='C'&&b%4>=2&&!(bars>=16&&b>=bars-2))||(job=='T'&&type!=Section::drop&&bars>=8&&b<bars/2-(bars>=16?1:0));};
                if(job=='-'||!std::all_of(notes.begin(),notes.end(),leaves))notes.erase(std::remove_if(notes.begin(),notes.end(),leaves),notes.end());   // (a melody that lives in those bars alone stays)
                if(job=='G'){inOrder(notes);std::vector<Note> held;for(const auto& n:notes){const long now=gridStep(n.start),was=held.empty()?-99:gridStep(held.back().start);if(!held.empty()&&((now%2&&n.length<.45)||now-was<3))continue;if(!held.empty()&&now-was<18)held.back().length=std::max(held.back().length,std::min(3.5,n.start-held.back().start-.06));held.push_back(n);}notes=std::move(held);
                    for(size_t k=1;k<notes.size();++k)if(notes[k].start-notes[k-1].start<=2.1)while(std::abs(notes[k].pitch-notes[k-1].pitch)>12)notes[k].pitch+=notes[k].pitch>notes[k-1].pitch?-12:12;}   // (what is left is still one phrase)
                if(c.bandResult)c.bandResult=engineOutput(c.notes);continue;}
            if(ti==2&&p.settings.stringsMode==0&&c.notes.empty())continue;   // (strings off: nobody calls them in)
            // what the arrangement had decided about this take stays: when it comes in, when it has gone, the stop before the drop
            double first=len,end=0;for(const auto& n:c.notes){first=std::min(first,n.start);end=std::max(end,n.start+n.length);}
            if(c.notes.empty()){if(type==Section::intro||type==Section::outro)continue;first=0;end=len;}
            const bool mixing=type==Section::intro||type==Section::outro;double in=mixing?std::floor(first/4+.03)*4:0;double out=len-std::min((double)p.sections[(size_t)si].dropGap,len);if(mixing)out=std::min(out,std::ceil(end/4-.05)*4);else if(len-end>=.9&&len-end<4.5)out=std::min(out,std::ceil(end-.05));
            BandPlayer x{p,c,ti,si,at,len,lateBy(p,t,c),ci<(int)loudness[(size_t)ti].size()&&loudness[(size_t)ti][(size_t)ci]>0?std::clamp(loudness[(size_t)ti][(size_t)ci],52.,96.):78.,activeHarmony(p,si),mix((c.motifSeed?c.motifSeed:p.settings.seed)^((std::uint32_t)ti*0x85ebca6bU)),{},{}};
            // A LONG SECTION GROWS BY SOMEBODY COMING IN: the pad and the guitar wait for its second half more often than not, and keys that were silent lay a chord there
            char now=job;const int bars=x.bars();const auto entry=mix(p.settings.seed^(0x428a2f98U+(std::uint32_t)si*0x9e3779b1U+(std::uint32_t)ti*0x71374491U));
            if(!mixing&&bars>=16&&type!=Section::breakdown){if((ti==2||ti==3)&&job!='-'&&entry%5<3)in=bars/2/4*16.;else if(ti==0&&job=='-'&&type==Section::main&&entry%3){now=jobIn(houseStyle(p.settings.genre).keys,'A');in=bars/2/4*16.;}}
            if(type==Section::drop&&bars>=8&&!c.notes.empty()&&first>=15.9)in=std::max(in,16.);   // (a climax that begins with the drums, the bass and the hook alone)
            if(type==Section::intro&&ti==0&&now=='R'&&first<4.)now='A';   // (a song that opens on its keys opens: nobody has asked anything yet)
            // (the same figure every time the section comes back; only the last drop, or another job, changes it)
            const auto r=mix(x.take^((std::uint32_t)job*0x2545f491U)^(type==Section::main?0x11U:type==Section::drop?0x22U:type==Section::breakdown?0x33U:type==Section::intro?0x11U:0x22U));
            if(now!='-'){if(ti==0)keysAtWork(x,now,r,tune,p.settings.genre);else if(ti==1)bassAtWork(x,job,r);else if(ti==3)guitarAtWork(x,job,r,tune);else padAtWork(x,job,r);asBusyAs(x,now,takeFeel(t.engine.density,c.feel[0],p.settings.density));if(x.out.empty())continue;
                if((ti==0||ti==3)&&type!=Section::breakdown&&std::strchr("FPOSBCLUR",now)){std::vector<std::vector<SoundingNote>> with{soundingNotes(p,1),soundingNotes(p,leadTrack)};if(ti==3)with.push_back(soundingNotes(p,0));onTheirAccents(x,with);}
                // (between the lowest and the highest note you have given the instrument)
                const int low=t.engine.rangeLow,high=std::min(t.engine.rangeHigh,ti==0||ti==3?96:127);for(auto& n:x.out){while(n.pitch>high&&n.pitch-12>=low)n.pitch-=12;while(n.pitch<low&&n.pitch+12<=high)n.pitch+=12;}
                if(ti==1&&type==Section::drop)for(auto& n:x.out)n.velocity=std::clamp((int)std::lround(n.velocity*1.15),1,112);   // (the line the lift announced arrives over it)
                if(ti==1){if((type==Section::main||type==Section::drop)&&bassLetsGo(p)&&bassBreathes(x.out,bars))inOrder(x.out);underKick(p,at,x.out);}
                if(t.engine.humanizeSeed&&!feelAtTheEnd(p,ti,c)){Clip felt;felt.notes=std::move(x.out);applyFeelSeed(felt,t.engine.humanizeSeed,takeFeel(t.engine.humanize,c.feel[2],p.settings.humanize));x.out=std::move(felt.notes);}
                if(p.settings.grooveEnabled)for(auto& n:x.out){const int slot=((int)std::llround(n.start*4)%16+16)%16;n.start=std::max(0.,n.start+p.settings.grooveOffsets[(size_t)slot]);n.velocity=std::clamp((int)std::lround(n.velocity*p.settings.grooveAccents[(size_t)slot]),1,127);}}
            if(type==Section::breakdown)for(auto& n:x.out)n.velocity=std::clamp((int)std::lround(n.velocity*(.93+.16*n.start/len)),1,120);   // (a break grows towards the return)
            std::vector<Note> kept;for(auto& n:x.out){if(n.start<in-.05||n.start>=out-.05)continue;n.start=std::max(n.start,in);n.length=std::min(n.length,out-n.start);kept.push_back(n);}
            // THE HAND THAT ANSWERS FOR THE MELODY: where the hook was given to it, it stops what it was doing and sings
            if(theme.track==ti&&theme.section==si){const auto sings=[](const Note& n){return n.start>=16.-.09&&n.start<20.-.09;};if(std::any_of(c.notes.begin(),c.notes.end(),sings)){
                kept.erase(std::remove_if(kept.begin(),kept.end(),sings),kept.end());for(auto& n:kept)if(n.start<16.)n.length=std::min(n.length,std::max(1./32.,16.-.05-n.start));for(const auto& n:c.notes)if(sings(n))kept.push_back(n);inOrder(kept);}}
            if(ti==0)clearOf(p,ti,si,at,len,kept,{leadTrack},true);else if(ti==3)clearOf(p,ti,si,at,len,kept,{leadTrack,0},true);else if(ti==2)clearOf(p,ti,si,at,len,kept,{leadTrack,0,3},true);
            c.notes=std::move(kept);tidyNotes(c,len);}
        // (and whoever plays his own part hears that the melody is sung an octave lower, and that the others have changed theirs)
        if((ti==0||ti==2||ti==3)&&!isElectronicGenre(p.settings.genre))for(int ci=0;ci<(int)t.clips.size();++ci){auto& c=t.clips[(size_t)ci];if(c.job<=0||jobWith(p.settings,ti,p.sections[(size_t)std::clamp(p.sectionAtBeat(p.clipStart(ti,ci)+.01),0,(int)p.sections.size()-1)].type,jobOf(c))!='W'||!writable(c)||c.span>0||given.count({ti,ci})||!editableTake(p,scope,track,section,ti,ci,lastClip))continue;
            const int si=p.sectionAtBeat(p.clipStart(ti,ci)+.01);if(si<0)continue;inOrder(c.notes);if(ti==0)clearOf(p,ti,si,p.clipStart(ti,ci),p.clipLength(ti,ci),c.notes,{leadTrack},false);else if(ti==3)clearOf(p,ti,si,p.clipStart(ti,ci),p.clipLength(ti,ci),c.notes,{leadTrack,0},false);else clearOf(p,ti,si,p.clipStart(ti,ci),p.clipLength(ti,ci),c.notes,{leadTrack,0,3},false);}}
    somebodyThere(p,loudness,[&](int ti,int ci){return !given.count({ti,ci})&&editableTake(p,scope,track,section,ti,ci,lastClip);});
    humanHand(p,[&](int ti,int ci){const auto& c=p.tracks[(size_t)ti].clips[(size_t)ci];return jobOf(c)!='W'&&!given.count({ti,ci})&&editableTake(p,scope,track,section,ti,ci,lastClip);},{0,3});   // (and the hands are somebody's: the same player the song has)
}
