// Copyright (C) 2026 Fabio 'Pitch' Serra
// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AudioEngine.h"
namespace fga {std::atomic<int> PublishedAudio::live{0};}
#include "NativeCompressor.h"
#include "NativeReturnEffects.h"
#include "HostedPluginIdentity.h"
#include "ExportSupport.h"
#include "core/Mp3Encoder.h"
#include <cmath>
#include <cstring>
#include <optional>
#include <limits>
#include <map>
namespace fga {
namespace {
// A VST3 edit controller may have values queued for the next audio block. Its
// component blob alone can therefore lag behind the editor while stopped/bypassed.
// Keep those values beside the opaque native state; never run DSP just to save.
juce::String hostedParameterId(juce::AudioProcessorParameter* parameter){if(auto* hosted=dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter))return hosted->getParameterID();return {};}
std::string captureHostedState(juce::AudioPluginInstance& plugin){
    const juce::ScopedLock processorLock(plugin.getCallbackLock());
    juce::MemoryBlock native;plugin.getStateInformation(native);auto state=std::make_unique<juce::DynamicObject>();state->setProperty("native",native.toBase64Encoding());
    // Some instruments expose the selected program separately from their native chunk.
    const int program=plugin.getCurrentProgram();if(plugin.getNumPrograms()>1&&program>=0&&program<plugin.getNumPrograms()){state->setProperty("program",program);state->setProperty("programName",plugin.getProgramName(program));}
    juce::Array<juce::var> values;
    for(int index=0;index<plugin.getParameters().size();++index){auto* parameter=plugin.getParameters()[index];const float value=parameter->getValue();if(!parameter->isAutomatable()||!std::isfinite(value))continue;auto entry=std::make_unique<juce::DynamicObject>();entry->setProperty("index",index);entry->setProperty("id",hostedParameterId(parameter));entry->setProperty("value",std::clamp((double)value,0.,1.));values.add(juce::var(entry.release()));}
    state->setProperty("parameters",values);return std::string(hostedStatePrefix)+juce::JSON::toString(juce::var(state.release()),false,17).toStdString();
}
// A complete native program is authoritative. Some instruments expose a
// controller snapshot which can select/rebuild a default sound when replayed
// after the native preset. Recognise the verified self-contained preset format;
// keep the parameter fallback for other/legacy state formats.
bool completeNativeProgram(const juce::MemoryBlock& native){
    auto xml=juce::AudioProcessor::getXmlFromBinary(native.getData(),(int)native.getSize());
    if(!xml||!xml->hasTagName("VST3PluginState"))return false;
    auto* component=xml->getChildByName("IComponent");if(!component)return false;
    juce::MemoryBlock bytes;if(!bytes.fromBase64Encoding(component->getAllSubText())||!bytes.getSize())return false;
    const auto* data=static_cast<const char*>(bytes.getData());const auto* end=static_cast<const char*>(std::memchr(data,0,bytes.getSize()));
    const auto preset=juce::JSON::parse(juce::String::fromUTF8(data,(int)(end?end-data:bytes.getSize())));
    const auto* settings=preset["dsp_settings"].getArray();
    return preset.isObject()&&preset["data_type"].toString()=="program"&&preset["general_program_information"].isObject()&&preset["general_program_information"]["triton_bank_number"].isInt()&&preset["general_program_information"]["triton_program_number"].isInt()&&settings&&!settings->isEmpty();
}
void restoreHostedState(juce::AudioPluginInstance& plugin,const std::string& saved){
    juce::MemoryBlock native;
    if(saved.rfind(hostedStatePrefix,0)!=0){if(native.fromBase64Encoding(juce::String::fromUTF8(saved.c_str())))plugin.setStateInformation(native.getData(),(int)native.getSize());return;}
    const auto json=juce::JSON::parse(juce::String::fromUTF8(saved.c_str()+std::strlen(hostedStatePrefix)));if(!json.isObject())return;
    // Select the bank/program first: loading it after the native state can erase
    // edits stored only inside that opaque state, even when the preset name matches.
    const auto program=json["program"];if(program.isInt()&&(int)program>=0&&(int)program<plugin.getNumPrograms()&&plugin.getCurrentProgram()!=(int)program)plugin.setCurrentProgram((int)program);
    if(native.fromBase64Encoding(json["native"].toString())&&native.getSize()>0){plugin.setStateInformation(native.getData(),(int)native.getSize());if(completeNativeProgram(native))return;}
    const auto* values=json["parameters"].getArray();if(!values)return;
    std::map<juce::String,juce::AudioProcessorParameter*> byId;for(auto* parameter:plugin.getParameters()){const auto id=hostedParameterId(parameter);if(id.isNotEmpty())byId.emplace(id,parameter);}
    for(const auto& entry:*values){if(!entry.isObject())continue;const auto value=entry["value"];if(!(value.isDouble()||value.isInt()||value.isInt64())||!std::isfinite((double)value))continue;juce::AudioProcessorParameter* parameter=nullptr;const auto id=entry["id"].toString();
        if(id.isNotEmpty()){const auto found=byId.find(id);if(found!=byId.end())parameter=found->second;}else{const double index=(double)entry["index"];if(std::isfinite(index)&&index>=0&&index<plugin.getParameters().size()&&std::floor(index)==index)parameter=plugin.getParameters()[(int)index];}
        if(parameter&&parameter->isAutomatable()){const float restored=(float)std::clamp((double)value,0.,1.);if(std::abs(parameter->getValue()-restored)>1.e-6f)parameter->setValueNotifyingHost(restored);}}
}
const std::vector<TimedEvent> noEvents;
double mapBeatSeconds(const MixState* m,double beat,double fallbackBpm){
    if(!m||!m->tempoAutomation.active())return std::max(0.,beat)*60./std::max(30.,m?m->tempo:fallbackBpm);
    const double end=std::max(0.,beat);auto inv=[&](double b){return 60./bpmFromAutomation(m->tempoAutomation.valueAt(b));};
    auto simpson=[&](double a,double z){if(z<=a)return 0.;constexpr int n=16;const double h=(z-a)/n;double sum=inv(a)+inv(z);for(int i=1;i<n;++i)sum+=inv(a+i*h)*(i%2?4:2);return sum*h/3;};
    double seconds=0,from=0;for(const auto& point:m->tempoAutomation.points){if(point.beat<=from)continue;if(point.beat>=end)break;seconds+=simpson(from,point.beat);from=point.beat;}
    return seconds+simpson(from,end);
}
bool voicesActive(juce::Synthesiser& synth){for(int i=0;i<synth.getNumVoices();++i)if(synth.getVoice(i)->isVoiceActive())return true;return false;}
void mixTargets(Instrument& i,double,bool snap){
    const float left=(float)(i.gain*std::min(1.,1.-i.pan)),right=(float)(i.gain*std::min(1.,1.+i.pan));
    if(snap){i.leftGain.setCurrentAndTargetValue(left);i.rightGain.setCurrentAndTargetValue(right);i.baseGain.setCurrentAndTargetValue((float)(i.gain));}
    else{i.leftGain.setTargetValue(left);i.rightGain.setTargetValue(right);i.baseGain.setTargetValue((float)(i.gain));}
}
std::unique_ptr<MixState> mixState(const Project& p){
    auto m=std::make_unique<MixState>();m->buses=p.buses;m->master=p.masterGain;m->tempo=p.settings.bpm;m->masterAutomation=p.masterAutomation;m->tempoAutomation=p.tempoAutomation;m->returnChains=p.returnChains;
    for(size_t ti=0;ti<(size_t)engineTrackCount&&ti<p.tracks.size();++ti){const auto& t=p.tracks[ti];auto& x=m->tracks[ti];
        x.group=t.group;x.sends=t.sends;
        for(const auto& fx:t.effects)if(fx.slot>=1&&fx.slot<=maxTrackEffects&&x.effectCount<maxTrackEffects){x.effectOrder[(size_t)x.effectCount++]=fx.slot;x.effectBypass[(size_t)(fx.slot-1)]=fx.bypassed;}
        x.session=t.sessionId;x.sub=t.part==1;x.eq=t.eq;x.sampler=t.sampler;x.sampleRoot=t.sampleRoot;
        x.volume=t.volume;x.panAutomation=t.panAutomation;x.parameters=t.parameters;x.gain=t.gain;x.pan=t.pan;x.mute=t.mute;x.solo=t.solo;x.sound=t.sound;x.tone=t.engine.tone;x.reverb=t.engine.reverb;x.chorus=t.engine.chorus;
        x.pump=t.engine.pump;x.pumpRelease=t.engine.pumpRelease;x.pumpRate=std::clamp(t.engine.pumpRate,0,3);x.pumpSource=std::clamp(t.engine.pumpSource,0,1);
        x.drumNote=isDrumTrack((int)ti)?(t.engine.midiNote>=0?t.engine.midiNote:fgd::defaultNote((int)ti-4)):60;
        for(size_t lane=0;lane<x.laneVolume.size();++lane){x.laneVolume[lane]=(float)t.engine.laneVolume[lane];x.laneMute[lane]=t.engine.laneMute[lane];}}
    auto& master=m->tracks[(size_t)masterEffectTrack];master.mute=true;master.parameters=p.masterEffects.parameters;master.eq=p.masterEffects.eq;   // the master EQ runs before the master inserts
    for(const auto& fx:p.masterEffects.effects)if(fx.slot>=1&&fx.slot<=maxTrackEffects&&master.effectCount<maxTrackEffects){master.effectOrder[(size_t)master.effectCount++]=fx.slot;master.effectBypass[(size_t)(fx.slot-1)]=fx.bypassed;}
    for(int b=0;b<2;++b){auto& mix=m->tracks[(size_t)(returnEffectTrack+b)];mix.mute=true;mix.session=p.returnEffects[(size_t)b].sessionId;mix.parameters=p.returnEffects[(size_t)b].parameters;if(p.returnChains)for(const auto& fx:p.returnEffects[(size_t)b].effects)if(fx.slot>=1&&fx.slot<=maxTrackEffects&&mix.effectCount<maxTrackEffects){mix.effectOrder[(size_t)mix.effectCount++]=fx.slot;mix.effectBypass[(size_t)(fx.slot-1)]=fx.bypassed;}}
    return m;
}
std::uint64_t hashEvents(const std::vector<TimedEvent>& events){
    std::uint64_t h=1469598103934665603ull;auto add=[&h](std::uint64_t v){h=(h^v)*1099511628211ull;};
    for(const auto& e:events){std::uint64_t bits;std::memcpy(&bits,&e.beat,sizeof bits);add(bits);add((std::uint64_t)(std::uint32_t)e.pitch|((std::uint64_t)(std::uint32_t)e.velocity<<32));add((std::uint64_t)(std::uint32_t)e.lane|((std::uint64_t)(std::uint32_t)e.controller<<32));for(double value:{e.audioOffset,e.audioDuration,e.audioBeats,e.fadeIn,e.fadeOut,(double)e.reverse}){std::memcpy(&bits,&value,sizeof bits);add(bits);}}
    return h^events.size();
}
const std::vector<TimedEvent>& eventsOf(const Instrument& i){return i.schedule?*i.schedule:noEvents;}
bool laneMuted(const Instrument& i,const TimedEvent& e){return (i.kind==3||i.kind==leadTrack)&&e.controller<0&&i.guitarMuted[(size_t)std::clamp(e.lane,0,fgg::numLanes-1)];}
size_t cursorAt(const Instrument& i,double beat){const auto& s=eventsOf(i);return (size_t)(std::lower_bound(s.begin(),s.end(),beat,[](const TimedEvent& e,double b){return e.beat<b;})-s.begin());}
// What the schedule holds at the cursor: the pitches sounding (held or sustained), their
// velocity, lane and start beat, and the last value of each controller.
struct Hold{int wheel=-1;std::array<int,128> vel{},lane{},cc;std::array<double,128> start{};std::array<bool,128> pressed{};std::array<const TimedEvent*,128> on{};};
Hold holdState(const Instrument& i){Hold h;h.cc.fill(-1);bool sustain=false;const auto& s=eventsOf(i);
    for(size_t k=0;k<i.cursor&&k<s.size();++k){const auto& e=s[k];if(laneMuted(i,e))continue;
        if(e.controller==128){h.wheel=std::clamp(e.velocity,0,16383);}else if(e.controller>=0){h.cc[(size_t)std::clamp(e.controller,0,127)]=e.velocity;if(e.controller==64){sustain=e.velocity>=64;if(!sustain)for(size_t n=0;n<128;++n)if(!h.pressed[n])h.vel[n]=0;}}
        else{auto n=(size_t)std::clamp(e.pitch,0,127);h.pressed[n]=e.velocity>0;if(e.velocity>0){h.vel[n]=e.velocity;h.start[n]=e.beat;h.on[n]=&e;}else if(!sustain)h.vel[n]=0;h.lane[n]=e.lane;}}
    return h;}
void chaseControllers(Instrument& i,const Hold& h){for(int c=0;c<128;++c){if(h.cc[(size_t)c]>=0){i.midi.addEvent(juce::MidiMessage::controllerEvent(1,c,h.cc[(size_t)c]),0);i.timelineCC[(size_t)c]=true;}else if(i.timelineCC[(size_t)c]){i.midi.addEvent(juce::MidiMessage::controllerEvent(1,c,c==11?127:0),0);i.timelineCC[(size_t)c]=false;}}if(h.wheel>=0){i.midi.addEvent(juce::MidiMessage::pitchWheel(1,h.wheel),0);i.timelineWheel=true;}else if(i.timelineWheel){i.midi.addEvent(juce::MidiMessage::pitchWheel(1,8192),0);i.timelineWheel=false;}}
int instrumentLatency(const Instrument& i){if(i.frozenActive)return 0;const long long source=i.mode==2&&i.plugin?std::max(0,i.plugin->getLatencySamples()):i.mode==1&&i.sampler?static_cast<SampleSynth*>(i.sampler.get())->latencySamples():0;long long latency=source;for(int k=0;k<i.effectCount;++k){const int id=i.effectOrder[(size_t)k]-1;if(auto* fx=i.effects[(size_t)id].plugin.get())if(!i.effectBypass[(size_t)id]||isNativeCompressor(i.effects[(size_t)id].description))latency+=std::max(0,fx->getLatencySamples());}return (int)std::min((long long)std::numeric_limits<int>::max(),latency);}
int sourceLatency(const Instrument& i){return i.frozenActive?0:i.mode==2&&i.plugin?std::max(0,i.plugin->getLatencySamples()):i.mode==1&&i.sampler?static_cast<SampleSynth*>(i.sampler.get())->latencySamples():0;}
bool sidechainRouting(std::array<std::unique_ptr<Instrument>,engineTrackCount>& racks,bool prepare){
    bool changed=false;
    auto route=[&](Instrument& rack,int initial){long long prior=initial;if(rack.frozenActive)return;for(int k=0;k<rack.effectCount;++k){const int id=rack.effectOrder[(size_t)k]-1;auto* fx=rack.effects[(size_t)id].plugin.get();if(!fx)continue;const int source=nativeCompressorSource(fx);const int sourceDelay=source>=0&&source<maxTracks?sourceLatency(*racks[(size_t)source]):0;
        const int target=(int)std::min(prior,(long long)std::numeric_limits<int>::max());if(nativeCompressorRoutingChanged(fx,target,sourceDelay)){changed=true;if(prepare)prepareNativeCompressorRouting(fx,target,sourceDelay);}
        if(!rack.effectBypass[(size_t)id]||isNativeCompressor(rack.effects[(size_t)id].description))prior+=std::max(0,fx->getLatencySamples());
    }};
    int sourceMaximum=0;for(int i=0;i<maxTracks;++i){route(*racks[(size_t)i],sourceLatency(*racks[(size_t)i]));sourceMaximum=std::max(sourceMaximum,instrumentLatency(*racks[(size_t)i]));}
    int returnMaximum=0;for(int b=0;b<2;++b){route(*racks[(size_t)(returnEffectTrack+b)],sourceMaximum);returnMaximum=std::max(returnMaximum,instrumentLatency(*racks[(size_t)(returnEffectTrack+b)]));}
    route(*racks[(size_t)masterEffectTrack],(int)std::min((long long)sourceMaximum+returnMaximum,(long long)std::numeric_limits<int>::max()));return changed;
}

void noteOn(Instrument& i,int n,int velocity,int lane,double start){i.midi.addEvent(juce::MidiMessage::noteOn(1,n,(juce::uint8)velocity),0);if(i.kind==3&&i.mode==0)i.guitarEvents.push_back({0,n,velocity/127.f,lane});if(i.kind==leadTrack&&i.mode==0)i.leadEvents.push_back({0,n,velocity/127.f,lane});i.sounding[(size_t)n]=true;i.soundingRegion[(size_t)n]={-1,0,0};i.soundingStart[(size_t)n]=start;i.soundingVelocity[(size_t)n]=velocity;++i.noteOns;}
void chaseNote(Instrument& i,const Hold& h,int n,double beat){
    const auto* e=h.on[(size_t)n];
    if(i.mode==1&&e&&e->audioOffset>=0&&e->audioBeats>0){const double elapsed=std::clamp((beat-e->beat)/e->audioBeats,0.,1.);SampleSynth::addRegionEvent(i.midi,0,n,h.vel[(size_t)n],e->audioOffset+elapsed*e->audioDuration,(1-elapsed)*e->audioDuration,e->fadeIn,e->fadeOut,e->reverse);i.sounding[(size_t)n]=true;i.soundingRegion[(size_t)n]={e->audioOffset,e->audioDuration,e->audioBeats};i.soundingStart[(size_t)n]=h.start[(size_t)n];i.soundingVelocity[(size_t)n]=h.vel[(size_t)n];++i.noteOns;}
    else noteOn(i,n,h.vel[(size_t)n],h.lane[(size_t)n],h.start[(size_t)n]);
}
void noteOff(Instrument& i,int n,int lane){i.midi.addEvent(juce::MidiMessage::noteOff(1,n),0);if(i.kind==3&&i.mode==0)i.guitarEvents.push_back({0,n,0.f,lane});if(i.kind==leadTrack&&i.mode==0)i.leadEvents.push_back({0,n,0.f,lane});i.sounding[(size_t)n]=false;}
}

Instrument::Instrument(int track):kind(track){synth.setCurrentPlaybackSampleRate(44100);
    for(int i=0;i<fgd::numLanes;++i)drumNotes[(size_t)i]=fgd::defaultNote(i);
    drumLevels.fill(1);guitarLevels.fill(1);if(kind==3)guitarEvents.prepare();if(kind==leadTrack)leadEvents.prepare();// 16,384 region triggers need up to 35 bytes each; all three swap partners share the reserve.
    midi.ensureSize(655360);recoveryMidi.ensureSize(655360);chainMidi.ensureSize(655360);effectMidi.ensureSize(262144);automationMidi.ensureSize(262144);
    if(kind<3||isManualTrack(kind)){for(int i=0;i<48;++i)synth.addVoice(new GuideVoice(tone,sound,kind==1));if(kind==2)synth.addSound(new GuideStringsTag(1));else synth.addSound(new GuideSoundTag);}
}
void Instrument::prepare(double rate,int block){
    leftGain.reset(rate,.01);rightGain.reset(rate,.01);baseGain.reset(rate,.01);parameterSent.fill(-1.f);
    synth.setCurrentPlaybackSampleRate(rate);if(sampler)sampler->setCurrentPlaybackSampleRate(rate);if(isDrumTrack(kind))drums.prepare(rate);if(kind==3)guitar.prepare(rate);if(kind==leadTrack)lead.prepare(rate);
    auto preparePlugin=[&](juce::AudioPluginInstance* p){if(!p)return;p->releaseResources();p->setRateAndBufferSizeDetails(rate,block);p->prepareToPlay(rate,block);};
    preparePlugin(plugin.get());for(auto& fx:effects)preparePlugin(fx.plugin.get());
    volumeGains.resize((size_t)block);mixScratch.resize((size_t)block);panLeft.resize((size_t)block);panRight.resize((size_t)block);adoptChannels(block);bassLowPass.prepare({rate,(juce::uint32)block,2});bassLowPass.setType(juce::dsp::StateVariableTPTFilterType::lowpass);bassLowPass.setCutoffFrequency((float)(100+1400*tone.load()));reverb.setSampleRate(rate);chorus.prepare({rate,(juce::uint32)block,2});reset();
}
void Instrument::adoptChannels(int block){
    int channels=2;auto countChannels=[&](juce::AudioPluginInstance* p){if(p)channels=std::max({channels,p->getTotalNumOutputChannels(),p->getTotalNumInputChannels()});};countChannels(plugin.get());for(size_t k=0;k<effects.size();++k){auto* fx=effects[k].plugin.get();countChannels(fx);effectInputs[k]=fx?fx->getTotalNumInputChannels():0;effectOutputs[k]=fx?fx->getTotalNumOutputChannels():0;}
    outputs=mode==2&&plugin?std::max(1,plugin->getTotalNumOutputChannels()):2;scratch.setSize(channels,block);automationBlock.setSize(channels,block);
}
void Instrument::applyDelay(juce::AudioBuffer<float>& block,int count){
    auto* published=delayLine.load();
    if(published!=boundDelay){boundDelay=published;flushDelay();}
    if(delay<=0)return;
    const int capacity=published?published->frames:0;
    // Silence until the message thread publishes a line. Passing the block through
    // would play this track early against the others.
    if(!published||published->channels<2||capacity<=delay){auto* left=block.getWritePointer(0);auto* right=block.getNumChannels()>1?block.getWritePointer(1):nullptr;for(int s=0;s<count;++s){left[s]=0;if(right)right[s]=0;}return;}
    delayUsed=true;auto* left=published->audio.getWritePointer(0);auto* right=published->audio.getWritePointer(1);auto* inL=block.getWritePointer(0);auto* inR=block.getWritePointer(1);int w=delayWrite;
    for(int s=0;s<count;++s){const int r=(w-delay+capacity)%capacity;const bool valid=delayValid>=delay;const float l=valid?left[r]:0.f,rhs=valid?right[r]:0.f;left[w]=inL[s];right[w]=inR[s];inL[s]=l;inR[s]=rhs;w=(w+1)%capacity;delayValid=std::min(delay,delayValid+1);}
    delayWrite=w;
}
void Instrument::releaseVoices(){if(sampler)sampler->allNotesOff(0,false);synth.allNotesOff(0,false);drums.allNotesOff();guitar.allNotesOff();lead.allNotesOff();midi.clear();effectMidi.clear();guitarEvents.clear();leadEvents.clear();}
void Instrument::reset(){strip.reset();for(auto& state:hostedMidi)state.clear();flushDelay();releaseVoices();bassLowPass.reset();reverb.reset();chorus.reset();if(plugin){const juce::ScopedTryLock lock(plugin->getCallbackLock());if(lock.isLocked())plugin->reset();}for(auto& fx:effects)if(fx.plugin){const juce::ScopedTryLock lock(fx.plugin->getCallbackLock());if(lock.isLocked())fx.plugin->reset();}}
AudioEngine::AudioEngine(){
    juce::addDefaultFormatsToManager(formats);for(int i=0;i<engineTrackCount;++i){instruments[(size_t)i]=std::make_unique<Instrument>(i);instruments[(size_t)i]->prepare(sampleRate,blockSize);meters[(size_t)i]=0;}
    prepareBuses(sampleRate,blockSize);
    devices.initialise(0,2,nullptr,true);devices.addAudioCallback(this);
}
// Offline engines need the same prepared DSP/buffers as device engines, including
// when their first export uses the default rate and does not trigger re-preparation.
AudioEngine::AudioEngine(Offline){prepareBuses(sampleRate,blockSize);for(int i=0;i<engineTrackCount;++i){instruments[(size_t)i]=std::make_unique<Instrument>(i);instruments[(size_t)i]->prepare(sampleRate,blockSize);meters[(size_t)i]=0;}}
AudioEngine::~AudioEngine(){finishAudioRecording();setMidiInput({});lifetime.reset();devices.removeAudioCallback(this);const EngineControlLock lock(*this);for(auto& i:instruments){if(i->plugin)i->plugin->releaseResources();for(auto& fx:i->effects)if(fx.plugin)fx.plugin->releaseResources();}}
void AudioEngine::publish(const Project& source,bool normalised,int onlyTrack){
    std::optional<Project> canonical;if(!normalised){canonical=source;canonical->normalise();}const auto& p=canonical?*canonical:source;
    if((onlyTrack<0||onlyTrack==1||onlyTrack==4)&&(int)p.tracks.size()>4)publishedLockMutes=(p.tracks[1].mute?1:0)|(p.tracks[4].mute?2:0);   // the mutes the bass's lock to the kick was built with
    auto next=std::make_unique<ScheduleState>();const double songLength=p.length();
    {
        // The edited project's last schedules are kept here: when one track changed (same song
        // length) only that track's events are rebuilt. Other publishers (export, tests) drop them.
        const juce::ScopedLock cacheLock(publishedLock);
        const bool reuse=normalised&&publishedValid&&onlyTrack>=0&&onlyTrack<engineTrackCount&&songLength==published.length;
        if(reuse){std::swap(*next,published);
            // the bass locks to the kick: a kick edit rebuilds the bass's schedule too
            for(int rebuilt:{onlyTrack,onlyTrack==4?1:-1}){if(rebuilt<0||rebuilt>=engineTrackCount)continue;next->schedules[(size_t)rebuilt].clear();for(auto& e:events(p,rebuilt))next->schedules[(size_t)rebuilt].push_back(e);next->hashes[(size_t)rebuilt]=hashEvents(next->schedules[(size_t)rebuilt]);}}
        else{for(auto& e:events(p))if(e.track>=0&&e.track<engineTrackCount)next->schedules[(size_t)e.track].push_back(e);
            for(size_t ti=0;ti<(size_t)engineTrackCount;++ti)next->hashes[ti]=hashEvents(next->schedules[ti]);}
        publishedValid=normalised;next->length=songLength;if(normalised)published=*next;
    }
    next->length=songLength;next->looping=p.loop;next->loopFrom=p.loopStart;next->loopTo=p.loopEnd;
    tempo=p.settings.bpm;
    mixes.post(mixState(p));schedules.post(std::move(next));adoptWhileStopped();
}
void AudioEngine::updateMix(const Project& p){tempo=p.settings.bpm;mixes.post(mixState(p));adoptWhileStopped();}
// Stopped, the output is silent anyway: take the new state at once, so transport calls made
// right after an edit (seek, loop, length) already see it, with or without a running device.
void AudioEngine::adoptWhileStopped(){if(playing.load()||exporting.load())return;const EngineControlLock lock(*this);if(playing.load()||exporting.load())return;collectGarbage();adoptState();collectGarbage();}
void AudioEngine::applyMix(const MixState& m,bool snap){
    busGraph.configure(m.buses,m.tempo,m.master,snap,m.returnChains);
    master=m.master;masterAutomation=&m.masterAutomation;
    for(size_t ti=0;ti<instruments.size();++ti){auto& i=*instruments[ti];const auto& t=m.tracks[ti];
        if(i.parameters!=&t.parameters){bool same=i.parameters!=nullptr&&i.parameters->size()==t.parameters.size();for(size_t lane=0;same&&lane<t.parameters.size();++lane){const auto& was=(*i.parameters)[lane];const auto& now=t.parameters[lane];same=was.slot==now.slot&&was.index==now.index&&was.curve.enabled==now.curve.enabled&&was.curve.points.size()==now.curve.points.size();}if(!same)i.parameterSent.fill(-1.f);}   // a new lane list must be sent again; a gain edit is not one
        if(auto* sampler=dynamic_cast<SampleSynth*>(i.sampler.get()))if(sampler->configure(t.sampler,t.sampleRoot,m.tempo)&&playing){i.sounding.fill(false);i.resync=true;needsResync=true;}
        i.group=t.group;i.sends=t.sends;i.controls=&t;i.effectOrder=t.effectOrder;if(i.effectBypass!=t.effectBypass)i.parameterSent.fill(-1.f);i.effectBypass=t.effectBypass;i.effectCount=t.effectCount;
        i.strip.configure(t.eq,sampleRate);i.volume=&t.volume;i.panAutomation=&t.panAutomation;i.parameters=&t.parameters;i.gain=t.gain;i.pan=t.pan;mixTargets(i,master,snap);
        if(!i.mute&&t.mute){
            for(int ch=0;ch<16;++ch){
                if(livePedal[ti][(size_t)ch])i.midi.addEvent(juce::MidiMessage::controllerEvent(ch+1,64,0),0);
                for(int n=0;n<128;++n)if(liveHeld[ti][(size_t)(ch*128+n)]){
                    i.midi.addEvent(juce::MidiMessage::noteOff(ch+1,n),0);
                    if(i.kind==3&&i.mode==0)i.guitarEvents.push_back({0,n,0.f,0});
                    if(i.kind==leadTrack&&i.mode==0)i.leadEvents.push_back({0,n,0.f,0});
                }
            }
            liveHeld[ti].fill(0);livePedal[ti].fill(false);
        }
        i.mute=t.mute;i.solo=t.solo;i.sound=(float)t.sound;i.tone=(float)t.tone;
        i.bassLowPass.setCutoffFrequency((float)(100+1400*t.tone));i.drums.setKit(t.sound);i.drums.setTone((float)t.tone);i.guitar.setSound(t.sound);i.guitar.setTone((float)t.tone);i.lead.setSound(t.sound);i.lead.setTone((float)t.tone);
        for(size_t lane=0;lane<i.guitarLevels.size();++lane){i.guitarLevels[lane]=t.laneVolume[lane];if(i.guitarMuted[lane]!=t.laneMute[lane]){i.guitarMuted[lane]=t.laneMute[lane];if(playing){i.resync=true;needsResync=true;}}}
        juce::Reverb::Parameters rp;rp.roomSize=.4f;rp.wetLevel=(float)t.reverb*.4f;rp.dryLevel=.5f;rp.width=1;i.reverb.setParameters(rp);i.chorus.setMix((float)t.chorus*.5f);i.reverbLevel=t.reverb;i.chorusLevel=t.chorus;i.chorus.setRate(.35f);i.chorus.setDepth(.25f);
        i.pump=t.pump;i.pumpRelease=t.pumpRelease;i.pumpRate=t.pumpRate;i.pumpSource=t.pumpSource;if(isDrumTrack((int)ti))i.drumNotes[ti-4]=t.drumNote;}
    if(sidechainRouting(instruments,false))delayStorageNeeded=true;
}
// Audio side (or export, under the lock): take the newest published state, if any.
void AudioEngine::adoptState(){for(auto& cache:frozenAudio)cache.adopt();
    mixes.adopt([this](const MixState& m){applyMix(m,!playing.load());});
    // The replaced state is parked for the message thread to free: read its hashes before.
    const bool hadOld=schedules.current!=nullptr;std::array<std::uint64_t,engineTrackCount> oldHashes{};if(hadOld)oldHashes=schedules.current->hashes;
    if(auto* s=schedules.adopt()){
        length=s->length;looping=s->looping;loopFrom=std::clamp(s->loopFrom,0.,length.load());loopTo=std::clamp(s->loopTo,loopFrom.load(),length.load());
        currentBeat=std::min(currentBeat.load(),length.load());loopBypassed=currentBeat.load()>=loopTo.load();publishTransport();
        for(size_t ti=0;ti<instruments.size();++ti){auto& i=*instruments[ti];i.schedule=selectedNoteTrack==(int)ti?&selectedNoteEvents:&s->schedules[ti];
            if(hadOld&&oldHashes[ti]==s->hashes[ti])continue; // same events: the cursor still points at the same place
            i.cursor=cursorAt(i,currentBeat);if(playing){i.resync=true;needsResync=true;}}
    }
}
void AudioEngine::play(bool enabled){if(exporting)return;const EngineControlLock lock(*this);
    if(selectedNoteTrack>=0){auto& instrument=*instruments[(size_t)selectedNoteTrack];instrument.schedule=schedules.current?&schedules.current->schedules[(size_t)selectedNoteTrack]:nullptr;selectedNoteTrack=-1;}
    clipPlaybackTrack=-1;stopSampleAudition();if(enabled&&currentBeat.load()>=length.load()){currentBeat=looping.load()?loopFrom.load():0;currentSeconds=mapBeatSeconds(mixes.current,currentBeat.load(),tempo.load());loopBypassed=false;}if(enabled!=playing.load())hardReset=true;playing=enabled;if(!enabled)clearMeters();needsReset=true;needsChase=enabled;publishTransport();}
void AudioEngine::playClip(int track,double from,double to){
    if(exporting||capture.active||recordingAudio||track<0||track>=engineTrackCount||!std::isfinite(from)||!std::isfinite(to))return;
    const EngineControlLock lock(*this);from=std::clamp(from,0.,length.load());to=std::clamp(to,from,length.load());if(to-from<1./960.)return;
    play(false);seek(from);clipPlaybackFrom=from;clipPlaybackTo=to;clipPlaybackLoop=true;clipPlaybackTrack=track;playing=true;hardReset=true;needsReset=true;needsChase=false;publishTransport();
}
void AudioEngine::playSelectedNotes(int track,const std::vector<Note>& notes,double at,bool repeat,bool restart){
    if(exporting||capture.active||recordingAudio||track<0||track>=engineTrackCount||notes.empty())return;
    std::vector<TimedEvent> events;double from=length.load(),to=0;
    for(const auto& note:notes){const double start=at+note.start,end=start+note.length;if(!std::isfinite(start)||!std::isfinite(end)||end<=start)continue;
        from=std::min(from,start);to=std::max(to,end);events.push_back({start,track,note.pitch,note.velocity,note.lane});events.push_back({end,track,note.pitch,0,note.lane});}
    if(events.empty())return;
    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return a.beat!=b.beat?a.beat<b.beat:a.velocity<b.velocity;});
    const EngineControlLock lock(*this);const bool keepPosition=!restart&&selectedNoteTrack==track&&playing.load();const double previous=currentBeat.load();play(false);selectedNoteEvents=std::move(events);selectedNoteTrack=track;
    instruments[(size_t)track]->schedule=&selectedNoteEvents;
    seek(keepPosition&&previous>=from&&previous<to?previous:from);clipPlaybackFrom=from;clipPlaybackTo=to;clipPlaybackLoop=repeat;clipPlaybackTrack=track;
    playing=true;hardReset=true;needsReset=true;needsChase=keepPosition;publishTransport();
}
void AudioEngine::stop(){play(false);seek(0);capture.inputOverflow=false;}
// An explicit seek beyond the loop must remain audible there until the song ends.
void AudioEngine::seek(double beat){if(exporting)return;currentBeat=std::clamp(beat,0.0,length.load());currentSeconds=mapBeatSeconds(mixes.current,currentBeat.load(),tempo.load());loopBypassed=currentBeat.load()>=loopTo.load();publishTransport();needsReset=true;needsChase=playing.load();}
void AudioEngine::setLoop(bool enabled,double from,double to){if(clipPlaybackTrack.load()>=0&&selectedNoteTrack>=0){clipPlaybackLoop=enabled;publishTransport();}const auto revision=positionRevision.load();if(!(revision&1)&&positionLoopSetting.load()==enabled&&positionLoopFrom.load()==from&&positionLoopTo.load()==to&&revision==positionRevision.load())return;looping=enabled;loopFrom=std::clamp(from,0.0,length.load());loopTo=std::clamp(to,loopFrom.load(),length.load());loopBypassed=currentBeat.load()>=loopTo.load();publishTransport();}
void AudioEngine::resetAt(double beat){currentSeconds=mapBeatSeconds(mixes.current,beat,tempo.load());if(beat<=0&&hardReset)loudness.reset();
    // Stopped or starting: a full reset (silent anyway). Playing (loop wrap, seek): release the
    // sounding notes with their natural release and keep effect tails, so the jump is click-free.
    const bool hard=!playing||hardReset;if(hard){busGraph.reset();liveTail=0;if(!capture.active){for(auto& keys:liveHeld)keys.fill(0);for(auto& pedal:livePedal)pedal.fill(false);}}
    for(auto& ptr:instruments){auto& i=*ptr;i.flushDelay();if(hard)i.reset();i.resync=false;i.cursor=cursorAt(i,beat);
        if(i.kind>=maxTracks){i.midi.clear();continue;} // FX-only racks have no scheduled MIDI destination.
        // Explicit note-offs first: many plugins ignore All Notes Off (CC 123).
        for(int n=0;n<128;++n)if(i.sounding[(size_t)n])noteOff(i,n,0);
        i.midi.addEvent(juce::MidiMessage::controllerEvent(1,64,0),0);i.midi.addEvent(juce::MidiMessage::controllerEvent(1,11,127),0);if(!needsChase){Hold released;released.cc.fill(-1);chaseControllers(i,released);}
        if(hard){i.midi.addEvent(juce::MidiMessage::allNotesOff(1),0);if(capture.active)for(int channel=0;channel<16;++channel){if(livePedal[(size_t)i.kind][(size_t)channel])i.midi.addEvent(juce::MidiMessage::controllerEvent(channel+1,64,127),0);for(int note=0;note<128;++note){auto velocity=liveHeld[(size_t)i.kind][(size_t)(channel*128+note)];if(velocity){i.midi.addEvent(juce::MidiMessage::noteOn(channel+1,note,(juce::uint8)(velocity&127)),0);if(velocity&128)i.midi.addEvent(juce::MidiMessage::noteOff(channel+1,note),0);}}}}
        if(needsChase){const auto h=holdState(i);
            chaseControllers(i,h);
            for(int n=0;n<128;++n)if(h.vel[(size_t)n]>0){chaseNote(i,h,n,beat);if(!h.pressed[(size_t)n])noteOff(i,n,h.lane[(size_t)n]);}}
    }needsReset=false;needsChase=false;needsResync=false;hardReset=false;
}
void AudioEngine::resyncAt(double beat){
    // An edit while playing: no reset. Only notes whose MIDI actually changed are released
    // or (re)struck; everything else keeps ringing untouched.
    for(auto& ptr:instruments){auto& i=*ptr;if(!i.resync)continue;i.resync=false;i.cursor=cursorAt(i,beat);const auto h=holdState(i);
        chaseControllers(i,h);
        for(int n=0;n<128;++n){const auto k=(size_t)n;const bool want=h.vel[k]>0&&h.pressed[k];
            const auto* on=h.on[k];const bool regionChanged=on&&i.soundingRegion[k]!=std::array<double,3>{on->audioOffset,on->audioDuration,on->audioBeats};
            if(i.sounding[k]&&(!want||i.soundingStart[k]!=h.start[k]||i.soundingVelocity[k]!=h.vel[k]||regionChanged))noteOff(i,n,h.lane[k]);
            if(want&&!i.sounding[k])chaseNote(i,h,n,beat);}
    }needsResync=false;
}
void AudioEngine::flushIdle(int count){
    const RenderingScope renderingScope(rendering);
    // Stopped: deliver pending note-offs to plugins now, so no voice is left hanging inside a
    // plugin until the next PLAY. Their audio is discarded (a stopped transport is silent).
    const int n=std::max(1,std::min(count,blockSize));
    for(auto& ptr:instruments){auto& i=*ptr;
        if(i.mode==2&&i.plugin&&(!i.midi.isEmpty()||i.hostedMidi[0].dirty)){
            i.scratch.setSize(i.scratch.getNumChannels(),n,false,false,true);i.scratch.clear();processHosted(i,*i.plugin,i.scratch,i.midi,currentBeat,0);
        }
        i.midi.clear();i.guitarEvents.clear();i.leadEvents.clear();}
}
void AudioEngine::setTimeSignature(int numerator,int denominator){const EngineControlLock lock(*this);timeNumerator=std::clamp(numerator,1,32);timeDenominator=(denominator>0&&(denominator&(denominator-1))==0)?std::min(64,denominator):4;}
void AudioEngine::click(float* const* output,int channels,int count,double beat,bool force){
    if(!metronome.load()&&!force){clickLeft=0;return;}
    const double samplesPerBeat=sampleRate*60./tempo.load();const double pulse=4./timeDenominator.load();double next=std::ceil(beat/pulse-1e-9)*pulse;
    // A click that falls in this block is struck in it: rounded up to the first sample of the next one it was lost, since that block starts after it.
    auto triggerAt=[&]{return next<beat+count/samplesPerBeat-1e-9*pulse?std::min(count-1,(int)std::llround((next-beat)*samplesPerBeat)):count;};int trigger=triggerAt();
    for(int s=0;s<count;++s){
        if(s==trigger){clickLeft=(int)(sampleRate*.03);clickPos=0;clickHz=((long long)std::llround(next/pulse)%timeNumerator.load()==0)?1760.:1100.;next+=pulse;trigger=triggerAt();}
        if(clickLeft<=0)continue;
        const float v=(float)(.22*std::sin(juce::MathConstants<double>::twoPi*clickHz*clickPos/sampleRate)*std::exp(-clickPos/(sampleRate*.007)));
        for(int ch=0;ch<channels;++ch)if(output[ch])output[ch][s]+=v;
        ++clickPos;--clickLeft;}
}
// Native sound targets use the same envelopes. The source remains editable; bypass
// immediately returns to its stored settings. Pitch/slice mapping is never automated.
void AudioEngine::applySoundAutomation(Instrument& i,double beat){
    if(!i.controls)return;const auto& t=*i.controls;bool active=false;
    if(i.parameters)for(const auto& lane:*i.parameters)active=active||(lane.slot==-1&&lane.curve.active());
    if(!active&&!i.soundAutomated)return;i.soundAutomated=active;
    double tone=t.tone,verb=t.reverb,chorus=t.chorus,pump=t.pump;auto sampler=t.sampler;
    if(i.parameters)for(const auto& lane:*i.parameters)if(lane.slot==-1&&lane.curve.active()){const double value=std::clamp(lane.curve.valueAt(beat),0.,1.);
        if(i.mode==0){if(lane.index==0)tone=value;else if(lane.index==1)verb=value;else if(lane.index==2)chorus=value;else if(lane.index==3)pump=value;}
        else if(i.mode==1){if(lane.index==4){sampler.filter=true;sampler.cutoff=20.*std::pow(1000.,value);}else if(lane.index==5){sampler.filter=true;sampler.resonance=value;}}}
    if(i.mode==1){if(auto* synth=dynamic_cast<SampleSynth*>(i.sampler.get()))synth->configure(sampler,t.sampleRoot,tempo.load());return;}
    if(i.mode!=0)return;i.tone=(float)tone;i.drums.setTone((float)tone);i.guitar.setTone((float)tone);i.lead.setTone((float)tone);i.bassLowPass.setCutoffFrequency((float)(100+1400*tone));
    juce::Reverb::Parameters rp;rp.roomSize=.4f;rp.wetLevel=(float)verb*.4f;rp.dryLevel=.5f;rp.width=1;i.reverb.setParameters(rp);i.chorus.setMix((float)chorus*.5f);i.reverbLevel=verb;i.chorusLevel=chorus;i.pump=pump;
}
// Hosted lanes are evaluated at exact breakpoint boundaries and bounded ramp intervals.
void AudioEngine::applyParameterAutomation(Instrument& i,double beat,int slot){
    if(i.parameters==nullptr)return;
    const size_t lanes=std::min(i.parameters->size(),(size_t)maxParameterLanes);
    for(size_t k=0;k<lanes;++k){const auto& lane=(*i.parameters)[k];if(lane.slot!=slot||!lane.curve.active()||lane.index<0)continue;
        auto* target=slot==0?(i.mode==2?i.plugin.get():nullptr):slot>0&&slot<=maxTrackEffects?i.effects[(size_t)(slot-1)].plugin.get():nullptr;if(target==nullptr)continue;
        const auto& params=target->getParameters();if(lane.index>=params.size())continue;
        float value=(float)std::clamp(lane.curve.valueAt(beat),0.,1.);auto* parameter=params[lane.index];const int steps=parameter->getNumSteps();if(parameter->isDiscrete()&&steps>1)value=std::round(value*(steps-1))/(steps-1);
        if(std::abs(value-i.parameterSent[k])<1.e-5f&&std::abs(parameter->getValue()-value)<1.e-5f)continue;
        i.parameterSent[k]=value;
        if(rendering.load(std::memory_order_relaxed)){
            // Audio thread: just set the value; the editor/host notification is
            // delivered on the message thread by flushParameterNotifications().
            parameter->setValue(value);
            const int head=parameterNotifyHead.load(std::memory_order_relaxed);
            const int next=(head+1)%parameterNotifyCapacity;
            if(next!=parameterNotifyTail.load(std::memory_order_acquire)){
                parameterNotifyQueue[(size_t)head]={i.kind,slot,lane.index};
                parameterNotifyHead.store(next,std::memory_order_release);
            }
        }else parameter->setValueNotifyingHost(value);}
}
void AudioEngine::flushParameterNotifications(){
    for(;;){
        const int tail=parameterNotifyTail.load(std::memory_order_relaxed);
        if(tail==parameterNotifyHead.load(std::memory_order_acquire))break;
        const auto notify=parameterNotifyQueue[(size_t)tail];
        parameterNotifyTail.store((tail+1)%parameterNotifyCapacity,std::memory_order_release);
        if(notify.track<0||notify.track>=engineTrackCount)continue;
        auto& instrument=*instruments[(size_t)notify.track];
        auto* plugin=notify.slot>0?(notify.slot<=maxTrackEffects?instrument.effects[(size_t)(notify.slot-1)].plugin.get():nullptr):instrument.plugin.get();
        if(!plugin)continue;
        auto& parameters=plugin->getParameters();
        if(notify.index>=0&&(size_t)notify.index<parameters.size()){auto* parameter=parameters[notify.index];parameter->setValueNotifyingHost(parameter->getValue());}
    }
}
// Split only the hosted processor: MIDI offsets, bus DSP and transport keep the
// original device-block clock. Owned work buffers also handle >32 plugin channels
// without AudioBuffer views allocating channel-pointer arrays in the callback.
void AudioEngine::processHosted(Instrument& instrument,juce::AudioPluginInstance& plugin,juce::AudioBuffer<float>& block,juce::MidiBuffer& midi,double beat,int slot){
    auto& tail=instrument.hostedTail[(size_t)slot];auto& paused=instrument.hostedPaused[(size_t)slot];
    auto smooth=[&]{for(int ch=0;ch<block.getNumChannels();++ch)for(int frame=0;frame<block.getNumSamples();++frame)if(!std::isfinite(block.getSample(ch,frame)))block.setSample(ch,frame,0);const int n=std::min(64,block.getNumSamples());if(paused&&n>1&&!exporting.load())for(int c=0;c<std::min(2,block.getNumChannels());++c)for(int j=0;j<n;++j){const float t=j/(float)(n-1);block.setSample(c,j,tail[(size_t)c]*(1-t)+block.getSample(c,j)*t);}if(block.getNumSamples()>0)for(int c=0;c<std::min(2,block.getNumChannels());++c)tail[(size_t)c]=block.getSample(c,block.getNumSamples()-1);};
    auto& state=instrument.hostedMidi[(size_t)slot];
    const juce::ScopedTryLock processorLock(plugin.getCallbackLock());
    if(!processorLock.isLocked()||plugin.isSuspended()){
        state.observe(midi);state.dirty=true;
        const bool first=!paused;if(slot==0)block.clear();paused=first;smooth();paused=true;
        return;
    }
    if(state.dirty){
        instrument.recoveryMidi.clear();state.restore(instrument.recoveryMidi);
        instrument.recoveryMidi.addEvents(midi,0,block.getNumSamples(),0);midi.swapWith(instrument.recoveryMidi);state.dirty=false;
    }
    state.observe(midi); // before processBlock, which may consume or replace its MIDI
    state.sentNotes=state.notes;

    bool automated=false;if(instrument.parameters)for(const auto& lane:*instrument.parameters)automated=automated||(lane.slot==slot&&lane.index>=0&&lane.index<plugin.getParameters().size()&&lane.curve.active());
    auto detector=[&](int offset){const int source=nativeCompressorDetectorSource(&plugin);setNativeCompressorDetector(&plugin,source>=0&&source<maxTracks?detectorSignals[(size_t)source].data()+offset:nullptr);};
    if(!automated){detector(0);plugin.processBlock(block,midi);smooth();paused=false;return;}
    const double samplesPerBeat=sampleRate*60./tempo.load();const int channels=block.getNumChannels();
    for(int offset=0;offset<block.getNumSamples();){const double at=beat+offset/samplesPerBeat;int n=std::min(64,block.getNumSamples()-offset);
        for(const auto& lane:*instrument.parameters){if(lane.slot!=slot||!lane.curve.active()||lane.index<0||lane.index>=plugin.getParameters().size())continue;
            auto next=std::upper_bound(lane.curve.points.begin(),lane.curve.points.end(),at+1e-10,[](double b,const auto& point){return b<point.beat;});
            if(next!=lane.curve.points.end()&&(next->beat-at)*samplesPerBeat<n)n=std::min(n,std::max(1,(int)std::ceil((next->beat-at)*samplesPerBeat-1e-8)));
        }
        instrument.automationBlock.setSize(channels,n,false,false,true);for(int c=0;c<channels;++c)instrument.automationBlock.copyFrom(c,0,block,c,offset,n);
        instrument.automationMidi.clear();instrument.automationMidi.addEvents(midi,offset,n,-offset);applyParameterAutomation(instrument,at,slot);pluginBeatOffset=offset/samplesPerBeat;detector(offset);plugin.processBlock(instrument.automationBlock,instrument.automationMidi);pluginBeatOffset=0;
        for(int c=0;c<channels;++c)block.copyFrom(c,offset,instrument.automationBlock,c,0,n);offset+=n;
    }
    smooth();paused=false;
}
static bool delayStorageMissing(const Instrument& i){return i.delay>0&&(i.delayLine.getNumChannels()<2||i.delayLine.getNumSamples()<=i.delay);}
void AudioEngine::prepareDelayLines(){latencySignature=0;   // the next block recomputes the compensation

    refreshLatencies();sidechainRouting(instruments,true);refreshLatencies();
    for(auto& ptr:instruments){auto& i=*ptr;if(delayStorageMissing(i)){int capacity=2;while(capacity<=i.delay)capacity*=2;i.delayLine.setSize(2,capacity);}else if(i.delay==0&&i.delayLine.getNumSamples()>0)i.delayLine.setSize(0,0);}
    int returns=0;if(mixes.current&&mixes.current->returnChains)for(int b=0;b<2;++b)returns=std::max(returns,instrumentLatency(*instruments[(size_t)(returnEffectTrack+b)]));
    returns=std::min(returns,Instrument::maxDelay-1);busGraph.prepareReturnDelay(returns);busGraph.setReturnLatency(returns);
    delayStorageNeeded=false;
}
void AudioEngine::refreshLatencies(){for(int ti=0;ti<maxTracks;++ti){auto& i=*instruments[(size_t)ti];const auto* cache=frozenAudio[(size_t)ti].current;i.frozenActive=cache&&i.controls&&cache->session==i.controls->session&&cache->asset&&cache->asset->frames>1;}
    if(sidechainRouting(instruments,false))delayStorageNeeded=true;
    // Plugin delay compensation: instrument + insert latency, every other track delayed to match.
    int maxLatency=0,returnLatency=0;
    for(auto& ptr:instruments){auto& i=*ptr;i.latency=instrumentLatency(i);if(i.kind<maxTracks)maxLatency=std::max(maxLatency,i.latency);else if(isReturnTrack(i.kind))returnLatency=std::max(returnLatency,i.latency);}
    if(!mixes.current||!mixes.current->returnChains)returnLatency=0;
    latencyLimited=maxLatency>Instrument::maxDelay-1||returnLatency>Instrument::maxDelay-1||instruments[(size_t)masterEffectTrack]->latency>Instrument::maxDelay-1;
    maxLatency=std::min(maxLatency,Instrument::maxDelay-1);returnLatency=std::min(returnLatency,Instrument::maxDelay-1);
    reportedLatency=maxLatency+returnLatency+std::min(instruments[(size_t)masterEffectTrack]->latency,Instrument::maxDelay-1);
    if(busGraph.needsReturnDelay(returnLatency))delayStorageNeeded=true;busGraph.setReturnLatency(returnLatency);
    for(auto& ptr:instruments){auto& i=*ptr;const int next=i.kind==masterEffectTrack?0:std::clamp((isReturnTrack(i.kind)?returnLatency:maxLatency)-i.latency,0,Instrument::maxDelay-1);if(next!=i.delay)i.flushDelay();i.delay=next;if(delayStorageMissing(i)||(i.delay==0&&i.delayLine.getNumSamples()>0))delayStorageNeeded=true;}

}
void AudioEngine::captureSpectrum(int track,const juce::AudioBuffer<float>& block,int count,bool processed){
    if(count<=0||spectrumTrack.load(std::memory_order_relaxed)!=track||!spectrumStorage)return;
    auto& storage=*spectrumStorage;
    const auto write=storage.write.load(std::memory_order_relaxed);
    const int channels=block.getNumChannels();
    count=std::min(count,block.getNumSamples());
    for(int ch=0;ch<2;++ch)for(int i=0;i<count;++i){
        const float value=channels>0?block.getSample(std::min(ch,channels-1),i):0.f;
        storage.samples[(processed?2:0)+ch][(write+(std::uint32_t)i)&(std::uint32_t)(spectrumCapacity-1)].store(value,std::memory_order_relaxed);
    }
    if(processed)storage.write.store(write+(std::uint32_t)count,std::memory_order_release);
}
void AudioEngine::readSpectrum(int track,std::vector<float>& pre,std::vector<float>& post,int count,bool stereo) const {
    const int n=std::clamp(count,0,spectrumCapacity),channels=stereo?2:1;
    pre.assign((size_t)(n*channels),0.f);post.assign((size_t)(n*channels),0.f);
    if(n<=0||spectrumTrack.load(std::memory_order_acquire)!=track||!spectrumStorage)return;
    const auto& storage=*spectrumStorage;
    const auto write=storage.write.load(std::memory_order_acquire);
    for(int ch=0;ch<channels;++ch)for(int i=0;i<n;++i){
        const auto index=(write-(std::uint32_t)(n-i))&(std::uint32_t)(spectrumCapacity-1);
        const size_t out=(size_t)(ch*n+i);
        pre[out]=storage.samples[ch][index].load(std::memory_order_relaxed);
        post[out]=storage.samples[2+ch][index].load(std::memory_order_relaxed);
    }
}

struct AudioEngine::AnalysisCapture {
    juce::File directory;
    std::vector<int> selected;
    std::array<juce::AudioBuffer<float>,maxTracks> audio;
    std::vector<std::unique_ptr<juce::AudioFormatWriter>> writers;
    int latency=0;juce::int64 written=0;bool complete=false;
    ~AnalysisCapture(){writers.clear();if(!complete){directory.getChildFile("mix.wav").deleteFile();for(int track:selected)directory.getChildFile("track-"+juce::String(track)+".wav").deleteFile();}}
};
void AudioEngine::render(float* const* output,int channels,int count,double beat,int onlyTrack,bool scheduled,AnalysisCapture* analysisCapture,double until){
    const juce::ScopedNoDenormals noDenormals;
    RenderingScope renderingScope(rendering);
    const int clipSource=exporting.load()?-1:clipPlaybackTrack.load();
    const double samplesPerBeat=sampleRate*60./tempo.load(),end=std::min(beat+count/samplesPerBeat,until);
    const bool dry=dryRender;busGraph.begin(count,onlyTrack>=0||dry);
    if(analysisCapture)for(int track:analysisCapture->selected)analysisCapture->audio[(size_t)track].clear(0,count);
    std::uint32_t sidechainMask=0;
    for(const auto& inst:instruments)for(int k=0;k<inst->effectCount;++k){const int slot=inst->effectOrder[(size_t)k]-1;if(auto* fx=inst->effects[(size_t)slot].plugin.get()){const int src=nativeCompressorDetectorSource(fx);if(src>=0&&src<maxTracks)sidechainMask|=(1u<<src);}}
    if(sidechainMask)for(int ti=0;ti<maxTracks;++ti)if(sidechainMask&(1u<<ti))std::fill(detectorSignals[(size_t)ti].begin(),detectorSignals[(size_t)ti].begin()+count,0.f);
    bool anySolo=false;for(auto& i:instruments)anySolo=anySolo||i->solo;
    {   // plugin delay compensation is recomputed only when the instruments, their inserts, their reported latencies
        // or the mix change, not on every block (so its delays flush only then)
        std::uint64_t signature=(std::uint64_t)reinterpret_cast<std::uintptr_t>(mixes.current);
        for(size_t ti=0;ti<instruments.size();++ti){const auto& i=*instruments[ti];auto add=[&](std::uint64_t v){signature=(signature^v)*1099511628211ULL;};
            add((std::uint64_t)instrumentLatency(i));add((std::uint64_t)reinterpret_cast<std::uintptr_t>(i.plugin.get()));add((std::uint64_t)reinterpret_cast<std::uintptr_t>(i.sampler.get()));add((std::uint64_t)i.mode);add((std::uint64_t)i.effectCount);
            for(int k=0;k<i.effectCount;++k){add((std::uint64_t)i.effectOrder[(size_t)k]);}for(const auto& fx:i.effects)add((std::uint64_t)reinterpret_cast<std::uintptr_t>(fx.plugin.get()));
            if(ti<frozenAudio.size())add((std::uint64_t)reinterpret_cast<std::uintptr_t>(frozenAudio[ti].current));}
        if(signature!=latencySignature){latencySignature=signature;refreshLatencies();}
    }
    // Master automation: one gain per sample for every track (the buffer is allocated once).
    const bool masterActive=!dry&&masterAutomation&&masterAutomation->active()&&count<=(int)masterGains.size();
    if(masterActive)masterAutomation->render(masterGains.data(),count,beat,1./samplesPerBeat);
    for(int ti=0;ti<engineTrackCount;++ti){if(ti>=maxTracks||(onlyTrack>=0&&ti!=onlyTrack))continue;auto& i=*instruments[(size_t)ti];const auto& schedule=eventsOf(i);int queued=i.midi.getNumEvents();bool dense=queued>16384;
        while(scheduled&&(clipSource<0||ti==clipSource)&&i.cursor<schedule.size()&&schedule[i.cursor].beat<end){if(queued>=16384){dense=true;i.cursor=cursorAt(i,end);break;}++queued;const auto& e=schedule[i.cursor++];if(e.beat<beat-1e-8||(laneMuted(i,e)&&(e.controller>=0||e.velocity>0||!i.sounding[(size_t)std::clamp(e.pitch,0,127)])))continue;int at=std::clamp((int)std::llround((e.beat-beat)*samplesPerBeat),0,count-1);
            if(i.mode==1&&e.velocity>0&&e.controller<0&&e.audioOffset>=0)SampleSynth::addRegionEvent(i.midi,at,e.pitch,e.velocity,e.audioOffset,e.audioDuration,e.fadeIn,e.fadeOut,e.reverse);
            else i.midi.addEvent(e.controller==128?juce::MidiMessage::pitchWheel(1,e.velocity):e.controller>=0?juce::MidiMessage::controllerEvent(1,e.controller,e.velocity):e.velocity?juce::MidiMessage::noteOn(1,e.pitch,(juce::uint8)e.velocity):juce::MidiMessage::noteOff(1,e.pitch),at);
            if(e.controller==128)i.timelineWheel=true;else if(e.controller>=0&&e.controller<128)i.timelineCC[(size_t)e.controller]=true;
            if(e.controller<0){const auto k=(size_t)std::clamp(e.pitch,0,127);i.sounding[k]=e.velocity>0;if(e.velocity>0){i.soundingRegion[k]={e.audioOffset,e.audioDuration,e.audioBeats};i.soundingStart[k]=e.beat;i.soundingVelocity[k]=e.velocity;++i.noteOns;}}
            if(ti==3&&i.mode==0&&e.controller<0)i.guitarEvents.push_back({at,e.pitch,e.velocity/127.f,e.lane});
            if(ti==leadTrack&&i.mode==0&&e.controller<0)i.leadEvents.push_back({at,e.pitch,e.velocity/127.f,e.lane});
        }
        if(dense){
            // Bound work and MIDI storage for malformed/dense schedules. Recover only this
            // track; unrelated instruments and the transport keep running.
            i.releaseVoices();for(int note=0;note<128;++note)if(i.sounding[(size_t)note])i.midi.addEvent(juce::MidiMessage::noteOff(1,note),0);
            for(int channel=0;channel<16;++channel){for(int note=0;note<128;++note)if(liveHeld[(size_t)ti][(size_t)(channel*128+note)])i.midi.addEvent(juce::MidiMessage::noteOff(channel+1,note),0);i.midi.addEvent(juce::MidiMessage::allSoundOff(channel+1),0);}
            liveHeld[(size_t)ti].fill(0);livePedal[(size_t)ti].fill(false);i.sounding.fill(false);capture.inputOverflow=true;
        }
        // Resized in place (never reallocated: prepare() sized it for the whole block), even with >32 plugin channels.
        i.scratch.setSize(i.scratch.getNumChannels(),count,false,false,true);auto& block=i.scratch;block.clear();
        i.effectMidi.clear();if(i.effectCount>0)for(auto event:i.midi){
            if(SampleSynth::isRegionEvent(event.data,event.numBytes))i.effectMidi.addEvent(juce::MidiMessage::noteOn(1,event.data[6],(juce::uint8)event.data[7]),event.samplePosition);
            else i.effectMidi.addEvent(event.data,event.numBytes,event.samplePosition);
        }
        applySoundAutomation(i,beat);
        const auto ordered=[](const auto& a,const auto& b){if(a.sample!=b.sample)return a.sample<b.sample;if((a.velocity<=0)!=(b.velocity<=0))return a.velocity<=0;return a.note<b.note;};
        if(i.guitarEvents.size()>1&&!std::is_sorted(i.guitarEvents.begin(),i.guitarEvents.end(),ordered))std::sort(i.guitarEvents.begin(),i.guitarEvents.end(),ordered);
        if(i.leadEvents.size()>1&&!std::is_sorted(i.leadEvents.begin(),i.leadEvents.end(),ordered))std::sort(i.leadEvents.begin(),i.leadEvents.end(),ordered);
        if(i.guitarEvents.dropped){i.guitar.allNotesOff();i.guitarEvents.clear();capture.inputOverflow=true;}
        if(i.leadEvents.dropped){i.lead.allNotesOff();i.leadEvents.clear();capture.inputOverflow=true;}
        const auto* frozen=ti<maxTracks?frozenAudio[(size_t)ti].current:nullptr;const bool frozenPlaying=frozen&&i.controls&&frozen->session==i.controls->session&&frozen->asset&&frozen->asset->frames>1;
        if(frozenPlaying){if(scheduled)for(int s=0;s<count;++s){const double at=(beat+s/samplesPerBeat)*60./frozen->bpm*frozen->rate;const int n=(int)at;if(n<0||n+1>=frozen->asset->audio.getNumSamples())continue;const float fraction=(float)(at-n);for(int ch=0;ch<2;++ch){const auto* source=frozen->asset->audio.getReadPointer(std::min(ch,frozen->asset->audio.getNumChannels()-1));block.setSample(ch,s,(source[n]+fraction*(source[n+1]-source[n]))*(float)frozen->gain);}}}
        else if(i.mode==2&&i.plugin)processHosted(i,*i.plugin,block,i.midi,beat,0);
        else if(i.mode==1){if(i.sampler)static_cast<SampleSynth*>(i.sampler.get())->renderNextBlock(block,i.midi,0,count);}
        else if(i.mode==0){if(ti<3||isManualTrack(ti))i.synth.renderNextBlock(block,i.midi,0,count);else if(ti==3)i.guitar.render(block,i.guitarEvents,i.guitarLevels);else if(ti==leadTrack)i.lead.render(block,i.leadEvents,i.guitarLevels);else i.drums.render(block,i.midi,i.drumNotes,i.drumLevels,i.drumSamples);}
        if(i.mode==1)pitchMonitor.push(ti,block.getReadPointer(0),block.getNumChannels()>1?block.getReadPointer(1):nullptr,count,sampleRate);
        publishActiveNotes(ti);
        if(i.outputs==1&&block.getNumChannels()>1)block.copyFrom(1,0,block,0,0,count); // mono instrument: both sides
        if(i.mode==0){
            juce::dsp::AudioBlock<float> stereo(block.getArrayOfWritePointers(),2,(size_t)count);juce::dsp::ProcessContextReplacing<float> context(stereo);const bool sub=i.controls&&i.controls->sub;if(ti==1||sub)i.bassLowPass.process(context);if(i.controls&&(i.chorusLevel>0||i.chorusFade>0)){i.chorus.process(context);if(i.chorusLevel>0)i.chorusFade=(int)(.05*sampleRate);else if((i.chorusFade-=count)<=0){i.chorusFade=0;i.chorus.reset();}}   /* chorus off: its delay lines (set per sample) are skipped entirely */
            if(i.controls&&(i.reverbLevel>0||i.reverbFade>0)){i.reverb.processStereo(block.getWritePointer(0),block.getWritePointer(1),count);if(i.reverbLevel>0)i.reverbFade=(int)(.05*sampleRate);else if((i.reverbFade-=count)<=0){i.reverbFade=0;i.reverb.reset();}}   /* down to zero: 50 ms more, so the levels glide out (no cut), then cleared */   /* at zero the guide reverb is unity: skipped, as the chorus */
            if(i.pump>0){static const double rates[]{1,.5,2,.25};const auto& kick=eventsOf(*instruments[4]);
                // Kick source: the last kick at or before the block start is found once, then each
                // sample only steps over the kicks it passes (times grow through the block).
                auto next=kick.begin();bool hasKick=false;double lastKick=0;
                if(i.pumpSource==1){next=std::upper_bound(kick.begin(),kick.end(),beat,[](double t,const TimedEvent& e){return t<e.beat;});for(auto it=next;it!=kick.begin();){--it;if(it->controller<0&&it->velocity>0){hasKick=true;lastKick=it->beat;break;}}}
                const double release=std::max(.05,i.pumpRelease),decay=std::exp(-1./samplesPerBeat/release);double env=-1,prevPhase=-1;   /* the duck's release, one exp per block: it decays by a fixed ratio per sample and restarts exactly when the phase does */
                for(int sample=0;sample<count;++sample){const double time=beat+sample/samplesPerBeat;double phase=std::fmod(time,rates[std::clamp(i.pumpRate,0,3)]);if(i.pumpSource==1){for(;next!=kick.end()&&!(time<next->beat);++next)if(next->controller<0&&next->velocity>0){hasKick=true;lastKick=next->beat;}phase=hasKick?time-lastKick:100;}
                    if(env<0||phase<prevPhase||phase-prevPhase>1.5/samplesPerBeat)env=std::exp(-phase/release);else env*=decay;prevPhase=phase;const float gain=(float)(1-i.pump*env);for(int ch=0;ch<2;++ch)block.setSample(ch,sample,block.getSample(ch,sample)*gain);}}
        }
        if(sidechainMask&(1u<<ti)){
            if(!i.mute&&(!anySolo||i.solo)){auto& detector=detectorSignals[(size_t)ti];const float* l=block.getReadPointer(0);const float* r=block.getNumChannels()>1?block.getReadPointer(1):l;
                for(int n=0;n<count;++n)detector[(size_t)n]=std::max(std::abs(l[n]),std::abs(r[n]));}
        }
    }
    for(int ti=0;ti<maxTracks;++ti){if(onlyTrack>=0&&ti!=onlyTrack)continue;auto& i=*instruments[(size_t)ti];auto& block=i.scratch;
        const auto* frozen=frozenAudio[(size_t)ti].current;const bool frozenPlaying=frozen&&i.controls&&frozen->session==i.controls->session&&frozen->asset&&frozen->asset->frames>1;
        for(int k=0;!frozenPlaying&&!dry&&k<i.effectCount;++k){const int slot=i.effectOrder[(size_t)k];auto* fx=i.effects[(size_t)(slot-1)].plugin.get();if(!fx)continue;const bool native=setNativeCompressorBypass(fx,i.effectBypass[(size_t)(slot-1)]);if(!native&&i.effectBypass[(size_t)(slot-1)])continue;
            if(i.effectInputs[(size_t)(slot-1)]==1)for(int sample=0;sample<count;++sample)block.setSample(0,sample,.5f*(block.getSample(0,sample)+block.getSample(1,sample)));
            i.chainMidi.clear();i.chainMidi.addEvents(i.effectMidi,0,count,0);processHosted(i,*fx,block,i.chainMidi,beat,slot);
            if(i.effectOutputs[(size_t)(slot-1)]==1)block.copyFrom(1,0,block,0,0,count);}

        if(i.controls&&i.controls->sub&&block.getNumChannels()>1)for(int s=0;s<count;++s){const float mid=.5f*(block.getSample(0,s)+block.getSample(1,s));block.setSample(0,s,mid);block.setSample(1,s,mid);}   // a sub-bass part leaves its chain mono
        captureSpectrum((int)ti,block,count,false);
        if(!dry)i.strip.process(block,count);
        captureSpectrum((int)ti,block,count,true);
        i.applyDelay(block,count);
        i.midi.clear();i.guitarEvents.clear();i.leadEvents.clear();
        const bool audible=onlyTrack>=0?ti==onlyTrack:(!i.mute&&(!anySolo||i.solo));
        float meter=0,side[2]{};
        // A track with nothing sounding in this block costs nothing more: its gains move on, its meters read zero.
        const bool silent=audible&&block.getMagnitude(0,count)==0.f;
        if(audible&&!silent){const bool detectorSource=busGraph.detects((int)ti);auto* mixed=i.mixScratch.data();if(i.volume&&i.volume->enabled&&!i.volume->points.empty())i.volume->render(i.volumeGains.data(),count,beat,1./samplesPerBeat);else std::fill(i.volumeGains.begin(),i.volumeGains.begin()+count,1.f);

            // Pan automation: its own pan law per sample (as the static pan), on gain * master.
            const bool panActive=i.panAutomation&&i.panAutomation->active();
            if(panActive){i.panAutomation->render(i.panRight.data(),count,beat,1./samplesPerBeat);for(int s=0;s<count;++s){const double pan=panFromAutomation(i.panRight[(size_t)s]);const float base=i.baseGain.getNextValue();i.panLeft[(size_t)s]=base*(float)std::min(1.,1.-pan);i.panRight[(size_t)s]=base*(float)std::min(1.,1.+pan);}}
            else i.baseGain.skip(count);
            for(int ch=0;ch<std::min(2,channels);++ch){if(!output[ch]){(ch==0?i.leftGain:i.rightGain).skip(count);continue;}auto* in=block.getReadPointer(std::min(ch,block.getNumChannels()-1));auto& gain=ch==0?i.leftGain:i.rightGain;
                if(panActive){gain.skip(count);const auto& pg=ch==0?i.panLeft:i.panRight;for(int s=0;s<count;++s){const float v=in[s]*pg[(size_t)s]*i.volumeGains[(size_t)s];mixed[s]=v;if(analysisCapture&&analysisCapture->audio[(size_t)ti].getNumChannels())analysisCapture->audio[(size_t)ti].setSample(ch,s,v);if(detectorSource)busGraph.source(ti,s,v);side[ch]=std::max(side[ch],std::abs(v));}busGraph.addBlock(ch,mixed,count,i.group,i.sends);meter=std::max(meter,side[ch]);continue;}
                for(int s=0;s<count;++s){const float v=in[s]*gain.getNextValue()*i.volumeGains[(size_t)s];mixed[s]=v;if(analysisCapture&&analysisCapture->audio[(size_t)ti].getNumChannels())analysisCapture->audio[(size_t)ti].setSample(ch,s,v);if(detectorSource)busGraph.source(ti,s,v);side[ch]=std::max(side[ch],std::abs(v));}busGraph.addBlock(ch,mixed,count,i.group,i.sends);meter=std::max(meter,side[ch]);}
        }else{i.leftGain.skip(count);i.rightGain.skip(count);i.baseGain.skip(count);}
        meters[(size_t)ti]=meter;sideMeters[(size_t)ti][0]=side[0];sideMeters[(size_t)ti][1]=side[1];if(meter>=1.f)trackClip[(size_t)ti].store(true);
    }
    if(dry)for(int b=0;b<2;++b)busGraph.returnBuffer(b).clear(0,count);   // dry: the sends reach no return
    else if(mixes.current&&mixes.current->returnChains){for(int b=0;b<2;++b){auto& rack=*instruments[(size_t)(returnEffectTrack+b)];auto& block=rack.scratch;block.setSize(block.getNumChannels(),count,false,false,true);block.clear();for(int c=0;c<2;++c)block.copyFrom(c,0,busGraph.returnBuffer(b),c,0,count);
        for(int k=0;k<rack.effectCount;++k){const int slot=rack.effectOrder[(size_t)k];auto* fx=rack.effects[(size_t)(slot-1)].plugin.get();if(!fx)continue;const bool native=setNativeCompressorBypass(fx,rack.effectBypass[(size_t)(slot-1)]);if(!native&&rack.effectBypass[(size_t)(slot-1)])continue;if(rack.effectInputs[(size_t)(slot-1)]==1)for(int n=0;n<count;++n)block.setSample(0,n,.5f*(block.getSample(0,n)+block.getSample(1,n)));rack.chainMidi.clear();processHosted(rack,*fx,block,rack.chainMidi,beat,slot);if(rack.effectOutputs[(size_t)(slot-1)]==1)block.copyFrom(1,0,block,0,0,count);}
        rack.applyDelay(block,count);for(int c=0;c<2;++c)busGraph.returnBuffer(b).copyFrom(c,0,block,c,0,count);
    }}
    busGraph.finish(output,channels,count,masterActive?masterGains.data():nullptr);
    // Full mixes and live clip previews pass through the master inserts; stems stay dry of master inserts.
    if(!dry&&(onlyTrack<0||clipSource>=0)&&(instruments[(size_t)masterEffectTrack]->effectCount>0||instruments[(size_t)masterEffectTrack]->strip.engaged())){auto& rack=*instruments[(size_t)masterEffectTrack];auto& block=rack.scratch;block.setSize(block.getNumChannels(),count,false,false,true);block.clear();
        for(int ch=0;ch<std::min(channels,2);++ch)if(output[ch])block.copyFrom(ch,0,output[ch],count);
        // A mono device supplies one real side; duplicate it before a stereo or mono insert.
        if(channels==1&&output[0])block.copyFrom(1,0,block,0,0,count);
        rack.strip.process(block,count);
        for(int k=0;k<rack.effectCount;++k){const int slot=rack.effectOrder[(size_t)k];auto* fx=rack.effects[(size_t)(slot-1)].plugin.get();if(!fx)continue;const bool native=setNativeCompressorBypass(fx,rack.effectBypass[(size_t)(slot-1)]);if(!native&&rack.effectBypass[(size_t)(slot-1)])continue;
            if(rack.effectInputs[(size_t)(slot-1)]==1)for(int sample=0;sample<count;++sample)block.setSample(0,sample,.5f*(block.getSample(0,sample)+block.getSample(1,sample)));
            rack.chainMidi.clear();processHosted(rack,*fx,block,rack.chainMidi,beat,slot);
            if(rack.effectOutputs[(size_t)(slot-1)]==1)block.copyFrom(1,0,block,0,0,count);}
        for(int ch=0;ch<std::min(channels,2);++ch)if(output[ch])juce::FloatVectorOperations::copy(output[ch],block.getReadPointer(ch),count);
    }
    for(int ch=0;ch<channels;++ch)if(output[ch])for(int n=0;n<count;++n)if(!std::isfinite(output[ch][n]))output[ch][n]=0;
    loudness.process(output,channels,count);
}
void AudioEngine::prepareBuses(double rate,int block){latencySignature=0;for(auto& detector:detectorSignals)detector.resize((size_t)block);loudness.prepare(rate);busGraph.prepare(rate,block);if(mixes.current)busGraph.configure(mixes.current->buses,mixes.current->tempo,mixes.current->master,true,mixes.current->returnChains);}
void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* d){
    const EngineControlLock lock(*this);
    if(recordingAudio&&audioRecorder){audioRecorder->rateChanged=true;audioRecordFault=true;}
    deviceRate=std::isfinite(d->getCurrentSampleRate())&&d->getCurrentSampleRate()>0?d->getCurrentSampleRate():44100;
    deviceBlock=std::max(16,d->getCurrentBufferSizeSamples());
    // An export retains its own preparation, but must restore the latest device settings.
    deviceOutputLatency=d->getOutputLatencyInSamples();deviceInputLatency=d->getInputLatencyInSamples();
    if(exporting)return;
    sampleRate=deviceRate;blockSize=deviceBlock;publishTransport();prepareBuses(sampleRate,blockSize);
    for(auto& i:instruments){i->prepare(sampleRate,blockSize);i->sounding.fill(false);}
    needsReset=true;needsChase=playing.load();hardReset=true;
}
void AudioEngine::audioDeviceStopped(){stopSampleAudition();const EngineControlLock lock(*this);if(recordingAudio&&audioRecorder){audioRecorder->rateChanged=true;audioRecordFault=true;}if(exporting)return;clearMeters();for(auto& i:instruments){i->reset();i->sounding.fill(false);}}
void AudioEngine::audioDeviceIOCallbackWithContext(const float* const* input,int inputChannels,float* const* output,int channels,int count,const juce::AudioIODeviceCallbackContext&){
    if(count<=0)return;
    for(int ch=0;ch<channels;++ch)if(output[ch])juce::FloatVectorOperations::clear(output[ch],count);
    const double now=juce::Time::getMillisecondCounterHiRes()*.001;previousInputBlockTime=inputBlockTime>0?inputBlockTime:now-count/positionRate.load();inputBlockTime=now;
    captureAudio(input,inputChannels,count,AudioSource::input);
    if(maintenance.load()||processing.exchange(true)){finalizeOutput(output,channels,count);return;}
    const ProcessingScope scope{processing};const auto callbackStartTicks=juce::Time::getHighResolutionTicks();struct OutputScope {AudioEngine& engine;float* const* output;int channels,count;juce::int64 startTicks;~OutputScope(){engine.finalizeOutput(output,channels,count);const double elapsed=juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks()-startTicks);const double budget=std::max(1e-6,count/std::max(8000.,engine.positionRate.load()));const float pct=(float)std::clamp((elapsed/budget)*100.,0.,100.);const float prev=engine.cpuLoadPct.load(std::memory_order_relaxed);engine.cpuLoadPct.store(prev*.85f+pct*.15f,std::memory_order_relaxed);}} finishOutput{*this,output,channels,count,callbackStartTicks};if(maintenance.load())return;
    mixPreview(output,channels,count);if(exporting)return;
    adoptState();
    if(needsReset)resetAt(currentBeat);else if(needsResync&&playing)resyncAt(currentBeat);
    prepareLiveInput(count);
    const bool audition=auditioning.load();
    if(audition){pendingLiveCursor=pendingLiveCount;mixSampleAudition(output,channels,count);}
    if(!audition&&!playing){processLive(std::min(count,blockSize),currentBeat,false);bool voices=false;for(auto& i:instruments)voices=voices||(i->sampler&&voicesActive(*i->sampler))||voicesActive(i->synth);if(voices)liveTail=std::max(liveTail,(int)sampleRate*2);if(capture.monitor||liveTail>0||pendingLiveCursor<pendingLiveCount){int done=0;while(done<count){int n=std::min(blockSize,count-done);float* pointers[2]{};const int used=std::min(channels,2);for(int ch=0;ch<used;++ch)pointers[ch]=output[ch]?output[ch]+done:nullptr;if(done>0){inputSegmentOffset=done;processLive(n,currentBeat,false);}render(pointers,used,n,currentBeat,-1,false);done+=n;}liveTail=std::max(0,liveTail-count);}else{flushIdle(count);clearMeters();return;}}
    int done=0;
    while(!audition&&done<count&&playing){double beat=currentBeat;
        if(capture.active&&capture.countIn>0){const double remaining=capture.countIn.load();const int n=std::min({blockSize,count-done,std::max(1,(int)std::ceil(remaining*sampleRate*60/tempo.load()))});float* pointers[2]{};const int used=std::min(2,channels);for(int c=0;c<used;++c)pointers[c]=output[c]?output[c]+done:nullptr;inputSegmentOffset=done;processLive(n,beat,false);render(pointers,used,n,beat,-1,false);click(pointers,used,n,-remaining,true);capture.countIn=std::max(0.,remaining-n*tempo.load()/(sampleRate*60));done+=n;if(capture.countIn<=0){recordWallStart=juce::Time::getMillisecondCounterHiRes()*.001;chaseRecord=true;}continue;}
        const int soloClip=clipPlaybackTrack.load();const double from=soloClip>=0?clipPlaybackFrom.load():loopFrom.load();const bool hasLoop=soloClip>=0?clipPlaybackLoop.load():(looping.load()&&!loopBypassed.load()&&loopTo.load()-from>=1./960.);double boundary=soloClip>=0?clipPlaybackTo.load():hasLoop?loopTo.load():length.load();
        if(beat>=boundary-1e-9){if(hasLoop){currentBeat=from;needsChase=soloClip<0;resetAt(from);continue;}playing=false;needsReset=true;resetAt(beat);flushIdle(count-done);break;}
        // The last block of a turn ends on a whole sample, up to one past the loop's end: what starts exactly there belongs to the next turn, not to this one
        // (it was struck twice, one sample apart, at every turn).
        // clamp before the cast: a long valid song at a high rate exceeds INT_MAX frames
        // MASTER TEMPO lane: the tempo of each sub-block (at most 256 frames, so a ramp moves smoothly).
        const bool lane=mixes.current&&mixes.current->tempoAutomation.active();
        if(lane){tempo=bpmFromAutomation(mixes.current->tempoAutomation.valueAt(beat));busGraph.setTempo(tempo.load());laneTempo=true;}else if(laneTempo){if(mixes.current){tempo=mixes.current->tempo;busGraph.setTempo(tempo.load());}laneTempo=false;}
        const int remain=(int)std::clamp(std::ceil((boundary-beat)*sampleRate*60./tempo.load()),1.,(double)std::max(1,blockSize));int n=std::min({count-done,blockSize,remain,lane?256:blockSize});
        float* pointers[2]{};int used=std::min(2,channels);for(int ch=0;ch<used;++ch)pointers[ch]=output[ch]?output[ch]+done:nullptr;
        if(capture.active&&chaseRecord)chaseLiveRecord(beat);inputSegmentOffset=done;processLive(n,beat,capture.active.load());render(pointers,used,n,beat,soloClip,true,nullptr,hasLoop||soloClip>=0?boundary-1e-9:std::numeric_limits<double>::max());if(capture.active)capture.elapsed=capture.elapsed.load()+n*tempo.load()/(sampleRate*60);click(pointers,used,n,beat);currentBeat=beat+n*tempo.load()/(sampleRate*60.);currentSeconds=currentSeconds.load()+n/sampleRate;done+=n;
    }
    // Finalization also covers stopped preview, audition and all early returns.
}
void AudioEngine::finalizeOutput(float* const* output,int channels,int count){
    float outputPeak=0,sides[2]{};for(int ch=0;ch<channels;++ch)if(output[ch])for(int s=0;s<count;++s){if(!std::isfinite(output[ch][s])){output[ch][s]=0;masterClip=true;}const float v=std::abs(output[ch][s]);outputPeak=std::max(outputPeak,v);sides[std::min(ch,1)]=std::max(sides[std::min(ch,1)],v);}
    masterMeter=outputPeak;masterSides[0]=sides[0];masterSides[1]=channels>1?sides[1]:sides[0];if(outputPeak>=1)masterClip=true;
    captureAudio(const_cast<const float* const*>(output),channels,count,AudioSource::master);
}
juce::Optional<juce::AudioPlayHead::PositionInfo> AudioEngine::getPosition() const{
    PositionInfo p;const double beat=currentBeat.load()+pluginBeatOffset.load(),bpm=tempo.load();double rate=44100,from=0,to=0;bool loop=false;
    for(int attempt=0;attempt<3;++attempt){const auto before=positionRevision.load();if(before&1)continue;rate=positionRate.load();from=positionLoopFrom.load();to=positionLoopTo.load();loop=positionLooping.load();if(before==positionRevision.load())break;}
    const int numerator=timeNumerator.load(),denominator=timeDenominator.load();const double bar=numerator*4./denominator;
    const double secs=laneTempo.load(std::memory_order_relaxed)?currentSeconds.load(std::memory_order_relaxed)+pluginBeatOffset.load()*60./bpm:beat*60./bpm;
    p.setBpm(bpm);p.setPpqPosition(beat);p.setTimeInSeconds(secs);p.setTimeInSamples((juce::int64)std::llround(secs*rate));
    p.setIsPlaying(playing.load()||exporting.load());p.setTimeSignature(juce::AudioPlayHead::TimeSignature{numerator,denominator});
    p.setPpqPositionOfLastBarStart(std::floor(beat/bar)*bar);p.setBarCount((juce::int64)std::floor(beat/bar));
    p.setIsLooping(loop&&!exporting.load());if(loop)p.setLoopPoints(juce::AudioPlayHead::LoopPoints{from,to});
    return p;
}
namespace {
// A track changes instrument while the song may be playing: forget what the old one was holding
// and let resync strike the held notes on the new one. Only this track is touched.
void restrike(Instrument& i){i.hostedMidi[0].clear();i.releaseVoices();i.sounding.fill(false);i.resync=true;}
bool configure(juce::AudioPluginInstance& next,bool effect,juce::String& error){
    // Preserve the pre-0.30 instrument layout: saved multitimbral instruments can
    // rely on their secondary outputs. Only insert effects use main-bus routing.
    next.enableAllBuses();if(effect&&!next.disableNonMainBuses()){error="This plugin requires unsupported auxiliary audio routing.";return false;}auto layout=next.getBusesLayout();
    if(effect){for(int b=1;b<layout.inputBuses.size();++b)layout.inputBuses.getReference(b)=juce::AudioChannelSet::disabled();for(int b=1;b<layout.outputBuses.size();++b)layout.outputBuses.getReference(b)=juce::AudioChannelSet::disabled();if(!layout.inputBuses.isEmpty())layout.inputBuses.getReference(0)=juce::AudioChannelSet::stereo();}
    else for(auto& b:layout.inputBuses)b=juce::AudioChannelSet::disabled();
    if(!layout.outputBuses.isEmpty())layout.outputBuses.getReference(0)=juce::AudioChannelSet::stereo();
    if(next.checkBusesLayoutSupported(layout))next.setBusesLayout(layout);
    if(effect&&next.getTotalNumInputChannels()<1){error="This plugin has no audio input.";return false;}
    if(next.getTotalNumInputChannels()>64){error="Too many plugin input channels.";return false;}
    if(next.getTotalNumOutputChannels()<1||next.getTotalNumOutputChannels()>64){error="The plugin must have 1 to 64 audio outputs.";return false;}
    return true;
}
}
// Loading never holds the engine lock for the slow part: files are read, plugins created and
// prepared, and old instruments destroyed outside it. Under the lock only pointers are swapped.
void AudioEngine::detachSource(int track,int mode,std::unique_ptr<juce::Synthesiser> sampler,std::unique_ptr<juce::AudioPluginInstance>& oldPlugin,std::unique_ptr<juce::Synthesiser>& oldSampler){
    ++loadRevision[(size_t)track][0];auto& i=*instruments[(size_t)track];if(i.plugin)hostedCount.fetch_sub(1);oldPlugin=std::move(i.plugin);oldSampler=std::move(i.sampler);i.sampler=std::move(sampler);i.mode=mode;i.adoptChannels(blockSize);restrike(i);needsResync=true;
}
void AudioEngine::useInternal(int track){
    std::unique_ptr<juce::AudioPluginInstance> oldPlugin;std::unique_ptr<juce::Synthesiser> oldSampler;
    {const EngineControlLock lock(*this);++loadRevision[(size_t)track][0];auto& i=*instruments[(size_t)track];if(i.mode==0&&!i.plugin&&!i.sampler)return;detachSource(track,0,{},oldPlugin,oldSampler);}
    if(oldPlugin)oldPlugin->releaseResources();
}
std::shared_ptr<const SampleAsset> AudioEngine::sampleAsset(int track)const{if(track<0||track>=engineTrackCount)return {};auto* sampler=dynamic_cast<SampleSynth*>(instruments[(size_t)track]->sampler.get());return sampler?sampler->sharedAsset():nullptr;}
juce::Result AudioEngine::loadSample(int track,const juce::File& file,int root,const SamplerSettings& settings,std::function<void()> beforeReplace){
    if(track<0||track>=engineTrackCount)return juce::Result::fail("Invalid sample track.");
    std::shared_ptr<const SampleAsset> asset;if(auto r=readSampleAsset(file,asset);r.failed())return r;
    auto next=std::make_unique<SampleSynth>(asset,settings,std::clamp(root,0,127),isDrumTrack(track));
    double rate=0;{const EngineControlLock lock(*this);rate=sampleRate;}next->setCurrentPlaybackSampleRate(rate);
    std::unique_ptr<juce::Synthesiser> retired;
    return installPreparedSample(track,next,retired,std::move(beforeReplace));
}
juce::Result AudioEngine::installPreparedSample(int track,std::unique_ptr<SampleSynth>& next,
    std::unique_ptr<juce::Synthesiser>& retired,std::function<void()> beforeReplace){
    if(track<0||track>=engineTrackCount||!next)return juce::Result::fail("Invalid prepared sample.");
    {const EngineControlLock lock(*this);if(next->getSampleRate()!=sampleRate)return juce::Result::fail("Audio sample rate changed; retry sample import.");}
    // File I/O, hashing, peak generation and voice construction are already done.
    // Keep plugin editor/state handling on its established control thread.
    std::unique_ptr<juce::AudioPluginInstance> oldPlugin;
    {const EngineControlLock lock(*this);
        if(next->getSampleRate()!=sampleRate)return juce::Result::fail("Audio sample rate changed; retry sample import.");
        if(beforeReplace)beforeReplace();
        if(next->latencySamples()>0||hostedCount.load()>0)prepareDelayLines();
        detachSource(track,1,std::move(next),oldPlugin,retired);prepareDelayLines();}
    if(oldPlugin)oldPlugin->releaseResources();return juce::Result::ok();
}
void AudioEngine::swapInstrument(int track,std::unique_ptr<juce::AudioPluginInstance> next,int effectSlot,const juce::PluginDescription& description){
    invalidatePluginStates();
    for(;;){double rate=0;int block=0;{const EngineControlLock lock(*this);rate=sampleRate;block=blockSize;}
        next->setPlayHead(this);next->setRateAndBufferSizeDetails(rate,block);next->prepareToPlay(rate,block);
        std::unique_ptr<juce::AudioPluginInstance> old;std::unique_ptr<juce::Synthesiser> oldSampler;bool retry=false;
        {const EngineControlLock lock(*this);retry=rate!=sampleRate||block!=blockSize;
            if(!retry){prepareDelayLines();auto& i=*instruments[(size_t)track];if(effectSlot>0){auto& fx=i.effects[(size_t)(effectSlot-1)];if(!fx.plugin)hostedCount.fetch_add(1);old=std::move(fx.plugin);fx.plugin=std::move(next);fx.description=description;i.effectMidi.clear();}
                else{if(!i.plugin)hostedCount.fetch_add(1);old=std::move(i.plugin);oldSampler=std::move(i.sampler);i.plugin=std::move(next);i.pluginDescription=description;i.mode=2;restrike(i);needsResync=true;}i.parameterSent.fill(-1.f);i.hostedPaused[(size_t)effectSlot]=true;i.adoptChannels(blockSize);prepareDelayLines();}}
        if(retry){next->releaseResources();continue;}if(old)old->releaseResources();return;
    }
}
void AudioEngine::loadHosted(int track,juce::PluginDescription description,int effectSlot,std::function<void(juce::Result)> callback){
    if(track<0||track>=engineTrackCount||effectSlot<0||effectSlot>maxTrackEffects){callback(juce::Result::fail("Invalid plugin slot."));return;}
    double rate=44100;int size=512;std::uint64_t revision=0;{const juce::ScopedLock lock(mutex);rate=sampleRate;size=blockSize;revision=++loadRevision[(size_t)track][(size_t)effectSlot];
        // Reuse the already loaded module for identical plugin types. Loading two
        // copies of one VST3 binary can split process-global vendor state.
        bool selected=false;for(const auto& instrument:instruments){
            if(instrument->plugin&&sameHostedPluginBinary(description,instrument->pluginDescription)){description.fileOrIdentifier=instrument->pluginDescription.fileOrIdentifier;selected=true;break;}
            for(const auto& fx:instrument->effects)if(fx.plugin&&sameHostedPluginBinary(description,fx.description)){description.fileOrIdentifier=fx.description.fileOrIdentifier;selected=true;break;}
            if(selected)break;
        }
    }
    auto complete=[this,track,callback,description,effectSlot,revision,weak=std::weak_ptr<int>(lifetime)](std::unique_ptr<juce::AudioPluginInstance> next,const juce::String& error){
        if(weak.expired())return;bool cancelled=false;{const EngineControlLock lock(*this);cancelled=revision!=loadRevision[(size_t)track][(size_t)effectSlot];}if(cancelled){callback(juce::Result::fail("Plugin load cancelled."));return;}
        if(!next){callback(juce::Result::fail(error));return;}
        juce::String problem;if(!configure(*next,effectSlot>0,problem)){callback(juce::Result::fail(problem));return;}
        swapInstrument(track,std::move(next),effectSlot,description);callback(juce::Result::ok());
    };
    if(isNativeCompressor(description)||isNativeReturn(description)){
        if(effectSlot==0){callback(juce::Result::fail("Native compressor is an insert effect."));return;}
        juce::MessageManager::callAsync([complete=std::move(complete),description]()mutable{complete(isNativeCompressor(description)?createNativeCompressor():createNativeReturn(description),{});});
    }else formats.createPluginInstanceAsync(description,rate,size,std::move(complete));
}
void AudioEngine::loadPlugin(int track,const juce::PluginDescription& description,std::function<void(juce::Result)> callback){loadHosted(track,description,0,std::move(callback));}
void AudioEngine::loadEffect(int track,const juce::PluginDescription& description,std::function<void(juce::Result)> callback,int slot){if(slot<1||slot>maxTrackEffects){callback(juce::Result::fail("Invalid effect slot."));return;}loadHosted(track,description,slot,std::move(callback));}
void AudioEngine::clearEffect(int track,int slot){if(track<0||track>=engineTrackCount)return;invalidatePluginStates();std::array<std::unique_ptr<juce::AudioPluginInstance>,maxTrackEffects> old;
    {const EngineControlLock lock(*this);auto& i=*instruments[(size_t)track];for(int k=0;k<maxTrackEffects;++k)if(slot==0||slot==k+1){++loadRevision[(size_t)track][(size_t)(k+1)];auto& fx=i.effects[(size_t)k];if(fx.plugin){hostedCount.fetch_sub(1);old[(size_t)k]=std::move(fx.plugin);}}i.effectMidi.clear();i.adoptChannels(blockSize);i.parameterSent.fill(-1.f);}for(auto& fx:old)if(fx)fx->releaseResources();}
std::unique_ptr<AudioEngine> AudioEngine::offlineCopy(int onlyTrack){
    struct PluginSnapshot {juce::PluginDescription description;juce::AudioProcessor::BusesLayout layout;std::string state;bool present=false;};
    struct TrackSnapshot {int mode=0;std::shared_ptr<const SampleAsset> sample;PluginSnapshot instrument;std::array<PluginSnapshot,maxTrackEffects> effects;};
    auto snapshots=std::make_unique<std::array<TrackSnapshot,engineTrackCount>>();double rate=44100;int size=512;bool needDelay=false;
    {
        // No processBlock can overlap state reads. Release the control gate before factory
        // creation/prepareToPlay, which can take seconds for a hosted instrument.
        const EngineControlLock lock(*this);if(exporting)return nullptr;rate=deviceRate;size=deviceBlock;
        for(size_t ti=0;ti<instruments.size();++ti){if(onlyTrack>=0&&(int)ti!=onlyTrack&&!isReturnTrack((int)ti))continue;const auto& live=*instruments[ti];auto& saved=(*snapshots)[ti];saved.mode=live.mode;if(live.mode==3)return nullptr;
            if(live.mode==1){auto* sampler=dynamic_cast<SampleSynth*>(live.sampler.get());if(!sampler)return nullptr;saved.sample=sampler->sharedAsset();if(sampler->settings().sync)needDelay=true;}
            auto captureState=[](juce::AudioPluginInstance* plugin,const juce::PluginDescription& description,PluginSnapshot& saved){if(!plugin)return;saved.present=true;saved.description=description;saved.layout=plugin->getBusesLayout();saved.state=captureHostedState(*plugin);};
            if(live.mode==2){captureState(live.plugin.get(),live.pluginDescription,saved.instrument);needDelay=true;}for(size_t k=0;k<live.effects.size();++k){captureState(live.effects[k].plugin.get(),live.effects[k].description,saved.effects[k]);if(saved.effects[k].present)needDelay=true;}
        }
    }
    auto copy=std::make_unique<AudioEngine>(Offline{});if(needDelay)copy->prepareDelayLines();copy->sampleRate=copy->deviceRate=rate;copy->positionRate=rate;copy->blockSize=copy->deviceBlock=size;copy->prepareBuses(rate,size);
    auto duplicate=[&](const PluginSnapshot& saved,bool effect)->std::unique_ptr<juce::AudioPluginInstance>{juce::String error;auto next=(isNativeCompressor(saved.description)||isNativeReturn(saved.description))?(effect?(isNativeCompressor(saved.description)?createNativeCompressor():createNativeReturn(saved.description)):nullptr):formats.createPluginInstance(saved.description,rate,size,error);if(!next)return nullptr;if(!next->setBusesLayout(saved.layout)&&!configure(*next,effect,error))return nullptr;restoreHostedState(*next,saved.state);next->setPlayHead(copy.get());return next;};
    for(size_t ti=0;ti<instruments.size();++ti){const auto& saved=(*snapshots)[ti];auto& to=*copy->instruments[ti];to.mode=saved.mode;
        if(saved.sample)to.sampler=std::make_unique<SampleSynth>(saved.sample,SamplerSettings{},60,isDrumTrack((int)ti));
        if(saved.instrument.present){to.plugin=duplicate(saved.instrument,false);if(!to.plugin)return nullptr;to.pluginDescription=saved.instrument.description;copy->hostedCount.fetch_add(1);}
        for(size_t k=0;k<saved.effects.size();++k)if(saved.effects[k].present){to.effects[k].plugin=duplicate(saved.effects[k],true);if(!to.effects[k].plugin)return nullptr;to.effects[k].description=saved.effects[k].description;copy->hostedCount.fetch_add(1);}
        to.prepare(rate,size);
    }copy->prepareDelayLines();return copy;
}
bool AudioEngine::startSampleAudition(int track,bool repeat){
    if(track<0||track>=engineTrackCount||isRecording()||isAudioRecording()||exporting)return false;
    auto asset=sampleAsset(track);if(!asset)return false;
    auto next=std::make_unique<SampleAudition>();next->track=track;
    next->synth=std::make_unique<SampleSynth>(asset,next->settings,60,isDrumTrack(track));
    next->synth->setCurrentPlaybackSampleRate(deviceRate);
    stopPreview();
    {const EngineControlLock lock(*this);if(isRecording()||exporting)return false;
        playing=false;needsReset=true;hardReset=true;auditionLoop=repeat;
        clearMeters();next->source=instruments[(size_t)track]->sampler.get();sampleAudition.swap(next);auditionTrack=track;auditionNote=-1;auditioning=true;}
    return true;
}
void AudioEngine::mixSampleAudition(float* const* output,int channels,int count){
    auto* a=sampleAudition.get();if(!a||!mixes.current||instruments[(size_t)a->track]->mode!=1){auditioning=false;return;}
    if(a->source!=instruments[(size_t)a->track]->sampler.get()){auditioning=false;return;}
    const auto& mix=mixes.current->tracks[(size_t)a->track];
    // Keep the synth's parameter pointer owned here, independent of retired mix states.
    const bool mixChanged=a->seenTempo!=mixes.current->tempo||a->seenRoot!=mix.sampleRoot||!(a->settings==mix.sampler);
    bool restart=false;
    if(mixChanged){restart=a->synth->configure(mix.sampler,mix.sampleRoot,mixes.current->tempo);a->settings=mix.sampler;a->seenTempo=mixes.current->tempo;a->seenRoot=mix.sampleRoot;a->synth->configure(a->settings,a->seenRoot,a->seenTempo);}
    const int note=a->synth->mode()==2?a->settings.sliceBase:mix.sampleRoot;
    if(note!=a->note){a->synth->allNotesOff(0,false);restart=true;}a->note=note;
    if(restart)a->started=false;
    if(a->synth->getSampleRate()!=deviceRate){auditioning=false;return;}
    for(int at=0;at<count;){
        if(!voicesActive(*a->synth)){
            if(a->started&&!auditionLoop){auditioning=false;break;}
            a->synth->noteOn(1,note,1.f);a->started=true;
            if(!voicesActive(*a->synth)){auditioning=false;break;}
        }
        auditionNote=note;const int n=std::min(64,count-at);a->buffer.clear(0,n);
        a->synth->renderNextBlock(a->buffer,a->midi,0,n);
        pitchMonitor.push(a->track,a->buffer.getReadPointer(0),a->buffer.getReadPointer(1),n,deviceRate);
        for(int ch=0;ch<std::min(2,channels);++ch)if(output[ch])
            juce::FloatVectorOperations::addWithMultiply(output[ch]+at,a->buffer.getReadPointer(ch),.8f,n);
        at+=n;
    }
    if(!auditionLoop&&!voicesActive(*a->synth))auditioning=false;
}
void AudioEngine::startPreview(juce::AudioBuffer<float>&& audio,double rate,double sourceBpm,int sourceMidi){
    stopSampleAudition();
    auto clip=std::make_unique<PreviewClip>();clip->audio=std::move(audio);clip->rate=rate>0?rate:44100.;
    if(sourceBpm>0&&clip->audio.getNumSamples()>1){auto data=std::make_shared<SampleAsset>();data->rate=clip->rate;data->frames=clip->audio.getNumSamples();data->audio.setSize(clip->audio.getNumChannels(),data->frames+4);data->audio.clear();for(int ch=0;ch<clip->audio.getNumChannels();++ch)data->audio.copyFrom(ch,0,clip->audio,ch,0,data->frames);clip->syncSettings.mode=1;clip->syncSettings.sync=true;clip->syncSettings.sourceBpm=sourceBpm;clip->syncSettings.attack=0;clip->syncSettings.fadeIn=.0025;clip->syncSettings.fadeOut=.0025;clip->root=sourceMidi<0?60:sourceMidi;clip->sourceKey=sourceMidi<0?-1:sourceMidi%12;clip->synced=std::make_unique<SampleSynth>(data,clip->syncSettings,clip->root,false);{const EngineControlLock lock(*this);clip->synced->setCurrentPlaybackSampleRate(deviceRate);clip->scratch.setSize(2,std::max(512,deviceBlock));}clip->midi.ensureSize(2048);}
    previewing=clip->audio.getNumSamples()>1;previews.post(std::move(clip));++previewGeneration;
}
void AudioEngine::freezeTrack(int track,const juce::File& file,double bpm,std::uint64_t session,double gain){
    std::shared_ptr<const SampleAsset> asset;if(readSampleAsset(file,asset).wasOk())freezeTrack(track,std::move(asset),bpm,session,gain);
}
void AudioEngine::freezeTrack(int track,std::shared_ptr<const SampleAsset> asset,double bpm,std::uint64_t session,double gain){
    if(track<0||track>=maxTracks||!asset||asset->frames<2||!std::isfinite(gain)||gain<=0)return;
    auto state=std::make_unique<FrozenAudio>();state->rate=asset->rate;state->asset=std::move(asset);state->gain=gain;state->bpm=bpm;state->session=session;
    {const EngineControlLock lock(*this);auto& i=*instruments[(size_t)track];const bool again=frozenFlags[(size_t)track].load();   // (frozen twice: the plugins are suspended by the first time, and must wake up all the same)
        if(i.plugin){if(!again)i.freezePaused[0]=i.plugin->isSuspended();i.plugin->suspendProcessing(true);}for(size_t s=0;s<i.effects.size();++s)if(auto* fx=i.effects[s].plugin.get()){if(!again)i.freezePaused[s+1]=fx->isSuspended();fx->suspendProcessing(true);}}frozenAudio[(size_t)track].post(std::move(state));frozenTempo[(size_t)track]=bpm;frozenFlags[(size_t)track]=true;adoptWhileStopped();}
void AudioEngine::removeTrackSlot(int track){
    if(track<0||track>=maxTracks||!isManualTrack(track))return;
    for(int t=track;t<maxTracks;++t)unfreezeTrack(t);
    {const EngineControlLock lock(*this);
        for(auto& inst:instruments)for(auto& fx:inst->effects)if(fx.plugin)remapNativeCompressorSource(fx.plugin.get(),track);
        std::rotate(instruments.begin()+track,instruments.begin()+track+1,instruments.begin()+maxTracks);
        for(int t=track;t<maxTracks;++t){auto& i=*instruments[(size_t)t];i.kind=t;i.releaseVoices();for(auto& revision:loadRevision[(size_t)t])++revision;
            meters[(size_t)t]=0;trackClip[(size_t)t]=false;liveHeld[(size_t)t].fill(0);livePedal[(size_t)t].fill(false);for(auto& mask:activeKeyMasks[(size_t)t])mask.store(0);for(auto& side:sideMeters[(size_t)t])side.store(0);}
        needsReset=true;hardReset=true;}
    invalidatePluginStates();clearEffect(maxTracks-1);useInternal(maxTracks-1);
}
void AudioEngine::unfreezeTrack(int track){if(track<0||track>=maxTracks||!frozenFlags[(size_t)track])return;frozenAudio[(size_t)track].post(std::make_unique<FrozenAudio>());frozenFlags[(size_t)track]=false;{const EngineControlLock lock(*this);auto& i=*instruments[(size_t)track];if(i.plugin)i.plugin->suspendProcessing(i.freezePaused[0]);for(size_t s=0;s<i.effects.size();++s)if(auto* fx=i.effects[s].plugin.get())fx->suspendProcessing(i.freezePaused[s+1]);i.hostedPaused.fill(true);for(auto& midi:i.hostedMidi)midi.dirty=true;i.sounding.fill(false);i.resync=true;needsResync=true;}adoptWhileStopped();}
void AudioEngine::stopPreview(){++previewGeneration;previewing=false;previews.post(std::make_unique<PreviewClip>());}
// Audio thread: the audition plays on top of the output, stopped or playing.
void AudioEngine::mixPreview(float* const* output,int channels,int count){
    previews.adopt();auto* clip=previews.current;if(clip==nullptr)return;
    if(clip->synced){const int n=std::min(count,clip->scratch.getNumSamples());clip->syncSettings.transpose=clip->sourceKey<0?0:(previewKey.load()-clip->sourceKey+18)%12-6;clip->synced->configure(clip->syncSettings,clip->root,tempo.load());clip->scratch.clear();clip->midi.clear();if(!clip->started){clip->midi.addEvent(juce::MidiMessage::noteOn(1,clip->root,(juce::uint8)100),0);clip->started=true;}clip->synced->renderNextBlock(clip->scratch,clip->midi,0,n);for(int ch=0;ch<std::min(2,channels);++ch)if(output[ch])for(int s=0;s<n;++s)output[ch][s]+=.8f*clip->scratch.getSample(ch,s);bool active=false;for(int i=0;i<clip->synced->getNumVoices();++i)active=active||clip->synced->getVoice(i)->isVoiceActive();if(!active)previewing=false;return;}
    const auto& a=clip->audio;const int frames=a.getNumSamples(),sources=a.getNumChannels();if(frames<2||sources<1||clip->position>=frames-1)return;
    const double step=clip->rate/std::max(1.,deviceRate);double pos=clip->position;const float gain=.8f;
    for(int s=0;s<count;++s){const int k=(int)pos;if(k>=frames-1){pos=frames;break;}const float frac=(float)(pos-k);
        for(int ch=0;ch<std::min(2,channels);++ch)if(output[ch]){const float* d=a.getReadPointer(std::min(ch,sources-1));output[ch][s]+=gain*(d[k]+frac*(d[k+1]-d[k]));}
        pos+=step;}
    clip->position=pos;if(pos>=frames-1)previewing=false;
}
juce::AudioPluginInstance* AudioEngine::plugin(int track){return instruments[(size_t)track]->plugin.get();}
juce::AudioPluginInstance* AudioEngine::effectPlugin(int track,int slot){if(track<0||track>=engineTrackCount)return nullptr;auto& i=*instruments[(size_t)track];if(slot>0&&slot<=maxTrackEffects)return i.effects[(size_t)(slot-1)].plugin.get();if(slot==0)for(auto& fx:i.effects)if(fx.plugin)return fx.plugin.get();return nullptr;}
// State serialization/restoration is control-thread work and cannot overlap processing.
// Snapshots serialize only their processor; unrelated tracks keep playing.
void AudioEngine::capturePluginStates(Project& p){
    if(hostedCount.load()==0||exporting.load())return;
    const bool all=pluginStateCaptured!=pluginStateGeneration;bool dirty=all;
    for(const auto& track:pluginStateDirty)for(const auto& slot:track)dirty=dirty||slot.value.load(std::memory_order_acquire);
    if(!dirty){reusePluginStates(p);return;}
    // A plugin saves its state while no block is being processed when the transport is stopped (the engine
    // lock waits for the block and holds the next one). During playback the state is read alongside the audio,
    // as hosts do (plugins must allow it): holding the audio there would drop out on every edit.
    std::optional<EngineControlLock> quiet;std::optional<juce::ScopedLock> control;
    if(!playing.load()&&!isRecording()&&!isAudioRecording())quiet.emplace(*this);else control.emplace(mutex);
    if(exporting)return;
    cachedInstrumentStates.resize(instruments.size());cachedEffectStates.resize(instruments.size());
    auto capture=[&](int track,int slot,const std::string& saved,std::string& cached)->const std::string&{
        const bool changed=pluginStateDirty[(size_t)track][(size_t)slot].value.exchange(false,std::memory_order_acq_rel);
        auto* processor=slot==0?instruments[(size_t)track]->plugin.get():effectPlugin(track,slot);
        if(!processor)cached=saved;else if(all||changed)cached=captureHostedState(*processor);
        return cached;
    };
    for(size_t ti=0;ti<instruments.size()&&ti<p.tracks.size();++ti){
        auto& track=p.tracks[ti];track.instrumentState=capture((int)ti,0,track.instrumentState,cachedInstrumentStates[ti]);
        for(auto& fx:track.effects)if(fx.slot>0&&fx.slot<=maxTrackEffects)fx.state=capture((int)ti,fx.slot,fx.state,cachedEffectStates[ti][(size_t)(fx.slot-1)]);
    }
    for(auto& fx:p.masterEffects.effects)if(fx.slot>0&&fx.slot<=maxTrackEffects)fx.state=capture(masterEffectTrack,fx.slot,fx.state,cachedMasterEffectStates[(size_t)(fx.slot-1)]);
    for(int b=0;b<2;++b)for(auto& fx:p.returnEffects[(size_t)b].effects)if(fx.slot>0&&fx.slot<=maxTrackEffects)fx.state=capture(returnEffectTrack+b,fx.slot,fx.state,cachedEffectStates[(size_t)(returnEffectTrack+b)][(size_t)(fx.slot-1)]);
    // Notifications for removed instances must not keep otherwise clean snapshots dirty.
    for(int ti=0;ti<engineTrackCount;++ti)for(int slot=0;slot<=maxTrackEffects;++slot)
        if((slot==0&&!instruments[(size_t)ti]->plugin)||(slot>0&&!effectPlugin(ti,slot)))pluginStateDirty[(size_t)ti][(size_t)slot].value.store(false,std::memory_order_release);
    pluginStateCaptured=pluginStateGeneration;
}
void AudioEngine::reusePluginStates(Project& p){
    if(pluginStateCaptured!=pluginStateGeneration)return;
    for(auto& fx:p.masterEffects.effects)if(fx.slot>0&&fx.slot<=maxTrackEffects)fx.state=cachedMasterEffectStates[(size_t)(fx.slot-1)];
    for(int b=0;b<2;++b)for(auto& fx:p.returnEffects[(size_t)b].effects)if(fx.slot>0&&fx.slot<=maxTrackEffects&&(size_t)(returnEffectTrack+b)<cachedEffectStates.size())fx.state=cachedEffectStates[(size_t)(returnEffectTrack+b)][(size_t)(fx.slot-1)];
    for(size_t ti=0;ti<p.tracks.size()&&ti<cachedInstrumentStates.size();++ti){p.tracks[ti].instrumentState=cachedInstrumentStates[ti];for(auto& fx:p.tracks[ti].effects)if(fx.slot>0&&fx.slot<=maxTrackEffects)fx.state=cachedEffectStates[ti][(size_t)(fx.slot-1)];}
}
void AudioEngine::restoreHosted(int track,const juce::String& state,int effectSlot){
    invalidatePluginStates();const juce::ScopedLock ownerLock(mutex);if(exporting)return;
    auto* p=effectSlot>0?effectPlugin(track,effectSlot):instruments[(size_t)track]->plugin.get();if(!p)return;
    // The callback owns delay/line bookkeeping. Observe its published request;
    // inspect and resize storage only after the existing control gate quiesces it.
    if(delayStorageNeeded.load()){const EngineControlLock storageLock(*this);prepareDelayLines();}
    const juce::ScopedLock processorLock(p->getCallbackLock());
    // Only this processor is bypassed while restoring a potentially large preset.
    // Reconfiguration of host buffers is the short operation that gates the engine.
    p->releaseResources();restoreHostedState(*p,state.toStdString());p->setRateAndBufferSizeDetails(sampleRate,blockSize);p->prepareToPlay(sampleRate,blockSize);
    const EngineControlLock lock(*this);auto& instrument=*instruments[(size_t)track];instrument.adoptChannels(blockSize);instrument.parameterSent.fill(-1.f);instrument.hostedPaused[(size_t)effectSlot]=true;prepareDelayLines();if(effectSlot==0){restrike(instrument);needsResync=true;}
}
void AudioEngine::restorePluginState(int track,const juce::String& state){restoreHosted(track,state,0);}
void AudioEngine::restoreEffectState(int track,const juce::String& state,int slot){restoreHosted(track,state,slot);}
void AudioEngine::markMissing(int track){const EngineControlLock lock(*this);instruments[(size_t)track]->mode=3;}
juce::Result AudioEngine::exportAudio(const Project& source,const juce::File& file,int onlyTrack,bool mp3,std::function<bool()> cancelled,std::function<void(double)> progress,double* rawPeak,AudioExportOptions options){
    return renderExport(source,file,onlyTrack,mp3,std::move(cancelled),std::move(progress),rawPeak,options,nullptr);
}
juce::Result AudioEngine::renderAnalysis(const Project& source,const juce::File& folder,const std::vector<int>& tracks,std::function<bool()> cancel,std::function<void(double)> progress){
    if(!folder.isDirectory()||!folder.findChildFiles(juce::File::findFilesAndDirectories,false).isEmpty())return juce::Result::fail("Analysis requires an empty private temporary directory.");
    if(tracks.size()>maxTracks)return juce::Result::fail("Too many analysis tracks.");
    std::vector<int> seen;for(int track:tracks){if(track<0||track>=maxTracks||track>=(int)source.tracks.size()||std::find(seen.begin(),seen.end(),track)!=seen.end())return juce::Result::fail("Invalid analysis track.");seen.push_back(track);}
    AnalysisCapture capture;capture.directory=folder;capture.selected=tracks;
    auto result=renderExport(source,folder.getChildFile("mix.wav"),-1,false,std::move(cancel),std::move(progress),nullptr,AudioExportOptions{},&capture);
    capture.complete=result.wasOk();return result;
}
juce::Result AudioEngine::renderExport(const Project& source,const juce::File& file,int onlyTrack,bool mp3,std::function<bool()> cancelled,std::function<void(double)> progress,double* rawPeak,AudioExportOptions options,AnalysisCapture* analysis){
    if(file.isDirectory())return juce::Result::fail("Export target is a directory.");
    if(isAudioRecording()||isRecording())return juce::Result::fail("Finish recording before exporting.");
    if(!std::isfinite(options.sampleRate)||options.sampleRate<0||(options.sampleRate>0&&(options.sampleRate<8000||options.sampleRate>192000))||(options.bitDepth!=16&&options.bitDepth!=24&&options.bitDepth!=32))return juce::Result::fail("Invalid WAV encoding.");
    if(!std::isfinite(options.ceilingDb)||options.ceilingDb<minExportCeilingDb||options.ceilingDb>maxExportCeilingDb)return juce::Result::fail("True Peak ceiling must be between -12 and -1 dBTP.");
    if(options.mode!=AudioExportMode::transparent&&options.mode!=AudioExportMode::loud&&options.mode!=AudioExportMode::legacy)return juce::Result::fail("Invalid export mode.");
    if(options.mode==AudioExportMode::loud&&!offlineLoudReady)return juce::Result::fail("Loud export is not validated; use Transparent.");
    // A dry file is written as rendered: no ceiling gain, no peak guard (stems share one level and sum to the dry mix).
    const bool modern=options.mode!=AudioExportMode::legacy&&!options.dry;if(options.dry)options.loudnessGuard=false;
    if(rawPeak)*rawPeak=0;
    if(onlyTrack < -1 || onlyTrack>=engineTrackCount)return juce::Result::fail("Invalid export track");
    auto p=source;p.normalise();
    bool expected=false;if(!exporting.compare_exchange_strong(expected,true))return juce::Result::fail("Export is already in progress.");
    stopSampleAudition();
    // Keep the already loaded instrument and its program. Recreating licensed/sample-based
    // plugins for export can leave the new instance silent. Only change its preparation
    // when the requested sample rate differs from the device; DSP stays in playback mode.
    struct Guard{
        AudioEngine& e;
        ~Guard(){
            const EngineControlLock lock(e);
            // The device can restart during rendering, even when export used its original rate.
            const bool reprepare=e.sampleRate!=e.deviceRate||e.blockSize!=e.deviceBlock;
            e.sampleRate=e.deviceRate;e.blockSize=e.deviceBlock;e.publishTransport();
            if(reprepare){e.prepareBuses(e.sampleRate,e.blockSize);for(auto& i:e.instruments)i->prepare(e.sampleRate,e.blockSize);e.prepareDelayLines();}
            e.playing=false;e.currentBeat=0;e.loopBypassed=false;e.publishTransport();
            e.needsReset=true;e.hardReset=true;e.exporting=false;
        }
    } guard{*this};
    // (only once this export owns the engine: a second one, refused above, must not touch the first; and it ends before playback can start again)
    struct DryScope{bool& flag;DryScope(bool& f,bool on):flag(f){flag=on;}~DryScope(){flag=false;}} dryScope(dryRender,options.dry);
    publish(p);
    int compensation=0;
    {const EngineControlLock lock(*this);for(int ti=0;ti<engineTrackCount;++ti)if(instruments[(size_t)ti]->mode==3&&(onlyTrack<0||ti==onlyTrack))return juce::Result::fail("Relink the missing instruments before exporting.");
        playing=false;currentBeat=0;needsChase=false;collectGarbage();adoptState();for(auto& instrument:instruments)instrument->releaseVoices();   /* no voice of the previous render still ringing */const double requestedRate=mp3?44100:options.sampleRate>0?options.sampleRate:deviceRate;
        const bool changedRate=requestedRate!=sampleRate;sampleRate=requestedRate;publishTransport();prepareBuses(sampleRate,blockSize);
        if(changedRate)for(auto& i:instruments)i->prepare(sampleRate,blockSize);prepareDelayLines();resetAt(0);
        mixes.adopt([this](const MixState& m){applyMix(m,true);});if(mixes.current)applyMix(*mixes.current,true);   // every export starts from its own mix at rest: no gain still ramping from before
        for(auto& i:instruments){i->reverb.setSampleRate(sampleRate);i->reverb.reset();i->chorus.reset();}   // the per-track reverb's levels too (they glide 10 ms after a change): the first export after start matches every later one
        // Delay compensation moves every track later by the largest latency: render that much
        // more and drop it from the start, so the file lines up with the grid.
        compensation=reportedLatency.load();if(onlyTrack>=0||options.dry)compensation=std::max(0,compensation-std::min(instrumentLatency(*instruments[(size_t)masterEffectTrack]),Instrument::maxDelay-1));}
    juce::TemporaryFile temp(file),floatStage(file);auto stream=(modern?floatStage.getFile():temp.getFile()).createOutputStream();if(!stream)return juce::Result::fail("Cannot write the audio file.");
    juce::StringPairArray metadata;metadata.set(juce::WavAudioFormat::acidTempo,exportTempo(p));
    // Full arrangement files include effect tails, so mark them as one-shots rather than
    // inventing a loop beat count that would stretch the tail in another host.
    metadata.set(juce::WavAudioFormat::acidOneShot,"1");metadata.set(juce::WavAudioFormat::acidNumerator,juce::String(timeNumerator.load()));metadata.set(juce::WavAudioFormat::acidDenominator,juce::String(timeDenominator.load()));
    metadata.set("ISFT","Fase Groove Arranger");metadata.set("ICMT","BPM: "+exportTempo(p)+"; Key: "+exportKey(p));
    juce::WavAudioFormat format;std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(),sampleRate,2,modern?32:mp3?24:options.bitDepth,metadata,0));if(!writer)return juce::Result::fail("WAV encoder not available.");juce::Random dither(0x5eed);stream.release();
    // Keep identical stem lengths and retain natural sample/effect tails beyond the song.
    double endSeconds=p.secondsAt(p.length());
    for(size_t ti=0;ti<p.tracks.size();++ti){const auto& track=p.tracks[ti];auto asset=sampleAsset((int)ti);if(track.instrument!="sample"||!asset)continue;
        const auto& settings=track.sampler;const int mode=settings.mode<0?(isDrumTrack((int)ti)?1:0):settings.mode;
        for(size_t ci=0;ci<track.clips.size();++ci)for(const auto& note:track.clips[ci].notes){double from=settings.start,to=settings.end;
            if(mode==2){int slice=note.pitch-settings.sliceBase;if(slice<0||slice>=settings.sliceCount)continue;from=settings.slices[(size_t)slice];to=slice+1<settings.sliceCount?settings.slices[(size_t)slice+1]:settings.end;}
            const double noteBeat=p.clipStart((int)ti,(int)ci)+note.start;
            const double noteBpm=p.bpmAt(noteBeat);
            const double pitch=(mode==2?0:note.pitch-track.sampleRoot)+settings.transpose+settings.fine*.01;
            const double speed=settings.sync?noteBpm/settings.sourceBpm:std::pow(2.,pitch/12.);
            double duration=(to-from)*asset->seconds()/speed;
            // An audio clip plays only its region (trimmed start/end), not the whole file.
            if(track.clips[ci].audioOffset>=0&&track.clips[ci].audioDuration>0)duration=std::min(duration,track.clips[ci].audioDuration/speed+settings.release);
            if(mode==0){const double gate=note.length*60./noteBpm+settings.release;duration=settings.loop?gate:std::min(duration,gate);}
            endSeconds=std::max(endSeconds,p.secondsAt(noteBeat)+duration);
        }
    }
    double effectTail=3.;bool delayUsed=false,reverbUsed=false;for(const auto& track:p.tracks){reverbUsed=reverbUsed||track.sends[0]>0;delayUsed=delayUsed||track.sends[1]>0;}
    if(!p.returnChains&&reverbUsed)effectTail=std::max(effectTail,3.+p.buses[2].amount*12.);
    if(!p.returnChains&&delayUsed){const auto& delay=p.buses[3];const double repeats=delay.feedback>0?std::ceil(std::log(.00003)/std::log(std::max(.00001,delay.feedback)))+1:1;effectTail=std::max(effectTail,repeats*delay.division*60./p.bpmAt(p.length()));}
    for(const auto& instrument:instruments){if(instrument->kind>=maxTracks)continue;double tail=3.;if(instrument->mode==2&&instrument->plugin){const double seconds=instrument->plugin->getTailLengthSeconds();if(std::isfinite(seconds)&&seconds>0)tail=std::max(tail,std::min(seconds,120.));}for(int k=0;k<instrument->effectCount;++k){const int id=instrument->effectOrder[(size_t)k]-1;if(auto* fx=instrument->effects[(size_t)id].plugin.get())if(!instrument->effectBypass[(size_t)id]){const double seconds=fx->getTailLengthSeconds();if(std::isfinite(seconds)&&seconds>0)tail+=std::min(seconds,120.);}}effectTail=std::max(effectTail,std::min(tail,120.));}
    if(p.returnChains){double returnTail=0;for(int b=0;b<2;++b){const bool used=std::any_of(p.tracks.begin(),p.tracks.end(),[b](const Track& track){return track.sends[(size_t)b]>0;});if(!used)continue;const auto& rack=*instruments[(size_t)(returnEffectTrack+b)];double tail=0;for(int k=0;k<rack.effectCount;++k){const int id=rack.effectOrder[(size_t)k]-1;if(auto* fx=rack.effects[(size_t)id].plugin.get())if(!rack.effectBypass[(size_t)id]){const double seconds=fx->getTailLengthSeconds();if(std::isfinite(seconds)&&seconds>0)tail=std::min(120.,tail+seconds);}}returnTail=std::max(returnTail,tail);}effectTail=std::min(120.,effectTail+returnTail);}
    if(onlyTrack<0&&!options.dry){const auto& rack=*instruments[(size_t)masterEffectTrack];for(int k=0;k<rack.effectCount;++k){const int index=rack.effectOrder[(size_t)k]-1;if(auto* effect=rack.effects[(size_t)index].plugin.get())if(!rack.effectBypass[(size_t)index]){const double tail=effect->getTailLengthSeconds();if(std::isfinite(tail)&&tail>0)effectTail=std::min(120.,effectTail+tail);}}}
    juce::AudioBuffer<float> buffer(2,blockSize);const auto total=(juce::int64)std::ceil((endSeconds+effectTail)*sampleRate);
    if(analysis){
        for(int ti=0;ti<maxTracks;++ti)analysis->latency=std::max(analysis->latency,std::min(instruments[(size_t)ti]->latency,Instrument::maxDelay-1));
        const double bytes=(double)total*8*(analysis->selected.size()+1);
        if(total>sampleRate*900||bytes>8.*1024*1024*1024||file.getBytesFreeOnVolume()<bytes+64.*1024*1024)return juce::Result::fail("Project analysis exceeds the 15-minute/8-GiB limit or free temporary disk space.");
        for(int track:analysis->selected){
            analysis->audio[(size_t)track].setSize(2,blockSize);
            auto output=analysis->directory.getChildFile("track-"+juce::String(track)+".wav").createOutputStream();
            if(!output)return juce::Result::fail("Cannot write analysis track.");
            std::unique_ptr<juce::AudioFormatWriter> encoded(format.createWriterFor(output.get(),sampleRate,2,32,{},0));
            if(!encoded)return juce::Result::fail("Cannot encode float analysis track.");output.release();analysis->writers.push_back(std::move(encoded));
        }
    }
    ExportPeakGuard guardLimiter;if(!modern&&options.loudnessGuard){guardLimiter.prepare(blockSize);compensation+=guardLimiter.latency();}
    const double encodedShare=mp3?.8:1.,renderShare=analysis?1.:modern?(mp3?.4:.5):encodedShare;
    const juce::int64 renderTotal=total+compensation;
    const bool tempoLane=p.tempoAutomation.active();double exportBeat=0;struct TempoRestore{std::atomic<double>& t;double v;~TempoRestore(){t=v;}} tempoRestore{tempo,p.settings.bpm};   // with the MASTER TEMPO lane the position advances at each block's tempo
    for(juce::int64 at=0;at<renderTotal;){if(cancelled())return juce::Result::fail("Export cancelled.");int n=(int)std::min<juce::int64>(tempoLane?std::min(blockSize,256):blockSize,renderTotal-at);buffer.clear();
        const int skip=(int)std::clamp<juce::int64>(compensation-at,0,n);
        {const EngineControlLock lock(*this);laneTempo=tempoLane;if(tempoLane){tempo=p.bpmAt(exportBeat);busGraph.setTempo(tempo.load());currentBeat=exportBeat;currentSeconds=(double)at/sampleRate;exportBeat+=n*tempo.load()/(sampleRate*60.);}else{currentBeat=at*p.settings.bpm/(sampleRate*60.);currentSeconds=(double)at/sampleRate;}render(buffer.getArrayOfWritePointers(),2,n,currentBeat,onlyTrack,true,analysis);}
        if(!modern&&options.loudnessGuard)guardLimiter.process(buffer,n);
        for(int ch=0;ch<2;++ch)for(int sample=0;sample<n;++sample){
            const float value=buffer.getSample(ch,sample);
            if(!std::isfinite(value))return juce::Result::fail("Audio is not finite: check the instrument and its levels.");
            if(rawPeak)*rawPeak=std::max(*rawPeak,(double)std::abs(value));
            if(!modern)buffer.setSample(ch,sample,std::clamp(value,-.999f,.999f));
        }
        if(analysis){
            const int from=(int)std::clamp<juce::int64>(analysis->latency-at,0,n);
            const int frames=(int)std::min<juce::int64>(n-from,total-analysis->written);
            for(size_t k=0;frames>0&&k<analysis->selected.size();++k)if(!analysis->writers[k]->writeFromAudioSampleBuffer(analysis->audio[(size_t)analysis->selected[k]],from,frames))return juce::Result::fail("Cannot write analysis track.");
            analysis->written+=frames;
        }
        if(n>skip&&!modern&&!mp3&&options.bitDepth==16)ditherTo16(buffer,skip,n-skip,dither);
        if(n>skip&&!writer->writeFromAudioSampleBuffer(buffer,skip,n-skip))return juce::Result::fail("WAV writing failed (disk space?).");at+=n;progress((double)at/(double)renderTotal*renderShare);
    }
    if(!writer->flush())return juce::Result::fail("Cannot finish export staging WAV.");writer.reset();
    if(analysis){
        for(auto& encoded:analysis->writers)if(!encoded->flush())return juce::Result::fail("Cannot finish analysis track.");
        analysis->writers.clear();
        if(cancelled())return juce::Result::fail("Analysis cancelled.");
        return floatStage.overwriteTargetFileWithTemporary()?juce::Result::ok():juce::Result::fail("Cannot finish analysis mix.");
    }
    if(modern){
        auto result=finishOfflineExport(floatStage.getFile(),temp.getFile(),mp3?24:options.bitDepth,options.mode,options.ceilingDb,cancelled,[&](double value){progress(renderShare+(encodedShare-renderShare)*value);});
        if(result.failed())return result;
    }else if(options.loudnessGuard){auto guarded=ExportPeakGuard::verifyFile(temp.getFile(),mp3?24:options.bitDepth,cancelled,options.ceilingDb);if(guarded.failed())return guarded;}
    // The final progress notification may deliver cancellation after the last render block.
    if(cancelled())return juce::Result::fail("Export cancelled.");
    if(!mp3)return temp.overwriteTargetFileWithTemporary()?juce::Result::ok():juce::Result::fail("Cannot finish the WAV.");
    auto wavStream=temp.getFile().createInputStream();if(!wavStream)return juce::Result::fail("Temporary WAV is unreadable.");
    std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(wavStream.release(),true));if(!reader)return juce::Result::fail("Invalid temporary WAV.");
    Mp3Encoder encoder;if(!encoder.valid())return juce::Result::fail("MP3 encoder not available.");
    juce::TemporaryFile encoded(file);auto out=encoded.getFile().createOutputStream();if(!out)return juce::Result::fail("Cannot write the MP3 file.");
    const int frame=encoder.frameSize();juce::AudioBuffer<float> audio(2,frame);std::vector<std::int16_t> pcm((size_t)frame*2);
    // Gapless: an Info/LAME frame first (patched at the end) tells decoders to skip the encoder
    // delay and padding; enough silence is encoded after the song that the decoder's own delay
    // never cuts the tail. The MP3 then lines up sample-exactly with the WAV.
    if(!out->write(Mp3Encoder::infoFrame(0,0,0).data(),(size_t)Mp3Encoder::infoFrameBytes))return juce::Result::fail("MP3 writing failed.");
    std::uint32_t frames=0;const juce::int64 encodeTotal=total+Mp3Encoder::encoderDelay+Mp3Encoder::decoderDelay;
    for(juce::int64 at=0;at<encodeTotal;at+=frame){++frames;if(cancelled())return juce::Result::fail("Export cancelled.");audio.clear();if(at<total)reader->read(&audio,0,(int)std::min<juce::int64>(frame,total-at),at,true,true);
        for(int i=0;i<frame;++i)for(int ch=0;ch<2;++ch)pcm[(size_t)i*2+(size_t)ch]=(std::int16_t)std::lround(std::clamp(audio.getSample(ch,i),-.999f,.999f)*32767.f);
        auto bytes=encoder.encode(pcm.data());if(!bytes.empty()&&!out->write(bytes.data(),bytes.size()))return juce::Result::fail("MP3 writing failed.");progress(.8+.2*std::min(1.,(double)(at+frame)/(double)encodeTotal));
    }auto bytes=encoder.flush();if(!bytes.empty()&&!out->write(bytes.data(),bytes.size()))return juce::Result::fail("MP3 writing failed.");
    const auto info=Mp3Encoder::infoFrame(frames,(std::uint32_t)out->getPosition(),total);
    if(!out->setPosition(0)||!out->write(info.data(),info.size()))return juce::Result::fail("MP3 writing failed.");out->flush();if(out->getStatus().failed())return juce::Result::fail("MP3 writing failed.");out.reset();
    if(cancelled())return juce::Result::fail("Export cancelled.");
    return encoded.overwriteTargetFileWithTemporary()?juce::Result::ok():juce::Result::fail("Cannot finish the MP3.");
}
}
