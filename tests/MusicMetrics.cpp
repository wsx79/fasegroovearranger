// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
// The music, in numbers: how much each part plays, where it plays, what clashes and what repeats, on songs of every style. A change that takes a style out of these
// limits stops here instead of being heard later. The limits are wide around what the generator writes today: they catch a mistake, they do not judge taste.
#include "../Source/core/Project.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
using namespace fga;
namespace {
long failures=0;
void check(bool ok,const std::string& what){if(ok)return;if(++failures<=40)std::cerr<<"FAIL "<<what<<"\n";}
struct Hit {double at,end;int pitch,velocity;};
std::vector<Hit> hits(const Project& p,int track){std::vector<Hit> out;const auto& t=p.tracks[(size_t)track];for(size_t c=0;c<t.clips.size();++c){const double from=p.clipStart(track,(int)c);for(const auto& n:t.clips[c].notes)if(!n.articulationKey)out.push_back({from+n.start,from+n.start+n.length,n.pitch,n.velocity});}
    std::sort(out.begin(),out.end(),[](const Hit& a,const Hit& b){return a.at<b.at;});return out;}
template<class F> void together(const std::vector<Hit>& a,const std::vector<Hit>& b,F&& f){size_t first=0;for(const auto& x:a){while(first<b.size()&&b[first].at<x.at-16)++first;for(size_t i=first;i<b.size()&&b[i].at<x.end;++i)if(b[i].end>x.at)f(x,b[i],std::min(x.end,b[i].end)-std::max(x.at,b[i].at));}}
// notes per bar of the band (bass, piano, guitar, lead) and of the drums, as each style is written today. Since somebody hands out the parts (BandJobs.h) the band strikes over a quarter less than it did:
// in each section somebody holds, somebody answers and somebody is silent, where before all four played all the time.
constexpr double usual[numGenres][2]{{14.1,23},{14.7,32},{11.2,25.5},{19.9,26},{18.4,32},{17.9,21},{14.4,20.5},{10.3,31},{25.4,24},{13.8,23},{15.5,20},{11.6,21},{16.4,22},{8.3,24},{11.1,23},{18,31}};
struct Style {double band=0,drums=0,rubs=0,low=0,crowded=0,bars=0;int bassLow=127,bassHigh=0,leadLow=127,leadHigh=0,chordLow=127,chordHigh=0,sub=0;};
}
int main(int argc,char** argv){
    const int seeds=argc>1?std::atoi(argv[1]):6;std::cout<<"style           band/bar drums/bar  rubs/100bars  low/100bars  crowded%  bass     chords   lead\n";
    for(int genre=0;genre<numGenres;++genre){Style m;const auto name=std::string(genres()[(size_t)genre]);
        for(int s=1;s<=seeds;++s){auto p=newProject(genre);p.settings.randomAutomation=false;p.addPartTrack(1);p.addPartTrack(2);generate(p,Scope::song,0,0,(std::uint32_t)(s*15485863+genre*101));const auto where=name+", seed "+std::to_string(s);
            if(s==1){auto q=newProject(genre);q.settings.randomAutomation=false;q.addPartTrack(1);q.addPartTrack(2);generate(q,Scope::song,0,0,(std::uint32_t)(s*15485863+genre*101));check(midiFile(p)==midiFile(q),"the same seed writes the same song: "+where);}
            std::vector<std::vector<Hit>> parts;for(int t=0;t<(int)p.tracks.size();++t)parts.push_back(hits(p,t));const double bars=p.length()/4;m.bars+=bars;
            for(int t:{0,1,3,leadTrack})m.band+=(double)parts[(size_t)t].size();
            for(int t=4;t<leadTrack;++t)m.drums+=(double)parts[(size_t)t].size();
            for(int t:{0,3})together(parts[(size_t)t],parts[(size_t)leadTrack],[&](const Hit& a,const Hit& b,double shared){const int d=std::abs(a.pitch-b.pitch);m.rubs+=shared>.19&&(d==1||d==13);});
            for(int t:{0,3,leadTrack})together(parts[(size_t)t],parts[1],[&](const Hit& a,const Hit& b,double shared){m.low+=shared>.24&&a.pitch<b.pitch;});   // (a chord note under the bass)
            for(size_t t=trackCount;t<p.tracks.size();++t)if(p.tracks[t].part==1)together(parts[t],parts[1],[&](const Hit& a,const Hit& b,double shared){m.sub+=shared>.06&&a.pitch>b.pitch;});
            {std::vector<std::array<int,4>> busy((size_t)std::ceil(bars)+1);const int who[]{0,1,3,leadTrack};for(int k=0;k<4;++k){double before=-1;for(const auto& h:parts[(size_t)who[k]]){if(h.at-before<.1)continue;before=h.at;auto& b=busy[(size_t)(h.at/4)];++b[(size_t)k];}}   // (how often everybody runs in the same bar)
             for(const auto& b:busy)m.crowded+=std::count_if(b.begin(),b.end(),[](int n){return n>=10;})>=3;}
            const auto range=[&](int t,int& low,int& high){for(const auto& h:parts[(size_t)t]){low=std::min(low,h.pitch);high=std::max(high,h.pitch);}};range(1,m.bassLow,m.bassHigh);range(0,m.chordLow,m.chordHigh);range(3,m.chordLow,m.chordHigh);range(leadTrack,m.leadLow,m.leadHigh);
            for(size_t c=0;c<p.sections.size();++c)if(p.sections[c].type==Section::drop){std::array<bool,128> levels{};int beats=0,off=0;for(const auto& n:p.tracks[4].clips[c].notes){const double b=p.clipStart(4,(int)c)+n.start;if(b>=p.sectionStart((int)c+1)-4)continue;auto& seen=levels[(size_t)n.velocity];if(!seen)++(std::abs(b-std::round(b))<=.07?beats:off);seen=true;}
                check(beats<=1&&off<=2,"the kick keeps its level: "+where);}}   // (one on the beat; off the beat a push and a ghost)
        const double band=m.band/m.bars,drums=m.drums/m.bars,rubs=m.rubs*100/m.bars,low=m.low*100/m.bars,crowded=m.crowded*100/m.bars;char line[256];std::snprintf(line,sizeof line,"%-15s %7.1f %8.1f %11.2f %12.2f %10.2f   %3d-%-3d  %3d-%-3d  %3d-%-3d",name.substr(0,15).c_str(),band,drums,rubs,low,crowded,m.bassLow,m.bassHigh,m.chordLow,m.chordHigh,m.leadLow,m.leadHigh);std::cout<<line<<"\n";
        check(m.sub==0,"the sub never goes over the bass: "+name);
        const auto within=[](double v,double around){return v>=around*.65&&v<=around*1.45;};
        check(within(band,usual[genre][0])&&within(drums,usual[genre][1]),"as busy as the style is: "+name);
        check(rubs<=5,"semitones and minor ninths held against the lead are rare: "+name);check(low<=6,"the chords stay over the bass: "+name);check(crowded<=1,"the parts do not all run in sixteenths together: "+name);
        check(m.bassLow>=24&&m.bassHigh<=62&&m.chordLow>=34&&m.chordHigh<=98&&m.leadLow>=50&&m.leadHigh<=100,"every part in its register: "+name);
    }
    std::cout<<(failures?"FAILED ":"passed ")<<failures<<" failures\n";return failures?1:0;
}
