// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "ProjectIO.h"
#include "StudioIO.h"
#include "../ThirdParty/fasegroovedrums/Source/engine/Drums.h"
#include <cmath>
#include <set>
namespace fga {
namespace {
juce::var object(){return new juce::DynamicObject;}
void set(juce::var& o,const char* key,const juce::var& v){o.getDynamicObject()->setProperty(key,v);}
void set(juce::var& o,const char* key,const std::string& v){set(o,key,juce::var(juce::String::fromUTF8(v.c_str())));}
void set(juce::var& o,const char* key,const char* v){set(o,key,juce::var(v));}
double num(const juce::var& o,const char* key,double fallback){auto v=o.getProperty(key,fallback);if(!(v.isDouble()||v.isInt()||v.isInt64()))return fallback;double value=(double)v;return std::isfinite(value)?std::clamp(value,-1000000.,1000000.):fallback;}
std::uint32_t seedValue(const juce::var& v){if(!(v.isInt()||v.isInt64()||v.isDouble()))return 0;const double n=(double)v;return std::isfinite(n)?(std::uint32_t)std::clamp(n,0.,4294967295.):0;}
int boundedInteger(const juce::var& v){if(!(v.isInt()||v.isInt64()||v.isDouble()))return 0;const double n=(double)v;return std::isfinite(n)?(int)std::clamp(n,-1000000.,1000000.):0;}
int noteValue(const juce::var& v,int lo,int hi){if(!(v.isInt()||v.isInt64()||v.isDouble()))return lo;const double n=(double)v;return std::isfinite(n)?(int)std::clamp(std::round(n),(double)lo,(double)hi):lo;}
bool clipNumber(const juce::var& o,const char* key,double fallback,double& out){const auto v=o.getProperty(key,fallback);if(!(v.isDouble()||v.isInt()||v.isInt64())||!std::isfinite((double)v))return false;out=(double)v;return true;}
std::string str(const juce::var& o,const char* key,const char* fallback=""){return o.getProperty(key,fallback).toString().toStdString();}
juce::var engineJson(const EngineOptions& e){auto o=object();
    set(o,"pattern",e.pattern);set(o,"patternAuto",e.patternAuto);
    set(o,"riffSeed",(juce::int64)e.riffSeed);set(o,"humanizeSeed",(juce::int64)e.humanizeSeed);set(o,"pumpRate",e.pumpRate);set(o,"pumpSource",e.pumpSource);set(o,"pedalCC",e.pedalCC);
    set(o,"velocity",e.velocity);
    set(o,"grooveBars",e.grooveBars);
    set(o,"fillEvery",e.fillEvery);
    set(o,"fillStyle",e.fillStyle);
    set(o,"variationEvery",e.variationEvery);
    set(o,"centre",e.centre);
    set(o,"movement",e.movement);
    set(o,"strumDirection",e.strumDirection);
    set(o,"topLine",e.topLine);
    set(o,"approach",e.approach);
    set(o,"evolveBars",e.evolveBars);
    set(o,"humanizeStyle",e.humanizeStyle);
    set(o,"bassFeel",e.bassFeel);
    set(o,"rangeLow",e.rangeLow);
    set(o,"rangeHigh",e.rangeHigh);
    set(o,"midiNote",e.midiNote);set(o,"globalOctave",e.globalOctave);
    set(o,"swing",e.swing);
    set(o,"humanize",e.humanize);
    set(o,"density",e.density);
    set(o,"gate",e.gate);
    set(o,"strum",e.strum);
    set(o,"accent",e.accent);
    set(o,"tone",e.tone);
    set(o,"reverb",e.reverb);set(o,"chorus",e.chorus);set(o,"pump",e.pump);set(o,"pumpRelease",e.pumpRelease);
    set(o,"octaveTop",e.octaveTop);
    set(o,"realism",e.realism);
    set(o,"letRing",e.letRing);
    set(o,"roomForBand",e.roomForBand);
    set(o,"pushChanges",e.pushChanges);
    set(o,"afterFill",e.afterFill);
    set(o,"genreFeel",e.genreFeel);
    set(o,"bassSpace",e.bassSpace);
    {juce::Array<juce::var> values;for(auto v:e.segments)values.add(v);set(o,"segments",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneVolume)values.add(v);set(o,"laneVolume",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneLevel)values.add(v);set(o,"laneLevel",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneSwing)values.add(v);set(o,"laneSwing",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneShift)values.add(v);set(o,"laneShift",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneOctave)values.add(v);set(o,"laneOctave",values);}
    {juce::Array<juce::var> values;for(auto v:e.laneMute)values.add(v);set(o,"laneMute",values);}
    {juce::Array<juce::var> a;for(auto v:e.inversions)a.add((int)v);set(o,"inversions",a);}
    {juce::Array<juce::var> a;for(auto v:e.velocityOrder)a.add((int)v);set(o,"velocityOrder",a);}
    {juce::Array<juce::var> a;for(auto v:e.segmentLocked)a.add((int)v);set(o,"segmentLocked",a);}
    {juce::Array<juce::var> a;for(auto v:e.userRight)a.add((int)v);set(o,"userRight",a);}
    {juce::Array<juce::var> a;for(auto v:e.userLeft)a.add((int)v);set(o,"userLeft",a);}
    {juce::Array<juce::var> a;for(auto v:e.userVelRight)a.add((int)v);set(o,"userVelRight",a);}
    {juce::Array<juce::var> a;for(auto v:e.userVelLeft)a.add((int)v);set(o,"userVelLeft",a);}
    return o;
}
void readEngine(const juce::var& o,EngineOptions& e){
    e.riffSeed=seedValue(o.getProperty("riffSeed",0));e.humanizeSeed=seedValue(o.getProperty("humanizeSeed",0));e.pumpRate=(int)num(o,"pumpRate",0);e.pumpSource=(int)num(o,"pumpSource",0);e.pedalCC=(bool)o.getProperty("pedalCC",false);
    if(auto* a=o["inversions"].getArray())for(size_t i=0;i<e.inversions.size()&&i<(size_t)a->size();++i)e.inversions[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["velocityOrder"].getArray())for(size_t i=0;i<e.velocityOrder.size()&&i<(size_t)a->size();++i)e.velocityOrder[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["segmentLocked"].getArray())for(size_t i=0;i<e.segmentLocked.size()&&i<(size_t)a->size();++i)e.segmentLocked[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["userRight"].getArray())for(size_t i=0;i<e.userRight.size()&&i<(size_t)a->size();++i)e.userRight[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["userLeft"].getArray())for(size_t i=0;i<e.userLeft.size()&&i<(size_t)a->size();++i)e.userLeft[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["userVelRight"].getArray())for(size_t i=0;i<e.userVelRight.size()&&i<(size_t)a->size();++i)e.userVelRight[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["userVelLeft"].getArray())for(size_t i=0;i<e.userVelLeft.size()&&i<(size_t)a->size();++i)e.userVelLeft[i]=boundedInteger((*a)[(int)i]);
    e.pattern=(int)num(o,"pattern",e.pattern);e.patternAuto=(bool)o.getProperty("patternAuto",false);
    e.velocity=(int)num(o,"velocity",e.velocity);
    e.grooveBars=(int)num(o,"grooveBars",e.grooveBars);
    e.fillEvery=(int)num(o,"fillEvery",e.fillEvery);
    e.fillStyle=(int)num(o,"fillStyle",e.fillStyle);
    e.variationEvery=(int)num(o,"variationEvery",e.variationEvery);
    e.centre=(int)num(o,"centre",e.centre);
    e.movement=(int)num(o,"movement",e.movement);
    e.strumDirection=(int)num(o,"strumDirection",e.strumDirection);
    e.topLine=(int)num(o,"topLine",e.topLine);
    e.approach=(int)num(o,"approach",e.approach);
    e.evolveBars=(int)num(o,"evolveBars",e.evolveBars);
    e.humanizeStyle=(int)num(o,"humanizeStyle",e.humanizeStyle);
    e.bassFeel=(int)num(o,"bassFeel",e.bassFeel);
    e.rangeLow=(int)num(o,"rangeLow",e.rangeLow);
    e.rangeHigh=(int)num(o,"rangeHigh",e.rangeHigh);
    e.midiNote=(int)num(o,"midiNote",e.midiNote);e.globalOctave=(int)num(o,"globalOctave",0);
    e.swing=num(o,"swing",e.swing);
    e.humanize=num(o,"humanize",e.humanize);
    e.density=num(o,"density",e.density);
    e.gate=num(o,"gate",e.gate);
    e.strum=num(o,"strum",e.strum);
    e.accent=num(o,"accent",e.accent);
    e.tone=num(o,"tone",e.tone);
    e.reverb=num(o,"reverb",e.reverb);e.chorus=num(o,"chorus",e.chorus);e.pump=num(o,"pump",e.pump);e.pumpRelease=num(o,"pumpRelease",e.pumpRelease);
    e.octaveTop=(bool)o.getProperty("octaveTop",e.octaveTop);
    e.realism=(bool)o.getProperty("realism",e.realism);
    e.letRing=(bool)o.getProperty("letRing",e.letRing);
    e.roomForBand=(bool)o.getProperty("roomForBand",e.roomForBand);
    e.pushChanges=(bool)o.getProperty("pushChanges",e.pushChanges);
    e.afterFill=(bool)o.getProperty("afterFill",e.afterFill);
    e.genreFeel=(bool)o.getProperty("genreFeel",e.genreFeel);
    e.bassSpace=(bool)o.getProperty("bassSpace",e.bassSpace);
    if(auto* a=o["segments"].getArray())for(size_t i=0;i<e.segments.size()&&i<(size_t)a->size();++i)e.segments[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["laneVolume"].getArray())for(size_t i=0;i<e.laneVolume.size()&&i<(size_t)a->size();++i)e.laneVolume[i]=(double)(*a)[(int)i];
    if(auto* a=o["laneLevel"].getArray())for(size_t i=0;i<e.laneLevel.size()&&i<(size_t)a->size();++i)e.laneLevel[i]=(double)(*a)[(int)i];
    if(auto* a=o["laneSwing"].getArray())for(size_t i=0;i<e.laneSwing.size()&&i<(size_t)a->size();++i)e.laneSwing[i]=(double)(*a)[(int)i];
    if(auto* a=o["laneShift"].getArray())for(size_t i=0;i<e.laneShift.size()&&i<(size_t)a->size();++i)e.laneShift[i]=(double)(*a)[(int)i];
    if(auto* a=o["laneOctave"].getArray())for(size_t i=0;i<e.laneOctave.size()&&i<(size_t)a->size();++i)e.laneOctave[i]=boundedInteger((*a)[(int)i]);
    if(auto* a=o["laneMute"].getArray())for(size_t i=0;i<e.laneMute.size()&&i<(size_t)a->size();++i)e.laneMute[i]=(bool)(*a)[(int)i];
}

}
// An automation envelope as saved since the first volume lanes: {"enabled", "points": [[beat, value, curve]...]}.
static juce::var envelopeJson(const VolumeAutomation& v){
    auto o=object();set(o,"enabled",v.enabled);if(v.locked)set(o,"locked",true);juce::Array<juce::var> points;
    for(const auto& p:v.points){juce::Array<juce::var> point;point.add(p.beat);point.add(p.value);point.add(p.curve);points.add(point);}
    set(o,"points",points);return o;
}
static juce::Result readEnvelope(const juce::var& o,VolumeAutomation& v){
    v.enabled=(bool)o.getProperty("enabled",false);v.locked=(bool)o.getProperty("locked",false);
    if(auto* points=o["points"].getArray()){
        if(points->size()>16384)return juce::Result::fail("Too many volume automation points.");
        for(const auto& point:*points){
            if(!point.isArray()||point.size()!=3)return juce::Result::fail("Invalid volume automation point.");
            for(int k=0;k<3;++k)if(!(point[k].isDouble()||point[k].isInt()||point[k].isInt64())||!std::isfinite((double)point[k]))return juce::Result::fail("Invalid volume automation value.");
            v.points.push_back({(double)point[0],(double)point[1],(double)point[2]});
        }
    }
    return juce::Result::ok();
}
static juce::var parameterLanesJson(const Track& t){
    juce::Array<juce::var> lanes;
    for(const auto& lane:t.parameters){auto l=envelopeJson(lane.curve);set(l,"slot",lane.slot);set(l,"index",lane.index);set(l,"name",lane.name);if(!lane.parameterId.empty())set(l,"parameterId",lane.parameterId);if(lane.generatedTone)set(l,"generatedTone",true);lanes.add(l);}
    return lanes;
}
static juce::Result readParameterLanes(const juce::var& value,Track& t,bool rack=false){
    auto* lanes=value.getArray();if(!lanes||lanes->size()>maxParameterLanes)return juce::Result::fail("Invalid plugin automation.");
    for(const auto& l:*lanes){
        if(!l.isObject())return juce::Result::fail("Invalid plugin automation lane.");
        ParameterAutomation lane;const double slot=num(l,"slot",0),index=num(l,"index",-1);
        if(slot<(rack?1:-1)||slot>maxTrackEffects||std::floor(slot)!=slot||index<(rack?0:-1)||std::floor(index)!=index)return juce::Result::fail("Invalid automation target.");
        lane.slot=(int)slot;lane.index=(int)index;lane.name=str(l,"name");lane.parameterId=str(l,"parameterId");
        if(l.hasProperty("generatedTone")&&!l["generatedTone"].isBool())return juce::Result::fail("Invalid generated automation flag.");
        lane.generatedTone=(bool)l.getProperty("generatedTone",false);
        if(lane.generatedTone&&(rack||t.kind!=0||lane.slot!=-1||lane.index!=0))return juce::Result::fail("Invalid generated automation target.");
        if(auto r=readEnvelope(l,lane.curve);r.failed())return r;
        t.parameters.push_back(std::move(lane));
    }
    return juce::Result::ok();
}
static void writeNoteFlags(juce::var& object,const char* key,const std::vector<Note>& notes,bool articulation){
    juce::Array<juce::var> flags;for(size_t i=0;i<notes.size();++i)if(articulation?notes[i].articulationKey:notes[i].reverse)flags.add((int)i);
    if(!flags.isEmpty())set(object,key,flags);
}
static juce::Result readNoteFlags(const juce::var& object,const char* key,std::vector<Note>& notes,bool articulation){
    if(!object.hasProperty(key))return juce::Result::ok();
    const auto* flags=object[key].getArray();if(!flags||flags->size()>(int)notes.size())return juce::Result::fail("Invalid note flags.");
    for(const auto& value:*flags){if(!value.isInt()||(int)value<0||(int)value>=(int)notes.size())return juce::Result::fail("Invalid note flag index.");auto& n=notes[(size_t)(int)value];if(articulation)n.articulationKey=true;else n.reverse=true;}
    return juce::Result::ok();
}
namespace {
bool currentEffectHost(const Project& project){
    auto needs=[](const Track& rack){for(const auto& fx:rack.effects){if(fx.path=="fga:native-reverb"||fx.path=="fga:native-delay")return true;if(fx.path=="fga:native-compressor")if(auto xml=juce::XmlDocument::parse(juce::String(fx.pluginId)))if(xml->getStringAttribute("version").getDoubleValue()>=2)return true;}return false;};
    if(needs(project.masterEffects))return true;for(const auto& track:project.tracks)if(needs(track))return true;return false;
}
juce::var returnChainJson(const Track& rack){
    juce::Array<juce::var> chain;
    for(const auto& e:rack.effects){auto fx=object();set(fx,"slot",e.slot);set(fx,"name",e.name);set(fx,"pluginName",e.pluginName);set(fx,"path",e.path);set(fx,"pluginId",e.pluginId);set(fx,"state",e.state);set(fx,"bypassed",e.bypassed);chain.add(fx);}
    return chain;
}
juce::Result readReturnChain(const juce::var& value,Track& rack){
    auto* chain=value.getArray();if(!chain||chain->size()>maxTrackEffects)return juce::Result::fail("Invalid return effect chain.");
    rack.effects.clear();
    for(const auto& fx:*chain){const double slot=num(fx,"slot",0);if(!fx.isObject()||!std::isfinite(slot)||slot<1||slot>maxTrackEffects||std::floor(slot)!=slot||rack.effect((int)slot))return juce::Result::fail("Invalid return effect slot.");EffectSlot e;e.slot=(int)slot;e.name=str(fx,"name");e.pluginName=str(fx,"pluginName");e.path=str(fx,"path");e.pluginId=str(fx,"pluginId");e.state=str(fx,"state");e.bypassed=(bool)fx["bypassed"];if(e.path.empty()&&e.pluginId.empty())return juce::Result::fail("Missing return effect identifier.");rack.effects.push_back(std::move(e));}
    return juce::Result::ok();
}
}
static juce::var harmonyJson(const SectionHarmony& h){
    auto v=object();set(v,"key",h.key);set(v,"scale",h.scale);set(v,"count",h.chordCount);set(v,"steps",h.chordSteps);if(h.automatic)set(v,"automatic",true);
    juce::Array<juce::var> d,f,m;for(int i=0;i<8;++i){d.add(h.degrees[(size_t)i]);f.add(h.freeChords[(size_t)i]);m.add(h.manualChords[(size_t)i]);}set(v,"degrees",d);set(v,"free",f);set(v,"manual",m);return v;
}
static juce::Result readHarmony(const juce::var& h,SectionHarmony& v){
    if(!h.isObject())return juce::Result::fail("Invalid section harmony");v.enabled=true;v.automatic=(bool)h.getProperty("automatic",false);v.key=(int)num(h,"key",-1);v.scale=(int)num(h,"scale",-1);v.chordCount=(int)num(h,"count",4);v.chordSteps=(int)num(h,"steps",16);if(v.key< -1||v.key>11||v.scale< -1||v.scale>12||v.chordCount<1||v.chordCount>8||v.chordSteps<8||v.chordSteps>64)return juce::Result::fail("Invalid section harmony range");for(int i=0;i<8;++i){if(!h["degrees"].isArray()||h["degrees"].size()!=8||!h["free"].isArray()||h["free"].size()!=8||!h["manual"].isArray()||h["manual"].size()!=8)return juce::Result::fail("Invalid section chord arrays");v.degrees[(size_t)i]=(int)h["degrees"][i];v.freeChords[(size_t)i]=(int)h["free"][i];v.manualChords[(size_t)i]=(bool)h["manual"][i];if(v.degrees[(size_t)i]<0||v.degrees[(size_t)i]>6||v.freeChords[(size_t)i]< -1||v.freeChords[(size_t)i]>35)return juce::Result::fail("Invalid section chord");}
    return juce::Result::ok();
}
juce::var projectJson(const Project& p){
    auto o=object();set(o,"format","fase-groove-arranger");set(o,"version",std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return !t.effects.empty()||t.instrumentState.rfind(hostedStatePrefix,0)==0||t.parameters.size()>8||std::any_of(t.parameters.begin(),t.parameters.end(),[](const auto& l){return l.slot<0;});})?4:extendedProject(p)?3:std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return t.freeTimeline;})?2:1);set(o,"name",p.name);set(o,"drumPatternCount",(int)fgd::drumPatterns().size());if(p.settings.grooveEnabled){auto g=object();juce::Array<juce::var> offsets,accents;for(int i=0;i<16;++i){offsets.add(p.settings.grooveOffsets[(size_t)i]);accents.add(p.settings.grooveAccents[(size_t)i]);}set(g,"offsets",offsets);set(g,"accents",accents);set(o,"groove",g);}
    auto s=object();const auto& c=p.settings;
    set(s,"genre",c.genre);set(s,"key",c.key);set(s,"scale",c.scale);set(s,"extension",c.extension);set(s,"voicing",c.voicing);
    set(s,"bpm",c.bpm);set(s,"swing",c.swing);set(s,"density",c.density);set(s,"humanize",c.humanize);set(s,"seed",(juce::int64)c.seed);
    set(s,"guitarLead",c.guitarLead);if(!c.producer)set(s,"producer",false);if(c.vocalsPresent)set(s,"vocalsPresent",true);if(c.vocalPhrase)set(s,"vocalPhrase",c.vocalPhrase);if(!c.vocalBars.empty()){std::string bars;for(auto b:c.vocalBars)bars+=b?'1':'0';set(s,"vocalBars",juce::String(bars));}set(s,"randomAutomation",c.randomAutomation);if(c.freeTempo)set(s,"freeTempo",true);
    set(s,"bassMode",c.bassMode);set(s,"stringsMode",c.stringsMode);set(s,"chordCount",c.chordCount);set(s,"chordSteps",c.chordSteps);
    if(c.variation!=2)set(s,"variation",c.variation);if(!c.partsClear)set(s,"partsClear",false);if(c.variationOf!=std::array<int,3>{-1,-1,-1}){juce::Array<juce::var> groups;for(int v:c.variationOf)groups.add(v);set(s,"variationOf",groups);}if(c.keepForm)set(s,"keepForm",true);if(c.targetEnabled&&c.targetSeconds>0)set(s,"targetSeconds",c.targetSeconds);if(std::abs(c.targetToleranceSeconds-5.)>1e-9)set(s,"targetToleranceSeconds",c.targetToleranceSeconds);
    juce::Array<juce::var> degrees,free,manual;for(int v:c.degrees)degrees.add(v);for(int v:c.freeChords)free.add(v);set(s,"degrees",degrees);set(s,"freeChords",free);for(bool v:c.manualChords)manual.add(v);set(s,"manualChords",manual);set(o,"settings",s);
    if(extendedProject(p))set(o,"buses",busesJson(p.buses));set(o,"masterGain",p.masterGain);if(!p.masterAutomation.isDefault())set(o,"masterAutomation",envelopeJson(p.masterAutomation));if(!p.tempoAutomation.isDefault())set(o,"tempoAutomation",envelopeJson(p.tempoAutomation));
    if(p.settings.vocalsPresent&&!p.unsungLead.empty()){juce::Array<juce::var> drops;for(const auto& d:p.unsungLead){juce::var x(new juce::DynamicObject());set(x,"section",d.section);set(x,"bars",d.bars);juce::Array<juce::var> notes;for(const auto& n:d.notes){juce::Array<juce::var> data;data.add(n.start);data.add(n.length);data.add(n.pitch);data.add(n.velocity);notes.add(data);}set(x,"notes",notes);drops.add(x);}set(o,"unsungLead",drops);}
    if(!p.aiRequests.empty()){juce::Array<juce::var> asked;for(const auto& q:p.aiRequests){auto x=object();set(x,"when",q.when);set(x,"service",q.service);set(x,"model",q.model);set(x,"prompt",q.prompt);asked.add(x);}set(o,"aiRequests",asked);}
    set(o,"loop",p.loop);set(o,"loopStart",p.loopStart);set(o,"loopEnd",p.loopEnd);
    juce::Array<juce::var> sections,tracks;
    for(const auto& section:p.sections){auto a=object();set(a,"type",(int)section.type);set(a,"bars",section.bars);set(a,"name",section.name);const auto& h=section.harmony;if(h.enabled)set(a,"harmony",harmonyJson(h));if(section.own){auto v=object();if(section.own->written.enabled)set(v,"written",harmonyJson(section.own->written));if(section.own->heard.enabled)set(v,"heard",harmonyJson(section.own->heard));set(a,"ownHarmony",v);}set(a,"preDropSilence",section.preDropSilence);if(section.energy>=0)set(a,"energy",section.energy);if(section.dropGap>0)set(a,"dropGap",section.dropGap);set(a,"snareRoll",section.snareRoll);set(a,"reverseCrash",section.reverseCrash);sections.add(a);}set(o,"sections",sections);
    for(const auto& t:p.tracks){auto a=object();set(a,"name",t.name);set(a,"kind",t.kind);set(a,"gain",t.gain);set(a,"pan",t.pan);set(a,"mute",t.mute);set(a,"solo",t.solo);set(a,"locked",t.locked);set(a,"sound",t.sound);set(a,"sampleRoot",t.sampleRoot);
        if(!(t.eq==EqSettings{})){
            auto q=object();set(q,"highPass",t.eq.highPass);set(q,"low",t.eq.low);set(q,"mid",t.eq.mid);set(q,"high",t.eq.high);
            if(t.eq.lowFreq!=120)set(q,"lowFreq",t.eq.lowFreq);if(t.eq.midFreq!=1000)set(q,"midFreq",t.eq.midFreq);if(t.eq.highFreq!=6000)set(q,"highFreq",t.eq.highFreq);if(std::abs(t.eq.midQ-0.707)>1e-4)set(q,"midQ",t.eq.midQ);
            if(!t.eq.bands.empty()){
                juce::Array<juce::var> bandList;
                for(const auto& b:t.eq.bands){
                    auto bObj=object();set(bObj,"enabled",b.enabled);set(bObj,"type",b.type);set(bObj,"freq",b.freq);set(bObj,"gain",b.gain);set(bObj,"q",b.q);
                    bandList.add(bObj);
                }
                set(q,"bands",bandList);
            }
            // Old readers keep a bypassed curve silent; new readers also retain it.
            set(a,t.eq.enabled?"eq":"eqBypassed",q);
        }if(!t.sampler.isDefault())set(a,"sampler",samplerJson(t.sampler));if(!t.sampleHash.empty())set(a,"sampleHash",t.sampleHash);if(t.group>=0)set(a,"group",t.group);if(t.sends[0]!=0||t.sends[1]!=0){juce::Array<juce::var> sends;for(auto v:t.sends)sends.add(v);set(a,"sends",sends);}
        if(t.vocalChops)set(a,"vocalChops",true);if(t.part>0){set(a,"part",t.part);set(a,"partId",t.partId);}if(t.articulation>0)set(a,"articulation",t.articulation);set(a,"engine",engineJson(t.engine));if(t.freeTimeline)set(a,"freeTimeline",true);
        set(a,"volumeAutomation",envelopeJson(t.volume));
        // Pan and plugin automation are written only when used: older projects save as before.
        if(!t.panAutomation.isDefault())set(a,"panAutomation",envelopeJson(t.panAutomation));
        if(!t.parameters.empty())set(a,"parameterAutomation",parameterLanesJson(t));
        set(a,"instrument",t.instrument);set(a,"instrumentPath",t.instrumentPath);if(t.audioBpm>0){set(a,"audioBpm",t.audioBpm);set(a,"audioBpmConfidence",t.audioBpmConfidence);}if(t.audioKey>=0){set(a,"audioKey",t.audioKey);set(a,"audioMinor",t.audioMinor);set(a,"audioKeyConfidence",t.audioKeyConfidence);}set(a,"instrumentId",t.instrumentId);set(a,"instrumentState",t.instrumentState);
        if(!t.effects.empty()){juce::Array<juce::var> effects;for(const auto& e:t.effects){auto fx=object();set(fx,"slot",e.slot);set(fx,"name",e.name);set(fx,"pluginName",e.pluginName);set(fx,"path",e.path);set(fx,"pluginId",e.pluginId);set(fx,"state",e.state);set(fx,"bypassed",e.bypassed);effects.add(fx);}set(a,"effects",effects);}
        juce::Array<juce::var> clips;for(const auto& clip:t.clips){auto b=object();set(b,"seed",(juce::int64)clip.seed);if(clip.stringsStyleAtGeneration>=0)set(b,"stringsStyle",clip.stringsStyleAtGeneration);if(clip.motifSeed)set(b,"motifSeed",(juce::int64)clip.motifSeed);if(clip.bandSource&&clip.bandResult){set(b,"shapedFrom",juce::String::toHexString((juce::int64)clip.bandSource));set(b,"shapedInto",juce::String::toHexString((juce::int64)clip.bandResult));}if(clip.stands)set(b,"stands",true);if(clip.job>0)set(b,"job",clip.job);else if(clip.job<0)set(b,"job",-1);if(clip.feelWritten>=0)set(b,"feelWritten",clip.feelWritten);if(clip.made)set(b,"made",juce::String::toHexString((juce::int64)clip.made));
            if(clip.own.shown){auto own=object();set(own,"shown",juce::String::toHexString((juce::int64)clip.own.shown));if(clip.own.feel>=0)set(own,"feel",clip.own.feel);juce::Array<juce::var> written;for(const auto& n:clip.own.notes){juce::Array<juce::var> data;data.add(n.start);data.add(n.length);data.add(n.pitch);data.add(n.velocity);data.add(n.lane);written.add(data);}set(own,"notes",written);writeNoteFlags(own,"reverseNotes",clip.own.notes,false);writeNoteFlags(own,"articulationKeys",clip.own.notes,true);if(!clip.own.bend.isDefault())set(own,"bend",envelopeJson(clip.own.bend));set(b,"own",own);}
            set(b,"locked",clip.locked);if(!clip.name.empty())set(b,"name",clip.name);if(t.freeTimeline){set(b,"position",clip.position);set(b,"role",clip.role);}if(clip.span>0)set(b,"span",clip.span);
            writeNoteFlags(b,"reverseNotes",clip.notes,false);writeNoteFlags(b,"articulationKeys",clip.notes,true);if(clip.clipFadeIn>0)set(b,"clipFadeIn",clip.clipFadeIn);if(clip.clipFadeOut>0)set(b,"clipFadeOut",clip.clipFadeOut);juce::Array<juce::var> expression;for(const auto& lane:clip.expression)expression.add(envelopeJson(lane));if(std::any_of(clip.expression.begin(),clip.expression.end(),[](const auto& lane){return !lane.isDefault();}))set(b,"expression",expression);
            if(clip.audioOffset>=0){set(b,"audioOffset",clip.audioOffset);set(b,"audioDuration",clip.audioDuration);}
            if(clip.loopPhase!=0)set(b,"loopPhase",clip.loopPhase);
            if(std::any_of(clip.feel.begin(),clip.feel.end(),[](double f){return f>=0;})){juce::Array<juce::var> feel;for(auto f:clip.feel)feel.add(f);set(b,"takeFeel",feel);}
            if(clip.loopLength>0){set(b,"loopLength",clip.loopLength);juce::Array<juce::var> source;for(const auto& n:clip.loopSource){juce::Array<juce::var> data;data.add(n.start);data.add(n.length);data.add(n.pitch);data.add(n.velocity);data.add(n.lane);source.add(data);}set(b,"loopSource",source);writeNoteFlags(b,"reverseLoopNotes",clip.loopSource,false);writeNoteFlags(b,"articulationLoopKeys",clip.loopSource,true);}juce::Array<juce::var> notes;
            for(const auto& n:clip.notes){juce::Array<juce::var> data;data.add(n.start);data.add(n.length);data.add(n.pitch);data.add(n.velocity);data.add(n.lane);notes.add(data);}set(b,"notes",notes);clips.add(b);}set(a,"clips",clips);tracks.add(a);
    }set(o,"tracks",tracks);
    if(!p.masterEffects.eq.bands.empty()){auto q=object();juce::Array<juce::var> list;for(const auto& b:p.masterEffects.eq.bands){auto band=object();set(band,"enabled",b.enabled);set(band,"type",b.type);set(band,"freq",b.freq);set(band,"gain",b.gain);set(band,"q",b.q);list.add(band);}set(q,"bands",list);set(o,p.masterEffects.eq.enabled?"masterEq":"masterEqBypassed",q);}
    if(!p.masterEffects.effects.empty()){juce::Array<juce::var> effects;for(const auto& e:p.masterEffects.effects){auto fx=object();set(fx,"slot",e.slot);set(fx,"name",e.name);set(fx,"pluginName",e.pluginName);set(fx,"path",e.path);set(fx,"pluginId",e.pluginId);set(fx,"state",e.state);set(fx,"bypassed",e.bypassed);effects.add(fx);}set(o,"masterEffects",effects);set(o,"version",4);}
    const bool takeMetadata=std::any_of(p.tracks.begin(),p.tracks.end(),[](const Track& t){return std::any_of(t.clips.begin(),t.clips.end(),[](const Clip& c){return c.audioOffset>=0||c.loopPhase!=0||c.span>512||c.loopLength>512||std::any_of(c.feel.begin(),c.feel.end(),[](double f){return f>=0;});});});
    if(takeMetadata)set(o,"version",5);
    const bool extended=!p.masterEffects.eq.bands.empty()||!p.tempoAutomation.isDefault()||std::any_of(p.sections.begin(),p.sections.end(),[](const auto& s){return s.harmony.enabled||s.preDropSilence||s.snareRoll||s.reverseCrash;})||std::any_of(p.buses.begin(),p.buses.end(),[](const auto& b){return b.sidechainAmount>0;})||std::any_of(p.tracks.begin(),p.tracks.end(),[](const auto& t){return t.part>0||t.articulation>0||!(t.eq==EqSettings{})||std::any_of(t.clips.begin(),t.clips.end(),[](const auto& c){return std::any_of(c.notes.begin(),c.notes.end(),[](const auto& n){return n.reverse||n.articulationKey;})||c.clipFadeIn>0||c.clipFadeOut>0||std::any_of(c.expression.begin(),c.expression.end(),[](const auto& l){return !l.isDefault();});});});if(extended||p.settings.grooveEnabled)set(o,"version",6);
    if(p.returnChains){juce::Array<juce::var> chains;for(const auto& rack:p.returnEffects)chains.add(returnChainJson(rack));set(o,"returnChains",chains);set(o,"version",7);}
    if(currentEffectHost(p)){set(o,"effectRouting",true);set(o,"version",7);}
    if(!p.masterEffects.parameters.empty()||!p.returnEffects[0].parameters.empty()||!p.returnEffects[1].parameters.empty()){
        auto racks=object();set(racks,"master",parameterLanesJson(p.masterEffects));juce::Array<juce::var> returns;
        for(const auto& rack:p.returnEffects)returns.add(parameterLanesJson(rack));set(racks,"returns",returns);set(o,"rackAutomation",racks);set(o,"effectRouting",true);set(o,"version",7);
    }
    return o;
}
juce::Result projectFromJson(const juce::var& o,Project& result){
    if(!o.isObject()||o["format"].toString()!="fase-groove-arranger"||(boundedInteger(o["version"])!=1&&boundedInteger(o["version"])!=2&&boundedInteger(o["version"])!=3&&boundedInteger(o["version"])!=4&&boundedInteger(o["version"])!=5&&boundedInteger(o["version"])!=6&&boundedInteger(o["version"])!=7))return juce::Result::fail("Unsupported project format.");
    auto* sections=o["sections"].getArray();auto* tracks=o["tracks"].getArray();
    if(!sections||sections->isEmpty()||sections->size()>64||!tracks||(tracks->size()<1||tracks->size()>maxTracks))return juce::Result::fail(juce::String::fromUTF8("Struttura del progetto non valida (1–32 tracce, 1–64 sezioni)."));
    Project p;p.name=str(o,"name","Untitled groove");auto& s=p.settings;const auto j=o["settings"];
    s.genre=(int)num(j,"genre",1);s.key=(int)num(j,"key",9);s.scale=(int)num(j,"scale",1);s.extension=(int)num(j,"extension",2);s.voicing=(int)num(j,"voicing",0);
    s.bpm=num(j,"bpm",122);s.swing=num(j,"swing",.2);s.density=num(j,"density",.55);s.humanize=num(j,"humanize",.2);s.seed=seedValue(j.getProperty("seed",1979));
    s.chordSteps=(int)num(j,"chordSteps",16);s.guitarLead=(bool)j.getProperty("guitarLead",false);s.producer=(bool)j.getProperty("producer",true);s.vocalsPresent=(bool)j.getProperty("vocalsPresent",false);s.vocalPhrase=std::clamp((int)num(j,"vocalPhrase",0),0,4);{const auto bars=j.getProperty("vocalBars",juce::var()).toString();s.vocalBars.clear();for(int i=0;i<std::min(bars.length(),4096);++i)s.vocalBars.push_back(bars[i]=='1'?1:0);}if(s.vocalPhrase==3&&s.vocalBars.empty())s.vocalPhrase=0;s.randomAutomation=(bool)j.getProperty("randomAutomation",false);s.freeTempo=(bool)j.getProperty("freeTempo",false);
    s.bassMode=(int)num(j,"bassMode",3);s.stringsMode=(int)num(j,"stringsMode",1);s.chordCount=(int)num(j,"chordCount",4);
    s.variation=std::clamp((int)num(j,"variation",2),0,4);s.partsClear=(bool)j.getProperty("partsClear",true);if(const auto* groups=j["variationOf"].getArray())for(int g=0;g<std::min(3,groups->size());++g)s.variationOf[(size_t)g]=std::clamp((int)(*groups)[g],-1,4);s.keepForm=(bool)j.getProperty("keepForm",false);
    if(j.hasProperty("targetSeconds")){const double target=num(j,"targetSeconds",0);if(!std::isfinite(target)||target<=0||target>24*3600)return juce::Result::fail("Invalid target duration.");s.targetEnabled=true;s.targetSeconds=target;}
    if(j.hasProperty("targetToleranceSeconds")){const double tol=num(j,"targetToleranceSeconds",5);if(!std::isfinite(tol)||tol<0||tol>600)return juce::Result::fail("Invalid target tolerance.");s.targetToleranceSeconds=tol;}
    for(int i=0;i<8;++i){if(j["degrees"].isArray()&&j["degrees"].size()>i)s.degrees[(size_t)i]=boundedInteger(j["degrees"][i]);if(j["freeChords"].isArray()&&j["freeChords"].size()>i)s.freeChords[(size_t)i]=boundedInteger(j["freeChords"][i]);}
    if(j.hasProperty("manualChords")){
        auto* manual=j["manualChords"].getArray();if(!manual||manual->size()!=8)return juce::Result::fail("Invalid manual chord mask.");
        for(int i=0;i<8;++i){if(!(*manual)[i].isBool())return juce::Result::fail("Invalid manual chord mask.");s.manualChords[(size_t)i]=(bool)(*manual)[i];}
    }else for(size_t i=0;i<s.manualChords.size();++i)s.manualChords[i]=s.freeChords[i]>=0; // unknown legacy provenance: retain user overrides
    if(o.hasProperty("groove")){const auto g=o["groove"];if(!g["offsets"].isArray()||g["offsets"].size()!=16||!g["accents"].isArray()||g["accents"].size()!=16)return juce::Result::fail("Invalid groove template");s.grooveEnabled=true;for(int i=0;i<16;++i){const double a=(double)g["offsets"][i],b=(double)g["accents"][i];if(!std::isfinite(a)||!std::isfinite(b)||std::abs(a)>.125||b<.1||b>1.5)return juce::Result::fail("Invalid groove timing/accent");s.grooveOffsets[(size_t)i]=a;s.grooveAccents[(size_t)i]=b;}}
    if(auto r=readBuses(o["buses"],p.buses);r.failed())return r;
    p.returnChains=o.hasProperty("returnChains");
    if(p.returnChains){auto* chains=o["returnChains"].getArray();if(boundedInteger(o["version"])!=7||!chains||chains->size()!=2)return juce::Result::fail("Invalid return chains.");for(int b=0;b<2;++b)if(auto r=readReturnChain((*chains)[b],p.returnEffects[(size_t)b]);r.failed())return r;}
    else if(boundedInteger(o["version"])==7&&(!o["effectRouting"].isBool()||!(bool)o["effectRouting"]))return juce::Result::fail("Missing effect routing feature marker.");
    p.masterEffects.effects.clear();p.masterEffects.eq={};
    if(o.hasProperty("masterEq")||o.hasProperty("masterEqBypassed")){const bool enabled=o.hasProperty("masterEq");if(auto* list=o[enabled?"masterEq":"masterEqBypassed"]["bands"].getArray()){if(list->size()>16)return juce::Result::fail("Invalid master EQ.");for(const auto& bv:*list){if(!bv.isObject())return juce::Result::fail("Invalid master EQ.");EqBand b;b.enabled=(bool)bv.getProperty("enabled",true);b.type=(int)num(bv,"type",0);b.freq=num(bv,"freq",1000.0);b.gain=num(bv,"gain",0.0);b.q=num(bv,"q",0.707);b.normalise();p.masterEffects.eq.bands.push_back(b);}p.masterEffects.eq.enabled=enabled&&!p.masterEffects.eq.bands.empty();p.masterEffects.eq.syncLegacyFromBands();}}
    if(o.hasProperty("masterEffects")){auto* effects=o["masterEffects"].getArray();if(!effects||effects->size()>maxTrackEffects)return juce::Result::fail("Invalid master effect chain.");
        for(const auto& fx:*effects){const double slot=num(fx,"slot",0);if(!fx.isObject()||slot<1||slot>maxTrackEffects||std::floor(slot)!=slot||p.masterEffects.effect((int)slot))return juce::Result::fail("Invalid master effect slot.");EffectSlot e;e.slot=(int)slot;e.name=str(fx,"name");e.pluginName=str(fx,"pluginName");e.path=str(fx,"path");e.pluginId=str(fx,"pluginId");e.state=str(fx,"state");e.bypassed=(bool)fx["bypassed"];if(e.path.empty()&&e.pluginId.empty())return juce::Result::fail("Missing master effect identifier.");p.masterEffects.effects.push_back(std::move(e));}}
    if(o.hasProperty("rackAutomation")){
        const auto racks=o["rackAutomation"];const auto* returns=racks["returns"].getArray();
        if(!racks.isObject()||!returns||returns->size()!=2)return juce::Result::fail("Invalid rack automation.");
        if(auto r=readParameterLanes(racks["master"],p.masterEffects,true);r.failed())return r;
        for(int b=0;b<2;++b)if(auto r=readParameterLanes((*returns)[b],p.returnEffects[(size_t)b],true);r.failed())return r;
    }
    p.masterGain=num(o,"masterGain",.8);if(auto r=readEnvelope(o["masterAutomation"],p.masterAutomation);r.failed())return r;if(o.hasProperty("tempoAutomation"))if(auto r=readEnvelope(o["tempoAutomation"],p.tempoAutomation);r.failed())return r;
    // (the melody without the singer: a song that lost it, or holds something else there, simply goes without)
    if(const auto* asked=o["aiRequests"].getArray())for(const auto& x:*asked){if(p.aiRequests.size()>=Project::maxAiRequests)break;const auto field=[&](const char* name,int most){return x[name].toString().substring(0,most).toStdString();};p.aiRequests.push_back({field("when",32),field("service",64),field("model",160),field("prompt",Project::maxAiPrompt)});}
    p.unsungLead.clear();if(const auto* drops=o["unsungLead"].getArray();drops&&drops->size()==2){bool good=true;for(const auto& x:*drops){Project::UnsungDrop d;d.section=(int)num(x,"section",-1);d.bars=(int)num(x,"bars",0);const auto* notes=x["notes"].getArray();good=good&&notes&&notes->size()<=8192&&d.section>=0;if(!good)break;
        for(const auto& n:*notes){if(!n.isArray()||n.size()<4){good=false;break;}const double start=(double)n[0],length=(double)n[1];const int pitch=(int)n[2],velocity=(int)n[3];if(!std::isfinite(start)||!std::isfinite(length)||start<0||length<=0||pitch<0||pitch>127||velocity<0||velocity>127){good=false;break;}d.notes.push_back({start,length,pitch,velocity,0});}p.unsungLead.push_back(std::move(d));}if(!good)p.unsungLead.clear();}
    p.loop=(bool)o["loop"];p.loopStart=num(o,"loopStart",0);p.loopEnd=num(o,"loopEnd",0);
    for(const auto& a:*sections){if(!a.isObject())return juce::Result::fail("Invalid section.");p.sections.push_back({(Section)(int)num(a,"type",0),(int)num(a,"bars",8),str(a,"name","Main")});auto& section=p.sections.back();section.preDropSilence=(bool)a["preDropSilence"];section.dropGap=std::clamp((int)num(a,"dropGap",0),0,8);section.energy=std::clamp((int)num(a,"energy",-1),-1,3);section.snareRoll=(bool)a["snareRoll"];section.reverseCrash=(bool)a["reverseCrash"];if(a.hasProperty("harmony"))if(auto r=readHarmony(a["harmony"],section.harmony);r.failed())return r;
        if(a.hasProperty("ownHarmony")){const auto v=a["ownHarmony"];if(!v.isObject())return juce::Result::fail("Invalid section harmony");SongSection::OwnChords own;if(v.hasProperty("written"))if(auto r=readHarmony(v["written"],own.written);r.failed())return r;if(v.hasProperty("heard"))if(auto r=readHarmony(v["heard"],own.heard);r.failed())return r;section.own=own;}}
    const bool migrateSlots=tracks->size()<legacyTrackCount;std::array<bool,maxTracks> usedSlots{};
    size_t noteCount=0;
    for(const auto& a:*tracks){if(!a.isObject())return juce::Result::fail("Invalid track.");Track t;t.kind=(int)p.tracks.size();if(migrateSlots){const double id=num(a,"kind",t.kind);if(id<0||id>=maxTracks||std::floor(id)!=id||usedSlots[(size_t)(int)id])return juce::Result::fail("Invalid or duplicate legacy track slot.");t.kind=(int)id;usedSlots[(size_t)t.kind]=true;}t.name=str(a,"name","Track");t.gain=num(a,"gain",.75);t.pan=num(a,"pan",0);t.mute=(bool)a["mute"];t.solo=(bool)a["solo"];t.locked=(bool)a["locked"];t.sound=(int)num(a,"sound",0);t.sampleRoot=(int)num(a,"sampleRoot",60);
        if(auto r=readSampler(a["sampler"],t.sampler);r.failed())return r;t.sampleHash=str(a,"sampleHash");t.group=(int)num(a,"group",-1);if(a.hasProperty("sends")){auto* sends=a["sends"].getArray();if(!sends||sends->size()!=2)return juce::Result::fail("Invalid send routing.");for(int i=0;i<2;++i)t.sends[(size_t)i]=(double)(*sends)[i];}
        t.vocalChops=(bool)a.getProperty("vocalChops",false);t.part=std::clamp((int)num(a,"part",0),0,2);t.partId=std::clamp((int)num(a,"partId",-1),-1,maxTracks-1);t.articulation=std::clamp((int)num(a,"articulation",0),0,3);readEngine(a["engine"],t.engine);
        // Drum patterns were appended (Afro and Latin House): the random and user sentinels follow
        // the factory count, so a project saved with fewer patterns keeps its random/own beat.
        if(isDrumTrack(t.kind)){const int saved=(int)num(o,"drumPatternCount",70),now=(int)fgd::drumPatterns().size();if(saved>0&&saved!=now&&t.engine.pattern>=saved&&t.engine.pattern<=saved+1)t.engine.pattern+=now-saved;}
        if(auto r=readEnvelope(a["volumeAutomation"],t.volume);r.failed())return r;
        if(auto r=readEnvelope(a["panAutomation"],t.panAutomation);r.failed())return r;
        if(a.hasProperty("parameterAutomation"))if(auto r=readParameterLanes(a["parameterAutomation"],t);r.failed())return r;
        t.instrument=str(a,"instrument","internal");if(t.instrument!="internal"&&t.instrument!="sample"&&t.instrument!="plugin")return juce::Result::fail("Invalid instrument type.");
        t.instrumentPath=str(a,"instrumentPath");t.audioBpm=std::clamp(num(a,"audioBpm",0),0.,400.);t.audioBpmConfidence=std::clamp(num(a,"audioBpmConfidence",0),0.,1.);t.audioKey=std::clamp((int)num(a,"audioKey",-1),-1,11);t.audioMinor=(bool)a.getProperty("audioMinor",false);t.audioKeyConfidence=std::clamp(num(a,"audioKeyConfidence",0),0.,1.);t.instrumentId=str(a,"instrumentId");t.instrumentState=str(a,"instrumentState");
        if(a.hasProperty("effects")){auto* effects=a["effects"].getArray();if(!effects||effects->size()>maxTrackEffects)return juce::Result::fail("Invalid effect chain.");
            for(const auto& fx:*effects){const double slot=num(fx,"slot",0);if(!fx.isObject()||slot<1||slot>maxTrackEffects||std::floor(slot)!=slot||t.effect((int)slot))return juce::Result::fail("Invalid or duplicate effect slot.");EffectSlot e;e.slot=(int)slot;e.name=str(fx,"name");e.pluginName=str(fx,"pluginName");e.path=str(fx,"path");e.pluginId=str(fx,"pluginId");e.state=str(fx,"state");e.bypassed=(bool)fx["bypassed"];if(e.path.empty()&&e.pluginId.empty())return juce::Result::fail("Missing effect identifier.");t.effects.push_back(std::move(e));}
        }else if(!str(a,"effectPath").empty()||!str(a,"effectId").empty()){EffectSlot e;e.path=str(a,"effectPath");e.pluginId=str(a,"effectId");e.state=str(a,"effectState");if(auto xml=juce::XmlDocument::parse(juce::String::fromUTF8(e.pluginId.c_str())))e.pluginName=xml->getStringAttribute("name").toStdString();if(e.pluginName.empty())e.pluginName=juce::File(juce::String::fromUTF8(e.path.c_str())).getFileNameWithoutExtension().toStdString();t.effects.push_back(std::move(e));}
        if(a.hasProperty("eq")||a.hasProperty("eqBypassed")){
            const bool enabled=a.hasProperty("eq");auto q=a[enabled?"eq":"eqBypassed"];if(!q.isObject())return juce::Result::fail("Invalid EQ");
            t.eq.enabled=enabled;t.eq.highPass=num(q,"highPass",20);t.eq.low=num(q,"low",0);t.eq.mid=num(q,"mid",0);t.eq.high=num(q,"high",0);
            t.eq.lowFreq=num(q,"lowFreq",120);t.eq.midFreq=num(q,"midFreq",1000);t.eq.highFreq=num(q,"highFreq",6000);t.eq.midQ=num(q,"midQ",0.707);
            if(q.hasProperty("bands")){
                if(auto* bArr=q["bands"].getArray()){
                    t.eq.bands.clear();
                    for(const auto& bv:*bArr){
                        if(bv.isObject()){
                            EqBand b;
                            b.enabled=(bool)bv.getProperty("enabled",true);
                            b.type=(int)num(bv,"type",0);
                            b.freq=num(bv,"freq",1000.0);
                            b.gain=num(bv,"gain",0.0);
                            b.q=num(bv,"q",0.707);
                            b.normalise();
                            t.eq.bands.push_back(b);
                        }
                    }
                }
            }
            t.eq.ensureBands();
            t.eq.syncLegacyFromBands();
            t.eq.normalise();
        }
        t.freeTimeline=boundedInteger(o["version"])>=2&&(bool)a.getProperty("freeTimeline",false);
        auto* clips=a["clips"].getArray();if(!clips||(t.freeTimeline?clips->size()>4096:clips->size()!=sections->size()))return juce::Result::fail("Clips and sections do not match.");
        for(const auto& b:*clips){Clip c;const double stringsStyle=num(b,"stringsStyle",-1);if(!std::isfinite(stringsStyle)||stringsStyle< -1||stringsStyle>10||std::floor(stringsStyle)!=stringsStyle)return juce::Result::fail("Invalid strings take style.");c.stringsStyleAtGeneration=(int)stringsStyle;c.motifSeed=seedValue(b.getProperty("motifSeed",0));c.seed=seedValue(b.getProperty("seed",1));c.bandSource=(std::uint64_t)b["shapedFrom"].toString().getHexValue64();c.bandResult=(std::uint64_t)b["shapedInto"].toString().getHexValue64();c.locked=(bool)b["locked"];if(b.hasProperty("name")){if(!b["name"].isString())return juce::Result::fail("Invalid clip name.");c.name=str(b,"name");if(c.name.size()>128)return juce::Result::fail("Invalid clip name.");}auto* notes=b["notes"].getArray();if(!notes)return juce::Result::fail("Missing notes.");
            noteCount+=(size_t)notes->size();if(noteCount>maxProjectNotes)return juce::Result::fail("Project too large (2 million notes at most).");
            for(const auto& n:*notes){if(!n.isArray()||n.size()<4)return juce::Result::fail("Invalid MIDI event.");double start=(double)n[0],length=(double)n[1];if(!std::isfinite(start)||!std::isfinite(length))return juce::Result::fail("Invalid MIDI tempo.");c.notes.push_back({start,length,noteValue(n[2],0,127),noteValue(n[3],0,127),n.size()>4?noteValue(n[4],0,12):0});}
            if(t.freeTimeline){const auto pos=b["position"],span=b["span"];if(!(pos.isDouble()||pos.isInt()||pos.isInt64())||!(span.isDouble()||span.isInt()||span.isInt64())||!std::isfinite((double)pos)||!std::isfinite((double)span)||(double)pos<0||(double)pos>131072||(double)span<1./960.||(double)span>maxClipBeats)return juce::Result::fail("Invalid timeline clip position or duration.");c.position=(double)pos;c.role=(int)num(b,"role",-1);}
            c.span=num(b,"span",0);c.loopLength=num(b,"loopLength",0);if(!std::isfinite(c.span)||!std::isfinite(c.loopLength))return juce::Result::fail("Invalid loop duration.");
            if(!clipNumber(b,"clipFadeIn",0,c.clipFadeIn)||!clipNumber(b,"clipFadeOut",0,c.clipFadeOut)||c.clipFadeIn<0||c.clipFadeIn>30||c.clipFadeOut<0||c.clipFadeOut>30)return juce::Result::fail("Invalid clip fades");if(b.hasProperty("expression")){const auto* lanes=b["expression"].getArray();if(!lanes||lanes->size()!=3)return juce::Result::fail("Invalid clip expression");for(int i=0;i<3;++i)if(auto r=readEnvelope((*lanes)[i],c.expression[(size_t)i]);r.failed())return r;}
            if(!clipNumber(b,"loopPhase",0,c.loopPhase)||!clipNumber(b,"audioOffset",-1,c.audioOffset)||!clipNumber(b,"audioDuration",0,c.audioDuration))return juce::Result::fail("Invalid clip source time.");
            if(!std::isfinite(c.loopPhase)||c.loopPhase<0||(c.loopPhase>0&&(c.loopLength<=0||c.loopPhase>=c.loopLength))||!std::isfinite(c.audioOffset)||c.audioOffset< -1||(c.audioOffset<0&&c.audioOffset!= -1)||c.audioOffset>maxAudioRegionSeconds||!std::isfinite(c.audioDuration)||c.audioDuration<0||c.audioDuration>maxAudioRegionSeconds||(c.audioOffset>=0&&c.audioDuration<=0))return juce::Result::fail("Invalid clip source region.");
            if(b.hasProperty("takeFeel")){auto* feel=b["takeFeel"].getArray();if(!feel||feel->size()!=3)return juce::Result::fail("Invalid take feel.");for(int f=0;f<3;++f){const auto value=(*feel)[f];if(!(value.isDouble()||value.isInt()||value.isInt64())||!std::isfinite((double)value)||(double)value< -1||(double)value>(f==1?1.5:1.))return juce::Result::fail("Invalid take feel.");c.feel[(size_t)f]=(double)value;}}
            if(b.hasProperty("loopSource")){auto* source=b["loopSource"].getArray();if(!source)return juce::Result::fail("Invalid loop source.");noteCount+=(size_t)source->size();if(noteCount>maxProjectNotes)return juce::Result::fail("Project loop source is too large.");
                for(const auto& n:*source){if(!n.isArray()||n.size()<4)return juce::Result::fail("Invalid loop MIDI event.");double start=(double)n[0],length=(double)n[1];if(!std::isfinite(start)||!std::isfinite(length))return juce::Result::fail("Invalid loop MIDI time.");c.loopSource.push_back({start,length,noteValue(n[2],0,127),noteValue(n[3],0,127),n.size()>4?noteValue(n[4],0,12):0});}}
            if(b.hasProperty("reverseNotes")){const auto* reversed=b["reverseNotes"].getArray();if(!reversed||reversed->size()>(int)c.notes.size())return juce::Result::fail("Invalid reversed notes");for(const auto& value:*reversed){if(!value.isInt()||(int)value<0||(int)value>=(int)c.notes.size())return juce::Result::fail("Invalid reversed-note index");c.notes[(size_t)(int)value].reverse=true;}}
            if(auto r=readNoteFlags(b,"reverseLoopNotes",c.loopSource,false);r.failed())return r;
            if(auto r=readNoteFlags(b,"articulationKeys",c.notes,true);r.failed())return r;
            if(auto r=readNoteFlags(b,"articulationLoopKeys",c.loopSource,true);r.failed())return r;
            // Before 0.57.12 the keyswitches the Keyswitch profile wrote carried no flag. A Keyswitch track whose clip
            // has no flags is such a file: its own keys are the notes with their exact signature (C0 / C#0, a 1/32 tick,
            // velocity 100), so a new pass replaces them instead of stacking a second set.
            if(t.articulation==2&&!b.hasProperty("articulationKeys")&&!b.hasProperty("articulationLoopKeys"))
                for(auto* notes:{&c.notes,&c.loopSource})for(auto& n:*notes)if((n.pitch==24||n.pitch==25)&&n.velocity==100&&std::abs(n.length-1./32.)<1e-6)n.articulationKey=true;
            c.stands=(bool)b.getProperty("stands",false);c.job=(int)std::clamp(num(b,"job",0),-1.,1023.);c.feelWritten=std::clamp(num(b,"feelWritten",-1),-1.,1.);if(b.hasProperty("made"))c.made=(std::uint64_t)b["made"].toString().getHexValue64();
            if(b.hasProperty("own")){const auto own=b["own"];const auto* written=own["notes"].getArray();if(!written)return juce::Result::fail("Missing notes.");noteCount+=(size_t)written->size();if(noteCount>maxProjectNotes)return juce::Result::fail("Project too large (2 million notes at most).");
                for(const auto& n:*written){if(!n.isArray()||n.size()<4)return juce::Result::fail("Invalid MIDI event.");const double start=(double)n[0],length=(double)n[1];if(!std::isfinite(start)||!std::isfinite(length)||start<0||length<=0)return juce::Result::fail("Invalid MIDI tempo.");c.own.notes.push_back({start,length,noteValue(n[2],0,127),noteValue(n[3],0,127),n.size()>4?noteValue(n[4],0,12):0});}
                if(auto r=readNoteFlags(own,"reverseNotes",c.own.notes,false);r.failed())return r;if(auto r=readNoteFlags(own,"articulationKeys",c.own.notes,true);r.failed())return r;
                if(own.hasProperty("bend"))if(auto r=readEnvelope(own["bend"],c.own.bend);r.failed())return r;c.own.shown=(std::uint64_t)own["shown"].toString().getHexValue64();c.own.feel=std::clamp(num(own,"feel",-1),-1.,1.);}
            t.clips.push_back(std::move(c));
        }p.tracks.push_back(std::move(t));
    }
    // Sparse legacy arrays retain explicit stable IDs, including hosted instruments.
    // Missing slots are silent placeholders, never newly generated music.
    if(migrateSlots){auto saved=std::move(p.tracks);Project defaults;defaults.sections=p.sections;defaults.settings=p.settings;defaults.normalise();size_t count=trackCount;for(const auto& track:saved)count=std::max(count,(size_t)track.kind+1);p.tracks=std::move(defaults.tracks);p.tracks.resize(count);
        for(size_t i=0;i<count;++i){auto& track=p.tracks[i];track.kind=(int)i;track.mute=true;if(track.name.empty())track.name="MIDI "+std::to_string((int)i-trackCount+1);}
        for(auto& track:saved){const auto index=(size_t)track.kind;p.tracks[index]=std::move(track);}
    }
    p.normalise();rememberFeel(p);result=std::move(p);return juce::Result::ok();
}
// Validate nesting and container budgets before JUCE allocates a recursive var tree.
juce::Result readBoundedJson(const juce::File& file,juce::var& json,juce::int64 maxBytes){
    if(!file.existsAsFile()||file.getSize()>maxBytes)return juce::Result::fail("JSON file is missing or too large.");
    auto input=file.createInputStream();if(!input)return juce::Result::fail("Cannot read JSON file.");
    juce::MemoryOutputStream validated;std::array<char,65536> buffer;juce::int64 bytes=0;
    while(!input->isExhausted()){
        const int count=input->read(buffer.data(),(int)buffer.size());if(count<=0)break;if((bytes+=count)>maxBytes)return juce::Result::fail("JSON file is too large.");validated.write(buffer.data(),(size_t)count);
    }
    if(input->getStatus().failed())return juce::Result::fail("Cannot read JSON file.");
    // Keep the previous reader's UTF-8/UTF-16 BOM handling, and validate exactly
    // the decoded immutable document that will be given to the JSON parser.
    const auto document=juce::String::createStringFromData(validated.getData(),(int)validated.getDataSize());
    auto characters=document.getCharPointer();int depth=0;size_t elements=0;bool quoted=false,escaped=false;
    while(!characters.isEmpty()){const auto ch=characters.getAndAdvance();
        if(quoted){if(escaped)escaped=false;else if(ch=='\\')escaped=true;else if(ch=='"')quoted=false;continue;}
        if(ch=='"'){quoted=true;continue;}
        if(ch=='{'||ch=='['){if(++depth>48)return juce::Result::fail("JSON nesting exceeds 48 levels.");++elements;}
        else if(ch=='}'||ch==']'){if(--depth<0)return juce::Result::fail("Invalid JSON structure.");}
        else if(ch==',')++elements;
        if(elements>14000000)return juce::Result::fail("JSON contains too many elements.");
    }
    if(quoted||depth!=0)return juce::Result::fail("Invalid JSON structure.");
    return juce::JSON::parse(document,json);
}
// Store sub-tick humanisation with 17 fractional places, far beyond MIDI/audio
// resolution and within JUCE's stable numeric parsing precision.
juce::Result saveProject(const Project& p,const juce::File& file){
    size_t notes=0;for(const auto& track:p.tracks)for(const auto& clip:track.clips){notes+=clip.notes.size()+clip.loopSource.size();if(notes>maxProjectNotes)return juce::Result::fail("Project exceeds the note limit (2 million notes).");}
    auto canonical=p;canonical.normalise();auto json=projectJson(canonical);Project validated;auto valid=projectFromJson(json,validated);if(valid.failed())return valid;relativiseProjectMedia(json,file);const auto text=juce::JSON::toString(json,false,17);
    if((juce::int64)text.getNumBytesAsUTF8()>maxProjectBytes)return juce::Result::fail("Project exceeds the file size limit (256 MB).");
    juce::TemporaryFile temp(file);if(!temp.getFile().replaceWithText(text))return juce::Result::fail("Project writing failed.");
    return temp.overwriteTargetFileWithTemporary()?juce::Result::ok():juce::Result::fail("Cannot replace the project file.");
}
juce::Result loadProject(const juce::File& file,Project& p){juce::var json;auto r=readBoundedJson(file,json);if(r.failed())return r;Project next;auto parsed=projectFromJson(json,next);if(parsed.failed())return parsed;if(auto resolved=resolveProjectMedia(next,file);resolved.failed())return resolved;p=std::move(next);return juce::Result::ok();}
juce::Result importMidi(const juce::File& file,Clip& clip,double beats,size_t maxNotes){
    if(!file.existsAsFile()||file.getSize()>maxMidiBytes)return juce::Result::fail("MIDI file is missing or exceeds 64 MB.");maxNotes=std::min(maxNotes,maxProjectNotes);
    auto in=file.createInputStream();if(!in)return juce::Result::fail("Cannot open the MIDI file.");juce::SubregionStream bounded(in.get(),0,maxMidiBytes,false);juce::MidiFile midi;if(!midi.readFrom(bounded))return juce::Result::fail("Invalid MIDI file.");const int ticks=midi.getTimeFormat();if(ticks<=0)return juce::Result::fail("SMPTE MIDI is not supported: use PPQ.");
    Clip next=clip;next.notes.clear();next.loopSource.clear();next.loopLength=0;next.loopPhase=0;next.audioOffset=-1;next.audioDuration=0;clearGeneratedBends(next);   // the scoops of the notes it replaces
    for(int ti=0;ti<midi.getNumTracks();++ti){auto sequence=*midi.getTrack(ti);sequence.updateMatchedPairs();for(int i=0;i<sequence.getNumEvents();++i){auto* e=sequence.getEventPointer(i);if(e->message.isNoteOn()&&e->noteOffObject){auto start=e->message.getTimeStamp()/ticks;auto length=(e->noteOffObject->message.getTimeStamp()-e->message.getTimeStamp())/ticks;if(start<beats){if(next.notes.size()>=maxNotes)return juce::Result::fail("MIDI import exceeds the project note limit (2 million notes).");next.notes.push_back({start,length,e->message.getNoteNumber(),e->message.getVelocity(),0});}}}}
    tidyNotes(next,beats);if(next.notes.empty())return juce::Result::fail("No notes within the selected section's length.");clip=std::move(next);return juce::Result::ok();
}
}
